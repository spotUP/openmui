/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.

*/

#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define DT_V44_SUPPORT

#include <datatypes/pictureclass.h>

#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/datatypes.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/layers.h>
#include <proto/cybergraphics.h>

//#define MYDEBUG 1
#include "debug.h"
#include "support.h"
#include "muimaster_intern.h"
#include "datatypescache.h"

extern struct Library *MUIMasterBase;

/* Built twice in the native build: the library has the image containers,
 * the masked blit and the size of a picture; the picture module
 * (modules.h, classes/zpicture.c) loads and draws pictures and custom
 * frames. Other builds have both halves in the library. */
#if !defined(ZUNE68_GCC_NATIVE)
#define DTC_LIBRARY 1
#define DTC_PICTURES 1
#elif defined(ZUNE_PICTURE_MODULE)
#define DTC_LIBRARY 0
#define DTC_PICTURES 1
#else
#define DTC_LIBRARY 1
#define DTC_PICTURES 0
#endif
#if DTC_PICTURES
static struct List dt_list;
static int dt_initialized;
#endif


struct LayerHookMsg
{
    STACKED struct Layer *layer;
    STACKED struct Rectangle bounds;
    STACKED LONG offsetx;
    STACKED LONG offsety;
};

struct BltMaskHook
{
    struct Hook hook;
    struct BitMap maskBitMap;
    struct BitMap *srcBitMap;
    LONG srcx, srcy;
    LONG destx, desty;
};

#define RECTSIZEX(r) ((r)->MaxX-(r)->MinX+1)
#define RECTSIZEY(r) ((r)->MaxY-(r)->MinY+1)

#define MOD(x,y) ((x)<0 ? (y)-((-(x))%(y)) : (x)%(y))

struct BackFillMsg
{
    struct Layer *Layer;
    struct Rectangle Bounds;
    LONG OffsetX;
    LONG OffsetY;
};

struct BackFillOptions
{
    WORD MaxCopyWidth;   // maximum width for the copy
    WORD MaxCopyHeight;  // maximum height for the copy
//      BOOL CenterX;    // center the tiles horizontally?
//      BOOL CenterY;    // center the tiles vertically?
    WORD OffsetX;      // offset to add
    WORD OffsetY;      // offset to add
    BOOL OffsetTitleY; // add the screen titlebar height to the vertical offset?
};

struct BackFillInfo
{
    struct Hook Hook;
    WORD Width;
    WORD Height;
    struct BitMap *BitMap;
    /*  struct Screen *Screen; */ /* Needed for centering */
    WORD CopyWidth;
    WORD CopyHeight;
    struct BackFillOptions Options;
    WORD OffsetX;
    WORD OffsetY;
};

#if DTC_LIBRARY
#ifndef __AROS__

/* A BltBitMaskPort() replacement which blits masks for interleaved bitmaps
   correctly */
#ifndef _DCC
VOID MyBltMaskBitMap(CONST struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
    struct BitMap *destBitMap, LONG xDest, LONG yDest, LONG xSize,
    LONG ySize, struct BitMap *maskBitMap)
{
    BltBitMap(srcBitMap, xSrc, ySrc, destBitMap, xDest, yDest, xSize, ySize,
        0x99, ~0, NULL);
    BltBitMap(maskBitMap, xSrc, ySrc, destBitMap, xDest, yDest, xSize,
        ySize, 0xe2, ~0, NULL);
    BltBitMap(srcBitMap, xSrc, ySrc, destBitMap, xDest, yDest, xSize, ySize,
        0x99, ~0, NULL);
}
#endif

ASM void HookFunc_BltMask(REG(a0, struct Hook *hook), REG(a1,
        struct LayerHookMsg *msg), REG(a2, struct RastPort *rp))
{
    struct BltMaskHook *h = (struct BltMaskHook *)hook;

    LONG width = msg->bounds.MaxX - msg->bounds.MinX + 1;
    LONG height = msg->bounds.MaxY - msg->bounds.MinY + 1;
    LONG offsetx = h->srcx + msg->offsetx - h->destx;
    LONG offsety = h->srcy + msg->offsety - h->desty;

#ifdef __SASC
    putreg(REG_A4, (long)hook->h_Data);
#endif

    MyBltMaskBitMap(h->srcBitMap, offsetx, offsety, rp->BitMap,
        msg->bounds.MinX, msg->bounds.MinY, width, height, &h->maskBitMap);
}

VOID MyBltMaskBitMapRastPort(struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
    struct RastPort *destRP, LONG xDest, LONG yDest, LONG xSize, LONG ySize,
    ULONG minterm, APTR bltMask)
{
    if (GetBitMapAttr(srcBitMap, BMA_FLAGS) & BMF_INTERLEAVED)
    {
        LONG src_depth = GetBitMapAttr(srcBitMap, BMA_DEPTH);
        struct Rectangle rect;
        struct BltMaskHook hook;

        /* Define the destination rectangle in the rastport */
        rect.MinX = xDest;
        rect.MinY = yDest;
        rect.MaxX = xDest + xSize - 1;
        rect.MaxY = yDest + ySize - 1;

        /* Initialize the hook */
        hook.hook.h_Entry = (HOOKFUNC) HookFunc_BltMask;
#ifdef __SASC
        hook.hook.h_Data = (void *)getreg(REG_A4);
#endif
        hook.srcBitMap = srcBitMap;
        hook.srcx = xSrc;
        hook.srcy = ySrc;
        hook.destx = xDest;
        hook.desty = yDest;

        /* Initialize a bitmap where all plane pointers points to the mask */
        InitBitMap(&hook.maskBitMap, src_depth, GetBitMapAttr(srcBitMap,
                BMA_WIDTH), GetBitMapAttr(srcBitMap, BMA_HEIGHT));
        while (src_depth)
            hook.maskBitMap.Planes[--src_depth] = bltMask;

        /* Blit onto the Rastport */
        DoHookClipRects(&hook.hook, destRP, &rect);
    }
    else
    {
        BltMaskBitMapRastPort(srcBitMap, xSrc, ySrc, destRP, xDest, yDest,
            xSize, ySize, minterm, bltMask);
    }
}

#endif
#endif /* DTC_LIBRARY */

#if DTC_PICTURES

/* OpenMUI reads PNG pictures itself: the png.datatype on a 3.x system may
 * drop the alpha channel (44.6 gives no mask and alpha 0), and theme images
 * then draw their transparent pixels black. Non-interlaced PNG of every
 * colour type and bit depth; an interlaced one, or any other file, still
 * goes through datatypes. The inflate is the one Pixmap.mui uses. */
#include <string.h>
#include <cybergraphx/cybergraphics.h>
#include "classes/zinflate.c"
#include "pngremap.c"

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

static ULONG png_be32(const UBYTE *p)
{
    return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | ((ULONG)p[2] << 8) | p[3];
}

/* sample k of an unfiltered row, of d bits (1, 2, 4, 8 or 16) */
static UWORD png_sample(const UBYTE *l, ULONG k, UBYTE d)
{
    if (d == 8) return l[k];
    if (d == 16) return (l[k << 1] << 8) | l[(k << 1) + 1];
    k *= d;
    return (l[k >> 3] >> (8 - d - (k & 7))) & ((1 << d) - 1);
}

static UBYTE png_to8(UWORD v, UBYTE d)
{
    return d == 16 ? v >> 8 : d == 8 ? v : d == 4 ? v * 17 : d == 2 ? v * 85 : v * 255;
}

/* the whole file decoded to ARGB, or NULL: not a PNG, or one this reader
 * leaves to datatypes */
