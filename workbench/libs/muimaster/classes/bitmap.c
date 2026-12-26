/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.
*/

#include <graphics/gfx.h>
#include <graphics/view.h>
#include <clib/alib_protos.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/cybergraphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "datatypescache.h"

#include <string.h>

/****** Bitmap.mui/MUIC_Bitmap ************
*
*   NAME
*       MUIC_Bitmap
*
*   SUPERCLASS
*       Area.mui
*
*   DESCRIPTION
*       Display a caller-owned bitmap at the upper-left content position,
*       cropping to the smallest of configured, bitmap and available content
*       dimensions. No scaling is performed. Width and Height default to zero
*       and are not inferred from the source bitmap. Source bitmap, MappingTable
*       and SourceColors pointers are borrowed; keep them valid through their
*       use and later setup cycles.
*       Setup calls Area then optionally remaps an indexed source using
*       MappingTable or SourceColors. Remapping requires a source depth at most
*       eight, positive configured dimensions and at least one of those tables.
*       MappingTable takes precedence. Setup returns TRUE after Area success
*       even if remapping allocations fail. Draw chooses the remapped bitmap
*       when present, otherwise the original source.
*
*   METHODS
*       AskMinMax adds one pixel to superclass minimum/default dimensions and
*       sets both maxima to MUI_MAXMAX; configured bitmap dimensions do not
*       determine these requirements. It returns TRUE. Draw calls Area and
*       returns TRUE even with no image or invalid dimensions. There is no local
*       drawing-flag test. If Alpha has ever been supplied, a zero Alpha draws
*       no image and any other value draws it opaquely, without blending.
*       Set stores supported attributes but requests no remapping, redraw or
*       relayout. Bitmap replacement is ignored while a remapped bitmap exists.
*       Cleanup waits for blits, frees the transparency raster and the
*       remapped bitmap, and releases cached pens through the live screen
*       ColorMap. Dispose performs the same release for anything still held and
*       also frees the remap table. Follow the normal setup/cleanup lifecycle.
*
*   BUGS
*       MappingTable and SourceColors lengths are not validated against the
*       source pixel indices.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_Alpha ************
*
*   NAME
*       MUIA_Bitmap_Alpha
*
*   FUNCTION
*       Store the requested alpha value and select the alpha drawing path.
*
*   INPUTS
*       Initialize, set and get, ULONG. Stored default 0xffffffff; alpha mode
*       starts disabled.
*
*   NOTES
*       Supplying this tag, even with the default value, permanently enables the
*       local alpha flag. In alpha mode a zero value suppresses the image blit
*       and any other value draws the image opaquely; no blending is performed.
*       No tag disables that flag. Get returns the stored value, not
*       whether alpha mode is enabled. Set requests no redraw; background/frame
*       drawing remains inherited.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_Bitmap ************
*
*   NAME
*       MUIA_Bitmap_Bitmap
*
*   FUNCTION
*       Supply or retrieve the source bitmap.
*
*   INPUTS
*       Initialize, set and get, struct BitMap pointer. Default NULL.
*
*   NOTES
*       The pointer is borrowed and is never freed by Bitmap. Remapping and
*       drawing crop Width/Height to the bitmap dimensions. A setter is ignored
*       while remapped storage exists, although its tag is still forwarded to
*       Area. No remap or redraw is requested. Get returns the source pointer,
*       not the remapped image; NULL means no source image.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_Width ************
*
*   NAME
*       MUIA_Bitmap_Width
*
*   FUNCTION
*       Set or retrieve the configured image width.
*
*   INPUTS
*       Initialize, set and get, LONG. Default zero.
*
*   NOTES
*       Use a positive dimension. Draw crops to the drawn bitmap and the
*       available content dimension and skips the blit if either resulting
*       dimension is nonpositive. Dimensions do not set minimum/default object
*       size, which remains one content pixel. Set does not resize existing
*       remapped storage, remap, redraw or relayout; Draw then crops to the
*       existing remapped bitmap.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_Height ************
*
*   NAME
*       MUIA_Bitmap_Height
*
*   FUNCTION
*       Set or retrieve the configured image height.
*
*   INPUTS
*       Initialize, set and get, LONG. Default zero.
*
*   NOTES
*       Use a positive dimension. Draw crops to the drawn bitmap and the
*       available content dimension and skips the blit if either resulting
*       dimension is nonpositive. Dimensions do not set minimum/default object
*       size, which remains one content pixel. Set does not resize existing
*       remapped storage, remap, redraw or relayout; Draw then crops to the
*       existing remapped bitmap.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_MappingTable ************
*
*   NAME
*       MUIA_Bitmap_MappingTable
*
*   FUNCTION
*       Provide a source-index to destination-pen mapping.
*
*   INPUTS
*       Initialize, set and get, UBYTE pointer. Default NULL.
*
*   NOTES
*       The table is borrowed; provide a readable entry for every source pixel
*       index and keep it live during remapping. A 256-entry table covers all
*       byte indices. This table takes precedence over SourceColors and bypasses
*       pen acquisition. The caller manages destination pens and their lifetime.
*       Get returns the same borrowed pointer. Set does not rebuild existing
*       remapped data.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_SourceColors ************
*
*   NAME
*       MUIA_Bitmap_SourceColors
*
*   FUNCTION
*       Provide RGB components for indexed-source remapping.
*
*   INPUTS
*       Initialize, set and get, ULONG pointer. Default NULL.
*
*   NOTES
*       The borrowed table contains three ULONG components per source index, in
*       red/green/blue order, in the representation expected by ObtainBestPenA.
*       Provide all referenced entries; the class checks no length. MappingTable
*       takes precedence. Setup may obtain screen pens and cache them for
*       Cleanup; when no pen can be obtained, the closest existing color is
*       used without a pen allocation. Get returns the borrowed pointer. Set
*       does not remap or redraw.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_Precision ************
*
*   NAME
*       MUIA_Bitmap_Precision
*
*   FUNCTION
*       Select pen matching precision for SourceColors remapping.
*
*   INPUTS
*       Initialize, set and get, LONG. Default PRECISION_GUI.
*
*   NOTES
*       Passed as OBP_Precision to ObtainBestPenA, together with OBP_FailIfBad
*       FALSE. Not used by the explicit MappingTable path. No value validation
*       or live remapping occurs; Set only changes stored state for later use.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_RemappedBitmap ************
*
*   NAME
*       MUIA_Bitmap_RemappedBitmap
*
*   FUNCTION
*       Retrieve the internally allocated remapped bitmap.
*
*   INPUTS
*       Get only, struct BitMap pointer. Default NULL.
*
*   NOTES
*       Returns class-owned storage without transferring ownership. It can be
*       NULL because remapping was unnecessary, unsupported or failed; Setup
*       success does not distinguish these outcomes. Do not free it or retain it
*       after Cleanup/disposal. The getter does not fall back to the original
*       source bitmap.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_Transparent ************
*
*   NAME
*       MUIA_Bitmap_Transparent
*
*   FUNCTION
*       Choose the source palette index excluded by a generated mask.
*
*   INPUTS
*       Initialize, set and get, LONG. Default -1 disables mask generation.
*
*   NOTES
*       A value other than -1 requests a mask during indexed remapping. Matching
*       is against original byte indices before remapping. Without a remapping
*       pass, no mask is generated and this value alone does not make pixels
*       transparent. Set does not regenerate or remove an existing mask. If mask
*       allocation fails, the image is drawn without a mask. This is
*       palette-index transparency, not the Alpha path.
*
*/
/****** Bitmap.mui/MUIA_Bitmap_UseFriend ************
*
*   NAME
*       MUIA_Bitmap_UseFriend
*
*   FUNCTION
*       Request the screen bitmap as friend when allocating remapped storage.
*
*   INPUTS
*       Initialize only, BOOL. Default FALSE. No local setter or getter.
*
*   NOTES
*       TRUE passes the screen bitmap to AllocBitMap and adds BMF_MINPLANES. The
*       requested depth is capped at eight; the friend affects actual allocation
*       behavior. This affects only remapping allocation and acquires no
*       ownership of the screen bitmap.
*
*/

