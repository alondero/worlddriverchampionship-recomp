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

## Career object

The career lives at `80097D00` for as long as the game runs, 0x1104 bytes. Its records
(driver, 15 teams, 20 events, 35 cars, 58 tracks) are described in
`src/game_career_records.h`, the rest in `src/game_career_object.h`. Accessors take the
object as their first argument.

| Offset | Meaning |
| --- | --- |
| 0xB48 | s32: current event, 0 to 9 within the open series (`80099AF0`, 1 is GT2) |
| 0xFE4, 0x1028 | s32: news items collected, and the next to show |
| 0xFE8 | news: s32 team id and s32 message, room for eight |
| 0x102C | the name that the next track records get |
| 0x103C | the two versus cars: s32 model and paint each |
| 0x104C | s32[2]: versus wins, up to 999 |
| 0x1064, 0x1065 | u8: a loaded replay is set up; an arcade or versus race can be saved |
| 0x1068, 0x106C, 0x1070 | s32: selected track, quick race car, team shown in the car lists |
| 0x1074, 0x1075, 0x1076 | u8: a ghost can be saved; there is one to race; it is shown as a replay |
| 0x10DC | s32[8]: entrants from the pole back |

A championship race also selects its track, because the records of any race go to the
selected track. `800673D0` gives the first car for a model past the last.

## Offers, news and codes

`80066A34` lends every car that the driver's rank has earned. GT1 teams take part once
any GT1 event is available. Two rules are about loyalty:

- Joining team 4 (Eurospec) closes team 10 (Lassiter) for good.
- Team 3 (Reeds) offers one car to a driver who has not joined it. Joining opens the
  others, and after leaving it lends no more.

`80066674` collects the news shown after an event: the offers of all teams of the open
series, or, when there is none, the own team's word on the event. When the driver is
about to leave, the only item is the owner's goodbye, which asks a driver with mostly
podiums to stay.

`80067008` counts gold, silver and bronze over the events and offers those whose needs
are met. GT2 cups count for GT2 events only, GT1 cups for GT1 only; the driver's record
gets the sum. A saved driver keeps two bits for each event, the first event lowest:
0 to 2 for gold to bronze, 3 for none.

The button codes at `800692B0` to `80069674` write the career itself. The GT2 car code
walks eight teams from the first and so also opens team 7, a GT1 team. The code
"disable team specials" only prints its name.

## Race results in the career

A race files one 0x8C-byte result per car at `8007E0B0`, the player first: race time at
0x78, best lap at 0x7C (seconds), place from 0 at 0x80, top speed at 0x88 (m/s).

- Standings: `800674E0` adds the points and sorts. When the player and the next entrant
  have the same points, the player is put behind.
- Qualifying: `8006794C` makes the grid. The event's table gives the first rival's lap.
  Each of the next three is 1.07 s plus 0 to 7 times 0.16 s slower than the one before,
  the last four 0.48 s plus 0 to 7 times 0.17 s. The gaps use the CPU counter as their
  seed, and the race's own random seed is put back.
- Records: race time, best lap and top speed go to the selected track with one name,
  the driver's in a championship. The stored top speed is cut to whole metres per second.
- Arcade: the table at `800962BC` has nine s16 for each model: the lineup's first place,
  then a rival pace and a prize for 2, 3, 4 and 5 laps. A win opens the prize for the
  quick race: a positive number is a track, a negative one a car model, 0 nothing.
- Time attack: the race becomes the ghost if there was none or it was faster.

The three quick race kinds copy the transmission choice to the saved setup, so a retry
or replay keeps it.

## Race setups made by the career

The 0xA0-byte setup at `80092360` describes the next race; the copy at `80099B54` is what
replays, ghosts and retries start from.

`80096230` lists the 35 models from slow to fast. A championship event takes seven
neighbours in it, from the place that `800961E0` gives for the event, up to 25. The
player's model is left out; when it is inside the range the range starts one place
earlier. A versus race with computer cars takes two models from two places above the
arcade rank of the players' higher model number.

Versus races use the arcade table's pace column for 2 laps below 2, and for 5 laps above 5.
The player with fewer wins starts in front.

Recordings built into the ROM, each with its setup:

| Kind | Packed recording | Setup |
| --- | --- | --- |
| Ghosts: Venom B, Rage C, Furio A, Mystic, Phantom, McCloud B | `9A7020`, `9A7A80`, `9A8B50`, `9AAF20`, `9AD520`, `9AEA70` | `80097934` + 0xA0 each |
| Replays; the first two are the title screen's demos | `9A20D0`, `9A3470`, `9A5F20` | `80097754` + 0xA0 each |

