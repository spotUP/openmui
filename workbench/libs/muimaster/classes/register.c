/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.
*/

#include <string.h>
#include <exec/memory.h>
#include <intuition/icclass.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "prefs.h"
#include "font.h"
#include "textengine.h"
#include "modules.h"

/*  #define MYDEBUG 1 */
#include "debug.h"

/****** Register.mui/MUIC_Register ************
*
*   NAME
*       MUIC_Register
*
*   SUPERCLASS
*       Group.mui
*
*   DESCRIPTION
*       Display labeled tabs for a Group page set. Construction prepends
*       Group_PageMode TRUE and Background RegisterBack before caller tags;
*       later caller tags can override these defaults. Supply a nonempty
*       NULL-terminated Titles array and one content child per title, in
*       matching order. The implementation does not validate that title and
*       child counts agree.
*       Group owns attached children. Register owns its tab-item array and
*       setup-time parsed text objects; it borrows the title array and strings.
*       Keep titles valid through disposal, including repeated Setup/Cleanup
*       cycles. Construction returns NULL on superclass failure, missing/empty
*       Titles or item allocation failure; disposing the partly constructed
*       object also disposes adopted children.
*
*   METHODS
*       Setup first sets up Group, uses the title font, creates parsed text for
*       each title, computes tab dimensions and installs a mouse/raw-key
*       handler. Text allocation failures are not checked: depending on
*       preferences, later width calculation or Cleanup can dereference NULL.
*       Cleanup destroys parsed texts, removes the handler, then cleans Group.
*       Dispose frees the item array then disposes Group; it does not replace
*       Cleanup.
*       AskMinMax takes Group constraints, raises width requirements for tabs
*       and sets MaxHeight to MUI_MAXMAX; it returns TRUE. Layout reads
*       Group_ActivePage, adjusts inner margins and tab hit boxes, invokes Group
*       layout and returns TRUE regardless of its result. Show similarly returns
*       TRUE without propagating superclass failure. Draw invokes Group then
*       draws tabs for full/update flags; otherwise returns zero. It does not
*       honor a FALSE Group Draw result as a reason to stop drawing tabs.
*       The event handler maps Press/Right/Toggle to next page, Left to
*       previous, WordLeft/LineStart to first and WordRight/LineEnd to last.
*       Clicking another tab selects its index. Handled changes return Eat,
*       other events zero, without superclass event delegation. Setters use
*       Group_Forward FALSE, which still permits notifications.
*
*   NOTES
*       Select pages through Group_ActivePage. Keep the index valid for both
*       children and labels. The constructor clamps only its private tab index,
*       not Group's stored page; later Layout copies the Group index without
*       validation. Invalid indices can lead to out-of-bounds old-tab access
*       during drawing. Child changes do not rebuild the title count or item
*       array.
*       Register_Columns controls tab rows; it is unrelated to Group_Columns.
*       Rows after the active tab row are placed below the content. Geometry and
*       counts use WORD fields without comprehensive overflow checks. Setup and
*       layout require a valid connected application, preferences and window.
*
*/
/****** Register.mui/MUIA_Register_Titles ************
*
*   NAME
*       MUIA_Register_Titles
*
*   FUNCTION
*       Provide the labels for the content pages, in child order. This attribute
*       is required at construction.
*
*   INPUTS
*       Pointer to STRPTR array; initialize and get. Non-NULL pointer to a
*       nonempty NULL-terminated array of valid strings.
*
*   NOTES
*       The array and strings are borrowed, not freed by Register. The getter
*       returns the original pointer. Setup parses each label into owned text
*       objects; Cleanup frees those objects, and a later Setup reads the
*       original array again. Keep the array and strings alive through disposal.
*       There is no Register setter or automatic rebuilding after editing
*       titles.
*
*   BUGS
*       The number of labels is stored in a WORD and is not checked against the
*       number of children. Missing or empty arrays fail construction, but
*       unterminated or excessively long arrays are not safely rejected. Setup
*       does not check parsed-text allocation failure.
*
*/
/****** Register.mui/MUIA_Register_Frame ************
*
*   NAME
*       MUIA_Register_Frame
*
*   FUNCTION
*       Store the requested frame flag and return it through the getter. Default
*       zero.
*
*   INPUTS
*       BOOL; initialize and get. The supplied value is stored without Boolean
*       normalization.
*
*   NOTES
*       In this implementation the stored flag is not consulted by drawing,
*       layout or setup. FALSE therefore does not suppress the register border.
*       This attribute differs from Area Frame and Group register-frame
*       title-child handling. There is no Register setter.
*
*/
/****** Register.mui/MUIA_Register_Columns ************
*
*   NAME
*       MUIA_Register_Columns
*
*   FUNCTION
*       Choose the number of tab columns. Default is the number of titles,
*       producing one row.
*
*   INPUTS
*       Integer initialization value, converted to WORD; no local setter or
*       getter.
*
*   NOTES
*       After WORD conversion, values at or below zero become one. Rows are the
*       ceiling of title count divided by columns. Values above the title count
*       are not capped and can leave unused tab positions. The active row
*       divides tabs above and below the content. This does not set
*       Group_Columns.
*
*   BUGS
*       Conversion and later spacing/geometry arithmetic are unchecked. Use a
*       positive representable count appropriate for the title set; an oversized
*       value is not a reliable range-error request.
*
*/

extern struct Library *MUIMasterBase;

#define INTERTAB 4
#define TEXTSPACING 4
#define REGISTERTAB_EXTRA_HEIGHT 7
#define REGISTER_FRAMEX 7
#define REGISTER_FRAMEBOTTOM 5
#define REGISTER_FRAMETOP 4

