// Exercise WDC's translated SDK filesystem and reset all RAM/cache state to
// simulate a fresh launch. No filesystem function is mocked.
#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>
#include "controller_pak.h"
#include "native_saves.h"
#include "recomp.h"

extern "C" {
void wdc_pfs_init(uint8_t*, recomp_context*);
void wdc_pfs_allocate_file(uint8_t*, recomp_context*);
void wdc_pfs_find_file(uint8_t*, recomp_context*);
void wdc_pfs_read_write_file(uint8_t*, recomp_context*);
void wdc_pfs_free_blocks(uint8_t*, recomp_context*);
void wdc_pfs_num_files(uint8_t*, recomp_context*);
void sdk_osPfsFileState(uint8_t*, recomp_context*); // osPfsFileState
// The single-threaded harness replaces the SDK's SI access lock queues and
// supplies a deterministic timer count used by ID generation/repair.
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*) {}
void osRecvMesg_recomp(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
void osSendMesg_recomp(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
void wdc_get_count(uint8_t*, recomp_context* ctx) { ctx->r2 = 123456; }
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const auto directory = std::filesystem::temp_directory_path() /
        ("wdc-pfs-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path = directory / "controller.mpk";
    constexpr gpr stack = static_cast<int32_t>(0x807FF000);
    constexpr gpr pfs = static_cast<int32_t>(0x80400000);
    constexpr gpr name = pfs + 0x100, ext = name + 32, number = ext + 32;
    constexpr gpr buffer = pfs + 0x1000, state = pfs + 0x300;
    constexpr int size = 0xB00; // WDC's save menu requires 11 pages per game note
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    auto* rdram = memory.data();
    recomp_context ctx{};
    for (int run = 0; run < 2; ++run) {
        std::fill(memory.begin(), memory.end(), 0);
        std::ifstream rom(argv[1], std::ios::binary);
        assert(rom);
        rom.seekg(0x1000);
        std::vector<char> data(0x100000);
        rom.read(data.data(), data.size());
        assert(rom);
        for (size_t i = 0; i < data.size(); ++i)
            MEM_B(i, static_cast<int32_t>(0x80000400)) = data[i];
        wdc::pak::configure(path);
        ctx = {};
        ctx.r29 = stack;
        ctx.r4 = pfs + 0x200; ctx.r5 = pfs; ctx.r6 = 0;
        wdc_pfs_init(rdram, &ctx);
        std::cout << "InitPak run " << run << ": " << int(ctx.r2) << '\n';
        assert(ctx.r2 == 0);
        // WDC's own company/game codes as seen at the game-side find call.
        MEM_B(0, name) = 0x1A;
        MEM_B(0, ext) = 0x1B;
        ctx.r4 = pfs; ctx.r5 = 0x3544; ctx.r6 = 0x4E574F45; ctx.r7 = name;
        MEM_W(0x10, stack) = static_cast<int32_t>(ext);
        if (run == 0) {
            MEM_W(0x14, stack) = size;
            MEM_W(0x18, stack) = static_cast<int32_t>(number);
            wdc_pfs_allocate_file(rdram, &ctx);
        } else {
            MEM_W(0x14, stack) = static_cast<int32_t>(number);
            wdc_pfs_find_file(rdram, &ctx);
        }
        assert(ctx.r2 == 0);
        const int file_number = MEM_W(0, number);
        for (int i = 0; i < size; ++i) MEM_B(i, buffer) = run == 0 ? (i * 37 + 11) & 255 : 0;
        ctx.r4 = pfs; ctx.r5 = file_number; ctx.r6 = run == 0 ? 1 : 0; ctx.r7 = 0;
        MEM_W(0x10, stack) = size;
        MEM_W(0x14, stack) = static_cast<int32_t>(buffer);
        wdc_pfs_read_write_file(rdram, &ctx);
        assert(ctx.r2 == 0);
        for (int i = 0; i < size; ++i) assert(MEM_BU(i, buffer) == ((i * 37 + 11) & 255));
        ctx.r4 = pfs; ctx.r5 = number;
        wdc_pfs_free_blocks(rdram, &ctx);
        assert(ctx.r2 == 0 && MEM_W(0, number) == (123 - size / 256) * 256);
        ctx.r4 = pfs; ctx.r5 = number; ctx.r6 = number + 4;
        wdc_pfs_num_files(rdram, &ctx);
        assert(ctx.r2 == 0 && MEM_W(0, number) == 16 && MEM_W(4, number) == 1);
        ctx.r4 = pfs; ctx.r5 = file_number; ctx.r6 = state;
        sdk_osPfsFileState(rdram, &ctx);
        assert(ctx.r2 == 0 && MEM_W(0, state) == size);
    }
    // The port's own reader takes over what the game's filesystem wrote: a note
    // with two drivers, in the same file.
    {
        namespace saves = wdc::saves;
        constexpr int records_at = 0xC0, options_at = 0xAB8, unlocks_at = 0xAD0, stride = 0x40;
        std::vector<uint8_t> note(size);
        for (int i = records_at; i < size - 0x20; ++i) note[size_t(i)] = uint8_t(i * 7 + 3);
        std::vector<saves::Driver> drivers;
        for (const int slot : {0, 2}) {
            saves::Driver driver{};
            const std::string named = slot ? "BOSS" : "ALONDERO";
            std::copy(named.begin(), named.end(), driver.begin());
            driver[0x0E] = 0x30; driver[0x0F] = uint8_t(0x39 + slot); // points
            driver[0x2A] = uint8_t(5 + slot);                          // car
            driver[0x2C] = 21;                                         // rank
            std::copy(driver.begin(), driver.end(), note.begin() + slot * stride);
            drivers.push_back(driver);
        }
        ctx.r4 = pfs; ctx.r5 = 0x3544; ctx.r6 = 0x4E574F45; ctx.r7 = name;
        MEM_W(0x10, stack) = static_cast<int32_t>(ext);
        MEM_W(0x14, stack) = static_cast<int32_t>(number);
        wdc_pfs_find_file(rdram, &ctx);
        assert(ctx.r2 == 0);
        const int file_number = MEM_W(0, number);
        for (int i = 0; i < size; ++i) MEM_B(i, buffer) = int8_t(note[size_t(i)]);
        ctx.r4 = pfs; ctx.r5 = file_number; ctx.r6 = 1; ctx.r7 = 0;
        MEM_W(0x10, stack) = size;
        MEM_W(0x14, stack) = static_cast<int32_t>(buffer);
        wdc_pfs_read_write_file(rdram, &ctx);
        assert(ctx.r2 == 0);

        const auto read_all = [](const std::filesystem::path& file) {
            std::ifstream in(file, std::ios::binary);
            return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), {});
        };
        const auto image = read_all(path);
        saves::PakContent content;
        const auto problem = saves::read_pak(image, content);
        if (!problem.empty()) std::cerr << problem << '\n';
        assert(problem.empty() && content.drivers == drivers);
        saves::Shared shared;
        std::copy_n(note.begin() + records_at, shared.track_records.size(), shared.track_records.begin());
        std::copy_n(note.begin() + options_at, shared.options.size(), shared.options.begin());
        std::copy_n(note.begin() + unlocks_at, shared.unlocks.size(), shared.unlocks.begin());
        assert(content.shared == saves::tidy(shared));
        // Into the port's own files and back, byte for byte; the Pak's file stays as it is.
        {
            saves::Store store;
            store.open(directory / "data");
            const auto imported = store.import_pak(path);
            assert(imported.problem.empty() && imported.drivers == 2);
            assert(store.import_pak(path).known == 2);
        }
        saves::Store store;
        store.open(directory / "data");
        assert(store.profiles().size() == 2 && store.shared() == content.shared);
        for (const auto& driver : drivers)
            assert(std::ranges::count(store.profiles(), driver, &saves::Profile::driver) == 1);
        assert(read_all(path) == image);
    }
    // Real InitPak must still report an absent device on an unconnected port.
    ctx.r4 = pfs + 0x200; ctx.r5 = pfs; ctx.r6 = 1;
    wdc_pfs_init(rdram, &ctx);
    assert(ctx.r2 == 1);
    std::filesystem::remove_all(directory);
    std::cout << "PASS: ROM filesystem initialized, allocated, wrote, reopened and read a note\n";
}
