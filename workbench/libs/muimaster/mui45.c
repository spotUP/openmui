/* MUI 4/5 attributes of the core classes that MUI 3 programs never use
 * (Area's frame attributes, String's kept Textinput values and 64-bit
 * integer, its multiline drawing and MUI 5's placeholder) and String's
 * Textinput methods.
 * Built as the module Zmui45.mui (modules.h, classes/zmui45.c): a MUI 3
 * program never loads it, and the library keeps only the recognition of
 * the attributes and a call (modules.c). */
#include <string.h>
#include <ctype.h>
#include <exec/types.h>
#include <intuition/classusr.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/utility.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "modules.h"
#include "frame.h"
#include "imspec.h"
#include "classes/string_private.h"
#include "frameclip.c"

extern struct Library *MUIMasterBase;

/* Area's MUIA_FrameVisible and MUIA_FrameDynamic (ISG BOOL, TRUE and
 * FALSE by default, as MUI 5 answers them; MUI 3.8 does not know them).
 * FrameVisible FALSE (kept as MADF2_FRAMEOFF) draws the frame as a
 * phantom: its room is kept and its background painted where the frame
 * would be (Area's MUIM_Draw tests MADF2_FRAMEHIDDEN). FrameDynamic shows
 * the frame only while the pointer is over the object: hidden here, shown
 * by the window title module's hover (zwintitle.c), whose window is told
 * (zune_window_framedyn; Area tells it at Setup too). */
IPTR zune_area_mui45(Object *obj, ULONG attr, IPTR value, IPTR *store)
{
    struct MUI_AreaData *data = muiAreaData(obj);
    BOOL visible = attr == MUIA_FrameVisible;
    ULONG bit = visible ? MADF2_FRAMEOFF : MADF2_FRAMEDYNAMIC;

    if (store)
    {
        BOOL on = !!(data->mad_Flags2 & bit);
        *store = visible ? !on : on;
        return TRUE;
    }
    if (visible)
        value = !value;
    if (value)
        data->mad_Flags2 |= bit;
    else
        data->mad_Flags2 &= ~bit;
    /* what is drawn: hidden when asked, or dynamic and not hovered */
    if ((data->mad_Flags2 & MADF2_FRAMEOFF)
        || (data->mad_Flags2 & (MADF2_FRAMEDYNAMIC | MADF2_HOVERED))
            == MADF2_FRAMEDYNAMIC)
        data->mad_Flags2 |= MADF2_FRAMEHIDDEN;
    else
        data->mad_Flags2 &= ~MADF2_FRAMEHIDDEN;
    if (_flags(obj) & MADF_SETUP)
    {
        if (data->mad_Flags2 & MADF2_FRAMEDYNAMIC)
            zune_window_framedyn(_win(obj));
        if (_flags(obj) & MADF_CANDRAW)
            MUI_Redraw(obj, MADF_DRAWOBJECT | MADF_DRAWFRAME);
    }
    return TRUE;
}

/* Area's methods of AROS's Zune, which no MUI 3, 4 or 5 program sends
 * (MUIB_Area): MUIM_DrawBackgroundBuffered (the object's own background
 * into another RastPort, within its inner box), MUIM_QueryFrameCharacteristics
 * and MUIM_CreateFrameClippingRegion (the rounded frames' corner region,
 * into the message). Without the module they answer 0. */
IPTR zune_area_aros45(struct IClass *cl, Object *obj, Msg msg)
{
    struct MUI_AreaData *data = muiAreaData(obj);
    struct MUI_FrameSpec_intern tempframe;
    const struct MUI_FrameSpec_intern *frame;

    if (msg->MethodID == MUIM_DrawBackgroundBuffered)
    {
        struct MUIP_DrawBackgroundBuffered *m = (APTR)msg;

        if (!(data->mad_Flags & MADF_CANDRAW))
            return FALSE;
        zune_imspec_drawbuffered(data->mad_Background, m->rp,
            data->mad_RenderInfo, m->left, m->top, m->width, m->height,
            m->xoffset + m->left, m->yoffset + m->top, 0, m->left, m->top, 1,
            _mleft(obj), _mtop(obj), _mright(obj), _mbottom(obj));
        return TRUE;
    }
    if (!(data->mad_Flags & MADF_SETUP))
        return FALSE;
    frame = &muiGlobalInfo(obj)->mgi_Prefs->frames[MUIV_Frame_None];
    if (data->mad_Frame <= 100)
        frame = &muiGlobalInfo(obj)->mgi_Prefs->frames[data->mad_Frame];
    else if (zune_frame_spec_to_intern((CONST_STRPTR)data->mad_Frame,
        &tempframe))
        frame = &tempframe;
    if (msg->MethodID == MUIM_QueryFrameCharacteristics)
    {
        struct MUI_FrameCharacteristics *c =
            ((struct MUIP_QueryFrameCharacteristics *)msg)->characteristics;

        if (!c)
            return FALSE;
        c->border_width = frame->border_width;
        c->border_radius = frame->border_radius;
        c->has_rounded_corners = frame->border_radius > 0;
        return TRUE;
    }
    {
        struct MUIP_CreateFrameClippingRegion *m = (APTR)msg;
        struct MUI_FrameCharacteristics c;

        if (!m->clipinfo)
            return FALSE;
        c.border_width = frame->border_width;
        c.border_radius = frame->border_radius;
        c.has_rounded_corners = frame->border_radius > 0;
        if (c.has_rounded_corners
            && !(m->clipinfo = zune_frame_create_clip_region(m->left,
                m->top, m->width, m->height, c.border_radius)))
            return FALSE;
        return TRUE;
    }
}

/* String's 64-bit integer (MUIA_String_Integer64, MUI 4/5), in decimal
 * without a 64-bit division: 16 bits at a time */
static void format64(char *buffer, long long value)
{
    char digits[20];
    unsigned long long magnitude = value;
    unsigned int count = 0;

    if (value < 0)
    {
        *buffer++ = '-';
        magnitude = 0ULL - magnitude;
    }
    do
    {
        UWORD part[4];
        ULONG rem = 0;
        int i;

        part[0] = magnitude >> 48;
        part[1] = magnitude >> 32;
        part[2] = magnitude >> 16;
        part[3] = magnitude;
        for (i = 0; i < 4; i++)
        {
            ULONG cur = (rem << 16) | part[i];
            part[i] = cur / 10;
            rem = cur % 10;
        }
        magnitude = ((unsigned long long)part[0] << 48)
            | ((unsigned long long)part[1] << 32)
            | ((ULONG)part[2] << 16) | part[3];
        digits[count++] = '0' + rem;
    } while (magnitude);
    while (count)
        *buffer++ = digits[--count];
    *buffer = 0;
}

