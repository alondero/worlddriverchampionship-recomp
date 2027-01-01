#include "game_audio.h"
#include "game_audio_hooks.h"
#include "game_framerate.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"

extern "C" {
void music_advance_tick(uint8_t*, recomp_context*); // advances the music sequence
void voice_empty_idle_mix_plan(uint8_t*, recomp_context*); // empties the plan being filled next
void voice_find_sample_in_ram(uint8_t*, recomp_context*); // voice buffer, first byte, bytes: sample data in RAM
void voice_start_mix_block(uint8_t*, recomp_context*); // ring offset, samples: starts a block
void voice_add_to_mix_block(uint8_t*, recomp_context*); // voice, start, data, restart, state: block's voice
void voice_add_loop_second_part(uint8_t*, recomp_context*); // voice, start, data: block's second part of a loop
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// The two halves of the frame's audio: audio_update_voices_and_plan advances the voices and
// plans blocks of up to 128 samples, audio_build_commands turns a finished plan into
// BOSS audio commands. Game thread. The guest owns all state at fixed USA
// addresses.
namespace {
using wdc::guest::address;
using layout::Command;
using wdc::audio::LoopPart, wdc::audio::MixBlock, wdc::audio::MixPart, wdc::audio::Voice;

constexpr int voices = 10;
constexpr uint32_t block_bytes = MixBlock::bytes, plan_bytes = 40 * block_bytes;
constexpr int32_t ring_bytes = 0x4000;

gpr voice_at(int voice) { return address(globals::voice_halves.address + uint32_t(voice) * Voice::bytes); }

// A 16.16 sample position after `count` samples at a 16.16 pitch.
struct Cursor { uint32_t sample, fraction; };
Cursor advance(Cursor from, uint32_t rate, uint32_t count) {
    const uint32_t step = rate * count, sum = from.fraction + (step & 0xFFFF);
    return {from.sample + (step >> 16) + (sum >= 0x10000), sum & 0xFFFF};
}
uint32_t phase(Cursor at) { return at.fraction + ((at.sample & 0x1F) << 16); }

// Samples are coded 16 at a time in 9 bytes and fetched from an even 32.
struct Fetch { uint32_t first, bytes; };
Fetch fetch(uint32_t from, uint32_t to) {
    const uint32_t base = from & ~0x1Fu;
    return {(base >> 4) * 9, ((((to - base + 0x20) & 0xFFFE0) >> 4) * 9 + 7) & 0xFFF8};
}

// Samples until a voice passes its end, rounded up to four.
uint32_t samples_left(uint32_t left, uint32_t rate) {
    float step = float(int32_t(rate));
    if (int32_t(rate) < 0) step += 4294967296.0f;
    const float ratio = 65536.0f / step;
    const float count = (float(int32_t(left)) + 1.0f) * ratio;
    const int32_t rounded = TRUNC_W_S(count + 1.0f) + 3;
    return uint32_t(rounded < 4 ? 4 : rounded) & 0xFFFFC;
}

class Commands {
public:
    Commands(uint8_t* rdram, gpr at) : rdram_(rdram), at_(at) {}
    void add(uint32_t first, uint32_t second) {
        uint8_t* rdram = rdram_;
        MEM_W(Command::first, at_) = first;
        MEM_W(Command::second, at_) = second;
        at_ = ADD32(at_, Command::bytes);
    }
    gpr end() const { return at_; }

private:
    uint8_t* rdram_;
    gpr at_;
};
constexpr uint32_t physical(uint32_t at) { return at & 0xFFFFFF; }

// The command words, as the ROM's BOSS audio program takes them.
void load_samples(Commands& out, int32_t frames, uint32_t data) {
    const uint32_t lead = data & 7;
    out.add(lead << 12 | 0x24000000 | ((uint32_t(frames + 0x10) & 0xFFF0) >> 4) * 9 % 0x1000, physical(data - lead));
}
int32_t decoded_bytes(int32_t frames) { return ((frames & 0xFFE0) - 2) * 2; }
void save_state(Commands& out, int32_t bytes, uint32_t at) { out.add((uint32_t(bytes) & 0xFFF) | 0x26000000, at); }
void mix(Commands& out, uint32_t rate, uint32_t start, uint32_t samples) {
    out.add(physical(rate) | 0x1C000000, physical(start) | samples << 24);
}
void write_ring(Commands& out, int32_t bytes, uint32_t buffer, uint32_t offset) {
    out.add((uint32_t(bytes - 1) & 0x7FF) << 12 | 0x04800000 | buffer, physical(globals::output_ring.address + offset));
}
}

// audio_build_commands(commands): returns the end of the list. The
// audio is planned 30 times a second, so a picture between adds nothing.
extern "C" void audio_build_commands(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) {
        ctx->r2 = ctx->r4;
        return;
    }
    Commands out(rdram, ctx->r4);
    const wdc::guest::Frame frame(rdram, ctx, 0xE8);
    const uint32_t finished = globals::mix_plan_index(rdram);
    frame.call(voice_empty_idle_mix_plan);
    globals::mix_plan_index(rdram) = globals::mix_plan_index(rdram) ^ 1;
    const gpr blocks = address(globals::mix_plan_blocks.address + finished * 4);
    for (int32_t index = 0; index < int32_t(AT_W(blocks)); ++index) {
        const gpr block = address(globals::mix_plans.address + finished * plan_bytes + uint32_t(index) * block_bytes);
        wdc_require_guest_range(block, block_bytes, 4);
        const auto word = [&](int offset) { return uint32_t(MEM_W(offset, block)); };
        out.add(0x06000010, 0xC20);
        out.add(0x1E000000, 0);
        for (int voice = 0; voice < voices; ++voice) {
            const int part = MixBlock::parts + voice * MixPart::bytes, loop = MixBlock::loop_parts + voice * LoopPart::bytes;
            const uint32_t rate = word(part + MixPart::pitch);
            if (rate == 0) continue;
            const uint32_t looped = MEM_HU(loop + LoopPart::samples, block), first = MEM_HU(MixBlock::samples, block) - looped;
            const uint32_t voice_state = globals::mixer_voice_states.address + uint32_t(voice) * 8;
            const bool restarted = word(part + MixPart::restart) & 1;

            // Decode and mix up to the end of the block or of the sample.
            out.add(physical(word(part + MixPart::sample)) | 0x22000000, voice_state);
            out.add(0x06000904, word(part + MixPart::left)); // and right
            if (restarted) out.add(0x06000000, word(part + MixPart::decoder_state));
            int32_t frames = int32_t(first * rate + word(part + MixPart::start)) >> 16;
            load_samples(out, frames, word(part + MixPart::data));
            if (const int32_t bytes = decoded_bytes(frames); bytes > 0) save_state(out, bytes + 0x30, voice_state);
            else if (restarted) frame.call(sdk_rmonPrintf_empty, rom_text::fix_this_stupid_case_rob);
            mix(out, rate, word(part + MixPart::start), first);

            // Then the start of its loop, further into the mix buffer.
            if (looped == 0 || (MEM_W(Voice::loops, voice_at(voice)) & 1) == 0) continue;
            out.add(0x06000000, 0);
            out.add(0x06000010, first * 4 + 0xC20);
            frames = int32_t(looped * rate + word(loop + LoopPart::start)) >> 16;
            load_samples(out, frames, word(loop + LoopPart::data));
            if (const int32_t bytes = decoded_bytes(frames); bytes > 0) {
                save_state(out, bytes + 0x30, voice_state);
            } else {
                out.add(0x06000000, 0);
                save_state(out, 0, voice_state);
            }
            mix(out, rate, word(loop + LoopPart::start), looped);
            out.add(0x06000010, 0xC20);
        }

        // Copy the stereo block into the output ring, in two parts at its end.
        const int32_t bytes = int32_t(MEM_HU(MixBlock::samples, block)) * 4, offset = MEM_HU(MixBlock::ring_offset, block);
        if (offset + bytes <= ring_bytes) {
            write_ring(out, bytes, 0xC20, uint32_t(offset));
        } else if (offset >= ring_bytes) {
            write_ring(out, bytes, 0xC20, uint32_t(offset) % ring_bytes);
        } else {
            const int32_t before = ring_bytes - offset, after = bytes - before;
            write_ring(out, before, 0xC20, uint32_t(offset));
            if (after > 0) write_ring(out, after, uint32_t(before + 0xC20) & 0xFFF, 0);
        }
        for (int voice = 0; voice < voices; ++voice) MEM_W(MixBlock::parts + voice * MixPart::bytes + MixPart::pitch, block) = 0;
    }
    ctx->r2 = out.end();
}

