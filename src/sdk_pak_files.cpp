#include "sdk_pak.h"

extern "C" {
void sdk_osPfsDeclearPage(uint8_t*, recomp_context*); // OSPfs, table, pages, out first, bank, out taken, out last
void sdk_osClearPage(uint8_t*, recomp_context*); // OSPfs, page, 32 zero bytes, bank
void sdk_osPfsGetNextPage(uint8_t*, recomp_context*); // OSPfs, u8* table's bank, table, page*
void sdk_osCheckId(uint8_t*, recomp_context*); // OSPfs: whether it is still the same Pak
void wdc_pfs_find_file(uint8_t*, recomp_context*); // Pak, company, game, name, extension, out number: status
void wdc_pfs_free_blocks(uint8_t*, recomp_context*); // Pak, out free bytes: status
}

// Files on a Controller Pak: libultra's osPfsFindFile, osPfsAllocateFile,
// osPfsReadWriteFile and what they share. A file is a directory entry and a
// chain of pages. The game's input worker (src/game_input_samples.cpp) runs
// these; src/controller_pak.cpp moves the blocks.
namespace {
using namespace wdc::pfs;

// An operation's first step. Only a changed Pak ends it here; any other error
// shows again at the next block.
bool pak_changed(const Pak& pak) { return int32_t(pak.frame.call(sdk_osCheckId, pak.pfs)) == PFS_ERR_NEW_PACK; }

bool same_bytes(uint8_t* rdram, gpr one, gpr other, int bytes) {
    for (int i = 0; i < bytes; ++i) if (MEM_BU(i, one) != MEM_BU(i, other)) return false;
    return true;
}
}

// sdk_osPfsFileState(OSPfs, file, OSPfsState): osPfsFileState, a file's names
// and its size in bytes. Follows the chain to count its pages. A chain that
// ends in anything but PFS_EOF is an error, but one that ends in bank 0 on a
// free page never ends this loop.
extern "C" void sdk_osPfsFileState(uint8_t* rdram, recomp_context* ctx) {
    constexpr int file_size = 0x0, state_game_code = 0x4, state_company_code = 0x8, state_ext_name = 0xA,
        state_game_name = 0xE; // OSPfsState
    const int32_t file = ctx->r5;
    const gpr state = ctx->r6;
    const Frame frame(rdram, ctx, 0x150);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr directory = frame.local(0x28), table = frame.local(0x48);
    const auto finish = [&](int32_t result) { ctx->r2 = result; };

    if (file < 0 || file >= pak.get(dir_size) || !pak.initialized()) return finish(PFS_ERR_INVALID);
    if (pak_changed(pak)) return finish(PFS_ERR_NEW_PACK);
    if (const int32_t error = pak.select_first_bank()) return finish(error);
    if (const int32_t error = pak.read(pak.directory_block(file), directory)) return finish(error);
    if (MEM_HU(company_code, directory) == 0 || MEM_W(game_code, directory) == 0) return finish(PFS_ERR_INVALID);

    const uint16_t start = MEM_HU(start_page, directory);
    if (!pak.links_on(start)) return finish(PFS_ERR_INCONSISTENT);
    int bank = bank_of(start), page = page_of(start), pages = 0;
    uint16_t next = MEM_HU(0, frame.local(0x24)); // stays unset, as in the ROM, if the Pak lacks the first bank
    while (bank < pak.bank_count()) {
        if (const int32_t error = pak.read_inode(table, bank)) return finish(error);
        next = MEM_HU(0, entry(table, page));
        ++pages;
        while (pak.links_on(next)) {
            next = MEM_HU(0, entry(table, page_of(next)));
            ++pages;
            if (bank_of(next) != bank) {
                bank = bank_of(next);
                page = page_of(next);
                break;
            }
        }
        if (next == PFS_EOF) break;
    }
    if (next != PFS_EOF) return finish(PFS_ERR_INCONSISTENT);

    wdc_require_guest_range(state, 0x20, 4);
    MEM_W(file_size, state) = pages * page_bytes;
    MEM_H(state_company_code, state) = MEM_HU(company_code, directory);
    MEM_W(state_game_code, state) = MEM_W(game_code, directory);
    copy_bytes(rdram, ADD32(state, state_game_name), ADD32(directory, game_name), game_name_bytes);
    copy_bytes(rdram, ADD32(state, state_ext_name), ADD32(directory, ext_name), ext_name_bytes);
    finish(0);
}

