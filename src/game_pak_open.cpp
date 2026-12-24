#include "game_pak_steps.h"
#include "race_timebase.h"

#include <initializer_list>

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: read
void func_800020B0(uint8_t*, recomp_context*); // packed file: its unpacked bytes
void func_80002200(uint8_t*, recomp_context*); // out, packed file, stream or 0: unpack
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void func_80061E90(uint8_t*, recomp_context*); // notes: look which controllers are connected
void func_80061F5C(uint8_t*, recomp_context*); // notes: look which ports have an accessory
void func_8006302C(uint8_t*, recomp_context*); // notes: draw the page
void func_80064DE8(uint8_t*, recomp_context*); // notes, message: set it
void func_8006C910(uint8_t*, recomp_context*); // image, width, height, format
void func_8006C9C4(uint8_t*, recomp_context*); // image, red, green, blue
void func_8006CA1C(uint8_t*, recomp_context*); // image, palette
void func_8006CA28(uint8_t*, recomp_context*); // image: its texels
void func_8006CA34(uint8_t*, recomp_context*); // image, texels: set
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*); // queue, messages, count
}

// The Controller Pak page's art, its reset, and the watch on the controllers
// and what is plugged into them. src/game_pak_operations.cpp has the work that
// follows. Game thread; a0 is the notes, menu + 0x2E4.
namespace {
using namespace wdc::pak_notes;
using wdc::guest::Frame;

// The art in the ROM. The bar is plain, the images are packed. The three
// pictures share one palette.
constexpr int32_t bar_rom = 0x9B27F0, bar_bytes = 0xA0, palette_rom = 0xA0E4C0, palette_bytes = 0x200;
constexpr int i4 = 1, ci8 = 4; // image formats
struct Image { int field; int32_t rom; int width, height; };
constexpr Image pictures[] = {
    {Page::controller_sprite, 0xA0E340, 32, 30},
    {Page::pak_sprite, 0xA0E6C0, 32, 18},
    {Page::rumble_sprite, 0xA0E730, 32, 21},
};
constexpr Image absent{Page::absent_sprite, 0xA0E290, 128, 10}; // black, over a missing controller
constexpr Image bar{Page::selection_sprite, bar_rom, 304, 1};   // gold, the frame of the selected controller

constexpr gpr settings = address(0x80099970); // s32 music, s32 effects, 0 to 9
constexpr gpr music_volume = address(0x800927A4), effects_volume = address(0x8009297C); // s32, 0 to 63
constexpr int volume_scale = 7;

constexpr gpr pads = address(wdc::timebase::current_snapshot);        // one for each port
constexpr int pad_bytes = wdc::timebase::record_bytes, pad_missing = 0x28; // s32
constexpr gpr port_states = address(0x800AAAD0); // OSContStatus[4], 4 bytes each
constexpr int state_flags = 2, accessory_present = 1; // u8

void forget_paks(const NotesView& page) {
    uint8_t* const rdram = page.rdram;
    for (int port = 0; port < ports; ++port) {
        MEM_W(0, entry(page.notes, Notes::accessory, port)) = NoAccessory;
        MEM_W(0, entry(page.notes, Notes::found, port)) = NoPak;
    }
}
void clear_buffer(const NotesView& page) {
    uint8_t* const rdram = page.rdram;
    wdc_require_guest_range(MEM_W(0, buffer), game_note_bytes);
    for (int i = 0; i < game_note_bytes; ++i) MEM_B(i, MEM_W(0, buffer)) = 0;
}
void empty_slots(const NotesView& page) {
    uint8_t* const rdram = page.rdram;
    for (int slot = 0; slot < save_slots; ++slot) MEM_W(0, entry(page.notes, Notes::slot_empty, slot)) = 1;
}
}

// USA func_80060660(notes): allocates the page's images and the request's
// buffer, which holds the larger of the two notes.
extern "C" void func_80060660(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const auto allocate = [&](int32_t bytes) { return frame.call(func_8003C9DC, bytes); };
    const auto give = [&](const Image& image, gpr texels) { frame.call(func_8006CA34, ADD32(notes, image.field), texels); };
    const auto packed = [&](const Image& image) { give(image, allocate(frame.call(func_800020B0, image.rom))); };
    give(bar, allocate(bar_bytes));
    for (const Image& picture : pictures) packed(picture);
    MEM_W(Page::palette, notes) = allocate(palette_bytes);
    packed(absent);
    MEM_W(0, buffer) = allocate(replay_note_bytes);
}

// USA func_80060754(notes): loads the page's images.
extern "C" void func_80060754(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const auto at = [&](const Image& image) { return ADD32(notes, image.field); };
    const auto unpack = [&](const Image& image) {
        frame.call(func_80002200, frame.call(func_8006CA28, at(image)), image.rom, 0);
    };
    const auto shape = [&](const Image& image, int format) {
        frame.call(func_8006C910, at(image), image.width, image.height, format);
    };
    unpack(absent);
    frame.call(func_80002060, frame.call(func_8006CA28, at(bar)), bar_rom, bar_rom + bar_bytes, 0);
    for (const Image& picture : pictures) unpack(picture);
    frame.call(func_80002060, MEM_W(Page::palette, notes), palette_rom, palette_rom + palette_bytes, 0);
    shape(absent, i4);
    frame.call(func_8006C9C4, at(absent), 0, 0, 0);
    for (const Image& picture : pictures) {
        shape(picture, ci8);
        frame.call(func_8006CA1C, at(picture), MEM_W(Page::palette, notes));
    }
    shape(bar, i4);
    frame.call(func_8006C9C4, at(bar), 0xFF, 0x9C, 0x19);
}