struct RegisterTabItem
{
    ZText *ztext;           /* ztext - valide between setup/cleanup */
    WORD x1, x2;            /* tab x input sensitive interval, relative to
                             * object's origin - valid between show/hide */
    WORD y1, y2;            /* tab y input sensitive interval -
                             * valid between setup/cleanup */
};

struct Register_DATA
{
    struct MUI_EventHandlerNode ehn;
    struct RegisterTabItem *items;
    char **labels;
    BOOL frame;
    WORD active;
    WORD numitems;
    WORD oldactive;
    WORD left;
    WORD top;
    WORD min_width;             /* object min width required */
    WORD def_width;             /* object def width required */
    WORD tab_height;            /* title height */
    WORD framewidth;
    WORD frameheight;
    WORD total_hspacing;
    WORD columns;               /* Number of register columns */
    WORD rows;                  /* Number of register rows */
};


/**************************************************************************
 Layout Tab Items
**************************************************************************/
/*
 * Compute tab hit rectangles in the owned item array from current size,
 * active row and tab height. Requires positive columns, valid item count
 * and setup/layout geometry. Rows after the active row move below content.
 * Uses unchecked WORD arithmetic; no allocation or error result.
 */
static void LayoutTabItems(Object *obj, struct Register_DATA *data)
{
    WORD extra_space;
    WORD fitwidth;
    WORD x = 0;
    WORD y = -data->tab_height;
    WORD item_width;            /* from vertical line left to v l right */
    int i;
    int tabs_on_bottom = 0;
    BOOL mui38 = ZUNE_APP_MUI38(obj);

    item_width = (_width(obj) - data->total_hspacing) / data->columns;
        //data->numitems;
    extra_space = (_width(obj) - data->total_hspacing) % data->columns;
        //data->numitems;

    D(bug("LayoutTabItems(0x%p) : width = %d, mwidth = %d, "
        "max item width = %d, remainder = %d\n",
        obj, _width(obj), _mwidth(obj), item_width, extra_space));

    for (i = 0; i < data->numitems; i++)
    {
        struct RegisterTabItem *ri = &data->items[i];

        if (i % data->columns == 0)
        {
            x = INTERTAB - 1;
            if (i > data->active && !tabs_on_bottom)
            {
                y = _height(obj) - muiAreaData(obj)->mad_InnerBottom;
                tabs_on_bottom = 1;
            }
            else
                y += data->tab_height;
        }

        ri->x1 = x;
        ri->x2 = ri->x1 + item_width - 1;
        /* the spare pixels widen the first tabs of a row; MUI 3.8's the
         * last ones (demopix: the Pages demo) */
        if (mui38 ? (i % data->columns) >= data->columns - extra_space
            : extra_space > 0)
        {
            ri->x2++;
            if (!mui38)
                extra_space--;
        }
        fitwidth = ri->x2 - ri->x1 + 1 - TEXTSPACING;
        x += fitwidth + TEXTSPACING + INTERTAB;

        ri->y1 = y;
        ri->y2 = y + data->tab_height - 1;
    }
}

/**************************************************************************
   Render one item
**************************************************************************/

/* A tab title's clip: a clip costs two InstallClipRegion (about 2 ms on
 * OS 3.1, and a page switch redraws two tabs), so a plain title that fits
 * the tab (a pixel to spare for MUI 3.8's places) is drawn without, as
 * Text does; TextLength leaves out a bold or italic overhang. (APTR)-1
 * when none is needed. */
static __attribute__((noinline)) APTR register_title_clip(Object *obj,
    ZText *zt, ULONG xw, ULONG tb)
{
    /* packed by twos (x and width, top and bottom): four arguments keep
     * the tab's own frame as it was */
    LONG x = (WORD)(xw >> 16), fitwidth = (WORD)xw;
    LONG top = (WORD)(tb >> 16), bottom = (WORD)tb;

    if (zt->nontext || (zt->styles & (FSF_BOLD | FSF_ITALIC))
        || (_font(obj)->tf_Style & FSF_ITALIC)
        || zt->width > fitwidth - 1
        || top + TEXTSPACING + zt->height - 1 > bottom)
        return MUI_AddClipping(muiRenderInfo(obj), x, top, fitwidth,
            bottom - top + 1);
    return (APTR)-1;
}


/* The MUI 4 picture calls, out of line, their arguments in registers and
 * the geometry worked out again here: the stock drawing's stack frames
 * stay as they are. */
#define REGPIC __attribute__((noinline, regparm(4)))

/* a tab's picture (mui4draw.c), over the tab RenderRegisterTabItem
 * cleared: the active tab is a pixel wider each side and taller */
static REGPIC void RegisterTabPic(Object *obj, struct Register_DATA *data,
    LONG item)
{
    const struct RegisterTabItem *ri = &data->items[item];
    WORD active = data->active == item;
    WORD top = _top(obj) + ri->y1 + (active ? 0 : 2);

    zune_mui4_pic_frame(obj, MUIV_Frame_RegisterTab, active,
        _left(obj) + ri->x1 - active, top, ri->x2 - ri->x1 + 1 + 2 * active,
        _top(obj) + ri->y2 - (active ? 2 : 1) - top + 1);
}

/* the row under the tab that was active: the page's backfill, which has
 * the page picture in it */
static REGPIC void RegisterPicLine(Object *obj, struct Register_DATA *data)
{
    const struct RegisterTabItem *ri = &data->items[data->oldactive];
    LONG left = _left(obj) + ri->x1 - 2;
    LONG top = _top(obj) + ri->y1 + data->tab_height - 1;

    DoMethod(obj, MUIM_DrawBackground, left, top, ri->x2 - ri->x1 + 5, 1,
        left, top, 0);
}

