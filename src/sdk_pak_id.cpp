#include "sdk_pak.h"

extern "C" {
void sdk_osSiGetAccess(uint8_t*, recomp_context*); // (): waits for the serial interface
void sdk_osSiRelAccess(uint8_t*, recomp_context*); // (): releases the serial interface
void sdk_osSumcalc(uint8_t*, recomp_context*); // bytes, count: 16-bit sum
void sdk_osIdCheckSum(uint8_t*, recomp_context*); // id block, out u16 sum, out u16 inverted sum
void sdk_osRepairPackId(uint8_t*, recomp_context*); // OSPfs, bad id block, out new id block
void sdk_osCheckPackId(uint8_t*, recomp_context*); // OSPfs, id block: from the spare copies
void sdk_osPfsChecker(uint8_t*, recomp_context*); // OSPfs: osPfsChecker, repairs the files' tables
void wdc_get_count(uint8_t*, recomp_context*); // osGetCount
void wdc_pak_status(uint8_t*, recomp_context*); // queue, channel: __osPfsGetStatus
}

// How a Controller Pak is opened and recognized: libultra's osPfsInitPak,
// osPfsRepairId, the id blocks, the banks and the inode tables. The first page
// holds a label and four copies of the id; src/controller_pak.cpp lays out a new
// Pak in the same way.
namespace {
using namespace wdc::pfs;

// __OSPackId, 32 bytes. The checksums cover the first 28.
constexpr int repaired = 0x0, random_word = 0x4, serial = 0x8, deviceid = 0x18, id_banks = 0x1A, id_version = 0x1B,
    checksum = 0x1C, inverted_checksum = 0x1E;
constexpr int summed_bytes = 28, serial_bytes = 16;
constexpr int memory_device = 1; // in deviceid: the accessory has memory
constexpr int id_blocks[] = {1, 3, 4, 6}, label_block = 7;
constexpr int table_checksum = 1; // u8, of an inode table: the low byte of its entry 0
constexpr int test_block = 0, bank_select_block = 0x400, most_banks = 62, most_files = 16;

// Whether an id block's checksums hold. `sums` is two u16 of the frame, where
// the compiler had put the plain sum second.
bool id_holds(uint8_t* rdram, const Frame& frame, gpr block, gpr sums) {
    constexpr int second = 2;
    const gpr sum = ADD32(sums, second), inverted = sums;
    frame.call(sdk_osIdCheckSum, block, sum, inverted);
    return MEM_HU(checksum, block) == AT_HU(sum) && MEM_HU(inverted_checksum, block) == AT_HU(inverted);
}
bool has_memory(uint8_t* rdram, gpr block) { return MEM_HU(deviceid, block) & memory_device; }

// Takes over the id, derives where the tables are and reads the label.
int32_t set_layout(uint8_t* rdram, const Pak& pak, gpr block) {
    const gpr pfs = pak.pfs;
    copy_bytes(rdram, ADD32(pfs, id), block, block_bytes);
    const int count = MEM_BU(id_banks, block);
    MEM_W(version, pfs) = MEM_BU(id_version, block);
    MEM_B(banks, pfs) = count;
    MEM_W(inode_start_page, pfs) = 1 + 2 * count + 2; // the id page, both tables, two pages of directory
    MEM_W(dir_size, pfs) = most_files;
    MEM_W(inode_table, pfs) = page_blocks;
    MEM_W(minode_table, pfs) = (1 + count) * page_blocks;
    MEM_W(dir_table, pfs) = (1 + 2 * count) * page_blocks;
    return pak.read(label_block, ADD32(pfs, label));
}

// Writes a new id if the accessory claims to have no memory; `block` moves to
// the new id. An error when it still has none.
int32_t require_memory(uint8_t* rdram, const Pak& pak, gpr& block, gpr new_id) {
    if (has_memory(rdram, block)) return 0;
    if (const int32_t error = pak.frame.call(sdk_osRepairPackId, pak.pfs, block, new_id)) return error;
    block = new_id;
    return has_memory(rdram, block) ? 0 : PFS_ERR_DEVICE;
}

// Reads the id, repairs it as far as needed, and sets the handle up again.
// libultra's __osGetId, which osPfsRepairId repeats.
int32_t get_id(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x68);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr new_id = frame.local(0x20);
    gpr block = frame.local(0x40);
    if (const int32_t error = pak.select_first_bank()) return error;
    if (const int32_t error = pak.read(id_blocks[0], block)) return error;
    if (!id_holds(rdram, frame, block, frame.local(0x60))) {
        int32_t error = frame.call(sdk_osCheckPackId, pak.pfs, block);
        if (error == PFS_ERR_ID_FATAL) {
            error = frame.call(sdk_osRepairPackId, pak.pfs, block, new_id);
            if (error == 0) block = new_id;
        }
        if (error != 0) return error;
    }
    if (const int32_t error = require_memory(rdram, pak, block, new_id)) return error;
    return set_layout(rdram, pak, block);
}
}