extern struct Library *MUIMasterBase;

struct MUI_BitmapData
{
    struct BitMap *bm, *remapped_bm;
    ULONG *sourcecolors;
    LONG width, height, precision, transparent;
    UBYTE *mappingtable;
    PLANEPTR mask;
    WORD *remaptable;
    BYTE usefriend;
    ULONG alpha;
    BOOL use_alpha;
};

/* Release only resources owned by the remap, before Area drops its screen. */
static void release_remap(struct MUI_BitmapData *data, Object *obj)
{
    WORD i;

    if (data->mask || data->remapped_bm)
        WaitBlit();
    if (data->mask)
    {
        FreeRaster(data->mask,
            GetBitMapAttr(data->remapped_bm, BMA_WIDTH),
            GetBitMapAttr(data->remapped_bm, BMA_HEIGHT));
        data->mask = NULL;
    }
    if (data->remapped_bm)
    {
        FreeBitMap(data->remapped_bm);
        data->remapped_bm = NULL;
    }
    if (data->remaptable)
        for (i = 0; i < 256; i++)
        {
            if (data->remaptable[i] & 0x100)
                ReleasePen(_screen(obj)->ViewPort.ColorMap,
                    data->remaptable[i] & 0xff);
            data->remaptable[i] = 0;
        }
}

