# Menus reference

## Details panel

The panel at the bottom right of many menu pages is `Menu::details`
(`+0x7C0` of the menu, `src/game_details.h`). It holds 15 images from `+0x00`
and 25 text objects of `0x38` bytes from `+0x248`. For the open page,
`func_80069F18` picks a function that sets the texts
(`src/game_details_texts.cpp`, and `src/game_car_details.cpp` for a car) and
`func_80069E30` the one that draws them (`src/game_details_draw.cpp`).

| Offset | s32 field |
| --- | --- |
| `+0x7C0` | y of text row 0; every text is placed below it |
| `+0x7C4` | y of the panel: 184 open, 240 or 241 closed |
| `+0x7C8`, `+0x7CC` | the last scroll position and the current one, in rows of 7 lines |
| `+0x7D0` | number of texts, for coloring them |
| `+0x7D8` | motion: 0 closing, 1 opening, 2 at rest; 3 lines a frame |
| `+0x7DC` | width of the career page's numbers, for aligning them |

| Pages | Panel |
| --- | --- |
| 4 | request to insert Rumble Paks |
| 7, 8, 9, 18, 20, 28, 31, 36, 37 | a car |
| 11, 29, 38, 42 | a track's records |
| 16, 26, 27, 33, 34, 40, 41 | what the Controller Pak needs |
| 17 | the career |
| 19 | a team's story |
| 21, 22 | an event's points |
| 23, 25 | the round's grid, or the event's standings before it is set |

- The scissor stays at the panel's inside, so scrolled texts are cut there. It
  counts the menu's 480 lines; the panel's own y counts 240.
- A car's torque (texts 6 and 16) is set but never drawn.
- Car ratings run from 0 to 10, one 6-pixel mark each.
- Team art is at `0x800958AC`, four cartridge addresses a team: helmet, logo,
  flag and portrait. The palettes of flags and portraits are shared.
- A story is 15 strings of up to 39 characters. Their offsets are at cartridge
  `0xA37E0 + 0x960 + team * 60` and count from `0xA37E0`.

## Page titles and transitions

Every menu page has a title of two words. Each word is a picture in a band:
the upper word stands beside the upper ticker, the lower word beside the lower
one. `func_80053008` opens a page and calls one title function of
`src/game_menu_titles.cpp`. That function chooses the words, the song, the
ticker's text and, on some pages, which pages lie behind it. Career pages are
blue for GT2 and red for GT1.

A page change is a transition of the screen object (`src/game_screen.h`).
`src/game_menu_transitions.cpp` runs one step for each update:

| Transition | Steps | What moves |
| --- | --- | --- |
| Change page | 22 | tickers, labels, both words and both bars; the page opens at step 13 |
| Move line | 5 | the tickers take the name of the selected line |
| Change lines | 16 | the labels only; the page opens at step 8 |
| Move cursor | 3 | the cursor of the name entry |
| Leave menu | 21 | labels and tickers; the exit page opens at the last step |
| Enter menu | 16 | everything appears; the page opens at once |
| Reopen | 16 | labels and the upper ticker; the page opens at step 8 |
| Enter title | 11 | nothing; the title page opens at once |

When the new page wants another song, the old one's volume is halved for two
or three steps and then set to 0. The new song starts a few steps later.

The name entry is a keyboard of 7 rows of 7 keys. `~` accepts, `<` deletes and
a name holds 12 characters.

## Team messages

Page 0x2B shows a letter from a team owner (`src/game_menu_messages.cpp`). The
career queues a team and a message; the text is in the ROM from 0xA37E0. For
each of 15 teams there are eight messages of five offsets, and each offset
leads to a line of 40 bytes. The messages offer the first, second and best car,
ask the driver to stay, say goodbye, praise a win, regret a loss and greet a
new driver. The owner's portrait is happy for a win, angry for a loss and calm
otherwise.

## The front-end screen

`IFaceScreen`, as the game's debug messages call it, is one object at 80092EE8 (`src/game_screen.h`). It holds nine
sprites, two title bands, two separator bars, two tickers, the menu at +128 (`src/game_menu.h`), ten text objects for
the pages without lines, the name entry and the page history. The game thread updates it once an input sample and
draws it once a frame.