static ULONG *png_decode(CONST_STRPTR name, UWORD *pw, UWORD *ph)
{
    static const UBYTE sig[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    UBYTE *buf = NULL, *p, *end, *raw = NULL, *row, *prev;
    ULONG *out = NULL, *o, pal[256], w = 0, h = 0, idat = 0, len, rb, x, y, i;
    UWORD key[3] = { 0, 0, 0 };
    UBYTE d = 0, ct = 0, ch, bpp, trns = 0, ok = 0;
    LONG size;
    BPTR fh;

    me->pr_WindowPtr = (APTR)-1;
    fh = Open(name, MODE_OLDFILE);
    me->pr_WindowPtr = oldwin;
    if (!fh) return NULL;
    if (Seek(fh, 0, OFFSET_END) >= 0 && (size = Seek(fh, 0, OFFSET_BEGINNING)) > 8 + 25
        && (buf = AllocVec(size, MEMF_ANY)) && Read(fh, buf, size) == size
        && !memcmp(buf, sig, 8))
        ok = 1;
    Close(fh);
    if (!ok) goto done;

    for (i = 0; i < 256; i++) pal[i] = 0xff000000;
    /* len is kept: gathering IDAT data may overwrite this chunk's header */
    for (p = buf + 8, end = buf + size; end - p >= 12; p += 12 + len)
    {
        ULONG type = png_be32(p + 4);
        UBYTE *c = p + 8;
        len = png_be32(p);
        if (len > (ULONG)(end - c) - 4) break;
        if (type == 0x49484452 && len >= 13)                       /* IHDR */
        {
            w = png_be32(c); h = png_be32(c + 4); d = c[8]; ct = c[9];
            if (c[10] || c[11] || c[12]) goto done;                 /* interlaced: datatypes */
        }
        else if (type == 0x504c5445)                                /* PLTE */
        {
            for (i = 0; i < len / 3 && i < 256; i++)
                pal[i] = 0xff000000 | ((ULONG)c[i * 3] << 16) | (c[i * 3 + 1] << 8) | c[i * 3 + 2];
        }
        else if (type == 0x74524e53)                                /* tRNS */
        {
            if (ct == 3)
                for (i = 0; i < len && i < 256; i++)
                    pal[i] = (pal[i] & 0xffffff) | ((ULONG)c[i] << 24);
            else if (len >= (ct == 2 ? 6 : 2))
            {
                trns = 1;
                for (i = 0; i < 3 && i * 2 < len; i++) key[i] = (c[i * 2] << 8) | c[i * 2 + 1];
            }
        }
        else if (type == 0x49444154)                                /* IDAT */
        {
            /* gather the IDAT data at the start of the buffer (the chunks
               before it were read already) */
            memmove(buf + idat, c, len);
            idat += len;
        }
        else if (type == 0x49454e44) break;                         /* IEND */
    }

    ch = ct == 0 || ct == 3 ? 1 : ct == 2 ? 3 : ct == 4 ? 2 : ct == 6 ? 4 : 0;
    /* shortcut: up to 8192 x 8192, enough for theme pictures and backdrops */
    if (!ch || !w || !h || w > 8192 || h > 8192 || !idat
        || (d != 8 && d != 16 && ((ct != 0 && ct != 3) || d > 8 || (d & (d - 1))))
        || (ct == 3 && d == 16))
        goto done;
    rb = (w * ch * d + 7) >> 3;
    bpp = (ch * d + 7) >> 3;
    if (!(raw = AllocVec(h * (rb + 1), MEMF_ANY)) || !zune_inflate(buf, idat, raw, h * (rb + 1))
        || !(out = AllocVec(w * h * 4, MEMF_ANY)))
        goto done;

    for (y = 0, o = out, prev = NULL; y < h; y++, prev = row)
    {
        UBYTE f = raw[y * (rb + 1)];
        row = raw + y * (rb + 1) + 1;
        for (i = 0; i < rb; i++)
        {
            UWORD a = i >= bpp ? row[i - bpp] : 0, b = prev ? prev[i] : 0;
            UWORD c = i >= bpp && prev ? prev[i - bpp] : 0;
            if (f == 1) row[i] += a;
            else if (f == 2) row[i] += b;
            else if (f == 3) row[i] += (a + b) >> 1;
            else if (f == 4)
            {
                WORD pa = b - c, pb = a - c, pc = pa + pb;
                if (pa < 0) pa = -pa;
                if (pb < 0) pb = -pb;
                if (pc < 0) pc = -pc;
                row[i] += pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
            }
            else if (f) goto fail;
        }
        for (x = 0; x < w; x++)
        {
            ULONG k = x * ch;
            UWORD s0 = png_sample(row, k, d);
            ULONG v;
            if (ct == 3)
                v = pal[s0 & 255];
            else if (ct == 0 || ct == 4)
            {
                v = png_to8(s0, d) * 0x10101UL;
                v |= ct == 4 ? (ULONG)png_to8(png_sample(row, k + 1, d), d) << 24
                    : trns && s0 == key[0] ? 0 : 0xff000000;
            }
            else
            {
                UWORD s1 = png_sample(row, k + 1, d), s2 = png_sample(row, k + 2, d);
                v = ((ULONG)png_to8(s0, d) << 16) | (png_to8(s1, d) << 8) | png_to8(s2, d);
                v |= ct == 6 ? (ULONG)png_to8(png_sample(row, k + 3, d), d) << 24
                    : trns && s0 == key[0] && s1 == key[1] && s2 == key[2] ? 0 : 0xff000000;
            }
            *o++ = v;
        }
    }
    *pw = w; *ph = h;
    goto done;
fail:
    FreeVec(out);
    out = NULL;
done:
    FreeVec(raw);
    FreeVec(buf);
    return out;
}

static void png_free(struct png_pic *pic)
{
    UWORD i;
    if (!pic) return;
    for (i = 0; i < pic->npens; i++) ReleasePen(pic->cm, pic->pens[i]);
    WaitBlit();
    if (!pic->nvar && pic->bm) FreeBitMap(pic->bm);
    for (i = 0; i < pic->nvar; i++) FreeBitMap(pic->var[i].bm);
    FreeVec(pic->mask);
    FreeVec(pic->cls);
    FreeVec(pic->argb);
    FreeVec(pic);
}

/* decode, then make the screen copy: true colour written as it is, a planar
 * screen remapped to pens obtained as the picture datatype does */
static void png_screen_copy(struct png_pic *pic, ULONG w, ULONG h, struct Screen *scr, BOOL cell);

static struct png_pic *png_load(CONST_STRPTR name, struct Screen *scr, UWORD *pw, UWORD *ph)
{
    struct png_pic *pic;
    struct RastPort trp;
    ULONG w, h, n, x, y, mbpr, depth;
    ULONG *argb = png_decode(name, pw, ph);

    if (!argb) return NULL;
    if (!(pic = AllocVec(sizeof(*pic), MEMF_CLEAR)))
    {
        FreeVec(argb);
        return NULL;
    }
    pic->argb = argb;
    png_screen_copy(pic, *pw, *ph, scr, FALSE);
    return pic;
}

/* the pen nearest r,g,b (32 bit guns) among pens 0..ncol-1 other than skip */
static LONG png_pen_except(struct ColorMap *cm, ULONG ncol, LONG skip, ULONG r, ULONG g, ULONG b)
{
    ULONG rgb[3], i, d, best = ~0UL;
    LONG pen = skip, dr, dg, db;

    for (i = 0; i < ncol; i++)
    {
        if ((LONG)i == skip) continue;
        GetRGB32(cm, i, 1, rgb);
        dr = (LONG)(rgb[0] >> 24) - (LONG)(r >> 24);
        dg = (LONG)(rgb[1] >> 24) - (LONG)(g >> 24);
        db = (LONG)(rgb[2] >> 24) - (LONG)(b >> 24);
        d = dr * dr + dg * dg + db * db;
        if (d < best) best = d, pen = i;
    }
    return pen;
}

struct png_pens
{
    struct png_pic *pic;
    UWORD *map;             /* 4 bit a gun colour -> pen + 1, PNG_PEN_FORCED kept */
    ULONG ncol, bg;
    LONG bgpen;
};

/* png_remap's pen for 0xRRGGBB: ObtainBestPen as the picture datatype does,
 * each pen obtained once per picture */
static long png_pen_get(void *ctx, unsigned long c, int opaque)
{
    struct png_pens *pp = ctx;
    struct png_pic *pic = pp->pic;
    UWORD k = ((c >> 12) & 0xf00) | ((c >> 8) & 0xf0) | ((c >> 4) & 0xf);
    UWORD bgk = ((pp->bg >> 12) & 0xf00) | ((pp->bg >> 8) & 0xf0) | ((pp->bg >> 4) & 0xf);
    ULONG r = ((c >> 16) & 255) * 0x01010101, g = ((c >> 8) & 255) * 0x01010101,
        b = (c & 255) * 0x01010101;
    LONG pen;
    /* an opaque colour other than the background's must not vanish on the
     * background's pen; blended edge pixels may */
    BOOL lift = opaque && k != bgk;

    if (pp->map[k])
        return pp->map[k] - 1;
    pen = ObtainBestPen(pic->cm, r, g, b, OBP_Precision, PRECISION_IMAGE, TAG_DONE);
    if (pen == pp->bgpen && lift)
    {
        ReleasePen(pic->cm, pen);
        pen = -1;
    }
    if (pen < 0)
    {
        pen = FindColor(pic->cm, r, g, b, -1);
        if (pen == pp->bgpen && lift)
            pen = png_pen_except(pic->cm, pp->ncol, pp->bgpen, r, g, b) | PNG_PEN_FORCED;
    }
    else if (pic->used[pen])
        ReleasePen(pic->cm, pen);
    else
        pic->used[pen] = 1, pic->pens[pic->npens++] = pen;
    /* shortcut: a forced pen is cached for its 4 bit colour, also when a
     * blended pixel asks for it later; fine for frame art, revisit if it shows */
    pp->map[k] = pen + 1;
    return pen;
}

static unsigned long png_pen_rgb(void *ctx, long pen)
{
    struct png_pens *pp = ctx;
    ULONG rgb[3];

    GetRGB32(pp->pic->cm, pen & 0xff, 1, rgb);
    return ((rgb[0] >> 8) & 0xff0000) | ((rgb[1] >> 16) & 0xff00) | (rgb[2] >> 24);
}

/* pic->src remapped to the screen's pens, soft pixels blended onto bgpen's
 * colour: one ObtainBestPen per colour at 4 bits a gun, Floyd-Steinberg
 * dithered over the pens the screen can give (a frame cell seam free) */
static struct BitMap *png_planar_copy(struct png_pic *pic, LONG bgpen, LONG inpen)
{
    struct png_pens pp;
    struct RastPort trp;
    struct BitMap *bm = NULL;
    ULONG w = pic->w, h = pic->h;
    UBYTE *chunky = AllocVec(w * h, MEMF_ANY);
    WORD *err = AllocVec(6 * (w + 2) * sizeof(WORD), MEMF_ANY);

    pp.map = AllocVec(4096 * sizeof(UWORD), MEMF_CLEAR);
    if (pp.map && chunky && err
        && (bm = AllocBitMap(w, h, pic->depth, BMF_CLEAR, pic->friend)))
    {
        pp.pic = pic;
        pp.ncol = 1UL << pic->depth;
        pp.bgpen = bgpen;
        pp.bg = png_pen_rgb(&pp, bgpen);
        if (pic->cell)
            png_remap_cell((const unsigned long *)pic->src, w, pp.bg,
                png_pen_rgb(&pp, inpen), pic->cls, chunky,
                (short *)err, png_pen_get, png_pen_rgb, &pp);
        else
            png_remap((const unsigned long *)pic->src, w, w, h, pp.bg,
                png_pen_rgb(&pp, inpen), pic->cls, chunky,
                (short *)err, png_pen_get, png_pen_rgb, &pp);
        InitRastPort(&trp);
        trp.BitMap = bm;
        WriteChunkyPixels(&trp, 0, 0, w - 1, h - 1, chunky, w);
    }
    FreeVec(err);
    FreeVec(chunky);
    FreeVec(pp.map);
    return bm;
}

/* the mask plane and, with a screen, the bitmap of pic->argb (w x h);
 * cell: a picture frame's cell, whose sides and centre repeat */
static void png_screen_copy(struct png_pic *pic, ULONG w, ULONG h, struct Screen *scr, BOOL cell)
{
    struct RastPort trp;
    ULONG x, y, mbpr, depth;
    ULONG *argb = pic->argb;

    mbpr = ((w + 15) >> 4) << 1;
    if ((pic->mask = AllocVec(mbpr * h, MEMF_CHIP | MEMF_CLEAR)))
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++)
            {
                UBYTE a = argb[y * w + x] >> 24;
                if (a != 255) pic->translucent = 1;
                if (a >= PNG_ALPHA_MIN) pic->mask[y * mbpr + (x >> 3)] |= 0x80 >> (x & 7);
            }
    if (!pic->translucent)
    {
        FreeVec(pic->mask);
        pic->mask = NULL;
    }
    if (!scr) return pic;

    depth = GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH);
    InitRastPort(&trp);
    if (depth > 8)
    {
        if (ZuneOpenCyberGfx() && (pic->bm = AllocBitMap(w, h, depth, BMF_MINPLANES, scr->RastPort.BitMap)))
        {
            trp.BitMap = pic->bm;
            WritePixelArray(argb, 0, 0, w * 4, &trp, 0, 0, w, h, RECTFMT_ARGB);
        }
    }
    else
    {
        pic->cm = scr->ViewPort.ColorMap;
        pic->src = argb;
        pic->friend = scr->RastPort.BitMap;
        pic->w = w, pic->h = h, pic->depth = depth, pic->cell = cell;
        pic->bgx = pic->inx = -1;
        /* a frame cell's top left corner, or the left half (the first
         * state of a two state image) */
        if (pic->translucent)
        {
            ULONG sw = cell ? w / 3 : (w + 1) / 2, sh = cell ? h / 3 : h;
            if ((pic->cls = AllocVec(w * h, MEMF_ANY))
                && !(png_bg_classes((const unsigned long *)argb, w, h, pic->cls)
                    && png_bg_sample((const unsigned long *)argb, w, h, sw, sh,
                        pic->cls, 1, &pic->inx, &pic->iny)))
            {
                FreeVec(pic->cls);
                pic->cls = NULL;
                pic->inx = -1;
            }
            png_bg_sample((const unsigned long *)argb, w, h, sw, sh, pic->cls, 0,
                &pic->bgx, &pic->bgy);
        }
        pic->bm = png_planar_copy(pic, 0, 0);
        if (pic->bm)
        {
            pic->var[0].pen = 0, pic->var[0].bm = pic->bm;
            pic->nvar = 1, pic->nextvar = 1;
        }
    }
    return pic;
}

