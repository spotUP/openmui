#ifndef _ZUNE_PNGDECODE_H
#define _ZUNE_PNGDECODE_H

/* A PNG picture OpenMUI decoded itself (pngdecode.c, the PNG module in
 * modules.h); datatypescache.c draws it from these fields. */

/* remapped copies a planar picture keeps, one per background pen */
#define PNG_VARIANTS 4

struct png_pic
{
    ULONG *argb;            /* width * height pixels, 0xAARRGGBB */
    struct BitMap *bm;      /* a copy for the screen: blits and tiling */
    PLANEPTR mask;          /* alpha >= PNG_ALPHA_MIN, the masked blit's plane */
    struct ColorMap *cm;    /* pens obtained on a planar screen */
    UWORD npens;
    UBYTE pens[256];
    UBYTE used[256];        /* pens[] holds this pen */
    UBYTE translucent;      /* some alpha below 255 */
    /* planar: soft pixels are blended onto the pen under the picture, read
     * at (bgx, bgy) when it is drawn; one remapped copy per such pen */
    const ULONG *src;       /* the ARGB to remap (a frame's NewImage owns it) */
    struct BitMap *friend;
    UWORD w, h, depth;
    UBYTE cell, nvar, nextvar;
    LONG bgx, bgy;          /* bgx < 0: nothing to blend, pen 0 */
    /* soft pixels inside a ring of opaque ones (cls set) blend onto the
     * pen at (inx, iny) instead: a frame's inside, not its parent */
    UBYTE *cls;
    LONG inx, iny;          /* inx < 0: no such pixels */
    /* key: outer pen | inner pen << 8 */
    struct { LONG pen; struct BitMap *bm; } var[PNG_VARIANTS];
};

#endif /* _ZUNE_PNGDECODE_H */