// USA wdc_pfs_init(queue, OSPfs, channel): osPfsInitPak. Fills in the handle
// and checks the files. Unlike osPfsRepairId it gives up with PFS_ERR_ID_FATAL
// when no copy of the id is intact. The handle counts as initialized even if
// the check of the files failed.
extern "C" void wdc_pfs_init(uint8_t* rdram, recomp_context* ctx) {
    const gpr serial_queue = ctx->r4;
    const int32_t port = ctx->r6;
    const gpr pfs = ctx->r5;
    const Frame frame(rdram, ctx, 0x68);
    const auto finish = [&](int32_t result) { ctx->r2 = result; };
    frame.call(sdk_osSiGetAccess);
    const int32_t accessory = frame.call(wdc_pak_status, serial_queue, port);
    frame.call(sdk_osSiRelAccess);
    if (accessory != 0) return finish(accessory);

    const Pak pak(rdram, frame, pfs);
    MEM_W(queue, pfs) = serial_queue;
    MEM_W(channel, pfs) = port;
    MEM_W(status, pfs) = 0;
    if (const int32_t error = pak.select_bank(0)) return finish(error);
    gpr block = frame.local(0x3C);
    if (const int32_t error = pak.read(id_blocks[0], block)) return finish(error);
    if (!id_holds(rdram, frame, block, frame.local(0x5C)))
        if (const int32_t error = frame.call(sdk_osCheckPackId, pfs, block)) return finish(error);
    if (const int32_t error = require_memory(rdram, pak, block, frame.local(0x18))) return finish(error);
    if (const int32_t error = set_layout(rdram, pak, block)) return finish(error);
    const int32_t files = frame.call(sdk_osPfsChecker, pfs);
    MEM_W(status, pfs) = MEM_W(status, pfs) | PFS_INITIALIZED;
    finish(files);
}

// sdk_osPfsRepairId(OSPfs): osPfsRepairId. Repairs the Pak's id, writing a new
// one if no copy is intact.
extern "C" void sdk_osPfsRepairId(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = get_id(rdram, ctx); }

// sdk_osGetId(OSPfs): __osGetId. The same for a Pak that was changed.
extern "C" void sdk_osGetId(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = get_id(rdram, ctx); }

// sdk_osSumcalc(bytes, count): __osSumcalc. The sum of the bytes, 16 bits.
extern "C" void sdk_osSumcalc(uint8_t* rdram, recomp_context* ctx) {
    const gpr bytes = ctx->r4;
    const int32_t count = ctx->r5;
    if (count > 0) wdc_require_guest_range(bytes, count);
    uint16_t sum = 0;
    for (int32_t i = 0; i < count; ++i) sum += MEM_BU(i, bytes);
    ctx->r2 = sum;
}

