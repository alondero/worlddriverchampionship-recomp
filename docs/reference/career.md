# Career reference

## Career records

The career object at 80097D00 holds a driver, 15 teams, 20 events, 35 cars and
58 tracks. `src/game_career_records.h` gives every field, and the ROM tables
with the names and figures behind them.

- **Cars.** Three specifications, C, B and A, each with a driver rank that
  unlocks it. A car a team lends also opens in the quick race and versus
  lists, and stays open there. Each car counts its events and its podiums.
- **Teams.** Seven in GT2 and eight in GT1, with one to three cars each. A
  driver with two finished events for a team gets its next car one rank early.
  Boss Racing starts with two cars; its third is the Interceptor.
- **Driver.** Ranks go from 30 to 1, by thresholds from 0 to 12,000,000 career
  points. More than 100,000,000 points become 99,999,999.
- **Tracks.** The best lap, best race and top speed, each with the name of its
  holder, live in the track table itself, so the game overwrites loaded data.
- **Events.** Up to six rounds. Places earn 15, 10, 7, 5, 3, 2, 1 and 0 points
  in the standings, and 3000, 1500, 1000, 500, 300, 200, 100 and 0 career
  points times the event's multiplier. A cup and a pole position earn more.
  An event opens when the driver has the gold, silver and bronze cups it
  needs; a spare better cup counts as a lower one.

## Career setup and progress

`80065040` prepares the career object at `80097D00` once, when the menu starts.
Quick Race then offers car models 0, 2, 3, 6, 9 and 14. `80065928` with 1 starts a
career over; with 0, as the career page does whenever it opens, it only applies
the name codes that open a venue's tracks. `80065D30` starts over in the same way
and then fills in the driver unpacked from the Controller Pak.

`80065F5C` runs after the last round of an event:

- The driver, the own car and the own team each count the event. The car also
  counts a podium when the player is in the first three.
- A win adds one restart, up to nine.
- A win in the GT2 Invitational Cup (event 9) offers the first GT1 event, sets
  the career's GT1 news flag and selects the GT1 series.
- A win in the Novice Cup (event 0) with car model 33, the EXR Mystic, raises Boss
  Racing (team 12) from two cars to three. The third is the Falcon Interceptor.

Loading applies two of these rewards again from the cups: gold in event 9 offers
event 10, and gold in event 19 makes the Falcon Interceptor available. The number
of cars at Boss Racing is not saved and starts at two.

| Career offset | Meaning |
| --- | --- |
| 0x284, 0xFD8 | own team's id, own car's record |
| 0x1039 | u8: GT1 has just opened |
| 0x103A | u8: the driver has joined team 4; team 10 then lends no more cars |
| 0x103B | u8: 1 after joining team 3, 2 after leaving it, when it lends no more |
| 0x107C | eight entrants: s32 car, s32 points. The player is entrant 0 |
| 0x10BC | s32[8]: entrants in the order of the standings |

## Controller Pak page

The page's state is the 0x4DC bytes at menu+0x2E4, listed in
`src/game_pak_notes.h`. Its operations are load game, save game, load replay and
save replay. Each is a chain of steps that the menu calls every frame until a
step returns 1. One request record at `800DF980` goes to the timing thread, which
calls the Pak library and answers in the same record. While a request is open,
`80092EB8` makes the menu run two updates a frame and stop reading the pads.

| Step | Function | Command | Result for each port |
| --- | --- | --- | --- |
| Identify | `80062060` | 0, then 8 | good Pak, damaged Pak, Rumble Pak or nothing |
| Count notes | `800622CC` | 3 | full, if no note is free or the Pak does not answer |
| Count pages | `80062420` | 2 | full, if too few pages are free |
| Find the note | `800625C8` | 1 | game note, replay note or none |
| Read its name | `8006286C` | 4 | only printed |
| Allocate | `80062AD8` | 5 | the new note's number |
| Transfer | `80062CD0` | 6 | the buffer at `800DF9B4` |

- Both notes have game code `NWOE`, company code `5D` and no extension. They are
  `worlddriver save` (11 pages, 0xB00 bytes) and `worlddriver data` (112 pages,
  0x7000 bytes).
- A replay is allowed 110 free pages although its note needs 112. With 110 or
  111 the allocation fails, the transfer finds no note and returns at once, and
  the page still says that the data is saved.
- An error while the name is read starts the operation over, twice at most.
- Messages are the 28 strings at `800999F4`. A message is named by its first line.

## Controller Pak notes

The saved game holds three drivers and what they share.

| Offset | Contents |
| --- | --- |
| 0x000 | three drivers, 0x30 bytes used of every 0x40 |
| 0x0C0 | 58 track records of 0x2C bytes |
| 0xAB8 | options, 0x18 bytes from `80099970` |
| 0xAD0 | the cars and tracks that Quick Race offers, four u32 masks |

- A driver has a name, career points, two bits for the best cup of each of 20
  events (0 gold, 3 none), seconds raced, events finished, the own car and paint,
  a mask of the cars that teams lend, restarts and the events for the own team.
  The stored rank is only listed; the game works it out again from the points.
- A track record has the best lap, the best race and the top speed. Times are s16
  seconds and u8 hundredths; the speed is u8 whole m/s, so fractions are lost.
  Names of 12 characters lose their zero to the next field. The reader stops at
  12 characters.
- Masks put the first item in the highest used bit: 17 GT2 cars, 18 GT1 cars, 30
  tracks and 28 tracks.
- Loading adds to what Quick Race offers and never takes away. Loading a driver
  replaces the career and sets each lent car.
- A replay note is the 0xA0-byte race configuration and then the recording, whose
  first word is its size. Race mode 5 marks a Time Attack ghost, 4 a versus race.

