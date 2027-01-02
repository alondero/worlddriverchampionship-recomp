# Configuration

## Command-line options

```powershell
.\build\worlddriverchampionship_modern.exe --console --verbose --rom "World Driver Championship (USA).z64"
.\build\worlddriverchampionship_modern.exe --fullscreen --data-dir "profiles/arcade"
```

| Option | Effect |
| --- | --- |
| `--rom PATH`, `--game PATH` | Load the specified USA ROM and do not show the first-run picker. A positional ROM path also works. |
| `--play` | Boot directly into the game. Accepted for launcher compatibility; the player always starts directly, so there is no built-in launcher screen to skip. |
| `--console` | On Windows, attach to the parent console or open one if the player has no output destination. Ordinary launches from Explorer run without a console. |
| `--verbose`, `--log-level LEVEL` | Use debug logging or choose `error`, `warn`, `info`, `debug`, or `trace` for port messages. The player defaults to `info`. |
| `--fullscreen`, `--windowed` | Override the saved window mode for this launch. The last of these options wins. |
| `--data PATH`, `--data-dir PATH` | Use a different directory for settings, runtime data, saves, renderer cache, stored ROM copy, and logs. The default is `build/user-data` under the working directory. |
| `--portable` | Use `recompdata` beside the desktop executable. Choose this or `--data` / `--data-dir`. |
| `--no-update-check` | Accepted for launcher compatibility; the port does not currently check for updates itself. |
| `--race-ghost PATH` | Add a `.wdcghost` file and race against it. |
| `--controller-pak PATH` | Use this raw 32 KiB Controller Pak image directly for both loading and saving. |
| `-h`, `--help`, `--version` | Print usage or the version and exit. |

