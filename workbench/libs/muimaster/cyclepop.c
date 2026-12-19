/* Cycle's popup (classes/cycle.c), in the cycle module (Zcycle.mui,
 * modules.h): loaded the first time a popup opens. The popup's state is a
 * block of its own (struct CyclePopup), made when it opens and freed when
 * it closes, so a Cycle object carries one pointer for it. */

#include <graphics/gfx.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "imspec.h"
#include "muimaster_intern.h"
#include "support.h"
#include "prefs.h"
#include "textengine.h"
#include "frame.h"
#include "modules.h"
#include "classes/cycle_private.h"

extern struct Library *MUIMasterBase;

#define POPITEM_EXTRAWIDTH 4
#define POPITEM_EXTRAHEIGHT 2

/* The handler gets mouse moves only while the popup is open */
static void cp_mousemoves(Object *obj, struct MUI_CycleData *data, BOOL on)
{
    DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR) & data->ehn);
    if (on)
        data->ehn.ehn_Events |= IDCMP_MOUSEMOVE;
    else
        data->ehn.ehn_Events &= ~IDCMP_MOUSEMOVE;
    DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR) & data->ehn);
}

/* Close the popup and free what it holds: its window, background, art and
 * the entries' texts (consecutive children's UserData, up to the first
 * without one), then the block */
static void zmod_cycle_close(Object *obj, struct MUI_CycleData *data)
{
    struct CyclePopup *pop = data->pop;
    struct MinList *childlist = NULL;
    Object *child, *cstate;

    if (!pop)
        return;
    if (pop->popwin)
        CloseWindow(pop->popwin);
    if (pop->popbg)
    {
        zune_imspec_hide(pop->popbg);
        zune_imspec_cleanup(pop->popbg);
    }
    if (pop->art)
        pop->m4->menu_close(pop->art);

    get(data->pageobj, MUIA_Group_ChildList, &childlist);
    cstate = (Object *) childlist->mlh_Head;
    while ((child = NextObject(&cstate)))
    {
        ZText *text = NULL;

        get(child, MUIA_UserData, &text);
        if (!text)
            break;
        zune_text_destroy(text);
        set(child, MUIA_UserData, 0);
    }

    if (data->ehn.ehn_Events & IDCMP_MOUSEMOVE)
        cp_mousemoves(obj, data, FALSE);
    data->pop = NULL;
    FreeVec(pop);
}

/* Draw entry which of the open popup */
static void RenderPopupItem(Object *obj, struct MUI_CycleData *data,
    WORD which)
{
    struct CyclePopup *pop = data->pop;
    struct RastPort *rp = pop->popwin->RPort;
    struct MinList *childlist = NULL;
    struct RastPort *saverp;
    Object *child, *cstate;
    ZText *text = NULL;
    WORD x1, y1, x2, y2, i = which;

    get(data->pageobj, MUIA_Group_ChildList, &childlist);
    cstate = (Object *) childlist->mlh_Head;

    while ((child = NextObject(&cstate)) && i--)
    {
    }

    if (!child)
        return;

    get(child, MUIA_UserData, &text);
    if (!text)
        return;                 /* paranoia */

    saverp = _rp(obj);
    _rp(obj) = rp;

    x1 = pop->offx;
    x2 = x1 + pop->itemwidth - 1;
    y1 = pop->offy + which * pop->itemheight;
    y2 = y1 + pop->itemheight - 1;

    if (pop->art)
        /* the menu background, or the highlighted entry's */
        pop->m4->menu_draw(pop->art, rp, which == pop->active, x1, y1,
            pop->itemwidth, pop->itemheight);
    else if (which == pop->active)
    {
        WORD off = 0;

        if (muiGlobalInfo(obj)->mgi_Prefs->cycle_menu_recessed_entries)
        {
            SetAPen(rp, _pens(obj)[MPEN_SHADOW]);
            RectFill(rp, x1, y1, x1, y2);
            RectFill(rp, x1 + 1, y1, x2 - 1, y1);
            SetAPen(rp, _pens(obj)[MPEN_SHINE]);
            RectFill(rp, x2, y1, x2, y2);
            RectFill(rp, x1 + 1, y2, x2 - 1, y2);

            off = 1;
        }

        SetAPen(rp, _pens(obj)[MPEN_FILL]);
        RectFill(rp, x1 + off, y1 + off, x2 - off, y2 - off);
    }
    else
    {
        zune_frame_bg_box(muiRenderInfo(obj), pop->popbg, 0, x1, y1,
            x2 - x1 + 1, y2 - y1 + 1);
    }

    SetAPen(rp, _pens(obj)[MPEN_TEXT]);
    /* the art's highlighted entry: text in the screen's FILLTEXTPEN, as
     * menu.c draws a highlighted item */
    if (pop->art && which == pop->active)
        SetAPen(rp, _dri(obj)->dri_Pens[FILLTEXTPEN]);

    y1 += POPITEM_EXTRAHEIGHT / 2;
    if (muiGlobalInfo(obj)->mgi_Prefs->cycle_menu_recessed_entries)
    {
        y1++;
    }

    zune_text_draw(text, obj, x1, x2, y1);

    _rp(obj) = saverp;
}

