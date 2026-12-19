/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.
*/

#include <graphics/gfx.h>
#include <graphics/view.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <string.h>

#include "debug.h"

#include "mui.h"
#include "imspec.h"
#include "muimaster_intern.h"
#include "support.h"
#include "prefs.h"
#include "textengine.h"
#include "modules.h"
#include "cycle_private.h"

/****** Cycle.mui/MUIC_Cycle ************
*
*   NAME
*       MUIC_Cycle
*
*   SUPERCLASS
*       Group.mui
*
*   DESCRIPTION
*       Select one entry using a cycling button and, when preferences permit, a
*       popup menu. The class creates an image and a PageGroup of Text children.
*       Children belong to the group; the entry array and its strings remain
*       borrowed because popup rendering reads them again. Omitted Entries
*       selects a static array containing one empty string. Initial Active
*       defaults to zero.
*       Use the normal Setup, Show, Hide and Cleanup lifecycle. Setup registers
*       a window event handler after successful superclass setup. Hide closes an
*       open popup; Cleanup removes the handler and delegates. There is no local
*       Dispose override and Cleanup does not independently close the popup.
*       Keep the object, parent window and entry storage alive during
*       synchronous event and notification processing.
*
*   METHODS
*       Releasing the button advances the selection and wraps to zero. The
*       cycle-menu minimum-entry preference controls whether a popup can open.
*       Keyboard Press opens it when eligible; otherwise, or if opening fails,
*       Press advances as Down does. Without a popup, Up and Down wrap;
*       Top/PageUp and Bottom/PageDown select the first and last entry. With a
*       popup, these keys change its provisional highlight; Press accepts a
*       highlight other than -1, and Window Close cancels.
*       A mouse press to the right of the cycle image opens an eligible popup
*       when drawing is permitted. Pointer motion changes its highlight.
*       SELECTUP or a subsequent SELECTDOWN accepts a highlight other than -1;
*       other closing mouse codes cancel. The popup is a nonactivating,
*       borderless Intuition window on the object's screen. Preferences control
*       its position and recessed entries; a menu larger than the screen is
*       refused, not scrolled.
*       With a nonzero ObjectID, Export writes the current selection as one LONG
*       to the supplied Dataspace. Import finds that ID and sets Active from its
*       first LONG. Both return zero and ignore storage/set failures. Import
*       does not validate record size; provide a matching LONG record and a live
*       Dataspace. With ObjectID zero, neither performs data access.
*
*   BUGS
*       Popup allocation failures are not fully rolled back. Failure to allocate
*       the last popup text can evade the count check because the index is
*       incremented before allocation. OpenWindow failure leaves popup
*       text/background resources allocated; Hide only calls popup cleanup when
*       a window exists, and a retry can overwrite retained resources. No
*       complete allocation-failure cleanup guarantee is provided.
*       The initial popup highlight is -1, not the current selection. Up tests
*       the highlight for nonzero and can decrement this sentinel to -2; this is
*       not a valid selection. The Active setter interprets -2 as Prev, so
*       accepting this invalid highlight can move the selection backward. Popup
*       geometry uses WORD fields without overflow checks; avoid entry counts
*       and text dimensions that overflow these calculations.
*
*/
/****** Cycle.mui/MUIA_Cycle_Entries ************
*
*   NAME
*       MUIA_Cycle_Entries
*
*   FUNCTION
*       Replace the available entries and rebuild the text pages.
*
*   INPUTS
*       Initialize and set; pointer to a NULL-terminated array of pointers to
*       terminated strings. No local getter. Omitted at construction: one empty
*       entry. NULL or an array whose first element is NULL creates no pages.
*
*   NOTES
*       The array and strings are borrowed and must remain readable and
*       unchanged until replacement or disposal. Text children copy their
*       labels, but popup text is later built from the original strings. Do not
*       free or edit the input after construction merely because the closed
*       gadget displays copied text.
*       Set closes the popup, disposes old pages, builds new pages within Group
*       InitChange/ExitChange, then resets Active to zero. This reset does not
*       generate a separate Cycle_Active tag notification. Multiple Entries and
*       Active tags take effect in tag order. Use a nonempty array when a
*       meaningful selected entry is required: with no pages, Get Active still
*       returns zero.
*       Page allocation failure stops construction at the successfully created
*       prefix; no aggregate failure is returned and old pages are not restored.
*       Member-add results are ignored. The build counter is UWORD, so the
*       terminating NULL must be reached before it wraps. Keep the much smaller
*       popup geometry limits in mind as well.
*
*/
/****** Cycle.mui/MUIA_Cycle_Active ************
*
*   NAME
*       MUIA_Cycle_Active
*
*   FUNCTION
*       Select an entry or return the stored zero-based index.
*
*   INPUTS
*       Initialize, set and get, LONG. Default zero. At construction, an index
*       outside the created page range becomes zero. For Set only,
*       MUIV_Cycle_Active_Next (-1) and MUIV_Cycle_Active_Prev (-2) advance or
*       reverse with wrapping.
*
*   NOTES
*       Set changes the page only for a valid index different from the stored
*       value. An unchanged or invalid request is rewritten to TAG_IGNORE in the
*       caller's tag list, suppressing that tag's notification. Supply writable
*       tags and rebuild ignored tags before reusing a list. The special values
*       are resolved only for selection: ti_Data is not replaced with the
*       resulting index. A notification using MUIV_TriggerValue therefore
*       receives the original Next/Prev token; read Active to obtain the
*       resulting index.
*       When the list contains only Cycle Entries/Active tags, the superclass
*       call prepends Group_Forward FALSE, preventing child forwarding without
*       suppressing notifications. Mixed tag lists use normal Group forwarding.
*       Get returns TRUE and stores the current index, including zero for an
*       empty entry list. Setter return values come from Group and do not
*       certify a selection change.
*
*/

