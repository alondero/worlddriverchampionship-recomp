#include "render3d_packs.h"
#include "log.h"
#include "pack_files.h"
#include "render3d_dds.h"
#include "texture_packs.h"
#include "xxHash/xxh3.h"
#include "gbi/rt64_f3d.h"
#include "common/rt64_filesystem_zip.h"
#include "common/rt64_replacement_database.h"
#include "common/rt64_load_types.h"
#include "common/rt64_tmem_hasher.h"
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>

namespace wdc::render3d {
namespace {
constexpr uint32_t largest_side = 1024; // of a picture that is kept: a course has more than a hundred
constexpr size_t most_kept = 512;

namespace fs = std::filesystem;

// A pack that is a folder. RT64's own class for it is C++17 only.
class Folder : public RT64::FileSystem {
    fs::path root_;
    std::vector<std::string> files_;
    struct Place : RT64::FileSystemIteratorImplementation {
        const std::vector<std::string>& files;
        size_t at;
        Place(const std::vector<std::string>& f, size_t a) : files(f), at(a) {}
        const std::string& value() override { return files[at]; }
        void increment() override { ++at; }
        bool compare(const FileSystemIteratorImplementation* other) const override { return at == static_cast<const Place*>(other)->at; }
    };
public:
    explicit Folder(fs::path root) : root_(std::move(root)) {
        std::error_code error;
        for (fs::recursive_directory_iterator it(root_, error), end; !error && it != end; it.increment(error)) {
            std::error_code ignored;
            if (it->is_regular_file(ignored)) files_.push_back(pack_files::utf8(it->path().lexically_relative(root_)));
        }
    }
    Iterator begin() const override { return {std::make_shared<Place>(files_, 0)}; }
    Iterator end() const override { return {std::make_shared<Place>(files_, files_.size())}; }
    using FileSystem::load;
    bool load(const std::string& path, uint8_t* data, size_t bytes) const override {
        std::ifstream in(root_ / pack_files::from_utf8(path), std::ios::binary);
        return in && in.read(reinterpret_cast<char*>(data), std::streamsize(bytes)) && size_t(in.gcount()) == bytes;
    }
    size_t getSize(const std::string& path) const override {
        std::error_code error;
        const auto bytes = fs::file_size(root_ / pack_files::from_utf8(path), error);
        return error ? 0 : size_t(bytes);
    }
    bool exists(const std::string& path) const override {
        std::error_code error;
        return !path.empty() && fs::is_regular_file(root_ / pack_files::from_utf8(path), error);
    }
    // Nothing for a file that is not there or not in the pack.
    std::string makeCanonical(const std::string& path) const override {
        std::error_code error;
        const auto top = fs::canonical(root_, error);
        if (error) return {};
        const auto file = fs::canonical(root_ / pack_files::from_utf8(path), error);
        if (error) return {};
        const std::string inside = pack_files::utf8(file.lexically_relative(top));
        return pack_files::stays_inside(inside) ? inside : std::string();
    }
};

Image halved(const Image& image) {
    Image out;
    out.width = std::max(image.width / 2, 1u);
    out.height = std::max(image.height / 2, 1u);
    out.pixels.resize(size_t(out.width) * out.height * 4);
    for (uint32_t y = 0; y < out.height; ++y)
        for (uint32_t x = 0; x < out.width; ++x)
            for (uint32_t c = 0; c < 4; ++c) {
                const uint32_t x1 = std::min(x * 2 + 1, image.width - 1), y1 = std::min(y * 2 + 1, image.height - 1);
                const auto at = [&](uint32_t px, uint32_t py) { return uint32_t(image.pixels[(size_t(py) * image.width + px) * 4 + c]); };
                out.pixels[(size_t(y) * out.width + x) * 4 + c] = uint8_t((at(x * 2, y * 2) + at(x1, y * 2) + at(x * 2, y1) + at(x1, y1) + 2) / 4);
            }
    return out;
}
}

struct Packs::Parts {
    struct Pack {
        std::string name;
        std::unique_ptr<RT64::FileSystem> files;
        std::unordered_map<uint64_t, RT64::ReplacementResolvedPath> paths; // by hash
        uint32_t version = RT64::TMEMHasher::CurrentHashVersion;
    };
    std::vector<Pack> packs;     // a later one wins
    uint64_t revision = 0;       // of texture_packs, which starts at 1
    bool wanted = false;
    std::mutex mutex;            // of `kept`
    std::map<std::pair<size_t, std::string>, ImageRef> kept; // by pack and file; null if it cannot be used

