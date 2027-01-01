# Controllers

The default player supports SDL gamepads and keyboard together. Connect a
gamepad before starting or plug it in while playing. While one person plays,
every gamepad and the keyboard work the same car and menus.

| N64 input | Keyboard default | Gamepad default (Xbox labels) |
| --- | --- | --- |
| A / accelerate / select | X | A (south) |
| B / brake / back | Z | B (east) |
| Start / pause | Enter | Start / Menu |
| Stick / steering | Arrows or WASD | Left stick |
| Z trigger | Space | Left trigger |
| R | Right Shift | Right trigger |
| L | Left Shift | Left shoulder |
| C buttons | I / K / J / L | Right stick; Y = C Left, right-stick click = C Up, right shoulder = C Down |
| D-pad | T / G / F / H | D-pad |
| Settings | Escape or F1 | Back / View |

Open **Settings > Controls** to view or rebind the actual mappings. The
controller/keyboard toggle at the bottom switches the device being edited.
Choose a binding and press a key, button or move an axis. Escape or the mapped
controller Settings button cancels capture. Each input has two binding slots;
clear individual inputs or use **Reset to defaults** for the selected device.
Bindings take effect immediately and save when leaving the Controls tab.

Navigate settings with the mouse, arrows/Tab and Enter, or the gamepad's
D-pad/left stick and A. B goes back, Y/Start applies staged graphics changes,
and the shoulders switch tabs. Controller menu actions can also be rebound.
F11 or Alt+Enter toggles fullscreen.

**Driving** provides rumble strength (25% by default), stick deadzone (5%) and, under
advanced settings, background controller input. Changes take effect immediately
and save when leaving the tab.
Analog steering retains partial stick
deflection; keyboard directions use full deflection. Set **Rumble strength** to
zero to disable vibration. **Rumble** chooses what you feel. Original is the console's Rumble Pak:
its pulses drive compatible SDL
gamepads while a Controller Pak remains attached to port 1 for saves. While one
person plays, all connected gamepads receive feedback; with two, each gets its
own car's. Opening settings,
losing window focus or unplugging a controller clears pending vibration.
Rumble requires the frontend-enabled player; keyboard-only builds have no
physical controller output. Physical-controller feel still needs validation.

Enhanced rumble follows the car instead. The heavy motor gives crashes, hard bumps and
gear changes, and the light one sliding tires, rough ground and working anti-lock brakes. Motors in the
triggers, as on Xbox controllers, shake for a locked wheel (LT) and a spinning one (RT); a DualSense's
triggers resist and shake instead.

**Driving** also offers optional analog throttle and brake. Set each pedal to
**Analog** to enable it; both default to **Button**. Throttle defaults to the right
trigger (RT), brake to the left trigger (LT). Under advanced settings you can choose any SDL gamepad
stick/trigger axis or None, and select the negative half of a stick axis.
Deadzone ignores the first 5% by default; the full-press point sets the axis position
that reaches full power (100% by default). These settings are independent of
the steering deadzone. Changes take effect immediately and save when leaving
Driving; **Restore defaults** resets the whole tab, with both pedals on Button.

A and B bindings still give full throttle/braking and select/back in menus.
Analog pedals add driving actions without acting as menu A/B presses. Pull the
steering stick down while accelerating to request reverse, as with digital A.
LT/RT retain their Z/R bindings in Controls; clear conflicting bindings there
if you want those axes to operate only as pedals.

Opening settings blocks gameplay input immediately. Closing keeps input neutral
until the mapped gameplay buttons, stick and enabled pedals return to neutral. **Pause with
Start before opening settings if you want to stop a race**: settings do not
pause the game. Use the overlay's quit button or close the window to exit.

Bindings and general preferences use RecompFrontend's native storage under
`build/user-data/controls.json`, `general.json` and `driving-controls.json`. See
[configuration](configuration.md) for the independent Controller Pak save.
Direct builds with `WDC_ENABLE_FRONTEND=OFF` retain the fixed keyboard-only
adapter. The desktop build scripts enable the frontend by default.

Developer ownership, peer comparisons and test limits are recorded in the
[input reference](reference/input.md).

## In the menus

With **Race > Look around cars** switched on, on pages that show a car:

| | Mouse and keyboard | Gamepad |
| --- | --- | --- |
| Look around | Drag with the left button | Right stick |
| Zoom | Wheel | Click the left stick |
| Rev the engine | Hold E | Hold X (West) |
| Lights | V headlights, B brake lights | LB, in turn |

The right stick does not act as C buttons there. These controls cannot be rebound.
Typing a name mutes letter, number and Enter bindings; the arrow keys and gamepads still move the cursor.

## Steering wheels

A wheel and its pedals work without a mapping file. Open **Driving > Show steering wheel** to see
what each axis and button does. Choose **Change** and turn, press or push what you want to use; pedals
may be a device of their own. The layout is kept in `wheel.json` in the data directory.

