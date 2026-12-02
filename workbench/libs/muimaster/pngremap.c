/*
    Copyright (C) 2026, The OpenMUI Development Team.

    Remap of a decoded ARGB picture to the pens of a planar screen. Plain C
    with no Amiga calls (pens come from callbacks), so tests/check_png_remap.py
    compiles it on the host. Included by datatypescache.c.
*/

#include "pngremap.h"

/* c's alpha blended onto bg (0xRRGGBB): an opaque 0x00RRGGBB */
unsigned long png_blend(unsigned long c, unsigned long bg)
{
    unsigned long a = c >> 24, out = 0;
    int s;

    for (s = 16; s >= 0; s -= 8)
    {
        unsigned long f = (c >> s) & 255, b = (bg >> s) & 255;
        out |= ((f * a + b * (255 - a) + 127) / 255) << s;
    }
    return out;
}

/* Floyd-Steinberg: each pixel's colour plus the error carried from its
 * neighbours goes to pen(); the difference to the pen's real colour is
 * carried on. err holds 6 * (w + 2) shorts. A pen with PNG_PEN_FORCED set
 * was chosen on purpose (a colour kept off the background pen), its error
 * is dropped so the pixels around it do not wash out. A pixel whose own
 * pen is within PNG_DITHER_MIN a gun is drawn with it and carries no error. */
void png_remap(const unsigned long *argb, unsigned long w, unsigned long h,
    unsigned long bg, unsigned char *out, short *err,
    png_pen_fn pen, png_rgb_fn rgb, void *ctx)
{
    unsigned long x, y, i;
    short *cur = err, *nxt = err + 3 * (w + 2), *t;

    for (i = 0; i < 6 * (w + 2); i++)
        err[i] = 0;
    for (y = 0; y < h; y++)
    {
        for (i = 0; i < 3 * (w + 2); i++)
            nxt[i] = 0;
        for (x = 0; x < w; x++)
        {
            unsigned long c = argb[y * w + x], want = 0, got;
            short *e = cur + 3 * (x + 1);
            long p;
            int s, k, v[3];

            if ((c >> 24) < PNG_ALPHA_MIN)
            {
                out[y * w + x] = 0; /* masked out, carries no error */
                continue;
            }
            c = png_blend(c, bg);
            /* a pen this close draws solid: dithering a 1-2 pixel frame line
             * over a near pen only sprinkles dots into it */
            p = pen(ctx, c, (argb[y * w + x] >> 24) == 255);
            got = (p & PNG_PEN_FORCED) ? c : rgb(ctx, p);
            for (k = 0, s = 16; k < 3; k++, s -= 8)
            {
                int d = (int)((c >> s) & 255) - (int)((got >> s) & 255);
                if (d > PNG_DITHER_MIN || d < -PNG_DITHER_MIN)
                    break;
            }
            if (k == 3)
            {
                out[y * w + x] = (unsigned char)p;
                continue;
            }
            for (k = 0, s = 16; k < 3; k++, s -= 8)
            {
                v[k] = (int)((c >> s) & 255) + e[k] / 16;
                if (v[k] < 0) v[k] = 0;
                if (v[k] > 255) v[k] = 255;
                want |= (unsigned long)v[k] << s;
            }
            p = pen(ctx, want, (argb[y * w + x] >> 24) == 255);
            out[y * w + x] = (unsigned char)p;
            if (p & PNG_PEN_FORCED)
                continue;
            got = rgb(ctx, p);
            for (k = 0, s = 16; k < 3; k++, s -= 8)
            {
                int d = v[k] - (int)((got >> s) & 255);
                e[3 + k] += d * 7;
                nxt[3 * x + k] += d * 3;
                nxt[3 * (x + 1) + k] += d * 5;
                nxt[3 * (x + 2) + k] += d;
            }
        }
        t = cur, cur = nxt, nxt = t;
    }
}
