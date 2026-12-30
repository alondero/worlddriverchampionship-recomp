#include "sdk_pak.h"

extern "C" {
void sdk_osPfsReleasePages(uint8_t*, recomp_context*); // OSPfs, table, page, sum, bank, out unit, erase: frees a file's pages; status
void sdk_osBlockSum(uint8_t*, recomp_context*); // OSPfs, page, u16 sum pointer, bank: adds a page's bytes; status
void sdk_osSumcalc(uint8_t*, recomp_context*); // bytes, count: their sum, u16
void sdk_osCheckId(uint8_t*, recomp_context*); // OSPfs: whether it is still the same Pak; status
void wdc_pfs_find_file(uint8_t*, recomp_context*); // OSPfs, company, game, name, extension, out number: status
}

// Deleting a file from a Controller Pak, from libultra. The names in the
// comments are the public ones. Whichever thread holds the serial interface.
namespace {
using namespace wdc::pfs;
}

// sdk_osPfsDeleteFile(OSPfs, u16 company, game, name, extension): deletes a file:
// frees its pages in the inode table of each bank it uses, and clears its place
// in the directory. Returns a PFS_ status. osPfsDeleteFile.
extern "C" void sdk_osPfsDeleteFile(uint8_t* rdram, recomp_context* ctx) {
    const gpr handle = ctx->r4, name = ctx->r7, extension = wdc::guest::argument(rdram, ctx, 5);
    const uint16_t company = ctx->r5;
    const int32_t game = ctx->r6;
    const Frame frame(rdram, ctx, 0x160);
    const gpr sum = frame.local(0x32), next = frame.local(0x30), number = frame.local(0x15C); // u16, unit, s32
    const gpr file = frame.local(0x34), table = frame.local(0x54); // __OSDir, __OSInode
    const auto run = [&]() -> int32_t {
        MEM_H(0, sum) = 0;
        if (company == 0 || game == 0) return PFS_ERR_INVALID;
        const Pak pak(rdram, frame, handle);
        if (!pak.initialized()) return PFS_ERR_INVALID;
        if (int32_t(frame.call(sdk_osCheckId, handle)) == PFS_ERR_NEW_PACK) return PFS_ERR_NEW_PACK;
        if (const int32_t error = pak.select_first_bank()) return error;
        if (const int32_t error = frame.call(wdc_pfs_find_file, handle, company, game, name, extension, number)) return error;
        if (MEM_W(0, number) == -1) return PFS_ERR_INVALID;
        if (const int32_t error = pak.read(pak.directory_block(MEM_W(0, number)), file)) return error;

        for (uint16_t unit = MEM_HU(start_page, file); unit != PFS_EOF; unit = MEM_HU(0, next)) {
            const int bank = bank_of(unit);
            if (bank >= pak.bank_count()) return PFS_ERR_INCONSISTENT;
            if (const int32_t error = pak.read_inode(table, bank)) return error;
            if (const int32_t error = frame.call(sdk_osPfsReleasePages, handle, table, page_of(unit), sum, bank, next, 1)) return error;
            if (const int32_t error = pak.write_inode(table, bank)) return error;
        }

        MEM_W(game_code, file) = 0;
        MEM_H(company_code, file) = 0;
        MEM_H(start_page, file) = 0;
        MEM_B(dir_status, file) = 0;
        MEM_H(data_sum, file) = 0;
        for (int i = 0; i < ext_name_bytes; ++i) MEM_B(ext_name + i, file) = 0;
        for (int i = 0; i < game_name_bytes; ++i) MEM_B(game_name + i, file) = 0;
        return pak.write(pak.directory_block(MEM_W(0, number)), file);
    };
    ctx->r2 = run();
}

// sdk_osPfsReleasePages(OSPfs, table, u8 page, u16 sum pointer, u8 bank, out unit,
// erase): frees a file's pages from `page` on as long as they are in this bank,
// and adds up their bytes. Gives the unit that follows, in another bank, or
// PFS_EOF. Without `erase` it still frees all but the first. When already the
// second page is in another bank, it also frees the page with the same number
// here. Returns a PFS_ status. __osPfsReleasePages.
extern "C" void sdk_osPfsReleasePages(uint8_t* rdram, recomp_context* ctx) {
    const gpr table = ctx->r5, sum = ctx->r7;
    const uint8_t first = ctx->r6, bank = wdc::guest::argument(rdram, ctx, 5);
    const gpr following = wdc::guest::argument(rdram, ctx, 6);
    const bool erase = wdc::guest::argument(rdram, ctx, 7) == 1;
    wdc_require_guest_range(table, inode_bytes, 2);
    const Frame frame(rdram, ctx, 0x28);
    const Pak pak(rdram, frame, ctx->r4);
    const auto add = [&](int page) { return frame.call(sdk_osBlockSum, pak.pfs, page, sum, bank); };

    uint16_t next = MEM_HU(0, entry(table, first));
    if (next != PFS_EOF && page_of(next) < pak.first_page(bank_of(next))) {
        ctx->r2 = PFS_ERR_INCONSISTENT;
        return;
    }
    MEM_H(0, following) = next;
    if (erase) MEM_H(0, entry(table, first)) = PFS_PAGE_NOT_USED;
    if (add(first) != 0 || next == PFS_EOF) return; // with the status of the sum
    if (pak.links_on(next)) do {
        const int page = page_of(next);
        next = MEM_HU(0, entry(table, page));
        MEM_H(0, entry(table, page)) = PFS_PAGE_NOT_USED;
        if (add(page) != 0) return;
    } while (bank_of(next) == bank && pak.links_on(next));
    MEM_H(0, following) = next;
    ctx->r2 = 0;
}

// sdk_osBlockSum(OSPfs, u8 page, u16 sum pointer, u8 bank): adds a page's 256
// bytes to the sum. Leaves the Pak on bank 0. Returns a PFS_ status.
// __osBlockSum.
extern "C" void sdk_osBlockSum(uint8_t* rdram, recomp_context* ctx) {
    const gpr sum = ctx->r6;
    const uint8_t page = ctx->r5, bank = ctx->r7;
    const Frame frame(rdram, ctx, 0x40);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr data = frame.local(0x18); // u8[32]
    if (pak.select_bank(bank) != 0) return; // with its status
    for (int i = 0; i < page_blocks; ++i) {
        if (const int32_t error = pak.read(page * page_blocks + i, data)) {
            pak.select_bank(0);
            ctx->r2 = error;
            return;
        }
        const uint16_t added = frame.call(sdk_osSumcalc, data, block_bytes);
        MEM_H(0, sum) = added + MEM_HU(0, sum);
    }
    pak.select_bank(0); // its status is the result
}