- **Turn for full lock** is how far you turn the wheel for the sharpest steering, 540 degrees at first.
- **Your wheel's range** must match the range set in the wheel's own software.
- **Force feedback** is how strongly the wheel pulls. The front tires turn it straight, and it
  goes light when they begin to slide. Bumps can be felt too.
- **Weakest force** helps a wheel that does not move for small forces.
- **Reverse the force** is for a wheel that pulls the wrong way.

The wheel steers in races only, so it does not move menus; its D-pad and buttons do. No
real wheel has been tried yet.

## Two players

Choose a two-player race in the game's menus. Each player then has a controller
of their own, also for choosing the second car:

- With two gamepads, the first one connected is player 1's and the second player 2's.
  The keyboard goes with player 1.
- With one gamepad, player 1 has it and player 2 has the keyboard.
- A gamepad that you plug in during a race takes the first free place, which
  one that you unplug leaves behind.

**Driving > Two players** decides who has the keyboard, and **Swap the two players** exchanges
the two. Button choices, pedals and rumble strength are the same for both, but each
player's pedals and rumble are their own.

**View > Two players** sets **Split screen** to Automatic, Stacked or Side by side.
Automatic puts the views side by side on screens of 16:10 and wider. The
**Resolution** line of the pause menu still changes it for the race you are in.
**Full detail for two players** shows tire marks, smoke and full cars and tracks in
both views; the original leaves them out. Two-player races always use the
original's race display, and never have mirrors. Races for three or four people are not available.

## Custom controller mappings

An adapter or controller missing from SDL's built-in database can use a
custom SDL mapping. On Windows and Linux, the frontend-enabled player looks for
optional `gamecontrollerdb.txt` files next to the executable and in the active
data directory (the directory selected with `--data`/`--data-dir`,
`RECOMPLAUNCHER_DATA`, or portable mode; `build/user-data` relative to the
launch directory by default), beside `controls.json`.
If both files exist, SDL loads the settings-directory file last and uses it
for matching mapping keys. Each mapping line needs a comma-terminated platform
field such as `platform:Windows,` or `platform:Linux,`. Restart the game after
editing or removing a file. The mappings apply to this process only.

Set SDL's `SDL_GAMECONTROLLERCONFIG` environment variable to mapping text for a
one-off override. On older WDC builds, set `SDL_GAMECONTROLLERCONFIG_FILE` to
the full path of the mapping file before launching.

## Optional generic N64 USB profile (Windows)

If your controller matches the layout below, download the
[optional SDL mapping](controller-profiles/generic-n64-windows.txt) and add its
lines to `gamecontrollerdb.txt` in either location above.

Use the default controller bindings in **Settings > Controls**. This profile
maps physical B to SDL B and physical R to SDL right trigger, matching WDC's
defaults. Other ports' N64 presets may instead map B to SDL X or R to right
shoulder, which would select different actions here. Keep **Driving** throttle
and brake in their default **Button** modes: this unit has button triggers,
not analog pedals. If desired, try **Driving > Stick deadzone = 2%** as a
starting point from the unit's center measurements, then check steering; the
SDL mapping itself does not set a deadzone.

| Physical control | Raw SDL input (zero-based) | Profile output |
| --- | --- | --- |
| A / B | buttons 5 / 4 | A / B |
| Start | button 9 | Start |
| L / R / Z | buttons 6 / 7 / 8 | Left shoulder / right trigger / left trigger |
| C up / right / down / left | buttons 0 / 1 / 2 / 3 | Right stick up / right / down / left |
| Stick X / Y | axes 0 / 1 | Left stick X / Y |
| D-pad | hat 0 | D-pad |

There is no measured Select/Back button. Open settings with **Escape or F1**;
Z remains the N64 Z trigger. Buttons 10 and 11 are unconfirmed and unbound.
Use keyboard/mouse for settings actions without a corresponding physical button.

Only opt in if your device has this layout. The measured unit reports USB
VID/PID `0079:0006`, four axes, twelve declared buttons and one hat. The file
contains the observed Windows CRC variants `8630` (SDL 2.32.10), `8e4f`
(SDL 2.26.3) and `79be` (SDL 3.4.18). SDL2 called it `USB Joystick`; SDL3
called it `Microntek USB Joystick`. Matching IDs or CRCs do **not** identify a
layout uniquely. Older SDL versions can replace earlier entries with the same
base GUID even when the CRC differs, and can fall back to that broader match
when opening another device. Check every physical control before racing.

The raw assignments were provided by MatyMeatBoy from a controller measurement
record, with permission to reuse them with attribution: eighteen controls,
206 samples over 10.005 seconds. Native SDL virtual-device checks verify the mapping translation;
physical gameplay in WDC has not been verified. If controls differ, remove the
profile's lines and restart the game.
