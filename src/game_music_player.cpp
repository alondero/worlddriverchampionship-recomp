#include "game_music.h"
#include "guest_code.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void music_unpack_pattern_row(uint8_t*, recomp_context*); // packed row: unpacks it, returns the next one
void music_tempo_hook_empty(uint8_t*, recomp_context*); // the tempo changed: nothing
void music_channel_set_volumes(uint8_t*, recomp_context*); // channel, volume 0 to 64: sets its voice's volumes
void music_channel_set_pitch_from_period(uint8_t*, recomp_context*); // channel, period: sets its voice's pitch
void music_channel_start_sample(uint8_t*, recomp_context*); // channel, sample, first sample: starts it
void music_channel_vibrato_tick(uint8_t*, recomp_context*); // channel: one tick of vibrato
void music_channel_slide_to_note_tick(uint8_t*, recomp_context*); // channel: one tick of a slide to a note
void music_run_tick_effects(uint8_t*, recomp_context*); // tick: the effects between two rows
void music_run_volume_column(uint8_t*, recomp_context*); // channel, volume column: its commands
void music_play_next_row(uint8_t*, recomp_context*); // plays the next row
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void do_break(uint32_t vram);
}

// The music player: a FastTracker II replay on Amiga periods. music_advance_tick()
// runs once per tick on the game thread, from the mixer. Channel n plays on
// voice n and writes the voice itself, not a pending half.
namespace {
using namespace wdc::music;

// A row's cell: note, instrument from 1, volume column less 0x10, effect, its
// parameter. 0 is an empty note, instrument and effect.
constexpr int cell_bytes = 5, cell_note = 0, cell_instrument = 1, cell_volume = 2, cell_effect = 3, cell_parameter = 4;
enum Effect {
    PortamentoUp = 0x1, PortamentoDown = 0x2, SlideToNote = 0x3, Vibrato = 0x4, SlideToNoteAndVolume = 0x5,
    VibratoAndVolume = 0x6, Tremolo = 0x7, SetPanning = 0x8, SampleOffset = 0x9, VolumeSlide = 0xA,
    JumpToOrder = 0xB, SetVolume = 0xC, PatternBreak = 0xD, Extended = 0xE, SetSpeed = 0xF, SetGlobalVolume = 0x10,
    Unknown16 = 0x16, // keeps the period, and has no other effect
};
enum ExtendedEffect { Retrigger = 0x9, CutNote = 0xC, DelayNote = 0xD, DelayPattern = 0xE };
constexpr int full_volume = 0x40, key_off = 0x85, highest_pitch = 0x38;

// Period = clock / rate: 8363 Hz at 1712, the period of the middle C.
constexpr int32_t clock_rate = 8363 * 1712;
constexpr uint32_t half_output_rate = 10999;        // of 22000 Hz, nearly

// "Unsupported E command\n" once for each of E1 to E8, EA and EB.
constexpr uint32_t unsupported_bytes = 0x18;

// The ROM spins after an error it cannot play past.
[[noreturn]] void spin(uint8_t* rdram) { for (;;) pause_self(rdram); }

struct Player {
    uint8_t* rdram;
    const Frame& frame;

    static gpr cell(int channel) { return ADD32(globals::music_row_cells, channel * cell_bytes); }
    int32_t field(int channel, int offset) const { return MEM_BU(offset, cell(channel)); }
    int32_t get_volume(int channel) const { return AT_B(bytes(globals::music_channel_volume.address, channel)); }

    // The sample an instrument plays for a note. Note 0 reads the byte before
    // the instrument's map.
    int32_t sample_for(int channel, int32_t pattern_note) const {
        const int32_t number = AT_B(bytes(globals::music_channel_instrument.address, channel));
        return AT_BU(address(globals::music_instruments.address + uint32_t(number) * instrument_bytes + uint32_t(pattern_note) - 1));
    }
    void take_sample_volume(int channel, int32_t sample) const {
        const gpr entry = sample_at(sample);
        AT_B(bytes(globals::music_channel_volume.address, channel)) = MEM_B(Sample::volume, entry);
        AT_H(halves(globals::music_channel_panning.address, channel)) = MEM_HU(Sample::pan, entry);
    }
    void apply_volume(int channel) const { frame.call(music_channel_set_volumes, channel, get_volume(channel)); }
    void apply_period(int channel, int32_t value) const { frame.call(music_channel_set_pitch_from_period, channel, value); }
    void start(int channel, int32_t sample) const {
        const bool offset = AT_BU(bytes(globals::music_channel_offset_given.address, channel)) != 0;
        frame.call(music_channel_start_sample, channel, sample, offset ? AT_HU(halves(globals::music_channel_sample_offset.address, channel)) : 0);
    }

