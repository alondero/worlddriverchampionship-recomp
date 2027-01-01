#undef NDEBUG
// Which texture packs are used and in what order, and how the picture settings
// that go with them reach RT64. No graphics device or ROM.
#include "texture_packs.h"
#include "graphics_rt64.h"
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <fstream>

using namespace wdc;
namespace fs = std::filesystem;

namespace {
void write(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}
std::vector<std::string> names(const std::vector<texture_packs::Pack>& packs) {
    std::vector<std::string> result;
    for (const auto& pack : packs) result.push_back(pack.name);
    return result;
}
using Names = std::vector<std::string>;

void checks_databases() {
    using texture_packs::check_database;
    const auto with_path = [](const std::string& path) { return R"({"textures":[{"path":")" + path + R"("}]})"; };
    assert(check_database("{}").empty());
    assert(check_database(R"({"textures":[{"hashes":{"rt64":"0123456789abcdef"}}]})").empty());
    for (const char* good : {"road.png", "a/b/road.png", "a\\\\b\\\\road.png", "..road/x..y.png", "a/.../b.png"})
        assert(check_database(with_path(good)).empty());
    for (const char* bad : {"../road.png", "a/../../road.png", "a/..", "..", "/etc/road.png", "a\\\\..\\\\..\\\\road.png",
                            "\\\\\\\\server\\\\road.png", "C:/road.png", "C:road.png", "a\\u0000b.png"})
        assert(!check_database(with_path(bad)).empty());
    for (const char* damaged : {"", "{", "[]", "3", R"({"textures":3})", R"({"textures":[3]})", R"({"textures":[{"path":3}]})"})
        assert(!check_database(damaged).empty());
}

void scans_and_orders(const fs::path& root) {
    const auto directory = root / "scan";
    assert(texture_packs::scan(directory).empty()); // no folder at all
    write(directory / "b-folder/0123456789abcdef.png", "x");
    write(directory / "a-archive.RTZ", "PK\3\4");
    write(directory / "c-bad.rtz", "no");
    write(directory / "d-escapes/rt64.json", R"({"textures":[{"path":"../../secret.png"}]})");
    write(directory / "e-damaged/rt64.json", "{");
    write(directory / ".hidden/x.png", "x");
    write(directory / "readme.txt", "x");
    std::error_code error;
    fs::create_directory_symlink(root, directory / "z-link", error); // needs a right on Windows
    auto packs = texture_packs::scan(directory);
    assert((names(packs) == Names{"a-archive.RTZ", "b-folder", "c-bad.rtz", "d-escapes", "e-damaged"}));
    assert(packs[0].usable() && packs[1].usable());
    for (size_t i = 2; i < packs.size(); ++i) assert(packs[i].enabled && !packs[i].problem.empty() && !packs[i].usable());

    std::swap(packs[0], packs[1]);
    packs[1].enabled = false;
    assert(texture_packs::save(directory, packs));
    assert(texture_packs::scan(directory) == packs);
    write(directory / "0-new/x.png", "x"); // a new pack goes last, and one that left is forgotten
    fs::remove_all(directory / "e-damaged");
    packs = texture_packs::scan(directory);
    assert((names(packs) == Names{"b-folder", "a-archive.RTZ", "c-bad.rtz", "d-escapes", "0-new"}) && !packs[1].enabled);
    for (const char* damaged : {"", "{", "[]", R"({"packs":3})", R"({"packs":[3,{},{"name":3},{"name":"b-folder","enabled":"no"}]})"}) {
        write(directory / "packs.json", damaged);
        const auto found = texture_packs::scan(directory);
        assert(found.size() == 5);
        for (const auto& pack : found) assert(pack.enabled);
    }
}

void keeps_the_players_choice(const fs::path& root) {
    const auto data = root / "data";
    const auto folder = data / "texture-packs";
    for (const char* name : {"a", "b", "c"}) write(folder / name / "0123456789abcdef.png", "x");
    texture_packs::open(data);
    assert(texture_packs::directory() == folder);
    auto revision = texture_packs::revision();
    assert(revision > 0);
    const auto changed = [&] { return std::exchange(revision, texture_packs::revision()) != revision; };
    assert((names(texture_packs::load_order()) == Names{"c", "b", "a"})); // the last one that RT64 gets wins
    texture_packs::move("c", -1);
    assert(changed() && (names(texture_packs::packs()) == Names{"a", "c", "b"}));
    texture_packs::move("a", 5);
    assert(changed() && (names(texture_packs::packs()) == Names{"c", "b", "a"}));
    texture_packs::move("c", -1);
    texture_packs::move("none", 1);
    texture_packs::set_enabled("none", false);
    texture_packs::set_enabled("b", true);
    assert(!changed());
    texture_packs::set_enabled("b", false);
    assert(changed() && (names(texture_packs::load_order()) == Names{"a", "c"}));
    texture_packs::rescan();
    assert(!changed());
    texture_packs::open(data); // the next start
    assert(!changed() && (names(texture_packs::packs()) == Names{"c", "b", "a"}) && !texture_packs::packs()[1].enabled);

    // A pack that the renderer refused stays out until the player tries again.
    texture_packs::report_problem("a", "It cannot be opened");
    texture_packs::rescan();
    assert((names(texture_packs::load_order()) == Names{"c"}));
    texture_packs::set_enabled("a", false);
    texture_packs::set_enabled("a", true);
    assert((names(texture_packs::load_order()) == Names{"a", "c"}));
}

void dumps_only_when_asked(const fs::path& root) {
    assert(!texture_packs::dumping());
    texture_packs::set_dumping(true);
    assert(texture_packs::dumping() && texture_packs::dump_directory() == root / "data/texture-dump");
    texture_packs::set_dumping(false);
    assert(!texture_packs::dumping());
}

void maps_the_filter() {
    graphics::Settings settings;
    assert(settings.anisotropy == 16 && settings.texture_packs);
    for (const auto& [asked, used] : {std::pair{-5, 1}, {0, 1}, {1, 1}, {2, 2}, {3, 2}, {4, 4}, {7, 4}, {8, 8}, {12, 8}, {16, 16}, {100, 16}}) {
        settings.anisotropy = asked;
        assert(graphics::normalize(settings).anisotropy == used);
        RT64::UserConfiguration config;
        graphics::configure(config, settings);
        assert(config.anisotropy == used);
    }
    graphics::set_value(settings, "anisotropic_filtering", 4);
    graphics::set_value(settings, "texture_packs", 0);
    assert(settings.anisotropy == 4 && !settings.texture_packs);
}
}

int main() {
    const auto root = fs::temp_directory_path() /
        ("wdc-packs-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    checks_databases();
    scans_and_orders(root);
    keeps_the_players_choice(root);
    dumps_only_when_asked(root);
    maps_the_filter();
    fs::remove_all(root);
}
