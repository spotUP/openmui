/*
    Copyright  2003-2025, The AROS Development Team.
    All rights reserved.

*/

#include <math.h>
#include <intuition/imageclass.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/graphics.h>
#include <proto/cybergraphics.h>

#include <stdio.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/utility.h>

#include "mui.h"
#include "imspec_intern.h"
#include "support.h"
/* No MYDEBUG here: the two _to_string functions below are only for
 * imspec.c's zune_imspec_to_string, a debugging aid under its own
 * MYDEBUG (define it in both files to have them) */
#include "debug.h"

extern struct Library *MUIMasterBase;

/*************************************************************************
 Converts a gradient string to a internal image spec

 The format of the string is:
  (h|H|v|V|<angle>),<start_r>,<start_g>,<start_b>-<end_r>,<end_g>,<end_b>
 where <angle> is given decimal. The rest represents hexadecimal 32 bit
 numbers.
**************************************************************************/
BOOL zune_gradient_string_to_intern(CONST_STRPTR str,
    struct MUI_ImageSpec_intern *spec)
{
    LONG converted;
    ULONG angle;
    ULONG start_r, start_g, start_b;
    ULONG end_r, end_g, end_b;

    if (!str || !spec)
        return FALSE;

    /* Find out about the gradient angle */
    switch (str[0])
    {
    case 'H':
    case 'h':
        angle = 90;
        converted = 1;
        break;

    case 'V':
    case 'v':
        angle = 0;
        converted = 1;
        break;

    default:
        converted = StrToLong((STRPTR) str, (LONG *) & angle);
        if (converted == -1)
            return FALSE;
        break;
    }

    str += converted;

    /* convert the color information */
    if (*str != ',')
        return FALSE;
    str++;
    converted = HexToLong((STRPTR) str, &start_r);
    if (converted == -1)
        return FALSE;
    str += converted;

    if (*str != ',')
        return FALSE;
    str++;
    converted = HexToLong((STRPTR) str, &start_g);
    if (converted == -1)
        return FALSE;
    str += converted;

    if (*str != ',')
        return FALSE;
    str++;
    converted = HexToLong((STRPTR) str, &start_b);
    if (converted == -1)
        return FALSE;
    str += converted;

    if (*str != '-')
        return FALSE;
    str++;
    converted = HexToLong((STRPTR) str, &end_r);
    if (converted == -1)
        return FALSE;
    str += converted;

    if (*str != ',')
        return FALSE;
    str++;
    converted = HexToLong((STRPTR) str, &end_g);
    if (converted == -1)
        return FALSE;
    str += converted;

    if (*str != ',')
        return FALSE;
    str++;
    converted = HexToLong((STRPTR) str, &end_b);
    if (converted == -1)
        return FALSE;

    /* Fill in the spec */
    spec->u.gradient.angle = angle;

    spec->u.gradient.start_rgb[0] = start_r >> 24;
    spec->u.gradient.start_rgb[1] = start_g >> 24;
    spec->u.gradient.start_rgb[2] = start_b >> 24;

    spec->u.gradient.end_rgb[0] = end_r >> 24;
    spec->u.gradient.end_rgb[1] = end_g >> 24;
    spec->u.gradient.end_rgb[2] = end_b >> 24;

    return TRUE;
}

#ifdef MYDEBUG
VOID zune_scaled_gradient_intern_to_string(struct MUI_ImageSpec_intern *
    spec, STRPTR buf)
{
    sprintf(buf, "7:%ld,%08lx,%08lx,%08lx-%08lx,%08lx,%08lx",
        (int)spec->u.gradient.angle,
        (unsigned int)spec->u.gradient.start_rgb[0] * 0x01010101,
        (unsigned int)spec->u.gradient.start_rgb[1] * 0x01010101,
        (unsigned int)spec->u.gradient.start_rgb[2] * 0x01010101,
        (unsigned int)spec->u.gradient.end_rgb[0] * 0x01010101,
        (unsigned int)spec->u.gradient.end_rgb[1] * 0x01010101,
        (unsigned int)spec->u.gradient.end_rgb[2] * 0x01010101);
}

VOID zune_tiled_gradient_intern_to_string(struct MUI_ImageSpec_intern *spec,
    STRPTR buf)
{
    sprintf(buf, "8:%ld,%08lx,%08lx,%08lx-%08lx,%08lx,%08lx",
        (int)spec->u.gradient.angle,
        (unsigned int)spec->u.gradient.start_rgb[0] * 0x01010101,
        (unsigned int)spec->u.gradient.start_rgb[1] * 0x01010101,
        (unsigned int)spec->u.gradient.start_rgb[2] * 0x01010101,
        (unsigned int)spec->u.gradient.end_rgb[0] * 0x01010101,
        (unsigned int)spec->u.gradient.end_rgb[1] * 0x01010101,
        (unsigned int)spec->u.gradient.end_rgb[2] * 0x01010101);
}
#endif

BOOL zune_gradientspec_setup(struct MUI_ImageSpec_intern *spec,
    struct MUI_RenderInfo *mri)
{
    spec->u.gradient.mri = mri;

    if (!(mri->mri_Flags & MUIMRI_TRUECOLOR))
    {
        /* the start colour's pen only: a palette screen draws a
         * gradient in that one colour (modules.c, imspec_gradientdraw.c);
         * an end pen as well took a palette entry nothing drew with */
        ULONG *rgbptr = spec->u.gradient.start_rgb;
        ULONG r = rgbptr[0] * 0x01010101;
        ULONG g = rgbptr[1] * 0x01010101;
        ULONG b = rgbptr[2] * 0x01010101;
        LONG pen;

        struct TagItem obp_tags[] = {
            {OBP_FailIfBad, FALSE},
            {TAG_DONE}
        };

        pen = ObtainBestPenA(mri->mri_Colormap, r, g, b, obp_tags);
        spec->u.gradient.start_pen_is_allocated = pen != -1;
        spec->u.gradient.start_pen = pen != -1 ? (ULONG)pen
            : FindColor(mri->mri_Colormap, r, g, b, -1);
        spec->u.gradient.end_pen_is_allocated = FALSE;

    }
    else
    {
        spec->u.gradient.start_pen_is_allocated = FALSE;
        spec->u.gradient.end_pen_is_allocated = FALSE;
    }

    return TRUE;
}

void zune_gradientspec_cleanup(struct MUI_ImageSpec_intern *spec)
{
    if (spec->u.gradient.start_pen_is_allocated)
    {
        ReleasePen(spec->u.gradient.mri->mri_Colormap,
            spec->u.gradient.start_pen);
        spec->u.gradient.start_pen_is_allocated = FALSE;
    }

    if (spec->u.gradient.end_pen_is_allocated)
    {
        ReleasePen(spec->u.gradient.mri->mri_Colormap,
            spec->u.gradient.end_pen);
        spec->u.gradient.end_pen_is_allocated = FALSE;
    }

    spec->u.gradient.mri = NULL;
}
