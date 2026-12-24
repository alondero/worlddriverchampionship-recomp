# Race reference

## Recording and playback

Controller input goes through a recorder: `8007DFA8` for the race, `8007E028` for
the ghost of a time attack. Each is 0x80 bytes, with the byte stream (buffer,
cursor, end) at `+0x60`. The recorders share five s32 words:

| Address | Meaning |
| --- | --- |
| `8007DF94` | 0 idle, 1 recording, 2 playing back |
| `8007DF98` | Slow motion: frames left out after each sample, 0 to 6 |
| `8007DF9C` | Frames still to leave out before the next sample |
| `8007DFA0` | Nonzero while playback is paused |
| `8007DFA4` | Run one sample although paused |

`func_80004070` clears the last four, so a playback starts at full speed.
Ending either recorder sets the shared state to idle: a time attack ends the
race's recorder and the ghost's with the same word.

## Control recordings

A replay plays back the players' controls. `8007DF94` is 0, 1 while recording and
2 while playing back. There are two recorders of `0x80` bytes: `8007DFA8` for the
race and `8007E028` for the ghost of a time attack.

| Offset | Meaning |
| --- | --- |
| `00`, `30` | players, each a steering track and at `+18` an action track |
| `60` | stream: start, next byte, end when reading, end when writing |
| `70` | steps taken |
| `74` | mask of the players the recording has |
| `78` | mask of the players still driving themselves; the others get idle controls |
| `7C` | always 0, no reader known |

A step holds two bytes per player: bits 16 to 23 of the actions, then the raw
steering. Each kind is a track of its own, run-length coded. The buffer starts
with its length in bytes (u32, itself included). A run is an s8 count and then
values: `n >= 0` repeats one byte `n + 1` times, `n < 0` is followed by `-n` bytes.
A run ends at a count of 127 or -128. Runs of all tracks share one stream, so
bytes of another track can stand between those of a run. They are found again
because playback asks for them in the order in which they were written.

A track (`0x18` bytes) holds the address of the count (0 between runs), the
address of the value, the count, and three samples of look-ahead at `+10` with
their number at `+0C`. A literal run gives way to a repeated one when three
equal samples follow. `func_80003988` adds two idle steps at the end to empty the
look-ahead.

The buffers at `8007DD00` are `37B0` bytes each and adjacent; a race recording uses
both. When the buffer is full, recording goes on without storing anything.

## Pause panel

`src/game_pause_panel.cpp` draws the pause menu and applies its settings;
`src/game_pause_menu.cpp` handles the pads. State is at fixed USA addresses.

- `func_800461F8` writes the next state at 80092C50, and `func_800461C8` makes it
  the current one, 8007D794, at the next frame's start. 80092C58 is the player who
  paused, -1 for none; only that player works the menu.
- 14 text objects of 0x38 bytes at 800DE630: lines 0 to 5, the values 6 to 9 of
  lines 1 to 4, 10 "no", 11 "yes", 12 the question. 13 is unused.
- Lines: resume, restart, music volume, effects volume, resolution, leave. A
  replay shows 0, 2, 3 and 4; race kinds 0, 1, 8 and 9 show all but restart.
- 800DE994 is set while the question is shown. The selection is then 0 "no" or 1
  "yes", and its text blinks every four frames.
- Volume settings are 0 to 9 at 80099970 (music) and 80099974 (effects), times 7
  for the mixer. At 0 the music gives its voices to positional sounds, at 1 it
  takes them back.
- The resolution setting at 80099981 is 'L' for the letterboxed H-RES picture and
  'N' for the normal one. Changing it requests view layout 1 or 0.
- The panel sits at (95, 90), or (97, 30) on the letterboxed picture. At a race's
  start the normal position is one line higher, until the resolution changes.

## A race frame's drawing

`func_8000A30C` (`src/game_race_draw.cpp`) draws every scene twice: the first pass
fills the BOSS command list and also makes the cars' sound requests, the second
writes the display list. The pause panel, the race texts and the fade follow. A
fade to a colour other than black also clears the whole picture for 3 frames.

The track data at `800821B0` lists what moves by itself, as an address and an s32
count: animated textures at `+0x16C` (`0x30` bytes each), course objects at `+0x2FC`
(`0x28`), and colour cycles at `+0x380` with their count before it at `+0x37C`
(`0x10`). They advance by the seconds of the samples in the frame, not in a pause.

## Replay controls

`func_8000BA30` (`src/game_replay_controls.cpp`) reads the pads in a playback, not in
the information, credits, ending and demo modes (`0xA`, `0xB`, `0xF` to `0x13`).

