/* The custom scrollbar knob module (modules.h): Prop's knob with the
 * Custom scrollbar type (propknob.c). The library calls it through
 * modules.c under the names modules.h gives it. */

#define zune_propknob_setup zmod_propknob_setup
#define zune_propknob_cleanup zmod_propknob_cleanup
#define zune_propknob_draw zmod_propknob_draw
#define zune_propknob_event zmod_propknob_event
#include "../propknob.c"

static const struct ZunePropKnobModule propknob_module = {
    zmod_propknob_setup, zmod_propknob_cleanup, zmod_propknob_draw,
    zmod_propknob_event
};

BOOPSI_DISPATCHER(IPTR, Zpropknob_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&propknob_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zpropknob_desc =
{
    MUIC_Zpropknob,
    ROOTCLASS,
    0,
    (void *) Zpropknob_Dispatcher
};
