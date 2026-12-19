/* The bubble help module (modules.h): bubbleengine.c, loaded with the
 * first help bubble. The library's zune_bubble_create/delete call it. */
#define zune_bubble_create zmod_bubble_create
#define zune_bubble_delete zmod_bubble_delete
#include "../bubbleengine.c"
#include "modules.h"

static const struct ZuneBubbleModule bubble_module = {
    zmod_bubble_create, zmod_bubble_delete
};

BOOPSI_DISPATCHER(IPTR, Zbubble_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&bubble_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zbubble_desc =
{
    MUIC_Zbubble,
    ROOTCLASS,
    0,
    (void *) Zbubble_Dispatcher
};
