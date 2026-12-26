/*
    Copyright  2002-2026, The AROS Development Team.
    Copyright  1999, David Le Corfec.
    All rights reserved.

*/

/* The rounded frame types: 5 (round bevel), 7 (round thick border), 8
 * (round thin border), A (semi-round bevel) and B (rounded), split out of
 * frame.c. No default setting uses them; MUI 3.8 programs only get them
 * from a user's settings, MUI 4/5 programs also from frame specs. The
 * native build has them in the round frame module (modules.h,
 * classes/zframes.c), which zune_zframe_get_with_state() asks for their
 * drawing functions (zune_round_frames); other builds include this file
 * in frame.c. */

#ifdef ZUNE_FRAMES_MODULE
#include <exec/types.h>
#include <proto/graphics.h>
#include "mui.h"
#include "muimaster_intern.h"
#include "datatypescache.h"
#include "frame.h"
#include "modules.h"

static inline void draw_horizontal_line(struct RastPort *rp, int x1, int x2,
                                        int y, ULONG pen)
{
    if (x1 > x2)
        return;
    if (rp->FgPen != (BYTE)pen)
        SetAPen(rp, pen);
    RectFill(rp, x1, y, x2, y);
}

static inline void draw_vertical_line(struct RastPort *rp, int x, int y1,
                                      int y2, ULONG pen)
{
    if (y1 > y2)
        return;
    if (rp->FgPen != (BYTE)pen)
        SetAPen(rp, pen);
    Move(rp, x, y1);
    Draw(rp, x, y2);
}

/* copies of frame.c's helpers of the same names */
static void rect_draw(struct dt_frame_image *fi, struct MUI_RenderInfo *mri,
                      int left, int top, int width, int height,
                      MPen preset_color)
{
    struct RastPort *rp = mri->mri_RastPort;

    if (width <= 0 || height <= 0)
        return; /* Safety check */

    SetAPen(rp, mri->mri_Pens[preset_color]);

    if (width == 1 || height == 1) {
        /* For thin lines, fill the entire area */
        RectFill(rp, left, top, left + width - 1, top + height - 1);
    } else {
        /* For borders, draw individual edges efficiently */
        RectFill(rp, left, top, left + width - 1, top); /* Top edge */
        RectFill(rp, left, top + height - 1, left + width - 1,
                 top + height - 1);                          /* Bottom edge */
        RectFill(rp, left, top + 1, left, top + height - 2); /* Left edge */
        RectFill(rp, left + width - 1, top + 1, left + width - 1,
                 top + height - 2); /* Right edge */
    }
}

static void button_draw(struct dt_frame_image *fi, struct MUI_RenderInfo *mri,
                        int left, int top, int width, int height,
                        MPen ul_preset, MPen lr_preset)
{
    struct RastPort *rp = mri->mri_RastPort;

    if (!rp || width <= 2 || height <= 2)
        return; /* Safety check - need minimum size and valid rastport */

    /* Draw upper-left edges (the line helpers set the pen when it
     * differs from the rastport's) */
    draw_vertical_line(rp, left, top, top + height - 2, mri->mri_Pens[ul_preset]);
    draw_horizontal_line(rp, left, left + width - 2, top,
                         mri->mri_Pens[ul_preset]);

    /* Draw lower-right edges, short of the top-right and bottom-left
     * corners */
    draw_vertical_line(rp, left + width - 1, top + 1, top + height - 1,
                       mri->mri_Pens[lr_preset]);
    draw_horizontal_line(rp, left + 1, left + width - 1, top + height - 1,
                         mri->mri_Pens[lr_preset]);

    /* Those two corners are MPEN_BACKGROUND in MUI 3.9 even where another
     * background lies beneath them (a pressed button's bottom-left corner,
     * a white parent's top-right one: tests/native/cornerbg.c). Area tells
     * when its background fill has just painted them with that pen. */
    {
        UBYTE known = fi ? fi->corners_bg : 0;

        if ((known & (FRAME_CORNER_TR | FRAME_CORNER_BL))
            != (FRAME_CORNER_TR | FRAME_CORNER_BL))
            SetAPen(rp, mri->mri_Pens[MPEN_BACKGROUND]);
        if (!(known & FRAME_CORNER_BL))
            WritePixel(rp, left, top + height - 1);
        if (!(known & FRAME_CORNER_TR))
            WritePixel(rp, left + width - 1, top);
    }
}
#endif

