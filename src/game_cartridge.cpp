#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void cartridge_next_request(uint8_t*, recomp_context*); // the next read's OSIoMesg, once one is free
void cartridge_wait_all_reads(uint8_t*, recomp_context*); // waits for every read
void cartridge_start_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0, keep cache: start a read
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: read
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void fault_note_failed_check(uint8_t*, recomp_context*); // text: keeps it for a crash report
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void zlib_uncompress(uint8_t*, recomp_context*); // out, s32 room and then bytes, source, bytes: zlib's uncompress
void osInvalDCache_recomp(uint8_t*, recomp_context*);
void osPiStartDma_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
}

// Reads from the cartridge, plain and packed. Reads go through a ring of 32
// messages; the thread at cartridge_event_thread_entry (src/game_threads.cpp) passes each finished
// one on to cartridge_reads_done. Game thread; fixed USA addresses.
//
// A packed file is two u32, its bytes in the cartridge and its bytes in RAM,
// then blocks. A block is a u32 length and that many bytes of zlib data, starts
// at an even address and unpacks to 16000 bytes; the last one may give fewer.
namespace {
using wdc::guest::argument;
using wdc::guest::address;
using wdc::guest::Frame;

constexpr uint32_t request_bytes = 0x18; // OSIoMesg[32]
constexpr int request_count = 32;
constexpr int largest_read = 0x1000;

// Reads put off until the frame is ready for them: up to 256.
constexpr int delayed_out = 0x00, delayed_start = 0x04, delayed_end = 0x08, delayed_length = 0x0C, delayed_keep = 0x10,
    delayed_bytes = 0x14;

// The two block buffers of a file unpacked at once lie above the heap; those
// for a file unpacked in steps are allocated by the menu.
constexpr int block_bytes = 16000;
constexpr int work_bytes = 0x20000;
constexpr int packed_bytes = 0x0, unpacked_bytes = 0x4, header_bytes = 8;
constexpr int block_length = 0x0, length_bytes = 4; // u32; cartridge_unpack_header then holds the block's

// What zlib may work in: from here to unpack_memory_end.
constexpr int memory_start = 0x0; // u32, 0 when nobody offers any

// A file unpacked over several calls.
constexpr int stream_source = 0x00, stream_out = 0x04; // stream_out is 0 until the first call
constexpr int stream_buffer = 0x08, stream_half = 0x0C, stream_packed = 0x10, stream_unpacked = 0x14,
    stream_left = 0x18, stream_length = 0x1C;

int32_t even(uint32_t bytes) { return (bytes + 1) & ~1u; }

void add_delayed(uint8_t* rdram, const recomp_context* ctx, bool keep_cache) {
    const gpr read = address(globals::cartridge_delayed_reads.address + uint32_t(globals::cartridge_delayed_count(rdram)) * delayed_bytes);
    MEM_W(delayed_out, read) = ctx->r4;
    MEM_W(delayed_start, read) = ctx->r5;
    MEM_W(delayed_end, read) = ctx->r6;
    MEM_W(delayed_length, read) = ctx->r7;
    MEM_W(delayed_keep, read) = keep_cache;
    globals::cartridge_delayed_count(rdram) = globals::cartridge_delayed_count(rdram) + 1;
}

void start_read(const Frame& frame, int32_t start, int32_t out, int32_t bytes) {
    const gpr request = frame.call(cartridge_next_request);
    frame.call(osPiStartDma_recomp, request, 0, 0, start, out, bytes, globals::cartridge_pi_events);
}

// `header` receives packed_bytes and unpacked_bytes.
void read_header(const Frame& frame, gpr header, int32_t file) {
    frame.call(cartridge_read, header, file, file + header_bytes, header_bytes);
}
}

// cartridge_next_request(): the message block for the next read. Waits for a read to
// finish while all 32 are under way.
extern "C" void cartridge_next_request(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (globals::cartridge_reads_outstanding(rdram) == request_count) frame.call(osRecvMesg_recomp, globals::cartridge_reads_done, 0, 1);
    else globals::cartridge_reads_outstanding(rdram) = globals::cartridge_reads_outstanding(rdram) + 1;
    globals::cartridge_reads_started(rdram) = globals::cartridge_reads_started(rdram) + 1;
    globals::cartridge_latest_request(rdram) = (globals::cartridge_latest_request(rdram) + 1) % request_count;
    ctx->r2 = address(globals::cartridge_requests.address + uint32_t(globals::cartridge_latest_request(rdram)) * request_bytes);
}

// cartridge_wait_all_reads(): waits until every read has finished.
extern "C" void cartridge_wait_all_reads(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    while (globals::cartridge_reads_outstanding(rdram) != 0) {
        frame.call(osRecvMesg_recomp, globals::cartridge_reads_done, 0, 1);
        globals::cartridge_reads_outstanding(rdram) = globals::cartridge_reads_outstanding(rdram) - 1;
    }
}

