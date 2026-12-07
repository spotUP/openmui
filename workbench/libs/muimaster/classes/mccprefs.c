/*
    Copyright (C) 2003-2006, The AROS Development Team. All rights reserved.
*/

#include <clib/alib_protos.h>

#include <proto/exec.h>
#include <proto/utility.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

/*  #define MYDEBUG 1 */
#include "debug.h"
#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"

extern struct Library *MUIMasterBase;

/* Every settings page of an external class (an .mcp) is a subclass of
 * this one; it adds nothing to Group (MUIM_Mccprefs_RegisterGadget is
 * answered by Group's default: 0, which the .mcps ignore) */

BOOPSI_DISPATCHER(IPTR, Mccprefs_Dispatcher, cl, obj, msg)
{
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

/*
 * Class descriptor.
 */
const struct __MUIBuiltinClass _MUI_Mccprefs_desc =
{
    MUIC_Mccprefs,
    MUIC_Group,
    0,
    (void *) Mccprefs_Dispatcher
};
