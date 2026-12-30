#include "game_pak_steps.h"
#include "race_timebase.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

#include <initializer_list>

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // packed file: its unpacked bytes
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, stream or 0: unpack
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void pak_page_watch_controllers(uint8_t*, recomp_context*); // notes: look which controllers are connected
void pak_page_watch_accessories(uint8_t*, recomp_context*); // notes: look which ports have an accessory
void pak_page_draw_contents(uint8_t*, recomp_context*); // notes: draw the page
void pak_page_set_message(uint8_t*, recomp_context*); // notes, message: set it
void image_set_size_and_format(uint8_t*, recomp_context*); // image, width, height, format
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // image, palette
void image_get_texels(uint8_t*, recomp_context*); // image: its texels
void image_set_texels(uint8_t*, recomp_context*); // image, texels: set
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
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

constexpr int volume_scale = 7;

constexpr int pad_bytes = wdc::timebase::record_bytes;
constexpr int state_flags = 2, accessory_present = 1; // u8

void forget_paks(const NotesView& page) {
    uint8_t* const rdram = page.rdram;
    for (int port = 0; port < ports; ++port) {
        AT_W(entry(page.notes, Notes::accessory, port)) = NoAccessory;
        AT_W(entry(page.notes, Notes::found, port)) = NoPak;
    }
}
void clear_buffer(const NotesView& page) {
    uint8_t* const rdram = page.rdram;
    wdc_require_guest_range(globals::pak_request_buffer(rdram), game_note_bytes);
    for (int i = 0; i < game_note_bytes; ++i) MEM_B(i, globals::pak_request_buffer(rdram)) = 0;
}
void empty_slots(const NotesView& page) {
    uint8_t* const rdram = page.rdram;
    for (int slot = 0; slot < save_slots; ++slot) AT_W(entry(page.notes, Notes::slot_empty, slot)) = 1;
}
}

// pak_page_allocate_art(notes): allocates the page's images and the request's
// buffer, which holds the larger of the two notes.
extern "C" void pak_page_allocate_art(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const auto allocate = [&](int32_t bytes) { return frame.call(heap_allocate, bytes); };
    const auto give = [&](const Image& image, gpr texels) { frame.call(image_set_texels, ADD32(notes, image.field), texels); };
    const auto packed = [&](const Image& image) { give(image, allocate(frame.call(cartridge_unpacked_size, image.rom))); };
    give(bar, allocate(bar_bytes));
    for (const Image& picture : pictures) packed(picture);
    MEM_W(Page::palette, notes) = allocate(palette_bytes);
    packed(absent);
    globals::pak_request_buffer(rdram) = allocate(replay_note_bytes);
}

// pak_page_load_art(notes): loads the page's images.
extern "C" void pak_page_load_art(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const auto at = [&](const Image& image) { return ADD32(notes, image.field); };
    const auto unpack = [&](const Image& image) {
        frame.call(cartridge_unpack_file, frame.call(image_get_texels, at(image)), image.rom, 0);
    };
    const auto shape = [&](const Image& image, int format) {
        frame.call(image_set_size_and_format, at(image), image.width, image.height, format);
    };
    unpack(absent);
    frame.call(cartridge_read, frame.call(image_get_texels, at(bar)), bar_rom, bar_rom + bar_bytes, 0);
    for (const Image& picture : pictures) unpack(picture);
    frame.call(cartridge_read, MEM_W(Page::palette, notes), palette_rom, palette_rom + palette_bytes, 0);
    shape(absent, i4);
    frame.call(image_set_color, at(absent), 0, 0, 0);
    for (const Image& picture : pictures) {
        shape(picture, ci8);
        frame.call(image_set_palette, at(picture), MEM_W(Page::palette, notes));
    }
    shape(bar, i4);
    frame.call(image_set_color, at(bar), 0xFF, 0x9C, 0x19);
}