A ghost recording is cut to 0x37B0 bytes. The endings are modes 15 and 16 on courses 11 and 12, the
credits mode 11 on Lisbon, and the test drive mode 9 on the Black Forest.

## Controller Pak screens while booting

`8003BC50` (`src/game_boot.cpp`) shows these before the logo. They share the text
objects at `800C6D40` (0x38 bytes each; the lines in a box are 30 and up) and call
the Pak library on the game thread. The menu's own Pak page is separate.

| Screen | Texts | One frame | Result |
| --- | --- | --- | --- |
| No controller 1, or neither NTSC nor MPAL | `80038164`, `8003824C` | `8003897C` | never ends |
| No Pak | `800382FC` | `80038454` | 1 look again, 2 play without |
| A Pak found on a second look | `800386C0` | `800387F8` | 1 confirmed |
| Damaged Pak | `80039608` | same | 0 repair, 1 look again, 2 ignore |
| No room | `8003B264` returns 0 | `8003B6A0` | 1 do not save, 2 manager |
| Manager | `8003A5F0` | `8003AB80` | 1 closed with START |

- `8003B984` scans the ports into `800C77A8`: 0 good Pak, 1 Rumble Pak, 2 damaged
  Pak, 3 nothing. The menu's page numbers its kinds differently (1 is damaged and
  2 is a Rumble Pak there). A damaged id (error 10) is a Rumble Pak if one answers.
- `80092414` is the port in use. The scan does not change it; `8003B8DC` moves it
  to the first good or damaged Pak unless it is on a good one.
- One good Pak must have room for both notes: 11 pages for the saved game and 112
  for a replay. A note that is there already needs no room.
- Pulling out a damaged Pak while its question is open counts as "ignore". A press
  of A in the frame that opens it repairs at once.

## Controller Pak manager

- The list has 9 rows of the Pak's 16 notes. `80092418` is the selected note and
  `8009241C` the one in the top row, 0 to 7. Neither is reset for another Pak.
- `800C7710` marks notes that are free or unreadable; the others can be deleted. A
  row that fails with an error other than "no such note" keeps its old text.
- Names use the table at `80092420`: 66 Pak characters, letters in lower case.
  Others show as `*`. Only the first letter of an extension is shown.
- Z deletes after the question, as the text says; A first opens the question.
- An accessory put in or taken out has every port scanned again.
- Without a Pak the text says "controller 1" for every port.
- C Down on controller 3 sets `8007ED78` for a frame. Nothing is known to read it.

## Controller Pak page: operations and buttons

`src/game_pak_operations.cpp` runs one step of the page's operation each frame.
Notes+0x40C holds the next step.

| Step | Meaning | Load goes to | Save goes to |
| --- | --- | --- | --- |
| 0 | identify the accessories | 1 | 3, or 11 without a pak |
| 3 | count free notes | | 2 |
| 2 | count free pages | | 1 |
| 1 | find the note on each pak | 4 | 4 |
| 4 | read the note's name | 6 | 6 |
| 6 | read what the page lists | 11 | 11 |
| 10 | read the whole note and unpack it | 11, ended | |
| 5 | make the note | | 7 |
| 7 | write the note | | 11, ended |
| 11 | rest and watch the ports | 0 after a change | 0 after a change |

- A plugged or unplugged accessory or controller starts again at step 0. After
  the end (+0x4D3 loaded, +0x4D4 saved) the ports are no longer watched.
- A save selects the first port with a good or damaged pak. A load selects the
  first with the wanted note, or else the first with a pak. A selected port
  without the note still passes steps 4 and 6, which do nothing for it.
- When the menus open, step 6 reads the whole game note and unpacks the track
  records, the options and the cars and tracks on offer, without asking and
  without a driver.
- A confirms: it starts step 10, or packs the note and starts step 5. A save asks
  "Overwrite data?" first (+0x4DA) if the pak has a replay note, or if the
  selected save slot is in use, or if only records are saved over a game note.
  B takes the question back.
- Z on a damaged pak sends command 9, waits for the answer and starts at step 0.
- Left and Right go round the ports that hold a pak. Up and Down go round the
  three save slots; a load skips the empty ones.
- The ghost page refuses to load a replay note whose race mode is not 5, and the
  replay page one whose mode is 5, with sound 0x3F.
- The request's buffer is 0x7000 bytes, the size of a replay note. Opening the
  page clears only the 0xB00 bytes of a game note.