extern struct Library *MUIMasterBase;

CONST_STRPTR default_entries[] =
{
    (CONST_STRPTR) "",
    (CONST_STRPTR) NULL
};

static void UpdateEntries(Object *obj, struct MUI_CycleData *data);

/**************************************************************************
OM_NEW
**************************************************************************/
/*
 * Create owned image/PageGroup children, retain borrowed entry array, build
 * pages and initialize selection. Return object or zero on superclass
 * failure; page-build failures can leave a successful partial object.
 * Install release hook; caller must keep source strings/array alive for
 * future popup use.
 */
IPTR Cycle__OM_NEW(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct MUI_CycleData *data;
    struct TagItem *tag, *tags;
    Object *pageobj;

    obj = (Object *) DoSuperNewTags
        (cl, obj, NULL,
        ButtonFrame,
        MUIA_Background, MUII_ButtonBack,
        MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Group_Horiz, TRUE,
        MUIA_Group_Spacing, 0,
        Child, (IPTR) ImageObject,
            MUIA_InnerLeft, 2,
            MUIA_InnerRight, 1,
            MUIA_Image_Spec, (IPTR) "6:17",
            MUIA_Image_FreeVert, TRUE,
            End,
        Child, (IPTR) (pageobj = PageGroup, End),
        TAG_MORE, (IPTR) msg->ops_AttrList);

    if (!obj)
        return FALSE;

    data = INST_DATA(cl, obj);

    data->pageobj = pageobj;

    data->entries = (const char **)default_entries;

    /* parse initial taglist */

    for (tags = msg->ops_AttrList; (tag = NextTagItem(&tags));)
    {
        switch (tag->ti_Tag)
        {
        case MUIA_Cycle_Entries:
            data->entries = (const char **)tag->ti_Data;
            break;

        case MUIA_Cycle_Active:
            data->entries_active = tag->ti_Data;
            break;
        }
    }

    UpdateEntries(obj, data);

    if ((data->entries_active >= 0)
        && (data->entries_active < data->entries_num))
    {
        set(pageobj, MUIA_Group_ActivePage, data->entries_active);
    }
    else
    {
        data->entries_active = 0;
    }

    /* a click steps to the next entry, wrapping (the set resolves Next to
     * the entry: its notifications carry the entry's number) */
    DoMethod(obj, MUIM_Notify, MUIA_Pressed, FALSE,
        (IPTR) obj, 3, MUIM_Set, MUIA_Cycle_Active, MUIV_Cycle_Active_Next);

    return (IPTR) obj;
}