/*
 * Draw the open popup's frame, background and entries (MakePopupWin, or a
 * band of rows at a time when the settings' popup speed rolls it out).
 */
static void DrawPopup(Object *obj, struct MUI_CycleData *data)
{
    struct CyclePopup *pop = data->pop;
    struct Window *win = pop->popwin;
    const struct ZuneFrameGfx *zframe = zune_zframe_get(obj,
        &muiGlobalInfo(obj)->mgi_Prefs->frames[MUIV_Frame_PopUp]);
    struct MinList *childlist = NULL;
    struct RastPort *rp, *saverp;
    Object *child, *cstate;
    WORD x, y, winw = win->Width, winh = win->Height;

    get(data->pageobj, MUIA_Group_ChildList, &childlist);
    rp = win->RPort;

    saverp = _rp(obj);
    _rp(obj) = rp;
    /* a rounded frame draws 1 pixel of 2 in its band: the round frame
     * module puts the background under it (the window has no backfill) */
    if (!zframe->border_radius || !zune_round_popup(obj, zframe,
        pop->popbg, 0, pop->art, winw, winh))
        ZFRAME_DRAW(zframe, NULL, muiRenderInfo(obj), 0, 0, winw, winh);
    zune_frame_bg_box(muiRenderInfo(obj), pop->popbg, 0, zframe->ileft,
        zframe->itop, winw - zframe->ileft - zframe->iright,
        winh - zframe->itop - zframe->ibottom);
    /* the art over the stock background: the background and the picture
     * frame, or without one the background inside the popup frame */
    if (pop->art && !pop->m4->menu_draw(pop->art, rp, 2, 0, 0, winw, winh))
        pop->m4->menu_draw(pop->art, rp, 0, zframe->ileft, zframe->itop,
            winw - zframe->ileft - zframe->iright,
            winh - zframe->itop - zframe->ibottom);

    x = pop->offx;
    y = pop->offy + POPITEM_EXTRAHEIGHT / 2;

    if (muiGlobalInfo(obj)->mgi_Prefs->cycle_menu_recessed_entries)
    {
        y++;
    }

    cstate = (Object *) childlist->mlh_Head;
    while ((child = NextObject(&cstate)))
    {
        ZText *text = NULL;

        get(child, MUIA_UserData, &text);

        SetAPen(rp, _pens(obj)[MPEN_TEXT]);
        if (text)               /* paranoia */
        {
            zune_text_draw(text, obj, x, x + pop->itemwidth - 1, y);
        }

        y += pop->itemheight;
    }

    _rp(obj) = saverp;
}

/*
 * Build popup text/background and nonactivating screen window. FALSE for
 * a popup larger than the screen or on a failure (the caller closes).
 */