**Pages.** `s32` +1928 is the page the screen shows or moves to; 80099828 follows when `func_80053008` opens it, halfway
through the transition. The table at 80098E40 gives each page its first line and number of lines in the lines at
80098FB8, 12 bytes each: `s32` target page, `u8` whether only the lines change, and a label pointer.

**Transitions.** `s32` +2054 selects one and `u8` +2050 counts its steps; all input but Z waits until it is 0 again.
1 changes the whole page, 2 slides another line into a ticker, 3 changes only the lines, 4 moves the name cursor, 5
leaves for a race, 6 enters the menus, 7 opens the same page for the other series or the next message, 8 enters the
title. A step runs in every other update. The name entry's drawing runs one more.

**History.** +1F98 holds the pages behind the current one and +204C the index of the current one. The main page
starts it again. Opening a page it already holds cuts it there. B skips pages 1 and E, and does nothing on pages 0, 2,
11, 17, 18 and 2B.

**Title bands.** 0x7C bytes: the sprite, the "R GT1/GT2" text at +20, y at +58, the step at +60, the added gray at
+64, the brightness at +68, the shown and next picture at +6C and +70, `s32` lower band at +74 and the shown series at
+78. A change flashes white (gray 10 to 200 by 24), goes dark (by 12), loads the picture and fades in (to 240 by 12).
The pictures of the table at 80094FA0, blue for GT2 and red for GT1:

| | |
| --- | --- |
| Upper, blue | 0 1P Car, 1 2P Car, 2 Arcade, 4 Car, 10 Enter, 11 Event, 15 Game, 21 GT2, 24 Load, 25 Main, 31 1P New, 32 2P New, 33 Quick, 34 Race, 41 Save, 43 Select, 46 Team, 50 Time, 51 Track, 54 Versus, 55 View |
| Upper, red | 12 Event, 20 GT1, 42 Save, 47 Team |
| Lower, blue | 3 Attack, 5 Complete, 7 Credits, 8 Driver, 13 Events, 17 Game, 19 Ghost, 22 Info, 26 Menu, 27 Message, 29 Name, 30 Options, 36 Race, 38 Records, 39 Replay, 44 Select, 45 Settings, 48 Team, 52 Track |
| Lower, red | 6 Complete, 9 Driver, 14 Events, 16 and 18 Game, 23 Info, 28 Message, 35 and 37 Race, 40 Replay, 49 Team, 53 Track |

**Music.** +192C is the song that plays and +1930 the one the page wants. The volume at 800927A4 halves and then
drops to 0 before the new song starts, and `u8` +2058 waits for it to load. The song of a won event is replaced after
726 steps.

**Name entry** (pages 5, 6, E, F). The keys are `u8[7][7]` at 80095650; `<` deletes and `~` ends. B deletes and Start
ends as well. The name has up to 12 characters at +1F88. An empty one becomes "driver".

**Team message** (page 2B). The sprites are the team's helmet, logo and flag and a portrait in one of
three moods, chosen by the message.

## Details panel

The panel at the bottom right of many menu pages is `Menu::details`
(`+0x7C0` of the menu, `src/game_details.h`). It holds 15 images from `+0x00`
and 25 text objects of `0x38` bytes from `+0x248`. For the open page,
`func_80069F18` picks a function that sets the texts
(`src/game_details_texts.cpp`, and `src/game_car_details.cpp` for a car) and
`func_80069E30` the one that draws them (`src/game_details_draw.cpp`).

| Offset | s32 field |
| --- | --- |
| `+0x7C0` | y of text row 0; every text is placed below it |
| `+0x7C4` | y of the panel: 184 open, 240 or 241 closed |
| `+0x7C8`, `+0x7CC` | the last scroll position and the current one, in rows of 7 lines |
| `+0x7D0` | number of texts, for coloring them |
| `+0x7D8` | motion: 0 closing, 1 opening, 2 at rest; 3 lines a frame |
| `+0x7DC` | width of the career page's numbers, for aligning them |