// USA wdc_pfs_find_file(OSPfs, company, game, name[16], extension[4], out s32
// file): osPfsFindFile. A null name or extension matches any. With codes of 0
// it finds an unused directory entry. File -1 and PFS_ERR_INVALID: none.
extern "C" void wdc_pfs_find_file(uint8_t* rdram, recomp_context* ctx) {
    const uint16_t company = ctx->r5;
    const int32_t game = ctx->r6;
    const gpr name = ctx->r7, extension = wdc::guest::argument(rdram, ctx, 5), found = wdc::guest::argument(rdram, ctx, 6);
    const Frame frame(rdram, ctx, 0x48);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr directory = frame.local(0x20);
    if (pak_changed(pak)) {
        ctx->r2 = PFS_ERR_NEW_PACK;
        return;
    }
    for (int32_t file = 0; file < pak.get(dir_size); ++file) {
        if (const int32_t error = pak.read(pak.directory_block(file), directory)) {
            ctx->r2 = error;
            return;
        }
        if (MEM_HU(company_code, directory) != company || MEM_W(game_code, directory) != game) continue;
        if (name != 0 && !same_bytes(rdram, name, ADD32(directory, game_name), game_name_bytes)) continue;
        if (extension != 0 && !same_bytes(rdram, extension, ADD32(directory, ext_name), ext_name_bytes)) continue;
        MEM_W(0, found) = file;
        ctx->r2 = 0;
        return;
    }
    MEM_W(0, found) = -1;
    ctx->r2 = PFS_ERR_INVALID;
}

// USA wdc_pfs_free_blocks(OSPfs, out s32 bytes): osPfsFreeBlocks. Counts the
// unused pages of every bank; the result is in bytes.
extern "C" void wdc_pfs_free_blocks(uint8_t* rdram, recomp_context* ctx) {
    const gpr free_bytes = ctx->r5;
    const Frame frame(rdram, ctx, 0x130);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr table = frame.local(0x28);
    if (!pak.initialized()) {
        ctx->r2 = PFS_ERR_INVALID;
        return;
    }
    if (pak_changed(pak)) {
        ctx->r2 = PFS_ERR_NEW_PACK;
        return;
    }
    int pages = 0;
    for (int bank = 0; bank < pak.bank_count(); ++bank) {
        if (const int32_t error = pak.read_inode(table, bank)) {
            ctx->r2 = error;
            return;
        }
        for (int32_t page = pak.first_page(bank); page < bank_pages; ++page)
            pages += MEM_HU(0, entry(table, page)) == PFS_PAGE_NOT_USED;
    }
    MEM_W(0, free_bytes) = pages * page_bytes;
    ctx->r2 = 0;
}

// USA wdc_pfs_num_files(OSPfs, out s32 files it can hold, out s32 files in
// use): osPfsNumFiles.
extern "C" void wdc_pfs_num_files(uint8_t* rdram, recomp_context* ctx) {
    const gpr max_files = ctx->r5, files_used = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr directory = frame.local(0x20);
    const auto finish = [&](int32_t result) { ctx->r2 = result; };
    if (!pak.initialized()) return finish(PFS_ERR_INVALID);
    if (pak_changed(pak)) return finish(PFS_ERR_NEW_PACK);
    if (const int32_t error = pak.select_first_bank()) return finish(error);
    int32_t used = 0;
    for (int32_t file = 0; file < pak.get(dir_size); ++file) {
        if (const int32_t error = pak.read(pak.directory_block(file), directory)) return finish(error);
        used += MEM_HU(company_code, directory) != 0 && MEM_W(game_code, directory) != 0;
    }
    MEM_W(0, files_used) = used;
    MEM_W(0, max_files) = pak.get(dir_size);
    finish(0);
}