- C-up goes through the views: bonnet, behind the car, ahead of it, left, right.
  The stick turns the chase camera. A chosen view stays for 600 samples (`+0x2B8`).
- The first pad's D-pad sets the speed unless a results page is open: up faster,
  down slower, right one sample, left pauses. `8007DF98` counts the samples left
  out after each one, 0 to 6; slower than 6 is a pause.
- A ends the replay.

`func_8000C2AC` decides whether an input sample counts. If it does, the sample is
recorded, or replaced by the recorded one. A time attack also plays its ghost.

The race is over when every player has finished. A time attack, and a race
without players, only wait for the first car.

## Race texts: results, credits and event information

`src/game_race_text.cpp` draws these texts. The functions here set them;
`src/game_race_results.h` has the layout. Text objects start at `800DED48`, the
times and points of the lists at `800DEB88`, 0x38 bytes each.

`results_page` (`80092CB0`, s32) is 0 without results. A race opens page 1, a
replay page 8:

| Page | Shows | Ends after (frames) | Next |
| --- | --- | --- | --- |
| 1 | the player's place | 60 | 2 |
| 2 | the player's times; in a two-player race, everybody's | 240 | 3; 8 in time attack and two-player races |
| 3 | race times of all cars | list | 4; 8 in qualifying and arcade races |
| 4 | event points before the race + points it brought | list | 5 |
| 5 | event standings, updated as the page opens | list | 6 |
| 6 | career points: place, pole, cup | 60, the count, 120 | 7 |
| 7 | the new rank, skipped when it is the old one | 120 | 8 |
| 8 | "View replay" and "Next Race" or "Continue" | the drawer answers after 9001 | |

- A list starts 90 pixels up, so its last places show. After 60 frames it
  scrolls to its start at 2 pixels a frame; 120 frames later it ends.
- A new page clears `80092C78` (shown) and sets `80092C7C` (texts wanted).
  `func_80048508` sets the texts at the start of the next frame.
- A list has its number in text i, driver or team in 8 + i, car in 16 + i.
  Text 25 is the title. The two-player list has four rows: 4 + i and 8 + i.
- Page 6 stores the points due in three words at `800DF3F8`. Each step moves
  10 to 5,000,000 points, about half of the leading power of ten, to the driver.
- Songs: 12 for first place, 14 for last, 13 between, 18 for a rank, 16 for
  the event information, 11 for the credits. After 932, 991, 1021 and 71 frames
  the first four give way to the next of the five race songs. A change fades
  for nine frames.

Credits: the cartridge has a table at `A44C4` with ten string offsets for each
page, counted from `A37E0`. A line starts with its style: `%` gold and centred,
`$` silver and centred, `;` a gold role, anything else a name. Page 0 is the
GT2 ending, 1 to 7 the staff, 8 the GT1 ending, 9 to 35 the ending of the
number one driver with the thanks.

Oddities kept from the ROM:

- When the player ties with the next place to a hundredth of a second, the
  player's own time gets 0.01 s more, though the player is ahead.
- From six laps on, page 2 shows five laps, numbered 1 to 5, but they are the
  five before the last one. None is gold.
- After a race against the Interceptor, page 3 invents places 3 to 8, with
  times of 3:02 to 3:07.
- With music volume 0, the credits' song still plays, at volume 35 of 64.
- The last step of a part takes 10 points even when fewer are left; the driver
  keeps the difference.
- Page 7 says the rank has increased whenever it changed.

## Control recordings

A replay plays back the players' controls. `8007DF94` is 0, 1 while recording and
2 while playing back. There are two recorders of `0x80` bytes: `8007DFA8` for the
race and `8007E028` for the ghost of a time attack.

| Offset | Meaning |
| --- | --- |
| `00`, `30` | players, each a steering track and at `+18` an action track |
| `60` | stream: start, next byte, end when reading, end when writing |
| `70` | steps taken |
| `74` | mask of the players the recording has |
| `78` | mask of the players still driving themselves; the others get idle controls |
| `7C` | always 0, no reader known |

A step holds two bytes per player: bits 16 to 23 of the actions, then the raw
steering. Each kind is a track of its own, run-length coded. The buffer starts
with its length in bytes (u32, itself included). A run is an s8 count and then
values: `n >= 0` repeats one byte `n + 1` times, `n < 0` is followed by `-n` bytes.
A run ends at a count of 127 or -128. Runs of all tracks share one stream, so
bytes of another track can stand between those of a run. They are found again
because playback asks for them in the order in which they were written.

A track (`0x18` bytes) holds the address of the count (0 between runs), the
address of the value, the count, and three samples of look-ahead at `+10` with
their number at `+0C`. A literal run gives way to a repeated one when three
equal samples follow. `func_80003988` adds two idle steps at the end to empty the
look-ahead.