static BOOL MakePopupWin(Object *obj, struct MUI_CycleData *data)
{
    struct CyclePopup *pop = data->pop;
    struct ZunePrefsNew *prefs = muiGlobalInfo(obj)->mgi_Prefs;
    const struct ZuneFrameGfx *zframe;
    struct MinList *childlist = NULL;
    Object *child, *cstate;
    WORD winx, winy, winw, winh, i;

    get(data->pageobj, MUIA_Group_ChildList, &childlist);
    cstate = (Object *) childlist->mlh_Head;
    while ((child = NextObject(&cstate)))
    {
        set(child, MUIA_UserData, 0);
    }

    pop->itemwidth = _width(data->pageobj) + POPITEM_EXTRAWIDTH;
    pop->itemheight = _height(data->pageobj) + POPITEM_EXTRAHEIGHT;

    if (prefs->cycle_menu_recessed_entries)
    {
        pop->itemwidth += 2;
        pop->itemheight += 2;
    }

    zframe = zune_zframe_get(obj, &prefs->frames[MUIV_Frame_PopUp]);

    pop->offx = prefs->frames[MUIV_Frame_PopUp].innerLeft + zframe->ileft;
    pop->offy = prefs->frames[MUIV_Frame_PopUp].innerTop + zframe->itop;

    winw = pop->itemwidth + pop->offx +
        prefs->frames[MUIV_Frame_PopUp].innerRight + zframe->iright;

    winh = pop->itemheight * data->entries_num + pop->offy +
        prefs->frames[MUIV_Frame_PopUp].innerBottom + zframe->ibottom;

    if ((winw > _screen(obj)->Width) || (winh > _screen(obj)->Height))
    {
        return FALSE;
    }

    i = 0;
    cstate = (Object *) childlist->mlh_Head;
    while ((child = NextObject(&cstate)))
    {
        ZText *text;

        /* i counts the texts made: a failure on the last entry too
         * leaves i short of entries_num */
        text = zune_text_new("\33c", data->entries[i], ZTEXT_ARG_NONE, 0);
        if (!text)
            break;
        i++;

        zune_text_get_bounds(text, obj);
        set(child, MUIA_UserData, (IPTR) text);
    }

    if (i != data->entries_num)
        return FALSE;

    pop->popbg = zune_imspec_setup(MUII_PopupBack, muiRenderInfo(obj));
    if (pop->popbg)
        zune_imspec_show(pop->popbg, obj);
    /* MUI 4 settings: the theme's menu art (mui4draw.c); without the
     * module or the art the popup keeps the stock look */
    if (prefs->mui4_draw && pop->m4)
        pop->art = pop->m4->menu_open(_window(obj));

    winx = _window(obj)->LeftEdge + _mleft(data->pageobj) -
        pop->offx - POPITEM_EXTRAWIDTH / 2;

    if (prefs->cycle_menu_position == CYCLE_MENU_POSITION_BELOW)
    {
        winy = _window(obj)->TopEdge + _bottom(obj) + 1;
    }
    else
    {
        winy =
            _window(obj)->TopEdge + _mtop(data->pageobj) -
            pop->offy - POPITEM_EXTRAHEIGHT / 2 -
            data->entries_active * pop->itemheight;
    }

    pop->popwin =
        OpenWindowTags(NULL, WA_CustomScreen, (IPTR) _screen(obj), WA_Left,
        winx, WA_Top, winy, WA_Width, winw, WA_Height, winh, WA_AutoAdjust,
        TRUE, WA_Borderless, TRUE, WA_Activate, FALSE, WA_BackFill,
        (IPTR) LAYERS_NOBACKFILL, TAG_DONE);

    if (!pop->popwin)
        return FALSE;

    /* The settings' popup speed (Cycles page): MUI 3.8 rolls its popup
     * out from the top in about speed * height / 400 frames (measured
     * with tests/lean/setleft.c and mpress: at 50 a 58-row popup's last
     * row showed after 7 frames, at 10 after 2; 0, the default, at once) */
    i = (UWORD)(prefs->cycle_menu_speed * winh) / (UWORD)400;
    if (i < 2 || !zune_popup_rollout(pop->popwin, i,
            (void (*)(Object *, APTR))DrawPopup, obj, data))
        DrawPopup(obj, data);

    return TRUE;
}