/* the copy of a planar picture for drawing at x, y of rp: soft pixels
 * blended onto the pen under them, outside and inside a frame ring. Up to
 * two ReadPixel a draw; pens not seen before remap once (PNG_VARIANTS
 * kept, oldest dropped). Only the top left lw x lh of the picture lands at
 * x, y (a cut frame): a sample beyond it reads the picture's own other
 * parts, so the copy last used stays. */
static struct BitMap *png_bitmap_for(struct png_pic *pic, struct RastPort *rp,
    LONG x, LONG y, LONG lw, LONG lh)
{
    LONG pen, inpen = 0;
    UWORD i;
    struct BitMap *bm;

    if (!pic->cm || pic->bgx < 0 || !pic->nvar)
        return pic->bm;
    if (pic->bgx >= lw || pic->bgy >= lh
        || (pic->inx >= 0 && (pic->inx >= lw || pic->iny >= lh)))
        return pic->bm;
    pen = ReadPixel(rp, x + pic->bgx, y + pic->bgy);
    if (pic->inx >= 0)
        inpen = ReadPixel(rp, x + pic->inx, y + pic->iny);
    if (pen < 0 || inpen < 0)
        return pic->bm;
    if (pic->inx < 0)
        inpen = pen;
    for (i = 0; i < pic->nvar; i++)
        if (pic->var[i].pen == (pen | inpen << 8))
            return pic->bm = pic->var[i].bm;
    if (!(bm = png_planar_copy(pic, pen, inpen)))
        return pic->bm;
    if (pic->nvar < PNG_VARIANTS)
        i = pic->nvar++;
    else
    {
        i = pic->nextvar;
        pic->nextvar = (i + 1) % PNG_VARIANTS;
        WaitBlit();
        FreeBitMap(pic->var[i].bm);
    }
    pic->var[i].pen = pen | inpen << 8, pic->var[i].bm = bm;
    return pic->bm = bm;
}

/* the picture's bitmap and mask plane, decoded here or by datatypes;
 * with rp, a decoded one blended for drawing at x, y of rp */
static struct BitMap *dt_node_bitmap(struct dt_node *node, APTR *mask,
    struct RastPort *rp, LONG x, LONG y)
{
    struct BitMap *bitmap = NULL;

    *mask = NULL;
    if (node->png)
    {
        *mask = node->png->mask;
        return rp ? png_bitmap_for(node->png, rp, x, y, 0x7fff, 0x7fff) : node->png->bm;
    }
    GetDTAttrs(node->o, PDTA_DestBitMap, (IPTR) & bitmap, TAG_DONE);
    if (NULL == bitmap)
        GetDTAttrs(node->o, PDTA_BitMap, (IPTR) & bitmap, TAG_DONE);
    if (bitmap)
        GetDTAttrs(node->o, PDTA_MaskPlane, (IPTR) mask, TAG_DONE);
    return bitmap;
}

