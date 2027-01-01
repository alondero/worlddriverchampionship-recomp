#pragma once
#include "game_polygons.h"
#include "game_visibility.h"

// Closes the joins of the track's surface on screen. The sections of a course
// share the points of their joins exactly, on a grid of 1/32 metre, but three
// things open slits there that the N64's picture hid and a larger one shows:
//
// - Each section is projected with its own matrix, so a shared point can land a
//   quarter pixel apart in two sections. All now use the first one's.
// - Where a long edge meets several short ones, a point between its ends is not
//   quite on it once it is rounded. A thin triangle fills what is between.
// - The ROM leaves out faces that are tiny on screen, distant strips of road
//   among them. Those of a section are all drawn while `closing` is set.
//
// Game thread, second pass of a scene. Guest memory is only read, except for
// the projected points of the frame, which the RSP has finished with.
namespace wdc::seams {
inline bool closing = false; // the polygons being added are the track's surface
// For shows(): what to do with a tiny face of the track, its objects or the sky.
inline polygon::Tiny tiny_track_faces() {
    return closing ? polygon::Tiny::DrawSurface : polygon::tiny_faces(visibility::small_track_faces());
}

// A view's sections start. Finds the joins when another course is loaded.
void begin_view(uint8_t* rdram);
// A section's points are projected and about to be used. `content` is its
// node's layout::SectionContent.
void join_points(uint8_t* rdram, gpr content);
// All sections of the view are in the buckets: adds what fills their edges.
void fill_edges(uint8_t* rdram, recomp_context* ctx);
}
