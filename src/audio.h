#pragma once
#include <cstddef>
#include <cstdint>
namespace wdc::audio {
// Guest audio threads submit copied, word-swapped stereo buffers. The main
// SDL thread alone owns the device and drains this queue in pump(). No guest
// pointer survives submission; changing frequency discards pending and device
// audio, even at the same rate. Playback waits for 100 ms of PCM or three SDL
// periods (whichever is larger, capped at 200 ms), and rebuilds that reserve
// after starvation. Output is bounded to 250 ms and device failures
// retry once a second. This queue does not represent the guest AI DMA cursor.
void set_frequency(uint32_t frequency);
void queue_samples(int16_t* samples, size_t count);
size_t frames_remaining();
// While it is on, the device plays the port's own mixer at 48000 Hz and the
// guest's samples are dropped. Changing it discards all queued sound. Any thread.
void use_modern_mixer(bool on);
// Interleaved float stereo of that mixer, from the game thread; copied.
void queue_mixed(const float* samples, size_t frames);
void pump();
}
