#include "game_menu.h"
#include "guest_globals.h"

extern "C" {
void track_panel_load_venue_track(uint8_t*, recomp_context*); // page: load the track's picture and texts
void career_track_by_id(uint8_t*, recomp_context*); // career, index: track
}

// The track page's choice of layout within a venue. Venues 0 to 8 have six
// layouts and the last has four. Game thread; a0 is the page.
namespace {
using namespace wdc::menu;

struct TrackPage {
    static constexpr int layout = 0x588, layouts = 0x58C, venue = 0x594;
    static constexpr int slide = 0x5A8;                 // s32: 2 previous, 3 next
    static constexpr int has_previous = 0x5BB, has_next = 0x5BC; // u8
    static constexpr int bytes = 0x5C0;
    uint8_t* rdram;
    const Frame& frame;
    gpr page;

    int32_t get(int field) const { return MEM_W(field, page); }
    void set(int field, int32_t value) const { MEM_W(field, page) = value; }
    bool offered(int32_t index) const {
        return offers_track(rdram, frame, frame.call(career_track_by_id, globals::career, get(venue) * 6 + index));
    }
    // Keeps the layout within the venue's own.
    void clamp() const {
        set(layouts, get(venue) < 9 ? 6 : 4);
        if (get(layout) < 0) set(layout, 0);
        if (get(layout) >= get(layouts)) set(layout, get(layouts) - 1);
    }
};
}

// Shows a venue: its current layout if offered, or else the first that is.
extern "C" void track_panel_show_venue(uint8_t* rdram, recomp_context* ctx) {
    const gpr page = ctx->r4;
    wdc_require_guest_range(page, TrackPage::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const TrackPage tracks{rdram, frame, page};
    using T = TrackPage;
    tracks.clamp();
    if (!tracks.offered(tracks.get(T::layout))) {
        tracks.set(T::layout, 0);
        while (tracks.get(T::layout) < tracks.get(T::layouts) && !tracks.offered(tracks.get(T::layout)))
            tracks.set(T::layout, tracks.get(T::layout) + 1);
        if (tracks.get(T::layout) >= tracks.get(T::layouts)) tracks.set(T::layout, 0);
    }
    MEM_B(T::has_previous, page) = 0;
    MEM_B(T::has_next, page) = 0;
    for (int32_t i = 0; i < tracks.get(T::layout); ++i)
        if (tracks.offered(i)) MEM_B(T::has_previous, page) = 1;
    for (int32_t i = tracks.get(T::layout) + 1; i < tracks.get(T::layouts); ++i)
        if (tracks.offered(i)) MEM_B(T::has_next, page) = 1;
    frame.call(track_panel_load_venue_track, page);
}

// Moves to the nearest offered layout before (a1 nonzero) or after this one.
extern "C" void track_panel_change_layout(uint8_t* rdram, recomp_context* ctx) {
    const gpr page = ctx->r4;
    const bool back = (ctx->r5 & 0xFF) != 0;
    wdc_require_guest_range(page, TrackPage::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const TrackPage tracks{rdram, frame, page};
    using T = TrackPage;
    tracks.clamp();
    const int32_t before = tracks.get(T::layout);
    const auto inside = [&] { return tracks.get(T::layout) >= 0 && tracks.get(T::layout) < tracks.get(T::layouts); };
    do tracks.set(T::layout, tracks.get(T::layout) + (back ? -1 : 1));
    while (inside() && !tracks.offered(tracks.get(T::layout)));
    if (!inside()) tracks.set(T::layout, before);
    if (tracks.get(T::layout) != before) tracks.set(T::slide, back ? 2 : 3);
}