// pak_page_reset_first(notes): the first reset, after power on. Creates the two
// queues to the timing thread and sets the volumes from the settings.
extern "C" void pak_page_reset_first(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    const NotesView page{rdram, frame, notes};
    forget_paks(page);
    page.flag(Page::listed, false);
    MEM_W(Request::answer, globals::pak_request) = int32_t(globals::pak_answers);
    clear_buffer(page);
    frame.call(pak_page_watch_controllers, notes);
    frame.call(osCreateMesgQueue_recomp, globals::pak_requests, globals::pak_request_message, 1);
    frame.call(osCreateMesgQueue_recomp, globals::pak_answers, globals::pak_first_answer, 1);
    page.set(Page::port, 0);
    page.next(Idle);
    page.flag(Page::waiting, false);
    page.set(Page::scanned_port, 0);
    page.flag(Page::starting, false);
    page.flag(Page::records_only, false);
    for (int i = 0; i < Page::text_count; ++i) frame.call(text_set_small, text(notes, i), i, globals::pak_empty_text, 0);
    globals::music_volume(rdram) = uint32_t(MEM_W(layout::Options::music_volume, globals::options)) * volume_scale;
    globals::effects_volume(rdram) = uint32_t(MEM_W(layout::Options::effects_volume, globals::options)) * volume_scale;
    empty_slots(page);
}

// pak_page_load_has_ended(notes): whether loading has ended, also without a note.
extern "C" void pak_page_load_has_ended(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Page::load_done, ctx->r4);
}

// pak_page_save_has_ended(notes): whether saving has ended.
extern "C" void pak_page_save_has_ended(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Page::save_done, ctx->r4);
}

// pak_page_ports_with_accessory(notes): the ports with an accessory, one bit for each.
extern "C" void pak_page_ports_with_accessory(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(pak_page_watch_accessories, notes);
    frame.call(sdk_rmonPrintf_empty, rom_text::controllers_found_number, MEM_BU(Page::plugged, notes));
    ctx->r2 = MEM_BU(Page::plugged, notes);
}

// pak_page_open(notes): opens the page. It knows nothing about the paks and
// waits until pak_page_watch_accessories reports one.
extern "C" void pak_page_open(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    const NotesView page{rdram, frame, notes};
    for (int field : {Page::listed, Page::message, Page::plugged, Page::load_done, Page::save_done, Page::loading,
             Page::saving, Page::asking, Page::ghost, Page::records_only}) page.flag(field, false);
    for (int field : {Page::slot, Page::port, Page::retries}) page.set(field, 0);
    page.next(Idle);
    frame.call(pak_page_watch_controllers, notes);
    forget_paks(page);
    clear_buffer(page);
    empty_slots(page);
}

// pak_page_draw(notes): draws the page.
extern "C" void pak_page_draw(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(pak_page_draw_contents, ctx->r4);
}

// pak_page_watch_controllers(notes): looks which controllers are connected. A change
// starts the operation over.
extern "C" void pak_page_watch_controllers(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    for (int port = 0; port < ports; ++port) {
        const int connected = MEM_W(layout::PadRecord::no_controller + port * pad_bytes, globals::current_snapshot) == 0;
        const gpr known = ADD32(notes, Page::connected + port);
        if (AT_BU(known) == connected) continue;
        AT_B(known) = connected;
        MEM_B(Page::waiting, notes) = 0;
        MEM_W(Page::scanned_port, notes) = 0;
        MEM_W(Page::step, notes) = LookAtPaks;
    }
}

// pak_page_watch_accessories(notes): looks which ports have an accessory. A change
// starts the operation over and forgets what is known about that port. The
// message that there are no paks is only set while there were none before.
extern "C" void pak_page_watch_accessories(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const NotesView page{rdram, frame, notes};
    int plugged = 0;
    for (int port = 0; port < ports; ++port)
        if (MEM_BU(port * 4 + state_flags, globals::controller_states) & accessory_present) plugged |= 1 << port;
    if (plugged == 0 && !page.on(Page::plugged)) frame.call(pak_page_set_message, notes, int32_t(NoPaks));
    const int changed = MEM_BU(Page::plugged, notes) ^ plugged;
    page.flag(Page::waiting, false);
    if (changed == 0) return;
    for (int port = 0; port < ports; ++port) {
        if (!(changed & 1 << port)) continue;
        MEM_B(Page::pak_ready + port, notes) = 0;
        AT_W(entry(notes, Page::accessory, port)) = NoAccessory;
        AT_W(entry(notes, Page::found, port)) = NoPak;
        page.flag(Page::listed, false);
    }
    MEM_B(Page::plugged, notes) = plugged;
    page.next(LookAtPaks);
}