    void read_note(int channel, int32_t pattern_note, int32_t sample) const {
        const gpr entry = sample_at(sample);
        AT_B(bytes(globals::music_channel_note.address, channel)) = pattern_note;
        const int32_t fine = MEM_B(Sample::finetune, entry); // of 128 per semitone
        const uint8_t sounding = MEM_B(Sample::relative_note, entry) + pattern_note;
        AT_B(bytes(globals::music_channel_real_note.address, channel)) = sounding;
        // Interpolates the table, in 32nds. For a negative finetune the ROM's
        // weight points away from the next entry.
        const int32_t weight = fine < 0 ? (-fine & 0xF) * -2 : (fine & 0xF) * 2;
        const gpr entries = address(globals::music_period_table.address + uint32_t(sounding % 12 * 8 + (fine >> 4)) * 2);
        AT_B(bytes(globals::music_channel_offset_given.address, channel)) = 0;
        AT_B(bytes(globals::unknown_C94BC.address, channel)) = 0; // purpose unknown, nothing reads it
        MEM_W(channel * 4, globals::music_channel_note_sample) = sample;
        AT_B(bytes(globals::music_channel_triggered.address, channel)) = 1;
        constexpr int next_entry = 2;
        const int32_t own = (MEM_H(next_entry, entries) * weight + AT_H(entries) * (0x20 - weight)) >> (sounding / 12);
        AT_H(halves(globals::music_channel_note_period.address, channel)) = own;
        const int32_t waves = AT_BU(bytes(globals::music_channel_waveforms.address, channel));
        if ((waves & 0xF) < 4) AT_B(bytes(globals::music_channel_vibrato_position.address, channel)) = 0;
        if (waves >> 4 < 4) AT_B(bytes(globals::music_channel_tremolo_position.address, channel)) = 0;
        const int32_t effect = field(channel, cell_effect);
        if (effect != SlideToNote && effect != SlideToNoteAndVolume && effect != Unknown16)
            AT_H(halves(globals::music_channel_period.address, channel)) = own;
    }
    // Returns false when the note waits for a later tick.
    bool read_extended(int channel, int command, int value) const {
        switch (command) {
        case DelayNote:
            AT_B(bytes(globals::music_channel_triggered.address, channel)) = 0;
            return false;
        case DelayPattern:
            globals::music_pattern_delay(rdram) = value;
            break;
        case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 0xA: case 0xB:
            frame.call(sdk_rmonPrintf_empty, address(rom_text::unsupported_e_command.address + (command - (command < 9 ? 1 : 2)) * unsupported_bytes));
            break;
        }
        return true;
    }
    void remember(uint32_t first, uint32_t second, int channel, int high, int low) const {
        if (high != 0) AT_B(bytes(first, channel)) = high;
        if (low != 0) AT_B(bytes(second, channel)) = low;
    }
};
}

// music_unpack_pattern_row(packed row): unpacks the six cells and returns the address
// of the next row. A first byte with bit 7 set tells which of the five fields
// follow, bit 0 the note; without it the byte is the note and all follow.
extern "C" void music_unpack_pattern_row(uint8_t* rdram, recomp_context* ctx) {
    gpr from = ctx->r4;
    wdc_require_guest_range(from, channels);
    const auto take = [&] {
        const uint8_t value = AT_BU(from);
        from = ADD32(from, 1);
        return value;
    };
    for (int channel = 0; channel < channels; ++channel) {
        const gpr cell = Player::cell(channel);
        const uint8_t first = take();
        const bool packed = (first & 0x80) != 0;
        MEM_B(cell_note, cell) = packed ? first & 1 ? take() : 0 : first;
        for (int field = cell_instrument; field < cell_bytes; ++field)
            MEM_B(field, cell) = !packed || first >> field & 1 ? take() : 0;
        MEM_B(cell_volume, cell) = MEM_BU(cell_volume, cell) - 0x10;
    }
    ctx->r2 = from;
}