/*
 * Optionally allocate and populate indexed remapped bitmap from borrowed
 * source/tables. Own destination, optional mask and cached pens until
 * Cleanup; keep remap table until Dispose. Crops dimensions to the source
 * bitmap; requires live screen and tables covering the source indices.
 * Returns no status; allocation failures skip remapping or the mask, and pen
 * failures fall back to FindColor. Frees temporary line and raster
 * resources on completed paths.
 */
/* Are its planes to be read and written directly? A program's own bitmap
 * (InitBitMap) may not have the flag, but without a graphics card there
 * is no other kind. */
static BOOL bitmap_planar(struct BitMap *bm)
{
    return bm->Depth <= 8
        && (!CyberGfxBase || (GetBitMapAttr(bm, BMA_FLAGS) & BMF_STANDARD));
}

/* Row y's first width pixels (rounded up to 8) as pen numbers in line (on
 * a longword), four pixels, a byte each, to the longword. The 68000 has no
 * long multiplication; the shifts and the table need none. */
static __attribute__((noinline)) void planes_read(struct BitMap *bm, LONG y,
    LONG width, UBYTE *line)
{
    static const ULONG spread[16] =
    {
        0x00000000, 0x00000001, 0x00000100, 0x00000101,
        0x00010000, 0x00010001, 0x00010100, 0x00010101,
        0x01000000, 0x01000001, 0x01000100, 0x01000101,
        0x01010000, 0x01010001, 0x01010100, 0x01010101
    };
    LONG at = y * bm->BytesPerRow;
    WORD n = (width + 7) >> 3, i, p;

    memset(line, 0, n << 3);
    /* the highest plane first, what is there doubled for each */
    for (p = bm->Depth; p--; )
    {
        const UBYTE *src = bm->Planes[p];
        ULONG *d = (ULONG *)line;
        UBYTE all = src ? 0xff : 0;     /* graphics' NULL and -1 planes */

        src = src && src != (const UBYTE *)-1 ? src + at : NULL;
        for (i = n; i--; d += 2)
        {
            UBYTE b = src ? *src++ : all;
            ULONG v = d[0];

            d[0] = v + v + spread[b >> 4];
            v = d[1];
            d[1] = v + v + spread[b & 15];
        }
    }
}

/* The other way: line's pen numbers to row y; line is spent */
static __attribute__((noinline)) void planes_write(struct BitMap *bm, LONG y,
    LONG width, UBYTE *line)
{
    LONG at = y * bm->BytesPerRow;
    WORD n = (width + 7) >> 3, i, p;

    for (p = 0; p < bm->Depth; p++)
    {
        UBYTE *dest = bm->Planes[p] + at;
        ULONG *l = (ULONG *)line;

        for (i = n; i--; )
        {
            ULONG a = l[0], b = l[1], t;

            t = a & 0x01010101;
            t |= t >> 7;
            t |= t >> 14;
            *l++ = a >> 1;
            a = t << 4;
            t = b & 0x01010101;
            t |= t >> 7;
            t |= t >> 14;
            *l++ = b >> 1;
            *dest++ = (a & 0xf0) | (t & 15);
        }
    }
}