// sdk_osIdCheckSum(id block, out u16 sum, out u16 inverted sum):
// __osIdCheckSum. Adds up the halfwords and their complements.
extern "C" void sdk_osIdCheckSum(uint8_t* rdram, recomp_context* ctx) {
    const gpr block = ctx->r4, sum = ctx->r5, inverted = ctx->r6;
    wdc_require_guest_range(block, summed_bytes, 2);
    wdc_require_guest_range(sum, 2, 2);
    wdc_require_guest_range(inverted, 2, 2);
    AT_H(inverted) = 0;
    AT_H(sum) = 0;
    for (int offset = 0; offset < summed_bytes; offset += 2) {
        const uint16_t half = MEM_HU(offset, block);
        AT_H(sum) = AT_HU(sum) + half;
        AT_H(inverted) = AT_HU(inverted) + uint16_t(~half);
    }
}

// sdk_osRepairPackId(OSPfs, bad id block, out new id block): __osRepairPackId.
// Counts the banks that hold what is written to them: a bank that shows up as
// bank 0 again is one too many. Block 0 of each bank loses its contents. The
// new id has the old serial number and a random word, and replaces all copies.
extern "C" void sdk_osRepairPackId(uint8_t* rdram, recomp_context* ctx) {
    const gpr bad = ctx->r5, renewed = ctx->r6;
    const Frame frame(rdram, ctx, 0x78);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr read_back = frame.local(0x34), pattern = frame.local(0x54);
    const auto finish = [&](int32_t result) { ctx->r2 = result; };
    const auto same = [&](gpr one, gpr other) {
        for (int i = 0; i < block_bytes; ++i) if (MEM_BU(i, one) != MEM_BU(i, other)) return false;
        return true;
    };
    if (const int32_t error = pak.select_first_bank()) return finish(error);
    wdc_require_guest_range(bad, block_bytes, 4);
    wdc_require_guest_range(renewed, block_bytes, 4);
    MEM_W(repaired, renewed) = -1;
    MEM_W(random_word, renewed) = frame.call(wdc_get_count);
    wdc::guest::copy_words(rdram, ADD32(renewed, serial), ADD32(bad, serial), serial_bytes);

    int bank = 0;
    for (; bank < most_banks; ++bank) {
        if (const int32_t error = pak.select_bank(bank)) return finish(error);
        if (const int32_t error = pak.read(test_block, pattern)) return finish(error);
        AT_B(pattern) = bank | 0x80;
        for (int i = 1; i < block_bytes; ++i) MEM_B(i, pattern) = ~MEM_BU(i, pattern);
        if (const int32_t error = pak.write(test_block, pattern)) return finish(error);
        if (const int32_t error = pak.read(test_block, read_back)) return finish(error);
        if (!same(pattern, read_back)) break;
        if (bank > 0) {
            if (const int32_t error = pak.select_bank(0)) return finish(error);
            if (const int32_t error = pak.read(test_block, pattern)) return finish(error);
            if (AT_BU(pattern) != 0x80) break;
        }
    }
    if (const int32_t error = pak.select_bank(0)) return finish(error);
    MEM_H(deviceid, renewed) = (MEM_HU(deviceid, bad) & ~memory_device) | (bank > 0 ? memory_device : 0);
    MEM_B(id_banks, renewed) = bank;
    MEM_B(id_version, renewed) = MEM_BU(id_version, bad);
    frame.call(sdk_osIdCheckSum, renewed, ADD32(renewed, checksum), ADD32(renewed, inverted_checksum));
    for (int block : id_blocks)
        if (const int32_t error = pak.write(block, renewed, 1)) return finish(error);
    if (const int32_t error = pak.read(id_blocks[0], pattern)) return finish(error);
    finish(same(renewed, pattern) ? 0 : PFS_ERR_ID_FATAL);
}

