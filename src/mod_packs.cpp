#include "mod_packs.h"
#include "audio_packs.h"
#include "pack_files.h"
#include "texture_packs.h"
#include <map>
#include <mutex>

namespace wdc::mods {
namespace {
std::mutex mutex;
std::vector<Pack> audio_in_use;
std::map<std::filesystem::path, std::string> audio_problems;

// Called for one change after the other.
void use(const Used& used) {
    std::vector<texture_packs::Pack> textures;
    for (const auto& pack : used.textures) {
        texture_packs::Pack made;
        made.name = pack.mod + "/" + pack_files::utf8(pack.path.filename());
        made.path = pack.path;
        textures.push_back(std::move(made));
    }
    texture_packs::set_mod_packs(std::move(textures));
    // Sounds load again when they are set, which would stop the music for nothing.
    if (std::lock_guard lock(mutex); used.audio == audio_in_use) return;
    std::vector<std::filesystem::path> folders;
    for (const auto& pack : used.audio) folders.push_back(pack.path);
    const auto problems = audio_packs::set_mod_packs(folders);
    std::lock_guard lock(mutex);
    audio_in_use = used.audio;
    audio_problems.clear();
    for (size_t i = 0; i < folders.size(); ++i) if (!problems[i].empty()) audio_problems[folders[i]] = problems[i];
}
}

void connect_packs() { set_consumer(use); }
std::vector<std::string> pack_problems(const Mod& mod) {
    std::vector<std::string> result;
    const auto add = [&](const std::filesystem::path& folder, const std::string& problem) { result.push_back(pack_files::utf8(folder.filename()) + " is not used. " + problem + "."); };
    for (const auto& pack : texture_packs::mod_packs())
        if (!pack.problem.empty() && std::ranges::find(mod.provides.textures, pack.path) != mod.provides.textures.end()) add(pack.path, pack.problem);
    std::lock_guard lock(mutex);
    for (const auto& folder : mod.provides.audio)
        if (const auto found = audio_problems.find(folder); found != audio_problems.end()) add(folder, found->second);
    return result;
}
}
