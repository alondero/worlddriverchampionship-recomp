#include "guest_call.h"

extern "C" {
void func_80000470(uint8_t*, recomp_context*); // the next read's OSIoMesg, once one is free
void func_8000053C(uint8_t*, recomp_context*); // waits for every read
void func_80001DC0(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0, keep cache: start a read
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: read
void func_8002AC60(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void func_8003C8A8(uint8_t*, recomp_context*); // text: stops the game with an error
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_800405C0(uint8_t*, recomp_context*); // out, s32 room and then bytes, source, bytes: zlib's uncompress
void osInvalDCache_recomp(uint8_t*, recomp_context*);
void osPiStartDma_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
}

// Reads from the cartridge, plain and packed. Reads go through a ring of 32
// messages; the thread at 80001930 (src/game_threads.cpp) passes each finished
// one on to `reads_done`. Game thread; fixed USA addresses.
//
// A packed file is two u32, its bytes in the cartridge and its bytes in RAM,
// then blocks. A block is a u32 length and that many bytes of zlib data, starts
// at an even address and unpacks to 16000 bytes; the last one may give fewer.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr uint32_t requests = 0x800AA618, request_bytes = 0x18; // OSIoMesg[32]
constexpr int request_count = 32;
constexpr gpr latest_request = address(0x8007D724), outstanding = address(0x8007D728); // s32
constexpr gpr reads_started = address(0x8007D72C);                                     // s32, compared with 8007D730
constexpr gpr reads_finished = address(0x800AA580), reads_done = address(0x800A90E8);  // queues
constexpr int largest_read = 0x1000;

// Reads put off until the frame is ready for them: up to 256.
constexpr uint32_t delayed = 0x800A9100;
constexpr gpr delayed_count = address(0x8007D85C); // s32
constexpr int delayed_out = 0x00, delayed_start = 0x04, delayed_end = 0x08, delayed_length = 0x0C, delayed_keep = 0x10,
    delayed_bytes = 0x14;

// The two block buffers of a file unpacked at once lie above the heap; those
// for a file unpacked in steps are allocated by the menu.
constexpr gpr fixed_buffers = address(0x8007D860), stream_buffers = address(0x8007D864);
constexpr int block_bytes = 16000;
constexpr gpr work_start = address(0x800C81D0), work_end = address(0x800C81D4); // zlib's memory
constexpr gpr free_commands = address(0x8007ED50); // the display list arena
constexpr int work_bytes = 0x20000;
constexpr gpr unpack_header = address(0x800AB258); // packed bytes; then the length of the block being read
constexpr int packed_bytes = 0x0, unpacked_bytes = 0x4, header_bytes = 8, length_bytes = 4;

// A file unpacked over several calls.
constexpr int stream_source = 0x00, stream_out = 0x04; // stream_out is 0 until the first call
constexpr int stream_buffer = 0x08, stream_half = 0x0C, stream_packed = 0x10, stream_unpacked = 0x14,
    stream_left = 0x18, stream_length = 0x1C;

int32_t even(uint32_t bytes) { return (bytes + 1) & ~1u; }

void add_delayed(uint8_t* rdram, const recomp_context* ctx, bool keep_cache) {
    const gpr read = address(delayed + uint32_t(MEM_W(0, delayed_count)) * delayed_bytes);
    MEM_W(delayed_out, read) = ctx->r4;
    MEM_W(delayed_start, read) = ctx->r5;
    MEM_W(delayed_end, read) = ctx->r6;
    MEM_W(delayed_length, read) = ctx->r7;
    MEM_W(delayed_keep, read) = keep_cache;
    MEM_W(0, delayed_count) = MEM_W(0, delayed_count) + 1;
}

void start_read(const Frame& frame, int32_t start, int32_t out, int32_t bytes) {
    const gpr request = frame.call(func_80000470);
    frame.call(osPiStartDma_recomp, request, 0, 0, start, out, bytes, reads_finished);
}

// `header` + 0 receives the packed size, + 4 the unpacked one.
void read_header(const Frame& frame, gpr header, int32_t file) {
    frame.call(func_80002060, header, file, file + header_bytes, header_bytes);
}
}

// USA func_80000470(): the message block for the next read. Waits for a read to
// finish while all 32 are under way.
extern "C" void func_80000470(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0, outstanding) == request_count) frame.call(osRecvMesg_recomp, reads_done, 0, 1);
    else MEM_W(0, outstanding) = MEM_W(0, outstanding) + 1;
    MEM_W(0, reads_started) = MEM_W(0, reads_started) + 1;
    MEM_W(0, latest_request) = (MEM_W(0, latest_request) + 1) % request_count;
    ctx->r2 = address(requests + uint32_t(MEM_W(0, latest_request)) * request_bytes);
}