// cartridge_start_read(out, ROM start, ROM end, bytes, keep cache): starts a read
// and returns, in pieces of up to 4 KiB. 0 bytes reads up to `ROM end`, which is
// otherwise ignored. Unless told to keep it, drops `out` from the data cache.
extern "C" void cartridge_start_read(uint8_t* rdram, recomp_context* ctx) {
    int32_t out = ctx->r4, start = ctx->r5, bytes = ctx->r7;
    const int32_t end = ctx->r6, keep_cache = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x38);
    if (bytes == 0) bytes = end - start;
    if (bytes == 0) return;
    if (keep_cache == 0) frame.call(osInvalDCache_recomp, out, bytes);
    frame.call(profiler_start_span, 0, 0xFF, 0xFF, 0, rom_text::dma); // "DMA"
    for (; bytes > largest_read; bytes -= largest_read) {
        start_read(frame, start, out, largest_read);
        start += largest_read;
        out += largest_read;
    }
    start_read(frame, start, out, bytes);
}

// cartridge_start_delayed_reads(): starts the reads that were put off.
extern "C" void cartridge_start_delayed_reads(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    for (int32_t i = 0; i < globals::cartridge_delayed_count(rdram); ++i) {
        const gpr read = address(globals::cartridge_delayed_reads.address + uint32_t(i) * delayed_bytes);
        frame.call(cartridge_start_read, int32_t(MEM_W(delayed_out, read)), int32_t(MEM_W(delayed_start, read)),
                   int32_t(MEM_W(delayed_end, read)), int32_t(MEM_W(delayed_length, read)), int32_t(MEM_W(delayed_keep, read)));
    }
    globals::cartridge_delayed_count(rdram) = 0;
}

// cartridge_delay_read(out, ROM start, ROM end, bytes or 0): puts a read off until
// cartridge_start_delayed_reads. Nothing calls it.
extern "C" void cartridge_delay_read(uint8_t* rdram, recomp_context* ctx) {
    add_delayed(rdram, ctx, false);
}

// cartridge_delay_read_keep_cache(out, ROM start, ROM end, bytes or 0): the same, keeping the
// data cache. The track's animated data is read this way.
extern "C" void cartridge_delay_read_keep_cache(uint8_t* rdram, recomp_context* ctx) {
    add_delayed(rdram, ctx, true);
}

// cartridge_read(out, ROM start, ROM end, bytes or 0): reads and waits, for
// this read and all before it.
extern "C" void cartridge_read(uint8_t* rdram, recomp_context* ctx) {
    const int32_t out = ctx->r4, start = ctx->r5, end = ctx->r6, bytes = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(cartridge_start_read, out, start, end, bytes, 0);
    frame.call(cartridge_wait_all_reads);
}

// cartridge_unpacked_size(packed file): how many bytes it unpacks to.
extern "C" void cartridge_unpacked_size(uint8_t* rdram, recomp_context* ctx) {
    const int32_t file = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    read_header(frame, globals::cartridge_file_header, file);
    ctx->r2 = MEM_W(unpacked_bytes, globals::cartridge_file_header);
}

// cartridge_packed_size(packed file): how many bytes it takes in the cartridge, its
// header included. Nothing calls it.
extern "C" void cartridge_packed_size(uint8_t* rdram, recomp_context* ctx) {
    const int32_t file = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    read_header(frame, globals::cartridge_packed_header, file);
    ctx->r2 = MEM_W(packed_bytes, globals::cartridge_packed_header);
}

// unpack_stream_reset(stream, buffers): makes cartridge_unpack_file start on a new file.
// That call chooses the buffers itself, so the second argument has no effect.
extern "C" void unpack_stream_reset(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(stream_out, ctx->r4) = 0;
    MEM_W(stream_buffer, ctx->r4) = ctx->r5;
}

// unpack_offer_memory(start, bytes): the memory offered to zlib from now on.
extern "C" void unpack_offer_memory(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(memory_start, globals::unpack_memory) = ctx->r4;
    globals::unpack_memory_end(rdram) = MEM_W(memory_start, globals::unpack_memory) + int32_t(ctx->r5);
}

// unpack_place_fixed_buffers(top): takes the two fixed block buffers from below `top`
// and returns what is left.
extern "C" void unpack_place_fixed_buffers(uint8_t* rdram, recomp_context* ctx) {
    const int32_t buffers = ADD32(ctx->r4, -2 * block_bytes);
    globals::cartridge_fixed_buffers(rdram) = buffers;
    ctx->r2 = buffers;
}