| Pages | Panel |
| --- | --- |
| 4 | request to insert Rumble Paks |
| 7, 8, 9, 18, 20, 28, 31, 36, 37 | a car |
| 11, 29, 38, 42 | a track's records |
| 16, 26, 27, 33, 34, 40, 41 | what the Controller Pak needs |
| 17 | the career |
| 19 | a team's story |
| 21, 22 | an event's points |
| 23, 25 | the round's grid, or the event's standings before it is set |

- The scissor stays at the panel's inside, so scrolled texts are cut there. It
  counts the menu's 480 lines; the panel's own y counts 240.
- A car's torque (texts 6 and 16) is set but never drawn.
- Car ratings run from 0 to 10, one 6-pixel mark each.
- Team art is at `0x800958AC`, four cartridge addresses a team: helmet, logo,
  flag and portrait. The palettes of flags and portraits are shared.
- A story is 15 strings of up to 39 characters. Their offsets are at cartridge
  `0xA37E0 + 0x960 + team * 60` and count from `0xA37E0`.

## Page titles and transitions

Every menu page has a title of two words. Each word is a picture in a band:
the upper word stands beside the upper ticker, the lower word beside the lower
one. `func_80053008` opens a page and calls one title function of
`src/game_menu_titles.cpp`. That function chooses the words, the song, the
ticker's text and, on some pages, which pages lie behind it. Career pages are
blue for GT2 and red for GT1.

A page change is a transition of the screen object (`src/game_screen.h`).
`src/game_menu_transitions.cpp` runs one step for each update:

| Transition | Steps | What moves |
| --- | --- | --- |
| Change page | 22 | tickers, labels, both words and both bars; the page opens at step 13 |
| Move line | 5 | the tickers take the name of the selected line |
| Change lines | 16 | the labels only; the page opens at step 8 |
| Move cursor | 3 | the cursor of the name entry |
| Leave menu | 21 | labels and tickers; the exit page opens at the last step |
| Enter menu | 16 | everything appears; the page opens at once |
| Reopen | 16 | labels and the upper ticker; the page opens at step 8 |
| Enter title | 11 | nothing; the title page opens at once |

When the new page wants another song, the old one's volume is halved for two
or three steps and then set to 0. The new song starts a few steps later.

The name entry is a keyboard of 7 rows of 7 keys. `~` accepts, `<` deletes and
a name holds 12 characters.

## Team messages

Page 0x2B shows a letter from a team owner (`src/game_menu_messages.cpp`). The
career queues a team and a message; the text is in the ROM from 0xA37E0. For
each of 15 teams there are eight messages of five offsets, and each offset
leads to a line of 40 bytes. The messages offer the first, second and best car,
ask the driver to stay, say goodbye, praise a win, regret a loss and greet a
new driver. The owner's portrait is happy for a win, angry for a loss and calm
otherwise.

## The front-end screen

`IFaceScreen`, as the game's debug messages call it, is one object at 80092EE8 (`src/game_screen.h`). It holds nine
sprites, two title bands, two separator bars, two tickers, the menu at +128 (`src/game_menu.h`), ten text objects for
the pages without lines, the name entry and the page history. The game thread updates it once an input sample and
draws it once a frame.

**Pages.** `s32` +1928 is the page the screen shows or moves to; 80099828 follows when `func_80053008` opens it, halfway
through the transition. The table at 80098E40 gives each page its first line and number of lines in the lines at
80098FB8, 12 bytes each: `s32` target page, `u8` whether only the lines change, and a label pointer.

**Transitions.** `s32` +2054 selects one and `u8` +2050 counts its steps; all input but Z waits until it is 0 again.
1 changes the whole page, 2 slides another line into a ticker, 3 changes only the lines, 4 moves the name cursor, 5
leaves for a race, 6 enters the menus, 7 opens the same page for the other series or the next message, 8 enters the
title. A step runs in every other update. The name entry's drawing runs one more.

**History.** +1F98 holds the pages behind the current one and +204C the index of the current one. The main page
starts it again. Opening a page it already holds cuts it there. B skips pages 1 and E, and does nothing on pages 0, 2,
11, 17, 18 and 2B.