// USA wdc_pfs_allocate_file(OSPfs, company, game, name[16], extension[4],
// bytes, out s32 file): osPfsAllocateFile. Rounds the size up to pages, clears
// them and enters the file. PFS_ERR_EXIST when it is there already. The entry's
// status byte is left as the stack had it. A bank's table is written once the
// next bank's first page is known, to link the two. The last table has nothing
// to link: its last page is 0, and so entry 0, the checksum, takes the value.
extern "C" void wdc_pfs_allocate_file(uint8_t* rdram, recomp_context* ctx) {
    const uint16_t company = ctx->r5;
    const int32_t game = ctx->r6;
    const gpr name = ctx->r7, extension = wdc::guest::argument(rdram, ctx, 5);
    const int32_t bytes = wdc::guest::argument(rdram, ctx, 6);
    const gpr file = wdc::guest::argument(rdram, ctx, 7);
    const Frame frame(rdram, ctx, 0x278);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr free_bytes = frame.local(0x30), directory = frame.local(0x3C);
    const gpr written = frame.local(0x5C), table = frame.local(0x15C); // the last table with pages taken; the one at hand
    const gpr last_page = frame.local(0x26C), pages_taken = frame.local(0x270), first_page = frame.local(0x274); // s32
    const auto finish = [&](int32_t result) { ctx->r2 = result; };

    if (company == 0 || game == 0 || !pak.initialized()) return finish(PFS_ERR_INVALID);
    int32_t pages = (bytes + page_bytes - 1) / page_bytes;
    if (pak_changed(pak)) return finish(PFS_ERR_NEW_PACK);
    int32_t error = frame.call(wdc_pfs_find_file, pak.pfs, company, game, name, extension, file);
    if (error != 0 && error != PFS_ERR_INVALID) return finish(error);
    if (MEM_W(0, file) != -1) return finish(PFS_ERR_EXIST);
    frame.call(wdc_pfs_free_blocks, pak.pfs, free_bytes);
    if (MEM_W(0, free_bytes) < bytes) return finish(PFS_DATA_FULL);
    if (pages == 0) return finish(PFS_ERR_INVALID);
    error = frame.call(wdc_pfs_find_file, pak.pfs, 0, 0, 0, 0, file);
    if (error != 0 && error != PFS_ERR_INVALID) return finish(error);
    if (MEM_W(0, file) == -1) return finish(PFS_DIR_FULL);

    uint16_t start = 0;
    int previous_bank = 0, previous_page = 0, bank = 0;
    bool started = false;
    const auto link_and_write = [&] {
        MEM_H(0, entry(written, previous_page)) = unit_of(bank, MEM_W(0, first_page));
        return pak.write_inode(written, previous_bank);
    };
    for (; bank < pak.bank_count(); ++bank) {
        if ((error = pak.read_inode(table, bank)) != 0) return finish(error);
        error = frame.call(sdk_osPfsDeclearPage, pak.pfs, table, pages, first_page, bank, pages_taken, last_page);
        if (error != 0) return finish(error);
        if (MEM_W(0, first_page) == -1) continue;
        if (!started) start = unit_of(bank, MEM_W(0, first_page));
        else if ((error = link_and_write()) != 0) return finish(error);
        for (int page = 0; page < bank_pages; ++page) MEM_H(0, entry(written, page)) = MEM_HU(0, entry(table, page));
        started = true;
        previous_page = MEM_W(0, last_page);
        previous_bank = bank;
        if (MEM_W(0, pages_taken) >= pages) {
            pages = 0;
            break;
        }
        pages -= MEM_W(0, pages_taken);
    }
    if (pages > 0 || MEM_W(0, first_page) == -1) return finish(PFS_ERR_INCONSISTENT);
    if ((error = link_and_write()) != 0) return finish(error);

    MEM_H(data_sum, directory) = 0;
    MEM_H(start_page, directory) = start;
    MEM_H(company_code, directory) = company;
    MEM_W(game_code, directory) = game;
    copy_bytes(rdram, ADD32(directory, game_name), name, game_name_bytes);
    copy_bytes(rdram, ADD32(directory, ext_name), extension, ext_name_bytes);
    finish(pak.write(pak.directory_block(MEM_W(0, file)), directory));
}

