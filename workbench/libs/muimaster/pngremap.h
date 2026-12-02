#ifndef _MUIMASTER_PNGREMAP_H
#define _MUIMASTER_PNGREMAP_H

/* alpha below this is transparent on a planar screen (mask bit clear) */
#define PNG_ALPHA_MIN 32
/* a pen this close (per gun) to a pixel draws it undithered */
#define PNG_DITHER_MIN 12
/* set in a pen() result: keep the pen, carry no dither error from it */
#define PNG_PEN_FORCED 0x100

/* the pen for opaque 0xRRGGBB; opaque: the source pixel had alpha 255 */
typedef long (*png_pen_fn)(void *ctx, unsigned long rgb, int opaque);
/* the 0xRRGGBB a pen shows */
typedef unsigned long (*png_rgb_fn)(void *ctx, long pen);

unsigned long png_blend(unsigned long argb, unsigned long bg);
void png_remap(const unsigned long *argb, unsigned long stride,
    unsigned long w, unsigned long h,
    unsigned long bg, unsigned long bg_in, const unsigned char *cls,
    unsigned char *out, short *err,
    png_pen_fn pen, png_rgb_fn rgb, void *ctx);
void png_remap_cell(const unsigned long *argb, unsigned long s,
    unsigned long bg, unsigned long bg_in, const unsigned char *cls,
    unsigned char *out, short *err,
    png_pen_fn pen, png_rgb_fn rgb, void *ctx);
int png_bg_classes(const unsigned long *argb, unsigned long w, unsigned long h,
    unsigned char *cls);
int png_bg_sample(const unsigned long *argb, unsigned long w, unsigned long h,
    unsigned long sw, unsigned long sh, const unsigned char *cls, int which,
    long *sx, long *sy);

#endif