// music_tempo_hook_empty(): called when the tempo changes. Does nothing: the mixer
// reads the tempo itself.
extern "C" void music_tempo_hook_empty(uint8_t*, recomp_context*) {
}

// music_channel_set_volumes(channel, volume): sets the voice's left and right volumes
// from the channel's, the song's and the player's volume and the panning.
extern "C" void music_channel_set_volumes(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4;
    wdc_require_guest_index(channel, channels);
    const int32_t pan = AT_HU(halves(globals::music_channel_panning.address, channel));
    const int32_t level = (((int32_t(ctx->r5) * globals::music_global_volume(rdram)) >> 6) * globals::music_volume(rdram)) >> 6;
    MEM_H(Voice::right, voice_at(channel)) = (pan * level) >> 8 << 9;
    MEM_H(Voice::left, voice_at(channel)) = ((0xFF - pan) * level) >> 8 << 9;
}

// music_channel_set_pitch_from_period(channel, period): sets the voice's 16.16 pitch, in samples
// per output sample at 22000 Hz.
extern "C" void music_channel_set_pitch_from_period(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4, value = ctx->r5;
    wdc_require_guest_index(channel, channels);
    if (value == 0) do_break(code::music_pitch);
    MEM_W(Voice::pitch, voice_at(channel)) = (uint32_t(clock_rate / value) << 15) / half_output_rate;
}

// music_channel_start_sample(channel, sample, first): starts the voice at the sample's
// beginning or, if `first` is not 0, at that sample. Coded data can only be
// entered with the decoder's state, two s16, which the module stores for every
// 256 samples. Without those the ROM reports it and hangs. Music never loops a
// sample, whatever its type.
extern "C" void music_channel_start_sample(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4, first = ctx->r6;
    wdc_require_guest_index(channel, channels);
    const Frame frame(rdram, ctx, 0x18);
    const gpr sample = sample_at(ctx->r5), voice = voice_at(channel);
    wdc_require_guest_range(sample, Sample::bytes, 4);
    int32_t state = 0;
    if (first != 0) {
        const gpr states = MEM_W(Sample::offset_states, sample);
        if (states == 0) {
            frame.call(sdk_rmonPrintf_empty, rom_text::error_no_sample_offset_table_for_sample_number, 0);
            frame.call(sdk_rmonPrintf_empty, rom_text::ord_number_row_number, globals::music_current_order(rdram), globals::music_current_row(rdram));
            spin(rdram);
        }
        constexpr int state_first = 0x0, state_second = 0x2;
        const gpr entry = ADD32(states, (first >> 7) * 2);
        state = int32_t(uint32_t(MEM_HU(state_first, entry)) << 16 | MEM_HU(state_second, entry));
    }
    MEM_W(Voice::position, voice) = first;
    MEM_H(Voice::fraction, voice) = 0;
    MEM_W(Voice::unknown_18, voice) = 0;
    MEM_H(Voice::unknown_20, voice) = 0;
    MEM_H(Voice::restart, voice) = 1;
    MEM_W(Voice::decoder_state, voice) = state;
    MEM_W(Voice::sample, voice) = sample;
    MEM_W(Voice::data, voice) = MEM_W(Sample::rom, sample);
    MEM_W(Voice::length, voice) = MEM_W(Sample::length, sample);
    MEM_W(Voice::loops, voice) = 0;
}

