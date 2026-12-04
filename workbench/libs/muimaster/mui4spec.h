#ifndef MUIMASTER_MUI4SPEC_H
#define MUIMASTER_MUI4SPEC_H

/*
 * MorphOS MUI 4 prefs value syntax, read by the spec parsers so that a
 * MUI 4 prefs file (Simply Black and friends) loads. Plain C with only
 * <string.h>: tests/check_mui4_specs.py compiles it on the host.
 * Everything runs once, when a spec is parsed at prefs load or setup.
 */

/* MUI 4 appends modifiers to a spec after this byte ('\xa7' in ISO-8859-1):
 * "102211\xa7TI=1fa6ff VIS=50", "\xa7BR=11", "5:x.png\xa7BR=4 C=2" */
#define MUI4_MOD 0xa7

/* length of the spec before its MUI 4 modifiers */
int mui4_spec_len(const char *s);

/* MUI 4 gradient body (after "7:"): "1|r010102|r2c3031|H". Returns 1 and
 * fills angle (90 for H, 0 for V, as the Zune form) and 8-bit colours of
 * the first and last stop; 0 when the string is not of that form. */
int mui4_gradient(const char *s, unsigned long *angle,
    unsigned long start[3], unsigned long end[3]);

/* Cut the MUI 4 colour and style fields off a font spec, in place:
 * "Verdana/15/g/cb7ffff/C234d4d" -> "Verdana/15". A spec with no font
 * name ("/-2/cace6e6", "/c88b2d3") becomes "" (unset). */
void mui4_font_cut(char *name);

/* MUI 4 picture frame ":SLRTB:dir/name.png": the frame type digit is ':'
 * and the five hex digits are state and inner spacing left, right, top,
 * bottom, as in a plain "TSLRTB" frame spec. Fills v[] and returns the
 * offset of the image path; 0 when the string is not of that form. */
int mui4_picture_frame(const char *s, unsigned char v[5]);

/* The file of picture frame spec s: dir, "frames/" when frames is set
 * (MUI 4 keeps them in MUI:Images/frames/), then the path without the
 * modifiers. Returns 0 when it does not fit in size bytes. */
int mui4_frame_name(char *name, int size, const char *dir, int frames,
    const char *s);

/* Frame thickness from the third (thickness) cell of a picture frame
 * image, argb w x h pixels 0xAARRGGBB with cells h x h: the outer white
 * band is the frame, the inner black (red < 128) rectangle the content
 * area. t[] = left, right, top, bottom; all 0 when the cell has no black. */
void mui4_frame_thickness(const unsigned int *argb, int w, int h,
    unsigned short t[4]);

/* Value of the MUI 4 modifier key ("C" in "\xa7BR=4 C=1") in the modifier
 * text mods (from the first \xa7 on); -1 when the key is absent. */
int mui4_mod_int(const char *mods, const char *key);

long mui4_font_color(const char *name);

int mui4_mod_value(const char *s, const char *key, long *val, int hex);

unsigned long mui4_blend(unsigned long a, unsigned long b, int pct);

unsigned long mui4_brighten(unsigned long rgb, long n);

#endif
