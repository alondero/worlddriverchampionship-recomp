#pragma once
#include "audio_mixer_modern.h"
#include <filesystem>
#include <string>

namespace wdc::audio {
// Reads a whole .wav, .flac or .ogg (Vorbis) file, up to 20 minutes. More than
// two channels are mixed down. Null with the reason in `problem` if it cannot.
Sound read_file(const std::filesystem::path& file, std::string& problem);
bool is_audio_file(const std::filesystem::path& file); // by its name
}
