/*
    Copyright (C) 2002-2026, The AROS Development Team.
    All rights reserved.
    
*/

#include <proto/layers.h>
#include <proto/intuition.h>
#include <proto/graphics.h>

#define MUIMASTER_DEFINING_CLIPPING
#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"

VOID ZuneRemoveClipRegion(struct MUI_RenderInfo *mri, APTR handle)
{
    struct Window *w;
    struct Layer  *l;
    BOOL refreshmode;
    BOOL lock_layerinfo;

    if (handle == (APTR)-1 || mri->mri_rCount == 0)
        return;

    w = mri->mri_Window;
    if (w != NULL)
        l = w->WLayer;
    else
        l = mri->mri_RastPort->Layer;

    if (l == NULL)
        return;

    mri->mri_rCount--;

    refreshmode = (BOOL)((w != NULL) && (mri->mri_Flags & MUIMRI_REFRESHMODE));
    lock_layerinfo = (BOOL)((w != NULL) && !refreshmode);

    if (refreshmode)
        EndRefresh(w, FALSE);
    else if (lock_layerinfo)
        LockLayerInfo(&w->WScreen->LayerInfo);

    /* The region under it on the stack, or none: MUI 3.8 and MUI 5 do not
     * put back a program's own region from before the first push, nor one
     * installed between two pushes (tests/native/clipstack.c; the amigazen
     * project's Mushin made the same fix) */
    InstallClipRegion(l, mri->mri_rCount
        ? mri->mri_Tail->rArray[mri->mri_rCount - 1] : NULL);
    if (w != NULL && mri->mri_BufferBM && mri->mri_Tail->BufferRP.Layer)
        InstallClipRegion(mri->mri_Tail->BufferRP.Layer, mri->mri_rCount
            ? mri->mri_Tail->rArray[mri->mri_rCount - 1] : NULL);

    if (refreshmode)
        BeginRefresh(w);
    else if (lock_layerinfo)
        UnlockLayerInfo(&w->WScreen->LayerInfo);

    /*
     * Frees the region given in MUI_AddClipRegion (upstream does this too;
     * duplicating the region at add time would be cleaner).
     */
    DisposeRegion(mri->mri_Tail->rArray[mri->mri_rCount]);
    mri->mri_Tail->rArray[mri->mri_rCount] = NULL;
}

/*****************************************************************************

    NAME */
        MUI_LIB_ENTRY VOID MUI_RemoveClipRegion(MUI_LIB_ARG(a0, struct MUI_RenderInfo *mri), MUI_LIB_ARG(a1, APTR handle))

/*  FUNCTION
        Pop and dispose of the most recently pushed MUI clipping region,
        and install the MUI region pushed before it, or no region when the
        stack is empty, as MUI does. Refresh processing is suspended and
        resumed when necessary.

    INPUTS
        mri - Valid rendering context used when the region was pushed.
        handle - Token from the matching add call. (APTR)-1 does nothing;
                 any other value is not used.

    RESULT
        None.

    NOTES
        Use strict reverse order and remove each successful push once.
        A call with an empty stack, or without a target layer, does
        nothing.

    SEE ALSO
        MUI_AddClipRegion(), MUI_AddClipping(), MUI_RemoveClipping()

*****************************************************************************/
{
    ZuneRemoveClipRegion(mri, handle);
} /* MUI_RemoveClipRegion */