static Object *LoadDTPicture(CONST_STRPTR filename, struct Screen *scr, BOOL dtDoRemap, BOOL dtBMFree)
{
    struct Process *myproc = (struct Process *)FindTask(NULL);
    APTR oldwindowptr = myproc->pr_WindowPtr;
    Object *o;

    /* Suppress requesters */
    myproc->pr_WindowPtr = (APTR) - 1;

    if (!scr)
    {
        dtDoRemap = FALSE;
    }

    o = !ZUNE_DATATYPES() ? NULL : NewDTObject((APTR) filename,
        DTA_SourceType,         DTST_FILE,
        DTA_GroupID,            GID_PICTURE,
        OBP_Precision,          PRECISION_EXACT,
        PDTA_DestMode,          PMODE_V43,
        (scr) ? PDTA_Screen : TAG_IGNORE ,
            (IPTR) scr,
        (scr) ? PDTA_UseFriendBitMap : TAG_IGNORE ,
            TRUE,
        TAG_DONE);

    /* restore window behaviour */
    myproc->pr_WindowPtr = oldwindowptr;
    D(bug("[Zune:DTC] %s: picture datatype object @ 0x%p\n", __func__, o));

    if (o)
    {
        struct BitMapHeader *bmhd = NULL;
        struct FrameInfo fri = { 0 };

        GetDTAttrs(o, PDTA_BitMapHeader, (IPTR) &bmhd, TAG_DONE);
        if ((bmhd) && (bmhd->bmh_Masking == mskHasAlpha))
        {
            if (scr && GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) >= 15)
            {
                dtDoRemap = FALSE;
                dtBMFree = FALSE;
            }
        }
        SetAttrs(o, PDTA_Remap, dtDoRemap, TAG_DONE);
        SetAttrs(o, PDTA_FreeSourceBitMap, dtBMFree, TAG_DONE);

        D(bug("[Zune:DTC] %s:  DTM_FRAMEBOX\n", __func__, o));
        DoMethod(o, DTM_FRAMEBOX, NULL, (IPTR) & fri, (IPTR) & fri,
            sizeof(struct FrameInfo), 0);

        if (fri.fri_Dimensions.Depth > 0)
        {
            D(bug("[Zune:DTC] %s:  DTM_PROCLAYOUT\n", __func__, o));
            if (DoMethod(o, DTM_PROCLAYOUT, NULL, 1))
            {
                return o;
            }
        }
        DisposeDTObject(o);
    }
    return NULL;
}

/*
void dt_init(void)
{
}

void dt_cleanup(void)
{
}
*/

char *allocPath(const char *str)
{
    const char *s0, *s1;
    char *s;
    int l;

    s = NULL;
    s0 = str;

    s1 = PathPart(str);
    if (s1)
    {
        for (l = 0; s0 != s1; s0++, l++);
        s = AllocVec(l + 1, MEMF_CLEAR);
        if (s)
            strncpy(s, str, l);
    }
    return s;
}

void freeString(char *str)
{
    if (str)
        FreeVec(str);
}

char *SkipChars(char *v)
{
    char *c;

    c = strstr(v, "=");
    return c ? c + 1 : NULL;
}

int GetInt(char *v)
{
    char *c;
    c = SkipChars(v);
    return c ? atol(c) : 0;
}

BOOL GetBool(char *v, char *id)
{
    if (strstr(v, id))
        return TRUE;
    else
        return FALSE;
}

void GetIntegers(char *v, int *v1, int *v2)
{
    char *c;
    long first;
    c = SkipChars(v);
    if (c)
    {
        /* Read decimal tokens without stdio startup or fixed-size buffers.
           Like the old "%s %s" scan, convert each whole token with atol. */
        while (*c && isspace((unsigned char)*c))
            c++;
        if (!*c)
            return;
        first = atol(c);
        while (*c && !isspace((unsigned char)*c))
            c++;
        while (*c && isspace((unsigned char)*c))
            c++;
        if (!*c)
        {
            *v1 = -1;
            *v2 = first;
        }
        else
        {
            *v1 = first;
            *v2 = atol(c);
        }
    }
}
#endif /* DTC_PICTURES */

#if DTC_LIBRARY
/* Function:   Create a new Image with the specified dimensions
 * Input:      UWORD   w, h:
    *                          width and height ofthe wished Image
 * Output:     NewImage:
    *                          Pointer to the Created image or NULL
    * Bugs:        Not known yet
    * NOTES:      Function will only return non-NULL if all allocations could be done
    *             so you have not to check something inside the NewImage structure
*/
struct NewImage *NewImageContainer(UWORD w, UWORD h)
{

    struct NewImage *ni;

    if (!w || !h || (ULONG)w > ((ULONG)-1 / 4) / h)
        return NULL;

    ni = AllocVec(sizeof(struct NewImage), MEMF_ANY | MEMF_CLEAR);
    if (ni)
    {
        ni->w = w;
        ni->h = h;
        ni->data = AllocVec((ULONG)w * h * 4, MEMF_ANY | MEMF_CLEAR);
        if (ni->data == NULL)
        {
            FreeVec(ni);
            ni = NULL;
        }
    }
    return ni;
}

/* Function:   Remove all Memory used by an Image
 * Input:      NewImage ni:
    *                          Pointer to an Image to be deallocated
    * Bugs:        Not known
*/
void DisposeImageContainer(struct NewImage *ni)
{

    if (ni)
    {
        if (ni->data)
        {
            FreeVec(ni->data);
        }
        if (ni->o != NULL)
            DisposeDTObject(ni->o);
        FreeVec(ni);
    }
}
#endif /* DTC_LIBRARY */

#if DTC_PICTURES
/* Function:   Load an Image from a file
 * Input:      char   name:
    *                          Filename of the Image to load
 * Output:     NewImage:
    *                          Pointer to the Created image or NULL
    * Bugs:        Not known yet
    * NOTES:      Function will only return non-NULL if all allocations could be done
    *             so you have not to check something inside the NewImage struct.
    *             This function uses DataTypes for loading images, so be sure to have
    *             the specific DataTypes installed
*/
struct NewImage *GetImageFromFile(char *name, struct Screen *scr)
{

    struct BitMapHeader *bmhd = NULL;
    struct NewImage *ni;

    struct pdtBlitPixelArray pa;
    Object *pic;
    UWORD w, h;
    ULONG a, depth;
    UBYTE mask;
    ULONG *png;
    ni = NULL;

    /* a PNG is read here, so its alpha is kept whatever datatypes are
       installed; a planar screen still gets the remapped copy below */
    if ((png = png_decode(name, &w, &h)))
    {
        if ((ni = NewImageContainer(w, h)))
            CopyMem(png, ni->data, w * h * 4);
        FreeVec(png);
        if (ni && scr != NULL
            && GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) < 15
            && (ni->o = LoadDTPicture(name, scr, FALSE, FALSE)))
        {
            GetDTAttrs(ni->o, PDTA_DestBitMap, (IPTR) & ni->bitmap, TAG_DONE);
            if (ni->bitmap == NULL)
                GetDTAttrs(ni->o, PDTA_BitMap, (IPTR) & ni->bitmap, TAG_DONE);
            if (ni->bitmap)
                GetDTAttrs(ni->o, PDTA_MaskPlane, (IPTR) & ni->mask, TAG_DONE);
        }
        return ni;
    }

    pic = !ZUNE_DATATYPES() ? NULL : NewDTObject(name, DTA_SourceType, DTST_FILE,
        DTA_GroupID, GID_PICTURE,
        PDTA_Remap, FALSE, PDTA_DestMode, PMODE_V43, TAG_DONE);
    if (pic)
    {
        get(pic, PDTA_BitMapHeader, &bmhd);
        if (bmhd)
        {
            w = bmhd->bmh_Width;
            h = bmhd->bmh_Height;
            mask = bmhd->bmh_Masking;
            ni = NewImageContainer(w, h);
            if (ni)
            {
                pa.MethodID = PDTM_READPIXELARRAY;
                pa.pbpa_PixelData = (APTR) ni->data;
                pa.pbpa_PixelFormat = PBPAFMT_ARGB;
                pa.pbpa_PixelArrayMod = w * 4;
                pa.pbpa_Left = 0;
                pa.pbpa_Top = 0;
                pa.pbpa_Width = w;
                pa.pbpa_Height = h;
                DoMethodA(pic, (Msg) & pa);
                if (mask != mskHasAlpha)
                {
#if !AROS_BIG_ENDIAN
                    for (a = 0; a < (w * h); a++)
                        ni->data[a] |= 0x000000ff;
#else
                    for (a = 0; a < (w * h); a++)
                        ni->data[a] |= 0xff000000;
#endif
                }
                if (scr != NULL)
                {
                    depth = (ULONG) GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH);

                    /* remapped to the screen's pens: unremapped, a palette
                     * screen shows the file's pen numbers */
                    if (depth < 15)
                        ni->o = LoadDTPicture(name, scr, TRUE, FALSE);
                    if (ni->o != NULL)
                    {
                        GetDTAttrs(ni->o, PDTA_DestBitMap,
                            (IPTR) & ni->bitmap, TAG_DONE);
                        if (ni->bitmap == NULL)
                            GetDTAttrs(ni->o, PDTA_BitMap,
                                (IPTR) & ni->bitmap, TAG_DONE);

                        if (ni->bitmap)
                            GetDTAttrs(ni->o, PDTA_MaskPlane,
                                (IPTR) & ni->mask, TAG_DONE);
                    }
                }
            }
        }
        DisposeDTObject(pic);
    }
    return ni;


}