// USA func_8000053C(): waits until every read has finished.
extern "C" void func_8000053C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    while (MEM_W(0, outstanding) != 0) {
        frame.call(osRecvMesg_recomp, reads_done, 0, 1);
        MEM_W(0, outstanding) = MEM_W(0, outstanding) - 1;
    }
}

// USA func_80001DC0(out, ROM start, ROM end, bytes, keep cache): starts a read
// and returns, in pieces of up to 4 KiB. 0 bytes reads up to `ROM end`, which is
// otherwise ignored. Unless told to keep it, drops `out` from the data cache.
extern "C" void func_80001DC0(uint8_t* rdram, recomp_context* ctx) {
    int32_t out = ctx->r4, start = ctx->r5, bytes = ctx->r7;
    const int32_t end = ctx->r6, keep_cache = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x38);
    if (bytes == 0) bytes = end - start;
    if (bytes == 0) return;
    if (keep_cache == 0) frame.call(osInvalDCache_recomp, out, bytes);
    frame.call(func_8002AC60, 0, 0xFF, 0xFF, 0, address(0x8009A080)); // "DMA"
    for (; bytes > largest_read; bytes -= largest_read) {
        start_read(frame, start, out, largest_read);
        start += largest_read;
        out += largest_read;
    }
    start_read(frame, start, out, bytes);
}

// USA func_80001F1C(): starts the reads that were put off.
extern "C" void func_80001F1C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    for (int32_t i = 0; i < MEM_W(0, delayed_count); ++i) {
        const gpr read = address(delayed + uint32_t(i) * delayed_bytes);
        frame.call(func_80001DC0, int32_t(MEM_W(delayed_out, read)), int32_t(MEM_W(delayed_start, read)),
                   int32_t(MEM_W(delayed_end, read)), int32_t(MEM_W(delayed_length, read)), int32_t(MEM_W(delayed_keep, read)));
    }
    MEM_W(0, delayed_count) = 0;
}

// USA func_80001FA4(out, ROM start, ROM end, bytes or 0): puts a read off until
// func_80001F1C. Nothing calls it.
extern "C" void func_80001FA4(uint8_t* rdram, recomp_context* ctx) {
    add_delayed(rdram, ctx, false);
}

// USA func_80002000(out, ROM start, ROM end, bytes or 0): the same, keeping the
// data cache. The track's animated data is read this way.
extern "C" void func_80002000(uint8_t* rdram, recomp_context* ctx) {
    add_delayed(rdram, ctx, true);
}

// USA func_80002060(out, ROM start, ROM end, bytes or 0): reads and waits, for
// this read and all before it.
extern "C" void func_80002060(uint8_t* rdram, recomp_context* ctx) {
    const int32_t out = ctx->r4, start = ctx->r5, end = ctx->r6, bytes = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80001DC0, out, start, end, bytes, 0);
    frame.call(func_8000053C);
}

// USA func_800020B0(packed file): how many bytes it unpacks to.
extern "C" void func_800020B0(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr header = address(0x800AA9A8);
    const int32_t file = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    read_header(frame, header, file);
    ctx->r2 = MEM_W(unpacked_bytes, header);
}

// USA func_80002100(packed file): how many bytes it takes in the cartridge, its
// header included. Nothing calls it.
extern "C" void func_80002100(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr header = address(0x800AAA60);
    const int32_t file = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    read_header(frame, header, file);
    ctx->r2 = MEM_W(packed_bytes, header);
}