/* The pen for colour pixel of the source, obtained the first time it is
 * seen: with 0x100 (to be released) or 0x200 (none free, the nearest) */
static __attribute__((noinline)) WORD remap_pen(Object *obj,
    struct MUI_BitmapData *data, LONG pixel)
{
    const ULONG *rgb = &data->sourcecolors[pixel * 3];
    struct TagItem tags[3];
    WORD remappixel;
    LONG pen;

    tags[0].ti_Tag = OBP_Precision;
    tags[0].ti_Data = data->precision;
    tags[1].ti_Tag = OBP_FailIfBad;
    tags[1].ti_Data = FALSE;
    tags[2].ti_Tag = 0;

    pen = ObtainBestPenA(_screen(obj)->ViewPort.ColorMap, rgb[0], rgb[1],
        rgb[2], tags);
    if (pen < 0)
    {
        pen = FindColor(_screen(obj)->ViewPort.ColorMap, rgb[0], rgb[1],
            rgb[2], -1);
        remappixel = (pen < 0 ? 0 : pen) | 0x200;
    }
    else
        remappixel = pen | 0x100;
    data->remaptable[pixel] = remappixel;
    return remappixel;
}

static void remap_bitmap(struct IClass *cl, Object *obj)
{
    struct MUI_BitmapData *data = INST_DATA(cl, obj);
    struct BitMap *friendbm = NULL;
    struct RastPort temprp, bmrp, *scrrp;
    UBYTE *linebuffer;
    ULONG *cgfxcoltab = NULL;
    LONG bmflags = 0;
    LONG bmdepth, bmwidth, bmheight, x, y;
    LONG width, height;
    BOOL planar_in, planar_out;

    if (!data->mappingtable && !data->sourcecolors)
        return;
    if (!data->bm || (data->width < 1) || (data->height < 1))
        return;

    /* Don't remap if bitmap is hicolor/truecolor */
    if (GetBitMapAttr(data->bm, BMA_DEPTH) > 8)
        return;

    width = MIN(data->width, GetBitMapAttr(data->bm, BMA_WIDTH));
    height = MIN(data->height, GetBitMapAttr(data->bm, BMA_HEIGHT));
    if (width < 1 || height < 1) return;

    if (!data->mappingtable && !data->remaptable)
    {
        data->remaptable =
            AllocVec(256 * sizeof(WORD), MEMF_PUBLIC | MEMF_CLEAR);
        if (!data->remaptable)
            return;
    }

    scrrp = &_screen(obj)->RastPort;

    if (data->usefriend)
    {
        friendbm = scrrp->BitMap;
        bmflags |= BMF_MINPLANES;
    }

    linebuffer = AllocVec(width + 16, MEMF_PUBLIC);
    if (!linebuffer)
        return;

    bmdepth = GetBitMapAttr(scrrp->BitMap, BMA_DEPTH);
    if (bmdepth > 8)
        bmdepth = 8;

    data->remapped_bm =
        AllocBitMap(width, height, bmdepth, bmflags, friendbm);

    if (!data->remapped_bm)
    {
        FreeVec(linebuffer);
        return;
    }

    bmwidth = GetBitMapAttr(data->remapped_bm, BMA_WIDTH);
    bmheight = GetBitMapAttr(data->remapped_bm, BMA_HEIGHT);

    if (data->transparent != -1)
    {
        data->mask = AllocRaster(bmwidth, bmheight);
        if (data->mask)
            memset(data->mask, 0xff, RASSIZE(bmwidth, bmheight));
    }

    if (CyberGfxBase &&
        !data->mappingtable &&
        (GetBitMapAttr(data->remapped_bm, BMA_DEPTH) >= 15))
    {
        /* one entry per colour of the source (its pixels index nothing
         * beyond that, and SourceColors has no more): not the screen's */
        LONG srccols = 1L << GetBitMapAttr(data->bm, BMA_DEPTH);

        cgfxcoltab = AllocVec(srccols * sizeof(ULONG), MEMF_ANY);

        if (cgfxcoltab)
        {
            for (y = 0; y < srccols; y++)
            {
                ULONG red = data->sourcecolors[y * 3] & 0xFF000000;
                ULONG green = data->sourcecolors[y * 3 + 1] & 0xFF000000;
                ULONG blue = data->sourcecolors[y * 3 + 2] & 0xFF000000;

                cgfxcoltab[y] = (red >> 8) | (green >> 16) | (blue >> 24);
            }
        }

    }

    /* Bitmaps in plain planes are read and written here: graphics'
     * pixel line calls take 6 ms a row of 316 pixels on a 68020 */
    planar_in = bitmap_planar(data->bm);
    planar_out = !cgfxcoltab && bitmap_planar(data->remapped_bm);

    /* Read/WritePixelLine8's temporary rastport is "a copy of rp": one
     * row with a plane for each of rp's (graphics autodoc). With one
     * plane, OS 3.1 read a 5-plane logo as pen 0 and 1 only (AmIRC's
     * and AmTelnet's logos stayed empty: tests/lean/probe/bmlogo.c). */
    InitRastPort(&temprp);
    temprp.BitMap = AllocBitMap(width, 1,
        MAX(bmdepth, (LONG)GetBitMapAttr(data->bm, BMA_DEPTH)), 0, NULL);

    InitRastPort(&bmrp);

    for (y = 0; y < height; y++)
    {
        /* Read a line from source bitmap */

        bmrp.BitMap = data->bm;
        if (planar_in)
            planes_read(data->bm, y, width, linebuffer);
        else if (temprp.BitMap)
        {
            ReadPixelLine8(&bmrp, 0, y, width, linebuffer, &temprp);
        }
        else
        {
            for (x = 0; x < width; x++)
            {
                linebuffer[x] = ReadPixel(&bmrp, x, y);
            }
        }

        /* The mask, 1 where a pixel is seen: 8 pixels at a time */
        if (data->mask)
        {
            UBYTE *mask = data->mask + y * bmwidth / 8;
            const UBYTE *l = linebuffer;
            UBYTE trans = data->transparent;

            for (x = width >> 3; x--; l += 8)
            {
                UBYTE m = 0xff;

                if (l[0] == trans) m &= ~0x80;
                if (l[1] == trans) m &= ~0x40;
                if (l[2] == trans) m &= ~0x20;
                if (l[3] == trans) m &= ~0x10;
                if (l[4] == trans) m &= ~0x08;
                if (l[5] == trans) m &= ~0x04;
                if (l[6] == trans) m &= ~0x02;
                if (l[7] == trans) m &= ~0x01;
                *mask++ = m;
            }
            for (x = 0; x < (width & 7); x++)
                if (*l++ == trans)
                    *mask &= ~(0x80 >> x);
        }

        /* Remap the line */
        if (data->mappingtable)
        {
            const UBYTE *map = data->mappingtable;
            UBYTE *l = linebuffer;

            for (x = width; x--; l++)
                *l = map[*l];
        }
        else if (!cgfxcoltab)
        {
            const WORD *map = data->remaptable;
            UBYTE *l = linebuffer;
            WORD n;

            for (n = width; n--; l++)
            {
                WORD pen = map[*l];

                if (!pen)
                    pen = remap_pen(obj, data, *l);
                *l = pen;
            }
        }

        /* Write line into destination bitmap */

        bmrp.BitMap = data->remapped_bm;

        if (cgfxcoltab)
        {
            WriteLUTPixelArray(linebuffer,
                0,
                0,
                width,
                &bmrp, cgfxcoltab, 0, y, width, 1, CTABFMT_XRGB8);
        }
        else
        {
            bmrp.BitMap = data->remapped_bm;
            if (planar_out)
                planes_write(data->remapped_bm, y, width, linebuffer);
            else if (temprp.BitMap)
            {
                WritePixelLine8(&bmrp, 0, y, width, linebuffer,
                    &temprp);
            }
            else
            {
                for (x = 0; x < width; x++)
                {
                    SetAPen(&bmrp, linebuffer[x]);
                    WritePixel(&bmrp, x, y);
                }
            }

        }

    }

    if (temprp.BitMap)
    {
        WaitBlit();
        FreeBitMap(temprp.BitMap);
    }

    FreeVec(cgfxcoltab);
    FreeVec(linebuffer);
}