// music_channel_vibrato_tick(channel): bends the pitch around the channel's period, which
// it keeps, and moves on in the waveform: 0 and 3 sine, 1 ramp, 2 square. The
// position runs from -32 to 31 and its sign is the direction.
extern "C" void music_channel_vibrato_tick(uint8_t* rdram, recomp_context* ctx) {
    const uint8_t channel = ctx->r4;
    wdc_require_guest_index(channel, channels);
    const Frame frame(rdram, ctx, 0x28);
    const gpr position = bytes(globals::music_channel_vibrato_position.address, channel);
    const int32_t at = AT_B(position), step = at & 0x1F;
    int32_t wave = 0xFF;
    switch (AT_BU(bytes(globals::music_channel_waveforms.address, channel)) & 3) {
    case 0:
    case 3:
        wave = MEM_BU(step, globals::music_sine_table);
        break;
    case 1:
        wave = at < 0 ? 0xFF - step * 8 : step * 8;
        break;
    }
    const int32_t bend = ((wave * AT_BU(bytes(globals::music_channel_vibrato_depth.address, channel))) >> 7) * 4;
    const int32_t middle = AT_H(halves(globals::music_channel_period.address, channel));
    frame.call(music_channel_set_pitch_from_period, channel, at >= 0 ? middle + bend : middle - bend);
    AT_B(position) = AT_B(position) + AT_BU(bytes(globals::music_channel_vibrato_speed.address, channel));
    if (AT_B(position) >= 0x20) AT_B(position) = AT_B(position) - 0x40;
}

// music_channel_slide_to_note_tick(channel): moves the period towards the target note's.
extern "C" void music_channel_slide_to_note_tick(uint8_t* rdram, recomp_context* ctx) {
    const uint8_t channel = ctx->r4;
    wdc_require_guest_index(channel, channels);
    const Frame frame(rdram, ctx, 0x18);
    const gpr at = halves(globals::music_channel_period.address, channel);
    const int32_t target = AT_H(halves(globals::music_channel_slide_target.address, channel)), step = AT_BU(bytes(globals::music_channel_slide_speed.address, channel)) * 4;
    if (AT_H(at) < target) {
        AT_H(at) = AT_H(at) + step;
        if (AT_H(at) > target) AT_H(at) = target;
    }
    if (AT_H(at) > target) {
        AT_H(at) = AT_H(at) - step;
        if (AT_H(at) < target) AT_H(at) = target;
    }
    frame.call(music_channel_set_pitch_from_period, channel, AT_H(at));
}

// music_run_tick_effects(tick): the effects that act on the ticks between rows, for
// each channel that has had a note. Of the combined effects 5 and 6 and of
// tremolo nothing happens here, so they do not slide, bend or tremble.
extern "C" void music_run_tick_effects(uint8_t* rdram, recomp_context* ctx) {
    const uint8_t now = ctx->r4;
    const Frame frame(rdram, ctx, 0x68);
    const Player player{rdram, frame};
    for (int channel = 0; channel < channels; ++channel) {
        const gpr at = halves(globals::music_channel_period.address, channel);
        const int32_t before = AT_H(at);
        if (before == 0) continue;
        const int32_t parameter = player.field(channel, cell_parameter), high = parameter >> 4, low = parameter & 0xF;
        switch (player.field(channel, cell_effect)) {
        case PortamentoUp:
            AT_H(at) = before - parameter * 4;
            if (AT_H(at) < highest_pitch) AT_H(at) = highest_pitch;
            player.apply_period(channel, AT_H(at));
            break;
        case PortamentoDown:
            AT_H(at) = before + parameter * 4;
            player.apply_period(channel, AT_H(at));
            break;
        case SlideToNote:
            frame.call(music_channel_slide_to_note_tick, channel);
            break;
        case Vibrato:
            frame.call(music_channel_vibrato_tick, channel);
            break;
        case VolumeSlide: {
            const gpr level = bytes(globals::music_channel_volume.address, channel);
            AT_B(level) = AT_B(level) + high - low;
            if (AT_B(level) < 0) AT_B(level) = 0;
            if (AT_B(level) > full_volume) AT_B(level) = full_volume;
            player.apply_volume(channel);
            break;
        }
        case Extended:
            if (high == Retrigger && low != 0 && now % low == 0) {
                player.start(channel, player.sample_for(channel, AT_BU(bytes(globals::music_channel_note.address, channel))));
            } else if (high == CutNote && low == now) {
                AT_B(bytes(globals::music_channel_volume.address, channel)) = 0;
                frame.call(music_channel_set_volumes, channel, 0);
            } else if (high == DelayNote && low == now) {
                const int32_t sample = player.sample_for(channel, player.field(channel, cell_note));
                if (player.field(channel, cell_instrument) != 0) player.take_sample_volume(channel, sample);
                if (const int32_t column = player.field(channel, cell_volume); column <= full_volume)
                    AT_B(bytes(globals::music_channel_volume.address, channel)) = column;
                player.apply_period(channel, before);
                player.apply_volume(channel);
                player.start(channel, sample);
            }
            break;
        }
    }
}