// unpack_stream_allocate_buffers(): allocates the stream's two block buffers.
extern "C" void unpack_stream_allocate_buffers(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    globals::cartridge_stream_buffers(rdram) = frame.call(heap_allocate, 2 * block_bytes);
}

// unpack_stream_forget_buffers(): forgets them, when the heap they lay in is emptied.
extern "C" void unpack_stream_forget_buffers(uint8_t* rdram, recomp_context*) {
    globals::cartridge_stream_buffers(rdram) = 0;
}

// cartridge_unpack_file(out, packed file, stream or 0): unpacks a file. One buffer
// holds the block being unpacked while the next is read into the other.
//
// With a stream each call does one block and leaves the rest for later: the
// first call only starts a read, and the last one is over when stream_left, the
// packed bytes left, is 0. `out` and the file count for the first call only.
// No caller passes a stream: the car loader resets one for its incremental load
// and then unpacks the whole file all the same.
extern "C" void cartridge_unpack_file(uint8_t* rdram, recomp_context* ctx) {
    int32_t out = ctx->r4, source = ctx->r5;
    const gpr stream = ctx->r6;
    const bool in_steps = int32_t(stream) != 0;
    const Frame frame(rdram, ctx, 0x58);
    const gpr room = frame.local(0x48);
    if (globals::cartridge_fixed_buffers(rdram) == 0) frame.call(fault_note_failed_check, rom_text::call_to_loadcompresseddata_before_initsharedmemory);

    int32_t packed, unpacked, buffers, half;
    uint32_t left;
    bool first = false;
    if (in_steps && MEM_W(stream_out, stream) != 0) {
        source = MEM_W(stream_source, stream);
        out = MEM_W(stream_out, stream);
        left = MEM_W(stream_left, stream);
        packed = MEM_W(stream_packed, stream);
        unpacked = MEM_W(stream_unpacked, stream);
        buffers = MEM_W(stream_buffer, stream);
        half = MEM_W(stream_half, stream);
        MEM_W(block_length, globals::cartridge_unpack_header) = MEM_W(stream_length, stream);
    } else {
        read_header(frame, globals::cartridge_unpack_header, source);
        source += header_bytes;
        packed = MEM_W(packed_bytes, globals::cartridge_unpack_header);
        unpacked = MEM_W(unpacked_bytes, globals::cartridge_unpack_header);
        left = uint32_t(packed) - header_bytes;
        buffers = AT_W(in_steps ? globals::cartridge_stream_buffers : globals::cartridge_fixed_buffers);
        half = 0;
        first = true;
        MEM_W(block_length, globals::cartridge_unpack_header) = 0;
    }

    do {
        // The length of the block read last, 0 on the first pass.
        const uint32_t length = MEM_W(block_length, globals::cartridge_unpack_header);
        const uint32_t whole = (length + length_bytes + 1) & ~1u;
        if (whole < left) {
            source = even(source);
            frame.call(cartridge_read, globals::cartridge_unpack_header, source, source + length_bytes, length_bytes);
            source += length_bytes;
            frame.call(osInvalDCache_recomp, buffers + half, block_bytes);
            const gpr request = frame.call(cartridge_next_request);
            frame.call(osPiStartDma_recomp, request, 0, 0, source, buffers + half, even(MEM_W(block_length, globals::cartridge_unpack_header)), globals::cartridge_pi_events);
            source += even(MEM_W(block_length, globals::cartridge_unpack_header));
        } else {
            frame.call(cartridge_wait_all_reads);
        }
        half ^= block_bytes;
        if (first) {
            first = false;
            continue;
        }
        AT_W(room) = block_bytes;
        if (in_steps) {
            MEM_W(memory_start, globals::unpack_memory) = globals::scene_commands_start(rdram);
            globals::unpack_memory_end(rdram) = MEM_W(memory_start, globals::unpack_memory) + work_bytes;
        }
        frame.call(zlib_uncompress, out, room, buffers + half, int32_t(length));
        if (in_steps) {
            globals::unpack_memory_end(rdram) = 0;
            MEM_W(memory_start, globals::unpack_memory) = 0;
        }
        out += AT_W(room);
        left -= whole;
        if (left == 0) break;
    } while (!in_steps);

    if (!in_steps) return;
    MEM_W(stream_source, stream) = source;
    MEM_W(stream_out, stream) = out;
    MEM_W(stream_left, stream) = left;
    MEM_W(stream_packed, stream) = packed;
    MEM_W(stream_unpacked, stream) = unpacked;
    MEM_W(stream_half, stream) = half;
    MEM_W(stream_buffer, stream) = buffers;
    MEM_W(stream_length, stream) = MEM_W(block_length, globals::cartridge_unpack_header);
}
