# Unknown variables and fields

Everything the recovered code reads or writes whose meaning is not known. The
name says so, `unknown_` and the end of the address or the offset, because a
confident wrong name would mislead more than a number does. No function is unknown.

`python -B scripts/check_guest_names.py` compares this page with `src/`: a new
`unknown_` name needs a line here, and one that is gone must leave. "No reader"
means that no recovered function reads it. As all game code is recovered, such a
word has no effect unless code reaches it through a pointer that was not traced.

## Variables

All are in `src/guest_globals.h`.

| Name | Type | What is known | What is missing |
| --- | --- | --- | --- |
| `unknown_7D6E4` | s32 | 0 in the ROM. When set, a time attack opens its two recorders but starts neither recording nor playback | No writer, and nothing says why one would want that |
| `unknown_7D704` | s32 | 1 in the ROM. `draw_tire_marks` starts each race with its value | No writer. A default or a switch; its own purpose cannot be told |
| `unknown_7D780` | s32 | Set to 0 when a frame's lists begin | No reader |
| `unknown_7DF90` | s32 | Cleared once by `game_setup_shared_state`, at boot | No reader |
| `unknown_8059C` | s32 | Cleared when the menu's scene is loaded | No reader |
| `unknown_94F90` | s32 | Cleared when the menu's scene has been loaded | No reader |
| `unknown_ABCE0` | u32[41] | Cleared once by `game_setup_shared_state`, at boot | No reader |
| `unknown_D5A58` | u32[32] | One word for each sample buffer, cleared when the buffer is taken | No reader |
| `unknown_DE990` | s32 | Cleared when the pause menu opens | No reader |

Nine arrays hold a byte for each music channel. A song that starts clears them, and a
new note clears `unknown_C94BC` too. Nothing reads them. They lie among the
state of the channels' effects, so they probably belonged to effects that this
player does not have: `unknown_C93B8`, `unknown_C9444`, `unknown_C944C`,
`unknown_C9454`, `unknown_C945C`, `unknown_C94AC`, `unknown_C94B4`,
`unknown_C94BC`, `unknown_C94D4`.

## Fields

| Structure | Field | What is known |
| --- | --- | --- |
| `Scene`, `src/guest_layouts.h` | `unknown_2E4`, s32 | Cleared when a scene is set up; no reader |
| `Car`, `src/guest_layouts.h` | `unknown_10`, s32 | Cleared by `car_reset`; no reader |
| Car physics, `src/car_dynamics.h` | `unknown_1E8`, float32[4] | One for each wheel, set to 0.1; no reader |
| Car physics, `src/car_dynamics.h` | `unknown_224`, float32 | Set to 0.6; no reader |
| `PuffLook`, `src/guest_layouts.h` | `unknown_2`, u8 | Cleared for each new puff of smoke; no reader |
| `Recorder`, `src/guest_layouts.h` | `unknown_7C`, s32 | The last argument of `recording_setup_recorder`, always 0; no reader |
| `Voice`, `src/game_audio.h` | `unknown_18`, s32; `unknown_20`, `unknown_22`, s16 | Only cleared, and copied with the rest of a voice |
| `Object`, `src/game_career_object.h` | `unknown_1101`, u8 | Cleared when the menu starts; no reader |
| `TitleBand`, `src/game_menu.h` | `unknown_5C`, `unknown_5D`, u8 | Cleared with each new picture; no reader |
| `SeparatorBar`, `src/game_menu.h` | `unknown_8`, `unknown_9`, u8 | Cleared by the bar's setup; no reader |
| `Preview`, `src/game_menu_preview.cpp` | `unknown_160`, s32[3] | One for each car that the preview holds, set to -1; no reader |
| `Preview`, `src/game_menu_preview.cpp` | `unknown_170`, s32 | Cleared by the reset and while the camera is away; no reader |

## Known, but without a known use

These have names because it is certain what they hold, though nobody found who
needs them. Their comments say so: `most_scene_commands`, `menu_button_seen`,
`frame_drawing`, `latest_scissor`, `fog_on`, `scene_matrix_count`,
`menu_start_place` and `frame_filter`, which no code reads, and
`profiler_render_modes` and `gamma_corrected`, which no code changes.

Offsets that no recovered code touches have no name at all. A gap between two
fields of a structure means only that.