/**************************************************************************
 OM_NEW
**************************************************************************/
/*
 * Construct Area, initialize precision/transparency/alpha defaults and
 * store borrowed source pointers and dimensions. Return object or zero on
 * superclass failure. No remapping yet; Alpha tag presence enables alpha
 * mode, in which zero Alpha suppresses the image blit.
 */
IPTR Bitmap__OM_NEW(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct MUI_BitmapData *data;
    struct TagItem *tag, *tags;

    obj = (Object *) DoSuperMethodA(cl, obj, (Msg) msg);
    if (!obj)
        return FALSE;

    data = INST_DATA(cl, obj);

    data->precision = PRECISION_GUI;
    data->transparent = -1;
    data->alpha = 0xffffffff;
    data->use_alpha = FALSE;

    /* parse initial taglist */

    for (tags = msg->ops_AttrList; (tag = NextTagItem(&tags));)
    {
        switch (tag->ti_Tag)
        {
        case MUIA_Bitmap_Alpha:
            data->alpha = tag->ti_Data;
            data->use_alpha = TRUE;
            break;

        case MUIA_Bitmap_Bitmap:
            data->bm = (struct BitMap *)tag->ti_Data;
            break;

        case MUIA_Bitmap_Height:
            data->height = (LONG) tag->ti_Data;
            break;

        case MUIA_Bitmap_MappingTable:
            data->mappingtable = (UBYTE *) tag->ti_Data;
            break;

        case MUIA_Bitmap_Precision:
            data->precision = (LONG) tag->ti_Data;
            break;

        case MUIA_Bitmap_SourceColors:
            data->sourcecolors = (ULONG *) tag->ti_Data;
            break;

        case MUIA_Bitmap_Transparent:
            data->transparent = (LONG) tag->ti_Data;
            break;

        case MUIA_Bitmap_UseFriend:
            data->usefriend = (tag->ti_Data != 0);
            break;

        case MUIA_Bitmap_Width:
            data->width = (LONG) tag->ti_Data;
            break;

        }
    }

    return (IPTR) obj;
}

