#include "game_track_seams.h"
#include "game_polygons.h"
#include "game_track.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include "log.h"
#include "track_joins.h"

#include <array>
#include <cmath>

extern "C" void polygon_sort_into_buckets(uint8_t*, recomp_context*); // draw, tails, last bucket, material lists: adds its polygons

namespace {
using namespace wdc::polygon;
using layout::Model, layout::ModelDraw, layout::SectionContent;
using wdc::guest::Frame;
using wdc::track::Section;
namespace joins = wdc::track_joins;

constexpr int most_sections = 1024;
constexpr int grid_shift = 11; // from 16.16 metres to the points' 1/32
constexpr int course_flags = 0xF, in_other_views = 0x20, outside_target_speed = 0x80; // of a polygon's hide flags

using Projected = std::array<int32_t, point_bytes / 4>; // a projected point's words
struct Place { uint32_t view = 0; Projected point; };
struct Drawn { uint32_t view = 0; gpr draw = 0, materials = 0; int32_t detail = 0; };

// What is known of the loaded course, and the view being drawn. Rebuilt when
// `key` no longer matches, so a restored state or another course needs no notice.
struct Course {
    uint64_t key = 0;
    std::vector<uint32_t> sections; // their addresses, by number
    std::unordered_map<uint32_t, int> numbers;
    joins::Joins found;
    std::vector<Place> places;
    std::vector<Drawn> drawn;
} course;
uint32_t view = 0;

// Calls visit(section) round the ring of the loaded course.
template <typename Visit> void each_section(uint8_t* rdram, Visit visit) {
    namespace track = wdc::track;
    const gpr first = MEM_W(track::sections + track::first_section, globals::track(rdram));
    gpr section = first;
    for (int i = 0; section != 0 && i < most_sections; ++i) {
        wdc_require_guest_range(section, Section::bytes, 4);
        visit(section);
        section = MEM_W(Section::next, section);
        if (section == first) break;
    }
}
gpr model_of_section(const uint8_t* rdram, gpr section) { return MEM_W(Section::model, section); }

uint64_t course_key(uint8_t* rdram) {
    uint64_t key = 0xCBF29CE484222325u;
    const auto add = [&](uint32_t word) { key = (key ^ word) * 0x100000001B3u; };
    add(globals::hidden_faces(rdram) & course_flags);
    each_section(rdram, [&](gpr section) {
        const gpr model = model_of_section(rdram, section);
        wdc_require_guest_range(model, Model::normal_count + 4, 4);
        add(uint32_t(section));
        add(uint32_t(model));
        for (int i = 0; i < 3; ++i) add(MEM_W(Section::position + i * 4, section));
        add(MEM_W(Model::point_count, model));
        add(MEM_W(model_polygon_count, model));
    });
    return key;
}

std::vector<joins::Section> read_course(uint8_t* rdram) {
    std::vector<joins::Section> sections;
    const int hidden = (globals::hidden_faces(rdram) & course_flags) | in_other_views | outside_target_speed;
    each_section(rdram, [&](gpr section) {
        auto& read = sections.emplace_back();
        const gpr model = model_of_section(rdram, section);
        const gpr points = MEM_W(Model::points, model), polygons = MEM_W(model_polygons, model);
        const int32_t point_count = MEM_W(Model::point_count, model), count = MEM_W(model_polygon_count, model);
        constexpr int packed_point = 6; // s16[3]
        wdc_require_guest_array(points, point_count, packed_point, 2);
        wdc_require_guest_array(polygons, count, polygon_bytes, 4);
        int32_t origin[3];
        for (int i = 0; i < 3; ++i) {
            origin[i] = MEM_W(Section::position + i * 4, section);
            if (origin[i] & ((1 << grid_shift) - 1)) return; // off the grid: nothing of it can match
        }
        for (int32_t i = 0; i < point_count; ++i) {
            joins::Point point;
            for (int axis = 0; axis < 3; ++axis) point[axis] = (origin[axis] >> grid_shift) + MEM_H(i * packed_point + axis * 2, points);
            read.points.push_back(point);
        }
        for (int32_t i = 0; i < count; ++i) {
            const gpr polygon = ADD32(polygons, i * polygon_bytes);
            auto& corners = read.polygons.emplace_back();
            corners.fill(-1);
            if (MEM_HU(hide, polygon) & hidden) continue;
            for (int corner = 0; corner < 4; ++corner) corners[corner] = MEM_H(corner_point + corner * 2, polygon);
            for (int corner = 0; corner < 4; ++corner)
                if (corner < 3 || corners[corner] >= 0) wdc_require_guest_index(corners[corner], point_count);
        }
    });
    return sections;
}

// A model of one triangle on the guest's stack, for polygon_sort_into_buckets.
namespace scratch {
constexpr int field = 0x18, draw = 0x20, model = 0x30, textures = 0x58, colors = 0x64, points = 0x70, polygon = 0xA0, frame_bytes = 0xC0;
}

// Adds the triangles between one edge of a polygon and the points beside it.
void fill_edge(uint8_t* rdram, const Frame& frame, const Drawn& section, const joins::Edge& edge) {
    const gpr model = model_of(rdram, section.draw), all_points = MEM_W(ModelDraw::points, section.draw);
    const gpr polygon = ADD32(MEM_W(model_polygons, model), edge.polygon * polygon_bytes);
    if (MEM_HU(hide, polygon) & globals::hidden_faces(rdram)) return;
    const int corners = MEM_H(fourth_point, polygon) < 0 ? 3 : 4;
    const int from = edge.corner, to = (edge.corner + 1) % corners;
    const gpr a = corner_of(rdram, all_points, polygon, from), b = corner_of(rdram, all_points, polygon, to);

    // Only beside what is seen. The clipper decides for a polygon that is partly
    // outside, whose places on screen mean nothing yet.
    int beyond_same = 0xFF, beyond_any = 0;
    for (int corner = 0; corner < corners; ++corner) {
        const int beyond = MEM_BU(outside, corner_of(rdram, all_points, polygon, corner));
        beyond_same &= beyond;
        beyond_any |= beyond;
    }
    if (beyond_same != 0) return;
    const int third = corners == 4 && edge.corner >= 2 ? 2 : 0; // the half of a quad with this edge is 0 1 2 or 0 2 3
    const gpr half[] = {corner_of(rdram, all_points, polygon, 0), corner_of(rdram, all_points, polygon, third == 0 ? 1 : 2),
        corner_of(rdram, all_points, polygon, third == 0 ? 2 : 3)};
    const int32_t mirrored = globals::polygon_winding(rdram);
    if (beyond_any == 0 && signed_area(rdram, half[0], half[1], half[2], mirrored) >= mirrored) return;

    const auto at = [&](int offset) { return frame.local(offset); };
    const gpr textures = MEM_W(model_textures, model), colors = MEM_W(model_colors, model);
    const auto entry = [&](gpr table, int field, int corner) { return ADD32(table, MEM_H(field + corner * 2, polygon) * 4); };
    // Corner `corner` of the triangle: a projected point at `part` of the edge.
    const auto set = [&](int corner, const Projected& point, float part) {
        for (size_t word = 0; word < point.size(); ++word) MEM_W(corner * point_bytes + int(word) * 4, at(scratch::points)) = point[word];
        const auto mix = [&](int first, int second) { return int32_t(std::lround(first + (second - first) * part)); };
        for (int axis = 0; axis < 4; axis += 2)
            MEM_H(corner * 4 + axis, at(scratch::textures)) = mix(MEM_H(axis, entry(textures, corner_texture, from)), MEM_H(axis, entry(textures, corner_texture, to)));
        for (int channel = 0; channel < 4; ++channel)
            MEM_B(corner * 4 + channel, at(scratch::colors)) = mix(MEM_BU(channel, entry(colors, corner_color, from)), MEM_BU(channel, entry(colors, corner_color, to)));
    };
    const auto read = [&](gpr point) {
        Projected words;
        for (size_t word = 0; word < words.size(); ++word) words[word] = MEM_W(int(word) * 4, point);
        return words;
    };
    AT_W(at(scratch::field)) = int32_t(at(scratch::model));
    MEM_W(ModelDraw::model, at(scratch::draw)) = int32_t(at(scratch::field));
    MEM_W(ModelDraw::points, at(scratch::draw)) = int32_t(at(scratch::points));
    MEM_W(model_polygons, at(scratch::model)) = int32_t(at(scratch::polygon));
    MEM_W(model_polygon_count, at(scratch::model)) = 1;
    MEM_W(model_textures, at(scratch::model)) = int32_t(at(scratch::textures));
    MEM_W(model_colors, at(scratch::model)) = int32_t(at(scratch::colors));
    wdc::guest::copy_words(rdram, at(scratch::polygon), polygon, polygon_bytes);
    for (int corner = 0; corner < 4; ++corner)
        for (int field : {corner_point, corner_texture, corner_color})
            MEM_H(field + corner * 2, at(scratch::polygon)) = corner < 3 ? corner : -1;

    // The neighbour runs along the edge the other way, from b to a. What lies
    // between has the corners b, a and the points from a on, and faces the viewer
    // just where it is a slit; where the two overlap it is turned away.
    Projected last = read(a);
    float last_part = 0;
    const Projected end = read(b);
    for (const auto& beside : edge.points) {
        const Place& place = course.places[beside.place];
        if (place.view != view) continue; // its section is not in the view
        set(0, end, 1);
        set(1, last, last_part);
        set(2, place.point, beside.part);
        frame.call(polygon_sort_into_buckets, at(scratch::draw), int32_t(globals::bucket_tails(rdram)),
            int32_t(SUB32(globals::bucket_count(rdram), 1)), section.materials);
        last = place.point;
        last_part = beside.part;
    }
}
}

