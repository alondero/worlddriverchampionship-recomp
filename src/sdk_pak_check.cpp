#include "sdk_pak.h"

extern "C" {
void sdk_osGetId(uint8_t*, recomp_context*); // OSPfs: reads or repairs the id
void sdk_osCheckId(uint8_t*, recomp_context*); // OSPfs: whether it is still the same Pak
void sdk_osPfsChecker_note_bank_links(uint8_t*, recomp_context*); // OSPfs, out cache: corrupted_init, notes links between banks
void sdk_osPfsChecker_count_page_links(uint8_t*, recomp_context*); // OSPfs, page in the high half, cache: corrupted, links to it, 2 for more
}

// libultra's osPfsChecker. A file is sound if its chain ends in PFS_EOF, no
// page links to its first page, and each later page is linked to exactly once.
// Unsound files are deleted and the pages of no file are freed.
namespace {
using namespace wdc::pfs;

// __OSInodeCache, 0x201 bytes: one table and its bank, then which banks link to
// the pages of others: a bit for the linking bank (modulo 8) in a byte for four
// pages of a target bank (modulo 8).
constexpr int cached_bank = 0x100, cached_links = 0x101, link_bytes = 0x100;
constexpr int no_bank = 0xFF;
int link_byte(uint16_t unit) { return page_of(unit) / 4 + bank_of(unit) % 8 * 32; }
int link_bit(int bank) { return 1 << bank % 8; }

// A damaged table is not the end of a check: its files are judged as they are.
bool fatal(int32_t error) { return error != 0 && error != PFS_ERR_INCONSISTENT; }
}

// sdk_osPfsChecker(OSPfs): osPfsChecker. Checks and repairs all files.
// PFS_CORRUPTED in the handle's status tells whether any had to be deleted. A
// changed Pak is taken over first.
extern "C" void sdk_osPfsChecker(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x488);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr cache = frame.local(0x38), directory = frame.local(0x25C);
    const gpr table = frame.local(0x27C), checked = frame.local(0x37C);
    // A u16 for each file. A Pak has 16; the ROM would overrun its stack with more.
    const auto next_page = [&](int32_t file) {
        wdc_require_guest_index(file, 16);
        return entry(frame.local(0x23C), file);
    };
    const auto finish = [&](int32_t result) { ctx->r2 = result; };
    // An __OSInodeUnit goes in the high half of its register; the low half is
    // whatever the stack held.
    constexpr int second_argument = 4; // its place on the stack
    const auto links_to = [&](uint16_t unit) {
        MEM_H(second_argument, frame.local(0)) = unit;
        return int32_t(frame.call(sdk_osPfsChecker_count_page_links, pak.pfs, MEM_W(second_argument, frame.local(0)), cache));
    };

    int32_t error = frame.call(sdk_osCheckId, pak.pfs);
    if (error == PFS_ERR_NEW_PACK) error = frame.call(sdk_osGetId, pak.pfs);
    if (error != 0) return finish(error);
    if ((error = frame.call(sdk_osPfsChecker_note_bank_links, pak.pfs, cache)) != 0) return finish(error);

    int deleted = 0;
    for (int32_t file = 0; file < pak.get(dir_size); ++file) {
        if ((error = pak.read(pak.directory_block(file), directory)) != 0) return finish(error);
        const bool company = MEM_HU(company_code, directory) != 0, game = MEM_W(game_code, directory) != 0;
        if (!company && !game) continue;
        if (company && game) {
            uint16_t unit = MEM_HU(start_page, directory);
            int links_expected = 0, table_bank = no_bank;
            bool wrong_links = false;
            while (pak.names_page(unit)) {
                if (table_bank != bank_of(unit)) {
                    table_bank = bank_of(unit);
                    if (fatal(error = pak.read_inode(table, table_bank))) return finish(error);
                }
                wrong_links = links_to(unit) != links_expected;
                if (wrong_links) break;
                links_expected = 1;
                unit = AT_HU(entry(table, page_of(unit)));
            }
            if (!wrong_links && unit == PFS_EOF) continue;
        }
        MEM_H(company_code, directory) = 0;
        MEM_W(game_code, directory) = 0;
        MEM_H(start_page, directory) = 0;
        MEM_B(dir_status, directory) = 0;
        MEM_H(data_sum, directory) = 0;
        if ((error = pak.select_first_bank()) != 0) return finish(error);
        if ((error = pak.write(pak.directory_block(file), directory)) != 0) return finish(error);
        ++deleted;
    }

    // Rebuild every table from the files that are left.
    constexpr int low_half = 2;
    const auto links_on = [&](uint16_t unit) { return unit >= MEM_HU(inode_start_page + low_half, pak.pfs); };
    for (int32_t file = 0; file < pak.get(dir_size); ++file) {
        if ((error = pak.read(pak.directory_block(file), directory)) != 0) return finish(error);
        const bool used = MEM_HU(company_code, directory) != 0 && MEM_W(game_code, directory) != 0;
        const uint16_t start = MEM_HU(start_page, directory);
        AT_H(next_page(file)) = used && links_on(start) ? start : 0;
    }
    for (int bank = 0; bank < pak.bank_count(); ++bank) {
        if (fatal(error = pak.read_inode(table, bank))) return finish(error);
        const int32_t first = pak.first_page(bank);
        wdc_require_guest_index(first, bank_pages + 1);
        int32_t page = 0;
        for (; page < first; ++page) AT_H(entry(checked, page)) = AT_HU(entry(table, page));
        for (; page < bank_pages; ++page) AT_H(entry(checked, page)) = PFS_PAGE_NOT_USED;
        for (int32_t file = 0; file < pak.get(dir_size); ++file) {
            const gpr next = next_page(file);
            while (bank_of(AT_HU(next)) == bank && links_on(AT_HU(next))) {
                const int at = page_of(AT_HU(next));
                const uint16_t unit = AT_HU(entry(table, at));
                AT_H(entry(checked, at)) = unit;
                AT_H(next) = unit;
            }
        }
        if ((error = pak.write_inode(checked, bank)) != 0) return finish(error);
    }
    const int32_t others = pak.get(status) & ~PFS_CORRUPTED;
    MEM_W(status, pak.pfs) = deleted != 0 ? others | PFS_CORRUPTED : others;
    finish(0);
}