static long long parse64(CONST_STRPTR text)
{
    unsigned long long value = 0;
    BOOL negative = FALSE;

    while (*text == ' ' || *text == '\t')
        text++;
    if (*text == '-' || *text == '+')
        negative = *text++ == '-';
    while (*text >= '0' && *text <= '9')
    {
        unsigned digit = *text++ - '0';
        unsigned long long limit = negative ? 0x8000000000000000ULL :
            0x7fffffffffffffffULL;
        if (value > 922337203685477580ULL ||
            (value == 922337203685477580ULL && digit > (negative ? 8 : 7)))
        {
            value = limit;
            break;
        }
        value = (value << 3) + (value << 1) + digit;
    }
    return negative ? 0ULL - value : value;
}

/* String's marked range, ordered, as classes/string.c's
 * Buffer_GetMarkedRange (a copy: the attributes have no ops table) */
static BOOL Ti_MarkedRange(struct MUI_StringData *data, LONG *start,
    LONG *stop)
{
    LONG markstart, markstop, n = data->NumChars;

    if (TI_MARKED(data))
    {
        markstart = MIN(data->ext->TiMarkStart, data->ext->TiMarkEnd);
        markstop = MAX(data->ext->TiMarkStart, data->ext->TiMarkEnd);
        markstart = MIN(markstart, n);
        markstop = MIN(markstop + 1, n);
        if (markstart >= markstop)
            return FALSE;
    }
    else
    {
        markstart = MIN(data->MarkPos, (ULONG)n);
        markstop = MIN(data->BufferPos, (ULONG)n);
        if (markstart > markstop)
        {
            LONG t = markstart;
            markstart = markstop;
            markstop = t;
        }
        if (MULTICLICK_IS(data, MSDF_MULTICLICK1))
        {
            while (markstart > 0 && data->Buffer[markstart - 1] != ' ')
                markstart--;
            while (markstop < n && data->Buffer[markstop] != ' ')
                markstop++;
        }
        else if (MULTICLICK_IS(data, MSDF_MULTICLICK2))
        {
            markstart = 0;
            markstop = n;
        }
        if (markstart == markstop)
            return FALSE;
    }
    *start = markstart;
    *stop = markstop;
    return TRUE;
}

/* Convert a mouse or keyboard selection into a Textinput mark, which
 * stays put when the cursor moves. */
static void Ti_FreezeMark(struct MUI_StringData *data)
{
    LONG start, stop;

    if (TI_MARKED(data))
        return;
    data->msd_Flags &= ~(MSDF_TIMARK | MSDF_KEYMARKING);
    if (!(data->msd_Flags & MSDF_MARKING))
        return;
    if (Ti_MarkedRange(data, &start, &stop))
    {
        data->ext->TiMarkStart = start;
        data->ext->TiMarkEnd = stop - 1;
        data->msd_Flags |= MSDF_TIMARK;
    }
    else
        data->msd_Flags &= ~MSDF_MARKING;
}

/* A negative bound removes the mark. Setting one bound without a mark
 * marks that single character. Bounds may be given in either order. */
static void Ti_SetMark(struct MUI_StringData *data, BOOL end, LONG value)
{
    if (value < 0)
    {
        data->msd_Flags &= ~(MSDF_MARKING | MSDF_KEYMARKING | MSDF_TIMARK);
        return;
    }
    Ti_FreezeMark(data);
    if (!TI_MARKED(data))
    {
        data->ext->TiMarkStart = data->ext->TiMarkEnd = value;
        data->msd_Flags |= MSDF_MARKING | MSDF_TIMARK;
    }
    else if (end)
        data->ext->TiMarkEnd = value;
    else
        data->ext->TiMarkStart = value;
}

/* Inclusive bounds as MUIA_Textinput_MarkStart/End report them (end
 * TRUE: the end), -1 without a mark */
static __attribute__((noinline)) LONG Ti_GetMark(struct MUI_StringData *data,
    BOOL end)
{
    LONG markstart, markstop;

    if (TI_MARKED(data))
    {
        markstart = MIN(data->ext->TiMarkStart, data->ext->TiMarkEnd);
        markstop = MAX(data->ext->TiMarkStart, data->ext->TiMarkEnd);
        return MIN(end ? markstop : markstart, (LONG)data->NumChars);
    }
    if ((data->msd_Flags & MSDF_MARKING)
        && Ti_MarkedRange(data, &markstart, &markstop))
        return end ? markstop - 1 : markstart;
    return -1;
}

static const struct { ULONG attr; ULONG flag; } string_flags[] = {
    { MUIA_Textinput_Changed, MSDF_CHANGED },
    { MUIA_Textinput_ResetMarkOnCursor, MSDF_RESETMARK },
    { MUIA_Textinput_IsNumeric, MSDF_ISNUMERIC },
    { MUIA_Textinput_SetMin, MSDF_SETMIN },
    { MUIA_Textinput_SetMax, MSDF_SETMAX },
    { MUIA_Textinput_SetVMin, MSDF_SETVMIN },
    { MUIA_Textinput_SetVMax, MSDF_SETVMAX },
};

/* get(MUIA_Gadget_Gadget) of a String (string_private.h): for a program
 * that gets MUI 3.8 the gadget, made at the first get */
static IPTR string_gadget(struct MUI_StringData *data, IPTR *store)
{
    struct ZuneStringGadget *z = data->ext->gadget;

    if (!ZUNE_MUI38())
        return FALSE;
    *store = 0;
    if (!z)
    {
        if (!(z = AllocVec(sizeof(*z), MEMF_ANY | MEMF_CLEAR)))
            return TRUE;
        data->ext->gadget = z;
        data->msd_Flags |= MSDF_GADGET;
        z->g.Flags = GFLG_EXTENDED;
        z->g.GadgetType = GTYP_CUSTOMGADGET;
        z->g.SpecialInfo = &z->si;
        z->si.Extension = &z->sx;
        z->sx.Pens[0] = z->sx.ActivePens[0] = 1;
    }
    z->si.Buffer = data->Buffer;
    z->si.MaxChars = data->BufferSize;
    z->si.NumChars = data->NumChars;
    z->si.BufferPos = data->BufferPos;
    z->si.DispPos = data->DispPos;
    *store = (IPTR)&z->g;
    return TRUE;
}