/**************************************************************************
OM_SET
**************************************************************************/
/*
 * Process Entries and Active in tag order, rebuilding pages or selecting
 * valid indices. Requires writable tags: invalid/unchanged Active tags
 * become TAG_IGNORE. Preserve original ti_Data for notifications, including
 * Next/Prev. Delegate with forwarding disabled only for a pure Cycle tag
 * list; return Group result, not change status.
 */
IPTR Cycle__OM_SET(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct MUI_CycleData *data;
    struct TagItem *tag, *tags;
    struct opSet supMsg;
    BOOL noforward = TRUE;
    LONG l;

    data = INST_DATA(cl, obj);

    for (tags = msg->ops_AttrList; (tag = NextTagItem(&tags));)
    {
        switch (tag->ti_Tag)
        {
        case MUIA_Cycle_Entries:
            data->entries = (const char **)tag->ti_Data;
            DoMethod(data->pageobj, MUIM_Group_InitChange);
            UpdateEntries(obj, data);
            DoMethod(data->pageobj, MUIM_Group_ExitChange);

            data->entries_active = 0;
            set(data->pageobj, MUIA_Group_ActivePage,
                data->entries_active);
            break;

        case MUIA_Cycle_Active:
            l = (LONG) tag->ti_Data;

            if (l == MUIV_Cycle_Active_Next)
            {
                l = data->entries_active + 1;
                if (l >= data->entries_num)
                    l = 0;
            }
            else if (l == MUIV_Cycle_Active_Prev)
            {
                l = data->entries_active - 1;
                if (l < 0)
                    l = data->entries_num - 1;
            }

            if (l >= 0 && l < data->entries_num && l != data->entries_active)
            {
                tag->ti_Data = l;   /* the notification's TriggerValue */
                data->entries_active = l;
                set(data->pageobj, MUIA_Group_ActivePage,
                    data->entries_active);
            }
            else
            {
                /* Attribute value not changed, don't fire notification */
                tag->ti_Tag = TAG_IGNORE;
            }
            break;

        default:
            noforward = FALSE;
            break;
        }
    }

    if (noforward)
    {
        struct TagItem tags[] = {
            {MUIA_Group_Forward,        FALSE                   },
            {TAG_MORE,                  (IPTR)msg->ops_AttrList }
        };
        supMsg.MethodID = msg->MethodID;
        supMsg.ops_AttrList = tags;
        supMsg.ops_GInfo = msg->ops_GInfo;

        return DoSuperMethodA(cl, obj, (Msg) & supMsg);
    }
    else
    {
        return DoSuperMethodA(cl, obj, (Msg) msg);
    }
}

/**************************************************************************
OM_GET
**************************************************************************/
/*
 * Store current Active through writable opg_Storage and return TRUE;
 * delegate other attributes to Group. There is no local Entries getter.
 * Reading Active does not prove a corresponding child exists when
 * construction produced no entries.
 */
IPTR Cycle__OM_GET(struct IClass *cl, Object *obj, struct opGet *msg)
{
    struct MUI_CycleData *data = INST_DATA(cl, obj);
#define STORE *(msg->opg_Storage)

    switch (msg->opg_AttrID)
    {
    case MUIA_Cycle_Active:
        STORE = data->entries_active;
        return 1;
    }

    return DoSuperMethodA(cl, obj, (Msg) msg);
}

/**************************************************************************
MUIM_Setup
**************************************************************************/
/*
 * Delegate setup, then register priority-one GUI-mode mouse-button/raw-key
 * handler with parent Window. Requires connected object and valid render
 * context. Return zero on superclass failure, otherwise one; handler-add
 * result is not checked.
 */
IPTR Cycle__MUIM_Setup(struct IClass *cl, Object *obj,
    struct MUIP_Setup *msg)
{
    struct MUI_CycleData *data;

    if (!(DoSuperMethodA(cl, obj, (Msg) msg)))
        return 0;

    data = INST_DATA(cl, obj);

    data->ehn.ehn_Events = IDCMP_MOUSEBUTTONS | IDCMP_RAWKEY;
    data->ehn.ehn_Priority = 1;
    data->ehn.ehn_Flags = MUI_EHF_GUIMODE;
    data->ehn.ehn_Object = obj;
    data->ehn.ehn_Class = cl;

    DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR) & data->ehn);

    return 1;
}

