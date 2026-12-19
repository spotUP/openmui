/* Prop's custom knob (modules.h): with the Custom scrollbar type an
 * in-window scrollbar builds no propgclass gadget; MUI draws the theme's
 * MUII_PropKnob inside Frame_Knob (pressed while dragging) and handles the
 * pointer itself: a drag moves the knob live, a track click moves one
 * page, the release sends MUIA_Prop_Release. Keys and the wheel go
 * through MUIA_Prop_First as before. Only themes use the Custom type, so
 * this is the module Zpropknob.mui (classes/zpropknob.c); classes/prop.c
 * calls it under the names modules.h gives, and without the module keeps
 * the stock knob. */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/alib_protos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "prefs.h"
#include "imspec.h"
#include "frame.h"
#include "modules.h"
#include "classes/prop_private.h"

extern struct Library *MUIMasterBase;

/* Knob position and length along a track of the inner size, in pixels,
 * from the downscaled Entries/Visible/First */
#define PROP_KNOB_MIN 8
static void prop_knob(Object *obj, struct Prop_DATA *data, LONG *pos,
    LONG *len, LONG *track)
{
    ULONG t = data->horiz ? _mwidth(obj) : _mheight(obj);
    ULONG total = downscale(data, data->entries);
    ULONG vis = downscale(data, data->visible);
    ULONG top = downscale(data, data->first);
    ULONG l = t, p = 0;

    if (total > vis)
    {
        l = t * vis / total;
        if (l < PROP_KNOB_MIN)
            l = PROP_KNOB_MIN;
        if (l > t)
            l = t;
        if (top > total - vis)
            top = total - vis;
        p = (t - l) * top / (total - vis);
    }
    *pos = p;
    *len = l;
    *track = t;
}

/* MUIM_Setup: the knob image and the button events; TRUE: custom knob */
BOOL zune_propknob_setup(Object *obj, struct Prop_DATA *data)
{
    data->knob_img = zune_imspec_setup(MUII_PropKnob, muiRenderInfo(obj));
    data->drag_click = -1;
    data->ehn.ehn_Events |= IDCMP_MOUSEBUTTONS;
    return TRUE;
}

/* MUIM_Cleanup, after the event handler is removed */
void zune_propknob_cleanup(Object *obj, struct Prop_DATA *data)
{
    zune_imspec_cleanup(data->knob_img);
    data->knob_img = NULL;
    data->ehn.ehn_Events = IDCMP_IDCMPUPDATE;
    data->custom = 0;
}

/* MUIM_Draw after Area's: as Slider draws its knob, MUII_PropKnob inside
 * Frame_Knob */
void zune_propknob_draw(Object *obj, struct Prop_DATA *data, ULONG flags)
{
    const struct ZuneFrameGfx *kf;
    UWORD state = muiGlobalInfo(obj)->mgi_Prefs->frames[MUIV_Frame_Knob].state;
    LONG pos, len, track, x = _mleft(obj), y = _mtop(obj);
    LONG w = _mwidth(obj), h = _mheight(obj);

    if (!(flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE)))
        return;
    prop_knob(obj, data, &pos, &len, &track);
    /* Area has filled the track on a full draw; the pattern's origin is
     * the object's, as Area's own fill */
    if (!(flags & MADF_DRAWOBJECT) || !(_flags(obj) & MADF_FILLAREA))
        DoMethod(obj, MUIM_DrawBackground, x, y, w, h, x, y, 0);
    if (data->horiz)
        x += pos, w = len;
    else
        y += pos, h = len;
    zune_imspec_draw(data->knob_img, muiRenderInfo(obj), x, y, w, h,
        0, 0, 0);
    if (data->drag_click >= 0)
        state ^= 1;
    kf = zune_zframe_get_with_state(obj,
        &muiGlobalInfo(obj)->mgi_Prefs->frames[MUIV_Frame_Knob], state);
    ZFRAME_DRAW(kf, NULL, muiRenderInfo(obj), x, y, w, h);
}

/* The pointer moves the knob and pages the track (MUIM_HandleEvent) */
static void prop_knob_events(Object *obj, struct Prop_DATA *data,
    ULONG add, ULONG rem)
{
    DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR) & data->ehn);
    data->ehn.ehn_Events = (data->ehn.ehn_Events | add) & ~rem;
    DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR) & data->ehn);
}

IPTR zune_propknob_event(Object *obj, struct Prop_DATA *data,
    struct IntuiMessage *im)
{
    LONG pos, len, track, at;

    prop_knob(obj, data, &pos, &len, &track);
    at = data->horiz ? im->MouseX - _mleft(obj) : im->MouseY - _mtop(obj);

    if (im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTDOWN)
    {
        LONG first;

        /* Only a shown, enabled knob takes the click (a Listview on a
         * hidden Register page has its handler still added) */
        if (!_isinobject(obj, im->MouseX, im->MouseY)
            || (_flags(obj) & (MADF_CANDRAW | MADF_SHOWME | MADF_DISABLED))
                != (MADF_CANDRAW | MADF_SHOWME))
            return 0;
        if (at >= pos && at < pos + len)
        {
            /* Knob: drag, as Slider */
            data->drag_click = at - pos;
            prop_knob_events(obj, data, IDCMP_MOUSEMOVE, 0);
            MUI_Redraw(obj, MADF_DRAWUPDATE);
            return MUI_EventHandlerRC_Eat;
        }
        /* Track: one page towards the pointer, as propgclass */
        first = data->first + (at < pos ? -(LONG) data->visible :
            (LONG) data->visible);
        if (first + (LONG) data->visible > (LONG) data->entries)
            first = data->entries - data->visible;
        if (first < 0)
            first = 0;
        SetAttrs(obj, MUIA_Prop_First, first, MUIA_Prop_Release, TRUE,
            TAG_DONE);
        return MUI_EventHandlerRC_Eat;
    }
    if (data->drag_click < 0)
        return 0;
    if (im->Class == IDCMP_MOUSEMOVE)
    {
        ULONG total = downscale(data, data->entries);
        ULONG vis = downscale(data, data->visible);
        LONG p = at - data->drag_click;

        if (track <= len || total <= vis)
            return MUI_EventHandlerRC_Eat;
        if (p < 0)
            p = 0;
        if (p > track - len)
            p = track - len;
        p = upscale(data, ((ULONG) p * (total - vis) +
            (track - len) / 2) / (track - len));
        if (p != data->first)
            SetAttrs(obj, MUIA_Prop_First, p, MUIA_Prop_Release, FALSE,
                TAG_DONE);
        return MUI_EventHandlerRC_Eat;
    }
    if (im->Class == IDCMP_MOUSEBUTTONS)
    {
        /* Button up ends the drag; listeners get the release */
        data->drag_click = -1;
        prop_knob_events(obj, data, 0, IDCMP_MOUSEMOVE);
        SetAttrs(obj, MUIA_Prop_First, data->first, MUIA_Prop_Release,
            TRUE, TAG_DONE);
        MUI_Redraw(obj, MADF_DRAWUPDATE);
        return MUI_EventHandlerRC_Eat;
    }
    return 0;
}