**Title bands.** 0x7C bytes: the sprite, the "R GT1/GT2" text at +20, y at +58, the step at +60, the added gray at
+64, the brightness at +68, the shown and next picture at +6C and +70, `s32` lower band at +74 and the shown series at
+78. A change flashes white (gray 10 to 200 by 24), goes dark (by 12), loads the picture and fades in (to 240 by 12).
The pictures of the table at 80094FA0, blue for GT2 and red for GT1:

| | |
| --- | --- |
| Upper, blue | 0 1P Car, 1 2P Car, 2 Arcade, 4 Car, 10 Enter, 11 Event, 15 Game, 21 GT2, 24 Load, 25 Main, 31 1P New, 32 2P New, 33 Quick, 34 Race, 41 Save, 43 Select, 46 Team, 50 Time, 51 Track, 54 Versus, 55 View |
| Upper, red | 12 Event, 20 GT1, 42 Save, 47 Team |
| Lower, blue | 3 Attack, 5 Complete, 7 Credits, 8 Driver, 13 Events, 17 Game, 19 Ghost, 22 Info, 26 Menu, 27 Message, 29 Name, 30 Options, 36 Race, 38 Records, 39 Replay, 44 Select, 45 Settings, 48 Team, 52 Track |
| Lower, red | 6 Complete, 9 Driver, 14 Events, 16 and 18 Game, 23 Info, 28 Message, 35 and 37 Race, 40 Replay, 49 Team, 53 Track |

**Music.** +192C is the song that plays and +1930 the one the page wants. The volume at 800927A4 halves and then
drops to 0 before the new song starts, and `u8` +2058 waits for it to load. The song of a won event is replaced after
726 steps.

**Name entry** (pages 5, 6, E, F). The keys are `u8[7][7]` at 80095650; `<` deletes and `~` ends. B deletes and Start
ends as well. The name has up to 12 characters at +1F88. An empty one becomes "driver".

**Team message** (page 2B). The sprites are the team's helmet, logo and flag and a portrait in one of
three moods, chosen by the message.

## The scene behind the menus

`func_8004E8BC` is the scene callback that opens the menus. It loads track 10,
the oval, with three cars of model 0; the car preview replaces their models and
aims the first view's chase camera. The input worker runs without a callback.
`80092EC8` (u8) is set at power on: then the screen opens the title page, the
setup of the introduction (`80092E18`, 0xA0 bytes) becomes the race setup, and
`80092EBC` (u8, menus active) is cleared, so the first frame leaves at once.

The menus use two pictures of 320 by 480. After the introduction (race mode 17)
they are painted white in the middle 239 rows, which the title page then fades
from; after the other demos it fades from black. Both take 20 frames.

`func_8004F150` leaves for the race that was set up. The page the menus return
to depends on the race mode:

| Mode | Page | Mode | Page |
| --- | --- | --- | --- |
| 0, 1, 10 | event | 7 | main |
| 2 | team message | 8 | Quick Race |
| 3 | arcade race | 9 | car offer |
| 4 | versus | 11, 15, 16 | options |
| 5 | time attack | 17, 18, 19 | title |

The race songs play in turn: `80092ED0` is their order and `80092EE4` the next.

Buttons (`func_8004E19C`) act through `src/game_screen_input.cpp`. The first pad
does nothing on the second player's car page (8). The second pad works on pages
2, 3, 4 and 8. Z on a track list (4, 1D, 26, 2A) accepts it with the track mirrored.

## Tickers and title pictures

A ticker (0x150 bytes) runs a text across the menus. s32 unless noted:

| Offset | Field |
| --- | --- |
| 00 | speed, pixels for each update |
| 04, 08 | copies that fill the window (312 / width + 2), copies drawn |
| 0C | offset, from minus the text's width to 0 |
| 10 | slide: 0 still, 3 out, 4 in, 5 out, then in with another name |
| 14, 18 | y and resting y; out of sight is 44 pixels lower |
| 1C | direction: 0 to the left, 1 to the right |
| 20 | style: 0 the Baby font, 2 the Ticker font on a backing |
| 24 | text object |
| 5C | char[10][20], the names of the page's lines |
| 124 | the name that slide 5 shows |
| 128 | u8, follows the selected line |
| 12C | image of the slanted stripe between copies, 16 by 18 |

