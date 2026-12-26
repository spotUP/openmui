/*
    Copyright (C) 2026, The OpenMUI Development Team.

    Remap of a decoded ARGB picture to the pens of a planar screen. Plain C
    with no Amiga calls (pens come from callbacks), so tests/check_png_remap.py
    compiles it on the host. Included by datatypescache.c.
*/

#include "pngremap.h"

/* a 16-bit multiplication on the 68000 */
#define UWORD_(x) (unsigned long)(unsigned short)(x)

/* c's alpha blended onto bg (0xRRGGBB): an opaque 0x00RRGGBB */
unsigned long png_blend(unsigned long c, unsigned long bg)
{
    unsigned long a = c >> 24, out = 0;
    int s;

    for (s = 16; s >= 0; s -= 8)
    {
        unsigned long f = (c >> s) & 255, b = (bg >> s) & 255;
        
        /* (t + 127) / 255 without a division: exact below 65535 */
        f = (UWORD_(f) * UWORD_(a) + UWORD_(b) * UWORD_(255 - a)) + 128;
        out |= ((f + (f >> 8)) >> 8) << s;
    }
    return out;
}

/* Floyd-Steinberg: each pixel's colour plus the error carried from its
 * neighbours goes to pen(); the difference to the pen's real colour is
 * carried on. err holds 6 * (w + 2) shorts. A pen with PNG_PEN_FORCED set
 * was chosen on purpose (a colour kept off the background pen), its error
 * is dropped so the pixels around it do not wash out. A pixel whose own
 * pen is within PNG_DITHER_MIN a gun is drawn with it and carries no error.
 * Soft pixels blend onto bg, or onto bg_in where cls (may be NULL) is set.
 * argb, cls and out are w x h inside rows of stride pixels. */