/**************************************************************************
 OM_DISPOSE
**************************************************************************/
/*
 * Release any remaining mask, remapped bitmap and obtained pens, then free
 * remap table and return Area result. Source bitmap and caller tables
 * remain borrowed.
 */
IPTR Bitmap__OM_DISPOSE(struct IClass *cl, Object *obj, Msg msg)
{
    struct MUI_BitmapData *data = INST_DATA(cl, obj);

    release_remap(data, obj);
    FreeVec(data->remaptable);
    data->remaptable = NULL;

    return DoSuperMethodA(cl, obj, msg);
}

/**************************************************************************
 OM_SET
**************************************************************************/
/*
 * Store supported values, except ignore source bitmap replacement while
 * remapped storage exists. Forward original tags and return Area result. No
 * remap, redraw or relayout; caller must keep resources consistent. Alpha
 * tag enables alpha mode regardless of value.
 */
IPTR Bitmap__OM_SET(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct MUI_BitmapData *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList;
    struct TagItem *tag;

    while ((tag = NextTagItem(&tags)) != NULL)
    {
        switch (tag->ti_Tag)
        {
        case MUIA_Bitmap_Alpha:
            data->alpha = tag->ti_Data;
            data->use_alpha = TRUE;
            break;

        case MUIA_Bitmap_Bitmap:
            /* a remapped copy is shown until the next Setup, which must
             * not read the old bitmap: the program may have freed it */
            data->bm = (struct BitMap *)tag->ti_Data;
            break;

        case MUIA_Bitmap_Height:
            data->height = (LONG) tag->ti_Data;
            break;

        case MUIA_Bitmap_MappingTable:
            data->mappingtable = (UBYTE *) tag->ti_Data;
            break;

        case MUIA_Bitmap_Precision:
            data->precision = (LONG) tag->ti_Data;
            break;

        case MUIA_Bitmap_SourceColors:
            data->sourcecolors = (ULONG *) tag->ti_Data;
            break;

        case MUIA_Bitmap_Transparent:
            data->transparent = (LONG) tag->ti_Data;
            break;

        case MUIA_Bitmap_Width:
            data->width = (LONG) tag->ti_Data;
            break;

        }
    }

    return DoSuperMethodA(cl, obj, (Msg) msg);
}

