# World Driver Championship: Recompiled

![World Driver Championship: Recompiled](assets/wdc-temp-logo.png)

Experimental native Windows build of the Nintendo 64 game using N64Recomp,
N64ModernRuntime, and RT64. CPU code is statically recompiled, the custom BOSS
graphics microcode has a native replacement, and RT64 renders the resulting
low-level RDP commands.

## Supported game copy

Supply your own legally dumped ROM. The verified copy is:

| Edition | Size | CRC32 | SHA-256 | Accepted files |
| --- | ---: | --- | --- | --- |
| World Driver Championship (USA) | 16,777,216 bytes (16 MiB) | `5e4acbfa` | `e8e3734c5d2453c3a4bc940862545e2b84bdd65299e432548276fd71bccdfd97` | `.z64`, `.n64`, or byte-swapped `.v64` |

Use the exact 16 MiB USA image with no extra copier header. Big-endian `.z64`
and `.n64` files match the hashes above; byte-swapped `.v64` files are accepted
and converted by the player.

## First playable

Windows x64 / Direct3D 12 has been tested through the intro, menus, and
Hawaii practice driving (acceleration, steering, automatic gears, pause/resume).
This is an early development build, not a finished port.

Supply your own USA ROM for the build, then run:

```powershell
./build.ps1
./play.ps1
```

If the player cannot find a ROM when it starts, choose **Browse…** and select
your Nintendo 64 dump. The player validates it and saves a verified copy for
future launches.