// sdk_osPfsDeclearPage(OSPfs, inode table, pages wanted, out s32 first page, bank,
// out s32 pages taken, out s32 last page): __osPfsDeclearPage. Takes free pages
// of one bank in order, links them in the caller's table and clears them. First
// page -1: the bank is full. Last page 0: the file is complete; else the caller
// links that page to the next bank.
extern "C" void sdk_osPfsDeclearPage(uint8_t* rdram, recomp_context* ctx) {
    const gpr table = ctx->r5, first = ctx->r7, taken = wdc::guest::argument(rdram, ctx, 6), last = wdc::guest::argument(rdram, ctx, 7);
    const int32_t wanted = ctx->r6;
    const int bank = uint8_t(wdc::guest::argument(rdram, ctx, 5));
    const Frame frame(rdram, ctx, 0x50);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr zeros = frame.local(0x24);
    wdc_require_guest_range(table, inode_bytes, 2);
    const auto unused = [&](int32_t page) { return MEM_HU(0, entry(table, page)) == PFS_PAGE_NOT_USED; };
    const auto clear = [&](int32_t page) { return int32_t(frame.call(sdk_osClearPage, pak.pfs, page, zeros, bank)); };

    int32_t page = pak.first_page(bank);
    while (page < bank_pages && !unused(page)) ++page;
    if (page == bank_pages) {
        MEM_W(0, first) = -1;
        ctx->r2 = 0;
        return;
    }
    for (int i = 0; i < block_bytes; ++i) MEM_B(i, zeros) = 0;
    const int32_t start = page;
    int32_t previous = page++;
    int32_t error = 0;
    MEM_W(0, taken) = 1;
    for (; MEM_W(0, taken) < wanted && page < bank_pages; ++page) {
        if (!unused(page)) continue;
        MEM_H(0, entry(table, previous)) = unit_of(bank, page);
        if ((error = clear(previous)) != 0) {
            ctx->r2 = error;
            return;
        }
        previous = page;
        MEM_W(0, taken) = MEM_W(0, taken) + 1;
    }
    MEM_W(0, first) = start;
    if (page == bank_pages && MEM_W(0, taken) < wanted) {
        MEM_W(0, last) = previous;
    } else {
        MEM_H(0, entry(table, previous)) = PFS_EOF;
        error = clear(previous);
        MEM_W(0, last) = 0;
    }
    ctx->r2 = error;
}

// sdk_osClearPage(OSPfs, page, 32 zero bytes, bank): __osClearPage. Selects
// bank 0 again afterwards and returns that status, so a failed write is not
// reported.
extern "C" void sdk_osClearPage(uint8_t* rdram, recomp_context* ctx) {
    const int32_t page = ctx->r5;
    const gpr zeros = ctx->r6;
    const int bank = uint8_t(ctx->r7);
    const Frame frame(rdram, ctx, 0x28);
    const Pak pak(rdram, frame, ctx->r4);
    if (const int32_t error = pak.select_bank(bank)) {
        ctx->r2 = error;
        return;
    }
    for (int block = 0; block < page_blocks; ++block)
        if (pak.write(page * page_blocks + block, zeros) != 0) break;
    ctx->r2 = pak.select_bank(0);
}

