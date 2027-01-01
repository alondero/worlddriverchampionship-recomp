// .wdcghost files: what is written comes back, and nothing else is accepted.
#undef NDEBUG
#include "ghost_fixture.h"
#include "sha256.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>

using namespace wdc;
namespace {
std::vector<uint8_t> sealed(std::vector<uint8_t> file) { // with a checksum that fits again
    const auto digest = sha256(std::span(file).first(file.size() - 32));
    std::copy(digest.begin(), digest.end(), file.end() - 32);
    return file;
}
std::string refusal(const std::vector<uint8_t>& file) {
    auto kept = test_ghost(1000);
    const auto before = kept;
    const auto problem = ghosts::decode(file, kept);
    assert(!problem.empty() && kept == before);
    return problem;
}
size_t find(const std::vector<uint8_t>& file, std::string_view text) {
    const auto at = std::string_view(reinterpret_cast<const char*>(file.data()), file.size()).find(text);
    assert(at != std::string_view::npos);
    return at;
}
}

int main() {
    const auto ghost = test_ghost(123'456);
    const auto file = ghosts::encode(ghost);
    ghosts::Recording read;
    assert(ghosts::decode(file, read).empty() && read == ghost && read.authentic());

    // One changed bit anywhere, or a part of the file.
    for (size_t at = 0; at < file.size(); at += 7) {
        auto changed = file;
        changed[at] ^= 1;
        refusal(changed);
    }
    for (size_t size = 0; size < file.size(); size += 5) refusal({file.begin(), file.begin() + long(size)});
    auto longer = file;
    longer.push_back(0);
    refusal(longer);
    refusal(std::vector<uint8_t>(ghosts::most_file_bytes + 1, 0x5A));

    // A checksum that fits does not help these.
    auto other_rom = file;
    const auto rom = find(file, "e8e3734c");
    other_rom[rom] = 'f';
    assert(refusal(sealed(other_rom)).find("version of the game") != std::string::npos);
    auto claim = file;
    claim[find(file, "123456")] = '9';
    assert(ghosts::decode(sealed(claim), read).empty() && read.total_ms == 923'456); // only driving it again shows that: wdc_verify_ghost
    auto stream = ghost;
    stream.stream.resize(100); // it says 200
    refusal(ghosts::encode(stream));
    stream = ghost;
    stream.stream[0] = 0x7F;
    refusal(ghosts::encode(stream));
    stream = ghost;
    stream.stream.assign(ghosts::most_stream_bytes + 4, 0);
    stream.stream[1] = uint8_t(stream.stream.size() >> 16);
    stream.stream[2] = uint8_t(stream.stream.size() >> 8);
    stream.stream[3] = uint8_t(stream.stream.size());
    refusal(ghosts::encode(stream));

    // Aids, tuning and cheats show, in the recording and for those who read the file.
    auto own_rules = ghost;
    own_rules.rules = R"({"abs":1})";
    auto cheat = ghost;
    cheat.cheats = {"evilrob"};
    for (const auto& changed : {own_rules, cheat}) {
        const auto data = ghosts::encode(changed);
        find(data, R"("authentic":false)");
        assert(ghosts::decode(data, read).empty() && read == changed && !read.authentic());
    }
    find(file, R"("authentic":true)");
    auto no_rules = ghost;
    for (const char* wrong : {"{", "5", "null"}) {
        no_rules.rules = wrong;
        assert(ghosts::encode(no_rules).empty());
    }
    // The description must agree with the setup, and the laps with their number.
    for (const auto& [from, to] : {std::pair{R"("reversed":false)", R"("reversed":true )"}, {R"("mirrored":false)", R"("mirrored":true )"}, {"automatic", "manually "}}) {
        auto changed = file;
        std::copy_n(to, std::string_view(to).size(), changed.begin() + std::ptrdiff_t(find(file, from)));
        refusal(sealed(changed));
    }
    for (const std::vector<int32_t>& laps : {std::vector<int32_t>{}, {123'456}, {-5, 123'461}, {0, 123'456}, {41'000, 41'000, 41'456}}) {
        auto changed = ghost;
        changed.lap_ms = laps;
        refusal(ghosts::encode(changed));
    }

    // The countdown writes 1 for an automatic gearbox and 2 for a manual one.
    for (const auto& [value, manual, accepted] : {std::tuple{0, false, true}, {1, false, true}, {2, true, true}, {3, false, false}}) {
        auto gearbox = ghost;
        gearbox.setup[0x6B] = uint8_t(value);
        assert(ghosts::problem_with(gearbox.setup).empty() == accepted);
        if (accepted) assert(ghosts::race_of(gearbox.setup).manual == manual && ghosts::decode(ghosts::encode(gearbox), read).empty());
    }
    std::cout << "ghost format passed\n";
}
