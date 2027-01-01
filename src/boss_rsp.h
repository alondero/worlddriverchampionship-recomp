#pragma once
#include <cstdint>
#include "ultramodern/ultra64.h"

namespace wdc::boss_capture { struct Capture; }

namespace wdc::rsp {
using RdpSink = void (*)(void*, uint8_t*, uint32_t, uint32_t);
// The game's OS event sink: posts event `event` to the queue the game
// registered.
using GameEventSink = void (*)(unsigned);
// Install the sink the device calls to post OS events. The player installs
// `post_game_event` before the graphics worker starts; an offline tool
// installs none, so a replay has no game to signal. Passing nullptr removes
// the sink again.
void set_game_event_sink(GameEventSink sink);
// The sink the game installs: posts OS event `event` to the queue the game
// registered (boss_events.cpp). An event the game never registered is ignored.
void post_game_event(unsigned event);
// The game thread calls this once before each live task is queued for run().
void task_submitted();
// Game thread: waits until no task runs, or the one that does has drawn its frame
// list and waits for the next scene list. It raises no events then.
void wait_for_handoff();
// One graphics worker owns DMEM/RSP/DPC throughout a task. CPU status writes
// use atomics; event registrations use a mutex; the event sink is an atomic
// pointer. Addresses are physical byte offsets in word-swapped guest RAM,
// checked before passing them to the sink.
void run(uint8_t* rdram, const OSTask* task, RdpSink sink, void* context);
void signal_dp_complete();

struct ReplayResult {
    bool finished = false;      // bossMain ended with BREAK
    bool reads_consumed = false; // every recorded SP_STATUS read was replayed
    uint64_t extra_reads = 0;   // status reads beyond the recording
};
// Offline tools only, never while the game runs: re-runs a captured task.
// `rdram` must hold capture.rdram (kRdramBytes, host layout) and is written
// as the real task wrote it. SP_STATUS reads return the recorded values and
// no game event is signalled. Not thread-safe with run().
ReplayResult replay(const boss_capture::Capture& capture, uint8_t* rdram, RdpSink sink, void* context);
}
