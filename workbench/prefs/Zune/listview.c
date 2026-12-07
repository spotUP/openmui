/*
    Copyright (C) 2012, The AROS Development Team.
*/

#define DEBUG 0
#include <aros/debug.h>

#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <proto/graphics.h>
#include <libraries/mui.h>
#include <devices/rawkeycodes.h>

#ifdef __AROS__
#include <proto/alib.h>
#endif

#include "zunestuff.h"
#include "iconshade.h"

struct MUI_CustomClass *ClassListview_CLASS;

struct ClassListview_DATA
{
    Object *list;
    struct MUI_EventHandlerNode   ehn;
};


IPTR ClassListview__OM_NEW(struct IClass *CLASS, Object *obj, struct opSet *message)
{
    struct ClassListview_DATA        *data = NULL;

    obj = (Object *)DoSuperNewTags(CLASS, obj, NULL,
        TAG_MORE, (IPTR) message->ops_AttrList);

    if (!obj) return FALSE;

    data = INST_DATA(CLASS, obj);

    data->list = (Object *)GetTagData(MUIA_Listview_List, (IPTR)NULL, message->ops_AttrList);
    
    data->ehn.ehn_Events   = IDCMP_RAWKEY;
    data->ehn.ehn_Priority = 0;
    data->ehn.ehn_Flags    = 0;
    data->ehn.ehn_Object   = obj;
    data->ehn.ehn_Class    = CLASS;

    return (IPTR)obj;
}

#ifdef PREFS_TIMING
void ts(const char *what);
#define TS(x) ts(x)
#else
#define TS(x)
#endif

/* Whether the built-in icons' pixels are now in their dark form */
static BOOL icons_dark;

/* The built-in icons follow the theme: on a dark one (light text pen)
   their art is inverted before the list makes its images of them. */
static void shade_icons(Object *obj, Object *list)
{
    ULONG rgb[3];
    BOOL dark;
    LONG i;

    GetRGB32(_screen(obj)->ViewPort.ColorMap, _pens(obj)[MPEN_TEXT], 1, rgb);
    dark = icon_dark_text(rgb[0] >> 24, rgb[1] >> 24, rgb[2] >> 24);
    if (dark == icons_dark)
        return;
    icons_dark = dark;

    for (i = 0; ; i++)
    {
        struct page_entry *entry;
        UBYTE *argb;

        DoMethod(list, MUIM_List_GetEntry, i, &entry);
        if (!entry)
            break;
        /* an external .mcp's icon is its own art */
        if (entry->mcp_library || !entry->mcp_icon)
            continue;
        argb = (UBYTE *)XGET(entry->mcp_icon, MUIA_Pixmap_UncompressedData);
        if (argb)
        {
            icon_shade(argb, XGET(entry->mcp_icon, MUIA_Pixmap_Width)
                * XGET(entry->mcp_icon, MUIA_Pixmap_Height));
            /* drop a dithered copy kept from the last palette screen */
            set(entry->mcp_icon, MUIA_Pixmap_Alpha, 0xffffffffUL);
        }
    }
}

IPTR ClassListview__MUIM_Setup(struct IClass *CLASS, Object *obj, struct MUIP_Setup *message)
{
    struct ClassListview_DATA        *data = INST_DATA(CLASS, obj);
    LONG i;

    if (!DoSuperMethodA(CLASS, obj, (Msg) message)) return (IPTR)NULL;

    DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR)&data->ehn);
    TS("list setup");
    shade_icons(obj, data->list);

    for(i = 0; ; i++)
    {
        struct page_entry *entry;

        DoMethod(data->list, MUIM_List_GetEntry, i, &entry);
        if (!entry)
            break;

        if (entry->mcp_icon)
        {
            entry->mcp_listimage =
                (APTR)DoMethod(data->list, MUIM_List_CreateImage, entry->mcp_icon, 0);
        }
        D(bug("listview setup image %p listimage %p\n",
            entry->mcp_icon, entry->mcp_listimage));
    }
    TS("list images made");
    return 1;
}

IPTR ClassListview__MUIM_Cleanup(struct IClass *CLASS, Object *obj, struct MUIP_Cleanup *message)
{
    struct ClassListview_DATA        *data = INST_DATA(CLASS, obj);
    LONG i;

    DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR)&data->ehn);
    TS("list cleanup");

    for(i = 0; ; i++)
    {
        struct page_entry *entry;

        DoMethod(data->list, MUIM_List_GetEntry, i, &entry);
        if (!entry)
            break;

        if (entry->mcp_listimage)
        {
            DoMethod(data->list, MUIM_List_DeleteImage, entry->mcp_listimage, 0);
        }
    }
    return (IPTR)DoSuperMethodA(CLASS, obj, (Msg)message);
}

IPTR ClassListview__MUIM_HandleEvent(struct IClass *CLASS, Object *obj, struct MUIP_HandleEvent *message)
{
    struct ClassListview_DATA        *data = INST_DATA(CLASS, obj);
    IPTR retval = MUI_EventHandlerRC_Eat;

    if ((message->imsg) && (message->imsg->Class == IDCMP_RAWKEY) && ((IPTR)obj == XGET(_win(obj), MUIA_Window_ActiveObject)))
    {
        switch(message->imsg->Code)
        {
            case RAWKEY_HOME:
                SET(data->list, MUIA_List_Active, MUIV_List_Active_Top);
                break;
            case RAWKEY_END:
                SET(data->list, MUIA_List_Active, MUIV_List_Active_Bottom);
                break;
            case RAWKEY_PAGEUP:
                SET(data->list, MUIA_List_Active, MUIV_List_Active_PageUp);
                break;
            case RAWKEY_PAGEDOWN:
                SET(data->list, MUIA_List_Active, MUIV_List_Active_PageDown);
                break;
            case RAWKEY_UP:
                SET(data->list, MUIA_List_Active, MUIV_List_Active_Up);
                break;
            case RAWKEY_DOWN:
                SET(data->list, MUIA_List_Active, MUIV_List_Active_Down);
                break;
            default:
                retval = 0;
                break;
        }
    }
    else
        retval = 0;

    return retval;
}

BOOPSI_DISPATCHER(IPTR, ClassListview_Dispatcher, CLASS, self, message)
{
    switch (message->MethodID)
    {
    case OM_NEW:
        return ClassListview__OM_NEW(CLASS, self, (struct opSet *)message);

    case MUIM_Setup:
        return ClassListview__MUIM_Setup(CLASS, self, (struct MUIP_Setup *)message);

    case MUIM_Cleanup:
        return ClassListview__MUIM_Cleanup(CLASS, self, (struct MUIP_Cleanup *)message);

    case MUIM_HandleEvent:
        return ClassListview__MUIM_HandleEvent(CLASS, self, (struct MUIP_HandleEvent *)message);

    default:
        return (IPTR)DoSuperMethodA(CLASS, self, message);
    }

    return (IPTR)0;
}
BOOPSI_DISPATCHER_END


struct MUI_CustomClass *create_listview_class(void)
{
    return MUI_CreateCustomClass(NULL, MUIC_Listview, NULL, sizeof(struct ClassListview_DATA), ClassListview_Dispatcher);
}

void delete_listview_class(void)
{
    if (ClassListview_CLASS)
        MUI_DeleteCustomClass(ClassListview_CLASS);
}
