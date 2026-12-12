#ifndef ZUNEPREFS_MUI4CONV_H
#define ZUNEPREFS_MUI4CONV_H

/*
 * MorphOS MUI 4 settings values in OpenMUI's own forms, for themes
 * (themes.c). The preferences program converts a theme's values once,
 * when it applies the theme; the library never sees a MUI 4 form, so no
 * program pays for them. Plain C with <string.h>, <stdio.h> and <stdlib.h> only:
 * tests/check_mui4_specs.py compiles it on the host.
 *
 * The forms (spotUP, from Simply Black by Jambalah):
 *   modifiers after 0xa7  "102211\xa7TI=1fa6ff VIS=50", "\xa7BR=11"
 *                         cut off (tint, opacity, rounded corners: OpenMUI
 *                         has none); nothing left: the record is dropped,
 *                         so the setting's default applies
 *   gradient              "7:1|r010102|r2c3031|H" -> "7:V,01010101,...-..."
 *                         (the digit is the direction; first and last stop)
 *   picture frame         ":02264:FlatPapillon/Button.png" -> a custom
 *                         frame "o02264" (mui4_frame) whose picture is
 *                         MUI4_FRAMES_DIR "FlatPapillon/Button.png", its
 *                         modifiers kept after the name
 *   font                  "Verdana/15/g/cb7ffff/C234d4d" -> "Verdana/15"
 *                         (colour, shadow, style fields cut); no font name
 *                         ("/-2/cace6e6"): dropped
 */

#define MUI4_MOD 0xa7

/* Convert the string value s into out (outsize bytes): the length of the
 * result with its NUL, or 0 when the record is better left out (nothing
 * of it OpenMUI can use). font: the setting is a font. A MUI 3 value
 * comes out as it went in. */
int mui4_convert(const char *s, int font, char *out, int outsize);

/* The MUI 4 modifiers mui4_convert cuts that OpenMUI keeps as items of
 * their own (configdata.h 0x519-0x533; the library draws them only when
 * one is set). A font's text colour "/cRRGGBB" as the penspec "rRRGGBB"
 * (MUICFG_FontPen_*); a frame's "\xa7TI=1fa6ff VIS=50" as
 * "r1fa6ff/50", "r1fa6ff" without VIS, "/50" without TI
 * (MUICFG_FrameTint_*). Into out (at least 16 bytes): the length with
 * its NUL, 0 when s has none. */
int mui4_mod_string(const char *s, int font, char *out, int outsize);

/* A background's "\xa7BR=11 C=1" as MUICFG_BackgroundMod_* value: bits
 * 0-6 the brightness BR (1-100, toward white), bit 7 a centred picture
 * C; 0 when s has neither. */
unsigned long mui4_background_mod(const char *s);

/* Where a theme's picture frames are looked for: MorphOS has them in
 * SYS:Prefs/MUIGfx/frames, and OpenMUI's "4:" brushes in the folder
 * above this one (MorphOS's MUIGfx copied there) */
#define MUI4_FRAMES_DIR "LIBS:OpenMUI/Images/frames/"

/* A picture frame ":SLRTB:name" (S the state, LRTB the inner spacing,
 * modifiers after 0xa7 kept: the picture module applies VIS) as custom
 * frame slot (0 to 15): its spec into spec (7 bytes), its picture's path
 * and modifiers into path (pathsize bytes); the length of name and
 * modifiers, 0 if s is not a picture frame (frames with the same name
 * and modifiers share a custom frame). */
int mui4_frame(const char *s, int slot, char *spec, char *path,
    int pathsize);

#endif