// sdk_osCheckPackId(OSPfs, id block): __osCheckPackId. Reads the spare copies
// of the id until one holds and writes that one over the others.
extern "C" void sdk_osCheckPackId(uint8_t* rdram, recomp_context* ctx) {
    const gpr block = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    const Pak pak(rdram, frame, ctx->r4);
    constexpr int copies = 4;
    const auto finish = [&](int32_t result) { ctx->r2 = result; };
    if (const int32_t error = pak.select_first_bank()) return finish(error);
    int intact = 1;
    for (; intact < copies; ++intact) {
        if (const int32_t error = pak.read(id_blocks[intact], block)) return finish(error);
        if (id_holds(rdram, frame, block, frame.local(0x28))) break;
    }
    if (intact == copies) return finish(PFS_ERR_ID_FATAL);
    for (int copy = 0; copy < copies; ++copy)
        if (copy != intact)
            if (const int32_t error = pak.write(id_blocks[copy], block, 1)) return finish(error);
    finish(0);
}

// sdk_osCheckId(OSPfs): __osCheckId. PFS_ERR_NEW_PACK when the Pak's id is
// not the handle's. Reads once more if the device itself reports a new Pak.
extern "C" void sdk_osCheckId(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr block = frame.local(0x1C);
    if (const int32_t error = pak.select_first_bank()) {
        ctx->r2 = error;
        return;
    }
    int32_t error = pak.read(id_blocks[0], block);
    if (error == PFS_ERR_NEW_PACK) error = pak.read(id_blocks[0], block);
    for (int i = 0; error == 0 && i < block_bytes; ++i)
        if (MEM_BU(i, block) != MEM_BU(id + i, pak.pfs)) error = PFS_ERR_NEW_PACK;
    ctx->r2 = error;
}

// sdk_osPfsRWInode(OSPfs, inode table, 0 read 1 write, bank): __osPfsRWInode.
// Writing sets the checksum and stores both copies; only the second's error is
// reported. Reading checks the first copy and renews the other. If it is bad,
// the second replaces it, but the ROM compares that copy's stored checksum with
// the first copy's sum: a copy damaged in its entries alone is recovered, one
// with a damaged checksum is PFS_ERR_INCONSISTENT.
extern "C" void sdk_osPfsRWInode(uint8_t* rdram, recomp_context* ctx) {
    const gpr table = ctx->r5;
    const uint8_t direction = ctx->r6, bank = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    const Pak pak(rdram, frame, ctx->r4);
    wdc_require_guest_range(table, inode_bytes, 2);
    const auto finish = [&](int32_t result) { ctx->r2 = result; };
    const auto part = [&](int block) { return ADD32(table, block * block_bytes); };
    const auto position = [&](int copy, int block) { return pak.get(copy) + bank * page_blocks + block; };

    if (const int32_t error = pak.select_first_bank()) return finish(error);
    const int32_t first = pak.first_page(bank);
    const auto sum = [&] { return uint8_t(frame.call(sdk_osSumcalc, entry(table, first), (bank_pages - first) * 2)); };
    if (direction == 1) MEM_B(table_checksum, table) = sum();
    for (int block = 0; block < page_blocks; ++block) {
        int32_t error;
        if (direction == 1) {
            pak.write(position(inode_table, block), part(block));
            error = pak.write(position(minode_table, block), part(block));
        } else {
            error = pak.read(position(inode_table, block), part(block));
        }
        if (error != 0) return finish(error);
    }
    if (direction == 0) {
        const uint8_t expected = sum();
        const bool intact = MEM_BU(table_checksum, table) == expected;
        if (!intact) {
            for (int block = 0; block < page_blocks; ++block) pak.read(position(minode_table, block), part(block));
            if (MEM_BU(table_checksum, table) != expected) return finish(PFS_ERR_INCONSISTENT);
        }
        for (int block = 0; block < page_blocks; ++block)
            pak.write(position(intact ? minode_table : inode_table, block), part(block));
    }
    finish(0);
}

// sdk_osPfsSelectBank(OSPfs): __osPfsSelectBank. Selects bank `activebank` by
// writing its number to all of block 0x400.
extern "C" void sdk_osPfsSelectBank(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr numbers = frame.local(0x28);
    for (int i = 0; i < block_bytes; ++i) MEM_B(i, numbers) = MEM_BU(activebank, pak.pfs);
    ctx->r2 = pak.write(bank_select_block, numbers);
}