// sdk_osPfsChecker_note_bank_links(OSPfs, out __OSInodeCache): corrupted_init. Notes for every
// group of pages which other banks link to it, so that sdk_osPfsChecker_count_page_links only reads
// the tables that matter.
extern "C" void sdk_osPfsChecker_note_bank_links(uint8_t* rdram, recomp_context* ctx) {
    const gpr cache = ctx->r5;
    const Frame frame(rdram, ctx, 0x130);
    const Pak pak(rdram, frame, ctx->r4);
    const gpr table = frame.local(0x20);
    wdc_require_guest_range(cache, cached_links + link_bytes, 2);
    for (int i = 0; i < link_bytes; ++i) MEM_B(cached_links + i, cache) = 0;
    MEM_B(cached_bank, cache) = no_bank;
    for (int bank = 0; bank < pak.bank_count(); ++bank) {
        const int32_t first = pak.first_page(bank);
        if (const int32_t error = pak.read_inode(table, bank); fatal(error)) {
            ctx->r2 = error;
            return;
        }
        for (int32_t page = first; page < bank_pages; ++page) {
            const uint16_t unit = AT_HU(entry(table, page));
            if (pak.links_on(unit) && bank_of(unit) != bank) MEM_B(cached_links + link_byte(unit), cache) |= link_bit(bank);
        }
    }
    ctx->r2 = 0;
}

// sdk_osPfsChecker_count_page_links(OSPfs, page as bank and page in the high half,
// __OSInodeCache): corrupted. How many pages link to this one, counting no
// further than 2. An error reading a table is returned as if it were the count.
extern "C" void sdk_osPfsChecker_count_page_links(uint8_t* rdram, recomp_context* ctx) {
    const uint16_t unit = uint32_t(ctx->r5) >> 16;
    const gpr cache = ctx->r6;
    const Frame frame(rdram, ctx, 0x30);
    const Pak pak(rdram, frame, ctx->r4);
    wdc_require_guest_range(cache, cached_links + link_bytes, 2);
    int links = 0;
    for (int bank = 0; bank < pak.bank_count(); ++bank) {
        const int32_t first = pak.first_page(bank);
        if (bank != bank_of(unit) && !(MEM_BU(cached_links + link_byte(unit), cache) & link_bit(bank))) continue;
        if (bank != MEM_BU(cached_bank, cache)) {
            if (const int32_t error = pak.read_inode(cache, bank); fatal(error)) {
                ctx->r2 = error;
                return;
            }
            MEM_B(cached_bank, cache) = bank;
        }
        for (int32_t page = first; links < 2 && page < bank_pages; ++page)
            links += AT_HU(entry(cache, page)) == unit;
        if (links == 2) break;
    }
    ctx->r2 = links;
}