BOOL ReadPropConfig(struct dt_node * data, struct Screen * scr)
{

    char buffer[256];
    char *line, *v;
    BPTR file;

    file = Open(data->filename, MODE_OLDFILE);
    if (file)
    {
        do
        {
            line = FGets(file, buffer, 256);
            if (line)
            {
                if ((v = strstr(line, "ContainerTop ")) == line)
                {
                    GetIntegers(v, &data->ContainerTop_o,
                        &data->ContainerTop_s);
                }
                else if ((v = strstr(line, "ContainerVertTile ")) == line)
                {
                    GetIntegers(v, &data->ContainerVertTile_o,
                        &data->ContainerVertTile_s);
                }
                else if ((v = strstr(line, "KnobTop ")) == line)
                {
                    GetIntegers(v, &data->KnobTop_o, &data->KnobTop_s);
                }
                else if ((v = strstr(line, "KnobTileTop ")) == line)
                {
                    GetIntegers(v, &data->KnobTileTop_o,
                        &data->KnobTileTop_s);
                }
                else if ((v = strstr(line, "KnobVertGripper ")) == line)
                {
                    GetIntegers(v, &data->KnobVertGripper_o,
                        &data->KnobVertGripper_s);
                }
                else if ((v = strstr(line, "KnobTileBottom ")) == line)
                {
                    GetIntegers(v, &data->KnobTileBottom_o,
                        &data->KnobTileBottom_s);
                }
                else if ((v = strstr(line, "KnobBottom ")) == line)
                {
                    GetIntegers(v, &data->KnobBottom_o,
                        &data->KnobBottom_s);
                }
                else if ((v = strstr(line, "ContainerBottom ")) == line)
                {
                    GetIntegers(v, &data->ContainerBottom_o,
                        &data->ContainerBottom_s);
                }
                else if ((v = strstr(line, "ContainerLeft ")) == line)
                {
                    GetIntegers(v, &data->ContainerLeft_o,
                        &data->ContainerLeft_s);
                }
                else if ((v = strstr(line, "ContainerHorTile ")) == line)
                {
                    GetIntegers(v, &data->ContainerHorTile_o,
                        &data->ContainerHorTile_s);
                }
                else if ((v = strstr(line, "KnobLeft ")) == line)
                {
                    GetIntegers(v, &data->KnobLeft_o, &data->KnobLeft_s);
                }
                else if ((v = strstr(line, "KnobTileLeft ")) == line)
                {
                    GetIntegers(v, &data->KnobTileLeft_o,
                        &data->KnobTileLeft_s);
                }
                else if ((v = strstr(line, "KnobHorGripper ")) == line)
                {
                    GetIntegers(v, &data->KnobHorGripper_o,
                        &data->KnobHorGripper_s);
                }
                else if ((v = strstr(line, "KnobTileRight ")) == line)
                {
                    GetIntegers(v, &data->KnobTileRight_o,
                        &data->KnobTileRight_s);
                }
                else if ((v = strstr(line, "KnobRight ")) == line)
                {
                    GetIntegers(v, &data->KnobRight_o, &data->KnobRight_s);
                }
                else if ((v = strstr(line, "ContainerRight ")) == line)
                {
                    GetIntegers(v, &data->ContainerRight_o,
                        &data->ContainerRight_s);
                }
            }
        }
        while (line);
        Close(file);
    }
    STRPTR path = allocPath(data->filename);
    if (path)
    {
        BPTR lock = Lock(path, ACCESS_READ);
        if (lock)
        {
            BPTR oldcd = CurrentDir(lock);
            data->img_verticalcontainer =
                GetImageFromFile("Container/Vertical", scr);
            data->img_verticalknob = GetImageFromFile("Knob/Vertical", scr);
            data->img_horizontalcontainer =
                GetImageFromFile("Container/Horizontal", scr);
            data->img_horizontalknob =
                GetImageFromFile("Knob/Horizontal", scr);
            data->img_up = GetImageFromFile("ArrowUp/default", scr);
            data->img_down = GetImageFromFile("ArrowDown/default", scr);
            data->img_left = GetImageFromFile("ArrowLeft/default", scr);
            data->img_right = GetImageFromFile("ArrowRight/default", scr);

            CurrentDir(oldcd);
            UnLock(lock);

        }
        freeString(path);
    }

    if (data->img_horizontalcontainer && data->img_horizontalknob
        && data->img_verticalcontainer && data->img_verticalknob
        && data->img_up && data->img_down && data->img_left
        && data->img_right)
        return TRUE;
    return FALSE;
}

void FreePropConfig(struct dt_node *data)
{
    DisposeImageContainer(data->img_verticalcontainer);
    DisposeImageContainer(data->img_verticalknob);
    DisposeImageContainer(data->img_horizontalcontainer);
    DisposeImageContainer(data->img_horizontalknob);
    DisposeImageContainer(data->img_up);
    DisposeImageContainer(data->img_down);
    DisposeImageContainer(data->img_left);
    DisposeImageContainer(data->img_right);

}

BOOL ReadFrameConfig(CONST_STRPTR filename, struct dt_frame_image *fi,
    struct Screen *scr)
{

    char buffer[256];
    char *line, *v;
    BPTR file;

    fi->noalpha = FALSE;

    file = Open(filename, MODE_OLDFILE);
    if (file)
    {
        do
        {
            line = FGets(file, buffer, 256);
            if (line)
            {
                if ((v = strstr(line, "TileLeft ")) == line)
                {
                    fi->tile_left = GetInt(v);
                }
                else if ((v = strstr(line, "TileTop ")) == line)
                {
                    fi->tile_top = GetInt(v);
                }
                else if ((v = strstr(line, "TileRight ")) == line)
                {
                    fi->tile_right = GetInt(v);
                }
                else if ((v = strstr(line, "TileBottom ")) == line)
                {
                    fi->tile_bottom = GetInt(v);
                }
                else if ((v = strstr(line, "InnerLeft ")) == line)
                {
                    fi->inner_left = GetInt(v);
                }
                else if ((v = strstr(line, "InnerTop ")) == line)
                {
                    fi->inner_top = GetInt(v);
                }
                else if ((v = strstr(line, "InnerRight ")) == line)
                {
                    fi->inner_right = GetInt(v);
                }
                else if ((v = strstr(line, "InnerBottom ")) == line)
                {
                    fi->inner_bottom = GetInt(v);
                }
                else if ((v = strstr(line, "NoAlpha ")) == line)
                {
                    fi->noalpha = GetBool(v, "Yes");
                }
            }
        }
        while (line);
        Close(file);
    }

    STRPTR path = allocPath(filename);
    if (path)
    {
        BPTR lock = Lock(path, ACCESS_READ);
        if (lock)
        {
            BPTR oldcd = CurrentDir(lock);
            fi->img_up = GetImageFromFile("up/default", scr);
            fi->img_down = GetImageFromFile("down/default", scr);

            CurrentDir(oldcd);
            UnLock(lock);

        }
        freeString(path);
    }
    if (fi->img_up && fi->img_down)
        return TRUE;
    return FALSE;
}