/**************************************************************************
 5 : FST_ROUND_BEVEL
**************************************************************************/
/**
 * Draw a rounded bevel frame
 * @param ul Upper-left pen (light for raised, dark for recessed)
 * @param lr Lower-right pen (dark for raised, light for recessed)
 */
static void round_bevel_draw(const struct ZuneFrameGfx *zf,
    struct dt_frame_image *fi, struct MUI_RenderInfo *mri, int left, int top,
    int width, int height)
{
    /* the state in zf->ul: raised (0) or recessed (1) */
    MPen ul = zf->ul ? MPEN_SHADOW : MPEN_SHINE;
    MPen lr = zf->ul ? MPEN_SHINE : MPEN_SHADOW;
    struct RastPort *rp = mri->mri_RastPort;

    if (width <= 8 || height <= 4)
        return; /* Safety check - need minimum size for rounded effect */

    /* Clear corner areas with background - grouped operations */
    SetAPen(rp, mri->mri_Pens[MPEN_BACKGROUND]);
    RectFill(rp, left, top, left + 3, top + height - 1);
    RectFill(rp, left + width - 4, top, left + width - 1, top + height - 1);

    /* Draw upper-left edges and corners - grouped by pen */
    SetAPen(rp, mri->mri_Pens[ul]);
    RectFill(rp, left, top + 2, left + 1, top + height - 3); /* Left edge */
    RectFill(rp, left + 1, top + 1, left + 2, top + 1);      /* Top-left corner */
    RectFill(rp, left + 1, top + height - 2, left + 2,
             top + height - 2); /* Bottom-left corner */
    RectFill(rp, left + 2, top + height - 1, left + 2,
             top + height - 1);                         /* Bottom-left pixel */
    RectFill(rp, left + 2, top, left + width - 6, top); /* Top edge */

    /* Draw lower-right edges and corners - grouped by pen */
    SetAPen(rp, mri->mri_Pens[lr]);
    RectFill(rp, left + width - 2, top + 2, left + width - 1,
             top + height - 3); /* Right edge */
    RectFill(rp, left + width - 3, top + 1, left + width - 2,
             top + 1); /* Top-right corner */
    RectFill(rp, left + width - 3, top + height - 2, left + width - 2,
             top + height - 2); /* Bottom-right corner */
    RectFill(rp, left + 3, top + height - 1, left + width - 6,
             top + height - 1); /* Bottom edge */
    RectFill(rp, left + width - 3, top, left + width - 3,
             top); /* Top-right pixel */
}

/**************************************************************************

**************************************************************************/

/**************************************************************************

**************************************************************************/

/**************************************************************************
 7 : FST_ROUND_THICK_BORDER
**************************************************************************/
static void round_thick_border_draw(const struct ZuneFrameGfx *zf,
    struct dt_frame_image *fi, struct MUI_RenderInfo *mri, int left, int top,
    int width, int height)
{
    /* the state in zf->ul: raised (0) or recessed (1) */
    BOOL down = zf->ul;
    MPen pen1 = down ? MPEN_SHADOW : MPEN_SHINE;
    MPen pen2 = down ? MPEN_HALFSHADOW : MPEN_HALFSHINE;
    MPen pen3 = MPEN_BACKGROUND;
    MPen pen4 = down ? MPEN_HALFSHINE : MPEN_HALFSHADOW;
    MPen pen5 = down ? MPEN_SHINE : MPEN_SHADOW;
    struct RastPort *rp = mri->mri_RastPort;

    rect_draw(fi, mri, left, top, width - 2, height - 2, pen1);
    rect_draw(fi, mri, left + 2, top + 2, width - 2, height - 2, pen5);

    rect_draw(fi, mri, left, top, 2, 2, pen2);
    rect_draw(fi, mri, left, top + height - 3, 2, 2, pen2);
    rect_draw(fi, mri, left + width - 3, top, 2, 2, pen2);

    rect_draw(fi, mri, left + width - 2, top + height - 2, 2, 2, pen4);
    rect_draw(fi, mri, left + 1, top + height - 2, 2, 2, pen4);
    rect_draw(fi, mri, left + width - 2, top + 1, 2, 2, pen4);

    rect_draw(fi, mri, left + 1, top + 1, width - 2, height - 2, pen3);

    rect_draw(fi, mri, left + 2, top + 2, 2, 2, pen3);
    rect_draw(fi, mri, left + 2, top + height - 4, 2, 2, pen3);
    rect_draw(fi, mri, left + width - 4, top + height - 4, 2, 2, pen3);
    rect_draw(fi, mri, left + width - 4, top + 2, 2, 2, pen3);

    /* these points were not in the original frame.  -dlc */
    SetAPen(rp, mri->mri_Pens[pen5]);
    WritePixel(rp, left + 3, top + 3);

    SetAPen(rp, mri->mri_Pens[pen1]);
    WritePixel(rp, left + width - 4, top + height - 4);
}