/*
 * Render one tab and its parsed text using live RastPort, pens and item
 * geometry. Caller must provide an in-range index and valid setup text;
 * although a range test exists, the item pointer is formed before it.
 * Temporary clipping is paired with removal. Mutates drawing state; returns
 * no status.
 */
static void RenderRegisterTabItem(struct IClass *cl, Object *obj,
    WORD item)
{
    struct Register_DATA *data = INST_DATA(cl, obj);
    struct RegisterTabItem *ri = &data->items[item];
    WORD x;
    WORD top_item_bar_y;
    WORD bottom_item_bar_y;
    WORD left_item_bar_x;
    WORD right_item_bar_x;
    WORD item_bar_width;
    WORD item_bg_height;
    WORD fitwidth;
    BOOL mui38 = ZUNE_APP_MUI38(obj);

    if ((item < 0) || (item >= data->numitems))
        return;

    if (data->active == item)
    {
        top_item_bar_y = _top(obj) + ri->y1;
        bottom_item_bar_y = _top(obj) + ri->y2 - 2;
        left_item_bar_x = _left(obj) + ri->x1 - 1;
        right_item_bar_x = _left(obj) + ri->x2 + 1;
        item_bg_height = data->tab_height;
        item_bar_width = right_item_bar_x - left_item_bar_x + 1;
        /* fill tab with register background */
        DoMethod(obj, MUIM_DrawBackground, left_item_bar_x,
            top_item_bar_y + 4, item_bar_width, item_bg_height - 4,
            left_item_bar_x, top_item_bar_y + 4, 0);
        DoMethod(obj, MUIM_DrawBackground, left_item_bar_x + 2,
            top_item_bar_y + 2, item_bar_width - (2 * 2), 2,
            left_item_bar_x + 2, top_item_bar_y + 2, 0);
        DoMethod(obj, MUIM_DrawBackground, left_item_bar_x + 4,
            top_item_bar_y + 1, item_bar_width - (2 * 4), 1,
            left_item_bar_x + 4, top_item_bar_y + 1, 0);
    }
    else
    {
        top_item_bar_y = _top(obj) + ri->y1 + 2;
        bottom_item_bar_y = _top(obj) + ri->y2 - 1;
        left_item_bar_x = _left(obj) + ri->x1;
        right_item_bar_x = _left(obj) + ri->x2;
        item_bg_height = data->tab_height - 3;
        item_bar_width = right_item_bar_x - left_item_bar_x + 1;
        SetAPen(_rp(obj), _pens(obj)[MPEN_BACKGROUND]);
        RectFill(_rp(obj), left_item_bar_x, top_item_bar_y + 4,
            right_item_bar_x, bottom_item_bar_y);
        RectFill(_rp(obj), left_item_bar_x + 2, top_item_bar_y + 2,
            right_item_bar_x - 2, top_item_bar_y + 3);
        RectFill(_rp(obj), left_item_bar_x + 4, top_item_bar_y + 1,
            right_item_bar_x - 4, top_item_bar_y + 1);
    }

    /* top horiz bar */
    SetAPen(_rp(obj), _pens(obj)[MPEN_SHINE]);
    RectFill(_rp(obj), left_item_bar_x + 4, top_item_bar_y,
        right_item_bar_x - 4, top_item_bar_y);
    /* left vert bar */
    RectFill(_rp(obj), left_item_bar_x, top_item_bar_y + 4, left_item_bar_x,
        bottom_item_bar_y);
    WritePixel(_rp(obj), left_item_bar_x + 1, top_item_bar_y + 3);
    WritePixel(_rp(obj), left_item_bar_x + 1, top_item_bar_y + 2);
    WritePixel(_rp(obj), left_item_bar_x + 2, top_item_bar_y + 1);
    WritePixel(_rp(obj), left_item_bar_x + 3, top_item_bar_y + 1);
    SetAPen(_rp(obj), _pens(obj)[MPEN_HALFSHINE]);
    WritePixel(_rp(obj), left_item_bar_x + 3, top_item_bar_y);
    WritePixel(_rp(obj), left_item_bar_x + 4, top_item_bar_y + 1);
    WritePixel(_rp(obj), left_item_bar_x + 2, top_item_bar_y + 2);
    WritePixel(_rp(obj), left_item_bar_x + 3, top_item_bar_y + 2);
    WritePixel(_rp(obj), left_item_bar_x + 2, top_item_bar_y + 3);
    WritePixel(_rp(obj), left_item_bar_x, top_item_bar_y + 3);
    WritePixel(_rp(obj), left_item_bar_x + 1, top_item_bar_y + 4);

    if (data->active == item)
    {
        /* bottom horiz bar */
        SetAPen(_rp(obj), _pens(obj)[MPEN_SHINE]);
        WritePixel(_rp(obj), left_item_bar_x - 1, bottom_item_bar_y + 1);
        SetAPen(_rp(obj), _pens(obj)[MPEN_SHADOW]);
        WritePixel(_rp(obj), right_item_bar_x + 1, bottom_item_bar_y + 1);
        DoMethod(obj, MUIM_DrawBackground, left_item_bar_x - 1,
            bottom_item_bar_y + 2, item_bar_width + (2 * 1), 1,
            left_item_bar_x - 1, bottom_item_bar_y + 2, 0);

    }
    /* right vert bar */
    SetAPen(_rp(obj), _pens(obj)[MPEN_SHADOW]);
    WritePixel(_rp(obj), right_item_bar_x - 1, top_item_bar_y + 2);
    RectFill(_rp(obj), right_item_bar_x, top_item_bar_y + 4,
        right_item_bar_x, bottom_item_bar_y);
    /* MUI 3.8 rounds the right corner off in the fill pen (demopix: the
     * Pages demo, blue on the 4-colour Workbench) */
    SetAPen(_rp(obj), _pens(obj)[mui38 ? MPEN_FILL : MPEN_HALFSHADOW]);
    WritePixel(_rp(obj), right_item_bar_x - 2, top_item_bar_y + 1);
    WritePixel(_rp(obj), right_item_bar_x - 1, top_item_bar_y + 3);
    WritePixel(_rp(obj), right_item_bar_x, top_item_bar_y + 3);
    SetAPen(_rp(obj), _pens(obj)[MPEN_BACKGROUND]);
    WritePixel(_rp(obj), right_item_bar_x - 3, top_item_bar_y + 1);

    /* MUI 4 tab picture, the active tab's in its second state: the module
     * (mui4draw.c) */
    if (muiRenderInfo(obj)->mri_Flags & MRIF_PICFRAMES)
        RegisterTabPic(obj, data, item);

    /* text */
    fitwidth = item_bar_width - TEXTSPACING;
    x = left_item_bar_x + TEXTSPACING / 2;
    APTR clip = register_title_clip(obj, ri->ztext,
        ((ULONG)x << 16) | (UWORD)fitwidth,
        ((ULONG)top_item_bar_y << 16) | (UWORD)bottom_item_bar_y);

    SetAPen(_rp(obj), _pens(obj)[MPEN_TEXT]);
    /* MUI 3.8 centres the title on the tab's own width (a pixel left of
     * MUI 3.9's place) and sets the active tab's a row lower */
    zune_text_draw(ri->ztext, obj, x, x + fitwidth - (mui38 ? 1 : 0),
        top_item_bar_y + TEXTSPACING - 1
        + (mui38 && data->active == item ? 1 : 0));

    if (clip != (APTR)-1)
        MUI_RemoveClipping(muiRenderInfo(obj), clip);
}