void FreeFrameConfig(struct dt_frame_image *fi)
{
    if (fi != NULL)
    {
        DisposeImageContainer(fi->img_up);
        DisposeImageContainer(fi->img_down);
    }
}

void dispose_custom_frame(struct dt_frame_image *fi)
{
    if (fi != NULL)
    {
        FreeVec(((struct dt_custom_frame *)fi)->inside);
        FreeFrameConfig(fi);
        FreeVec(fi);
    }
}

/* How far a picture frame reaches in along the middle of a side (n
 * pixels from p, step apart, from the cropped edge): one past its last
 * pixel that is not transparent, as MUI 5 makes the frame (MorphOS 3.21,
 * measured with test pictures: a line 1, lines at 0 and 3 4) */
static short frame_picture_reach(const ULONG *p, int step, int n)
{
    int i, r = 0;

    for (i = 0; i < n; i++)
        if (GET_A(p[i * step]))
            r = i + 1;
    return r;
}

/* A MUI 4 picture frame (MorphOS's MUIGfx/frames, a theme's picture
 * frames as the preferences program converts them): three squares side
 * by side, the frame up, the frame down and the inside's shape; each
 * square's corners are a third of it */
static BOOL ReadFramePicture(CONST_STRPTR filename, struct dt_frame_image *fi,
    struct Screen *scr)
{
    char name[256];
    struct NewImage *ni;
    CONST_STRPTR m;
    int s, i, vis = 100;

    /* modifiers after the name (the 0xa7 byte, MUI 4's): VIS=n, the
     * frame's opacity in percent; the others are not drawn */
    for (i = 0; filename[i] && (UBYTE)filename[i] != 0xa7; i++)
        if (i == sizeof(name) - 1)
            return FALSE;
    CopyMem((APTR)filename, name, i);
    name[i] = 0;
    for (m = filename + i; *m; )
    {
        /* each modifier follows the 0xa7 byte or a space */
        if (m[1] == 'V' && m[2] == 'I' && m[3] == 'S' && m[4] == '=')
            for (vis = 0, m += 5; *m >= '0' && *m <= '9'; m++)
                vis = vis * 10 + *m - '0';
        else
            m++;
        while (*m && *m != ' ')
            m++;
    }
    if (!(ni = GetImageFromFile(name, scr)))
        return FALSE;
    s = ni->h;
    if (ni->w >= 2 * s && s >= 3)
    {
        const ULONG *d = ni->data;
        int w = ni->w, c = 0, t;

        /* MUI 5 crops the picture to what is not transparent in the frame
         * up: that is the object's edge (MorphOS 3.21, test pictures).
         * The same margin all round here. */
        for (c = 0; 2 * c < s - 2; c++)
        {
            for (i = c; i < s - c; i++)
                if (GET_A(d[c * w + i]) || GET_A(d[(s - 1 - c) * w + i])
                    || GET_A(d[i * w + c]) || GET_A(d[i * w + s - 1 - c]))
                    break;
            if (i < s - c)
                break;
        }
        d += c * w + c;
        t = s / 3 - c;
        if (t < 1)
            t = 1;
        s -= 2 * c;
        if ((fi->img_up = NewImageContainer(s, s))
            && (fi->img_down = NewImageContainer(s, s)))
        {
            DrawPartToImage(ni, fi->img_up, c, c, s, s, 0, 0);
            DrawPartToImage(ni, fi->img_down, s + 3 * c, c, s, s, 0, 0);

            fi->tile_left = fi->tile_top = fi->tile_right
                = fi->tile_bottom = t;
            fi->inner_left = frame_picture_reach(d + s / 2 * w, 1, t);
            fi->inner_right = frame_picture_reach(d + s / 2 * w + s - 1, -1,
                t);
            fi->inner_top = frame_picture_reach(d + s / 2, w, t);
            fi->inner_bottom = frame_picture_reach(d + (s - 1) * w + s / 2,
                -w, t);
            /* the inside's shape, where the third square has it: black
             * (dark, opaque) is inside */
            if (w >= 3 * (s + 2 * c) && s < 256
                && (((struct dt_custom_frame *)fi)->inside = AllocVec(2 * s,
                    MEMF_ANY)))
            {
                UBYTE *in = ((struct dt_custom_frame *)fi)->inside;
                int y, x;

                ((struct dt_custom_frame *)fi)->inside_size = s;
                for (y = 0; y < s; y++)
                {
                    const ULONG *row = d + y * w + 2 * (s + 2 * c);

                    for (x = 0; x < s && (GET_A(row[x]) < 128
                        || GET_R(row[x]) >= 128); x++)
                        ;
                    in[2 * y] = x == s ? 0xff : x;
                    for (x = 0; x < s && (GET_A(row[s - 1 - x]) < 128
                        || GET_R(row[s - 1 - x]) >= 128); x++)
                        ;
                    in[2 * y + 1] = x == s ? 0xff : x;
                }
                /* all inside: the plain square needs no clipping */
                for (y = 0; y < 2 * s && !in[y]; y++)
                    ;
                if (y == 2 * s)
                {
                    FreeVec(in);
                    ((struct dt_custom_frame *)fi)->inside = NULL;
                }
            }
            if (vis < 100)
                for (i = 0; i < s * s; i++)
                {
                    ULONG *u = &fi->img_up->data[i];
                    ULONG *dn = &fi->img_down->data[i];

                    *u = SET_ARGB((UWORD)GET_A(*u) * vis / 100, GET_R(*u),
                        GET_G(*u), GET_B(*u));
                    *dn = SET_ARGB((UWORD)GET_A(*dn) * vis / 100, GET_R(*dn),
                        GET_G(*dn), GET_B(*dn));
                }
        }
    }
    DisposeImageContainer(ni);
    return fi->img_up && fi->img_down;
}

struct dt_frame_image *load_custom_frame(CONST_STRPTR filename,
    struct Screen *scr)
{
    struct dt_frame_image *fi;
    STRPTR part;
    BOOL config;

    /* Every window open tries all 16 custom frame slots; most are empty.
     * Decide on the name before allocating anything. */
    if (!filename || !filename[0])
        return NULL;
    /* Keep nested library calls separate: FilePart uses DOSBase,
     * while the outer inline Stricmp needs UtilityBase in A6. */
    part = FilePart(filename);
    config = Stricmp(part, "frame.config") == 0;
    fi = AllocVec(sizeof(struct dt_custom_frame), MEMF_ANY | MEMF_CLEAR);
    if (fi && !(config ? ReadFrameConfig(filename, fi, scr)
        : ReadFramePicture(filename, fi, scr)))
    {
        FreeFrameConfig(fi);
        FreeVec(fi);
        fi = NULL;
    }
    if (fi)
        dt_custom_frame_init((struct dt_custom_frame *)fi);
    return fi;
}

struct dt_node *dt_load_picture(CONST_STRPTR filename, struct Screen *scr)
{
    struct dt_node *node;
    ObtainSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
    if (!dt_initialized)
    {
        NewList(&dt_list);
        dt_initialized = 1;
    }

    node = List_First(&dt_list);
    while (node)
    {
        if (!Stricmp(filename, node->filename) && scr == node->scr)
        {
            node->count++;
            ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
            return node;
        }
        node = Node_Next(node);
    }

    if ((node =
        (struct dt_node *)AllocVec(sizeof(struct dt_node), MEMF_CLEAR)))
    {

        if ((node->filename = StrDup(filename)))
        {
            STRPTR part = FilePart(filename);
            /* create the datatypes object */
            D(bug("[Zune:DTC] %s: loading %s\n", __func__, filename));

            /* special configuration image for prop gadgets */
            if ((Stricmp(part, "prop.config") == 0)
                || (Stricmp(part, "config") == 0))
            {
                if (ReadPropConfig(node, scr))
                {

                    node->mode = MODE_PROP;
                    node->scr = scr;
                    node->count = 1;
                    AddTail((struct List *)&dt_list, (struct Node *)node);
                    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
                    return node;
                }
                else
                {
                    FreePropConfig(node);
                }
            }
            else
            {
                UWORD pw, ph;

                if ((node->png = png_load(filename, scr, &pw, &ph)))
                {
                    node->width = pw;
                    node->height = ph;
                    node->mask = node->png->translucent ? mskHasAlpha : mskNone;
                    node->scr = scr;
                    node->count = 1;
                    AddTail((struct List *)&dt_list, (struct Node *)node);
                    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
                    return node;
                }
                if ((node->o = LoadDTPicture(filename, scr, TRUE, TRUE)))
                {
                    struct BitMapHeader *bmhd = NULL;
                    GetDTAttrs(node->o, PDTA_BitMapHeader, (IPTR) & bmhd,
                        TAG_DONE);
                    D(bug("[Zune:DTC] %s: picture @ 0x%p\n", __func__, node->o));

                    if (bmhd)
                    {
                        node->width = bmhd->bmh_Width;
                        node->height = bmhd->bmh_Height;
                        node->mask = bmhd->bmh_Masking;
                        D(bug("[Zune:DTC] %s: picture @ 0x%p = %ldx%ld\n", __func__, node->o,
                                node->width, node->height));
                    }
                    node->scr = scr;
                    node->count = 1;
                    AddTail((struct List *)&dt_list, (struct Node *)node);
                    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
                    return node;
                }
            }
            FreeVec(node->filename);
        }
        FreeVec(node);
    }
    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
    return NULL;
}