void png_remap(const unsigned long *argb, unsigned long stride,
    unsigned long w, unsigned long h,
    unsigned long bg, unsigned long bg_in, const unsigned char *cls,
    unsigned char *out, short *err,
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
            unsigned long c = argb[y * stride + x], want = 0, got;
            short *e = cur + 3 * (x + 1);
            long p;
            int s, k, v[3];

            if ((c >> 24) < PNG_ALPHA_MIN)
            {
                out[y * stride + x] = 0; /* masked out, carries no error */
                continue;
            }
            c = png_blend(c, cls && cls[y * stride + x] ? bg_in : bg);
            /* a pen this close draws solid: dithering a 1-2 pixel frame line
             * over a near pen only sprinkles dots into it */
            p = pen(ctx, c, (argb[y * stride + x] >> 24) == 255);
            got = (p & PNG_PEN_FORCED) ? c : rgb(ctx, p);
            for (k = 0, s = 16; k < 3; k++, s -= 8)
            {
                int d = (int)((c >> s) & 255) - (int)((got >> s) & 255);
                if (d > PNG_DITHER_MIN || d < -PNG_DITHER_MIN)
                    break;
            }
            if (k == 3)
            {
                out[y * stride + x] = (unsigned char)p;
                continue;
            }
            for (k = 0, s = 16; k < 3; k++, s -= 8)
            {
                v[k] = (int)((c >> s) & 255) + e[k] / 16;
                if (v[k] < 0) v[k] = 0;
                if (v[k] > 255) v[k] = 255;
                want |= (unsigned long)v[k] << s;
            }
            p = pen(ctx, want, (argb[y * stride + x] >> 24) == 255);
            out[y * stride + x] = (unsigned char)p;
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

/* A frame cell (s x s, corners s / 3) as frame_tile.c draws it: the sides
 * and the centre repeat, so error carried along a repeating side would
 * break at every repeat (a seam). Corners dither as a whole; each line of
 * a side across its repeat direction dithers on its own; the centre takes
 * the nearest pens. A repeat then puts the art's own columns side by side. */
void png_remap_cell(const unsigned long *argb, unsigned long s,
    unsigned long bg, unsigned long bg_in, const unsigned char *cls,
    unsigned char *out, short *err,
    png_pen_fn pen, png_rgb_fn rgb, void *ctx)
{
    unsigned long c = s / 3, o[3], n[3], ix, iy, x, y;

    o[0] = 0, n[0] = c, o[1] = c, n[1] = s - 2 * c, o[2] = s - c, n[2] = c;
    for (iy = 0; iy < 3; iy++)
        for (ix = 0; ix < 3; ix++)
        {
            unsigned long bw = ix == 1 ? 1 : n[ix], bh = iy == 1 ? 1 : n[iy];
            for (y = o[iy]; y < o[iy] + n[iy]; y += bh)
                for (x = o[ix]; x < o[ix] + n[ix]; x += bw)
                    png_remap(argb + y * s + x, s, bw, bh, bg, bg_in,
                        cls ? cls + y * s + x : 0, out + y * s + x,
                        err, pen, rgb, ctx);
        }
}

/* cls[i] = 1 for each pixel below alpha 255 that cannot reach the
 * picture's border through pixels below alpha 255: the inside of a frame
 * ring, over the object's own background rather than its parent's. Returns
 * whether such a pixel is blended (soft). */
int png_bg_classes(const unsigned long *argb, unsigned long w, unsigned long h,
    unsigned char *cls)
{
    unsigned long x, y, i, k, n = w * h, a;
    int changed = 1, soft = 0, sweeps = 64;

    for (y = 0, k = 0; y < h; y++)
        for (x = 0; x < w; x++, k++)
            cls[k] = (argb[k] >> 24) < 255
                && x && y && x < w - 1 && y < h - 1;
    /* shortcut: sweeps until nothing changes, fine for theme-sized pictures
     * (a file made to need more keeps what 64 found). A pixel of the
     * border is 0 from the start, so a set one has all four neighbours. */
#define PNG_OUTSIDE(j) (!cls[j] && argb[j] >> 24 < 255)
#define PNG_SWEEP(k) \
    if (cls[k] && (PNG_OUTSIDE(k - 1) || PNG_OUTSIDE(k + 1) \
        || PNG_OUTSIDE(k - w) || PNG_OUTSIDE(k + w))) \
        cls[k] = 0, changed = 1
    while (changed && sweeps--)
    {
        changed = 0;
        for (k = 0; k < n; k++)
            PNG_SWEEP(k);
        for (k = n; k--; )
            PNG_SWEEP(k);
    }
    for (i = 0; i < n; i++)
        if (cls[i] && (a = argb[i] >> 24) >= PNG_ALPHA_MIN && a < 255)
            soft = 1;
    return soft;
}

/* A pixel in the top left sw x sh of a w x h picture that stays
 * transparent (never drawn), beside one blended onto what is under the
 * picture: reading the screen there at draw time gives that background.
 * Only pixels whose cls (png_bg_classes, NULL: all 0) is which count, so
 * the inside of a frame samples the inside. Returns 0 when no such pixel
 * is blended, or none is transparent. */
int png_bg_sample(const unsigned long *argb, unsigned long w, unsigned long h,
    unsigned long sw, unsigned long sh, const unsigned char *cls, int which,
    long *sx, long *sy)
{
    unsigned long x, y, a;
    int any = 0;

    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            if ((a = argb[y * w + x] >> 24) >= PNG_ALPHA_MIN && a < 255
                && (cls ? cls[y * w + x] : 0) == which)
                any = 1;
    if (!any)
        return 0;
    *sx = -1;
    for (y = 0; y < sh && y < h; y++)
        for (x = 0; x < sw && x < w; x++)
        {
            long d;
            if ((argb[y * w + x] >> 24) >= PNG_ALPHA_MIN
                || (cls ? cls[y * w + x] : 0) != which)
                continue;
            if (*sx < 0)
                *sx = x, *sy = y;
            for (d = 0; d < 4; d++)
            {
                long nx = (long)x + (d == 0) - (d == 1), ny = (long)y + (d == 2) - (d == 3);
                if (nx < 0 || ny < 0 || nx >= (long)w || ny >= (long)h)
                    continue;
                a = argb[ny * w + nx] >> 24;
                if (a >= PNG_ALPHA_MIN && a < 255
                    && (cls ? cls[ny * w + nx] : 0) == which)
                {
                    *sx = x, *sy = y;
                    return 1;
                }
            }
        }
    return *sx >= 0;
}
