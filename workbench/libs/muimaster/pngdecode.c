/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.

*/

/* OpenMUI reads PNG pictures itself: the png.datatype on a 3.x system may
 * drop the alpha channel (44.6 gives no mask and alpha 0), and theme images
 * then draw their transparent pixels black. Non-interlaced PNG of every
 * colour type and bit depth; an interlaced one, or any other file, still
 * goes through datatypes. The inflate is the one Pixmap.mui uses.
 *
 * The PNG module (modules.h, classes/zpng.c): datatypescache.c calls it
 * only for a PNG file. */
#include <string.h>

#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>

#include "support.h"
#include "muimaster_intern.h"
#include "datatypescache.h"
#include "pngdecode.h"
#include "classes/zinflate.c"
#include "pngremap.c"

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
    APTR oldwin = me->pr_Task.tc_Node.ln_Type == NT_PROCESS ? me->pr_WindowPtr : NULL;
    UBYTE *buf = NULL, *p, *end, *raw = NULL, *row, *prev;
    ULONG *out = NULL, *o, *pal = NULL, w = 0, h = 0, idat = 0, len, rb, x, y, i;
    UWORD key[3] = { 0, 0, 0 };
    UBYTE d = 0, ct = 0, ch, bpp, trns = 0, ok = 0;
    LONG size;
    BPTR fh;

    /* only a process has pr_WindowPtr: a task opening the file just
     * may see a requester */
    if (me->pr_Task.tc_Node.ln_Type == NT_PROCESS) me->pr_WindowPtr = (APTR)-1;
    fh = Open(name, MODE_OLDFILE);
    if (me->pr_Task.tc_Node.ln_Type == NT_PROCESS) me->pr_WindowPtr = oldwin;
    if (!fh) return NULL;
    if (Seek(fh, 0, OFFSET_END) >= 0 && (size = Seek(fh, 0, OFFSET_BEGINNING)) > 8 + 25
        && (buf = AllocVec(size, MEMF_ANY)) && Read(fh, buf, size) == size
        && !memcmp(buf, sig, 8))
        ok = 1;
    Close(fh);
    if (!ok) goto done;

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
            /* 1 KB off the caller's stack (MUI runs on small task stacks) */
            if (!pal && !(pal = AllocVec(256 * sizeof(ULONG), MEMF_ANY))) goto done;
            for (i = 0; i < 256; i++) pal[i] = 0xff000000;
            for (i = 0; i < len / 3 && i < 256; i++)
                pal[i] = 0xff000000 | ((ULONG)c[i * 3] << 16) | (c[i * 3 + 1] << 8) | c[i * 3 + 2];
        }
        else if (type == 0x74524e53)                                /* tRNS */
        {
            if (ct == 3)
                for (i = 0; pal && i < len && i < 256; i++)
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
        || (d != 8 && d != 16 && ((ct != 0 && ct != 3) || !d || d > 8 || (d & (d - 1))))
        || (ct == 3 && (d == 16 || !pal)))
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
    FreeVec(pal);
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
    if (!scr) return;

    depth = GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH);
    InitRastPort(&trp);
    if (depth > 8)
    {
        if (ZuneOpenCyberGfx() && (pic->bm = AllocBitMap(w, h, depth, BMF_MINPLANES, scr->RastPort.BitMap)))
        {
            trp.BitMap = pic->bm;
            WritePixelArray(argb, 0, 0, w * 4, &trp, 0, 0, w, h, RECTFMT_ARGB);
            /* only a translucent picture is drawn from argb again
             * (WritePixelArrayAlpha) */
            if (!pic->translucent)
            {
                FreeVec(pic->argb);
                pic->argb = NULL;
            }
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
            /* an opaque picture never blends, so never remaps again
             * (bgx stays -1): its pixels are not needed */
            if (!pic->translucent)
            {
                FreeVec(pic->argb);
                pic->argb = NULL;
                pic->src = NULL;
            }
        }
    }
}

/* the copy of a planar picture for drawing at x, y of rp: soft pixels
 * blended onto the pen under them, outside and inside a frame ring. Up to
 * two ReadPixel a draw pick a copy made at MUIM_Show (dt_show_png); a
 * draw never remaps, a pen without a copy gets the last one made. Only the
 * top left lw x lh of the picture lands at x, y (a cut frame): a sample
 * beyond it reads the picture's own other parts, so the copy last used
 * stays. */
static struct BitMap *png_bitmap_for(struct png_pic *pic, struct RastPort *rp,
    LONG x, LONG y, LONG lw, LONG lh)
{
    LONG pen, inpen = 0;
    UWORD i;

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
    return pic->bm;
}

/* a planar picture's copy blended onto pen, the background it is drawn
 * on, inside a ring of opaque pixels too (a brush lies on one fill); made
 * at window setup so drawing never remaps. The picture is shared by every
 * program: one makes copies at a time (the pens it records), and a copy is
 * never freed while the picture lives (another program may be blitting
 * from it), so a pen past PNG_VARIANTS draws the last copy made. */
static struct SignalSemaphore png_lock;
static BOOL png_lock_ready;

static void png_prepare(struct png_pic *pic, LONG pen)
{
    struct BitMap *bm;
    UWORD i;

    if (!pic || !pic->cm || pic->bgx < 0 || !pic->nvar || !pic->src
        || pen < 0)
        return;
    Forbid();
    if (!png_lock_ready)
        InitSemaphore(&png_lock), png_lock_ready = TRUE;
    Permit();
    ObtainSemaphore(&png_lock);
    for (i = 0; i < pic->nvar; i++)
        if (pic->var[i].pen == (pen | pen << 8))
            break;
    if (i == pic->nvar && i < PNG_VARIANTS
        && (bm = png_planar_copy(pic, pen, pen)))
    {
        pic->var[i].pen = pen | pen << 8, pic->var[i].bm = bm;
        pic->nvar = i + 1;
    }
    ReleaseSemaphore(&png_lock);
}

/* GetImageFromFile's PNG: TRUE when name is a PNG this reader decodes,
 * *pni then the image or NULL (no memory); FALSE leaves it to datatypes */
static BOOL png_image(CONST_STRPTR name, struct Screen *scr, struct NewImage **pni)
{
    struct NewImage *ni = NULL;
    UWORD w, h;
    ULONG *png;

    /* a PNG is read here, so its alpha is kept whatever datatypes are
       installed; a planar screen gets its remapped copy from the same
       pixels, not from a second decode by png.datatype */
    if (!(png = png_decode(name, &w, &h)))
        return FALSE;
    if ((ni = NewImageContainer(w, h)))
    {
        CopyMem(png, ni->data, w * h * 4);
        if (scr != NULL
            && GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) < 15
            && (ni->png = AllocVec(sizeof(struct png_pic), MEMF_CLEAR)))
        {
            ni->png->argb = png;
            png = NULL;
            png_screen_copy(ni->png, w, h, scr, FALSE);
            ni->bitmap = ni->png->bm;
            ni->mask = ni->png->mask;
            /* never remapped again: drawn from this copy or ni->data */
            FreeVec(ni->png->argb);
            FreeVec(ni->png->cls);
            ni->png->argb = NULL, ni->png->src = NULL, ni->png->cls = NULL;
        }
    }
    FreeVec(png);
    *pni = ni;
    return TRUE;
}
