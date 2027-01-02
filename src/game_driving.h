#pragma once

#include <cstdint>

namespace wdc::driving {
struct Pedals { float throttle{}, brake{}; };
// SDL thread publishes normalized pedals; guest hooks only read atomics.
// Ports are zero-based. Invalid ports read neutral and ignore writes.
void publish(int port, Pedals pedals);
Pedals read(int port);
// Input worker: adds pedal actions to a freshly polled controller record.
void add_pedal_actions(uint8_t* rdram, uint64_t record);
// Drivetrain: analog pedals replace the digital values of a tagged record.
float throttle(uint8_t* rdram, uint64_t record, float digital);
void scale_brakes(uint8_t* rdram, uint64_t record, float& front, float& rear);
// A record made by the port has these pedals instead, for its throttle and brake actions.
// 0 ends that. Game thread, src/game_race_sample.cpp.
void substitute(uint64_t record, Pedals pedals);
}