/**************************************************************************
 OM_GET
**************************************************************************/
/*
 * Write supported stored attributes or remapped pointer into valid caller-
 * owned IPTR storage and return TRUE. Delegate others including UseFriend
 * to Area. No ownership transfer, allocation or state change.
 */
IPTR Bitmap__OM_GET(struct IClass *cl, Object *obj, struct opGet *msg)
{
#define STORE *(msg->opg_Storage)

    struct MUI_BitmapData *data = INST_DATA(cl, obj);

    switch (msg->opg_AttrID)
    {
    case MUIA_Bitmap_Alpha:
        STORE = data->alpha;
        return TRUE;

    case MUIA_Bitmap_Bitmap:
        STORE = (IPTR) data->bm;
        return TRUE;

    case MUIA_Bitmap_Height:
        STORE = (IPTR) data->height;
        return TRUE;

    case MUIA_Bitmap_MappingTable:
        STORE = (IPTR) data->mappingtable;
        return TRUE;

    case MUIA_Bitmap_Precision:
        STORE = (IPTR) data->precision;
        return TRUE;

    case MUIA_Bitmap_RemappedBitmap:
        STORE = (IPTR) data->remapped_bm;
        return TRUE;

    case MUIA_Bitmap_SourceColors:
        STORE = (IPTR) data->sourcecolors;
        return TRUE;

    case MUIA_Bitmap_Transparent:
        STORE = (IPTR) data->transparent;
        return TRUE;

    case MUIA_Bitmap_Width:
        STORE = (IPTR) data->width;
        return TRUE;
    }

    return DoSuperMethodA(cl, obj, (Msg) msg);
#undef STORE
}

/**************************************************************************
 MUIM_Setup
**************************************************************************/
/*
 * Call Area and return FALSE on failure; otherwise attempt remapping and
 * return TRUE without propagating remap allocation failures. Requires live
 * screen/source resources and paired Cleanup.
 */
IPTR Bitmap__MUIM_Setup(struct IClass *cl, Object *obj, Msg msg)
{
    //struct MUI_BitmapData *data = INST_DATA(cl, obj);

    if (!DoSuperMethodA(cl, obj, (Msg) msg))
        return FALSE;
#ifdef ZUNE_CLASSFILE
    {
        /* As a class file (classfile.h): the window's setup has just
         * opened cybergraphics.library for a deep screen, after this
         * file copied the library bases */
        void zune_cf_refresh(void);
        zune_cf_refresh();
    }
#endif

    remap_bitmap(cl, obj);

    return TRUE;
}

/**************************************************************************
 MUIM_Cleanup
**************************************************************************/
/*
 * Release owned mask using remapped dimensions, wait/free remapped bitmap,
 * and release obtained cached pens through live screen ColorMap.
 * Clear released state and return Area Cleanup result. Keep remap table for
 * reuse; borrowed source/tables are not freed.
 */
IPTR Bitmap__MUIM_Cleanup(struct IClass *cl, Object *obj, Msg msg)
{
    struct MUI_BitmapData *data = INST_DATA(cl, obj);

    release_remap(data, obj);

    return DoSuperMethodA(cl, obj, (Msg) msg);
}

/**************************************************************************
 MUIM_AskMinMax
**************************************************************************/
/*
 * Call Area, add one pixel to minimum/default width and height and set
 * maxima to MUI_MAXMAX. Return TRUE. Requires writable size structure;
 * configured image dimensions do not influence this calculation.
 */
