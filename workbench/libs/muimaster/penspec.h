/*
    Copyright  2003, The AROS Development Team. 
    All rights reserved.
    
*/

#ifndef MUI_PENSPEC_H
#define MUI_PENSPEC_H

#ifndef LIBRARIES_MUI_H
#include "mui.h"
#endif

struct MUI_PenSpec_intern
{
    PenSpecType p_type;
    struct MUI_RenderInfo *p_mri;
    ULONG p_pen;   /* actual graphics pen, only valid between setup/cleanup */
    BOOL p_is_allocated;
    union
    {
        LONG p_mui;
        LONG p_cmap;
        LONG p_sys;
        struct MUI_RGBcolor p_rgb;
    } u;
};

#define p_rgb u.p_rgb
#define p_mui u.p_mui
#define p_cmap u.p_cmap
#define p_sys u.p_sys

/* From ASCII to internal representation */
BOOL zune_pen_spec_to_intern(const struct MUI_PenSpec *spec,
    struct MUI_PenSpec_intern *intern);
BOOL zune_pen_string_to_intern(CONST_STRPTR spec,
    struct MUI_PenSpec_intern *intern);
/* From internal representation to ASCII */
BOOL zune_pen_intern_to_spec(const struct MUI_PenSpec_intern *intern,
    struct MUI_PenSpec *spec);
/* The graphics pen to draw psi with in mri: a MUI pen is read from mri
 * (shared specs are never set up), the others were found by setup */
static inline ULONG zune_penspec_pen(const struct MUI_PenSpec_intern *psi,
    const struct MUI_RenderInfo *mri)
{
    return psi->p_type == PST_MUI && (ULONG)psi->p_mui < MPEN_COUNT
        ? mri->mri_Pens[psi->p_mui] : psi->p_pen;
}
void zune_penspec_fill_rgb(struct MUI_PenSpec_intern *psi, ULONG r, ULONG g,
    ULONG b);

BOOL zune_penspec_setup(struct MUI_PenSpec_intern *pen,
    struct MUI_RenderInfo *mri);
BOOL zune_penspec_cleanup(struct MUI_PenSpec_intern *pen);
/* A pen for 0xRRGGBB through MUI_ObtainPen (exact or nearest on LUT
 * screens); -1 on failure, else a token for MUI_ReleasePen */
LONG zune_obtain_rgb_pen(struct MUI_RenderInfo *mri, ULONG rgb);
/* The 0xRRGGBB of a screen pen */
ULONG zune_pen_rgb(struct MUI_RenderInfo *mri, ULONG pen);

/* TRUE when zune_penspec_drawdirect fills psi in its exact RGB colour,
 * not with its pen (an RGB spec on a truecolor screen) */
BOOL zune_penspec_is_direct(const struct MUI_PenSpec_intern *psi,
    const struct MUI_RenderInfo *mri);
void zune_penspec_drawdirect(struct MUI_PenSpec_intern *psi,
    struct RastPort *rp, struct MUI_RenderInfo *mri, LONG left, LONG top,
    LONG right, LONG bottom);

#endif /* MUI_PENSPEC_H */