/**************************************************************************

**************************************************************************/

/**************************************************************************

**************************************************************************/

/**************************************************************************
 8 : FST_ROUND_THIN_BORDER
**************************************************************************/
static const UBYTE round_thin_up_diag[4] = {
    MPEN_HALFSHINE, MPEN_BACKGROUND, MPEN_BACKGROUND, MPEN_HALFSHADOW
};
static const UBYTE round_thin_down_diag[4] = {
    MPEN_BACKGROUND, MPEN_SHADOW, MPEN_SHINE, MPEN_BACKGROUND
};

/**
 * Draw a rounded thin border - complex multi-pen effect
 * Uses 5 pens to create gradient-like rounded appearance. Pixels as MUI
 * 3.8's type 8 (3 pixels wide all round, thin and thick alike); the four
 * pixels of the top-left and the bottom-right corner diagonals, from
 * outside in, are in the pens diag.
 */
static void round_thin_border_draw(const struct ZuneFrameGfx *zf,
    struct dt_frame_image *fi, struct MUI_RenderInfo *mri, int left, int top,
    int width, int height)
{
    /* the state in zf->ul: raised (0) or recessed (1) */
    BOOL down = zf->ul;
    MPen pen1 = down ? MPEN_SHADOW : MPEN_SHINE;
    MPen pen2 = down ? MPEN_HALFSHADOW : MPEN_HALFSHINE;
    MPen pen3 = MPEN_BACKGROUND;
    MPen pen4 = down ? MPEN_HALFSHINE : MPEN_HALFSHADOW;
    MPen pen5 = down ? MPEN_SHINE : MPEN_SHADOW;
    const UBYTE *diag = down ? round_thin_down_diag : round_thin_up_diag;
    struct RastPort *rp = mri->mri_RastPort;
    int i;

    if (width <= 6 || height <= 6)
        return; /* Safety check */

    /* Draw main border lines */
    rect_draw(fi, mri, left, top, width - 1, height - 1, pen1);
    rect_draw(fi, mri, left + 1, top + 1, width - 1, height - 1, pen5);

    /* Draw outer corners with pen2 */
    SetAPen(rp, mri->mri_Pens[pen2]);
    RectFill(rp, left, top, left + 1, top + 1); /* Top-left outer */
    RectFill(rp, left + width - 4, top + height - 4, left + width - 3,
             top + height - 3); /* Bottom-right outer */
    WritePixel(rp, left, top + height - 2);
    WritePixel(rp, left + 2, top + height - 2);
    WritePixel(rp, left + width - 2, top);
    WritePixel(rp, left + width - 2, top + 2);

    /* Draw middle corners with pen3 */
    SetAPen(rp, mri->mri_Pens[pen3]);
    RectFill(rp, left + 1, top + 1, left + 2, top + 2); /* Top-left middle */
    RectFill(rp, left + width - 3, top + height - 3, left + width - 2,
             top + height - 2); /* Bottom-right middle */

    /* Draw inner corners and edges with pen4 */
    SetAPen(rp, mri->mri_Pens[pen4]);
    RectFill(rp, left + 2, top + 2, left + 3, top + 3); /* Top-left inner */
    RectFill(rp, left + width - 2, top + height - 2, left + width - 1,
             top + height - 1); /* Bottom-right inner */
    RectFill(rp, left + 1, top + height - 3, left + 1,
             top + height - 1); /* Left edge */
    RectFill(rp, left + width - 3, top + 1, left + width - 1,
             top + 1); /* Top edge */
    WritePixel(rp, left + 2, top + height - 3);
    WritePixel(rp, left + width - 3, top + 2);

    for (i = 0; i < 4; i++) {
        SetAPen(rp, mri->mri_Pens[diag[i]]);
        WritePixel(rp, left + i, top + i);
        WritePixel(rp, left + width - 4 + i, top + height - 4 + i);
    }
}