IPTR Bitmap__MUIM_AskMinMax(struct IClass *cl, Object *obj,
    struct MUIP_AskMinMax *msg)
{
    DoSuperMethodA(cl, obj, (Msg) msg);

    msg->MinMaxInfo->MinWidth += 1;
    msg->MinMaxInfo->MinHeight += 1;

    msg->MinMaxInfo->DefWidth += 1;
    msg->MinMaxInfo->DefHeight += 1;

    msg->MinMaxInfo->MaxWidth = MUI_MAXMAX;
    msg->MinMaxInfo->MaxHeight = MUI_MAXMAX;

    return TRUE;
}

/**************************************************************************
 MUIM_Draw
**************************************************************************/
/*
 * Call Area then blit chosen remapped/original bitmap at inner top-left,
 * cropping positive configured dimensions to bitmap and content size. Alpha
 * mode with zero Alpha performs no blit; other values draw opaquely. Return
 * TRUE without local flag filtering or graphics status checks. Requires
 * valid mask and render context.
 */
IPTR Bitmap__MUIM_Draw(struct IClass *cl, Object *obj,
    struct MUIP_Draw *msg)
{
    struct MUI_BitmapData *data = INST_DATA(cl, obj);
    struct BitMap *bm;

    DoSuperMethodA(cl, obj, (Msg) msg);

    bm = data->remapped_bm ? data->remapped_bm : data->bm;
    if (bm && (!data->use_alpha || data->alpha))
    {
        LONG width, height;

        width = MIN(data->width, GetBitMapAttr(bm, BMA_WIDTH));
        height = MIN(data->height, GetBitMapAttr(bm, BMA_HEIGHT));

        if (width > _mwidth(obj))
            width = _mwidth(obj);
        if (height > _mheight(obj))
            height = _mheight(obj);

        if ((width > 0) && (height > 0))
        {
            /* Planar fallback: nonzero alpha is opaque, retaining a mask.
             * No temporary truecolor buffers or software blending per draw. */
            if (data->mask)
            {
                ZuneBltMaskBitMapRastPort(bm, 0, 0, _rp(obj), _mleft(obj),
                    _mtop(obj), width, height, 0xE0, data->mask);
            }
            else
            {
                BltBitMapRastPort(bm, 0, 0, _rp(obj), _mleft(obj),
                    _mtop(obj), width, height, 0xC0);
            }
        }
    }

    return TRUE;
}


/*
 * Dispatch local overrides and return their results; delegate other
 * messages to the declared superclass. Requires ABI-correct message and
 * live object except construction. Ownership follows the class lifecycle
 * contract.
 */
BOOPSI_DISPATCHER(IPTR, Bitmap_Dispatcher, cl, obj, msg)
{
    switch (msg->MethodID)
    {
    case OM_NEW:
        return Bitmap__OM_NEW(cl, obj, (struct opSet *)msg);
    case OM_DISPOSE:
        return Bitmap__OM_DISPOSE(cl, obj, msg);
    case OM_SET:
        return Bitmap__OM_SET(cl, obj, (struct opSet *)msg);
    case OM_GET:
        return Bitmap__OM_GET(cl, obj, (struct opGet *)msg);
    case MUIM_Setup:
        return Bitmap__MUIM_Setup(cl, obj, msg);
    case MUIM_Cleanup:
        return Bitmap__MUIM_Cleanup(cl, obj, msg);
    case MUIM_AskMinMax:
        return Bitmap__MUIM_AskMinMax(cl, obj,
            (struct MUIP_AskMinMax *)msg);
    case MUIM_Draw:
        return Bitmap__MUIM_Draw(cl, obj, (struct MUIP_Draw *)msg);
    }

    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

/*
 * Class descriptor.
 */
const struct __MUIBuiltinClass _MUI_Bitmap_desc =
{
    MUIC_Bitmap,
    MUIC_Area,
    sizeof(struct MUI_BitmapData),
    (void *) Bitmap_Dispatcher
};