static LONG Ml_LineOf(struct MUI_StringData *data, LONG pos);

/* String's MUI 4/5 attributes (classes/string.c gives every Textinput
 * attribute that is not a String one by another name, MUIA_String_Integer64
 * and MUIA_Gadget_Gadget; the extension is made): the Textinput values that
 * are only kept and answered (Changed, ResetMarkOnCursor, IsNumeric,
 * SetMin/Max/VMin/VMax, MinVal, MaxVal, WordWrap, Styles; Font only
 * answered), the mark (MarkStart, MarkEnd), CursorPos, Editable, NoInput,
 * Multiline. tag with store ZUNE_STRING_NEW: OM_NEW; tag without store:
 * OM_SET (2: the String is to be redrawn; Integer64 sets the contents, a
 * tag that changes nothing becomes TAG_IGNORE); tag and store: OM_NEW's
 * Integer64, its text into the buffer store; store alone: OM_GET of attr,
 * TRUE when answered (every other Textinput attribute 0). */
IPTR zune_string_mui45(Object *obj, struct MUI_StringData *data, ULONG attr,
    struct TagItem *tag, IPTR *store)
{
    struct MUI_StringExt *x = data->ext;
    IPTR value = tag ? tag->ti_Data : 0;
    BOOL init = store == ZUNE_STRING_NEW;
    unsigned int i;

    if (attr == MUIA_Gadget_Gadget)
        return string_gadget(data, store);

    if (attr == MUIA_String_Integer64)
    {
        char buffer[22];
        long long old;

        if (!tag)
        {
            x->integer64 = parse64(data->Buffer);
            *store = (IPTR)&x->integer64;
            return TRUE;
        }
        if (!value)
            return FALSE;
        if (store)
        {
            format64((char *)store, *(const long long *)value);
            return TRUE;
        }
        old = parse64(data->Buffer);
        format64(buffer, *(const long long *)value);
        set(obj, MUIA_String_Contents, buffer);
        if (old == parse64(data->Buffer))
            tag->ti_Tag = TAG_IGNORE;
        return TRUE;
    }
    if (init)
        store = NULL;
    for (i = 0; i < sizeof(string_flags) / sizeof(string_flags[0]); i++)
        if (string_flags[i].attr == attr)
        {
            if (store)
                *store = !!(data->msd_Flags & string_flags[i].flag);
            else if (value)
                data->msd_Flags |= string_flags[i].flag;
            else
                data->msd_Flags &= ~string_flags[i].flag;
            return TRUE;
        }
    switch (attr)
    {
    case MUIA_Textinput_MinVal:
        if (store)
            *store = x->TiMinVal;
        else
            x->TiMinVal = (LONG)value;
        break;
    case MUIA_Textinput_MaxVal:
        if (store)
            *store = x->TiMaxVal;
        else
            x->TiMaxVal = (LONG)value;
        break;
    case MUIA_Textinput_WordWrap:
        if (store)
            *store = x->TiWordWrap;
        else
            x->TiWordWrap = (UWORD)value;
        break;
    case MUIA_Textinput_Styles:
        if (store)
            *store = x->TiStyles;
        else
            x->TiStyles = (UBYTE)value;
        break;
    case MUIA_Textinput_Font:
        if (!store)
            return FALSE;
        *store = !!(data->msd_Flags & MSDF_FIXEDFONT);
        break;

    case MUIA_Textinput_CursorPos:
        if (store)
        {
            *store = MIN(data->BufferPos, data->NumChars);
            break;
        }
        /* (at OM_NEW it is MUIA_String_BufferPos) Moving the cursor
         * keeps the Textinput mark */
        Ti_FreezeMark(data);
        data->BufferPos = MIN((ULONG)value, data->NumChars);
        data->msd_RedrawReason = NEW_CONTENTS;
        return 2;

    case MUIA_Textinput_MarkStart:
    case MUIA_Textinput_MarkEnd:
        if (store)
        {
            *store = Ti_GetMark(data, attr == MUIA_Textinput_MarkEnd);
            break;
        }
        Ti_SetMark(data, attr == MUIA_Textinput_MarkEnd, (LONG)value);
        if (init)
            break;
        data->msd_RedrawReason = NEW_CONTENTS;
        return 2;

    case MUIA_Textinput_Editable:
        if (store)
            *store = !(data->msd_Flags & MSDF_NOINPUT);
        else if (init)
            _handle_bool_tag(data->msd_Flags, !value, MSDF_NOINPUT);
        else if (value && !(data->msd_Flags & MSDF_TINOINPUT))
            data->msd_Flags &= ~MSDF_NOINPUT;
        else if (!value)
            data->msd_Flags |= MSDF_NOINPUT;
        break;

    case MUIA_Textinput_NoInput:
        if (store)
            *store = !!(data->msd_Flags & MSDF_TINOINPUT);
        else if (init)
            _handle_bool_tag(data->msd_Flags, value,
                MSDF_NOINPUT | MSDF_TINOINPUT);
        break;

    /* a Multiline String's view, for Textinputscroll.mcc's scrollers */
    case MUIA_Textinput_TopLine:
    case MUIA_Textinput_LeftOffset:
        {
            LONG *first = attr == MUIA_Textinput_TopLine ? &x->MlTopLine
                : &x->MlLeftCol;

            if (store)
            {
                *store = *first;
                break;
            }
            if ((LONG)value < 0)
                value = 0;
            if (attr == MUIA_Textinput_TopLine)
                value = MIN((LONG)value, Ml_LineOf(data, data->NumChars));
            x->MlFree = TRUE;
            if (*first == (LONG)value)
                return TRUE;
            *first = value;
            data->msd_RedrawReason = NO_REASON;
            return 2;
        }

    case MUIA_Textinput_Length:
        if (!store)
            return FALSE;
        *store = data->NumChars;
        break;

    case MUIA_Textinput_Lines:
        if (!store)
            return FALSE;
        *store = Ml_LineOf(data, data->NumChars) + 1;
        break;

    /* Textinput.mcc: room for value bytes (a program's own TRUE asks for
     * one) */
    case MUIA_Textinput_AutoExpand:
        if (store)
            *store = 0;
        else if (value > data->BufferSize && !x->SecBuffer && !x->gadget)
        {
            STRPTR buf = AllocVec(value, MEMF_ANY);

            if (!buf)
                return FALSE;
            CopyMem(data->Buffer, buf, data->NumChars + 1);
            FreeVec(data->Buffer);
            data->Buffer = buf;
            data->BufferSize = value;
        }
        break;

    case MUIA_Textinput_Multiline:
        if (store)
            *store = !!(data->msd_Flags & MSDF_MULTILINE);
        else if (init)
            _handle_bool_tag(data->msd_Flags, value, MSDF_MULTILINE);
        break;

    default:
        /* Other Textinput attributes have no function here */
        if (!store)
            return FALSE;
        *store = 0;
        break;
    }
    return TRUE;
}