The buffers at `8007DD00` are `37B0` bytes each and adjacent; a race recording uses
both. When the buffer is full, recording goes on without storing anything.

## Pause panel

`src/game_pause_panel.cpp` draws the pause menu and applies its settings;
`src/game_pause_menu.cpp` handles the pads. State is at fixed USA addresses.

- `func_800461F8` writes the next state at 80092C50, and `func_800461C8` makes it
  the current one, 8007D794, at the next frame's start. 80092C58 is the player who
  paused, -1 for none; only that player works the menu.
- 14 text objects of 0x38 bytes at 800DE630: lines 0 to 5, the values 6 to 9 of
  lines 1 to 4, 10 "no", 11 "yes", 12 the question. 13 is unused.
- Lines: resume, restart, music volume, effects volume, resolution, leave. A
  replay shows 0, 2, 3 and 4; race kinds 0, 1, 8 and 9 show all but restart.
- 800DE994 is set while the question is shown. The selection is then 0 "no" or 1
  "yes", and its text blinks every four frames.
- Volume settings are 0 to 9 at 80099970 (music) and 80099974 (effects), times 7
  for the mixer. At 0 the music gives its voices to positional sounds, at 1 it
  takes them back.
- The resolution setting at 80099981 is 'L' for the letterboxed H-RES picture and
  'N' for the normal one. Changing it requests view layout 1 or 0.
- The panel sits at (95, 90), or (97, 30) on the letterboxed picture. At a race's
  start the normal position is one line higher, until the resolution changes.

## A race frame's drawing

`func_8000A30C` (`src/game_race_draw.cpp`) draws every scene twice: the first pass
fills the BOSS command list and also makes the cars' sound requests, the second
writes the display list. The pause panel, the race texts and the fade follow. A
fade to a colour other than black also clears the whole picture for 3 frames.

The track data at `800821B0` lists what moves by itself, as an address and an s32
count: animated textures at `+0x16C` (`0x30` bytes each), course objects at `+0x2FC`
(`0x28`), and colour cycles at `+0x380` with their count before it at `+0x37C`
(`0x10`). They advance by the seconds of the samples in the frame, not in a pause.

## Replay controls

`func_8000BA30` (`src/game_replay_controls.cpp`) reads the pads in a playback, not in
the information, credits, ending and demo modes (`0xA`, `0xB`, `0xF` to `0x13`).

- C-up goes through the views: bonnet, behind the car, ahead of it, left, right.
  The stick turns the chase camera. A chosen view stays for 600 samples (`+0x2B8`).
- The first pad's D-pad sets the speed unless a results page is open: up faster,
  down slower, right one sample, left pauses. `8007DF98` counts the samples left
  out after each one, 0 to 6; slower than 6 is a pause.
- A ends the replay.

`func_8000C2AC` decides whether an input sample counts. If it does, the sample is
recorded, or replaced by the recorded one. A time attack also plays its ghost.

The race is over when every player has finished. A time attack, and a race
without players, only wait for the first car.

## Race texts: results, credits and event information

`src/game_race_text.cpp` draws these texts. The functions here set them;
`src/game_race_results.h` has the layout. Text objects start at `800DED48`, the
times and points of the lists at `800DEB88`, 0x38 bytes each.

`results_page` (`80092CB0`, s32) is 0 without results. A race opens page 1, a
replay page 8:

| Page | Shows | Ends after (frames) | Next |
| --- | --- | --- | --- |
| 1 | the player's place | 60 | 2 |
| 2 | the player's times; in a two-player race, everybody's | 240 | 3; 8 in time attack and two-player races |
| 3 | race times of all cars | list | 4; 8 in qualifying and arcade races |
| 4 | event points before the race + points it brought | list | 5 |
| 5 | event standings, updated as the page opens | list | 6 |
| 6 | career points: place, pole, cup | 60, the count, 120 | 7 |
| 7 | the new rank, skipped when it is the old one | 120 | 8 |
| 8 | "View replay" and "Next Race" or "Continue" | the drawer answers after 9001 | |

- A list starts 90 pixels up, so its last places show. After 60 frames it
  scrolls to its start at 2 pixels a frame; 120 frames later it ends.
- A new page clears `80092C78` (shown) and sets `80092C7C` (texts wanted).
  `func_80048508` sets the texts at the start of the next frame.
- A list has its number in text i, driver or team in 8 + i, car in 16 + i.
  Text 25 is the title. The two-player list has four rows: 4 + i and 8 + i.
- Page 6 stores the points due in three words at `800DF3F8`. Each step moves
  10 to 5,000,000 points, about half of the leading power of ten, to the driver.