/**************************************************************************

**************************************************************************/

/**************************************************************************

**************************************************************************/

/**************************************************************************
 A : FST_SEMIROUND_BEVEL
**************************************************************************/
static void semiround_bevel_draw(const struct ZuneFrameGfx *zf,
    struct dt_frame_image *fi, struct MUI_RenderInfo *mri, int left, int top,
    int width, int height)
{
    /* the state in zf->ul: raised (0) or recessed (1) */
    BOOL down = zf->ul;
    MPen pen1 = down ? MPEN_SHADOW : MPEN_SHINE;
    MPen pen2 = down ? MPEN_HALFSHADOW : MPEN_HALFSHINE;
    MPen pen3 = MPEN_BACKGROUND;
    MPen pen4 = down ? MPEN_HALFSHINE : MPEN_HALFSHADOW;
    MPen pen5 = down ? MPEN_SHINE : MPEN_SHADOW;
    struct RastPort *rp = mri->mri_RastPort;

    button_draw(fi, mri, left, top, width, height, pen1, pen5);
    button_draw(fi, mri, left + 1, top + 1, width - 2, height - 2, pen2, pen4);

    SetAPen(rp, mri->mri_Pens[pen2]);
    WritePixel(rp, left, top);

    SetAPen(rp, mri->mri_Pens[pen1]);
    WritePixel(rp, left + 1, top + 1);

    SetAPen(mri->mri_RastPort, mri->mri_Pens[pen5]);
    WritePixel(rp, left + width - 2, top + height - 2);

    SetAPen(mri->mri_RastPort, mri->mri_Pens[pen4]);
    WritePixel(rp, left + width - 1, top + height - 1);

    SetAPen(mri->mri_RastPort, mri->mri_Pens[pen3]);
    WritePixel(rp, left, top + height - 2);
    WritePixel(rp, left + 1, top + height - 1);
    WritePixel(rp, left + width - 2, top);
    WritePixel(rp, left + width - 1, top + 1);
}

/**************************************************************************

**************************************************************************/

/**************************************************************************

**************************************************************************/

/**************************************************************************
 Modern frame styles - contemporary flat and minimal designs
**************************************************************************/

/* One step of Bresenham's circle, from (x, y) to the next pixel of the
 * octant */
#define CIRCLE_STEP(x, y, d) \
    do { \
        if (d > 0) \
        { \
            y--; \
            d += 4 * (x - y) + 10; \
        } \
        else \
            d += 4 * x + 6; \
        x++; \
    } while (0)

/**
 * B: Rounded frame, in one pen
 */