/* String's multiline lines end at '\n'; columns are character counts.
 * The library keeps its own Ml_LineStart/Ml_LineEnd for the keys; these
 * copies serve the drawing and the pointer below. */
static LONG Ml_LineStart(struct MUI_StringData *data, LONG pos)
{
    while (pos > 0 && data->Buffer[pos - 1] != '\n')
        pos--;
    return pos;
}

static LONG Ml_LineEnd(struct MUI_StringData *data, LONG pos)
{
    while (pos < (LONG)data->NumChars && data->Buffer[pos] != '\n')
        pos++;
    return pos;
}

static LONG Ml_LineOf(struct MUI_StringData *data, LONG pos)
{
    LONG line = 0, i;

    for (i = 0; i < pos; i++)
        if (data->Buffer[i] == '\n')
            line++;
    return line;
}

/* Start of a line; lines past the end give the last line */
static LONG Ml_LinePos(struct MUI_StringData *data, LONG line)
{
    LONG pos = 0, end;

    while (line-- > 0 && (end = Ml_LineEnd(data, pos)) < (LONG)data->NumChars)
        pos = end + 1;
    return pos;
}

static LONG Ml_Rows(Object *obj)
{
    return MAX(1, _mheight(obj) / _font(obj)->tf_YSize);
}

#define STRING_PEN(data) \
    ((data)->pens[((data)->msd_Flags & MSDF_ACTIVE) ? SP_ACTIVE : SP_INACTIVE])

/* String's TextM (classes/string.c): <unmarked><marked><unmarked> */
static void TextM(Object *obj, struct MUI_StringData *data,
    STRPTR text, WORD textlen, LONG markstart, LONG markend)
{
    struct RastPort *rp = _rp(obj);
    ULONG textpen = STRING_PEN(data);
    LONG len;

    len = MIN(markstart, textlen);
    len = MAX(len, 0);
    if (len)
    {
        SetABPenDrMd(rp, textpen, _pens(obj)[MPEN_BACKGROUND], JAM1);
        Text(rp, text, len);
        text += len;
        textlen -= len;
    }
    len = MIN(markend - len, textlen);
    len = MAX(len, 0);
    if (len)
    {
        SetABPenDrMd(_rp(obj), data->pens[SP_MARKTEXT],
            data->pens[SP_MARKBG], JAM2);
        Text(rp, text, len);
        text += len;
        textlen -= len;
    }
    if (textlen)
    {
        SetABPenDrMd(rp, textpen, _pens(obj)[MPEN_BACKGROUND], JAM1);
        Text(rp, text, textlen);
    }
    SetDrMd(rp, JAM1);
}

/* Scroll so that the cursor, in the line line that starts at start, is
 * visible */
static void Ml_Scroll(Object *obj, struct MUI_StringData *data, LONG line,
    LONG start)
{
    struct MUI_StringExt *x = data->ext;
    struct RastPort *rp = _rp(obj);
    LONG rows = Ml_Rows(obj), column = data->BufferPos - start, cell;
    STRPTR text = STRING_VISUAL(data) + start;

    if (line < x->MlTopLine)
        x->MlTopLine = line;
    else if (line >= x->MlTopLine + rows)
        x->MlTopLine = line - rows + 1;

    cell = TextLength(rp, column < Ml_LineEnd(data, start) - start ?
        text + column : (STRPTR)" ", 1);
    if (column < x->MlLeftCol)
        x->MlLeftCol = column;
    while (x->MlLeftCol < column && TextLength(rp,
            text + x->MlLeftCol, column - x->MlLeftCol) + cell
        > _mwidth(obj))
        x->MlLeftCol++;
}

/* The cursor's line (its start in *start), counted from the line of the
 * last draw when a key is all that happened since; *same then tells that
 * nothing but its row and the cursor's old one can differ from what is
 * shown (unless the text scrolls) */
static LONG Ml_CursorLine(struct MUI_StringData *data, LONG *start,
    BOOL *same)
{
    struct MUI_StringExt *x = data->ext;
    ULONG reason = data->msd_RedrawReason;
    LONG pos = data->BufferPos, old = x->MlDrawnPos, line = x->MlDrawnLine - 1;
    LONG added = reason == DO_ADDCHAR ? 1 : reason == DO_BACKSPACE ? -1 : 0;

    *start = Ml_LineStart(data, pos);
    *same = FALSE;
    if (line < 0 || !STRING_KEY_REASON(reason)
        || (LONG)data->NumChars != x->MlDrawnChars + added
        || (added && (pos != old + added || *start != x->MlDrawnStart)))
        return Ml_LineOf(data, pos);
    *same = TRUE;
    if (!added)
    {
        for (; old < pos; old++)
            if (data->Buffer[old] == '\n')
                line++;
        for (; old > pos; old--)
            if (data->Buffer[old - 1] == '\n')
                line--;
    }
    return line;
}

/* Letters, and the cursor on one, may reach a pixel or two out of their
 * box: the frame's inner spacing at both sides is cleared too */
static LONG Ml_LeftMargin(Object *obj)
{
    return _addleft(obj) >= 4 ? 2 : 0;
}