/**************************************************************************
   Render tab bar
**************************************************************************/
/*
 * Paint tab background/border and all tabs, or active/old tabs for a same-
 * row update. Requires valid active and oldactive indices, nonzero columns
 * and drawable setup state. The old-item access is unchecked. No allocation
 * ownership transfer or error result; drawing state is changed.
 */
static void RenderRegisterTab(struct IClass *cl, Object *obj, ULONG flags)
{
    struct Register_DATA *data = INST_DATA(cl, obj);

/*
 * Erase / prepare for drawing
 */
    if (flags & MADF_DRAWOBJECT)
    {
        DoMethod(obj, MUIM_DrawParentBackground, data->left, data->top,
            data->framewidth, data->tab_height - 1, data->left, data->top,
            0);
    }
    else
    {
        /* draw parent bg over oldactive */
        IPTR method;
        WORD old_left, old_top, old_width, old_height;
        struct RegisterTabItem *ri = &data->items[data->oldactive];
        if (data->oldactive >= data->columns)
            method = MUIM_DrawBackground;
        else
            method = MUIM_DrawParentBackground;

        old_left = _left(obj) + ri->x1 - 2;
        old_top = _top(obj) + ri->y1;
        old_width = ri->x2 - ri->x1 + 5;
        old_height = data->tab_height - 1;
        DoMethod(obj, method, old_left, old_top,
            old_width, old_height, old_left, old_top, 0);
        SetDrMd(_rp(obj), JAM1);
        SetAPen(_rp(obj), _pens(obj)[MPEN_SHINE]);
        /* the line under the erased tab, as wide as the erase: one pixel
         * more painted the frame's shadow corner when the last tab of a
         * row had been the active one (pagepix: MUI 3.8 gives the
         * opening's pixels back) */
        /* a MUI 4 page picture has that line in it: the backfill */
        if (muiRenderInfo(obj)->mri_Flags & MRIF_REGISTERPIC)
            RegisterPicLine(obj, data);
        else
            RectFill(_rp(obj), old_left, old_top + old_height,
                old_left + old_width - 1, old_top + old_height);
    }

    SetDrMd(_rp(obj), JAM1);
    SetAPen(_rp(obj), _pens(obj)[MPEN_SHINE]);
    SetFont(_rp(obj), _font(obj));
    SetSoftStyle(_rp(obj), FS_NORMAL, AskSoftStyle(_rp(obj)));


/*
 * Draw new graphics
 */
    /* register frame */
    if (flags & MADF_DRAWOBJECT
        || (data->active / data->columns !=
            data->oldactive / data->columns))
    {
        int i, y, tabs_on_bottom = 0;

        /* MUI 3.8 doubles the page frame's sides with thick frames, as
         * a group frame's (demopix: the Pages demo) */
        WORD side = !(muiRenderInfo(obj)->mri_Flags & MUIMRI_THINFRAMES)
            && ZUNE_APP_MUI38(obj) ? 1 : 0;

        /* a MUI 4 page picture is the page's backfill instead */
        if (muiRenderInfo(obj)->mri_Flags & MRIF_REGISTERPIC)
            goto tabs;

        SetAPen(_rp(obj), _pens(obj)[MPEN_SHINE]);

        RectFill(_rp(obj), data->left,
            data->top + data->tab_height - 1,
            data->left,
            data->top + data->tab_height + data->frameheight - 1);
        if (side)
            RectFill(_rp(obj), data->left + 1, data->top + data->tab_height,
                data->left + 1,
                data->top + data->tab_height + data->frameheight - 2);

        y = data->top + data->tab_height - 1;

        for (i = 0; i < data->rows; i++)
        {
            if (!tabs_on_bottom && (i > data->active / data->columns))
            {
                y = _bottom(obj) - muiAreaData(obj)->mad_InnerBottom +
                    data->tab_height;
                tabs_on_bottom = 1;
            }

            RectFill(_rp(obj), data->left + 1, y,
                data->left + data->framewidth - 2, y);
            y += data->tab_height;
        }

        SetAPen(_rp(obj), _pens(obj)[MPEN_SHADOW]);

        RectFill(_rp(obj), data->left + data->framewidth - 1,
            data->top + data->tab_height - 1,
            data->left + data->framewidth - 1,
            data->top + data->tab_height + data->frameheight - 1);
        if (side)
            RectFill(_rp(obj), data->left + data->framewidth - 2,
                data->top + data->tab_height,
                data->left + data->framewidth - 2,
                data->top + data->tab_height + data->frameheight - 2);

        RectFill(_rp(obj), data->left + 1,
            data->top + data->tab_height + data->frameheight - 1,
            data->left + data->framewidth - 2,
            data->top + data->tab_height + data->frameheight - 1);
    tabs:
        for (i = 0; i < data->numitems; i++)
        {
            RenderRegisterTabItem(cl, obj, i);
        }
    }
    else
    {
        /* If active register has been changed and is on same row we simply draw both registers only */
        RenderRegisterTabItem(cl, obj, data->active);
        RenderRegisterTabItem(cl, obj, data->oldactive);
    }

}

