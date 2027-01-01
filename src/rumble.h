#pragma once

namespace wdc::rumble {
// Guest threads publish motor commands; the SDL thread samples the leases, one
// for each port 0..3. A stalled/paused guest cannot keep a physical motor running.
void set_motor(int port, bool on);
bool active(int port);
void stop(int port);
void refresh(int port, bool running); // extends a held motor, or stops it
}
