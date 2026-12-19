/* The round frame module (modules.h): frame types 5, 7, 8, A and B
 * (frame_round.c), which no default setting uses, and Area's background
 * under them (arearound.c). The library takes the drawing functions from
 * its table (zune_round_frames_get()). */

#define ZUNE_FRAMES_MODULE
#define zune_area_round_background zmod_area_round_background
#include "../frame_round.c"
#include "../arearound.c"
#include <clib/alib_protos.h>
#include "support.h"
#include "imspec.h"
#include <string.h>

/* The active object's outline around a rounded (type B) frame (spotUP's
 * PR #5): the frame's own corner drawing one pixel outside it, width 1 and
 * radius + 1 (the same corner centres), in the outline pen the library
 * set in the window's RastPort, drawn there as the square one is (not
 * into a back buffer). Erasing: the library has put back the parent's
 * background one pixel outside the box; the corners inside the box go by
 * redrawing the object, whose rounded frame paints the parent's
 * background there (arearound.c). FALSE: not such a frame, or one too
 * small to be drawn rounded: the square outline. */
static BOOL zmod_active_outline(Object *obj, ULONG erase)
{
    struct MUI_AreaData *data = muiAreaData(obj);
    struct MUI_RenderInfo *mri = muiRenderInfo(obj);
    struct MUI_FrameSpec_intern temp;
    const struct MUI_FrameSpec_intern *frame;
    struct dt_frame_image fi;
    struct RastPort *rp;
    LONG pen;
    int r;

    if (data->mad_Frame <= 100)
        frame = &muiGlobalInfo(obj)->mgi_Prefs->frames[data->mad_Frame];
    else if (zune_frame_spec_to_intern((CONST_STRPTR)data->mad_Frame, &temp))
        frame = &temp;
    else
        return FALSE;
    r = frame->border_radius;
    if (frame->type != FST_ROUNDED || !r || _width(obj) <= r * 2 + 4
        || _height(obj) <= r * 2 + 4)
        return FALSE;
    if (erase)
    {
        MUI_Redraw(obj, MADF_DRAWOBJECT);
        return TRUE;
    }
    memset(&fi, 0, sizeof(fi));
    fi.border_radius = r + 1;
    fi.frame_width = 1;
    /* the frame's own drawing, in the window's RastPort and the outline's
     * pen (lent as the outline colour it draws with) */
    rp = mri->mri_RastPort;
    pen = mri->mri_Tail->OutlinePen;
    mri->mri_RastPort = mri->mri_Window->RPort;
    mri->mri_Tail->OutlinePen = mri->mri_RastPort->FgPen;
    frame_rounded_up_draw(NULL, &fi, mri, _left(obj) - 1, _top(obj) - 1,
        _width(obj) + 2, _height(obj) + 2);
    mri->mri_Tail->OutlinePen = pen;
    mri->mri_RastPort = rp;
    return TRUE;
}

/* A box of the popup's background: the MUI 4 menu art (m4) when set, else
 * zune_frame_bg_box's bg or pen */
static void popup_box(struct MUI_RenderInfo *mri,
    const struct ZuneMui4drawModule *m4, APTR art,
    struct MUI_ImageSpec_intern *bg, ULONG pen, WORD x, WORD y, WORD w,
    WORD h)
{
    if (w <= 0 || h <= 0)   /* RectFill upside down freezes OS 3.1 */
        return;
    if (m4)
        m4->menu_draw(art, mri->mri_RastPort, 0, x, y, w, h);
    else
        zune_frame_bg_box(mri, bg, pen, x, y, w, h);
}

/* A rounded frame over a whole popup window without backfill
 * (modules.h): the frame draws 1 pixel of 2 in its band, so as Area does
 * the background goes under it first, but not outside its arc (centre r,
 * r, as frame_rounded_draw): the rows of the top and bottom bands, the
 * strips beside the inner box. */
static BOOL zmod_popup_frame(Object *obj, const struct ZuneFrameGfx *zf,
    struct MUI_ImageSpec_intern *bg, ULONG pen, APTR art, WORD w, WORD h)
{
    struct MUI_RenderInfo *mri = muiRenderInfo(obj);
    const struct ZuneMui4drawModule *m4 = NULL;
    Class *m4cl = NULL;
    WORD r = zf->border_radius, x, y, d, dx, top, bottom;

    if (art)
        m4 = zune_module_get(ZMOD_MUI4DRAW, &m4cl);
    if (w <= 2 * r + 4 || h <= 2 * r + 4)
        r = 0;      /* the rounded frame draws nothing then */
    top = r > zf->itop ? r : zf->itop;
    bottom = h - (r > zf->ibottom ? r : zf->ibottom);
    for (y = 0; y < h; y++)
    {
        if (y == top && top < bottom)
        {
            /* beside the inner box */
            popup_box(mri, m4, art, bg, pen, 0, y, zf->ileft, bottom - y);
            popup_box(mri, m4, art, bg, pen, w - zf->iright, y, zf->iright,
                bottom - y);
            y = bottom - 1;
            continue;
        }
        /* WORD squares: muls.w, no 32 bit multiply call */
        d = y < r ? r - y : r - (h - 1 - y);
        for (x = 0, dx = r; d > 0 && dx * dx + d * d > r * r; x++, dx--)
            ;
        popup_box(mri, m4, art, bg, pen, x, y, w - 2 * x, 1);
    }
    zune_module_put(m4cl);
    ZFRAME_DRAW(zf, NULL, mri, 0, 0, w, h);
    return TRUE;
}

static const struct ZuneFramesModule frames_module = {
    zune_round_frames, zmod_area_round_background, zmod_active_outline,
    zmod_popup_frame
};

BOOPSI_DISPATCHER(IPTR, Zframes_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&frames_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zframes_desc =
{
    MUIC_Zframes,
    ROOTCLASS,
    0,
    (void *) Zframes_Dispatcher
};