/**************************************************************************
 Set the coordinates
**************************************************************************/
/*
 * Write Area inner margins from title row positions and the application
 * Group-frame preferences. Requires connected preferences, positive columns
 * and valid active index. Mutates Area state with unchecked arithmetic; no
 * return value or allocation.
 */
static void SetHardCoord(Object *obj, struct Register_DATA *data)
{
    struct MUI_AreaData *adata = muiAreaData(obj);
    const struct MUI_FrameSpec_intern *frame;
    WORD thick;

    //adata->mad_InnerLeft = REGISTER_FRAMEX;
    //adata->mad_InnerTop = data->tab_height
    //    * (1 + data->active/data->columns) + REGISTER_FRAMETOP;
    //adata->mad_InnerRight = REGISTER_FRAMEX;
    //adata->mad_InnerBottom = data->tab_height
    //    * (data->rows - 1 - data->active/data->columns)
    //    +  REGISTER_FRAMEBOTTOM;

    static const struct MUI_FrameSpec_intern noinner;   /* all zero */

    frame = &muiGlobalInfo(obj)->mgi_Prefs->frames[MUIV_Frame_Group];
    /* MUI 3.8 drops the frame's inner spacing in the later stages of
     * fitting a window into the screen (as Area does for other frames):
     * measured with NFS-GUI 1.1 on a 640x256 screen, its Register
     * 354x179 around a 350x163 page there (Zune: 362x187, and the window
     * 3 pixels too tall for the screen) */
    if (muiRenderInfo(obj)->mri_Fallback >= FALLBACK_NOINNER)
        frame = &noinner;

    /* MUI 3.8 (measured): one pixel more beside the pages with thick
     * frames (6 against 5 with the default 4 pixel group spacing) */
    thick = !(muiRenderInfo(obj)->mri_Flags & MUIMRI_THINFRAMES);
    adata->mad_InnerLeft = frame->innerLeft + 1 + thick;
    adata->mad_InnerTop =
        data->tab_height * (1 + data->active / data->columns) +
        frame->innerTop;
    adata->mad_InnerRight = frame->innerRight + 1 + thick;
    adata->mad_InnerBottom =
        data->tab_height * (data->rows - 1 - data->active / data->columns)
        + frame->innerBottom + 1;
/*      D(bug("Hardcoord %p top=%ld bottom=%ld\n",
            obj, adata->mad_HardITop, adata->mad_HardIBottom)); */
}

/*
 * Prepend page-mode/background defaults and construct Group, then borrow
 * required nonempty labels. Allocate an owned cleared tab array; clamp only
 * private active index, leaving Group page unchanged. Return object or NULL
 * after disposing partial state. Child/title count and WORD overflow are
 * not validated.
 */
IPTR Register__OM_NEW(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct Register_DATA *data;
    IPTR tmp = 0;

    obj =
        (Object *) DoSuperNewTags(cl, obj, NULL, MUIA_Group_PageMode, TRUE,
        MUIA_Background, MUII_RegisterBack, TAG_MORE,
        (IPTR) msg->ops_AttrList);
    if (!obj)
        return (IPTR) NULL;

    data = INST_DATA(cl, obj);

    data->frame = GetTagData(MUIA_Register_Frame, 0, msg->ops_AttrList);

    data->labels =
        (char **)GetTagData(MUIA_Register_Titles, 0, msg->ops_AttrList);

    if (!data->labels)
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return (IPTR) NULL;
    }

    for (data->numitems = 0; data->labels[data->numitems]; data->numitems++)
        ;

    if (data->numitems <= 0)
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return (IPTR) NULL;
    }

    data->columns =
        (WORD) GetTagData(MUIA_Register_Columns, data->numitems,
        msg->ops_AttrList);
    if (data->columns <= 0)
        data->columns = 1;
    data->rows = (data->numitems + data->columns - 1) / data->columns;

    get(obj, MUIA_Group_ActivePage, &tmp);
    data->active = (WORD) tmp;

    if (data->active < 0 || data->active >= data->numitems)
    {
        data->active = 0;
    }
    data->oldactive = data->active;

    data->items =
        (struct RegisterTabItem *)AllocVec(data->numitems *
        sizeof(struct RegisterTabItem), MEMF_PUBLIC | MEMF_CLEAR);

    if (!data->items)
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return (IPTR) NULL;
    }

    data->ehn.ehn_Events = IDCMP_MOUSEBUTTONS | IDCMP_RAWKEY;
    data->ehn.ehn_Priority = 0;
    data->ehn.ehn_Flags = MUI_EHF_GUIMODE;
    data->ehn.ehn_Object = obj;
    data->ehn.ehn_Class = cl;

    return (IPTR) obj;
}


