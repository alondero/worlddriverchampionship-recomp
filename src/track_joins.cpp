#include "track_joins.h"
#include <algorithm>
#include <cmath>

namespace wdc::track_joins {
namespace {
struct Hash {
    size_t operator()(const Point& p) const {
        uint64_t h = 0;
        for (const int32_t v : p) h = (h ^ uint32_t(v)) * 0x9E3779B97F4A7C15u, h ^= h >> 29;
        return size_t(h);
    }
};
struct Span { int from, to; };                    // vertices
struct Owner { int section, polygon, corner; };
struct OwnedEdge { Span span; Owner owner; };

double length(const Point& a, const Point& b) { return std::hypot(double(b[0]) - a[0], double(b[1]) - a[1], double(b[2]) - a[2]); }

// Where the nearest place on a-b to p is, 0 to 1, or -1 when it is out of reach.
double beside(const Point& a, const Point& b, const Point& p) {
    double along = 0, squared = 0;
    for (int i = 0; i < 3; ++i) {
        const double side = double(b[i]) - a[i];
        along += side * (double(p[i]) - a[i]);
        squared += side * side;
    }
    const double part = std::clamp(along / squared, 0.0, 1.0);
    double distance = 0;
    for (int i = 0; i < 3; ++i) {
        const double off = double(p[i]) - (a[i] + (double(b[i]) - a[i]) * part);
        distance += off * off;
    }
    return distance <= double(reach) * reach ? part : -1;
}
}

Joins find(const std::vector<Section>& sections) {
    Joins joins;
    joins.sections.resize(sections.size());

    // The same point of the world is one vertex.
    std::unordered_map<Point, int, Hash> numbers;
    std::vector<Point> vertices;
    struct Use { int section, point; };
    std::vector<std::vector<Use>> uses;
    std::unordered_map<uint64_t, OwnedEdge> edges; // with the first polygon that has it
    for (int s = 0; s < int(sections.size()); ++s) {
        const Section& section = sections[s];
        std::vector<int> vertex(section.points.size(), -1);
        for (int p = 0; p < int(section.polygons.size()); ++p) {
            const auto& polygon = section.polygons[p];
            if (polygon[0] < 0) continue;
            const int corners = polygon[3] < 0 ? 3 : 4;
            for (int i = 0; i < corners; ++i) {
                int& number = vertex[polygon[i]];
                if (number >= 0) continue;
                const Point& place = section.points[polygon[i]];
                number = numbers.emplace(place, int(vertices.size())).first->second;
                if (number == int(vertices.size())) {
                    vertices.push_back(place);
                    uses.emplace_back();
                }
                uses[number].push_back({s, polygon[i]});
            }
            for (int i = 0; i < corners; ++i) {
                const Span span{vertex[polygon[i]], vertex[polygon[(i + 1) % corners]]};
                if (span.from == span.to) continue;
                const auto [low, high] = std::minmax(span.from, span.to);
                edges.try_emplace(uint64_t(low) << 32 | uint32_t(high), OwnedEdge{span, {s, p, i}});
            }
        }
    }

    std::vector<uint32_t> place(vertices.size(), ~0u);
    const auto take_place = [&](int vertex) {
        if (place[vertex] == ~0u) {
            place[vertex] = uint32_t(joins.place_count++);
            for (const auto& use : uses[vertex]) joins.sections[use.section].shared.emplace_back(use.point, place[vertex]);
        }
        return place[vertex];
    };
    for (int v = 0; v < int(vertices.size()); ++v)
        if (std::any_of(uses[v].begin(), uses[v].end(), [&](const Use& use) { return use.section != uses[v][0].section; })) take_place(v);

    // Also those that two polygons have: many faces are there twice, back to back
    // or one over the other, so that does not mean the surface goes on.
    std::vector<OwnedEdge> ordered;
    for (const auto& [key, edge] : edges) ordered.push_back(edge);
    std::sort(ordered.begin(), ordered.end(), [](const OwnedEdge& a, const OwnedEdge& b) {
        return std::array{a.owner.section, a.owner.polygon, a.owner.corner} < std::array{b.owner.section, b.owner.polygon, b.owner.corner};
    });
    std::vector<std::vector<int>> others(vertices.size()); // the far ends of the edges at a vertex
    constexpr int cell = 256;
    const auto cell_of = [](double x, double y, double z) {
        return Point{int32_t(std::floor(x / cell)), int32_t(std::floor(y / cell)), int32_t(std::floor(z / cell))};
    };
    std::unordered_map<Point, std::vector<int>, Hash> cells;
    for (const auto& edge : ordered) {
        for (const auto& [one, other] : {std::pair{edge.span.from, edge.span.to}, std::pair{edge.span.to, edge.span.from}}) {
            if (others[one].empty()) cells[cell_of(vertices[one][0], vertices[one][1], vertices[one][2])].push_back(one);
            others[one].push_back(other);
        }
    }

    std::vector<int> seen(vertices.size(), -1);
    for (int e = 0; e < int(ordered.size()); ++e) {
        const auto& [span, owner] = ordered[e];
        const Point &a = vertices[span.from], &b = vertices[span.to];
        const double edge_length = length(a, b);
        std::vector<std::pair<double, int>> found;
        const auto consider = [&](int v) {
            if (seen[v] == e || v == span.from || v == span.to) return;
            seen[v] = e;
            const double part = beside(a, b, vertices[v]);
            if (part < 0) return;
            // One of its edges must run along this one, not only touch it.
            for (const int other : others[v]) {
                double together = 0; // how much of this edge
                if (const double end = beside(a, b, vertices[other]); end >= 0) together = std::abs(end - part);
                else // it may go on past an end of this one
                    for (const auto& [tip, end] : {std::pair{&a, 0.0}, std::pair{&b, 1.0}})
                        if (beside(vertices[v], vertices[other], *tip) >= 0) together = std::max(together, std::abs(end - part));
                if (together * edge_length <= reach) continue;
                found.emplace_back(part, v);
                return;
            }
        };
        const int steps = int(edge_length / cell) + 1;
        for (int step = 0; step <= steps; ++step) {
            const auto at = [&](int i) { return a[i] + (double(b[i]) - a[i]) * step / steps; };
            const Point middle = cell_of(at(0), at(1), at(2));
            for (int x = -1; x <= 1; ++x)
                for (int y = -1; y <= 1; ++y)
                    for (int z = -1; z <= 1; ++z)
                        if (const auto near = cells.find({middle[0] + x, middle[1] + y, middle[2] + z}); near != cells.end())
                            for (const int v : near->second) consider(v);
        }
        if (found.empty()) continue;
        std::sort(found.begin(), found.end());
        Edge edge{owner.polygon, owner.corner, {}};
        for (const auto& [part, v] : found) edge.points.push_back({take_place(v), float(part)});
        joins.sections[owner.section].edges.push_back(std::move(edge));
        ++joins.edge_count;
    }
    return joins;
}
}
