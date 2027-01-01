#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

// Finds where the meshes of a course's sections join. Pure host code.
namespace wdc::track_joins {
using Point = std::array<int32_t, 3>; // in the world, 1/32 metre

struct Section {
    std::vector<Point> points;
    std::vector<std::array<int, 4>> polygons; // points; the fourth is -1 in a triangle, all are in one to ignore
};

// Edges belong together when they run side by side within this, in 1/32 metre.
// Points are rounded to whole units, which puts one up to 0.87 off its place.
inline constexpr float reach = 2.0f;

struct Beside { uint32_t place; float part; };    // a point beside an edge, and how far along it is, 0 to 1
struct Edge { int polygon, corner; std::vector<Beside> points; }; // from `corner` to the next; points in order
struct SectionJoins {
    std::vector<std::pair<int, uint32_t>> shared; // point of the model, place: those in other sections or beside an edge
    std::vector<Edge> edges;
};
// A place is a point of the world that several sections or edges need.
struct Joins {
    std::vector<SectionJoins> sections;
    size_t place_count = 0, edge_count = 0;
};
Joins find(const std::vector<Section>& sections);
}
