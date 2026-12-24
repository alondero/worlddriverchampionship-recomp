# Text reference

## 2D images

`src/game_image.cpp` draws everything flat in the menus, the dialogs and the
pause screen, texts included: a text object holds its image at `+0x14`. The
ROM calls the class `IFaceTexture`.

| Offset | Field |
| --- | --- |
| `+0x00` | texels, a RAM address |
| `+0x04`, `+0x08` | width and height in texels |
| `+0x0C` | bytes allocated for the texels |
| `+0x10` | format: 0 RGBA16, 1 I4, 2 IA4, 3 CI4, 4 CI8 |
| `+0x14` | u8 red, green, blue, for I4 and IA4 |
| `+0x17` | u8: a CI4 or CI8 image fades |
| `+0x18` | palette, 16 or 256 RGBA16 colors |
| `+0x1C` | u8: in H-RES a row of texels is one line, not two |

- Texels are stored from the bottom row up. The draws start T at 128 minus the
  number of rows, where the mirrored tile runs backwards, so "flip y" is the
  plain direction. A tile holds at most 64 rows.
- Packed images in the cartridge start with a 12-byte header; the big-endian
  word at `+4` is the unpacked size. A zlib stream follows.
- One draw adds three calls (`0E`) to the frame's command list at `0x8007ED84`,
  to lists from the display-list arena: the set-up for the format, the load,
  and the texture rectangle (`E4`, or `E5` turned) with its words in `E1` and
  `F1`. Every load goes through tile 7 as RGBA16, whatever the format.
- `func_8006DA18` cuts an image into tiles that fit TMEM. It and
  `func_8006D22C` clip on the left and at the top as `gSPScisTextureRectangle`
  does. `func_8006CCD4` does not clip.
- I4 is a mask of the image's color. It blends as `G_RM_CLD_SURF`, or as
  `G_RM_XLU_SURF` while the race is paused or shows its results.
- CI4 and CI8 replace the picture. With `+0x17` set they show texel times blue
  plus red for all three channels.
- `func_8006D22C` handles only I4 and CI4, and draws CI4 as if in H-RES with
  doubled rows. Other formats print "not implemented".
- Opcode `DE` is BOSS's own, not F3DEX2's `G_DL`. The microcode (`0x17EC`)
  keeps the low half and puts it in the first half of each triangle command:
  `0x0E00` is a shaded, textured triangle without Z on tile 0.

## Text objects and fonts

A text object is 0x38 bytes: +0 `s32` image row bytes (numbers only), +4 `s32` characters, +8 and +C `s32` width and
height in pixels, +10 `u8` shadow, +14 the sprite, +34 `s32` font. It owns no pixels. Setting its string composes the
line in the 4-bit image of a font *slot*, and the sprite shows that image. A slot therefore holds one text at a time.

| Font | Name in debug messages | Height | Sheet in the ROM | Slots: pointers, count, limit | Slot width |
| --- | --- | --- | --- | --- | --- |
| 0 Baby | baby | 11 | 9B1990 | 800DF5F8, 800DF80C, 30 | 160 |
| 1 Small | small | 16 | 9B1BB0 | 800DF690, 800DF808, 20 | 224 |
| 2 Ticker | none | 18 | 9B1250 | 800DF6E4, one slot | 304 |
| 3 Number, small slots | num small | 16 | 9B1F90 | 800DF710, 800DF810, 8 | 32 |
| 3 Number, big slots | num big | 16 | 9B1F90 | 800DF6F0, 800DF814, 8 | 144 |
| 4 Game | game | 10 | 9B2140 | 800DF738, 800DF818, 40 | 208 |
| 5 Small Game | game small | 12 | 9B24A0 | 800DF7E0, 800DF81C, 10 | 208 |

The limits come from the space between the globals. The ROM prints a debug message for a slot above the count and uses
its pointer anyway; the recovered setters refuse one above the limit. A scene allocates only the slots it asks for.

A glyph sheet is a strip of glyphs, and an `s32` table holds the first column of each (80095160 Baby, 80095240 Small,
80095320 Ticker, 80095400 Number, 80095438 Game, 80095528 Small Game). A glyph ends where the next begins. The letter
fonts hold a to z, then `0123456789-#*!@&)(|<>':~_.,?^+/="`, cut to 56, 56, 51, 60 and 60 glyphs; capitals use the
small letters. Number holds `0123456789:.+`. An unknown character is a space.

- Spacing: one pixel between glyphs, none before a comma or in the Game font. A space is 4 pixels, 8 in Ticker.
- Game, Small Game and Number move back 2 pixels before the next character of a word. In the first two the overlapping
  column keeps the pixels of both glyphs; in Number the later glyph replaces it.
- A cell width, only offered for Small, centres each character in a cell. The keyboard of the name entry uses it.
- The gaps are filled with the value of the sheet's first pixels. A Ticker line ends in 40 pixels, of which 16 are
  transparent and take the ticker's emblem.