// music_run_volume_column(channel, volume column): the column's commands, stored less
// 0x10. 0xB0 to 0xBF set the panning in 16 steps and 0xF0 to 0xFF, which an empty
// column gives, do nothing. The rest are only reported.
extern "C" void music_run_volume_column(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4;
    const uint8_t column = ctx->r5;
    wdc_require_guest_index(channel, channels);
    const Frame frame(rdram, ctx, 0x18);
    if ((column & 0xF0) == 0xB0) {
        AT_H(halves(globals::music_channel_panning.address, channel)) = (column & 0xF) * 0x10;
        Player{rdram, frame}.apply_volume(channel);
    } else if ((column & 0xF0) != 0xF0) {
        frame.call(sdk_rmonPrintf_empty, rom_text::unresolved_volume_command_number, column);
    }
}

// music_play_next_row(): unpacks and plays the next row: notes, volumes and the
// effects that act once. The samples start last, up to the last channel with a
// note.
extern "C" void music_play_next_row(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x70);
    const Player player{rdram, frame};
    int last_triggered = 0;
    bool broken = false;
    globals::music_next_row(rdram) = frame.call(music_unpack_pattern_row, globals::music_next_row(rdram));
    for (int channel = 0; channel < channels; ++channel) {
        const auto field = [&](int offset) { return player.field(channel, offset); };
        const int32_t high = field(cell_parameter) >> 4, low = field(cell_parameter) & 0xF;
        const int32_t given = field(cell_instrument), pattern_note = field(cell_note);
        if (given != 0) AT_B(bytes(globals::music_channel_instrument.address, channel)) = given - 1;
        const int32_t sample = player.sample_for(channel, pattern_note);
        if (given != 0 && !(field(cell_effect) == Extended && high == DelayNote)) player.take_sample_volume(channel, sample);
        if (pattern_note != 0) {
            player.read_note(channel, pattern_note, sample);
            last_triggered = channel;
        } else {
            AT_B(bytes(globals::music_channel_triggered.address, channel)) = 0;
        }
        if (const int32_t column = field(cell_volume); column <= full_volume) AT_B(bytes(globals::music_channel_volume.address, channel)) = column;
        else frame.call(music_run_volume_column, channel, column);
        if (field(cell_note) == key_off) AT_B(bytes(globals::music_channel_volume.address, channel)) = 0;

        bool starts_now = true;
        switch (const int32_t effect = field(cell_effect)) {
        case 0: // an arpeggio is not played
        case PortamentoUp: case PortamentoDown: case VibratoAndVolume: case VolumeSlide:
            break;
        case SetVolume:
            AT_B(bytes(globals::music_channel_volume.address, channel)) = field(cell_parameter);
            if (player.get_volume(channel) > full_volume) AT_B(bytes(globals::music_channel_volume.address, channel)) = full_volume;
            break;
        case SlideToNote:
            if (field(cell_parameter) != 0) AT_B(bytes(globals::music_channel_slide_speed.address, channel)) = field(cell_parameter);
            [[fallthrough]];
        case SlideToNoteAndVolume:
            AT_H(halves(globals::music_channel_slide_target.address, channel)) = AT_HU(halves(globals::music_channel_note_period.address, channel));
            AT_B(bytes(globals::music_channel_triggered.address, channel)) = 0;
            break;
        case Vibrato:
            player.remember(globals::music_channel_vibrato_speed.address, globals::music_channel_vibrato_depth.address, channel, high, low);
            break;
        case Tremolo:
            player.remember(globals::music_channel_tremolo_speed.address, globals::music_channel_tremolo_depth.address, channel, high, low);
            break;
        case SetPanning:
            AT_H(halves(globals::music_channel_panning.address, channel)) = field(cell_parameter);
            player.apply_volume(channel);
            break;
        case SampleOffset:
            if (field(cell_parameter) != 0) AT_H(halves(globals::music_channel_sample_offset.address, channel)) = field(cell_parameter) << 8;
            AT_B(bytes(globals::music_channel_offset_given.address, channel)) = 1;
            break;
        case JumpToOrder:
            globals::music_current_order(rdram) = field(cell_parameter);
            globals::music_current_row(rdram) = -1; // music_advance_tick counts it up to 0
            globals::music_next_row(rdram) = first_row(rdram, globals::music_current_order(rdram));
            break;
        case PatternBreak:
            // Only to row 0. Reading goes on where it is, so this works on a
            // pattern's last row, and the rows are then counted from 1.
            if (high != 0 || low != 0) {
                frame.call(sdk_rmonPrintf_empty, rom_text::error_pattern_break);
                spin(rdram);
            }
            globals::music_current_row(rdram) = 0;
            if (!broken) globals::music_current_order(rdram) = globals::music_current_order(rdram) + 1;
            broken = true;
            if (MEM_H(Song::orders, globals::music_song) < globals::music_current_order(rdram)) globals::music_current_order(rdram) = 0;
            break;
        case Extended:
            starts_now = player.read_extended(channel, high, low);
            break;
        case SetSpeed:
            if (field(cell_parameter) < 0x20) {
                globals::music_speed(rdram) = field(cell_parameter);
            } else {
                globals::music_tempo(rdram) = field(cell_parameter);
                frame.call(music_tempo_hook_empty);
            }
            break;
        case SetGlobalVolume:
            frame.call(sdk_rmonPrintf_empty, rom_text::global_volume_level_set);
            globals::music_global_volume(rdram) = field(cell_parameter);
            if (globals::music_global_volume(rdram) > full_volume) globals::music_global_volume(rdram) = full_volume;
            break;
        default:
            frame.call(sdk_rmonPrintf_empty, rom_text::not_covered_number_in_ord_number_row_number, effect, globals::music_current_order(rdram), globals::music_current_row(rdram));
            break;
        }
        if (!starts_now) continue;
        if (field(cell_effect) != Tremolo) player.apply_volume(channel);
        if (const int32_t value = AT_H(halves(globals::music_channel_period.address, channel)); value != 0) player.apply_period(channel, value);
    }
    for (int channel = 0; channel <= last_triggered; ++channel) {
        if (AT_BU(bytes(globals::music_channel_triggered.address, channel)) == 0) continue;
        player.start(channel, player.sample_for(channel, AT_BU(bytes(globals::music_channel_note.address, channel))));
    }
}

