# Ghost files, verification and leaderboards

How a recorded race leaves one computer, is checked, and reaches another.

## Ghost files

A `.wdcghost` or `.wdcreplay` file (`src/ghost_format.h`) holds numbers in little-endian order:

| Bytes | Content |
|---|---|
| 8 | `WDCGHOST` |
| 4 | Version, 1 |
| 4 | Size of the description |
| … | Description: JSON with the ROM's SHA-256, player, times, track, car, gearbox, aids and cheats |
| 0xA0 | The game's own race configuration, big-endian |
| 4 | Size of the recording |
| … | The game's own recording of the controls, which starts with its size |
| 32 | SHA-256 of everything before it |

`authentic` is true without aids, tuning or cheats. The times are those of the car's own clock.
The game's results page cuts the total to hundredths and adds one when two cars tie.

The checksum finds damage, not lies: anyone can compute it again. A reader also refuses another
ROM, a race the game cannot load, and sizes that do not fit. Files from elsewhere are kept as `rival-…`
and never count as the player's own best.

## Verification

The `-DWDC_HEADLESS=ON` build also makes `wdc_verify_ghost`. It drives the recorded controls again
in the real game at 32 times the speed and compares the total, the best lap and every lap to the millisecond:

```bash
build-headless/wdc_verify_ghost --rom "World Driver Championship (USA).z64" FILE.wdcghost
```

| Exit code | Meaning |
|---|---|
| 0 | The times are true |
| 1 | The race takes another time, or does not end |
| 2 | The file is refused |
| 3 | The program could not run |

The last line on standard output starts with `verified:`, `rejected:` or `refused:`. Each run has a data folder
of its own, so several can run at once. It proves that these controls give this time. It does not
prove that a person held the controller.

## Leaderboard protocol

`src/leaderboard_client.h` talks to a server that the player names. There is none by default, and nothing is
sent until the player switches it on. The project runs no server.

- `GET {base}/v1/ghosts?course=&layout=&reversed=&mirrored=&laps=&class=&view=` lists times. `course` and `layout`
  count from 0 as in the file; `class` is `A`, `B` or `C`, or missing for all. `view` is `top`,
  `friends` with `names=Ann, Bo`, or `rival` with `player` and `time_ms` (0 for none), for the times just ahead.
  The answer is `{"entries": [{"id", "rank", "player", "car", "total_ms", "best_lap_ms"}]}`, of which the
  client takes 100. An `id` has up to 64 letters, digits, `-` and `_`.
- `GET {base}/v1/ghosts/{id}` answers with the file. It must be a whole ghost with the track, laps, car and total of the list.
- `POST {base}/v1/ghosts` has the file as its body. Any 2xx takes it. After no answer, 429 or 5xx the client
  keeps it for the next own best or the next start; any other answer drops it.

A server should run `wdc_verify_ghost` on what it is sent: the client does not, and sends only
ghosts of the player's own that are authentic and a new best.

One thread does all requests. Connecting may take 5 seconds and a request 20. Lists end at 256 KiB. Redirections are
not followed and certificates are checked. Windows uses WinHTTP. Linux uses libcurl if it is installed, and looks for it
when it is first needed. A cancelled request ends at once with libcurl, and with WinHTTP after its current wait. Android has no client yet. Settings and waiting uploads are in `leaderboard.json`.

## Tests

`wdc_ghost_format` tests the format. `wdc_leaderboard` runs the client against a server of its own on this
computer. `scenarios/ghost-export-verify-race.json` drives a lap, verifies it, has two forged copies refused, and
races the file in a fresh profile. WinHTTP has not been run.