    static Pack open(const texture_packs::Pack& from) {
        using Database = RT64::ReplacementDatabase;
        Pack pack;
        pack.name = from.name;
        if (fs::is_regular_file(from.path)) pack.files = RT64::FileSystemZip::create(from.path, "");
        else pack.files = std::make_unique<Folder>(from.path);
        if (!pack.files) return pack;
        Database database;
        if (std::vector<uint8_t> bytes; pack.files->exists(RT64::ReplacementDatabaseFilename) && pack.files->load(RT64::ReplacementDatabaseFilename, bytes)) {
            // An archive's was not looked at yet, see src/renderer.cpp.
            if (!texture_packs::check_database({reinterpret_cast<const char*>(bytes.data()), bytes.size()}).empty()) return pack;
            database = nlohmann::json::parse(bytes.begin(), bytes.end()).get<Database>();
        } else {
            for (const std::string& path : *pack.files) { // named after the textures
                const std::string file = path.substr(path.find_last_of("/\\") + 1), hash = file.substr(0, file.find_first_of('.'));
                const size_t dot = file.find_last_of('.');
                if (hash.size() != 16 || hash.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos || dot == std::string::npos ||
                    !Database::isExtensionKnown(Database::toLower(file.substr(dot)))) continue;
                RT64::ReplacementTexture texture;
                texture.hashes.rt64 = Database::toLower(hash);
                database.addReplacement(texture);
            }
        }
        database.resolvePaths(pack.files.get(), 0, pack.paths, false);
        pack.version = std::clamp<uint32_t>(database.config.hashVersion, 1, RT64::TMEMHasher::CurrentHashVersion);
        return pack;
    }
    Replacement all_of(size_t number, const std::string& path) {
        const std::string name = path.substr(0, path.find_last_of('.'));
        const auto beside = [&](const char* what) -> ImageRef {
            for (const char* kind : {".dds", ".png"})
                if (const std::string file = name + what + kind; packs[number].files->exists(file)) return load(number, file, what[1] == 'n');
            return nullptr;
        };
        return {load(number, path), beside("_normal"), beside("_surface")};
    }
    ImageRef load(size_t number, const std::string& path, bool normals = false) {
        {
            std::lock_guard lock(mutex);
            if (const auto found = kept.find({number, path}); found != kept.end()) return found->second;
        }
        std::string problem = "It cannot be read";
        std::optional<Image> image;
        if (std::vector<uint8_t> bytes; packs[number].files->load(path, bytes))
            image = bytes.size() > 4 && !std::memcmp(bytes.data(), "DDS ", 4) ? read_dds(bytes, problem) : read_picture(bytes, problem);
        ImageRef made;
        if (image) {
            while (std::max(image->width, image->height) > largest_side) *image = halved(*image);
            if (normals) // +y down the picture here
                for (size_t i = 1; i < image->pixels.size(); i += 4) image->pixels[i] = uint8_t(255 - image->pixels[i]);
            made = std::make_shared<const Image>(std::move(*image));
        } else {
            log(LogLevel::Warn, "[wdc:textures] %s: %s is not used: %s\n", packs[number].name.c_str(), path.c_str(), problem.c_str());
        }
        std::lock_guard lock(mutex);
        if (kept.size() >= most_kept) kept.clear();
        return kept[{number, path}] = made;
    }
};

Packs::Packs() : parts_(std::make_unique<Parts>()) {}
Packs::~Packs() = default;

bool Packs::refresh(bool wanted) {
    Parts& p = *parts_;
    const uint64_t now = texture_packs::revision();
    if (now == p.revision && wanted == p.wanted) return false;
    p.revision = now;
    p.wanted = wanted;
    const bool had = !p.packs.empty();
    p.packs.clear();
    p.kept.clear();
    if (wanted)
        for (const auto& pack : texture_packs::load_order()) {
            try {
                if (auto made = Parts::open(pack); !made.paths.empty()) p.packs.push_back(std::move(made));
            } catch (const std::exception& e) { // a damaged database; RT64 reports it to the player
                log(LogLevel::Warn, "[wdc:textures] %s is not used in races: %s\n", pack.name.c_str(), e.what());
            }
        }
    return had || !p.packs.empty();
}

Replacement Packs::find(const Loaded& texture) {
    if (parts_->packs.empty()) return {};
    Replacement made = search(texture);
    ++asked_;
    found_ += made.color != nullptr;
    return made;
}
Replacement Packs::search(const Loaded& t) {
    Parts& p = *parts_;
    using Hasher = RT64::TMEMHasher;
    RT64::LoadTile tile{};
    tile.fmt = uint8_t(t.format);
    tile.siz = uint8_t(t.size);
    tile.line = uint16_t(t.line);
    tile.tmem = uint16_t(t.start);
    tile.palette = uint8_t(t.palette);
    const auto width = uint16_t(t.width), height = uint16_t(t.height);
    if (Hasher::requiresRawTMEM(tile, width, height)) return {}; // it repeats texture memory; RT64 does not replace it either
    std::array<uint64_t, Hasher::CurrentHashVersion + 1> hashes{};
    uint64_t texels = 0;
    for (size_t i = p.packs.size(); i-- > 0;) {
        const Parts::Pack& pack = p.packs[i];
        uint64_t& hash = hashes[pack.version];
        if (hash == 0) hash = Hasher::hash(t.memory, tile, width, height, t.palette_kind, pack.version);
        if (const auto found = pack.paths.find(hash); found != pack.paths.end()) return p.all_of(i, found->second.relativePath);
        if (t.palette_kind == 0) continue;
        // The game paints its palettes with the light: the texels alone, in the palette's mean color.
        if (texels == 0) texels = Hasher::hashIndices(t.memory, tile, width, height);
        const auto found = pack.paths.find(texels);
        if (found == pack.paths.end()) continue;
        Replacement made = p.all_of(i, found->second.relativePath);
        std::array<float, 3> mean{1, 1, 1};
        if (!made.color || !Hasher::paletteMean(t.memory, tile, width, height, t.palette_kind == G_TT_RGBA16, mean)) return made;
        made.color = follow_palette(*made.color, mean);
        return made;
    }
    return {};
}
}