- Songs: 12 for first place, 14 for last, 13 between, 18 for a rank, 16 for
  the event information, 11 for the credits. After 932, 991, 1021 and 71 frames
  the first four give way to the next of the five race songs. A change fades
  for nine frames.

Credits: the cartridge has a table at `A44C4` with ten string offsets for each
page, counted from `A37E0`. A line starts with its style: `%` gold and centred,
`$` silver and centred, `;` a gold role, anything else a name. Page 0 is the
GT2 ending, 1 to 7 the staff, 8 the GT1 ending, 9 to 35 the ending of the
number one driver with the thanks.

Oddities kept from the ROM:

- When the player ties with the next place to a hundredth of a second, the
  player's own time gets 0.01 s more, though the player is ahead.
- From six laps on, page 2 shows five laps, numbered 1 to 5, but they are the
  five before the last one. None is gold.
- After a race against the Interceptor, page 3 invents places 3 to 8, with
  times of 3:02 to 3:07.
- With music volume 0, the credits' song still plays, at volume 35 of 64.
- The last step of a part takes 10 points even when fewer are left; the driver
  keeps the difference.
- Page 7 says the rank has increased whenever it changed.

## After a race

`80092CB0` (s32) is the page of results, 0 before the race ends:

| Page | Shows | Goes on after |
| --- | --- | --- |
| 1 | the place | 60 updates |
| 2 | lap and total times | 240 |
| 3 | race results, a scrolling list | about 120, or two presses of A |
| 4 | points for the race, a list | the same |
| 5 | event standings, a list | the same |
| 6 | championship points, counted up | 120 after counting; A finishes the counting first |
| 7 | a new rank, skipped when the rank stayed | 120 |
| 8 | "View replay" and "Next Race" or "Continue" | the answer |

Time attack and versus go from page 2 to 8; qualifying and arcade from 3 to 8.
`func_8004C560` turns a page: it clears `80092C78` (u8, page visible) and sets
`80092C7C` (u8), upon which `func_800498DC` sets the new texts. `800DF3F8` is
s32[3], the points still to count: place, pole and cup.

The answer (`800DF3E8`, 0 replay, 1 go on) chooses a scene callback with
`func_8000A200` and asks to leave. "View replay" loads the same setup with its
replay word set. After a championship race `func_8004C2E0` stores the results;
the next round begins with its information (race mode 10). After the last round
it opens the page of a won event, with two exceptions: winning event 9 (GT2) or
19 (GT1) plays an ending. `80092C60` and `80092C84` are the first and the next
page of the credits: 0 GT2 champion, 1 to 7 the staff, 8 GT1 champion below
rank 1, 9 on World Driver Champion.

A new record in an arcade race or a time attack opens the name entry first. The
page to go to afterwards is written into menu line 27 (`800990FC`).

## The start of a race

`80092CC0` (float32) counts seven seconds down to 0. The words come from one
sprite (`80092D10`): "3", "2" and "1" show for the first 0.8 seconds of their
seconds and "RACE!" for the last one. Sounds 79, 79, 79 and 7A go with them;
`80092CC4` holds how many were played. `80092CC8` (s32) holds the cars and is
cleared when less than a second is left. Each input sample moves every chase
camera to `usual + (first - usual) * (left / 7)^2`; the first position has 0.6
of the distance, 0.25 of the height and a turn of 202.5 degrees whose sign is
the grid slot's parity.

`800DF450` is s32[2], the gearbox each player still chooses: 1 automatic ("AT"),
2 manual ("MT"), 0 settled. The race setup uses 1 and 2 as well, bit 0 of the
car's byte `+189C` is set for manual, and the setting `80099978` counts from 0:
automatic, manual, ask. The setting only counts for one player. A replay and
the ghost of a time attack take the gearbox from the setup.

## Placing a car

A placement is a float32[4][4] matrix whose rows are forward, left, up and the
position. A car has three: `+14` where it is, `+54` where it was, `+5E4` its shadow.

`func_80031920` finds the place of a grid slot. The track data has a line for each
slot from `+174` on, `0x18` bytes: its right end, then its left end. The line is
the front of the slot. The car faces at right angles to it, with up straight up,
and its middle is 2 m behind the line's middle.

`func_800300DC` puts a car back into the slot at `+2E0`. The old placement becomes
the new one, the driving line at `+3C4` and the triangle below it are forgotten, and
the wheels stop leaving marks, so that nothing connects the car with where it was.
Then its dynamics at `+BA4` start again for its model.

`func_8003092C` turns a car where it stands. Three functions that turn it around
its own axes, `func_80030984`, `func_800309AC` and `func_800309D4`, have no caller.