/*
 * Write stored Frame or borrowed Titles pointer to caller storage and
 * return one; otherwise return Group getter result. Requires valid IPTR
 * storage. Frame is not normalized and neither result transfers ownership.
 */
IPTR Register__OM_GET(struct IClass *cl, Object *obj, struct opGet *msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);

#define STORE *(msg->opg_Storage)

    switch (msg->opg_AttrID)
    {
    case MUIA_Register_Frame:
        STORE = (IPTR) data->frame;
        return 1;

    case MUIA_Register_Titles:
        STORE = (IPTR) data->labels;
        return 1;
    }

    return DoSuperMethodA(cl, obj, (Msg) msg);
}


/*
 * Free the owned item array, then dispose Group and return its result.
 * Requires completed Cleanup for parsed texts and event handler; this
 * method does not release those resources itself. Borrowed labels are not
 * freed.
 */
IPTR Register__OM_DISPOSE(struct IClass *cl, Object *obj, Msg msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);

    if (data->items)
        FreeVec(data->items);

    return DoSuperMethodA(cl, obj, msg);
}

/*
 * Set up Group, choose title font, create owned parsed text per borrowed
 * label, set margins and register the event handler. Return FALSE on Group
 * failure, otherwise TRUE. Text allocation failures are unchecked;
 * nontruncating width calculation and later Cleanup can dereference NULL.
 * Requires connected application/window and labels still alive.
 */
IPTR Register__MUIM_Setup(struct IClass *cl, Object *obj,
    struct MUIP_Setup *msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);
    WORD i, h = 0;

    if (!DoSuperMethodA(cl, obj, (Msg) msg))
    {
        return FALSE;
    }

    _font(obj) = zune_font_get(obj, MUIV_Font_Title);

    h = 0;

    i = _font(obj)->tf_YSize + REGISTERTAB_EXTRA_HEIGHT;
    h = (i > h) ? i : h;

    data->tab_height = h;

    D(bug("Register_Setup : data->height=%d\n", data->tab_height));

    data->total_hspacing = (data->columns + 1) * INTERTAB - 2;
/*    D(bug("Register_AskMinMax : data->total_hspacing = %d\n",
          data->total_hspacing)); */

    /* a tab is 9 pixels wide at least: narrower, its lines cross */
    data->min_width = data->total_hspacing
        + MAX(data->total_hspacing * 2, 9 * data->columns);
    data->def_width = data->total_hspacing;

    for (i = 0; i < data->numitems; i++)
    {
        /* MUI 3.9 centres the titles on their tabs */
        data->items[i].ztext = zune_text_new("\33c", data->labels[i],
            ZTEXT_ARG_NONE, 0);
        if (!data->items[i].ztext)
        {
            /* out of memory: no Register (the widths, the draw and the
             * clicks all read every title) */
            while (i--)
            {
                zune_text_destroy(data->items[i].ztext);
                data->items[i].ztext = NULL;
            }
            DoSuperMethod(cl, obj, MUIM_Cleanup);
            return FALSE;
        }
        zune_text_get_bounds(data->items[i].ztext, obj);
    }

    if (!(muiGlobalInfo(obj)->mgi_Prefs->register_truncate_titles))
    {
        struct RastPort temprp;
        int i;
        WORD textpixmax;

        InitRastPort(&temprp);
        SetFont(&temprp, _font(obj));

        textpixmax = 0;
        for (i = 0; i < data->numitems; i++)
        {
            textpixmax = MAX(data->items[i].ztext->width, textpixmax);
        }
        data->def_width += (textpixmax + TEXTSPACING + 1) * data->numitems;
        data->def_width = MAX(data->min_width, data->def_width);
    }

    SetHardCoord(obj, data);
    muiAreaData(obj)->mad_Flags |=
        (MADF_INNERLEFT | MADF_INNERTOP | MADF_INNERRIGHT |
        MADF_INNERBOTTOM);

    /* MUI 4 page picture: drawn as the page's backfill, under the
     * children, with the tab row on top of it */
    if ((muiRenderInfo(obj)->mri_Flags & MRIF_REGISTERPIC)
        && !(muiAreaData(obj)->mad_Flags2 & MADF2_CUSTOMBACKFILL))
        muiAreaData(obj)->mad_Flags2 |=
            MADF2_CUSTOMBACKFILL | MADF2_PICBACKFILL;

    DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR) & data->ehn);

    return TRUE;
}

/*
 * Destroy each parsed text, clear its pointer and remove the window
 * handler, then return Group Cleanup result. Requires successful matching
 * Setup with non-NULL parsed text objects; text destroy has no NULL guard.
 * Does not free labels or item array.
 */
IPTR Register__MUIM_Cleanup(struct IClass *cl, Object *obj,
    struct MUIP_Cleanup *msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);
    int i;

    for (i = 0; i < data->numitems; i++)
    {
        zune_text_destroy(data->items[i].ztext);
        data->items[i].ztext = NULL;
    }

    if (muiAreaData(obj)->mad_Flags2 & MADF2_PICBACKFILL)
        muiAreaData(obj)->mad_Flags2 &=
            ~(MADF2_CUSTOMBACKFILL | MADF2_PICBACKFILL);

    DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR) & data->ehn);

    return DoSuperMethodA(cl, obj, (Msg) msg);
}