void wdc::seams::begin_view(uint8_t* rdram) {
    ++view;
    const uint64_t key = course_key(rdram);
    if (key == course.key) return;
    course = {};
    course.key = key;
    each_section(rdram, [&](gpr section) {
        course.numbers.emplace(uint32_t(section), int(course.sections.size()));
        course.sections.push_back(uint32_t(section));
    });
    course.found = joins::find(read_course(rdram));
    course.places.resize(course.found.place_count);
    course.drawn.resize(course.sections.size());
    wdc::log(wdc::LogLevel::Debug, "[wdc] track joins: %zu sections, %zu shared points, %zu edges to fill\n",
        course.sections.size(), course.places.size(), course.found.edge_count);
}

void wdc::seams::join_points(uint8_t* rdram, gpr content) {
    const auto number = course.numbers.find(uint32_t(MEM_W(SectionContent::section, content)));
    if (number == course.numbers.end()) return;
    const gpr draw = MEM_W(SectionContent::draw, content), points = MEM_W(ModelDraw::points, draw);
    course.drawn[number->second] = {view, draw, gpr(MEM_W(SectionContent::materials, content)), MEM_W(SectionContent::drawn_detail, content)};
    for (const auto& [point, place] : course.found.sections[number->second].shared) {
        const gpr at = ADD32(points, point * point_bytes);
        Place& first = course.places[place];
        for (size_t word = 0; word < first.point.size(); ++word) {
            if (first.view == view) MEM_W(int(word) * 4, at) = first.point[word];
            else first.point[word] = MEM_W(int(word) * 4, at);
        }
        first.view = view;
    }
}

void wdc::seams::fill_edges(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, scratch::frame_bytes);
    constexpr int detail_flags = 0x7F00;
    const int32_t hidden = globals::hidden_faces(rdram);
    closing = true;
    for (size_t i = 0; i < course.drawn.size(); ++i) {
        const Drawn& section = course.drawn[i];
        if (section.view != view) continue;
        globals::hidden_faces(rdram) = (hidden & 0xFFFF & ~detail_flags) | section.detail;
        for (const auto& edge : course.found.sections[i].edges) fill_edge(rdram, frame, section, edge);
    }
    closing = false;
    globals::hidden_faces(rdram) = hidden;
}
