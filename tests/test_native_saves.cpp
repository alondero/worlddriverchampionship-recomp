#undef NDEBUG
#include "atomic_file.h"
#include "native_saves.h"
#include "sha256.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>
#include <set>

// The port's own saves and the files of ghosts and replays, without a ROM.
namespace fs = std::filesystem;
using namespace wdc;

namespace {
void put32(uint8_t* at, uint32_t value) { for (int i = 0; i < 4; ++i) at[i] = uint8_t(value >> (24 - 8 * i)); }
void put16(uint8_t* at, uint16_t value) { at[0] = uint8_t(value >> 8); at[1] = uint8_t(value); }
saves::Driver driver(const char* name, int32_t points, uint32_t gt1_cups, uint32_t gt2_cups) {
    saves::Driver d{};
    std::memcpy(d.data(), name, std::min<size_t>(std::strlen(name), 12));
    put32(&d[0xC], uint32_t(points));
    put32(&d[0x10], gt1_cups);
    put32(&d[0x14], gt2_cups);
    put32(&d[0x18], 4321);
    put32(&d[0x1C], 0x1F00F);
    put32(&d[0x20], 0x2A5A5);
    put32(&d[0x24], 7);
    put16(&d[0x28], 12);
    d[0x2A] = 14; d[0x2B] = 2; d[0x2C] = 9; d[0x2D] = 3; d[0x2E] = 1; d[0x2F] = 0x12;
    return d;
}
saves::Shared shared(int lap_hundredths, int speed) {
    saves::Shared s{};
    for (size_t i = 0; i < saves::records; ++i) {
        uint8_t* r = s.track_records.data() + i * saves::record_bytes;
        std::memcpy(r, "LAPPER", 7);
        std::memcpy(r + 0xC, "RACERRACERRA", 12);   // 12 letters leave no room for an end
        std::memcpy(r + 0x18, "SPEEDY", 7);
        const int lap = lap_hundredths + int(i), race = lap * 3;
        put16(r + 0x24, uint16_t(lap / 100)); r[0x28] = uint8_t(lap % 100);
        put16(r + 0x26, uint16_t(race / 100)); r[0x29] = uint8_t(race % 100);
        r[0x2A] = uint8_t(speed);
    }
    for (size_t i = 0; i < s.options.size(); ++i) s.options[i] = uint8_t(i + 1);
    put32(&s.unlocks[0], 0x15); put32(&s.unlocks[4], 0x3); put32(&s.unlocks[8], 0x00F00F00); put32(&s.unlocks[12], 0x1);
    return s;
}
// A Pak with one note of eleven pages, which do not follow each other.
std::vector<uint8_t> pak(const std::vector<saves::Driver>& drivers, const saves::Shared& common, bool first_table_broken = false) {
    std::vector<uint8_t> image(saves::pak_bytes);
    const int pages[] = {9, 5, 77, 78, 20, 21, 22, 127, 30, 31, 32};
    std::vector<uint8_t> note(0xB00);
    for (size_t i = 0; i < drivers.size(); ++i) std::copy(drivers[i].begin(), drivers[i].end(), note.begin() + ptrdiff_t(i * 0x40));
    std::copy(common.track_records.begin(), common.track_records.end(), note.begin() + 0xC0);
    std::copy(common.options.begin(), common.options.end(), note.begin() + 0xAB8);
    std::copy(common.unlocks.begin(), common.unlocks.end(), note.begin() + 0xAD0);
    for (const int table : {1, 2}) {
        for (int page = 5; page < 128; ++page) put16(&image[size_t(table * 256 + page * 2)], 3);
        for (size_t i = 0; i < std::size(pages); ++i)
            put16(&image[size_t(table * 256 + pages[i] * 2)], uint16_t(i + 1 < std::size(pages) ? pages[i + 1] : 1));
    }
    if (first_table_broken) put16(&image[256 + 77 * 2], 5); // round and round
    for (size_t i = 0; i < std::size(pages); ++i) std::copy_n(note.begin() + ptrdiff_t(i * 256), 256, image.begin() + pages[i] * 256);
    uint8_t* entry = &image[3 * 256 + 2 * 32];
    std::memcpy(entry, "NWOE54", 6);
    put16(entry + 6, uint16_t(pages[0]));
    return image;
}
ghosts::Recording recording(ghosts::Kind kind, int place, int laps, int car, int32_t total_ms) {
    ghosts::Recording r;
    r.kind = kind;
    r.player = "TESTER";
    r.created = 1700000000 + total_ms;
    r.total_ms = total_ms;
    r.best_lap_ms = total_ms / laps;
    r.lap_ms.assign(size_t(laps), total_ms / laps);
    const auto set = [&](int at, int value) { put32(&r.setup[size_t(at)], uint32_t(value)); };
    set(0x0, 1); set(0x4, 1); set(0x8, car); set(0x28, 1); set(0x68, 1);
    set(0x70, place); set(0x74, 1); set(0x7C, 1); set(0x80, laps);
    set(0x84, kind == ghosts::Kind::Ghost ? ghosts::TimeAttack : ghosts::Arcade);
    r.stream.assign(200, 0x5A);
    put32(r.stream.data(), 200);
    return r;
}
void write(const fs::path& file, std::span<const uint8_t> data) {
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
}
size_t count(const fs::path& folder) {
    size_t n = 0;
    std::error_code error;
    for ([[maybe_unused]] const auto& entry : fs::directory_iterator(folder, error)) ++n;
    return n;
}

void digests() {
    const auto of = [](std::string_view text) { return hex(sha256({reinterpret_cast<const uint8_t*>(text.data()), text.size()})); };
    assert(of("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    assert(of("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    assert(of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    assert(of(std::string(1000, 'a')) == "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3");
}

void profiles(const fs::path& root) {
    saves::Store store;
    store.open(root);
    assert(store.profiles().empty() && !store.shared());
    const auto first = driver("ROSS", 120'000, 0xFFFFF, 0xFFF1B);
    const auto id = store.create(first);
    assert(id == "ross");
    // The same name again, one that no file can have, and many of them.
    assert(store.create(driver("Ross", 1, 0, 0)) == "ross-2");
    assert(store.create(driver("../../A B", 1, 0, 0)) == "a-b");
    assert(store.create(driver("!!!", 1, 0, 0)) == "driver");
    std::set<std::string> ids;
    for (int i = 0; i < 200; ++i) ids.insert(store.create(driver("MANY", i, 0, 0)));
    assert(ids.size() == 200 && !ids.contains("") && store.profiles().size() == 204);
    for (const auto& many : ids) assert(saves::safe_id(many) && store.remove(many));
    assert(store.profiles().size() == 4 && count(root / "saves" / "profiles") == 4);

    const auto info = store.profile(id)->info();
    assert(info.name == "ROSS" && info.points == 120'000 && info.events == 12 && info.seconds == 4321 && info.rank == 9 && info.car == 14);
    // 0x1B is 3, 2, 1, 0 from the lowest pair on.
    assert(info.cups[0] == 3 && info.cups[1] == 2 && info.cups[2] == 1 && info.cups[3] == 0 && info.won(0) == 1 && info.won(1) == 1);

    auto later = first;
    put32(&later[0xC], 250'000);
    std::memcpy(&later[5], "JUNK", 4);              // after the end of the name
    assert(store.update(id, later) && store.save_shared(shared(6000, 80)));
    store.set_last_profile(id);
    const auto written = fs::last_write_time(root / "saves" / "profiles" / "ross.json");
    assert(store.update(id, later) && fs::last_write_time(root / "saves" / "profiles" / "ross.json") == written);
    assert(!store.update("nobody", later) && !store.remove("nobody"));

    saves::Store again;
    again.open(root);
    assert(again.last_profile() == id && again.profiles().size() == 4 && *again.shared() == shared(6000, 80));
    assert(again.profile(id)->driver == saves::tidy(later) && again.profile(id)->info().points == 250'000);
    assert(again.remove(id) && again.last_profile().empty() && !fs::exists(root / "saves" / "profiles" / "ross.json"));

    // A file that cannot be written leaves the old one and the old values.
    fs::rename(root / "saves" / "shared.json", root / "saves" / "kept");
    fs::create_directories(root / "saves" / "shared.json" / "full"); // in the way of the new file
    assert(!again.save_shared(shared(5000, 90)) && *again.shared() == shared(6000, 80));
    for (const auto& item : fs::directory_iterator(root / "saves")) assert(item.path().extension() != ".tmp");
    fs::remove_all(root / "saves" / "shared.json");
    fs::rename(root / "saves" / "kept", root / "saves" / "shared.json");
    saves::Store third;
    third.open(root);
    assert(*third.shared() == shared(6000, 80));
}

void broken_files(const fs::path& root) {
    const std::string cut = "{\"version\": 1, \"driver\": \"524F", newer = "{\"version\": 9}", empty_name = "{\"version\":1,\"driver\":\"" + std::string(96, '0') + "\"}";
    const auto text = [](const std::string& s) { return std::span(reinterpret_cast<const uint8_t*>(s.data()), s.size()); };
    write(root / "saves" / "profiles" / "cut.json", text(cut));
    write(root / "saves" / "profiles" / "newer.json", text(newer));
    write(root / "saves" / "profiles" / "nameless.json", text(empty_name));
    write(root / "saves" / "shared.json", text(cut));
    write(root / "ghosts" / "cut.wdcghost", text(cut));
    saves::Store store;
    store.open(root);
    assert(store.profiles().empty() && !store.shared() && store.library(ghosts::Kind::Ghost).empty());
    for (const auto& [file, was] : {std::pair{root / "saves" / "profiles" / "cut.json.broken", cut}, {root / "saves" / "profiles" / "newer.json.broken", newer},
             {root / "saves" / "shared.json.broken", cut}, {root / "ghosts" / "cut.wdcghost", cut}}) {
        const auto kept = files::read(file, 4096);
        assert(kept && std::ranges::equal(*kept, text(was)));
    }
    assert(store.create(driver("CUT", 5, 0, 0)) == "cut" && store.save_shared(shared(6000, 80)));
}

void import(const fs::path& root) {
    const auto one = driver("ONE", 99'999'999, 0x12345, 0x6789A), two = driver("TWELVELETTER", 0, 0xFFFFF, 0xFFFFF);
    const auto common = shared(6000, 80);
    saves::PakContent content;
    for (const bool broken : {false, true}) {
        assert(saves::read_pak(pak({one, two}, common, broken), content).empty());
        assert(content.drivers.size() == 2 && content.drivers[0] == one && content.drivers[1] == two && content.shared == common);
    }
    assert(!saves::read_pak(std::vector<uint8_t>(saves::pak_bytes), content).empty());
    assert(!saves::read_pak(std::vector<uint8_t>(100), content).empty());

    write(root / "old.mpk", pak({one, two}, common));
    saves::Store store;
    store.open(root);
    auto result = store.import_pak(root / "old.mpk");
    assert(result.problem.empty() && result.drivers == 2 && result.known == 0);
    assert(store.profile("one")->driver == one && store.profile("twelveletter")->driver == two && *store.shared() == common);
    result = store.import_pak(root / "old.mpk");
    assert(result.problem.empty() && result.drivers == 0 && result.known == 2 && store.profiles().size() == 2);
    assert(!store.import_pak(root / "none.mpk").problem.empty());

    // The better records stay, whichever side has them, and nothing is locked again.
    auto own = shared(5990, 70);
    put32(&own.unlocks[0], 0x40);
    own.options[0] = 99;
    const auto both = saves::merge(own, common);
    assert(std::equal(both.track_records.begin(), both.track_records.begin() + 0x18, own.track_records.begin()));
    assert(both.track_records[0x2A] == 80 && both.unlocks[3] == 0x55 && both.options[0] == 99);
    const auto other = saves::merge(common, own);
    assert(other.track_records == both.track_records && other.unlocks == both.unlocks && other.options == common.options);
}

void library(const fs::path& root) {
    using ghosts::Kind;
    saves::Store store;
    store.open(root);
    auto slow = recording(Kind::Ghost, 1, 3, 14, 200'000), fast = recording(Kind::Ghost, 1, 3, 2, 190'120);
    fast.rules = R"({"abs":1})";
    fast.cheats = {"evilrob"};
    const auto slow_file = store.add(slow), fast_file = store.add(fast);
    assert(slow_file == "hawaii-b-reversed-3-laps-ram-venom-gtr-b-3.20.000.wdcghost");
    assert(store.add(slow) != slow_file && store.add(recording(Kind::Ghost, 1, 4, 2, 250'000)).size() && store.add(recording(Kind::Ghost, 2, 3, 2, 90'000)).size());
    assert(store.add(recording(Kind::Replay, 1, 3, 2, 100'000)).ends_with(".wdcreplay"));
    for (int i = 0; i < 100; ++i) assert(!store.add(recording(Kind::Replay, 3, 2, 2, 100'000 + i)).empty());

    saves::Store again;
    again.open(root);
    assert(again.library(Kind::Ghost).size() == 5 && again.library(Kind::Replay).size() == 101);
    const auto best = again.fastest(ghosts::race_of(slow.setup));
    assert(best && best->file == fast_file && best->recording.total_ms == 190'120 && !best->recording.authentic() && best->race.car == 2);
    assert(*again.load(Kind::Ghost, fast_file) == fast && *again.load(Kind::Ghost, slow_file) == slow);
    assert(again.library(Kind::Ghost).front().recording.created >= again.library(Kind::Ghost).back().recording.created);
    std::string problem;
    write(root / "outside.wdcghost", ghosts::encode(slow));
    // One from elsewhere is a rival, whatever it is called, and comes in once.
    assert(!again.import_race(root / "outside.wdcghost").file.starts_with("rival-") && again.library(Kind::Ghost).size() == 5); // the player's own, back again
    write(root / "rival.wdcghost", ghosts::encode(recording(Kind::Ghost, 1, 3, 14, 195'000)));
    const auto rival = again.import_race(root / "rival.wdcghost");
    assert(rival.problem.empty() && rival.file.starts_with("rival-") && rival.total_ms == 195'000);
    assert(again.import_race(root / "rival.wdcghost").file == rival.file && again.library(Kind::Ghost).size() == 6);
    saves::Store reread;
    reread.open(root);
    for (const auto& entry : reread.library(Kind::Ghost)) assert(entry.elsewhere == (entry.file == rival.file));
    assert(again.remove(Kind::Ghost, rival.file));
    write(root / "text.wdcghost", std::vector<uint8_t>(50, 'x'));
    assert(!again.import_race(root / "text.wdcghost").problem.empty() && !again.import_race(root / "missing").problem.empty());
    for (const auto* name : {"../outside.wdcghost", "..\\outside.wdcghost", "", "nothing.wdcghost"}) {
        assert(!again.load(Kind::Ghost, name, &problem) && !problem.empty() && !again.remove(Kind::Ghost, name));
    }
    assert(fs::exists(root / "outside.wdcghost"));
    assert(again.remove(Kind::Ghost, fast_file) && !fs::exists(root / "ghosts" / fast_file) && again.fastest(ghosts::race_of(slow.setup))->recording.total_ms == 200'000);

    // Nothing that the game could not run gets in.
    for (const auto& [at, value] : {std::pair{0x8, 35}, {0x70, 12}, {0x74, 3}, {0x80, 0}, {0x80, 21}, {0x84, 10}, {0x4, 9}, {0x94, -1}}) {
        auto wrong = slow;
        put32(&wrong.setup[size_t(at)], uint32_t(value));
        assert(!ghosts::problem_with(wrong.setup).empty() && store.add(wrong).empty());
    }
}
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const fs::path root = argv[1];
    fs::remove_all(root);
    digests();
    profiles(root / "profiles");
    broken_files(root / "broken");
    import(root / "import");
    library(root / "library");
    fs::remove_all(root);
    std::cout << "native saves passed\n";
}
