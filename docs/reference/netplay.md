# Online races

How up to eight computers drive one race. What a player sees is in
[configuration](../configuration.md#online).

## Idea

Every computer runs the whole race and sends only its own controls. The steps of a race are
exact (see [timing](timing.md)): the same start and the same controls give the same race. Controls
of others arrive late, so a step guesses that they stayed as they were. When a guess was wrong, the race goes
back to a snapshot before it and repeats the steps since, in the same sample. This is known as rollback.

| Source | Part |
|---|---|
| `src/netplay_protocol.*` | Messages, limits, what a computer may ask of another |
| `src/netplay_rollback.*` | Guesses, snapshots, repeated steps, settled steps |
| `src/netplay_session.*` | The group, the race's inputs, dropouts, clocks and checks |
| `src/netplay_socket.*` | UDP, invite codes, STUN |
| `src/netplay.*` | The one session of the program: its thread and `online.json` |
| `src/game_netplay.*` | The race in guest memory: loading, one step, snapshots, results |
| `src/ui/online_page.*`, `online_overlay.*` | The Online tab, and what shows over a race |

The first three know no game, socket or clock. `tests/test_netplay.cpp` runs them on a simulated network.

## A race

Everybody talks to the host alone, which passes inputs on. The host also decides who has dropped
out and from which tick on; a tick is one step, 1/30 s.

1. **Lobby.** The host sends its state four times a second. Players answer with their name, car, paint, gearbox,
   driving aids and, if the host allows it, car setup.
2. **Loading.** The host announces a race with a number, a seed and a roster. Each computer loads it instead
   of the next race (`prepare` in `src/game_netplay.cpp`). People have the first cars, in order of their
   seats; the computer's cars follow. The seed shuffles the grid. Who has not loaded after 60 s is left out.
3. **Racing.** A player's controls take effect 1 to 3 ticks after the press, by the round trip (70 and 160 ms).
   A client runs 0 or 2 steps in a sample now and then to stay level with the host's clock.
   A computer waits when it would be more than 15 ticks ahead of the last one with all inputs.
4. **End.** The race is over when every person still in it has finished, or 60 s after the first of them. That
   is part of the race too, so all have the same results. They are shown once no input can change them.

When a player leaves, or is silent for 5 s, the host names the tick after his last input. From
there the computer drives his car, on every computer. Without the host the others race on, each
alone against the computer: nobody takes over as host.

## What a step may depend on

`netrace::simulate` in `src/game_race_sample.cpp` is the part of a sample that all computers must agree on: clocks,
drivers, cars, contacts, gates, laps and places. Tire marks, smoke, glow, cameras and the display belong to the
player's picture, run once for each tick and never feed back. Differences between computers that could
reach a step are taken out:

- Driving aids, setups, pace, weather with the grip of a wet road, lap count, contacts and countdown come from the lobby. Waiting and catching up
  of rivals is off, as it follows one player's car. So are custom grids, save states and the pause menu.
- The step has random numbers of its own. The picture goes on with the game's.
- A driver reads a byte of the stack that nobody wrote (`src/game_drivers.cpp`), so the stack below the step is cleared first.
- Sparks, spray and marks (`src/game_vfx.h`) hear of a tick only when it runs for the first time.
- The cars are cleared before the race is loaded. Otherwise something of the race before stays in them.
- The sources are compiled without contracted multiply-adds (`CMakeLists.txt`).

A snapshot is 34 KB: for each car its body, wheels' poses, lamps, ground, road, laps, driver, random number and
physics; and the standings, countdown, counters and the two outlines of car contacts. The
last are easy to miss: clipping an outline that has no points left reads its first point anyway, one of an
earlier contact (`src/game_car_contact.cpp`).

This list is measured. With `WDC_NET_TEST=repeat=N` the player goes back N ticks after every tick, repeats them, and
compares the program's variables, cars, track and heap with what they were. Excluded are only the stack, which each step clears,
the counter of lamp switches, the strength of slides for the picture, and the memory from which a frame is drawn.
It also checks that no step writes behind the eighth car. Run it after any change to what a step does.

Measured in a release build with eight cars on a 4-core cloud machine: a step takes 0.08 ms and a snapshot 0.007 ms. The longest possible
correction, 15 steps, is thus about 1.3 ms. The average is 0.1 to 0.3 ms.
These are times by the clock: with three players sharing that busy machine at 3 times the speed, the slowest one took 20 ms.

## Corrections in the picture

When a correction moves a car, `RaceMotion::shift` (`src/race_motion.h`) goes on showing it where it was and takes
a fifth of the difference away with each sample. The camera moves with its car. More than 15 m is not hidden.
With the original 30 fps setting pictures show the race as it stands, so there corrections are not hidden.

## Messages

UDP over IPv4, at most 1200 bytes, big-endian. Every message starts with 14 bytes:

| Bytes | Content |
|---|---|
| 4 | `WDNP` |
| 1 | Protocol version, 1 |
| 1 | Kind |
| 8 | Token of the seat, 0 before there is one |

| Kind | From | Content |
|---|---|---|
| 1 Join | Client | Nonce, build number, name. Padded to 128 bytes, longer than any answer |
| 2 Accept | Host | Nonce, token, seat |
| 3 Refuse | Host | Nonce, reason: full, racing, other version, other build |
| 4 Player | Client | Driver, ready, the last race loaded and the last one left |
| 5 Lobby | Host | Phase, race, seed, roster, settings and the eight seats |
| 6 Input | Client | Tick, times, which ticks it has of each seat, a checksum, its inputs |
| 7 Frame | Host | Tick, times, how many of the client's inputs it has, dropouts, the others' inputs |
| 8 Bye | Both | Reason |
| 9 Punch | Both | Nothing; opens a router |

An input is 4 bytes: steering, throttle, brake, and a bit each for reverse, shift up and shift down. A message repeats all inputs,
up to 24 ticks, that the other side has not confirmed. Equal ones in a row take 5 bytes together. So a lost message needs no answer.
Two players need 7 kB/s, eight about 110 kB/s in all, most of it from the host.

A reader takes a message only when it is complete, in range, and has the token that the host drew at random for
that address and seat. A client can send inputs for its own seat only, and not change one it has sent. Changes of
settings and dropouts count only from the host. There is no encryption: someone who can read the
traffic can also forge it.

Every 30 ticks each computer sends a checksum of a settled tick. The host drops a player whose sum differs, and he
races on alone. Both need the same release: the build number is made from the version, so a development
build may meet another one that computes something else, and only the checksums notice.

## Codes and routers

A code holds one or two addresses with ports and a checksum, in 12 or 22 letters and digits: the public one, if it is known, and that
in the own network. Nothing looks it up.

**Play over the internet** is off at first. When it is on, hosting and joining send a STUN request (RFC 8489)
to the named server, which answers with the public address. Nobody else is asked, and no race goes through it. A
friend can join when the host's router keeps one public port for all destinations and lets strangers in, or the host forwards the port.
For stricter routers, a player who is joining sees a code of his own. When the host enters it at **Let in**, his computer sends
empty messages there for a minute, which opens most routers.

Not solved: two routers that use another port for each destination (many mobile networks), networks that
block UDP, and IPv6. Those need a relay server, which this project does not have.

## Limits

- No search for groups in the own network, no matchmaking, no change of host.
- Nobody can join or watch a race that is under way.
- Online races give no career points, records, ghosts or replays.
- Races between processors of different kinds, such as x86 and ARM, have not been tried. If one computed
  a step otherwise, the checksums would end the common race.
- Code mods that change a race must be the same everywhere.

## Tests

| Test | What it shows |
|---|---|
| `wdc_netplay_*` | 2, 4 and 8 players, 0 to 150 ms ± 20 ms, 0 to 15% loss, repeated and reordered messages: 600 equal ticks. Dropouts, the lobby, codes, STUN, and broken or hostile messages |
| `wdc_race_motion` | The shift of a corrected car |
| `tests/test_online_eight_drivers.py` | Eight cars with people's controls in the real game; every tick repeated and compared |
| `tests/test_online_loopback.py` | Real players on 127.0.0.1 with 50 ms ± 10 ms and 5% loss: 2 with six computer cars, 4, and 3 of which one is killed. Equal checksums at every tick and equal results |

The last two need the ROM and a [headless build](../runtime-verification.md#online-races).