void dt_dispose_picture(struct dt_node *node)
{
    ObtainSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
    if (node && node->count)
    {
        node->count--;
        if (!node->count)
        {
            Remove((struct Node *)node);
            if (node->bfi != NULL)
            {
                if (node->bfi->BitMap != NULL)
                {
                    WaitBlit();
                    FreeBitMap(node->bfi->BitMap);
                }
                FreeVec(node->bfi);
            }
            if (node->mode == MODE_PROP)
                FreePropConfig(node);
            else if (node->png)
                png_free(node->png);
            else
                DisposeDTObject(node->o);
            FreeVec(node->filename);
            FreeVec(node);
        }
    }
    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
}
#endif /* DTC_PICTURES */

#if DTC_LIBRARY
int dt_width(struct dt_node *node)
{
    if (node)
        return node->width;
    else
        return 0;
}

int dt_height(struct dt_node *node)
{
    if (node)
        return node->height;
    else
        return 0;
}
#endif /* DTC_LIBRARY */

#if DTC_PICTURES
void dt_put_on_rastport(struct dt_node *node, struct RastPort *rp, int x,
    int y)
{
    struct BitMap *bitmap = NULL;
    struct pdtBlitPixelArray pa;
    ULONG *img;
    Object *o;
    BOOL doAlpha = TRUE;

    o = node->o;
    if (NULL == o && NULL == node->png)
        return;

#ifdef __mc68000
    /* WritePixelArrayAlpha is insanely expensive on slow
     * m68k machines in planar graphics modes
     */
    doAlpha = GetBitMapAttr(rp->BitMap, BMA_DEPTH) > 8;
#endif

    if (doAlpha && node->mask == mskHasAlpha && node->png)
        WritePixelArrayAlpha(node->png->argb, 0, 0, dt_width(node) * 4, rp, x, y,
            dt_width(node), dt_height(node), 0xffffffff);
    else if (doAlpha && node->mask == mskHasAlpha)
    {
        img =
            (ULONG *) AllocVec(dt_width(node) * dt_height(node) * 4,
            MEMF_ANY);
        if (img)
        {
            pa.MethodID = PDTM_READPIXELARRAY;
            pa.pbpa_PixelData = (UBYTE *) img;
            pa.pbpa_PixelFormat = PBPAFMT_ARGB;
            pa.pbpa_PixelArrayMod = dt_width(node) * 4;
            pa.pbpa_Left = 0;
            pa.pbpa_Top = 0;
            pa.pbpa_Width = dt_width(node);
            pa.pbpa_Height = dt_height(node);
            DoMethodA(o, (Msg) & pa);
            WritePixelArrayAlpha(img, 0, 0, dt_width(node) * 4, rp, x, y,
                dt_width(node), dt_height(node), 0xffffffff);
            FreeVec((APTR) img);
        }
    }
    else
    {
        APTR mask;

        bitmap = dt_node_bitmap(node, &mask, rp, x, y);
        if (bitmap)
        {
            if (mask)
            {
#ifndef __AROS__
                MyBltMaskBitMapRastPort(bitmap, 0, 0, rp, x, y,
                    dt_width(node), dt_height(node), 0xe0, (PLANEPTR) mask);
#else
                BltMaskBitMapRastPort(bitmap, 0, 0, rp, x, y,
                    dt_width(node), dt_height(node), 0xe0, (PLANEPTR) mask);
#endif
            }
            else
                BltBitMapRastPort(bitmap, 0, 0, rp, x, y,
                    dt_width(node), dt_height(node), 0xc0);
        }
    }
}

void dt_put_mim_on_rastport(struct dt_node *node, struct RastPort *rp,
    int x, int y, int state)
{
    struct BitMap *bitmap = NULL;
    struct pdtBlitPixelArray pa;
    ULONG *img;

    Object *o;

    o = node->o;
    if (NULL == o && NULL == node->png)
        return;
    int width = dt_width(node) >> 1;
    BOOL doAlpha = TRUE;

#ifdef __mc68000
    /* As in dt_put_on_rastport: on a planar screen WritePixelArrayAlpha
     * draws nothing (not a CyberGraphX bitmap), so every redraw read the
     * whole picture for no result and the brush stayed invisible; the
     * bitmap and mask below draw it. */
    doAlpha = GetBitMapAttr(rp->BitMap, BMA_DEPTH) > 8;
#endif
    if (doAlpha && node->mask == mskHasAlpha && node->png)
        WritePixelArrayAlpha(node->png->argb, state * width, 0, dt_width(node) * 4,
            rp, x, y, width, dt_height(node), 0xffffffff);
    else if (doAlpha && node->mask == mskHasAlpha)
    {
        img =
            (ULONG *) AllocVec(width * dt_height(node) * 4, MEMF_ANY);
        if (img)
        {

            int height = dt_height(node);
            pa.MethodID = PDTM_READPIXELARRAY;
            pa.pbpa_PixelData = (UBYTE *) img;
            pa.pbpa_PixelFormat = PBPAFMT_ARGB;
            pa.pbpa_PixelArrayMod = width * 4;
            pa.pbpa_Left = state * width;
            pa.pbpa_Top = 0;
            pa.pbpa_Width = width;
            pa.pbpa_Height = height;
            DoMethodA(o, (Msg) & pa);
            WritePixelArrayAlpha(img, 0, 0, width * 4, rp, x, y, width,
                height, 0xffffffff);
            FreeVec((APTR) img);
        }
    }
    else
    {
        APTR mask;

        /* the sample point lies in the first state, so x + bgx is in the box for either */
        bitmap = dt_node_bitmap(node, &mask, rp, x, y);
        if (bitmap)
        {
            if (mask)
            {
#ifndef __AROS__
                MyBltMaskBitMapRastPort(bitmap, width * state, 0, rp, x, y,
                    width, dt_height(node), 0xe0, (PLANEPTR) mask);
#else
                BltMaskBitMapRastPort(bitmap, width * state, 0, rp, x, y,
                    width, dt_height(node), 0xe0, (PLANEPTR) mask);
#endif
            }
            else
                BltBitMapRastPort(bitmap, width * state, 0, rp, x, y,
                    width, dt_height(node), 0xc0);

        }

    }
}

static void CopyTiledBitMap(struct BitMap *Src, WORD SrcOffsetX,
    WORD SrcOffsetY, WORD SrcSizeX, WORD SrcSizeY, struct BitMap *Dst,
    struct Rectangle *DstBounds)
{
    WORD FirstSizeX;  // the width of the rectangle to blit as the first column
    WORD FirstSizeY;  // the height of the rectangle to blit as the first row
    WORD SecondMinX;  // the left edge of the second column
    WORD SecondMinY;  // the top edge of the second column
    WORD SecondSizeX; // the width of the second column
    WORD SecondSizeY; // the height of the second column
    WORD Pos;         // used as starting position in the "exponential" blit
    WORD Size;        // used as bitmap size in the "exponential" blit

    // the width of the first tile, this is either the rest of the tile right
    // to SrcOffsetX or the width of the dest rect, if the rect is narrow
    FirstSizeX = MIN(SrcSizeX - SrcOffsetX, RECTSIZEX(DstBounds));

    // the start for the second tile (if used)
    SecondMinX = DstBounds->MinX + FirstSizeX;