/**************************************************************************
MUIM_Cleanup
**************************************************************************/
/*
 * Remove the registered event handler from the live parent Window and
 * return superclass cleanup result. Requires paired Setup and prior Hide
 * for an open popup; does not independently free popup resources or
 * retained entry storage.
 */
IPTR Cycle__MUIM_Cleanup(struct IClass *cl, Object *obj,
    struct MUIP_Cleanup *msg)
{
    struct MUI_CycleData *data = INST_DATA(cl, obj);

    DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR) & data->ehn);

    return DoSuperMethodA(cl, obj, (Msg) msg);
}

/*
 * Close popup and release its transient resources, remove/dispose old Text
 * pages, then create copied labels from borrowed entries. Requires live
 * PageGroup and NULL-terminated readable array if non-NULL. Stop on Text
 * allocation failure, retain successful prefix, ignore member-add results.
 * UWORD counter must not wrap; no result or rollback.
 */
static void UpdateEntries(Object *obj, struct MUI_CycleData *data)
{
    struct MinList *childlist = NULL;
    Object *page, *cstate;
    UWORD i;

    /* Ensure list isn't displayed while we update it */
    if (data->pop)
        zune_cycle_popup_close(obj, data);

    /* Destroy old entries */
    get(data->pageobj, MUIA_Group_ChildList, &childlist);

    cstate = (Object *) childlist->mlh_Head;
    while ((page = NextObject(&cstate)))
    {
        DoMethod(data->pageobj, OM_REMMEMBER, (IPTR) page);
        DoMethod(page, OM_DISPOSE);
    }

    /* Count the number of entries */
    for (i = 0; data->entries && data->entries[i]; i++)
    {
        /* MUI 3.8/3.9 pad the label by two pixels on each side */
        page = TextObject,
            MUIA_InnerLeft, 2,
            MUIA_InnerRight, 2,
            MUIA_Text_Contents, (IPTR) data->entries[i],
            MUIA_Text_PreParse, (IPTR) "\033c", End;

        if (!page)
        {
            D(bug("Cycle_New: Could not create page object specified!\n"));
            break;
        }

        DoMethod(data->pageobj, OM_ADDMEMBER, (IPTR) page);
    }
    data->entries_num = i;
}

/**************************************************************************
MUIM_HandleEvent
**************************************************************************/
/*
 * Handle MUI keys and eligible mouse events, updating popup highlight or
 * synchronously setting Active. Requires live object, valid message and
 * setup context; imsg may be NULL for keys. Return Eat for consumed events,
 * otherwise zero. Notifications may reenter; popup Up can decrement -1
 * sentinel to the Prev token.
 */
IPTR Cycle__MUIM_HandleEvent(struct IClass *cl, Object *obj,
    struct MUIP_HandleEvent *msg)
{
    struct MUI_CycleData *data = INST_DATA(cl, obj);
    LONG act = data->entries_active, num = data->entries_num;
    BOOL popup = num >= muiGlobalInfo(obj)->mgi_Prefs->cycle_menu_min_entries;

    /* the open popup (the cycle module) takes every event */
    if (data->pop)
        return zune_cycle_popup_event(obj, data, msg);

    if (msg->muikey != MUIKEY_NONE)
    {
        switch (msg->muikey)
        {
        case MUIKEY_PRESS:
            if (popup && zune_cycle_popup_open(obj, data, NULL,
                    zune_mui4draw))
                return MUI_EventHandlerRC_Eat;
            /* no popup: as Down */
        case MUIKEY_DOWN:
            act = act < num - 1 ? act + 1 : 0;
            break;
        case MUIKEY_UP:
            act = act > 0 ? act - 1 : num - 1;
            break;
        case MUIKEY_PAGEUP:
        case MUIKEY_TOP:
            act = 0;
            break;
        case MUIKEY_PAGEDOWN:
        case MUIKEY_BOTTOM:
            act = num - 1;
            break;
        default:
            return 0;
        }
        if (act != data->entries_active)
            set(obj, MUIA_Cycle_Active, act);
        return MUI_EventHandlerRC_Eat;
    }

