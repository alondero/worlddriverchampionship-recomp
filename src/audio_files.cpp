#include "audio_files.h"
#include "pack_files.h"
#include "dr_flac.h"
#include "dr_wav.h"
#include <cstdlib>
#include <fstream>
#define STB_VORBIS_HEADER_ONLY
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
extern "C" {
#include "stb_vorbis.c"
}

namespace wdc::audio {
namespace {
constexpr std::uintmax_t largest_file = 512u << 20;
constexpr uint64_t longest_seconds = 20 * 60;
constexpr uint32_t least_rate = 4000, most_rate = 192000, most_channels = 8;

// Takes `read(frames, samples)`, which returns how many frames it gave.
template <typename Read>
Sound collect(uint32_t channels, uint32_t rate, std::string& problem, Read read) {
    if (channels == 0 || channels > most_channels || rate < least_rate || rate > most_rate) {
        problem = "has a format that is not supported";
        return {};
    }
    auto clip = std::make_shared<Clip>();
    clip->channels = channels == 1 ? 1 : 2;
    clip->rate = rate;
    constexpr size_t block = 4096;
    std::vector<int16_t> given(block * channels);
    for (uint64_t total = 0;;) {
        const size_t frames = read(block, given.data());
        if (frames == 0) break;
        if ((total += frames) > longest_seconds * rate) {
            problem = "is longer than 20 minutes";
            return {};
        }
        if (channels <= 2) {
            clip->samples.insert(clip->samples.end(), given.begin(), given.begin() + ptrdiff_t(frames * channels));
            continue;
        }
        for (size_t i = 0; i < frames; ++i) { // the first two in front, all others on both sides
            int sum[2]{given[i * channels], given[i * channels + 1]};
            for (uint32_t c = 2; c < channels; ++c) for (int& side : sum) side += given[i * channels + c] / 2;
            for (int side : sum) clip->samples.push_back(int16_t(std::clamp(side, -32768, 32767)));
        }
    }
    clip->samples.shrink_to_fit();
    if (clip->frames() < 16) {
        problem = "has no sound in it";
        return {};
    }
    return clip;
}
// Frees a decoder also when there is no memory for the sound.
template <typename Close>
struct Closes {
    Close close;
    ~Closes() { close(); }
};
}

bool is_audio_file(const std::filesystem::path& file) {
    const auto extension = pack_files::lower(pack_files::utf8(file.extension()));
    return extension == ".wav" || extension == ".flac" || extension == ".ogg";
}

Sound read_file(const std::filesystem::path& file, std::string& problem) {
    problem.clear();
    std::error_code error;
    const auto size = std::filesystem::file_size(file, error);
    if (error || size > largest_file || size < 16) {
        problem = error ? "cannot be read" : size < 16 ? "is empty" : "is too large";
        return {};
    }
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    if (!std::ifstream(file, std::ios::binary).read(reinterpret_cast<char*>(bytes.data()), std::streamsize(size))) {
        problem = "cannot be read";
        return {};
    }
    // By what it is, not by what its name says.
    const std::string_view magic(reinterpret_cast<const char*>(bytes.data()), 4);
    Sound sound;
    if (magic == "RIFF" || magic == "RF64") {
        drwav wav;
        if (drwav_init_memory(&wav, bytes.data(), bytes.size(), nullptr)) {
            const Closes closes{[&] { drwav_uninit(&wav); }};
            sound = collect(wav.channels, wav.sampleRate, problem, [&](size_t frames, int16_t* to) { return size_t(drwav_read_pcm_frames_s16(&wav, frames, to)); });
            return sound;
        }
    } else if (magic == "fLaC") {
        if (drflac* flac = drflac_open_memory(bytes.data(), bytes.size(), nullptr)) {
            const Closes closes{[&] { drflac_close(flac); }};
            sound = collect(flac->channels, flac->sampleRate, problem, [&](size_t frames, int16_t* to) { return size_t(drflac_read_pcm_frames_s16(flac, frames, to)); });
            return sound;
        }
    } else if (magic == "OggS") {
        int code = 0;
        if (stb_vorbis* vorbis = stb_vorbis_open_memory(bytes.data(), int(bytes.size()), &code, nullptr)) {
            const Closes closes{[&] { stb_vorbis_close(vorbis); }};
            const auto info = stb_vorbis_get_info(vorbis);
            sound = collect(uint32_t(info.channels), info.sample_rate, problem, [&](size_t frames, int16_t* to) {
                return size_t(stb_vorbis_get_samples_short_interleaved(vorbis, info.channels, to, int(frames) * info.channels));
            });
            return sound;
        }
    }
    problem = "is not a WAV, FLAC or Ogg Vorbis file, or is damaged";
    return {};
}
}