    // the width of the second tile (we want the whole tile to be SrcSizeX
    // pixels wide, if we use SrcSizeX-SrcOffsetX pixels for the left part
    // we'll use SrcOffsetX for the right part)
    SecondSizeX = MIN(SrcOffsetX, DstBounds->MaxX - SecondMinX + 1);

    // the same values are calculated for y direction
    FirstSizeY = MIN(SrcSizeY - SrcOffsetY, RECTSIZEY(DstBounds));
    SecondMinY = DstBounds->MinY + FirstSizeY;
    SecondSizeY = MIN(SrcOffsetY, DstBounds->MaxY - SecondMinY + 1);

    // blit the first piece of the tile
    BltBitMap(Src, SrcOffsetX, SrcOffsetY, Dst, DstBounds->MinX,
        DstBounds->MinY, FirstSizeX, FirstSizeY, 0xC0, -1, NULL);

    // if SrcOffset was 0 or the dest rect was to narrow, we won't need a
    // second column
    if (SecondSizeX > 0)
        BltBitMap(Src, 0, SrcOffsetY, Dst, SecondMinX, DstBounds->MinY,
            SecondSizeX, FirstSizeY, 0xC0, -1, NULL);

    // is a second row necessary?
    if (SecondSizeY > 0)
    {
        BltBitMap(Src, SrcOffsetX, 0, Dst, DstBounds->MinX, SecondMinY,
            FirstSizeX, SecondSizeY, 0xC0, -1, NULL);
        if (SecondSizeX > 0)
            BltBitMap(Src, 0, 0, Dst, SecondMinX, SecondMinY, SecondSizeX,
                SecondSizeY, 0xC0, -1, NULL);
    }

    // this loop generates the first row of the tiles
    for (Pos = DstBounds->MinX + SrcSizeX, Size =
        MIN(SrcSizeX, DstBounds->MaxX - Pos + 1); Pos <= DstBounds->MaxX;)
    {
        BltBitMap(Dst, DstBounds->MinX, DstBounds->MinY, Dst, Pos,
            DstBounds->MinY, Size, MIN(SrcSizeY, RECTSIZEY(DstBounds)),
            0xC0, -1, NULL);
        Pos += Size;
        Size = MIN(Size << 1, DstBounds->MaxX - Pos + 1);
    }

    // this loop blit the first row down several times to fill the whole
    // dest rect
    for (Pos = DstBounds->MinY + SrcSizeY, Size =
        MIN(SrcSizeY, DstBounds->MaxY - Pos + 1); Pos <= DstBounds->MaxY;)
    {
        BltBitMap(Dst, DstBounds->MinX, DstBounds->MinY, Dst,
            DstBounds->MinX, Pos, RECTSIZEX(DstBounds), Size, 0xC0, -1,
            NULL);
        Pos += Size;
        Size = MIN(Size << 1, DstBounds->MaxY - Pos + 1);
    }
}

AROS_UFH3S(void, WindowPatternBackFillFunc,
    AROS_UFHA(struct Hook *, Hook, A0),
    AROS_UFHA(struct RastPort *, RP, A2),
    AROS_UFHA(struct BackFillMsg *, BFM, A1))
{
    AROS_USERFUNC_INIT

    WORD OffsetX;    // the offset within the tile in x direction
    WORD OffsetY;    // the offset within the tile in y direction

    // get the data for our backfillhook
    struct BackFillInfo *BFI = (struct BackFillInfo *)Hook;

#ifdef __SASC
    putreg(12, (long)Hook->h_Data);
#endif

    // The first tile normally isn't totally visible => calculate the offset
    // (offset 0 would mean that the left edge of the damage rectangle
    // coincides with the left edge of a tile). BFM->OffsetX/Y is the
    // position of the rectangle in layer coordinates; BFM->Bounds is where
    // to paint it in RP->BitMap and, for a backed up (hidden) ClipRect, is
    // relative to that ClipRect's own bitmap, so it must not be used here.
    OffsetX = BFM->OffsetX - BFI->Options.OffsetX;
//      if (BFI->Options.CenterX) // horizontal centering?
//              OffsetX -= (BFI->Screen->Width-BFI->Width)/2;

    // The same values are calculated for y direction
    OffsetY = BFM->OffsetY - BFI->Options.OffsetY;

/*
        if (BFI->Options.OffsetTitleY) // shift the tiles down?
                OffsetY -= BFI->Screen->BarHeight+1;
*/

//    if (BFI->Options.CenterY) // horizontal centering?
//        OffsetY -= (BFI->Screen->Height - BFI->Height)/2;

    CopyTiledBitMap(BFI->BitMap, MOD(OffsetX + BFI->OffsetX, BFI->Width),
        MOD(OffsetY + BFI->OffsetY, BFI->Height), BFI->CopyWidth,
        BFI->CopyHeight, RP->BitMap, &BFM->Bounds);

    AROS_USERFUNC_EXIT
}

static void CalculateCopySizes(struct BackFillInfo *BFI)
{
    BFI->CopyWidth =
        (BFI->Width >
        BFI->Options.MaxCopyWidth) ? BFI->Width : BFI->Options.
        MaxCopyWidth - BFI->Options.MaxCopyWidth % BFI->Width;
    BFI->CopyHeight =
        (BFI->Height >
        BFI->Options.MaxCopyHeight) ? BFI->Height : BFI->Options.
        MaxCopyHeight - BFI->Options.MaxCopyHeight % BFI->Height;
}

/*
**********************************************************/
void dt_put_on_rastport_tiled(struct dt_node *node, struct RastPort *rp,
    int x1, int y1, int x2, int y2, int xoffset, int yoffset)
{
    struct Screen *scr = node->scr;
    struct BitMap *bitmap = NULL;
    Object *o;

    APTR mask;

    o = node->o;
    if ((!o && !node->png) || dt_width(node) <= 0 || dt_height(node) <= 0
        || x2 < x1 || y2 < y1)
        return;

    bitmap = dt_node_bitmap(node, &mask, NULL, 0, 0);
    if (NULL == bitmap)
        return;

    ObtainSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);

    if (!node->bfi)
    {
        struct BackFillInfo *bfi =
            (struct BackFillInfo *)AllocVec(sizeof(struct BackFillInfo),
            MEMF_CLEAR);
        if (bfi)
        {
            LONG depth = GetBitMapAttr(bitmap, BMA_DEPTH);
            bfi->Hook.h_Entry = (HOOKFUNC) WindowPatternBackFillFunc;
#ifdef __SASC
            bfi->Hook.h_Data = (APTR) getreg(12);       /* register A4 */
#endif

            bfi->Options.MaxCopyWidth = 256;
            bfi->Options.MaxCopyHeight = 256;
//          bfi->Options.CenterX = FALSE; /* center the tiles horizontally? */
//          bfi->Options.CenterY = FALSE; /* center the tiles vertically? */
            bfi->Options.OffsetX = 0;   /* offset to add */
            bfi->Options.OffsetY = 0;   /* offset to add */

            /* add the screen titlebar height to the vertical offset? */
            bfi->Options.OffsetTitleY = TRUE;
            bfi->Width = dt_width(node);
            bfi->Height = dt_height(node);

            CalculateCopySizes(bfi);

            if ((bfi->BitMap =
                    AllocBitMap(bfi->CopyWidth, bfi->CopyHeight, depth,
                        BMF_INTERLEAVED | BMF_MINPLANES,
                        scr->RastPort.BitMap)))
            {
                struct Rectangle CopyBounds;
                CopyBounds.MinX = 0;
                CopyBounds.MinY = 0;
                CopyBounds.MaxX = bfi->CopyWidth - 1;
                CopyBounds.MaxY = bfi->CopyHeight - 1;

                CopyTiledBitMap(bitmap, 0, 0, bfi->Width, bfi->Height,
                    bfi->BitMap, &CopyBounds);
            }
            else
            {
                FreeVec(bfi);
                bfi = NULL;
            }
        }
        node->bfi = bfi;
    }

    if (node->bfi)
    {
        struct BackFillInfo *bfi = node->bfi;
        struct Rectangle rect;

        rect.MinX = x1;
        rect.MinY = y1;
        rect.MaxX = x2;
        rect.MaxY = y2;

        /* xoffset/yoffset are in layer coordinates, like the hook's offsets */
        bfi->OffsetX = xoffset;
        bfi->OffsetY = yoffset;

        DoHookClipRects((struct Hook *)bfi, rp, &rect);
    }
    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
}
#endif /* DTC_PICTURES */
