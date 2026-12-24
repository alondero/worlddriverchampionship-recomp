#pragma once
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_800785AC(uint8_t*, recomp_context*); // OSPfs, inode table, 0 read 1 write, bank: __osPfsRWInode
void func_800788CC(uint8_t*, recomp_context*); // OSPfs: __osPfsSelectBank, selects `activebank`
void wdc_pak_read(uint8_t*, recomp_context*);  // queue, channel, block, 32 bytes to: __osContRamRead
void wdc_pak_write(uint8_t*, recomp_context*); // queue, channel, block, 32 bytes from, force: __osContRamWrite
}

// The Controller Pak file system of libultra, with its own names. A Pak has up
// to 62 banks of 128 pages, a page has 8 blocks of 32 bytes. Pages link into
// files through inode tables, one per bank and each kept twice.
namespace wdc::pfs {
using guest::address;
using guest::Frame;

constexpr int block_bytes = 32, page_blocks = 8, page_bytes = 256, bank_pages = 128;

// OSPfs, the caller's handle of a Pak.
constexpr int status = 0x0, queue = 0x4, channel = 0x8, id = 0xC, label = 0x2C, version = 0x4C,
    dir_size = 0x50,                                         // s32, files a Pak can hold
    inode_table = 0x54, minode_table = 0x58, dir_table = 0x5C, // s32, first blocks; "minode" is the second copy
    inode_start_page = 0x60,                                 // s32, first page of bank 0 that files may use
    banks = 0x64, activebank = 0x65;                         // u8
constexpr int pfs_bytes = 0x68;
enum : int { PFS_INITIALIZED = 1, PFS_CORRUPTED = 2 }; // in status

enum : int {
    PFS_ERR_NEW_PACK = 2, PFS_ERR_INCONSISTENT = 3, PFS_ERR_INVALID = 5, PFS_ERR_BAD_DATA = 6,
    PFS_DATA_FULL = 7, PFS_DIR_FULL = 8, PFS_ERR_EXIST = 9, PFS_ERR_ID_FATAL = 10, PFS_ERR_DEVICE = 11,
};

// __OSDir: one block for each file.
constexpr int game_code = 0x0, company_code = 0x4, start_page = 0x6, dir_status = 0x8, data_sum = 0xA,
    ext_name = 0xC, game_name = 0x10;
constexpr int ext_name_bytes = 4, game_name_bytes = 16;
constexpr int DIR_STATUS_OCCUPIED = 2; // the file has been written to

// __OSInode is 128 halfwords (__OSInodeUnit), one for each page of a bank: the
// file's next page as bank << 8 | page, or one of these. Entry 0 holds the
// table's checksum in its low byte.
constexpr int inode_bytes = 0x100;
constexpr int PFS_EOF = 1, PFS_PAGE_NOT_USED = 3;
constexpr int bank_of(uint16_t unit) { return unit >> 8; }
constexpr int page_of(uint16_t unit) { return unit & 0xFF; }
constexpr uint16_t unit_of(int bank, int page) { return uint16_t(uint8_t(bank) << 8 | uint8_t(page)); }

// A Pak as one entry point uses it: its blocks and tables. Calls return a PFS_
// status, 0 when all is well.
struct Pak {
    uint8_t* rdram;
    const Frame& frame;
    gpr pfs;

    Pak(uint8_t* memory, const Frame& stack, gpr handle) : rdram(memory), frame(stack), pfs(handle) {
        wdc_require_guest_range(pfs, pfs_bytes, 4);
    }
    int32_t get(int field) const { return MEM_W(field, pfs); }
    int bank_count() const { return MEM_BU(banks, pfs); }
    bool initialized() const { return get(status) & PFS_INITIALIZED; }

    int32_t read(int32_t block, gpr to) const { return frame.call(wdc_pak_read, get(queue), get(channel), block, to); }
    // Blocks 1 to 6 hold the Pak's id and are only written with `force`.
    int32_t write(int32_t block, gpr from, int force = 0) const {
        return frame.call(wdc_pak_write, get(queue), get(channel), block, from, force);
    }
    int32_t select_bank(int bank) const {
        MEM_B(activebank, pfs) = bank;
        return frame.call(func_800788CC, pfs);
    }
    // The tables and the directory are all in bank 0.
    int32_t select_first_bank() const { return MEM_BU(activebank, pfs) != 0 ? select_bank(0) : 0; }

    int32_t read_inode(gpr table, int bank) const { return frame.call(func_800785AC, pfs, table, 0, uint8_t(bank)); }
    int32_t write_inode(gpr table, int bank) const { return frame.call(func_800785AC, pfs, table, 1, uint8_t(bank)); }
    int32_t directory_block(int32_t file) const { return get(dir_table) + file; }

    // The first page of a bank that files may use.
    int32_t first_page(int bank) const { return bank > 0 ? 1 : get(inode_start_page); }
    bool links_on(uint16_t unit) const { return unit >= get(inode_start_page); }
    bool names_page(uint16_t unit) const {
        return links_on(unit) && bank_of(unit) < bank_count() && page_of(unit) > 0 && page_of(unit) < bank_pages;
    }
};

inline gpr entry(gpr table, int32_t page) { return ADD32(table, page * 2); }
inline void copy_bytes(uint8_t* rdram, gpr to, gpr from, int bytes) {
    for (int i = 0; i < bytes; ++i) MEM_B(i, to) = MEM_BU(i, from);
}
}
