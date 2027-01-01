// Host-only: decides which pictures of a race RT64 copies back to RDRAM. The copy
// draws the picture a second time and makes the CPU wait for the GPU, and only the
// glows of the sun and of car lights look at it (src/game_glow.cpp). Game thread.
// tests/test_picture_readback.cpp.
#pragma once

namespace wdc::render {
class PictureReadback {
public:
    enum class Last {
        kept,      // on the GPU; what was counted before still holds
        read,      // in RDRAM
        no_lights, // it would have been read, but no light was marked in it
    };
    // The race begins to draw at the display's rate, or its memory was replaced.
    // RT64 looks for changed frame buffers after a copy, so the next pictures
    // that count are copied whatever is in them.
    void restart() {
        last_ = Last::kept;
        always_ = settling;
    }
    // `counts`: the picture is the first of a sample. Others are never copied.
    void begin(bool counts) {
        counts_ = counts;
        wanted_ = counts && always_ > 0;
        if (wanted_) --always_;
    }
    // A light's mark was drawn into the picture.
    void light_marked() { wanted_ = counts_; }
    // Final once the picture's drawing task is submitted.
    bool wanted() const { return wanted_; }
    void finish() { last_ = wanted_ ? Last::read : counts_ ? Last::no_lights : Last::kept; }
    Last last() const { return last_; }

private:
    static constexpr int settling = 15; // half a second of samples
    Last last_ = Last::kept;
    int always_ = settling;
    bool counts_ = false, wanted_ = false;
};
}