    /* a click on the label (right of the image: spacing 0) opens the
     * popup */
    if (popup && msg->imsg && msg->imsg->Class == IDCMP_MOUSEBUTTONS
        && msg->imsg->Code == SELECTDOWN
        && _between(_left(data->pageobj), msg->imsg->MouseX, _right(obj))
        && _between(_top(obj), msg->imsg->MouseY, _bottom(obj))
        && (muiAreaData(obj)->mad_Flags & MADF_CANDRAW)
        && zune_cycle_popup_open(obj, data, msg->imsg, zune_mui4draw))
        return MUI_EventHandlerRC_Eat;
    return 0;
}

/**************************************************************************
MUIM_Hide
**************************************************************************/
/*
 * If a popup window exists, close it and free popup resources before
 * delegating Hide. Return superclass result. Failed popup creation with no
 * window is not cleaned by this guard; entry array remains borrowed.
 */
IPTR Cycle__MUIM_Hide(struct IClass *cl, Object *obj,
    struct MUIP_Hide *msg)
{
    struct MUI_CycleData *data = INST_DATA(cl, obj);

    if (data->pop)
        zune_cycle_popup_close(obj, data);

    return DoSuperMethodA(cl, obj, (Msg) msg);
}

/**************************************************************************
 MUIM_Export - to export an object's "contents" to a dataspace object.
**************************************************************************/
/*
 * For nonzero ObjectID, synchronously copy one stack LONG selection into
 * live Dataspace via Add. Return zero regardless of Add result; do nothing
 * for ID zero. Caller owns Dataspace and must keep it alive through return.
 */
IPTR Cycle__MUIM_Export(struct IClass *cl, Object *obj,
    struct MUIP_Export *msg)
{
    struct MUI_CycleData *data = INST_DATA(cl, obj);
    ULONG id;

    if ((id = muiNotifyData(obj)->mnd_ObjectID))
    {
        LONG value = data->entries_active;
        DoMethod(msg->dataspace, MUIM_Dataspace_Add,
            (IPTR) & value, sizeof(value), (IPTR) id);
    }
    return 0;
}

/**************************************************************************
 MUIM_Import - to import an object's "contents" from a dataspace object.
**************************************************************************/
/*
 * For nonzero ObjectID, find a borrowed record in live Dataspace and set
 * Active from its first LONG when present. Requires at least sizeof(LONG)
 * readable bytes; no length check. Return zero even for no record or
 * rejected index; setter can notify synchronously.
 */
IPTR Cycle__MUIM_Import(struct IClass *cl, Object *obj,
    struct MUIP_Import *msg)
{
    ULONG id;
    LONG *s;

    if ((id = muiNotifyData(obj)->mnd_ObjectID))
    {
        if ((s = (LONG *) DoMethod(msg->dataspace, MUIM_Dataspace_Find,
            (IPTR) id)))
        {
            set(obj, MUIA_Cycle_Active, *s);
        }
    }
    return 0;
}

/*
 * Dispatch local class overrides and return handler results; delegate other
 * messages to Group. Requires ABI-correct message and live object except
 * construction. Child ownership, event callbacks and any popup resources
 * follow the class lifecycle contract.
 */
BOOPSI_DISPATCHER(IPTR, Cycle_Dispatcher, cl, obj, msg)
{
    switch (msg->MethodID)
    {
    case OM_NEW:
        return Cycle__OM_NEW(cl, obj, (struct opSet *)msg);
    case OM_SET:
        return Cycle__OM_SET(cl, obj, (struct opSet *)msg);
    case OM_GET:
        return Cycle__OM_GET(cl, obj, (struct opGet *)msg);
    case MUIM_Setup:
        return Cycle__MUIM_Setup(cl, obj, (APTR) msg);
    case MUIM_Cleanup:
        return Cycle__MUIM_Cleanup(cl, obj, (APTR) msg);
    case MUIM_Hide:
        return Cycle__MUIM_Hide(cl, obj, (APTR) msg);
    case MUIM_HandleEvent:
        return Cycle__MUIM_HandleEvent(cl, obj, (APTR) msg);
    case MUIM_Export:
        return Cycle__MUIM_Export(cl, obj, (APTR) msg);
    case MUIM_Import:
        return Cycle__MUIM_Import(cl, obj, (APTR) msg);
    }

    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

/*
* Class descriptor.
*/
const struct __MUIBuiltinClass _MUI_Cycle_desc =
{
    MUIC_Cycle,
    MUIC_Group,
    sizeof(struct MUI_CycleData),
    (void *) Cycle_Dispatcher
};
