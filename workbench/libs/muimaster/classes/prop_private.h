/* Prop's instance data and its scaling of Entries/Visible/First to
 * propgclass's 16 bits, as classes/prop.c and the custom knob module
 * (propknob.c, Zpropknob.mui) read them */
#ifndef _ZUNE_PROP_PRIVATE_H
#define _ZUNE_PROP_PRIVATE_H

#include <exec/types.h>
#include "support.h"

#define SCALE16_METHOD 2        /* 1 or 2 */

#if SCALE16_METHOD != 1
#define calcscale16(x)
#endif

struct Prop_DATA
{
    ULONG entries;
    LONG first;
    ULONG visible;
    LONG deltafactor;
#if SCALE16_METHOD == 1
    ULONG scale16;
#endif
    UWORD gadgetid;             /* a Gadget's GadgetID is a UWORD */
    /* Sizes come from horiz (AskMinMax); a bitmap prop background fixes
     * the thickness across: imgsize is that thickness + 1, 0 none */
    UWORD imgsize;

    UBYTE horiz;
    UBYTE usewinborder;
    /* Custom scrollbar type (prefs): MUI draws the knob, no propgclass */
    UBYTE custom;

    Object *prop_object;
    struct MUI_EventHandlerNode ehn;
    LONG drag_click;            /* pointer offset in the knob, -1 idle */
    struct MUI_ImageSpec_intern *knob_img;
    /* (Zune's custom scrollbar buffers and display hook, 48 bytes, were
     * AROS-only: never set on AmigaOS 3, gone in trim1) */
};

#if SCALE16_METHOD == 1
/*
 * Inactive SCALE16_METHOD == 1 alternative: compute cached 16.16 scale from
 * Entries. Requires live instance, no allocation or result. Current file
 * selects method 2, so this definition is not compiled.
 */
static void calcscale16(struct Prop_DATA *data)
{
    if (data->entries < 65535)
    {
        data->scale16 = 0x10000;
    }
    else
    {
        unsigned long long v =
            ZuneDiv64(((unsigned long long)data->entries) * 0x10000, 65535,
                NULL);

        data->scale16 = (ULONG) v;
    }
}
#endif

/*
 * Convert an unsigned logical value to native scale using instance Entries.
 * Active method 2 is identity below 65536, otherwise truncates value times
 * 65535 divided by Entries using a wide intermediate. Does not clamp
 * incoherent values; returns converted ULONG, no ownership change.
 */
static ULONG downscale(struct Prop_DATA *data, ULONG val)
{
#if SCALE16_METHOD == 1
    if (data->scale16 != 0x10000)
    {
        unsigned long long v =
            ((unsigned long long)val) * 0x10000 / data->scale16;
        val = (ULONG) v;
    }
#else
    if (data->entries >= 0x10000)
    {
        unsigned long long v =
            ZuneDiv64(((unsigned long long)val) * 65535, data->entries, NULL);
        val = (ULONG) v;
    }

#endif
    return val;
}

/*
 * Convert a native unsigned value back to logical units. Active method 2 is
 * identity below 65536 Entries, otherwise truncates value times Entries
 * divided by 65535. Requires live instance; no validation or ownership
 * change.
 */
static ULONG upscale(struct Prop_DATA *data, ULONG val)
{
#if SCALE16_METHOD == 1
    if (data->scale16 != 0x10000)
    {
        unsigned long long v =
            ((unsigned long long)val) * data->scale16 / 0x10000;
        val = (ULONG) v;
    }
#else
    if (data->entries >= 0x10000)
    {
        unsigned long long v =
            ZuneDiv64(((unsigned long long)val) * data->entries, 65535, NULL);
        val = (ULONG) v;
    }
#endif
    return val;
}

#endif