Windows launches without a console by default. Use `./play.ps1 -Console`
for live diagnostics or see [command-line options](docs/configuration.md#command-line-options)
for ROM, window mode, and save profile selection.

## Launcher and command-line integration

Desktop executables are `worlddriverchampionship_modern.exe` on Windows and
`worlddriverchampionship_modern` on Linux. Release archives are portable and
include `recomplauncher.json` at their top level for RecompLauncher-compatible
launchers. A launcher can start the game without the first-run picker:

```powershell
.\worlddriverchampionship_modern.exe --game "..\ROMs\World Driver Championship (USA).z64" --data "..\WDCData" --play --no-update-check
```

Use `./worlddriverchampionship_modern` and a Linux path on Linux. The
integration options are:

- `--rom PATH` or `--game PATH` selects the ROM and skips the first-run picker;
  an invalid or wrong-region file exits non-zero with a startup error.
- `--data PATH` or `--data-dir PATH` places settings, saves, renderer cache,
  logs, and the stored verified ROM copy in one directory.
  `RECOMPLAUNCHER_DATA` provides the same override when no command-line data
  path or explicit portable mode is used.
- `--play` boots directly into the game. It is accepted for launcher
  compatibility; the player always starts directly, so there is no built-in
  launcher screen to skip.
- `--no-update-check` is accepted for launcher compatibility. This port does
  not currently check for updates itself.
- `--portable`, or a `portable.txt` file beside the executable, uses
  `recompdata` beside the executable. A command-line data path wins over the
  environment variable, and the environment variable wins over `portable.txt`.
- Without an override, both Windows and Linux use `build/user-data` under the
  current working directory. macOS is not currently a supported player platform.

Within the data directory, Controller Pak saves are in `saves`, graphics
settings are in `graphics.json`, renderer data is under `cache/rt64`, development
save states use `wdc_savestate.wstate`, [mods](docs/configuration.md#mods) load
from `mods`, and Windows file logs are under `logs`. Release archives do
not include a populated settings or save file.

Gamepads are supported: left stick steers, A accelerates, B brakes, Start pauses,
and Back/View opens settings (Xbox button labels). Keyboard defaults remain
Enter for Start/pause, X for A/accelerate, Z for B/brake, and arrows/WASD to steer.
Use Settings > Controls to rebind either device; see [Controllers](docs/controllers.md).
For the tested path: skip intro with Enter, press Enter at the title, then
X for Quick Race, Down and X for Practice Laps, X for Hawaii, and X for automatic transmission.

Controller Pak saves are enabled on port 1 and persist in
`build/user-data/saves/worlddriverchampionship.us.mpk`. See
[save configuration](docs/configuration.md) for backup and failure behavior.

The frontend-enabled player supports rumble alongside Controller Pak saves on
port 1, with strength in General settings. Physical controller compatibility
and feel remain unverified. Rendering glitches remain, and SDL audio output is experimental. Linux and Android
are not validated. No ROM, generated game code, or binary is committed.

### Feature and status summary

- Frame rate: the original 30 fps, the screen's own rate or a custom one up to
  1000 fps in races, at the original speed; menus up to 60 fps.
- Widescreen: yes, with an expanded view and adjustable HUD width.
- Race display: the original's, or a modern one at the screen's own resolution.
- Cameras: adjustable field of view, distance and movement, and a mirror in every view.
- Driving aids: optional ABS, traction and stability control, and analog pedals.
- Car setups: optional gearing, downforce, suspension and brakes for each car.
- Saves: automatic, with any number of drivers, [ghosts and replays](docs/configuration.md#saves).
- Races: optional weather with rain and wet roads, countdown, rival pace and mirrored courses.
- [Online races](docs/configuration.md#online) for up to eight players, by invite code or address.
- Replays: [go to any moment](docs/configuration.md#replays), 0.1x to 4x speed, and follow any car.
- [Photo mode](docs/configuration.md#photo-mode) in races and replays, with a free camera.
- Mods: [3D models of cars and trackside things](docs/modding.md), liveries, textures, sounds and setups, in an order that you choose.
- Modern renderer: optional [real light, shadows and reflections](docs/configuration.md#renderer) in races. New, and not yet tried on a real graphics card.
- Picture effects: optional [glow, film colors, speed blur and sharpening](docs/configuration.md#picture-effects).
- Sound: the original mix, or a modern one at 48 kHz in which no sound is dropped, with
  separate volumes and optional [sound packs](docs/configuration.md#sound).
- HD textures: yes, with [texture packs](docs/configuration.md#texture-packs). None is included.
- Mods: [car and trackside models, textures, sounds and setups](docs/modding.md) with a page to
  switch and order them, and a tool to check them. Experimental `.nrm` code mods load from the
  same folder, without a supported interface; they can't change game functions that run from recovered source, which is now all of them.
- [Enhanced rumble](docs/controllers.md) from the car's own physics, in the triggers too, and
  [steering wheels](docs/controllers.md#steering-wheels) with force feedback. Neither has been tried on real hardware.
- Local multiplayer: two players in [split screen](docs/controllers.md#two-players), each with
  a controller, or one on the keyboard; side by side on wide screens.
- Online play: no.
- Steam Deck: unverified. There is a [Handheld](docs/configuration.md#experience) set of options for it.
- Completeness: Alpha (early development). Windows x64 with Direct3D 12 is
  the tested route; Linux x64 with Vulkan is CI-built but not validated
  in-game; macOS is unsupported.
- AI-assisted: yes. AI tools help draft code and analysis; development is
  reviewed by the maintainer.

Graphics: automatic, dynamic or 1-8x resolution scaling, MSAA, output filtering, saved
settings, and fullscreen (F11 / Alt+Enter). Press Escape or F1 for the tabbed
settings overlay, with Apply/Discard, Restore Defaults, editable controls,
and session cheats for tracks and GT1 or GT2 cars.
Race presentation widens the camera to match the window, preserves car/HUD
proportions and removes the outer TV borders. Original 4:3 remains available.
Races match the display's rate by default while the game keeps its original speed. See
[Graphics settings](docs/configuration.md) and the
[peer capability review](docs/graphics-capabilities.md).

See [Building](BUILDING.md), [First-playable evidence](docs/first-playable.md),
[Testing](docs/testing.md), and [Peer research](docs/research/first-playable.md).

## License and contents

Project source is provided under [GPL version 3](LICENSE). Dependency and font
licenses remain with their respective components; the overlay's font notices
are included in [assets/frontend](assets/frontend/README.md).
The original game and its assets are not included. This is an unofficial project.

Maintainers: see [publishing checks](docs/publishing.md) before changing visibility
or distributing build artifacts.