Slides move 4 pixels an update, 7 on the way out to another name. Slides 1 and
2 belong to two functions that nothing calls.

The title bands share two palettes (`800DF5B0` blue, `800DF5B4` red) and have
one buffer each (`800DF5B8`). `80094FA0` lists 56 pictures: s32 packed file, u8
blue. Pictures 20 (GT1) and 21 (GT2) also set the arrow and the other series'
name at the top.

## Menu actions

`src/game_menu_actions.cpp` holds what the buttons do to the menu at 80093010
(screen + 0x128). `src/game_screen_input.cpp` checks the button first.

- A page's lines are a range of one table. `80098E40` has two s32 for each page: the
  first line and how many. `80098FB8` has 12 bytes for each of its 180 lines: s32
  the page the line leads to, u8 whether the titles stay, u32 the text.
  `func_80058AD0` accepts index 180, one too many, and returns the word after it.
- A line that leaves the menus, for a race or the credits, leads to page 2D. Lists with
  names from the career, such as cars and events, have lines without a text.
- A accepts a line in two steps: `func_800598F4` does what the line means and may
  change the next page (+0x17F4), then the bar flashes. When the page stays the same
  the choice was refused.
- B looks in the page it returns to for the line that leads to the page it leaves,
  and opens there (+0x17A4, with +0x17AD set). Without one the old value stays. From
  Load Game and the ghost page it opens at line 0, from the arcade page at line 3.
- B also restores the car of the page: the quick race car, the driver's own car on the
  career hub, or the first versus car with its paint.
- On the car lists Left takes the team's next car and Right the previous one, while on
  all other pages Left goes back. Z steps the paint, 0 to 2. Both wait until the
  preview shows a car.
- With the race select cheat, Z on the event page moves to the next round.

## Menu labels

`src/game_menu_labels.cpp` fills the ten labels of a page and moves them;
`src/game_menu_lists.cpp` has the lists of cars and events.

- The labels share the width of the longest text plus 15 pixels (+0x17B0).
- Outside the career a team stands for its car: the lists show the names at
  `80098E04`, eight of GT1 and then seven of GT2. Label 9 names the other series.
- The career's list starts a name with `^` when the team lends a car and with a space
  when it does not.
- +0x17B4 has ten s32, how far each label is moved. A page change takes the labels 199
  pixels to the left in 24 steps, opens the next page and brings its labels back with
  the same steps in reverse. The s32 steps are at `8009982C` for single labels and
  repeated at `8009988C` for all together.
- +0x17E4 is the state: 0 and 1 leave together or one by one, 2 and 3 enter the same
  way, 4 rests. One by one, each label starts a step after the one above it; labels
  +0x17DC up to +0x17E0 are moving.

## Car preview

`src/game_menu_preview.cpp` runs the car behind the menus, menu + 0x100.
`func_8005C198` in `src/game_car_preview.cpp` loads a car.

- Three car slots drive in a row along the track, 20 m apart and 0.25 m a frame. They
  stand still on the page of a finished event. One slot holds the car shown; +0x14C is
  its number.
- +0x158 is the phase: 0 the camera comes to the car, 1 it goes to another slot, 2 it
  leaves the car, 3 it shows it, 4 it is away and looks at the road between two slots.
  Phases 0 and 2 take 60 frames.
- Away, the camera is 4 m from its target, 2 m high at an angle of 1.55. At a car it is
  4.5 m from it, about 1.9 m high at 2.2, and rises and sinks by 0.6 m.
- `func_8005C0E0` decides from the page whether the camera comes or goes. The career hub
  counts only with a signed driver. The Time Attack car list is missing from both lists,
  so the camera stays as it was on the page before.
- Another car is loaded into the next slot, or the previous one, while the camera moves
  there. Past the end of the row all places jump by its length, 60 m.
- A change to the same model does nothing unless it is forced. Two changes can wait. A
  further one replaces the last, and then the camera moves faster. Asking for the last
  car of a full list again removes it, so the camera stops one car short.
- A load starts on every other frame only (`80099968`). A request is dropped while the
  one before has not been loaded.

## Track panel