static LONG Ml_RightMargin(Object *obj)
{
    return _subwidth(obj) - _addleft(obj) >= 4 ? 2 : 0;
}

/* One row: the line at pos (its end returned), or, with first not -1, what
 * is right of the character before first, on a cleared background */
static LONG Ml_DrawRow(Object *obj, struct MUI_StringData *data, LONG row,
    LONG pos, LONG first, ULONG what, ULONG textpen, LONG markstart,
    LONG markstop)
{
    struct RastPort *rp = _rp(obj);
    struct TextExtent te;
    STRPTR text = STRING_VISUAL(data);
    LONG ysize = _font(obj)->tf_YSize, top = _mtop(obj) + row * ysize;
    LONG end = Ml_LineEnd(data, pos);
    LONG from = MIN(pos + data->ext->MlLeftCol, end), x = _mleft(obj), count;
    LONG shown = from;

    if (first >= 0)
    {
        LONG left = x;

        if (first - 1 > from)
        {
            /* the character before that is drawn over itself: it may
             * reach into the cleared part */
            if (first - 2 > from)
            {
                x += TextLength(rp, text + from, first - 2 - from);
                from = first - 2;
            }
            left = x + TextLength(rp, text + from, first - 1 - from);
        }
        else
            left -= Ml_LeftMargin(obj);
        DoMethod(obj, MUIM_DrawBackground, left, top, _mright(obj) - left + 1
            + Ml_RightMargin(obj), MIN(ysize, _mheight(obj)), left, top, 0);
    }
    top += rp->Font->tf_Baseline;
    /* (TextFit, the slow one, only for a line that may not fit, and from
     * the first character shown, for the same answer) */
    count = end - from;
    if (x + TextLength(rp, text + from, count) + 8 > _mright(obj))
        count = MAX(0, shown - from + (LONG)TextFit(rp, text + shown,
            end - shown, &te, NULL, 1, _mwidth(obj), ysize));
    Move(rp, x, top);
    if (what & ZUNE_SD_MARKED)
        TextM(obj, data, text + from, count, markstart - from,
            markstop - from);
    else
    {
        SetABPenDrMd(rp, textpen, _pens(obj)[MPEN_BACKGROUND], JAM1);
        Text(rp, text + from, count);
        if ((data->msd_Flags & MSDF_ACTIVE)
            && (LONG)data->BufferPos >= from
            && (LONG)data->BufferPos <= end)
        {
            SetABPenDrMd(rp, STRING_CURSORTEXT(data),
                data->pens[SP_CURSOR], JAM2);
            Move(rp, x + TextLength(rp, text + from,
                data->BufferPos - from), top);
            Text(rp, (LONG)data->BufferPos < end ?
                text + data->BufferPos : (STRPTR)" ", 1);
            SetDrMd(rp, JAM1);
        }
    }
    return end;
}

/* A Multiline String */
static void Ml_Draw(Object *obj, struct MUI_StringData *data, ULONG what,
    ULONG textpen, LONG markstart, LONG markstop)
{
    struct MUI_StringExt *x = data->ext;
    LONG ysize = _font(obj)->tf_YSize, rows = Ml_Rows(obj), row, pos;
    LONG line, start;
    BOOL same;
    APTR clip = (APTR)-1;       /* (NULL is a clip) */

    SetFont(_rp(obj), _font(obj));
    line = Ml_CursorLine(data, &start, &same);
    /* a cursor that moved comes into view again after a scroll */
    if (data->msd_RedrawReason > WENT_INACTIVE)
        x->MlFree = FALSE;
    if (!x->MlFree)
        Ml_Scroll(obj, data, line, start);

    if (same && (what & (ZUNE_SD_UPDATE | ZUNE_SD_MARKED)) == ZUNE_SD_UPDATE
        && x->MlTopLine == x->MlDrawnTop && x->MlLeftCol == x->MlDrawnLeft)
    {
        pos = data->BufferPos;
        if (start == x->MlDrawnStart)
            pos = MIN(pos, x->MlDrawnPos);
        else
            Ml_DrawRow(obj, data, x->MlDrawnLine - 1 - x->MlTopLine,
                x->MlDrawnStart, x->MlDrawnPos, what, textpen, 0, 0);
        Ml_DrawRow(obj, data, line - x->MlTopLine, start, pos, what, textpen,
            0, 0);
    }
    else
    {
        if (what & ZUNE_SD_UPDATE)
        {
            LONG left = _mleft(obj) - Ml_LeftMargin(obj);

            DoMethod(obj, MUIM_DrawBackground, left, _mtop(obj),
                _mright(obj) - left + 1 + Ml_RightMargin(obj), _mheight(obj),
                left, _mtop(obj), 0);
        }
        if (x->MlFree)
            pos = Ml_LinePos(data, x->MlTopLine);
        else
            for (pos = start, row = line; row > x->MlTopLine; row--)
                pos = Ml_LineStart(data, pos - 1);
        for (row = 0;; row++)
        {
            if (row == rows)
            {
                /* the upper part of a line that does not fit */
                LONG rest = _mheight(obj) - rows * ysize;

                if (rest <= 0)
                    break;
                clip = MUI_AddClipping(muiRenderInfo(obj), _mleft(obj),
                    _mtop(obj) + rows * ysize, _mwidth(obj), rest);
            }
            pos = Ml_DrawRow(obj, data, row, pos, -1, what, textpen,
                markstart, markstop) + 1;
            if (row == rows || pos > (LONG)data->NumChars)
                break;
        }
        if (clip != (APTR)-1)
            MUI_RemoveClipping(muiRenderInfo(obj), clip);
    }

    /* A full draw may be clipped to a window's damage: only an update
     * tells what is shown */
    x->MlDrawnLine = (what & (ZUNE_SD_UPDATE | ZUNE_SD_MARKED))
        == ZUNE_SD_UPDATE && (data->msd_Flags & MSDF_ACTIVE) && !x->MlFree
        ? line + 1 : 0;
    x->MlDrawnStart = start;
    x->MlDrawnPos = data->BufferPos;
    x->MlDrawnChars = data->NumChars;
    x->MlDrawnTop = x->MlTopLine;
    x->MlDrawnLeft = x->MlLeftCol;
}