// audio_update_voices_and_plan(ring offset, samples)
extern "C" void audio_update_voices_and_plan(uint8_t* rdram, recomp_context* ctx) {
    uint32_t offset = uint32_t(ctx->r4);
    int32_t samples = int32_t(ctx->r5);
    const wdc::guest::Frame frame(rdram, ctx, 0xA0);
    globals::mix_reads_started(rdram) = 0;
    if (globals::music_enabled(rdram) != 0) frame.call(music_advance_tick);

    // Stop one-shot voices that ran out, then take the pending updates.
    const auto exhausted = [&](gpr voice) {
        return (MEM_W(Voice::loops, voice) & 1) == 0 && uint32_t(MEM_W(Voice::position, voice)) >= uint32_t(MEM_W(Voice::length, voice));
    };
    for (int i = 0; i < voices; ++i)
        if (const gpr voice = voice_at(i); exhausted(voice)) MEM_W(Voice::pitch, voice) = 0;
    for (int i = 0; i < voices; ++i) {
        const gpr voice = voice_at(i);
        const int update = MEM_H(Voice::pending + Voice::merge, voice);
        if (update == 0) continue;
        if (update == -1) {
            for (int at = 0; at < Voice::half_bytes; at += 4) MEM_W(at, voice) = MEM_W(Voice::pending + at, voice);
            MEM_H(Voice::restart, voice) = 1;
            MEM_W(Voice::decoder_state, voice) = 0;
        } else if (update & 1) {
            // The ROM would revive a voice it has just stopped.
            const bool stopped = exhausted(voice) && wdc::audio::keeps_stopped(rdram, i);
            MEM_W(Voice::pitch, voice) = stopped ? 0 : MEM_W(Voice::pending + Voice::pitch, voice);
        }
        if (update & 2) {
            MEM_H(Voice::left, voice) = MEM_HU(Voice::pending + Voice::left, voice);
            MEM_H(Voice::right, voice) = MEM_HU(Voice::pending + Voice::right, voice);
        }
        MEM_H(Voice::pending + Voice::merge, voice) = 0;
    }
    wdc::audio::hooks::call(wdc::audio::hooks::step, rdram, samples);

    while (samples > 0) {
        const uint32_t count = samples > 0x80 ? 0x80 : uint32_t(samples);
        samples -= int32_t(count);
        frame.call(voice_start_mix_block, offset, count);
        offset += count * 4;
        for (int i = 0; i < voices; ++i) {
            const gpr voice = voice_at(i);
            const uint32_t rate = MEM_W(Voice::pitch, voice);
            if (rate == 0) continue;
            const auto cursor = [&] { return Cursor{uint32_t(MEM_W(Voice::position, voice)), MEM_HU(Voice::fraction, voice)}; };
            const auto move = [&](Cursor to) {
                MEM_W(Voice::position, voice) = to.sample;
                MEM_H(Voice::fraction, voice) = to.fraction;
            };
            const auto data = [&](Fetch part) {
                globals::sample_buffers(rdram) = int32_t(frame.call(voice_find_sample_in_ram, i * 2, part.first, part.bytes));
            };
            const auto play = [&](uint32_t start, Fetch part) {
                data(part);
                frame.call(voice_add_to_mix_block, i, start, int32_t(globals::sample_buffers(rdram)), int(MEM_H(Voice::restart, voice)),
                           int32_t(MEM_W(Voice::decoder_state, voice)));
            };

            const Cursor from = cursor();
            const uint32_t start = phase(from), end = MEM_W(Voice::length, voice);
            Cursor to = advance(from, rate, count);
            Fetch part = fetch(from.sample, to.sample);
            if (const uint32_t fit = end < to.sample ? samples_left(end - from.sample, rate) : count; fit < count) {
                // The sample ends inside this block.
                to = advance(from, rate, fit);
                part = fetch(from.sample, to.sample);
                play(start, part);
                move(to);
                const uint32_t filling = globals::mix_plan_index(rdram), rest = count - fit;
                const uint32_t block = AT_W(address(globals::mix_plan_blocks.address + filling * 4));
                MEM_H(MixBlock::loop_parts + i * LoopPart::bytes + LoopPart::samples, address(globals::mix_plans.address + filling * plan_bytes + block * block_bytes)) = rest;
                if (MEM_W(Voice::loops, voice) & 1) {
                    // Play the rest of the block from the loop's start.
                    const Cursor again{uint32_t(MEM_W(Voice::position, voice)) - uint32_t(MEM_W(Voice::length, voice)), MEM_HU(Voice::fraction, voice)};
                    MEM_W(Voice::position, voice) = again.sample;
                    to = advance(again, MEM_W(Voice::pitch, voice), rest);
                    data(fetch(again.sample, to.sample));
                    frame.call(voice_add_loop_second_part, i, phase(again), int32_t(globals::sample_buffers(rdram)));
                    move(to);
                    MEM_H(Voice::restart, voice) = 0;
                    continue;
                }
                if (uint32_t(MEM_W(Voice::position, voice)) >= uint32_t(MEM_W(Voice::length, voice))) {
                    move(to);
                    MEM_H(Voice::restart, voice) = 0;
                    continue;
                }
                // Rounding left it just short of the end: the ROM plays it again.
            }
            play(start, part);
            move(to);
            MEM_H(Voice::restart, voice) = 0;
        }
        const gpr blocks = address(globals::mix_plan_blocks.address + uint32_t(globals::mix_plan_index(rdram)) * 4);
        if (int32_t(AT_W(blocks)) < 0x27) AT_W(blocks) = AT_W(blocks) + 1;
    }
}