Resolve relative paths against the working directory and quote paths with
spaces. Value options also accept `--option=value`. Use `--` before a
positional ROM path that starts with a dash. `RECOMPLAUNCHER_DATA` selects the
same single data directory when neither `--data`/`--data-dir` nor `--portable`
is supplied. A `portable.txt` file beside the desktop executable selects
`recompdata` beside that executable when neither override is present. Precedence
is command-line data path, explicit `--portable`, `RECOMPLAUNCHER_DATA`,
`portable.txt`, then the default. Passing `--rom`/`--game` or
`--data`/`--data-dir` more than once is rejected. Within the selected
directory, graphics settings are `graphics.json`, frontend control settings
are JSON files, [saves](#saves) are under `saves`, `ghosts` and `replays`, [photos](#photo-mode) are under `screenshots`, renderer data is
under `cache/rt64`, development save states use `wdc_savestate.wstate`,
[mods](#mods) are in `mods`, and Windows file logs are
under `logs`. With no ROM argument, the desktop
player looks for `World Driver Championship (USA).z64` or
`World Driver Championship (USA).n64` in the working directory and then beside
the executable; within either folder, the `.z64` file wins. If neither folder
has the ROM, the player checks for a verified copy in the current data folder.
A graphical desktop launch that still needs a ROM offers a file picker. The
picker accepts `.z64`, `.n64`, and byte-swapped `.v64` files, validates the USA
dump, and saves a verified copy in the data folder for future launches. Quitting
or cancelling that prompt exits successfully. Explicit ROM paths and scripted or
headless starts do not prompt; a missing or invalid ROM is a logged startup
failure.

On Windows, `./play.ps1 -Console` enables the console when using the PowerShell
launcher script. See [player logs](debugging.md#player-logs) for the log location
and redirection behavior.

## Settings overlay

Press **Escape or F1** to open settings. Highlight an option to read what it
does in the side panel. Rarely needed options sit behind **Show advanced
settings**.

| Tab | What is there | When changes apply |
| --- | --- | --- |
| **Graphics** | [Experience](#experience), window, resolution, widescreen, HUD, frame rate, anti-aliasing, track and car detail, [renderer](#renderer), [picture effects](#picture-effects), [texture packs](#texture-packs) | Press **Apply**; Experience and the list of packs at once |
| **View** | [Race display, performance display, camera and mirror](#view) | At once |
| **Audio** | [Volumes, audio engine, sound pack](#sound) | At once |
| **Race** | [A race now](#race-now), [laps, weather, countdown, rivals](#race-rules), opponent cars, [game menus](#game-menus) | At once; race options from the next race |
| **Online** | [Race against friends](#online) | At once |
| **Garage** | [A setup for each car](#car-setups) | At once, used from the next race |
| **Mods** | [Mods](#mods), their switches and order | At once; models from the next race |
| **Saves** | [Drivers, ghosts, replays, results and career points](#saves) | At once |
| **Driving** | Rumble, stick deadzone, analog pedals, [driving aids and handling](#driving-aids) | At once; aids and handling from the next race |
| **Controls** | Button and key bindings | At once |
| **Cheats** | Unlocks and original effects | At once, forgotten on exit |

**Track and car detail** covers three settings with one choice:

| Choice | Full car and track detail | View distance |
| --- | --- | --- |
| Original (default) | Off | Original |
| Enhanced | On | 2x |
| Maximum | On | 8x |
| Custom | Your choice | Your choice, including Unlimited |

## Experience

One choice at the top of the Graphics tab sets the picture, race display, camera, mirror,
driving aids and pedals together:

- **Authentic** is the 1999 game: every option at the original's value.
- **Modern** has dynamic resolution, 4x anti-aliasing, enhanced detail, the Modern race
  display, a livelier camera, a detailed mirror in every view, analog pedals and every driving aid at Low.
- **Handheld** is Modern for a small screen and a battery, such as a Steam Deck: 60 pictures a
  second, 2x anti-aliasing, the original's view distance, track detail and mirror, and no picture effects. The
  picture has the screen's own shape, 1280x800 on a Deck. It has not been tried on one.
- **Custom** is any other mix. It is kept in `experience-profile.json` while you look at the
  others, and comes back when you choose Custom again.

A new player starts with the defaults of each option, which show as Custom because the window's
shape and the screen's frame rate are used. All use the original's laps, weather, countdown and rivals.
Window mode, units, the performance display, the limits of dynamic resolution, opponent cars and key bindings are your own and stay. The values are in the registry in
[`src/experience_preset.cpp`](../src/experience_preset.cpp); a new setting needs a row there or
a place in its list of personal settings, which `wdc_experience_preset` checks.

## View

For **Two players**, see [controllers](controllers.md#two-players).

**Race display** is **Classic** (the original's panel), **Modern** or **Minimal** (speed and
gear). Modern is drawn at the window's resolution and shows place, lap, times, the course map
with every car, a tachometer with shift lights, a live time difference to your best lap or
the ghost, cars close beside and behind you, and, if you want, pedals and grip. Split screen, replays
and scenes without a race always use the original's panel.

**Performance display** or **F12** shows frames per second. Detailed adds each picture's time,
the graphics card's time, the resolution in use, race steps a second and free drawing memory.

The camera options change what you see and never the race: field of view, widening with
speed, lean, shake, and the distance, height, tilt and follow speed of the view from behind
the car. **Rear-view mirror** can be shown in every view, resized, widened or turned off.
**Detailed mirror** gives it the main view's scenery, cars and distance. It moves the race's
drawing memory, so all of it is there from the next race.

## Renderer

**Graphics > Renderer** chooses who draws the races. **Classic** is the console's own picture at your
resolution, and the default. **Modern** draws the same courses and cars anew on the graphics card:

- sunlight and moonlight with shadows, soft shade in corners and under cars,
- car paint under clear coat that mirrors the course around it, glass, and round wheels with rims and brake discs,
- at night, headlights, brake lights and street lamps that light the road,
- pictures enlarged along their edges, smooth slopes, and haze that grows with distance,
- the whole course at once at its best detail, so nothing pops in. **Track and car detail** has no effect on it.

**Smooth edges**, **Shadows**, **Soft shade** and **Live reflections** trade looks for speed. Menus, the race display
and the race itself are the same with both, so times, ghosts and replays fit. You can change it during a race. If the
graphics card cannot run it, the player goes back to Classic and says so in its log. With **Picture effects**
on, the glow and the color curve are applied to the light itself and not to the finished picture.

It is new. It has been tried with Vulkan on a software renderer only: not yet on a real
graphics card, and not with Direct3D 12.

## Picture effects

**Graphics > Picture effects** is off by default. **Balanced** is subtle and **Cinematic** strong;
**Custom** shows a slider for each part: glow, color curve, speed blur, color mood, sharpening and
dark corners. The effects are for races and replays, and menus stay as they are. The speed blur starts at
80 mph and rests while the game is paused. The color mood and the glow follow the race's time of day.

The Modern race display and this menu are drawn over the effects. The Classic display is part of the
game's picture, so the corners that it uses get no glow and no blur.

## Photo mode

Pause a race or watch a replay, then press **P**, or **Y** on a controller. **Ctrl+P** also opens it while
you drive. The race stands still until you leave, and then goes on from the same moment with its own camera.

| | Keyboard and mouse | Controller |
| --- | --- | --- |
| Move | W A S D, R up, F down, Shift faster | Left stick |
| Look, or go around the car | Drag | Right stick |
| Tilt | Q, E | Shoulder buttons |
| Zoom, 15° to 100° | Wheel | Triggers |
| Fly freely or stay around the car | Tab | Y |
| Next car | C | X |
| Exposure, contrast, vignette, background blur | Arrows | D-pad |
| Race display | H | Left-stick click |
| Hide the panel | P | Right-stick click |
| Save the picture | Enter | A |
| Leave | Escape | B |

Pictures are PNG files at the window's resolution, in `screenshots` in the data folder, without the panel.
The camera stays above the road and near its car. The background blur is round the car on the screen; it does not
know how far away things are.

## Replays

A bar appears when you move the mouse or press a key for it, and goes after 3 seconds. Drag its line to go to
any moment, forward or back.

| | Keyboard and mouse | Controller |
| --- | --- | --- |
| Play or pause | Space | D-pad left |
| Slower, faster: 0.1x to 4x | [ and ], or the wheel | D-pad down, up |
| One step back, on | Comma, period | D-pad right: on |
| 5 seconds back, on | Page Up, Page Down | Shoulder buttons |
| To the start | Home | |
| Next car | C | Left-stick click |
| Photo mode | P | Y |

C Up still changes the view, and A ends the replay. **Race > Replays > Direct replays** turns this off and brings back the
original's replay controls.

## Mods

Put the folder of each mod in `mods` inside your data folder; **Mods > Open folder** shows it. The **Mods** tab
lists them with what they have: switch each one on or off, and move it up to let it win where two change the
same thing. It says why a mod is not used. **Use its view** takes over a mod's camera and race display; they are
your own settings from then on. A mod's car setups are in the **Garage**.

Mods have models, textures, sounds and settings, and never change a race by themselves. [Making mods](modding.md) tells
how they are made. Experimental `.nrm` code mods load from the same folder.

## Texture packs

Put each pack, a folder or an `.rtz` file, in `texture-packs` inside your data
folder. **Graphics > Texture packs** lists them: switch each one on or off, and
move it up to let it win where two packs replace the same texture. The list shows
why a pack cannot be used. The game keeps the order in `texture-packs/packs.json`.

To make a pack:

1. Turn on **Show advanced settings > Save textures for pack makers**, or start the game
   with `WDC_DUMP_TEXTURES=1`, and visit what you want to change. Textures go to `texture-dump`
   in your data folder.
2. Run `python tools/texture_pack.py DATA/texture-dump DATA/texture-packs/my-pack`. It
   writes a PNG for each texture, under the name that the game looks for.
3. Paint over them at any size. Delete those you do not change. DDS files with the same
   names work too, but always show as painted: they do not follow the light as below.

The game changes the colors of cars, lamps and scenery with the light. A PNG
made from a texture with a palette therefore follows that shade: paint it as it
looks in the dump. To fix one exact set of colors instead, name the picture after the
first 16 characters of the dumped `.tmem` file, in which the palette counts.

The [modern renderer](#renderer) uses the same packs, with pictures up to 1024 texels a side; it halves larger
ones. Beside `NAME.png` a pack can have two more pictures for it, as glTF defines them. Classic ignores both:

- `NAME_normal.png`, a normal map with +y up.
- `NAME_surface.png`, with small shadows in red, roughness in green and metal in blue.

DDS files can be BC1, BC2, BC3, BC7 or uncompressed. A large pack makes a race take some seconds longer to start.

## Sound

The **Audio** tab has a volume for everything and one each for music, engines and effects.

**Audio engine** is **Original** by default: the console's own mix at 22 kHz, in which only
eight sounds of a race fit at once. **Modern** mixes at 48 kHz. Every car, tire and crash is
heard, sounds move smoothly from side to side, and tunnels have a real echo. The race itself
is the same with both.

A **sound pack** replaces music and engines. It needs the Modern engine. Put its folder in
`audio-packs` inside your data directory and pick it in the Audio tab. It can hold:

- `music/0.ogg` to `music/18.ogg`, a song each. WAV and FLAC work too. Songs loop. With
  `WDC_AUDIO_STATS=1` the log tells the number of each song that starts.
- `pack.json` for engines, and for songs with other names:

```json
{
  "music": {"4": "my song.flac"},
  "engines": {
    "default": {
      "volume": 1.0,
      "loops": [
        {"file": "low.wav", "rpm": 2000},
        {"file": "high.wav", "rpm": 7000, "load": "on"},
        {"file": "high coasting.wav", "rpm": 7000, "load": "off"}
      ],
      "exhaust": [{"file": "exhaust.wav", "rpm": 4000}],
      "turbo": {"file": "turbo.wav", "rpm": 7000},
      "shift_up": "up.wav",
      "shift_down": "down.wav"
    }
  }
}
```

`engines` can also have `gt1`, `gt2` and car numbers from `"0"` to `"34"`, and the closest match
wins. Each loop tells the engine speed at which it was recorded; the game blends between them.
`load` is `on` while the engine pulls, `off` while it does not, or `any`. Only `loops` is needed.

## Race now

**Ctrl+N** opens the Race tab. Choose a place, layout, car, gearbox and kind of race and press **Start race**:
it starts at once, also from within another race. The map shows the course. Cars that you have not won are
marked; the Cheats tab can unlock them. Nothing in your career changes.

## Online

Race against up to seven friends from the **Online** tab. All of you need the same release.

1. One of you enters a name and presses **Host**. The tab shows a code.
2. The others enter the code, or the host's address, and press **Join**.
3. Everybody picks a car. The host picks the track, laps, weather, class of cars, collisions, computer drivers and
   whether your [car setups](#car-setups) count.
4. The others press **I am ready**, and the host starts the race.

Every car can be raced online, also those you have not won. Your own driving aids and gearbox are used.
Online races never change your career, records or ghosts.

**Start opens this tab during a race, but the race goes on.** You can leave there. If someone leaves or loses the
connection, the computer drives the car on. If the host leaves, you finish your race against the computer.
The race ends a minute after the first player's finish at the latest. Then all of you are back in the group.

**In one house or network** this works at once. Windows may ask whether the game may use your network: allow it.

**Over the internet**, open **Show connection** and turn on **Play over the internet** before you host. Your code then holds
your public address. The game asks the server named there for it (Google's, unless you change it), and that server sees your address.
Your friends see it too. If a friend cannot join:

- The friend also turns on **Play over the internet** and presses **Join**. While it looks for you, his tab shows a code of his own.
  Enter it at **A friend cannot join?** and press **Let in**.
- Or forward the port for hosting, 40977 over UDP, to your computer in your router.

Some routers and most mobile networks still do not let you host. Then another of you should.
Connections up to about 150 ms feel close to a race at home. Slower ones show cars that
slide to another place now and then.

Your choices are kept in `online.json`.

## Game menus

- **Menu speed** changes how fast the original's menus move: as on the console, twice as fast, or without waiting.
- **Look around cars** lets you turn and zoom the car on the menu pages that show one, switch its lights and
  rev its engine. See [the controls](controllers.md#in-the-menus).

Where the game asks for a name you can always type it on a keyboard. Enter finishes it.

## Race rules

- **Weather** gives a race another light than its course was made for. Lamps, the sun and
  the course's own fog come from the original's six weathers. The port adds the darkness, the
  morning haze and fog on courses without a fog map. A course that was made for the night stays dark by day.
- **Rain (Day)** and **Rain (Night)** are also choices of **Weather**. Tires keep 78 percent of their grip and standing water
  holds the cars back, so brake earlier: from 40 m/s a car needs about 16 percent more road. Rivals drive 10 percent
  slower. With the [modern renderer](#renderer) you see the rain, spray behind the cars and a road that mirrors what
  stands on it. The Classic one only shows grey air. The road is also wet in tunnels.
- **Countdown** is the original's 6 seconds of start lights, 3 seconds, or none.
- **Rival pace** scales the speed that computer drivers aim for, 70 to 130 percent.
- **Rivals wait and catch up** turns the original's rubber band off: drivers more than 200 m ahead of
  a player in last place ease off, and those 60 m behind push harder.
- **Mirrored course** flips the next Quick Race left to right.

**Ctrl+R** restarts the race without the pause menu.

A replay or a ghost keeps the rain, pace, catching up, countdown, aids, handling and car setups that it was
recorded with, in `race-rules.json`. A recording made without them plays with the original's.

## Driving aids

All are off by default and help only the players' cars.

- **Anti-lock brakes** hold a braked front wheel at a slip of 0.12 (High) or 0.22 (Low) and a
  rear one at half of that. The original's tire brakes hardest when it is locked. With the aid a held tire
  brakes as hard as that, never harder, and can still steer. Below 8 m/s it fades out.
- **Traction control** limits how much of the driven tires' grip the engine may use, and
  allows less in corners. A start in a straight line loses next to nothing.
- **Stability control** turns the car back when its tail comes round, and lets you steer
  further into a slide.
- **Steering curve** and **Steering at speed** change how the stick and the speed set the wheels' angle.
- **Handling: Balanced** makes a tire let go more gradually and corrects two roundings of the
  original: the turn rates of a leaning car, and rolling resistance in reverse.

See [physics](reference/physics.md#driving-aids) for the numbers.

## Car setups

The **Garage** tab keeps a setup for each car you drive, for every track or for one track of its own.
Every value is a change from the car's own, which the original sets up; at 0 the car drives exactly as in the original.

| Setting | Range |
| --- | --- |
| Final drive; each gear | -20 to +25 %; -10 to +10 % |
| Front and rear downforce | -25 to +40 %, with the drag that goes with it |
| Front and rear springs and dampers | -30 to +40 % |
| Ride height | -30 to +30 mm |
| Brake balance | -25 to +25 points, never beyond 35 to 75 % at the front |
| Brake pressure | 70 to 130 % |
| Steering lock | 80 to 125 % |

**High downforce**, **Low drag** and **Loose** fill in a whole setup to start from, and **Reset car to stock**
clears it. The side panel shows the top speed in each gear and how the brakes and the downforce
are shared. The automatic gearbox changes gear to suit the gearing. Computer drivers and the
target speed event keep the original's cars. Setups are stored in `car-setups.json`.

## Saves

The game saves by itself: your career and records after every race and change, a ghost for your fastest
Time Attack with each car on each track, and a replay of each Quick Race and two-player race. There is room for as
many drivers, ghosts and replays as you like. The career you played last continues when the game starts.

| On the **Saves** tab | What it does |
| --- | --- |
| Drivers | **Continue** or delete a career; **Import from Controller Pak** brings in the drivers and records of the save that the original makes |
| Ghosts, Replays | **Race** a ghost, **Watch** or delete a recording |
| Online times | The best times on a track, those of your friends, or those just ahead of you. **Race** gets the ghost and starts the race |
| Online settings | The server, your friends, and whether your best ghosts are sent. Off until you switch it on |
| Save by itself | Off saves only to the Controller Pak, as the original does, and brings back its check at the start |
| Ghost in Time Attack | The fastest ghost for the track and number of laps, or none |
| Career points | Original, 1.5x or 2x |
| Skip results at once | One press goes through all pages after a race |

A race that is too long for the original's recording, about ten minutes, has no ghost or replay. After a race of more
than five laps, up and down move through the lap times.

Drivers are in `saves/profiles`, records and unlocked cars in `saves/shared.json`, and recordings in `ghosts`
and `replays`, all in the data folder. The Controller Pak still works from the game's menus, and nothing
but those writes to it.

To share a ghost, choose **Open folder** and send the file. To add a friend's, drop the file on the game's window.

There is no official server for online times: enter the address of one you trust. It sees the tracks you
look up, your driver's name and best time, and your friends' names. Only ghosts driven without aids, tuning or cheats are sent.
Linux needs libcurl for this, and Android cannot do it yet.

## Opponent cars

On the **Race** tab, turn on **Choose opponent cars** to pick a car and color
for each CPU opponent in single-player Quick Race (Arcade Race) and
Championship. Opponent 1 is the CPU car nearest the front of the starting grid.
The list skips your car and uses only as many opponents as the race has.

**Any car** and **Any color** independently keep the game's own choices.
**Default color** selects the first palette for that model. Choices are saved
as you make them. Start or restart a race to load them. Turning the switch off
restores the game's grid and keeps your picks. **Defaults** clears them.
Picks are stored in `custom-grid.json`; a file from before the switch existed
turns it on if it contains any pick.

## Developer race warps

Launch directly into any of the 58 course layouts with any of the 35 vehicles,
including locked content:

```powershell
./play.ps1 -Warp '1:0'                 # Hawaii A, model 0, Practice Laps
./play.ps1 -Warp '58:34:arcade:3'       # Last course, Interceptor, 3-lap Arcade Race
./play.ps1 -Warp '47:16:time-attack'    # Zurich BR, Challenger, Time Attack
```

The cross-platform equivalent is environment variable
`WDC_WARP=track[:car[:mode[:laps]]]`. Track IDs are **1..58** (ROM course id + 1),
vehicle IDs **0..34**. Omitted fields select model 0, `practice`, and the native
lap count. Modes are `practice`, `time-attack`, and `arcade`. Arcade accepts 2..5 laps and
Time Attack 1..20, or 0 for the course default. Practice is unlimited.
An Arcade lap count in the warp text is the count for that launch, including
when Quick Race laps is set to another count.
Invalid values stop startup with a diagnostic instead of silently changing the
requested test. Remove the variable to restore ordinary startup.

Print the full ID/name catalog from your local ROM:

```text
python -B tools/rom/warp_catalog.py
python -B tools/rom/warp_catalog.py --json
```

**Ctrl+Shift+R** reloads the last requested setup. **Ctrl+Shift+1..9,0** starts
practice with model 0 on the first layout of Hawaii, Les Gets, Las Vegas,
New Zealand, Lisbon, Rome, Sydney, Zurich, Kyoto, or Black Forest respectively.
These developer shortcuts also work during a race. A request waits through
boot/loading and active transitions; the newest pending request wins.
Startup requests skip boot dialogs and the logo delay while retaining the
original Controller Pak scan and menu initialization.
For a scripted mid-race transition, also set
`WDC_WARP_AT=vi:track[:car[:mode[:laps]]]` (VI 1..2147483647).
For example, `WDC_WARP=1:0` with `WDC_WARP_AT=300:58:34:arcade:3` starts in
Hawaii practice, then queues the Interceptor race at host VI 300. The VI
callback only publishes a request; the game thread performs the transition.

Warps use automatic transmission, no mirror and no ghost, and follow the
original scene cleanup and race loader. They temporarily borrow and restore
the career's setup selectors; they do not unlock content or write a save.
Ordinary race results can still grant the original Quick Race rewards, and
explicit saving afterward can preserve those rewards. Warp selection is
session-only and does not enter settings files.

The bridge and its ROM addresses are documented in
[`src/game_warp.cpp`](../src/game_warp.cpp). Native setup comparisons cover all
course/model/mode combinations; see [testing](testing.md).

## Developer save states

**F7** saves a settled RAM checkpoint and **F8** restores it. The default slot
is `wdc_savestate.wstate` in the active data directory (`build/user-data`
unless `--data`/`--data-dir`, `RECOMPLAUNCHER_DATA`, or portable mode selects
another directory). Set `WDC_STATE_FILE` to select a
different slot, or use `WDC_STATE_SAVE` / `WDC_STATE_LOAD` for one-shot scripted
race checkpoints. After restarting, enter the same race setup before loading.
These development checkpoints do not capture native stacks or renderer work;
see [usage, environment controls and limits](debugging.md#development-save-states).

## Host settings

Graphics settings are stored in `build/user-data/graphics.json`. The SDL main
thread loads and saves settings; the graphics thread takes a mutex-protected
copy at display-list/VI boundaries. SDL window operations stay on the main
thread. Saving uses a temporary file and replacement after a successful write.
Malformed files are preserved on load and defaults are used. An explicit
settings change replaces the file; a save failure is reported without losing
the live change.

RecompLauncher edits the same file from the `settings` in `recomplauncher.json`.
Its values are text there, so the player also reads a number or a switch stored
as text, such as `"4"` or `"true"`. When a setting's key, range or default
changes, change `recomplauncher.json` with it.

The overlay also opens in fullscreen.
The initial window is 1280x720; F11 / Alt+Enter uses the desktop resolution.
Graphics changes wait for **Apply**; closing or switching tabs with changes
offers Apply/Discard. **Defaults** resets the open tab: on Graphics it
stages the defaults for the same Apply/Discard flow, elsewhere it acts at once.
Controls has its own per-device reset.

**Driving** combines the controller options from `general.json` with the pedal
options from `driving-controls.json`; both save on leaving the tab. Throttle
and brake are independently **Button** or **Analog**. Analog uses RT for
throttle and LT for brake; advanced settings choose another SDL axis (including
None), the negative half-axis, a deadzone (0.00-0.95, default 0.05) and a
full-press point (0.05-1.00, default 1.00). When the full-press point is at or
below the deadzone, the effective range ends 0.01 above the deadzone.
Digital A/B overrides remain available. See [Controllers](controllers.md) for
trigger binding conflicts and reverse controls.

**Cheats** offers the original game's understood unlocks, name-password
effects, restart credits, rendering effects and cameras for the current
session. Changes apply at the boundary described by each option and are forgotten when
the application closes. These toggles do not write the Controller Pak note.
The measured save routine still sees the real locks and earned credit balance.
Turn an unlock toggle off, then open the
list again, to see the saved locks. **Defaults** on that tab turns the
toggles off. A few menu screens also keep a copy of what they displayed;
[Cheats](cheats.md) describes that copy.

Navigate with the mouse, arrows or Tab and Enter. Escape/F1 closes the overlay;
the header also has close and quit buttons. Pause a race with Enter before
opening settings: the game continues running while the overlay is open, but
menu input is blocked from the game. Held gameplay buttons, stick and enabled pedals must be released before
input resumes. Color precision requires a restart; most other changes apply live.

**Graphics → Frame rate** sets how many pictures a second the game draws. **Original** is the
console's 30 fps. **Match screen**, the default, draws as many as the monitor shows, and
**Custom** as many as you choose. Races run at the same speed at each of them, with the same
driving, opponents, replays and ghosts, because the race itself always takes 30 steps a
second and the pictures show it in between. Menus go up to 60 fps. A change applies at once
in a race and from the next menu.

This works in every race, split screen and demos included. Pictures between two steps can
only be drawn once the later step is known, so the race appears up to 1/30 second later than
at the original rate. If the computer cannot keep up, there are fewer pictures and the race
keeps its speed.

**Race → Laps** sets the length of the next Arcade Race or Time Attack.
**Default** keeps each track's own count and is the default. The choice
is used when that race is set up. Practice stays unlimited. The course select
screen can still show the track's original count. The lap counter during the
race follows the chosen count. When the race is longer than five laps, the
results list still shows five rows. A first-place Arcade finish awards that
car's original prize for a chosen count of 2, 3, 4, or 5 laps. Any other count
awards nothing. The prize follows the car and the chosen count. A Time Attack
ghost recorded for a different number of laps has not been checked.

The window title shows requested settings. Graphics options are reached through
the RT64 frontend overlay, which is the port's only menu and opens in both
windowed and fullscreen modes on Windows, Linux and Android. The shortcuts
below remain available during gameplay; use the overlay's
controls while it is open. F11 / Alt+Enter works in either mode.

| Shortcut | Setting | Choices |
| --- | --- | --- |
| F2 | Resolution | Auto (default), dynamic, 1x, 2x, 3x, 4x, 6x, 8x |
| F3 | Aspect ratio | Widescreen (default, wider camera), original 4:3 |
| F4 | Race frame rate | 30 fps, match screen (default), custom |
| F5 | Anti-aliasing | Off (default), MSAA 2x, 4x, 8x |
| F6 | Final image scaling | Sharp, smooth (default), pixel |
| F7 | Color precision (restart) | Auto (default), standard, high |
| F11 / Alt+Enter | Window mode | Windowed (default), desktop fullscreen |
| F9 | Restore defaults of the picture | Also leaves fullscreen; color precision resets on restart. View and Race settings stay |
| F12 | Performance display | Off (default), compact, detailed |
| Ctrl+R | Restart the race | |

Auto resolution follows the window using RT64's VI-aware integer scaling.
**Dynamic** resolution lowers the multiplier while the graphics card needs more than its share
(**Graphics time**, 85% by default) of a picture's time, and raises it again when there is
room. It stays between the lowest and highest multipliers that you choose. The original
panel, which is part of the picture, gets coarser with it; the Modern display does not.
Unsupported MSAA falls back to off and is reported in the log; the title shows
the requested value. Output filtering affects presentation, not texture assets.
Higher precision is an internal framebuffer setting, not HDR monitor output.

Widescreen widens the game camera and horizontal visibility to fit wide
windows and fullscreen displays. Cars retain their proportions. **HUD position**
in the Graphics tab controls the race map, instruments, timing blocks and
championship race-information text:
Centered keeps the original 4:3 layout; Standard (default) moves them toward
the edges up to a 16:9 area; Screen edges follows the output edges. The needle
travels with its dial. Changes apply live and are saved with the other settings.
At 4:3 or narrower output these choices coincide, so the option is hidden when
Aspect ratio is Original. Pause panels, the
wrong-way message, cinematic backing, and menu titles stay centered. The blue menu header and footer bands reach
the window edges by continuing their outer edges. Menu tickers scroll from the
title boundary to the output's right edge. Vertical button bars continue to
the left edge, with their labels and rounded ends in their original positions.
The game's outer TV overscan margins are removed by expanding its viewport and scissor, without
cropping the scene. Cinematic layouts and fixed 2D artwork can still leave
unused space. Narrow windows and Original use a fitted 4:3 view.
Version 1 preferences, which forcibly disabled widescreen, migrate to
Widescreen. An explicit Original choice in version 2 survives restarts.
The overlay offers common resolution multipliers and lap counts, and custom
frame rates from 30 to 360 in whole steps. The file accepts more: any
multiplier from 1x to 8x, and rates up to 1000 Hz with three decimal places,
such as 59.94. A saved value outside the short list is added to the menu at
startup, and a saved fraction keeps fine slider steps.
You can also edit the file while the player is closed. Schema version 2:

```json
{
  "version": 2,
  "resolution": 0,
  "aspect": 1,
  "hud": 1,
  "rate": -1,
  "custom_rate": 60,
  "samples": 1,
  "filtering": 1,
  "precision": 0,
  "fullscreen": false,
  "full_car_detail": false,
  "full_track_detail": false,
  "draw_distance": 1,
  "quick_race_laps": 0
}
```

The other keys are optional. A missing one has its default:

| Key | Values | Default |
| --- | --- | --- |
| `dynamic_least`, `dynamic_most` | 1 to 8 | 1, 4 |
| `dynamic_budget` | 50 to 95 percent | 85 |
| `hud_style` | 0 Classic, 1 Modern, 2 Minimal | 0 |
| `hud_units` | 0 the game's option, 1 km/h, 2 mph | 0 |
| `hud_radar`, `hud_delta`, `hud_telemetry_bars` | switches | on, on, off |
| `performance_overlay` | 0 off, 1 compact, 2 detailed | 0 |
| `fov_offset` | -15 to 25 degrees | 0 |
| `speed_fov`, `camera_sway`, `camera_shake` | 0 to 100 percent | 0 |
| `chase_distance`, `chase_stiffness` | 60 to 160, 50 to 300 percent | 100 |
| `chase_height`, `chase_pitch` | -60 to 150 cm, -10 to 10 degrees | 0 |
| `mirror` | 0 as the original, 1 in every view, 2 off | 0 |
| `mirror_size`, `mirror_fov` | 0 to 2, -10 to 30 degrees | 1, 0 |
| `mirror_detail` | switch | off |
| `split_layout` | 0 automatic, 1 stacked, 2 side by side | 0 |
| `split_detail` | switch | on |
| `weather` | 0 the course's, 1 day, 3 night, 5 morning; one more for each with fog; 7 rain by day, 8 rain by night | 0 |
| `anisotropic_filtering` | 1 (off), 2, 4, 8, 16 | 16 |
| `texture_packs` | switch | on |
| `renderer` | 0 Classic, 1 Modern | 0 |
| `modern_samples` | 1, 2, 4, 8 | 4 |
| `modern_shadows` | 0 off, 1 low, 2 medium, 3 high | 3 |
| `modern_occlusion`, `modern_reflections` | switches | on |
| `post_processing` | 0 off, 1 Balanced, 2 Cinematic, 3 Custom | 0 |
| `tone_mapping` | of Custom: 0 original, 1 ACES, 2 AgX | 1 |
| `bloom_intensity`, `motion_blur_strength`, `color_grading`, `sharpening`, `vignette` | of Custom: 0 to 100 percent | 35, 25, 35, 30, 15 |
| `audio_engine` | 0 Original, 1 Modern | 0 |
| `master_volume`, `music_volume`, `engine_volume`, `effects_volume` | 0 to 100 percent | 100 |
| `rival_pace` | 70 to 130 percent, in steps of 5 | 100 |
| `catch_up`, `mirrored_course` | switches | on, off |
| `countdown` | 0 original, 1 short, 2 instant | 0 |
| `menu_speed` | 0 original, 1 fast, 2 instant | 0 |
| `showroom` | switch | off |
| `replay_director` | switch | on |

Resolution accepts -1 (dynamic), 0 (auto) or 1-8; aspect accepts 0 (original) or 1 (window);
HUD placement accepts 0 (original), 1 (clamp to 16:9), or 2 (full width).
Older version 2 files without `hud` use the default clamp.
`rate` accepts 0 (original), -1 (match the screen), or 30-1000 fps (custom).
A file without `rate` is from an older player and keeps 30 fps. `custom_rate` remembers the custom number while another mode is selected. Both keep up to
three decimal places. Files from older players can hold two more keys: `native_60fps` becomes
a custom rate of 60, and `interpolate_races` is no longer needed. Samples accepts
1, 2, 4, 8. Filtering accepts 0 (nearest), 1 (linear), 2 (pixel scaling);
precision accepts 0 (auto), 1 (standard), 2 (high). `quick_race_laps` accepts
0 (course default), 1 through 10, 15, or 20. Any other number becomes 0.
`draw_distance` accepts 1 through 8, or 16 for bounded Unlimited. Other values
are clamped to 1 through 8. A missing key uses 0. Unknown enum values use
defaults, numeric ranges are bounded, and wrong types reject the file.

Under **Graphics → Track and car detail**, **Custom** reveals **View distance**,
**Full car detail** and **Full track detail**.
The detail and distance options take effect live. Full car detail retains the nearest detail level and prevents the
lowest-detail row from hiding distant cars. Full track detail retains the
nearest detail level for visible sections and course objects. View distance extends the far plane,
the range of scenery, tire marks and smoke, and the number of sections shown ahead and behind. Values 2x
through 8x scale the authored section counts. Unlimited follows the section links
until every unique reachable section is submitted or a bounded 1024-entry
safety cap is reached. It is not a mathematically infinite projection plane:
the port uses a very large finite range so camera depth calculations remain
valid. A longer View distance or full detail also draws faces that the original
game leaves out for being tiny on screen, such as distant street lamps. Use Full car detail
together with increased distance for distant cars.
Fog, authored scenery behavior, and bounding-box culling remain. Unlimited can
be very expensive because it submits most or all of a course every frame.
The defaults preserve original detail and distance. F9 also resets these
options, including Quick Race laps back to Course default, but not those of the View, Audio and Race tabs. See [the ROM evidence](reference/visibility.md).
Quick Race prize rows are the original car and
lap-count table in [Quick Race rewards](research/original-track-unlocks.md).

Development environment variables should be prefixed `WDC_`, documented here,
and bounded or disabled by default. Temporary probes must state their removal
condition and must not become periodic logging on timing-sensitive threads.

Windows build and player scripts accept `-RomPath`; the build imports the dump
under the expected filename without overwriting a different existing file.
Linux generation currently requires the default filename at the repository root.

- `WDC_MINGW_BIN`: optional Windows compiler directory; otherwise use PATH.
- `WDC_PYTHON_SCRIPTS`: optional native Python CMake tools directory.
- `WDC_DIAGNOSTIC=1`: exit after 15 seconds with diagnostic status and code 2.
- `WDC_AUDIO_STATS=1`: log audio device period/reserve, playback start, PCM submissions,
  empty-queue recovery and backlog-discard events on the SDL main thread.
  Disabled by default; no per-frame logging. See [audio](reference/audio.md).
- `WDC_RDP_CAPTURE=<prefix>`: enable F10 to record the next complete BOSS task's
  raw RDP commands to `<prefix>-<n>.rdp` for `tools/rdp/analyze_seams.py`. Each
  press writes one file on the graphics worker; nothing is recorded otherwise.
  Numbering restarts per run and replaces existing files; a failed write
  deletes the partial capture. Captures contain ROM-derived data and stay local. Remove this probe once RT64
  can record raw RDP batches submitted by BOSS.
- `WDC_BOSS_BACKEND=native|rsp`: what runs the game's graphics tasks. `native`
  (the default) is the port's own code for BOSS, `rsp` the translated
  microcode. Both give the same commands and memory. The log names the one in
  use, and for `native` the kind of vectors. See
  [BOSS graphics task](reference/runtime.md#boss-graphics-task).
- `WDC_BOSS_CAPTURE=<prefix>`: enable F10 to record the next complete BOSS
  graphics task, with its RDRAM view and status-read timeline, to
  `<prefix>-<n>.boss` for the offline `wdc_boss_bench` replay. It can be set
  together with `WDC_RDP_CAPTURE`. Recording holds that task's DP-complete
  signal until the RDRAM view is saved, then writes the file on the graphics
  worker, so the captured frame is late; nothing is recorded otherwise. A
  scene whose CPU waited for DP-complete mid-task would stall while recording;
  Hawaii racing does not. Numbering, replacement and the local-only rule match
  `WDC_RDP_CAPTURE`. See [BOSS task capture](../tools/boss/README.md).
- `WDC_BOSS_CAPTURE_TASKS=600,1200`: with `WDC_BOSS_CAPTURE`, also record these
  graphics tasks without a key press. The first task of a run is 1.

The player stores runtime data under ignored `build/user-data`. Native
RecompFrontend profiles persist in `controls.json`; rumble strength, deadzone and background
input preferences persist in `general.json`. See [Controllers](controllers.md)
for defaults, remapping and [optional SDL mapping files](controllers.md#custom-controller-mappings).
An audio volume control remains future work. The overlay
exposes the configuration options currently supported by the port.

Controller Pak saves are enabled on controller port 1 and stored as a raw
32 KiB image at `build/user-data/saves/worlddriverchampionship.us.mpk`.
The game owns note names, allocation, repair and save data. Only a missing
image is formatted automatically. An unreadable or incorrectly sized file is
preserved and reported as an absent Pak. Back up the image while the player is
closed before using the game's Pak manager to delete or repair notes.

Each successful block write is published through a temporary file and atomic
replacement before returning to the game, so Escape does not discard pending
saves. A failed write returns a device error and preserves the previous disk
and memory image. Rumble runs alongside this storage on port 1; its strength
defaults to 25%, persists in `general.json`, and zero disables it. Additional
controller ports remain unavailable. See [rumble ownership](reference/input.md#rumble-alongside-saves).

The overlay uses the same RecompFrontend tabbed UI as the Automobili Lamborghini
peer port. `src/ui/settings_page.cpp` lays pages out from
sections of options, so moving an option between tabs does not change its
storage. Contexts and staged edits belong to the presentation callback;
Apply queues a whole settings snapshot for the SDL main thread to publish,
save and use for window operations. RecompFrontend does not write `graphics.json`.
The Driving and Controls tabs use RecompFrontend's native storage and input
library. Cheats stay in memory for the session and are not written to a settings
file. Profile edits and SDL sampling serialize with presentation; guest
controller callbacks read only a coherent host snapshot.
The host also queues the frontend's cursor, clipboard, mouse capture and dialog
operations to SDL's main thread. Font/icon assets are loaded beside the executable.