/* String's MUIM_Draw for a placeholder (an empty inactive String with
 * MUIA_String_Placeholder), a Multiline String or a MUI 3.8 program's
 * gadget (string_private.h): what is ZUNE_SD_*; textpen and the marked
 * range (ZUNE_SD_MARKED) for the multiline one. */
void zune_string_draw45(Object *obj, struct MUI_StringData *data,
    ULONG what, ULONG textpen, LONG markstart, LONG markstop)
{
    struct RastPort *rp = _rp(obj);
    struct TextExtent te;

    if (what & ZUNE_SD_GADGET)
    {
        struct ZuneStringGadget *z = data->ext->gadget;
        UBYTE pen = (data->msd_Flags & MSDF_ACTIVE) ? z->sx.ActivePens[1]
            : z->sx.Pens[1];

        if (pen != ZSG_BACKPEN)
        {
            SetAPen(rp, pen);
            RectFill(rp, _mleft(obj), _mtop(obj), _mright(obj),
                _mbottom(obj));
        }
        else if (what & ZUNE_SD_UPDATE)
            DoMethod(obj, MUIM_DrawBackground, _mleft(obj), _mtop(obj),
                _mwidth(obj), _mheight(obj), _mleft(obj), _mtop(obj), 0);
        return;
    }

    if (what == ZUNE_SD_PLACEHOLDER)
    {
        ULONG style = rp->AlgoStyle;
        LONG count, left = _mleft(obj), width;

        DoMethod(obj, MUIM_DrawBackground, _mleft(obj), _mtop(obj),
            _mwidth(obj), _mheight(obj), _mleft(obj), _mtop(obj), 0);
        SetFont(rp, _font(obj));
        SetSoftStyle(rp, FSF_ITALIC, AskSoftStyle(rp));
        count = TextFit(rp, data->ext->placeholder, strlen(data->ext->placeholder),
            &te, NULL, 1, _mwidth(obj), _mheight(obj));
        width = TextLength(rp, data->ext->placeholder, count);
        if (data->msd_Align == MUIV_String_Format_Center)
            left += (_mwidth(obj) - width) / 2;
        else if (data->msd_Align == MUIV_String_Format_Right)
            left += _mwidth(obj) - width;
        SetABPenDrMd(rp, _pens(obj)[MPEN_SHADOW],
            _pens(obj)[MPEN_BACKGROUND], JAM1);
        Move(rp, left, _mtop(obj) + ((_mheight(obj) - rp->Font->tf_YSize) / 2)
            + rp->Font->tf_Baseline);
        Text(rp, data->ext->placeholder, count);
        SetSoftStyle(rp, style, AskSoftStyle(rp));
        return;
    }

    Ml_Draw(obj, data, what, textpen, markstart, markstop);
}

/* A Multiline String's buffer position at a point; outside the rows it is
 * in the line beyond */
LONG zune_string_pos_at(Object *obj, struct MUI_StringData *data, LONG x,
    LONG y)
{
    struct MUI_StringExt *ext = data->ext;
    struct RastPort *rp = _rp(obj);
    struct TextExtent te;
    LONG ysize = _font(obj)->tf_YSize, row, start, end, from;

    row = y < _mtop(obj) ? -1 : (y - _mtop(obj)) / ysize;
    start = Ml_LinePos(data, MAX(0, ext->MlTopLine + row));
    end = Ml_LineEnd(data, start);
    from = MIN(start + ext->MlLeftCol, end);
    if (x <= _mleft(obj))
        return from;
    SetFont(rp, _font(obj));
    return from + TextFit(rp, STRING_VISUAL(data) + from, end - from, &te,
        NULL, 1, x - _mleft(obj), ysize);
}

/* String's Textinput methods (MUI 4/5): a program sends them, or
 * classes/string.c sends a key as one in a program that gets MUI 4/5, so
 * that a subclass sees it (MSDF_INEVENT: the event handler notifies and
 * redraws afterwards from the pending bits in msd_Flags; else the method
 * does). What a method shares with a key is the library's String_Edit
 * (ops->edit, an SE_* operation); the rest edits through the ops' buffer
 * helpers. */
#define TI_MULTILINE(data) ((data)->msd_Flags & MSDF_MULTILINE)

/* The methods that are one editing operation; writable: nothing without
 * MUIA_Textinput_Editable */
static const struct { ULONG method; UBYTE op; UBYTE writable; } ti_edits[] =
{
    { MUIM_Textinput_HandleChar, SE_CHAR, 0 },
    { MUIM_Textinput_DoBS, SE_BS, 1 }, { MUIM_Textinput_DoBSSOL, SE_BSSOL, 1 },
    { MUIM_Textinput_DoDel, SE_DEL, 1 },
    { MUIM_Textinput_DoDelEOL, SE_DELEOL, 1 },
    { MUIM_Textinput_DoCopy, SE_COPY, 0 }, { MUIM_Textinput_DoCut, SE_CUT, 0 },
    { MUIM_Textinput_DoCopyCut, SE_CUT, 0 },
    { MUIM_Textinput_DoPaste, SE_PASTE, 1 },
    { MUIM_Textinput_DoLeft, MUIKEY_LEFT, 0 },
    { MUIM_Textinput_DoRight, MUIKEY_RIGHT, 0 },
    { MUIM_Textinput_DoPrevWord, MUIKEY_WORDLEFT, 0 },
    { MUIM_Textinput_DoNextWord, MUIKEY_WORDRIGHT, 0 },
    { MUIM_Textinput_DoLineStart, MUIKEY_LINESTART, 0 },
    { MUIM_Textinput_DoLineEnd, MUIKEY_LINEEND, 0 },
    { MUIM_Textinput_DoTop, MUIKEY_TOP, 0 },
    { MUIM_Textinput_DoBottom, MUIKEY_BOTTOM, 0 },
    { MUIM_Textinput_DoUp, MUIKEY_UP, 0 }, { MUIM_Textinput_DoDown, MUIKEY_DOWN, 0 },
    { MUIM_Textinput_DoPageUp, MUIKEY_PAGEUP, 0 },
    { MUIM_Textinput_DoPageDown, MUIKEY_PAGEDOWN, 0 },
};

