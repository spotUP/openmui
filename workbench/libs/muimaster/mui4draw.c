/* What only windows with MUI 4 settings draw (modules.h): the text colours
 * of the font presets (MUICFG_FontPen_*, #14). Built as the module
 * Zmui4draw.mui (classes/zmui4draw.c), which the library loads at the
 * setup of a window whose settings have such an item (mui4_draw). Without
 * it, or without memory, text keeps the normal text pen. */
#include <exec/types.h>
#include <exec/memory.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "prefs.h"
#include "textengine.h"
#include "penspec.h"
#include "mui4spec.h"
#include "modules.h"
#include "classes/area.h"
#include "classes/window.h"

extern struct Library *MUIMasterBase;

/* The colours' pens, once per window setup: drawing looks them up by the
 * preset the object keeps in mad_Flags2, no parent walk, no spec parsed per
 * text. They are kept behind the render info's tail, which is replaced by a
 * longer one the first time (MRIF_FONTPENS) and stays so until the window
 * is disposed; at setup nobody holds a pointer into it. A setting that has
 * no colour item may have the colour in the font itself ("XEN/8/cb7ffff"),
 * as earlier versions of this fork saved it. */
static void mui4_open_pens(Object *obj, struct MUI_RenderInfo *mri)
{
    LONG *fontpen;
    CONST_STRPTR spec;
    LONG pen, rgb;
    int i;

    if (!(mri->mri_Flags & MRIF_FONTPENS))
    {
        struct MUI_RenderInfoTail *tail = AllocVec(sizeof(*tail)
            + 7 * sizeof(LONG), MEMF_ANY | MEMF_CLEAR);

        if (!tail)
            return;
        CopyMem(mri->mri_Tail, tail, sizeof(*tail));
        FreeVec(mri->mri_Tail);
        mri->mri_Tail = tail;
        mri->mri_Flags |= MRIF_FONTPENS;
    }
    fontpen = mri->mri_Tail->FontPen;
    for (i = 1; i <= 6; i++)
    {
        pen = -1;
        if ((spec = (CONST_STRPTR)DoMethod(muiGlobalInfo(obj)->mgi_Configdata,
                MUIM_Configdata_GetString, MUICFG_FontPen_Normal + i - 1))
            && spec[0])
            pen = MUI_ObtainPen(mri, (struct MUI_PenSpec *)spec, 0);
        else if ((spec = muiGlobalInfo(obj)->mgi_Prefs->fonts[i])
            && (rgb = mui4_font_color(spec)) >= 0)
            pen = zune_obtain_rgb_pen(mri, rgb);
        if (pen != -1)
        {
            fontpen[i] = pen;
            fontpen[0] |= 1 << i;
        }
    }
}

static void mui4_close_pens(struct MUI_RenderInfo *mri)
{
    LONG *fontpen = mri->mri_Tail->FontPen;
    int i;

    for (i = 1; i <= 6; i++)
        if (fontpen[0] & (1 << i))
            MUI_ReleasePen(mri, fontpen[i]);
    fontpen[0] = 0;
}

/* The font preset (1 Normal .. 6 Big) whose colour the object takes, kept
 * in mad_Flags2 (MADF2_FONTPEN). Found as its font is: its own preset, or
 * its parent's (set up first), Normal under the window. Other presets and
 * TextFont pointers: 0, none. */
static void mui4_area_setup(Object *obj)
{
    struct MUI_AreaData *data = muiAreaData(obj);
    IPTR preset = data->mad_FontPreset;
    ULONG i = 0;

    if (preset == MUIV_Font_Inherit)
        i = _parent(obj) != NULL && _parent(obj) != _win(obj)
            ? (muiAreaData(_parent(obj))->mad_Flags2 & MADF2_FONTPEN)
                >> MADF2_FONTPEN_SHIFT
            : -MUIV_Font_Normal;
    else if (preset >= MUIV_Font_Big)   /* -6 .. -1 */
        i = -preset;
    data->mad_Flags2 = (data->mad_Flags2 & ~MADF2_FONTPEN)
        | (i << MADF2_FONTPEN_SHIFT);
}

/* The pen for text in the text pen: the colour of the object's preset, or
 * the text pen when the window has none for it */
static ULONG mui4_font_pen(Object *obj)
{
    struct MUI_RenderInfo *mri = muiRenderInfo(obj);
    ULONG i = (muiAreaData(obj)->mad_Flags2 & MADF2_FONTPEN)
        >> MADF2_FONTPEN_SHIFT;

    return (mri->mri_Flags & MRIF_FONTPENS)
        && (mri->mri_Tail->FontPen[0] & (1 << i))
        ? MUIPEN(mri->mri_Tail->FontPen[i]) : _pens(obj)[MPEN_TEXT];
}

/* Text drawn in the text pen in mui4_font_pen; highlight pens are left
 * alone. FgPen is a signed BYTE: compared unsigned, pens >= 128 match. */
static void mui4_text_draw(ZText *text, Object *obj, WORD left, WORD right,
    WORD top)
{
    struct RastPort *rp = _rp(obj);
    ULONG text_pen = _pens(obj)[MPEN_TEXT], pen;

    if ((UBYTE)rp->FgPen != text_pen
        || (pen = mui4_font_pen(obj)) == text_pen)
    {
        zune_text_draw_plain(text, obj, left, right, top);
        return;
    }
    SetAPen(rp, pen);
    zune_text_draw_plain(text, obj, left, right, top);
    SetAPen(rp, text_pen);
}