## Career records

The career object at 80097D00 holds a driver, 15 teams, 20 events, 35 cars and
58 tracks. `src/game_career_records.h` gives every field, and the ROM tables
with the names and figures behind them.

- **Cars.** Three specifications, C, B and A, each with a driver rank that
  unlocks it. A car a team lends also opens in the quick race and versus
  lists, and stays open there. Each car counts its events and its podiums.
- **Teams.** Seven in GT2 and eight in GT1, with one to three cars each. A
  driver with two finished events for a team gets its next car one rank early.
  Boss Racing starts with two cars; its third is the Interceptor.
- **Driver.** Ranks go from 30 to 1, by thresholds from 0 to 12,000,000 career
  points. More than 100,000,000 points become 99,999,999.
- **Tracks.** The best lap, best race and top speed, each with the name of its
  holder, live in the track table itself, so the game overwrites loaded data.
- **Events.** Up to six rounds. Places earn 15, 10, 7, 5, 3, 2, 1 and 0 points
  in the standings, and 3000, 1500, 1000, 500, 300, 200, 100 and 0 career
  points times the event's multiplier. A cup and a pole position earn more.
  An event opens when the driver has the gold, silver and bronze cups it
  needs; a spare better cup counts as a lower one.

## Career setup and progress

`80065040` prepares the career object at `80097D00` once, when the menu starts.
Quick Race then offers car models 0, 2, 3, 6, 9 and 14. `80065928` with 1 starts a
career over; with 0, as the career page does whenever it opens, it only applies
the name codes that open a venue's tracks. `80065D30` starts over in the same way
and then fills in the driver unpacked from the Controller Pak.

`80065F5C` runs after the last round of an event:

- The driver, the own car and the own team each count the event. The car also
  counts a podium when the player is in the first three.
- A win adds one restart, up to nine.
- A win in the GT2 Invitational Cup (event 9) offers the first GT1 event, sets
  the career's GT1 news flag and selects the GT1 series.
- A win in the Novice Cup (event 0) with car model 33, the EXR Mystic, raises Boss
  Racing (team 12) from two cars to three. The third is the Falcon Interceptor.

Loading applies two of these rewards again from the cups: gold in event 9 offers
event 10, and gold in event 19 makes the Falcon Interceptor available. The number
of cars at Boss Racing is not saved and starts at two.

| Career offset | Meaning |
| --- | --- |
| 0x284, 0xFD8 | own team's id, own car's record |
| 0x1039 | u8: GT1 has just opened |
| 0x103A | u8: the driver has joined team 4; team 10 then lends no more cars |
| 0x103B | u8: 1 after joining team 3, 2 after leaving it, when it lends no more |
| 0x107C | eight entrants: s32 car, s32 points. The player is entrant 0 |
| 0x10BC | s32[8]: entrants in the order of the standings |

## Controller Pak page

The page's state is the 0x4DC bytes at menu+0x2E4, listed in
`src/game_pak_notes.h`. Its operations are load game, save game, load replay and
save replay. Each is a chain of steps that the menu calls every frame until a
step returns 1. One request record at `800DF980` goes to the timing thread, which
calls the Pak library and answers in the same record. While a request is open,
`80092EB8` makes the menu run two updates a frame and stop reading the pads.

| Step | Function | Command | Result for each port |
| --- | --- | --- | --- |
| Identify | `80062060` | 0, then 8 | good Pak, damaged Pak, Rumble Pak or nothing |
| Count notes | `800622CC` | 3 | full, if no note is free or the Pak does not answer |
| Count pages | `80062420` | 2 | full, if too few pages are free |
| Find the note | `800625C8` | 1 | game note, replay note or none |
| Read its name | `8006286C` | 4 | only printed |
| Allocate | `80062AD8` | 5 | the new note's number |
| Transfer | `80062CD0` | 6 | the buffer at `800DF9B4` |

- Both notes have game code `NWOE`, company code `5D` and no extension. They are
  `worlddriver save` (11 pages, 0xB00 bytes) and `worlddriver data` (112 pages,
  0x7000 bytes).
- A replay is allowed 110 free pages although its note needs 112. With 110 or
  111 the allocation fails, the transfer finds no note and returns at once, and
  the page still says that the data is saved.
- An error while the name is read starts the operation over, twice at most.
- Messages are the 28 strings at `800999F4`. A message is named by its first line.

## Controller Pak notes

The saved game holds three drivers and what they share.

| Offset | Contents |
| --- | --- |
| 0x000 | three drivers, 0x30 bytes used of every 0x40 |
| 0x0C0 | 58 track records of 0x2C bytes |
| 0xAB8 | options, 0x18 bytes from `80099970` |
| 0xAD0 | the cars and tracks that Quick Race offers, four u32 masks |

- A driver has a name, career points, two bits for the best cup of each of 20
  events (0 gold, 3 none), seconds raced, events finished, the own car and paint,
  a mask of the cars that teams lend, restarts and the events for the own team.
  The stored rank is only listed; the game works it out again from the points.
- A track record has the best lap, the best race and the top speed. Times are s16
  seconds and u8 hundredths; the speed is u8 whole m/s, so fractions are lost.
  Names of 12 characters lose their zero to the next field. The reader stops at
  12 characters.
- Masks put the first item in the highest used bit: 17 GT2 cars, 18 GT1 cars, 30
  tracks and 28 tracks.
- Loading adds to what Quick Race offers and never takes away. Loading a driver
  replaces the career and sets each lent car.
- A replay note is the 0xA0-byte race configuration and then the recording, whose
  first word is its size. Race mode 5 marks a Time Attack ghost, 4 a versus race.