/* Read a file into a new buffer of at most max bytes, NUL-terminated */
static __attribute__((noinline)) STRPTR Ti_ReadFile(CONST_STRPTR name, ULONG max)
{
    BPTR file = Open(name, MODE_OLDFILE);
    STRPTR text;
    LONG length;

    if (!file)
        return NULL;
    text = AllocVec(max, MEMF_ANY);
    length = text ? Read(file, text, max - 1) : -1;
    Close(file);
    if (length < 0)
    {
        FreeVec(text);
        return NULL;
    }
    text[length] = 0;
    return text;
}

/* Find the decimal number at or just before the cursor and add delta */
static __attribute__((noinline)) BOOL Ti_AddToNumber(struct MUI_StringData *data,
    const struct ZuneStringOps *ops, LONG delta)
{
    STRPTR buf = data->Buffer;
    LONG pos = MIN(data->BufferPos, data->NumChars), start, stop, value = 0;
    char number[22];
    LONG length;

    if (!isdigit(buf[pos]) && pos > 0 && isdigit(buf[pos - 1]))
        pos--;
    if (!isdigit(buf[pos]))
        return FALSE;
    for (start = pos; start > 0 && isdigit(buf[start - 1]); start--);
    for (stop = pos; stop < data->NumChars && isdigit(buf[stop]); stop++);
    if (start > 0 && buf[start - 1] == '-')
        start--;
    StrToLong(&buf[start], &value);
    format64(number, (long long)value + delta);
    length = strlen(number);
    if (data->NumChars - (stop - start) + length >= data->BufferSize)
        return FALSE;
    pos = data->BufferPos;
    ops->buffer_delete(data, start, stop);
    ops->buffer_insert(data, start, number, length);
    data->BufferPos = MIN(pos, (LONG)data->NumChars);
    return TRUE;
}

IPTR zune_string_textinput(struct IClass *cl, Object *obj, Msg msg,
    const struct ZuneStringOps *ops)
{
    struct MUI_StringData *data = INST_DATA(cl, obj);
    BOOL writable = !(data->msd_Flags & MSDF_NOINPUT);
    BOOL edited = FALSE, moved = FALSE;
    IPTR retval = TRUE;
    ULONG pending = 0;
    LONG start, stop;
    unsigned int i;

    /* the marks are in the extension (classes/string_private.h) */
    if (!ops->ext(data))
        return 0;
    for (i = 0; i < sizeof(ti_edits) / sizeof(ti_edits[0]); i++)
        if (ti_edits[i].method == msg->MethodID)
        {
            if (ti_edits[i].writable && !writable)
                return 0;
            pending = ops->edit(cl, obj, data, ti_edits[i].op,
                msg->MethodID == MUIM_Textinput_DoCopyCut ? 1 :
                (LONG)((struct MUIP_Textinput_HandleChar *)msg)->ch);
            if (msg->MethodID == MUIM_Textinput_HandleChar)
                retval = !!(pending & TIP_EDITED);
            goto done;
        }

    switch (msg->MethodID)
    {
    case MUIM_Textinput_DoBSWord:
    case MUIM_Textinput_DoDelWord:
        if (!writable)
            return 0;
        if (!(edited = ops->kill_marked(data)))
        {
            stop = data->BufferPos;
            if (msg->MethodID == MUIM_Textinput_DoBSWord)
                edited = ops->buffer_delete(data,
                    ops->prev_word(data, stop), stop);
            else
                edited = ops->buffer_delete(data, stop,
                    ops->succ_word(data, stop));
        }
        break;

    case MUIM_Textinput_DoDelLine:
    case MUIM_Textinput_DoCutLine:
        if (!writable)
            return 0;
        start = 0;
        stop = data->NumChars;
        if (TI_MULTILINE(data))
        {
            /* The current line with its newline */
            start = Ml_LineStart(data, data->BufferPos);
            stop = Ml_LineEnd(data, data->BufferPos);
            if (stop < (LONG)data->NumChars)
                stop++;
            else if (start > 0)
                start--;
        }
        if (msg->MethodID == MUIM_Textinput_DoCutLine && stop > start
            && !(data->msd_Flags & MSDF_SECRET))
            ops->clip_write(data->Buffer + start, stop - start);
        data->msd_Flags &= ~(MSDF_MARKING | MSDF_TIMARK);
        edited = ops->buffer_delete(data, start, stop);
        break;

    case MUIM_Textinput_DoMarkStart:
        Ti_FreezeMark(data);
        data->msd_Flags &= ~MSDF_TIMARK;
        data->MarkPos = data->BufferPos;
        data->msd_Flags &= ~MSDF_MULTICLICK;
        data->msd_Flags |= MSDF_MARKING | MSDF_KEYMARKING;
        moved = TRUE;
        break;

    case MUIM_Textinput_DoMarkAll:
        data->ext->TiMarkStart = 0;
        data->ext->TiMarkEnd = data->NumChars;
        data->BufferPos = data->NumChars;
        data->msd_Flags &= ~MSDF_KEYMARKING;
        data->msd_Flags |= MSDF_MARKING | MSDF_TIMARK;
        moved = TRUE;
        break;

    case MUIM_Textinput_DoToggleCase:
    case MUIM_Textinput_DoToggleCaseEOW:
        if (!writable)
            return 0;
        stop = msg->MethodID == MUIM_Textinput_DoToggleCase ?
            MIN(data->BufferPos + 1, data->NumChars) :
            ops->word_end(data, data->BufferPos);
        for (start = data->BufferPos; start < stop; start++)
        {
            UBYTE c = data->Buffer[start];
            data->Buffer[start] = ToUpper(c) != c ? ToUpper(c) : ToLower(c);
            edited = TRUE;
        }
        data->BufferPos = MAX((LONG)data->BufferPos, stop);
        break;

    case MUIM_Textinput_DoIncrementDec:
    case MUIM_Textinput_DoDecrementDec:
        if (!writable)
            return 0;
        edited = Ti_AddToNumber(data, ops,
            msg->MethodID == MUIM_Textinput_DoIncrementDec ? 1 : -1);
        break;

    case MUIM_Textinput_InsertText:
    case MUIM_Textinput_AppendText:
        {
            struct MUIP_Textinput_InsertText *m = (APTR)msg;
            BOOL append = msg->MethodID == MUIM_Textinput_AppendText;
            LONG count = ops->buffer_insert(data,
                append ? data->NumChars : data->BufferPos, m->text, m->len);

            if (!append)
                data->BufferPos += count;
            edited = count > 0;
        }
        break;

    case MUIM_Textinput_SaveToFile:
        {
            struct MUIP_Textinput_SaveToFile *m = (APTR)msg;
            BPTR file = Open(m->filename, MODE_NEWFILE);

            if (!file)
                return FALSE;
            retval = Write(file, data->Buffer, data->NumChars)
                == data->NumChars;
            Close(file);
            return retval;
        }

    case MUIM_Textinput_LoadFromFile:
    case MUIM_Textinput_InsertFromFile:
        {
            struct MUIP_Textinput_LoadFromFile *m = (APTR)msg;
            STRPTR text = Ti_ReadFile(m->filename, data->BufferSize);

            if (!text)
                return FALSE;
            if (msg->MethodID == MUIM_Textinput_LoadFromFile)
            {
                data->msd_Flags &= ~(MSDF_MARKING | MSDF_TIMARK);
                ops->buffer_delete(data, 0, data->NumChars);
                data->BufferPos = 0;
            }
            data->BufferPos += ops->buffer_insert(data, data->BufferPos,
                text, -1);
            FreeVec(text);
            edited = TRUE;
        }
        break;

    case MUIM_Textinput_Acknowledge:
        ops->acknowledge(cl, obj, data);
        return TRUE;

    case MUIM_Textinput_DoNextGadget:
        if (muiRenderInfo(obj) && _win(obj))
            set(_win(obj), MUIA_Window_ActiveObject,
                MUIV_Window_ActiveObject_Next);
        return TRUE;

    default:
        /* Undo, file requesters, popups and URLs are not available in a
         * String */
        return 0;
    }

    if (edited)
    {
        data->msd_RedrawReason = NEW_CONTENTS;
        data->msd_Flags |= MSDF_CHANGED;
        pending = TIP_EDITED | TIP_UPDATE;
    }
    else if (moved)
    {
        if (data->msd_RedrawReason == NO_REASON)
            data->msd_RedrawReason = MOVE_CURSOR;
        pending = TIP_UPDATE;
    }

done:
    if (data->msd_Flags & MSDF_INEVENT)
    {
        data->msd_Flags |= pending << MSDF_TIP_SHIFT;
        return retval;
    }
    if (pending & TIP_EDITED)
    {
        data->msd_Flags &= ~MSDF_ACKED;
        SetSuperAttrs(cl, obj, MUIA_String_Contents, (IPTR)data->Buffer,
            MUIA_Textinput_Contents, (IPTR)data->Buffer, TAG_DONE);
    }
    if (pending)
        MUI_Redraw(obj, MADF_DRAWUPDATE);
    return retval;
}