The panel at menu+0xFA0 is a picture of 120 by 45 texels in 256 colours, with
texts above and below. `src/game_track_panel.h` lists its 0x5C0 bytes. A page
chooses the contents by its number at `80099828`.

| Page | Contents | Loader |
| --- | --- | --- |
| 00 | advice to insert Rumble Paks | `8005E148` |
| 02, 03 | versus score, versus options | `8005F7CC`, `8005F910` |
| 04, 0B, 1D, 26, 2A | a track of the venue in +0x594 | `8005ECEC` |
| 0D | settings | `8005E7A8` |
| 13 | team badge, owner and city | `8005E248` |
| 15, 17, 19 | the event with its best cup, then its rounds | `8005E384` |
| 16 | the event and all its rounds | `8005F2C4` |
| 18 | the award | `8005F5A4` |
| 20, 23 | Time Attack ghosts | `8005FE44` |
| 27 | replays | `8005FC04` |

- There are seven pictures (+0xC0) and seven palettes (+0x1E4). Pages other than
  16 use the first two in turn: +0x204 names the one in front, a loader fills the
  other, and the end of a slide swaps them. Page 16 uses picture 0 for the event
  and 1 to 6 for its rounds.
- +0x588 is the choice that Left and Right change and +0x58C the number of
  choices. A track is `venue * 6 + layout` in the career's order. Venue 9 has
  four layouts, the others six.
- +0x5A8 is the motion: 0 leaves, 1 enters, 2 and 3 slide to the previous or next
  picture, 4 rests. The panel rests at x 175 and leaves to 320, 8 pixels a step.
  A slide moves the picture 6 pixels a step.
- Each course has one palette (`800959A0`, ROM start and end) and three pictures
  (`800959F0`). Teams, events and cups have tables of pictures too, with one
  palette for GT2 and one for GT1.
- Settings are the options at `80099970`: s32 music and effects volume (0 to 9),
  transmission (automatic, manual, ask) and view (inside, mirror, outside), then
  u8 units (`M` or `K`), screen (`N` or `L`), gamma, versus laps, computer cars
  and catch up. A volume is multiplied by 7 for the mixer.
- Transmission and view go round. Left steps them forwards and Right backwards,
  the other way round than the volumes.
- The built-in replays and ghosts are fixed lines. Their laps and titles are texts
  in the program, not read from the recordings.

## Drawing the track panel

`src/game_track_panel.cpp` chooses the loader and the drawing function of each page.
`src/game_track_panel_draw.cpp` draws.

- A loader fills the picture out of sight and sets +0x5B9. The panel is drawn once more
  with the old picture, and then the new one comes to the front.
- +0x5B8 tells that the page has something to show; only then does the panel come in.
  Pages without an entry leave it where it is, and a change of the titles sends it away.
- The arrows at the lower corners are darkened when they lead nowhere. +0x5BD and +0x5BE
  keep what was drawn, and Left and Right only sound when their arrow was bright. They
  try to change the choice in any case.
- The car lists show no picture, only the car's class on a bar, once the panel rests.
- The event page (16) ignores the panel's position. It draws seven windows of 62 columns
  each: the event on the left and up to six rounds in two rows.
- The award (18) is drawn at x 195 minus the panel's own, so it comes from the left. It
  prints "x offset" in every frame.

## Details panel

The panel is 0x7E0 bytes at menu + 0x7C0; `src/game_details.h` lists its fields.
`80069774` allocates its images once and `8006994C` loads them each time the menu opens.
The flag, the helmet, the logo and the portrait are replaced when a team is shown. All
three cups get memory for the size of the gold one.

`80069F18` chooses the contents from the current page and fills the texts; `80069E30`
draws the same choice:

| Pages | Contents |
| --- | --- |
| track pages of the records, time attack, arcade and practice | the track's records |
| versus track | the request to insert Rumble Paks |
| career | rank, points, own car and cups |
| car pages | the car's details |
| teams | the team's story |
| event list, event preview | the event's points |
| event, confirm retire | the grid or the standings |
| Controller Pak pages | the space and accessories needed |

Other pages leave the panel as it is, but it no longer accepts open or close requests.
Scrolling moves by five text lines. The texts follow by one picture line per update
toward the place in the table at `80099C10`, 7 lines for each text line.
