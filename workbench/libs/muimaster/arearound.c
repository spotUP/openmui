/*
    Copyright (C) 2002-2026, The AROS Development Team.
    All rights reserved.
*/

/* Area's background under a rounded frame (types 5, 7, 8, A and B): the
 * parent's background over the whole box first (it shows in the corners
 * outside the frame), then the object's own background clipped to the
 * rounded inside. The frame's drawing is in the round frame module, so in
 * the native build this is too (modules.h, classes/zframes.c): Area's
 * MUIM_Draw calls zune_area_round_background() for such a frame. Other
 * builds include it in classes/area.c. */

#include <exec/types.h>
#include <graphics/regions.h>
#include <clib/alib_protos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "frame.h"
#include "imspec.h"
#include "imspec_intern.h"
#include "modules.h"
#include "frameclip.c"
#include "datatypescache.h"

extern struct Library *MUIMasterBase;

/* The inside of a MUI 4 picture frame (a custom frame with its inside's
 * shape, datatypescache.c) in a box: each row of the corners as the
 * picture's third square has it, the rows between as its middle row. In
 * a box smaller than two corners each corner keeps its outer half, as
 * the frame's drawing does (frame_tile.c). */
static struct Region *picture_frame_region(const struct dt_custom_frame *cf,
    int left, int top, int width, int height)
{
    struct Region *region;
    struct Rectangle r;
    const UBYTE *in = cf->inside;
    int s = cf->inside_size, t = cf->fi.tile_top, b = cf->fi.tile_bottom;
    int y, row, y0;

    if (!(region = NewRegion()))
        return NULL;
    if (t + b > height)
    {
        t = height / 2;
        b = height - t;
    }
    for (y = 0; y < height; y = y0)
    {
        /* the square's row for box row y, and how many box rows share it */
        if (y < t)
            row = y, y0 = y + 1;
        else if (y < height - b)
            row = s / 2, y0 = height - b;
        else
            row = s - (height - y), y0 = y + 1;
        if (in[2 * row] == 0xff || in[2 * row] + in[2 * row + 1] >= width)
            continue;
        r.MinX = left + in[2 * row];
        r.MaxX = left + width - 1 - in[2 * row + 1];
        r.MinY = top + y;
        r.MaxY = top + y0 - 1;
        OrRectRegion(region, &r);
    }
    return region;
}

/* x0, y0 - x1, y1 filled with the colour but for what lies in hole (NULL:
 * all) */
static void fill_around(struct MUI_RenderInfo *mri,
    struct MUI_PenSpec_intern *pen, int x0, int y0, int x1, int y1,
    const struct Rectangle *hole)
{
    struct Rectangle r, parts[4];
    int i, n;

    if (!hole)
    {
        zune_penspec_drawdirect(pen, mri->mri_RastPort, mri, x0, y0, x1, y1);
        return;
    }
    r.MinX = x0;
    r.MinY = y0;
    r.MaxX = x1;
    r.MaxY = y1;
    n = SubtractRectFromRect(&r, (struct Rectangle *)hole, parts);
    for (i = 0; i < n; i++)
        zune_penspec_drawdirect(pen, mri->mri_RastPort, mri, parts[i].MinX,
            parts[i].MinY, parts[i].MaxX, parts[i].MaxY);
}

/* The rounded inside filled with one colour (a pen's, or on a
 * truecolour screen an RGB one): the shape of
 * zune_frame_create_clip_region() (frameclip.c) row by row, equal rows
 * together, but for hole. A region of it took most of a round button's drawing time to
 * install and remove. */
static void round_fill(struct MUI_RenderInfo *mri,
    struct MUI_PenSpec_intern *pen, int left, int top,
    int width, int height, int radius, const struct Rectangle *hole)
{
    int threshold, y, y0 = 0, x, next;

    if (width <= 0 || height <= 0)
        return;
    if (radius * 2 > width)
        radius = width / 2;
    if (radius * 2 > height)
        radius = height / 2;
    threshold = (radius > 2) ? (radius - 2) * (radius - 2) : 1;
    /* x: the first pixel inside in the rows from y0 on, at the top as at
     * the bottom; the row after the corners has all */
    for (x = -1, y = 0; y <= radius; y++, x = next)
    {
        WORD dy = radius - y - 1, dx;

        if (y == radius)
            next = 0;
        else
            for (next = 0; next < radius; next++)
            {
                dx = radius - next - 1;
                if (dx * dx + dy * dy < threshold)
                    break;
            }
        if (next == x && y < radius)
            continue;
        if (y > y0 && x <= width - 1 - x)
        {
            fill_around(mri, pen, left + x, top + y0, left + width - 1 - x,
                top + y - 1, hole);
            fill_around(mri, pen, left + x, top + height - y,
                left + width - 1 - x, top + height - 1 - y0, hole);
        }
        y0 = y;
    }
    if (radius * 2 < height)
        fill_around(mri, pen, left, top + radius, left + width - 1,
            top + height - 1 - radius, hole);
}

/* flags: the draw's flags; returns no corner hints (a rounded frame has no
 * bevel corners to leave) */