/* Window's case-sensitive menu shortcuts (MUI 5's
 * MUIA_Menustrip_CaseSensitive; classes/window.c asks the strip and calls
 * this with the native menus and the key): the first enabled item whose
 * displayed command string is the key is triggered as a menu pick does
 * (check state, MUIA_Menuitem_Trigger with a copy of the item, the
 * application's and the window's MenuAction, the application's ReturnID),
 * stopping when the window closes. TRUE when one was found. */
#include <intuition/intuition.h>
#include <libraries/gadtools.h>
static struct MenuItem *FindCaseShortcut(struct MenuItem *item, UBYTE key)
{
    for (; item; item = item->NextItem)
    {
        Object *object = (Object *)GTMENUITEM_USERDATA(item);
        STRPTR shortcut = NULL;
        IPTR command = FALSE;
        struct MenuItem *sub;
        if (!(item->Flags & ITEMENABLED)) continue;
        if (object)
        {
            get(object, MUIA_Menuitem_CommandString, &command);
            get(object, MUIA_Menuitem_Shortcut, &shortcut);
            if (shortcut == (STRPTR)MUIV_Menuitem_Shortcut_Check)
                get(object, MUIA_Menuitem_Title, &shortcut);
            if (!command && shortcut && shortcut[0] == key && !shortcut[1])
                return item;
        }
        if (item->SubItem && (sub = FindCaseShortcut(item->SubItem, key)))
            return sub;
    }
    return NULL;
}


BOOL zune_window_case_shortcut(Object *win, struct Menu *menu, ULONG key)
{
    for (; menu; menu = menu->NextMenu)
    {
        struct MenuItem *item, selected;
        Object *object, *app = _app(win);
        struct ZuneWindowGuard guard = {0};
        IPTR id = 0;

        if (!(menu->Flags & MENUENABLED)
            || !(item = FindCaseShortcut(menu->FirstItem, key)))
            continue;
        object = (Object *)GTMENUITEM_USERDATA(item);
        selected = *item;
        get(object, MUIA_UserData, &id);
        ZuneWatchWindow(win, &guard);
        if (selected.Flags & CHECKIT)
        {
            if (selected.Flags & MENUTOGGLE) selected.Flags ^= CHECKED;
            else selected.Flags |= CHECKED;
            set(object, MUIA_Menuitem_Checked, !!(selected.Flags & CHECKED));
            if (guard.closed) return TRUE;
        }
        set(object, MUIA_Menuitem_Trigger, &selected);
        if (guard.closed) return TRUE;
        set(app, MUIA_Application_MenuAction, id);
        if (guard.closed) return TRUE;
        set(win, MUIA_Window_MenuAction, id);
        if (guard.closed) return TRUE;
        DoMethod(app, MUIM_Application_ReturnID, id);
        if (!guard.closed) ZuneUnwatchWindow(win, &guard);
        return TRUE;
    }
    return FALSE;
}

/* Window's IDCMP_MENUVERIFY (only windows of programs that get MUI 4/5 ask
 * for it): MUIM_Menustrip_WillOpen before a menu opens, the message
 * answered after it (or by the window's closing). TRUE: answered. */
BOOL zune_window_menu_verify(Object *win, Object *strip,
    struct IntuiMessage *imsg)
{
    struct ZuneWindowGuard guard = {0};

    if (strip && imsg->Code == MENUHOT)
    {
        guard.menu_message = imsg;
        ZuneWatchWindow(win, &guard);
        DoMethod(strip, MUIM_Menustrip_WillOpen);
        if (guard.closed)
            return TRUE;
        ZuneUnwatchWindow(win, &guard);
    }
    ReplyMsg((struct Message *)imsg);
    return TRUE;
}