static void frame_rounded_draw(struct dt_frame_image *fi,
    struct MUI_RenderInfo *mri, int left, int top, int width, int height,
    ULONG pen)
{
    struct RastPort *rp = mri->mri_RastPort;
    int radius = fi ? fi->border_radius : 8;
    int x0 = left + radius, x1 = left + width - radius - 1;
    int y0 = top + radius, y1 = top + height - radius - 1;
    int x = 0, y = radius, d = 3 - 2 * radius, run = 0;

    if (width <= radius * 2 + 4 || height <= radius * 2 + 4)
        return; /* Need space for radius plus some margin */

    /* Use the frame width from the frame image struct: at least one
     * pixel (a "b" spec can give 0, and RectFill with its bottom above
     * its top freezes OS 3.1), at most half the frame */
    int frame_width = fi ? fi->frame_width : 1;
    if (frame_width < 1)
        frame_width = 1;
    if (frame_width > width / 2)
        frame_width = width / 2;
    if (frame_width > height / 2)
        frame_width = height / 2;

    /* the corners' pixels in the outermost row and column only make the
     * edges longer */
    if (frame_width < 2)
        while (y == radius && y >= x)
        {
            run = x;
            CIRCLE_STEP(x, y, d);
        }

    SetAPen(rp, pen);
    /* Top, left, bottom and right edge */
    RectFill(rp, x0 - run, top, x1 + run, top + frame_width - 1);
    RectFill(rp, left, y0 - run, left + frame_width - 1, y1 + run);
    RectFill(rp, x0 - run, top + height - frame_width, x1 + run,
        top + height - 1);
    RectFill(rp, left + width - frame_width, y0 - run, left + width - 1,
        y1 + run);

    if (frame_width < 2)
    {
        while (y >= x)
        {
            WritePixel(rp, x0 - x, y0 - y);
            WritePixel(rp, x1 + x, y0 - y);
            WritePixel(rp, x0 - x, y1 + y);
            WritePixel(rp, x1 + x, y1 + y);
            if (x != y)
            {
                WritePixel(rp, x0 - y, y0 - x);
                WritePixel(rp, x1 + y, y0 - x);
                WritePixel(rp, x0 - y, y1 + x);
                WritePixel(rp, x1 + y, y1 + x);
            }
            CIRCLE_STEP(x, y, d);
        }
    }
    else
    {
        /* Solid corners: the pixels between the inner and outer radius */
        WORD inner = radius - frame_width, dx, dy;
        int outer_sq = radius * radius;
        int inner_sq = inner > 0 ? inner * inner : 0;

        for (y = 0; y < radius; y++)
            for (x = 0; x < radius; x++)
            {
                dx = radius - x - 1;
                dy = radius - y - 1;
                d = dx * dx + dy * dy;
                if (d < outer_sq && d >= inner_sq)
                {
                    WritePixel(rp, left + x, top + y);
                    WritePixel(rp, left + width - x - 1, top + y);
                    WritePixel(rp, left + x, top + height - y - 1);
                    WritePixel(rp, left + width - x - 1,
                        top + height - y - 1);
                }
            }
    }
}

/* The outline's pen: the settings' MUICFG_Frame_OutlineColor if set,
 * else Halfshadow */
static ULONG rounded_outline_pen(struct MUI_RenderInfo *mri)
{
    LONG pen = mri->mri_Tail ? mri->mri_Tail->OutlinePen : -1;

    return pen != -1 ? MUIPEN(pen) : mri->mri_Pens[MPEN_HALFSHADOW];
}

/* Rounded frame, raised and pressed alike */
static void frame_rounded_up_draw(const struct ZuneFrameGfx *zf, struct dt_frame_image *fi,
                                  struct MUI_RenderInfo *mri, int left, int top, int width,
                                  int height)
{
    frame_rounded_draw(fi, mri, left, top, width, height,
        rounded_outline_pen(mri));
}

#ifdef ZUNE_FRAMES_MODULE
/* The entries of these types, as frame.c's table has them: up, down for
 * 5, 7, 8, A, B */
const struct ZuneFrameGfx zune_round_frames[10] = {
    /* the state in ul for the shared drawing functions */
    {round_bevel_draw, 4, 4, 1, 1, 2, 2, 0},
    {round_bevel_draw, 4, 4, 1, 1, 2, 2, 1},
    {round_thick_border_draw, 4, 4, 4, 4, 4, 3, 0},
    {round_thick_border_draw, 4, 4, 4, 4, 4, 3, 1},
    {round_thin_border_draw, 3, 3, 3, 3, 2, 2, 0},
    {round_thin_border_draw, 3, 3, 3, 3, 2, 2, 1},
    {semiround_bevel_draw, 2, 2, 2, 2, 2, 1, 0},
    {semiround_bevel_draw, 2, 2, 2, 2, 2, 1, 1},
    {frame_rounded_up_draw, 2, 2, 2, 2, 1, 8},
    {frame_rounded_up_draw, 2, 2, 2, 2, 1, 8},
};
#endif