/*
 * Ask Group then raise widths to tab requirements and set MaxHeight to
 * MUI_MAXMAX. Requires writable MinMaxInfo and setup-derived tab
 * dimensions. Return TRUE regardless of superclass result; no ownership
 * transfer.
 */
IPTR Register__MUIM_AskMinMax(struct IClass *cl, Object *obj,
    struct MUIP_AskMinMax *msg)
{
    struct MUI_MinMax *mm;
    struct Register_DATA *data = INST_DATA(cl, obj);

    DoSuperMethodA(cl, obj, (Msg) msg);
    mm = msg->MinMaxInfo;   /* Area points the message at its own */
/*      D(bug("Register_AskMinMax1 : %ld, %ld, %ld\n", */
/*            mm->MinWidth, mm->DefWidth, */
/*            mm->MaxWidth)); */


/*      D(bug("Register_AskMinMax : spacings = %d, minw=%d, defw=%d, " */
/*          "mymin=%d, mydef=%d\n", */
/*          data->total_hspacing, mm->MinWidth, */
/*          mm->DefWidth, */
/*          data->min_width, data->def_width)); */

    mm->MinWidth =
        MAX(mm->MinWidth, data->min_width);
    /* MUI 3.8 (measured): a register group may always grow, also when
     * all its pages have fixed sizes (Archiver's settings), so its window
     * keeps a size gadget */
    mm->MaxWidth = MUI_MAXMAX;
    mm->DefWidth =
        MAX(mm->DefWidth, data->def_width);

/*      mm->MinHeight += data->tab_height; */
/*      mm->DefHeight += data->tab_height; */
    mm->MaxHeight = MUI_MAXMAX;

/*      D(bug("Register_AskMinMax %p : tabheight=%d, minh=%d\n", obj, */
/*          data->tab_height, */
/*          mm->MinHeight)); */

/*      D(bug("Register_AskMinMax2 : %ld, %ld, %ld\n", */
/*            mm->MinWidth, mm->DefWidth, */
/*            mm->MaxWidth)); */
    return TRUE;
}

/*
 * Read Group page into private WORD index without bounds checking, update
 * inner sizes, call Group layout and calculate tab geometry. Requires
 * setup, valid indices and positive columns. Return one regardless of
 * superclass outcome; oldactive records prior selection for redraw.
 */
IPTR Register__MUIM_Layout(struct IClass *cl, Object *obj,
    struct MUIP_Zune_Layout *msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);
    ULONG retval = 1;
    IPTR active = 0;

    get(obj, MUIA_Group_ActivePage, &active);

    if (active != data->active)
    {
        data->oldactive = data->active;
        data->active = active;
    }
    SetHardCoord(obj, data);
    DoMethod(obj, MUIM_UpdateInnerSizes);

    DoSuperMethodA(cl, obj, (Msg) msg);

    data->left = _left(obj);
    data->top = _top(obj);
    data->framewidth = _width(obj);
    data->frameheight = _height(obj) - data->tab_height;

    LayoutTabItems(obj, data);

/*    D(bug( */
/*    "Register_Layout : left=%d, top=%d / framewidth=%d, frameheight=%d\n", */
/*        data->left, data->top, data->framewidth, data->frameheight)); */

    return retval;
}

/*
 * Invoke Group Show and ignore its result, returning TRUE. Requires
 * matching setup/layout state; child visibility and lifecycle belong to
 * Group. No new resource ownership.
 */
IPTR Register__MUIM_Show(struct IClass *cl, Object *obj,
    struct MUIP_Show *msg)
{
/*    struct Register_DATA *data = INST_DATA(cl, obj);*/

    DoSuperMethodA(cl, obj, (Msg) msg);

/*    D(bug("Register_Show : left = %d, _left = %d, mleft = %d, \n", */
/*        data->left, _left(obj), _mleft(obj))) */

    return TRUE;
}

/*
 * Erase exposed tab-row strips when needed, invoke Group Draw, then render
 * tabs for full/update flags and save oldactive. Return zero without draw
 * flags, otherwise TRUE; Group failure is ignored. Requires drawable state
 * and valid indices; changing-state Group suppression does not itself
 * suppress this tab renderer.
 */
IPTR Register__MUIM_Draw(struct IClass *cl, Object *obj,
    struct MUIP_Draw *msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);

    /* Before all the current page is drawn erase the part of the area covered
     * by tabs which is not erased (between _left(obj) and _mleft(obj) and
     * so on */
    if (data->oldactive != data->active && (msg->flags & MADF_DRAWUPDATE)
        && (data->active / data->columns !=
            data->oldactive / data->columns))
    {
        int left, top, width, height;

        left = _mright(obj) + 1;
        top = _mtop(obj);
        width = _right(obj) - left;     /* +1 - 1 */
        height = _mheight(obj);

        DoMethod(obj, MUIM_DrawBackground, left, top, width, height, left,
            top, 0);

        left = _left(obj) + 1;
            /* +1 because the register frame shouldn't be ereased */
        width = _mleft(obj) - left;     /* + 1 - 1 */

        DoMethod(obj, MUIM_DrawBackground, left, top, width, height, left,
            top, 0);

        top = _top(obj) + data->tab_height;
        height = _mtop(obj) - top;      /* + 1 - 1 */
        width = _width(obj) - 2;

        if (height > 0 && width > 0)
            DoMethod(obj, MUIM_DrawBackground, left, top, width, height,
                left, top, 0);

        top = _mbottom(obj);
        height = _bottom(obj) - top;    /* + 1 - 1 */

        if (height > 0 && width > 0)
            DoMethod(obj, MUIM_DrawBackground, left, top, width, height,
                left, top, 0);
    }

    DoSuperMethodA(cl, obj, (Msg) msg);