// music_advance_tick(): advances the song by one tick. A row lasts `speed` ticks
// and plays on the first. After a pattern's last row comes the next order, and
// after the song's last order its restart order.
extern "C" void music_advance_tick(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const uint16_t now = globals::music_tick(rdram) + 1;
    if (now < globals::music_speed(rdram)) {
        globals::music_tick(rdram) = now;
        frame.call(music_run_tick_effects, uint8_t(now));
        return;
    }
    globals::music_tick(rdram) = 0;
    const int32_t pattern = MEM_BU(Song::order_table + globals::music_current_order(rdram), globals::music_song);
    if (globals::music_current_row(rdram) == AT_HU(halves(globals::music_pattern_lengths.address, pattern))) {
        globals::music_current_order(rdram) = globals::music_current_order(rdram) + 1;
        if (globals::music_current_order(rdram) >= MEM_H(Song::orders, globals::music_song)) globals::music_current_order(rdram) = MEM_H(Song::restart, globals::music_song);
        globals::music_current_row(rdram) = 0;
        globals::music_next_row(rdram) = first_row(rdram, globals::music_current_order(rdram));
    }
    if (globals::music_pattern_delay(rdram) != 0) {
        globals::music_pattern_delay(rdram) = globals::music_pattern_delay(rdram) - 1;
        return;
    }
    frame.call(music_play_next_row);
    globals::music_current_row(rdram) = globals::music_current_row(rdram) + 1;
}