// sdk_osPfsGetNextPage(OSPfs, u8* bank of the table, inode table, u16* page):
// __osPfsGetNextPage. Moves `page` on to the file's next one and loads another
// bank's table when it is not at hand. PFS_ERR_INVALID: that was the last page.
extern "C" void sdk_osPfsGetNextPage(uint8_t* rdram, recomp_context* ctx) {
    const gpr table_bank = ctx->r5, table = ctx->r6, page = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    const Pak pak(rdram, frame, ctx->r4);
    wdc_require_guest_range(page, 2, 2);
    const int bank = bank_of(MEM_HU(0, page));
    if (MEM_BU(0, table_bank) != bank) {
        MEM_B(0, table_bank) = bank;
        if (const int32_t error = pak.read_inode(table, bank)) {
            ctx->r2 = error;
            return;
        }
    }
    const uint16_t next = MEM_HU(0, entry(table, page_of(MEM_HU(0, page))));
    MEM_H(0, page) = next;
    ctx->r2 = pak.names_page(next) ? 0 : next == PFS_EOF ? PFS_ERR_INVALID : PFS_ERR_INCONSISTENT;
}

// USA wdc_pfs_read_write_file(OSPfs, file, 0 read 1 write, offset, bytes,
// buffer): osPfsReadWriteFile. Offset and size are multiples of 32. Reading a
// file nobody has written to is PFS_ERR_BAD_DATA; the first write marks it.
extern "C" void wdc_pfs_read_write_file(uint8_t* rdram, recomp_context* ctx) {
    const int32_t file = ctx->r5, offset = ctx->r7;
    const uint8_t direction = ctx->r6;
    const int32_t bytes = wdc::guest::argument(rdram, ctx, 5);
    gpr buffer = wdc::guest::argument(rdram, ctx, 6);
    const Frame frame(rdram, ctx, 0x158);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr table_bank = frame.local(0x23), page = frame.local(0x30), table = frame.local(0x34);
    const gpr directory = frame.local(0x134);
    const auto finish = [&](int32_t result) { ctx->r2 = result; };
    const auto next_page = [&] { return int32_t(frame.call(sdk_osPfsGetNextPage, pak.pfs, table_bank, table, page)); };

    if (file < 0 || file >= pak.get(dir_size) || bytes <= 0 || bytes % block_bytes != 0
        || offset < 0 || offset % block_bytes != 0 || !pak.initialized()) return finish(PFS_ERR_INVALID);
    if (pak_changed(pak)) return finish(PFS_ERR_NEW_PACK);
    if (const int32_t error = pak.select_first_bank()) return finish(error);
    if (const int32_t error = pak.read(pak.directory_block(file), directory)) return finish(error);
    if (MEM_HU(company_code, directory) == 0 || MEM_W(game_code, directory) == 0) return finish(PFS_ERR_INVALID);
    const uint16_t start = MEM_HU(start_page, directory);
    if (!pak.names_page(start)) return finish(start == PFS_EOF ? PFS_ERR_INVALID : PFS_ERR_INCONSISTENT);
    const bool occupied = MEM_BU(dir_status, directory) & DIR_STATUS_OCCUPIED;
    if (direction == 0 && !occupied) return finish(PFS_ERR_BAD_DATA);

    MEM_B(0, table_bank) = 0xFF; // none yet
    MEM_H(0, page) = start;
    int32_t block = offset / block_bytes; // within the page
    for (; block >= page_blocks; block -= page_blocks)
        if (const int32_t error = next_page()) return finish(error);
    for (int32_t left = bytes / block_bytes; left > 0; --left, ++block, buffer = ADD32(buffer, block_bytes)) {
        if (block == page_blocks) {
            if (const int32_t error = next_page()) return finish(error);
            block = 0;
        }
        const int bank = bank_of(MEM_HU(0, page));
        if (MEM_BU(activebank, pak.pfs) != bank)
            if (const int32_t error = pak.select_bank(bank)) return finish(error);
        const uint16_t position = page_of(MEM_HU(0, page)) * page_blocks + block;
        if (const int32_t error = direction == 0 ? pak.read(position, buffer) : pak.write(position, buffer))
            return finish(error);
    }
    if (direction == 1 && !occupied) {
        MEM_B(dir_status, directory) |= DIR_STATUS_OCCUPIED;
        if (const int32_t error = pak.select_bank(0)) return finish(error);
        if (const int32_t error = pak.write(pak.directory_block(file), directory)) return finish(error);
    }
    finish(0);
}
