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
