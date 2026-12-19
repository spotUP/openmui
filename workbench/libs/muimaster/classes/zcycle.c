/* The cycle module (modules.h): Cycle's popup (cyclepop.c), loaded the
 * first time a popup opens. */
#include "../cyclepop.c"

static const struct ZuneCycleModule cycle_module = {
    zmod_cycle_open, zmod_cycle_event, zmod_cycle_close
};

BOOPSI_DISPATCHER(IPTR, Zcycle_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&cycle_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zcycle_desc =
{
    MUIC_Zcycle,
    ROOTCLASS,
    0,
    (void *) Zcycle_Dispatcher
};