/* The entry under the pointer highlighted; Eat */
static IPTR cp_track(Object *obj, struct MUI_CycleData *data)
{
    struct CyclePopup *pop = data->pop;
    WORD x = pop->popwin->MouseX;
    WORD y = pop->popwin->MouseY - pop->offy;
    WORD newactive = -1;

    if ((x >= 0) && (y >= 0) && (x < pop->popwin->Width)
        && (y < pop->itemheight * data->entries_num))
    {
        newactive = y / pop->itemheight;
    }

    if (newactive != pop->active)
    {
        WORD oldactive = pop->active;

        pop->active = newactive;
        if (oldactive != -1)
            RenderPopupItem(obj, data, oldactive);
        if (newactive != -1)
            RenderPopupItem(obj, data, newactive);
    }
    return MUI_EventHandlerRC_Eat;
}

/* Open the popup (TRUE) and, opened by a click (imsg), highlight the
 * entry under the pointer. m4: the library's MUI 4 drawing module, or
 * NULL. */
static BOOL zmod_cycle_open(Object *obj, struct MUI_CycleData *data,
    struct IntuiMessage *imsg, const struct ZuneMui4drawModule *m4)
{
    if (!(data->pop = AllocVec(sizeof(struct CyclePopup), MEMF_CLEAR)))
        return FALSE;
    data->pop->m4 = m4;
    data->pop->active = -1;
    if (!MakePopupWin(obj, data))
    {
        zmod_cycle_close(obj, data);
        return FALSE;
    }
    cp_mousemoves(obj, data, TRUE);
    if (imsg)
        cp_track(obj, data);
    return TRUE;
}

/* Cycle's events while the popup is open */
static IPTR zmod_cycle_event(Object *obj, struct MUI_CycleData *data,
    struct MUIP_HandleEvent *msg)
{
    struct CyclePopup *pop = data->pop;
    WORD act;

    if (msg->muikey != MUIKEY_NONE)
    {
        WORD old_active = pop->active, new_active = old_active;

        switch (msg->muikey)
        {
        case MUIKEY_WINDOW_CLOSE:
            zmod_cycle_close(obj, data);
            return MUI_EventHandlerRC_Eat;

        case MUIKEY_PRESS:
            zmod_cycle_close(obj, data);
            if (new_active != -1)
                set(obj, MUIA_Cycle_Active, new_active);
            return MUI_EventHandlerRC_Eat;

        case MUIKEY_DOWN:
            if (new_active < data->entries_num - 1)
                new_active++;
            break;

        case MUIKEY_UP:
            if (new_active > 0)
                new_active--;
            /* nothing highlighted (-1): the last entry */
            else if (new_active < 0)
                new_active = data->entries_num - 1;
            break;

        case MUIKEY_PAGEUP:
        case MUIKEY_TOP:
            new_active = 0;
            break;

        case MUIKEY_PAGEDOWN:
        case MUIKEY_BOTTOM:
            new_active = data->entries_num - 1;
            break;

        default:
            goto mouse;
        }

        if (new_active != old_active)
        {
            pop->active = new_active;
            if (old_active != -1)
                RenderPopupItem(obj, data, old_active);
            if (new_active != -1)
                RenderPopupItem(obj, data, new_active);
        }
        return MUI_EventHandlerRC_Eat;
    }

  mouse:
    if (!msg->imsg)
        return 0;
    switch (msg->imsg->Class)
    {
    case IDCMP_MOUSEBUTTONS:
        /* any button: closed, a select picks the highlighted entry */
        act = pop->active;
        zmod_cycle_close(obj, data);
        if (act != -1 && (msg->imsg->Code == SELECTUP
                || msg->imsg->Code == SELECTDOWN))
            set(obj, MUIA_Cycle_Active, act);
        return MUI_EventHandlerRC_Eat;

    case IDCMP_MOUSEMOVE:
        return cp_track(obj, data);
    }
    return 0;
}