/*      D(bug("Register_Draw : flags = %d\n", msg->flags)); */
    if (!(msg->flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE)))
        return (0);

    RenderRegisterTab(cl, obj, msg->flags);

    data->oldactive = data->active;
    return TRUE;
}

/*
 * Translate supported MUI keys and clicks on a different tab into
 * Group_ActivePage setters with child forwarding disabled. Notifications
 * remain enabled. Return Eat for those selections, zero otherwise; do not
 * delegate events to Group. Requires valid hit boxes, page/title
 * correspondence and borrowed event message.
 */
/*
 * Backfill: the ordinary background, then a MUI 4 page picture
 * (mui4draw.c). Out of line: the dispatcher's frame stays.
 */
static __attribute__((noinline)) IPTR Register__MUIM_CustomBackfill(
    struct IClass *cl, Object *obj, struct MUIP_CustomBackfill *msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);
    IPTR res = DoSuperMethodA(cl, obj, (Msg) msg);

    if (muiRenderInfo(obj)->mri_Flags & MRIF_REGISTERPIC)
        zune_mui4_register_backfill(obj, msg,
            _top(obj) + data->tab_height - 1);
    return res;
}

IPTR Register__MUIM_HandleEvent(struct IClass *cl, Object *obj,
    struct MUIP_HandleEvent *msg)
{
    struct Register_DATA *data = INST_DATA(cl, obj);
    WORD i, x, y;

    if (msg->muikey != MUIKEY_NONE)
    {
        switch (msg->muikey)
        {
        case MUIKEY_PRESS:
        case MUIKEY_RIGHT:
        case MUIKEY_TOGGLE:
            nfset(obj, MUIA_Group_ActivePage, MUIV_Group_ActivePage_Next);
            return MUI_EventHandlerRC_Eat;

        case MUIKEY_LEFT:
            nfset(obj, MUIA_Group_ActivePage, MUIV_Group_ActivePage_Prev);
            return MUI_EventHandlerRC_Eat;

        case MUIKEY_WORDLEFT:
        case MUIKEY_LINESTART:
            nfset(obj, MUIA_Group_ActivePage, MUIV_Group_ActivePage_First);
            return MUI_EventHandlerRC_Eat;

        case MUIKEY_WORDRIGHT:
        case MUIKEY_LINEEND:
            nfset(obj, MUIA_Group_ActivePage, MUIV_Group_ActivePage_Last);
            return MUI_EventHandlerRC_Eat;

        }
    }

    if (msg->imsg)
    {
        if ((msg->imsg->Class == IDCMP_MOUSEBUTTONS) &&
            (msg->imsg->Code == SELECTDOWN))
        {
            x = msg->imsg->MouseX - data->left;
            y = msg->imsg->MouseY - data->top;

/*            D(bug("Register_HandleEvent : %d,%d,%d -- %d,%d,%d\n", */
/*                0, x, _width(obj), 0, y, data->tab_height)); */
            if (_between(0, x, _width(obj)))
            {
/*                  D(bug("Register_HandleEvent : in tab, %d,%d\n", x, y)); */
                for (i = 0; i < data->numitems; i++)
                {
                    if (_between(data->items[i].x1, x, data->items[i].x2) &&
                        _between(data->items[i].y1, y, data->items[i].y2))
                    {
                        if (data->active != i)
                        {
                            nfset(obj, MUIA_Group_ActivePage, i);
                            return MUI_EventHandlerRC_Eat;
                        }
                        break;
                    }
                }
            }
        }
    }

    return 0;
}


/*
 * Dispatch explicit Register lifecycle, getter, layout, draw and event
 * overrides; send other messages to Group unchanged. Return selected
 * handler result. Requires valid class/object and ABI-correct message; no
 * additional ownership.
 */
BOOPSI_DISPATCHER(IPTR, Register_Dispatcher, cl, obj, msg)
{
    switch (msg->MethodID)
    {
    case OM_NEW:
        return Register__OM_NEW(cl, obj, (struct opSet *)msg);
    case OM_GET:
        return Register__OM_GET(cl, obj, (struct opGet *)msg);
    case OM_DISPOSE:
        return Register__OM_DISPOSE(cl, obj, msg);
    case MUIM_Setup:
        return Register__MUIM_Setup(cl, obj, (struct MUIP_Setup *)msg);
    case MUIM_Cleanup:
        return Register__MUIM_Cleanup(cl, obj, (struct MUIP_Cleanup *)msg);
    case MUIM_AskMinMax:
        return Register__MUIM_AskMinMax(cl, obj,
            (struct MUIP_AskMinMax *)msg);
    case MUIM_Zune_Layout:
        return Register__MUIM_Layout(cl, obj, (struct MUIP_Zune_Layout *)msg);
    case MUIM_Show:
        return Register__MUIM_Show(cl, obj, (struct MUIP_Show *)msg);
    case MUIM_Draw:
        return Register__MUIM_Draw(cl, obj, (struct MUIP_Draw *)msg);
    case MUIM_HandleEvent:
        return Register__MUIM_HandleEvent(cl, obj,
            (struct MUIP_HandleEvent *)msg);
    case MUIM_CustomBackfill:
        return Register__MUIM_CustomBackfill(cl, obj,
            (struct MUIP_CustomBackfill *)msg);
    default:
        return DoSuperMethodA(cl, obj, msg);
    }
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Register_desc =
{
    MUIC_Register,
    MUIC_Group,
    sizeof(struct Register_DATA),
    (void *) Register_Dispatcher
};