// USA func_800608EC(notes): the first reset, after power on. Creates the two
// queues to the timing thread and sets the volumes from the settings.
extern "C" void func_800608EC(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr request_message = address(0x800DF970), first_answer = address(0x800DF974); // the queues' memory
    constexpr gpr empty_text = address(0x800A03D0);
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    const NotesView page{rdram, frame, notes};
    forget_paks(page);
    page.flag(Page::listed, false);
    MEM_W(Request::answer, request) = int32_t(answer_queue);
    clear_buffer(page);
    frame.call(func_80061E90, notes);
    frame.call(osCreateMesgQueue_recomp, request_queue, request_message, 1);
    frame.call(osCreateMesgQueue_recomp, answer_queue, first_answer, 1);
    page.set(Page::port, 0);
    page.next(Idle);
    page.flag(Page::waiting, false);
    page.set(Page::scanned_port, 0);
    page.flag(Page::starting, false);
    page.flag(Page::records_only, false);
    for (int i = 0; i < Page::text_count; ++i) frame.call(func_80050BDC, text(notes, i), i, empty_text, 0);
    MEM_W(0, music_volume) = uint32_t(MEM_W(0, settings)) * volume_scale;
    MEM_W(0, effects_volume) = uint32_t(MEM_W(4, settings)) * volume_scale;
    empty_slots(page);
}

// USA func_80060A60(notes): whether loading has ended, also without a note.
extern "C" void func_80060A60(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Page::load_done, ctx->r4);
}

// USA func_80060A6C(notes): whether saving has ended.
extern "C" void func_80060A6C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Page::save_done, ctx->r4);
}

// USA func_80060A78(notes): the ports with an accessory, one bit for each.
extern "C" void func_80060A78(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr message = address(0x800A03D4); // "controllers found %d\n", although it counts accessories
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80061F5C, notes);
    frame.call(func_8006F63C, message, MEM_BU(Page::plugged, notes));
    ctx->r2 = MEM_BU(Page::plugged, notes);
}

// USA func_80060AB4(notes): opens the page. It knows nothing about the paks and
// waits until func_80061F5C reports one.
extern "C" void func_80060AB4(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    const NotesView page{rdram, frame, notes};
    for (int field : {Page::listed, Page::message, Page::plugged, Page::load_done, Page::save_done, Page::loading,
             Page::saving, Page::asking, Page::ghost, Page::records_only}) page.flag(field, false);
    for (int field : {Page::slot, Page::port, Page::retries}) page.set(field, 0);
    page.next(Idle);
    frame.call(func_80061E90, notes);
    forget_paks(page);
    clear_buffer(page);
    empty_slots(page);
}

// USA func_80061E6C(notes): draws the page.
extern "C" void func_80061E6C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006302C, ctx->r4);
}

// USA func_80061E90(notes): looks which controllers are connected. A change
// starts the operation over.
extern "C" void func_80061E90(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    for (int port = 0; port < ports; ++port) {
        const int connected = MEM_W(pad_missing + port * pad_bytes, pads) == 0;
        const gpr known = ADD32(notes, Page::connected + port);
        if (MEM_BU(0, known) == connected) continue;
        MEM_B(0, known) = connected;
        MEM_B(Page::waiting, notes) = 0;
        MEM_W(Page::scanned_port, notes) = 0;
        MEM_W(Page::step, notes) = LookAtPaks;
    }
}

// USA func_80061F5C(notes): looks which ports have an accessory. A change
// starts the operation over and forgets what is known about that port. The
// message that there are no paks is only set while there were none before.
extern "C" void func_80061F5C(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const NotesView page{rdram, frame, notes};
    int plugged = 0;
    for (int port = 0; port < ports; ++port)
        if (MEM_BU(port * 4 + state_flags, port_states) & accessory_present) plugged |= 1 << port;
    if (plugged == 0 && !page.on(Page::plugged)) frame.call(func_80064DE8, notes, int32_t(NoPaks));
    const int changed = MEM_BU(Page::plugged, notes) ^ plugged;
    page.flag(Page::waiting, false);
    if (changed == 0) return;
    for (int port = 0; port < ports; ++port) {
        if (!(changed & 1 << port)) continue;
        MEM_B(Page::pak_ready + port, notes) = 0;
        MEM_W(0, entry(notes, Page::accessory, port)) = NoAccessory;
        MEM_W(0, entry(notes, Page::found, port)) = NoPak;
        page.flag(Page::listed, false);
    }
    MEM_B(Page::plugged, notes) = plugged;
    page.next(LookAtPaks);
}