- The sprite format is I4, or IA4 for Game, Small Game and Number.

## 2D images

`src/game_image.cpp` draws everything flat in the menus, the dialogs and the
pause screen, texts included: a text object holds its image at `+0x14`. The
ROM calls the class `IFaceTexture`.

| Offset | Field |
| --- | --- |
| `+0x00` | texels, a RAM address |
| `+0x04`, `+0x08` | width and height in texels |
| `+0x0C` | bytes allocated for the texels |
| `+0x10` | format: 0 RGBA16, 1 I4, 2 IA4, 3 CI4, 4 CI8 |
| `+0x14` | u8 red, green, blue, for I4 and IA4 |
| `+0x17` | u8: a CI4 or CI8 image fades |
| `+0x18` | palette, 16 or 256 RGBA16 colors |
| `+0x1C` | u8: in H-RES a row of texels is one line, not two |

- Texels are stored from the bottom row up. The draws start T at 128 minus the
  number of rows, where the mirrored tile runs backwards, so "flip y" is the
  plain direction. A tile holds at most 64 rows.
- Packed images in the cartridge start with a 12-byte header; the big-endian
  word at `+4` is the unpacked size. A zlib stream follows.
- One draw adds three calls (`0E`) to the frame's command list at `0x8007ED84`,
  to lists from the display-list arena: the set-up for the format, the load,
  and the texture rectangle (`E4`, or `E5` turned) with its words in `E1` and
  `F1`. Every load goes through tile 7 as RGBA16, whatever the format.
- `func_8006DA18` cuts an image into tiles that fit TMEM. It and
  `func_8006D22C` clip on the left and at the top as `gSPScisTextureRectangle`
  does. `func_8006CCD4` does not clip.
- I4 is a mask of the image's color. It blends as `G_RM_CLD_SURF`, or as
  `G_RM_XLU_SURF` while the race is paused or shows its results.
- CI4 and CI8 replace the picture. With `+0x17` set they show texel times blue
  plus red for all three channels.
- `func_8006D22C` handles only I4 and CI4, and draws CI4 as if in H-RES with
  doubled rows. Other formats print "not implemented".
- Opcode `DE` is BOSS's own, not F3DEX2's `G_DL`. The microcode (`0x17EC`)
  keeps the low half and puts it in the first half of each triangle command:
  `0x0E00` is a shaded, textured triangle without Z on tile 0.

## Text objects and fonts

A text object is 0x38 bytes: +0 `s32` image row bytes (numbers only), +4 `s32` characters, +8 and +C `s32` width and
height in pixels, +10 `u8` shadow, +14 the sprite, +34 `s32` font. It owns no pixels. Setting its string composes the
line in the 4-bit image of a font *slot*, and the sprite shows that image. A slot therefore holds one text at a time.

| Font | Name in debug messages | Height | Sheet in the ROM | Slots: pointers, count, limit | Slot width |
| --- | --- | --- | --- | --- | --- |
| 0 Baby | baby | 11 | 9B1990 | 800DF5F8, 800DF80C, 30 | 160 |
| 1 Small | small | 16 | 9B1BB0 | 800DF690, 800DF808, 20 | 224 |
| 2 Ticker | none | 18 | 9B1250 | 800DF6E4, one slot | 304 |
| 3 Number, small slots | num small | 16 | 9B1F90 | 800DF710, 800DF810, 8 | 32 |
| 3 Number, big slots | num big | 16 | 9B1F90 | 800DF6F0, 800DF814, 8 | 144 |
| 4 Game | game | 10 | 9B2140 | 800DF738, 800DF818, 40 | 208 |
| 5 Small Game | game small | 12 | 9B24A0 | 800DF7E0, 800DF81C, 10 | 208 |

The limits come from the space between the globals. The ROM prints a debug message for a slot above the count and uses
its pointer anyway; the recovered setters refuse one above the limit. A scene allocates only the slots it asks for.

A glyph sheet is a strip of glyphs, and an `s32` table holds the first column of each (80095160 Baby, 80095240 Small,
80095320 Ticker, 80095400 Number, 80095438 Game, 80095528 Small Game). A glyph ends where the next begins. The letter
fonts hold a to z, then `0123456789-#*!@&)(|<>':~_.,?^+/="`, cut to 56, 56, 51, 60 and 60 glyphs; capitals use the
small letters. Number holds `0123456789:.+`. An unknown character is a space.

- Spacing: one pixel between glyphs, none before a comma or in the Game font. A space is 4 pixels, 8 in Ticker.
- Game, Small Game and Number move back 2 pixels before the next character of a word. In the first two the overlapping
  column keeps the pixels of both glyphs; in Number the later glyph replaces it.
- A cell width, only offered for Small, centres each character in a cell. The keyboard of the name entry uses it.
- The gaps are filled with the value of the sheet's first pixels. A Ticker line ends in 40 pixels, of which 16 are
  transparent and take the ticker's emblem.
- The sprite format is I4, or IA4 for Game, Small Game and Number.
