#undef NDEBUG
#include "picture_readback.h"
#include <cassert>
#include <cstdio>

// Which pictures of a race are copied back to RDRAM: those that begin a sample and
// have a light's mark in them, and all that begin a sample right after a start.
using wdc::render::PictureReadback;
using Last = PictureReadback::Last;

namespace {
Last picture(PictureReadback& readback, bool counts, int marks) {
    readback.begin(counts);
    for (int i = 0; i < marks; ++i) readback.light_marked();
    const bool wanted = readback.wanted();
    readback.finish();
    assert(wanted == (readback.last() == Last::read));
    return readback.last();
}
// Pictures until one that begins a sample is not copied without a mark.
int settle(PictureReadback& readback) {
    int copies = 0;
    while (picture(readback, true, 0) == Last::read) assert(++copies < 100);
    return copies;
}
}

int main() {
    PictureReadback readback;
    assert(readback.last() == Last::kept);
    // Right after the start the pictures in between do not use up the copies.
    for (int i = 0; i < 100; ++i) assert(picture(readback, false, 1) == Last::kept);
    const int copies = settle(readback);
    assert(copies >= 2);

    assert(picture(readback, true, 1) == Last::read);
    assert(picture(readback, false, 0) == Last::kept);
    assert(picture(readback, false, 3) == Last::kept); // a mark alone is not enough
    assert(picture(readback, true, 0) == Last::no_lights);
    assert(picture(readback, true, 5) == Last::read);

    // A restored race starts over, and has nothing to count yet.
    readback.restart();
    assert(readback.last() == Last::kept);
    assert(settle(readback) == copies);
    std::puts("picture readback passed");
}
