/* The PNG module (modules.h): PNG pictures OpenMUI decodes itself, with
 * their alpha, and their remapped copies on a planar screen (pngdecode.c,
 * pngremap.c). Zpicture.mui loads and calls it (datatypescache.c), only
 * for a PNG file. */

#include "../pngdecode.c"
#include <clib/alib_protos.h>
#include "mui.h"
#include "support.h"
#include "modules.h"

static const struct ZunePngModule png_module = {
    png_load, png_image, png_bitmap_for, png_prepare, png_free
};

BOOPSI_DISPATCHER(IPTR, Zpng_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
    {
        /* a true colour screen copy is written with cybergraphics.library,
         * which may have been opened since the file was loaded */
        ZUNE_MODULE_REFRESH();
        return (IPTR)&png_module;
    }
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zpng_desc =
{
    MUIC_Zpng,
    ROOTCLASS,
    0,
    (void *) Zpng_Dispatcher
};