UBYTE zune_area_round_background(Object *obj, ULONG flags,
    const struct ZuneFrameGfx *zframe, BOOL drawframe)
{
    struct MUI_AreaData *data = muiAreaData(obj);
    struct MUI_ImageSpec_intern *background;
    struct MUI_FrameSpec_intern tempframe;
    const struct MUI_FrameSpec_intern *frame;
    const struct dt_custom_frame *cf;
    struct Rectangle r, r2, rects[4];
    struct Region *region;
    APTR clip = (APTR)-1;
    int i, bgtop, bgleft, bgw, bgh, numrects;
    BOOL backfill = (data->mad_Flags2 & (MADF2_CUSTOMBACKFILL
        | MADF2_BACKFILL_ACTIVE)) == MADF2_CUSTOMBACKFILL;

    /* Like MUI 3.9, only an object with its own background shows the
     * selected background; others keep their parent's. */
    background = data->mad_Background;
    if ((data->mad_Flags & (MADF_SELECTED | MADF_SHOWSELSTATE))
        == (MADF_SELECTED | MADF_SHOWSELSTATE) && background)
        background = AREA_SELBACK(data);

    bgtop = data->mad_TitleHeightAbove;
    bgleft = _left(obj);
    bgw = _width(obj);
    bgh = _height(obj) - bgtop;
    bgtop += _top(obj);
    r.MinX = bgleft;
    r.MinY = bgtop;
    r.MaxX = bgleft + bgw - 1;
    r.MaxY = bgtop + bgh - 1;

    /* the object's background only inside the rounded frame: the current
     * frame's radius, not the frame type's default */
    frame = &muiGlobalInfo(obj)->mgi_Prefs->frames[MUIV_Frame_None];
    if (data->mad_Frame <= 100)
        frame = &muiGlobalInfo(obj)->mgi_Prefs->frames[data->mad_Frame];
    else if (zune_frame_spec_to_intern((CONST_STRPTR)data->mad_Frame,
        &tempframe))
        frame = &tempframe;
    /* A custom frame (a picture frame: its frame lines may be see-through)
     * has the object's background under all of it, as MUI 5 draws it,
     * clipped to the inside's shape when it has one */
    cf = frame->type >= FST_CUSTOM1 ? DT_CUSTOM_FRAME(zframe) : NULL;
    /* the parent's background for the whole box: it fills the corners
     * outside the rounded frame */
    if (!cf || cf->inside)
        DoMethod(obj, MUIM_DrawParentBackground, bgleft, bgtop, bgw, bgh,
            bgleft, bgtop, flags);
    /* Without a background of its own the parent's, just drawn, stays; one
     * pen needs no region */
    if (!backfill && !background)
        goto title;
    /* only the frame's part outside the inner box? */
    r2.MinX = _mleft(obj);
    r2.MinY = _mtop(obj);
    r2.MaxX = _mright(obj);
    r2.MaxY = _mbottom(obj);
    if (!backfill && !cf && ((data->mad_Flags & MADF_FILLAREA)
            || (r2.MinX <= r2.MaxX && r2.MinY <= r2.MaxY))
        && background && background->type == IST_COLOR)
    {
        round_fill(data->mad_RenderInfo, &background->u.penspec, bgleft, bgtop,
            bgw, bgh, frame->border_radius,
            data->mad_Flags & MADF_FILLAREA ? NULL : &r2);
        goto title;
    }
    if ((region = cf
        ? cf->inside ? picture_frame_region(cf, bgleft, bgtop, bgw, bgh)
            : NULL
        : zune_frame_create_clip_region(bgleft, bgtop, bgw, bgh,
            frame->border_radius)))
        /* on failure MUI_AddClipRegion has disposed of it */
        clip = MUI_AddClipRegion(data->mad_RenderInfo, region);

    if (data->mad_Flags & MADF_FILLAREA) {
        /* MUI 3.9 passes a custom backfill the whole box (below a frame
         * title) when the frame is drawn too, and only the inner box when
         * the frame keeps its pixels (tests/native/backfillrect.c) */
        if (data->mad_Flags2 & MADF2_CUSTOMBACKFILL) {
            if (drawframe) {
                r.MinX = _left(obj);
                r.MinY = _top(obj) + data->mad_TitleHeightAbove;
                r.MaxX = _right(obj);
                r.MaxY = _bottom(obj);
            } else {
                r.MinX = _mleft(obj);
                r.MinY = _mtop(obj);
                r.MaxX = _mright(obj);
                r.MaxY = _mbottom(obj);
            }
        }
        rects[0] = r;
        numrects = 1;
    } else {
        numrects = SubtractRectFromRect(&r, &r2, rects);
    }

    for (i = 0; i < numrects; i++) {
        if (backfill)
            zune_area_custom_backfill(obj, rects[i].MinX, rects[i].MinY,
                rects[i].MaxX - rects[i].MinX + 1,
                rects[i].MaxY - rects[i].MinY + 1);
        else
            /* Patterns start at the object's corner, as in MUI 3.9 */
            zune_imspec_draw_at(background, data->mad_RenderInfo,
                rects[i].MinX, rects[i].MinY,
                rects[i].MaxX - rects[i].MinX + 1,
                rects[i].MaxY - rects[i].MinY + 1, rects[i].MinX,
                rects[i].MinY, 0, ZUNE_APP_MUI38(obj) ? 0 : _left(obj),
                ZUNE_APP_MUI38(obj) ? 0 : _top(obj));
    }
    if (clip != (APTR)-1)
        MUI_RemoveClipRegion(data->mad_RenderInfo, clip);

title:
    /* the title's gap above the frame line, when the parent above has not
     * drawn it (MADF_DRAWALL) */
    if (drawframe && muiGlobalInfo(obj)->mgi_Prefs->window_redraw ==
            WINDOW_REDRAW_WITHOUT_CLEAR && bgtop > _top(obj)
        && !(flags & MADF_DRAWALL))
        DoMethod(obj, MUIM_DrawParentBackground, bgleft, _top(obj), bgw,
            bgtop - _top(obj), bgleft, _top(obj), data->mad_Flags);
    return 0;
}