// USA func_80002150(stream, buffers): makes func_80002200 start on a new file.
// That call chooses the buffers itself, so the second argument has no effect.
extern "C" void func_80002150(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(stream_out, ctx->r4) = 0;
    MEM_W(stream_buffer, ctx->r4) = ctx->r5;
}

// USA func_80002168(start, bytes): the memory offered to zlib from now on.
extern "C" void func_80002168(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, work_start) = ctx->r4;
    MEM_W(0, work_end) = MEM_W(0, work_start) + int32_t(ctx->r5);
}

// USA func_80002194(top): takes the two fixed block buffers from below `top`
// and returns what is left.
extern "C" void func_80002194(uint8_t* rdram, recomp_context* ctx) {
    const int32_t buffers = ADD32(ctx->r4, -2 * block_bytes);
    MEM_W(0, fixed_buffers) = buffers;
    ctx->r2 = buffers;
}

// USA func_800021B8(): allocates the stream's two block buffers.
extern "C" void func_800021B8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, stream_buffers) = frame.call(func_8003C9DC, 2 * block_bytes);
}

// USA func_800021E8(): forgets them, when the heap they lay in is emptied.
extern "C" void func_800021E8(uint8_t* rdram, recomp_context*) {
    MEM_W(0, stream_buffers) = 0;
}

// USA func_80002200(out, packed file, stream or 0): unpacks a file. One buffer
// holds the block being unpacked while the next is read into the other.
//
// With a stream each call does one block and leaves the rest for later: the
// first call only starts a read, and the last one is over when stream +18, the
// packed bytes left, is 0. `out` and the file count for the first call only.
// No caller passes a stream: the car loader resets one for its incremental load
// and then unpacks the whole file all the same.
extern "C" void func_80002200(uint8_t* rdram, recomp_context* ctx) {
    int32_t out = ctx->r4, source = ctx->r5;
    const gpr stream = ctx->r6;
    const bool in_steps = int32_t(stream) != 0;
    const Frame frame(rdram, ctx, 0x58);
    const gpr room = frame.local(0x48);
    if (MEM_W(0, fixed_buffers) == 0) frame.call(func_8003C8A8, address(0x8009A084));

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
        MEM_W(0, unpack_header) = MEM_W(stream_length, stream);
    } else {
        read_header(frame, unpack_header, source);
        source += header_bytes;
        packed = MEM_W(packed_bytes, unpack_header);
        unpacked = MEM_W(unpacked_bytes, unpack_header);
        left = uint32_t(packed) - header_bytes;
        buffers = MEM_W(0, in_steps ? stream_buffers : fixed_buffers);
        half = 0;
        first = true;
        MEM_W(0, unpack_header) = 0;
    }

    do {
        // The length of the block read last, 0 on the first pass.
        const uint32_t length = MEM_W(0, unpack_header);
        const uint32_t whole = (length + length_bytes + 1) & ~1u;
        if (whole < left) {
            source = even(source);
            frame.call(func_80002060, unpack_header, source, source + length_bytes, length_bytes);
            source += length_bytes;
            frame.call(osInvalDCache_recomp, buffers + half, block_bytes);
            const gpr request = frame.call(func_80000470);
            frame.call(osPiStartDma_recomp, request, 0, 0, source, buffers + half, even(MEM_W(0, unpack_header)), reads_finished);
            source += even(MEM_W(0, unpack_header));
        } else {
            frame.call(func_8000053C);
        }
        half ^= block_bytes;
        if (first) {
            first = false;
            continue;
        }
        MEM_W(0, room) = block_bytes;
        if (in_steps) {
            MEM_W(0, work_start) = MEM_W(0, free_commands);
            MEM_W(0, work_end) = MEM_W(0, work_start) + work_bytes;
        }
        frame.call(func_800405C0, out, room, buffers + half, int32_t(length));
        if (in_steps) {
            MEM_W(0, work_end) = 0;
            MEM_W(0, work_start) = 0;
        }
        out += MEM_W(0, room);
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
    MEM_W(stream_length, stream) = MEM_W(0, unpack_header);
}
