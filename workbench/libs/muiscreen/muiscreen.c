/*
 * muiscreen.library for AmigaOS 3 (m68k): MUI's public screen library,
 * written for OpenMUI from the behaviour of MUI 3.8's muiscreen.library
 * 19.12 (~/Projects/Knowledge/amiga/mui-38-muiscreen-library.md; nothing
 * of it copied). The same function table, file format and screen
 * process, without MUI's private muigfx/muilowlevel libraries.
 *
 *   -30 AllocPubScreenDesc(src a0)     -36 FreePubScreenDesc(desc a0)
 *   -42 OpenPubFile(name a0, mode d0)  -48 ClosePubFile(pf a0)
 *   -54 ReadPubFile(pf a0)             -60 WritePubFile(pf a0, desc a1)
 *   -66 OpenPubScreen(desc a0)         -72 ClosePubScreen(name a0)
 *   -78 AddInfoClient(sic a0)          -84 RemInfoClient(sic a0)
 *   -90 private: a desc from the Workbench screen (desc a0, flags d0)
 *   -96 private: (MUI draws a screen's background; here: nothing)
 *
 * Each screen it opens has a process of its own, "MUI-PubScreen-<name>":
 * it waits for the close gadget, CTRL-C (MUIS_ClosePubScreen) and, with
 * AutoClose, Intuition's signal that the last visitor left; then it makes
 * the screen private (which fails while visitors remain: the screen stays)
 * and closes it.
 */

#include <exec/types.h>
#include <exec/resident.h>
#include <exec/libraries.h>
#include <exec/semaphores.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <intuition/imageclass.h>
#include <intuition/gadgetclass.h>
#include <graphics/gfxbase.h>
#include <graphics/text.h>
#include <graphics/rastport.h>
#include <libraries/iffparse.h>
#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>
#include <utility/hooks.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/iffparse.h>
#include <proto/diskfont.h>
#include <proto/datatypes.h>
#include <libraries/mui.h>
#include <libraries/muiscreen.h>

#define LIBNAME "muiscreen.library"
#define VERSION 19
/* 19.1: below MUI 3.8's 19.12, so the installer keeps a real MUI's own one */
#define REVISION 1
#define VSTRING "muiscreen.library 19.1 (06.12.2026) OpenMUI"

#ifndef REG
#define REG(r, a) a __asm(#r)
#endif
#define DESC_SIZE 1084
#define DESC_VERSION 19
#define PROC_PREFIX "MUI-PubScreen-"
#define MAGIC1 0xB72F4A2DUL
#define MAGIC2 0x37651FD7UL

_Static_assert(sizeof(struct MUI_PubScreenDesc) == DESC_SIZE, "desc size");

struct MSBase
{
    struct Library lib;
    UWORD pad;
    BPTR seglist;
    struct SignalSemaphore screens;  /* OpenPubScreen / ClosePubScreen */
    struct SignalSemaphore clientsem;
    struct MinList clients;          /* struct MUIS_InfoClient */
};

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Library *DataTypesBase;  /* at the first background picture, until expunge */
static struct MSBase *Base;

/* ---- small string helpers (no C library) ---- */

static ULONG slen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return p - s;
}

static void scopy(char *d, const char *s, ULONG max)
{
    while (max > 1 && *s) { *d++ = *s++; max--; }
    *d = 0;
}

static char *sappend(char *d, const char *s)
{
    while (*s) *d++ = *s++;
    *d = 0;
    return d;
}

/* The screen process's name: PROC_PREFIX and at most PSD_MAXLEN_NAME - 1
 * characters of the screen's (public screen names may be 139: a longer
 * one overran the caller's stack) */
static void proc_name(char *d, const char *name)
{
    char *end;

    d = sappend(d, PROC_PREFIX);
    for (end = d + PSD_MAXLEN_NAME - 1; *name && d < end; )
        *d++ = *name++;
    *d = 0;
}

static int lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

static BOOL sameci(const char *a, const char *b)
{
    while (*a && lower((UBYTE)*a) == lower((UBYTE)*b)) a++, b++;
    return !*a && !*b;
}

static void mcopy(void *d, const void *s, ULONG n)
{
    UBYTE *dd = d;
    const UBYTE *ss = s;
    while (n--) *dd++ = *ss++;
}

/* gcc may emit calls to these for struct copies and clears */
void *memcpy(void *d, const void *s, unsigned long n) { mcopy(d, s, n); return d; }
void *memset(void *d, int c, unsigned long n)
{
    UBYTE *p = d;
    while (n--) *p++ = c;
    return d;
}

/* ---- descriptions ---- */

static const UBYTE def_palette[8][3] = {
    { 0xAA, 0xAA, 0xAA }, { 0x00, 0x00, 0x00 }, { 0xFF, 0xFF, 0xFF },
    { 0x66, 0x88, 0xBB }, { 0xFF, 0x00, 0x00 }, { 0x00, 0xFF, 0x00 },
    { 0x00, 0x00, 0xFF }, { 0xFF, 0xFF, 0x00 } };
static const BYTE pens4[12] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };

static ULONG rep8(UBYTE c)
{
    return c * 0x01010101UL;
}

static void set_rgb(struct MUI_RGBcolor *c, const UBYTE *rgb)
{
    c->red = rep8(rgb[0]);
    c->green = rep8(rgb[1]);
    c->blue = rep8(rgb[2]);
}

/* -90: pens (flags bit 2), palette (bit 0) and display (bit 1) from the
 * public screen named Workbench, if it is open */
static void L_FromWorkbench(REG(a0, struct MUI_PubScreenDesc *d), REG(d0, ULONG flags))
{
    struct Screen *wb;
    int i;

    if (flags & 4)
        mcopy(d->SystemPens, pens4, 12);
    if (!(flags & 3) || !(wb = LockPubScreen("Workbench")))
        return;
    {
        struct ViewPort *vp = &wb->ViewPort;
        LONG depth = GetBitMapAttr(wb->RastPort.BitMap, BMA_DEPTH);
        LONG ncol = depth >= 8 ? 256 : 1 << depth;

        if (flags & 1)
        {
            for (i = 0; i < 8; i++)
            {
                LONG pen = i < 4 ? i : ncol - 8 + i;
                ULONG rgb[3];

                if (pen < 0 || pen >= ncol || (i >= 4 && ncol < 8))
                    continue;
                GetRGB32(vp->ColorMap, pen, 1, rgb);
                d->Palette[i].red = rgb[0];
                d->Palette[i].green = rgb[1];
                d->Palette[i].blue = rgb[2];
            }
        }
        if (flags & 2)
        {
            d->DisplayID = GetVPModeID(vp);
            d->DisplayWidth = wb->Width;
            d->DisplayHeight = wb->Height;
            d->DisplayDepth = depth > 8 ? 8 : depth;
        }
    }
    UnlockPubScreen(NULL, wb);
}

static struct MUI_PubScreenDesc *L_AllocPubScreenDesc(REG(a0, struct MUI_PubScreenDesc *src))
{
    struct MUI_PubScreenDesc *d = AllocVec(DESC_SIZE, MEMF_PUBLIC | MEMF_CLEAR);
    int i;

    if (!d)
        return NULL;
    d->Version = DESC_VERSION;
    scopy(d->Name, "(unnamed)", sizeof(d->Name));
    scopy(d->Title, "MUI Public Screen", sizeof(d->Title));
    d->DisplayID = 0x8000;
    d->DisplayWidth = 640;
    d->DisplayHeight = 200;
    d->DisplayDepth = 2;
    d->AutoScroll = 1;
    d->Interleaved = 1;
    for (i = 0; i < 8; i++)
        set_rgb(&d->Palette[i], def_palette[i]);
    L_FromWorkbench(d, ~0UL);
    if (src)
        mcopy(d, src, DESC_SIZE);
    return d;
}

static void L_FreePubScreenDesc(REG(a0, struct MUI_PubScreenDesc *d))
{
    FreeVec(d);
}

/* ---- PublicScreens.iff: FORM PREF, PRHD (6 zero bytes), one MPUB of
 * 1084 bytes per screen ---- */

#define ID_PREF MAKE_ID('P','R','E','F')
#define ID_PRHD MAKE_ID('P','R','H','D')
#define ID_MPUB MAKE_ID('M','P','U','B')

struct PubFile
{
    struct IFFHandle *iff;
    struct Library *iffbase;
    LONG mode;
    struct MUI_PubScreenDesc desc;
    char name[1];
};

#define IFFParseBase pf->iffbase

static void pf_free(struct PubFile *pf, BOOL opened)
{
    if (pf->iff)
    {
        if (opened)
            CloseIFF(pf->iff);
        if (pf->iff->iff_Stream)
            Close(pf->iff->iff_Stream);
        FreeIFF(pf->iff);
    }
    if (opened && pf->mode == MODE_NEWFILE)
        SetProtection(pf->name, FIBF_EXECUTE);
    if (pf->iffbase)
        CloseLibrary(pf->iffbase);
    FreeVec(pf);
}

static APTR L_OpenPubFile(REG(a0, STRPTR name), REG(d0, ULONG mode))
{
    static const LONG stops[] = { ID_PREF, ID_MPUB };
    struct PubFile *pf = AllocVec(sizeof(*pf) + slen(name), MEMF_PUBLIC | MEMF_CLEAR);
    struct ContextNode *cn;
    BOOL write = mode == MODE_NEWFILE;

    if (!pf)
        return NULL;
    pf->mode = mode;
    scopy(pf->name, name, slen(name) + 1);
    if (!(pf->iffbase = OpenLibrary("iffparse.library", 37))
        || !(pf->iff = AllocIFF())
        || !(pf->iff->iff_Stream = Open(name, mode)))
        goto fail;
    InitIFFasDOS(pf->iff);
    if (OpenIFF(pf->iff, write ? IFFF_WRITE : IFFF_READ))
        goto fail;
    if (write)
    {
        static const UBYTE prhd[6];
        if (PushChunk(pf->iff, ID_PREF, ID_FORM, IFFSIZE_UNKNOWN)
            || PushChunk(pf->iff, 0, ID_PRHD, sizeof(prhd))
            || WriteChunkBytes(pf->iff, (APTR)prhd, sizeof(prhd)) != sizeof(prhd)
            || PopChunk(pf->iff))
            goto failopen;
        return pf;
    }
    if (ParseIFF(pf->iff, IFFPARSE_STEP)
        || !(cn = CurrentChunk(pf->iff))
        || cn->cn_ID != ID_FORM || cn->cn_Type != ID_PREF
        || StopChunks(pf->iff, (LONG *)stops, 1)
        || StopOnExit(pf->iff, ID_PREF, ID_FORM))
        goto failopen;
    return pf;
failopen:
    pf_free(pf, TRUE);
    return NULL;
fail:
    pf_free(pf, FALSE);
    return NULL;
}

static void L_ClosePubFile(REG(a0, struct PubFile *pf))
{
    if (pf)
        pf_free(pf, TRUE);
}

/* The next description; the handle's own buffer (valid until the next
 * read or the close). A record of version 12 is converted; a foreign
 * screen's record is skipped. */
static struct MUI_PubScreenDesc *L_ReadPubFile(REG(a0, struct PubFile *pf))
{
    struct MUI_PubScreenDesc *d = &pf->desc;

    while (!ParseIFF(pf->iff, IFFPARSE_SCAN))
    {
        struct ContextNode *cn = CurrentChunk(pf->iff);

        if (!cn || cn->cn_ID != ID_MPUB)
            continue;
        while (ReadChunkBytes(pf->iff, d, DESC_SIZE) == DESC_SIZE)
        {
            d->Changed = 0;
            d->UserData = NULL;
            /* a damaged file's strings end inside their fields */
            d->Name[PSD_MAXLEN_NAME - 1] = 0;
            d->Title[PSD_MAXLEN_TITLE - 1] = 0;
            d->Font[PSD_MAXLEN_FONT - 1] = 0;
            d->Background[PSD_MAXLEN_BACKGROUND - 1] = 0;
            if (d->DummyWasForeign)
                continue;
            if (d->Version == 12)
            {
                static const UBYTE more[4][3] = { { 0xEE, 0x44, 0x44 },
                    { 0x55, 0xDD, 0x55 }, { 0x00, 0x44, 0xDD },
                    { 0xEE, 0x99, 0x00 } };
                struct MUI_RGBcolor old[8];
                int i;

                mcopy(old, d->Palette, sizeof(old));
                d->Palette[0] = old[7];
                d->Palette[1] = old[2];
                d->Palette[2] = old[3];
                d->Palette[3] = old[5];
                for (i = 0; i < 4; i++)
                    set_rgb(&d->Palette[4 + i], more[i]);
                mcopy(d->SystemPens, pens4, 12);
            }
            return d;
        }
    }
    return NULL;
}

static BOOL L_WritePubFile(REG(a0, struct PubFile *pf), REG(a1, struct MUI_PubScreenDesc *d))
{
    d->Version = DESC_VERSION;
    return !PushChunk(pf->iff, 0, ID_MPUB, DESC_SIZE)
        && WriteChunkBytes(pf->iff, d, DESC_SIZE) == DESC_SIZE
        && !PopChunk(pf->iff);
}

#undef IFFParseBase

/* ---- info clients ---- */

static void L_AddInfoClient(REG(a0, struct MUIS_InfoClient *c))
{
    ObtainSemaphore(&Base->clientsem);
    AddTail((struct List *)&Base->clients, (struct Node *)c);
    ReleaseSemaphore(&Base->clientsem);
}

static void L_RemInfoClient(REG(a0, struct MUIS_InfoClient *c))
{
    ObtainSemaphore(&Base->clientsem);
    Remove((struct Node *)c);
    ReleaseSemaphore(&Base->clientsem);
}

/* The field after the task is a signal mask (as MUI 3.8 passes it) */
static void tell_clients(void)
{
    struct MinNode *n;

    ObtainSemaphore(&Base->clientsem);
    for (n = Base->clients.mlh_Head; n->mln_Succ; n = n->mln_Succ)
    {
        struct MUIS_InfoClient *c = (struct MUIS_InfoClient *)n;
        Signal(c->task, c->sigbit);
    }
    ReleaseSemaphore(&Base->clientsem);
}

/* ---- the screen process ---- */

struct Opened
{
    ULONG magic[2];            /* sc_UserData points here */
    struct Opened *self;
    struct Screen *screen;
    struct TextFont *font;
    struct TextAttr ta;
    struct Hook backfill;
    Object *picture;           /* datatype object of the background */
    struct BitMap *bm;         /* its (remapped) bitmap, tiled */
    WORD bmw, bmh;
    struct Window *gadwin;
    Object *gadget, *image;
    struct DrawInfo *dri;
    struct DrawInfo mydri;     /* FILLPEN = BACKGROUNDPEN for the close image */
    UWORD mypens[NUMDRIPENS + 1];
    BYTE pubsig;
    char name[32];
    char title[128 + 64];
    char fontname[48 + 8];
    UWORD pens[13];
    ULONG colors[6];
    struct Library *dfbase;
};

struct Startup
{
    struct Message msg;
    struct MUI_PubScreenDesc *desc;
    BOOL ok;
};

/* The background hook: the picture tiled from the screen's corner, or
 * pen 0 */
struct BackFillMsg
{
    struct Layer *l;
    struct Rectangle r;
    LONG ox, oy;
};

static ULONG backfill_func(REG(a0, struct Hook *h), REG(a2, struct RastPort *rp),
    REG(a1, struct BackFillMsg *m))
{
    struct Opened *o = h->h_Data;
    struct RastPort my = *rp;
    LONG x, y;

    my.Layer = NULL;
    if (!o->bm)
    {
        SetAPen(&my, 0);
        RectFill(&my, m->r.MinX, m->r.MinY, m->r.MaxX, m->r.MaxY);
        return 0;
    }
    for (y = m->r.MinY; y <= m->r.MaxY; )
    {
        LONG sy = (UWORD)y % (UWORD)o->bmh, h2 = o->bmh - sy;

        if (h2 > m->r.MaxY - y + 1)
            h2 = m->r.MaxY - y + 1;
        for (x = m->r.MinX; x <= m->r.MaxX; )
        {
            LONG sx = (UWORD)x % (UWORD)o->bmw, w2 = o->bmw - sx;

            if (w2 > m->r.MaxX - x + 1)
                w2 = m->r.MaxX - x + 1;
            BltBitMap(o->bm, sx, sy, my.BitMap, x, y, w2, h2, 0xC0, 0xFF, NULL);
            x += w2;
        }
        y += h2;
    }
    return 0;
}

/* (in the screen's process while OpenPubScreen holds the semaphore) */
static void load_background(struct Opened *o, const char *file)
{
    struct BitMapHeader *bmh = NULL;

    if (!DataTypesBase && !(DataTypesBase = OpenLibrary("datatypes.library", 39)))
        return;
    o->picture = NewDTObject((APTR)file, DTA_GroupID, GID_PICTURE,
        PDTA_Screen, (ULONG)o->screen, PDTA_Remap, TRUE, PDTA_FreeSourceBitMap, TRUE,
        OBP_Precision, PRECISION_IMAGE, TAG_DONE);
    if (!o->picture)
        return;
    if (DoDTMethod(o->picture, NULL, NULL, DTM_PROCLAYOUT, NULL, TRUE))
    {
        GetDTAttrs(o->picture, PDTA_DestBitMap, (ULONG)&o->bm, PDTA_BitMapHeader, (ULONG)&bmh,
            TAG_DONE);
        if (!o->bm)
            GetDTAttrs(o->picture, PDTA_BitMap, (ULONG)&o->bm, TAG_DONE);
    }
    if (o->bm && bmh && bmh->bmh_Width && bmh->bmh_Height)
    {
        o->bmw = bmh->bmh_Width;
        o->bmh = bmh->bmh_Height;
    }
    else
        o->bm = NULL;
}

static void free_background(struct Opened *o)
{
    if (o->picture)
        DisposeDTObject(o->picture);
    o->picture = NULL;
    o->bm = NULL;
}

/* "name/size" (MUI's font spec) opened from disk */
#define DiskfontBase o->dfbase
static void open_font(struct Opened *o, const char *spec)
{
    char *p = o->fontname, *slash = NULL;
    LONG size = 0;

    while (*spec && *spec != '/' && p < o->fontname + 48)
        *p++ = *spec++;
    *p = 0;
    if (*spec == '/')
        slash = (char *)spec + 1;
    if (!slash || p == o->fontname)
        return;
    while (*slash >= '0' && *slash <= '9')
        size = size * 10 + *slash++ - '0';
    if (p - o->fontname < 5 || !sameci(p - 5, ".font"))
        sappend(p, ".font");
    o->ta.ta_Name = o->fontname;
    o->ta.ta_YSize = size;
    if ((o->dfbase = OpenLibrary("diskfont.library", 36)))
    {
        o->font = OpenDiskFont(&o->ta);
        CloseLibrary(o->dfbase);
        o->dfbase = NULL;
    }
    if (o->font)
    {
        o->ta.ta_YSize = o->font->tf_YSize;
        o->ta.ta_Style = o->font->tf_Style;
        o->ta.ta_Flags = o->font->tf_Flags;
    }
}
#undef DiskfontBase

/* title NULL: it is in o->title already, moved right */
static void close_gadget(struct Opened *o, const char *title)
{
    struct Screen *s = o->screen;
    WORD sp = 8;
    char *t;
    int i;

    if (!(o->dri = GetScreenDrawInfo(s)))
        return;
    o->mydri = *o->dri;
    for (i = 0; i < NUMDRIPENS && i < o->dri->dri_NumPens; i++)
        o->mypens[i] = o->dri->dri_Pens[i];
    o->mypens[FILLPEN] = o->mypens[BACKGROUNDPEN];
    o->mydri.dri_Pens = o->mypens;
    o->image = NewObject(NULL, "sysiclass", SYSIA_DrawInfo, (ULONG)&o->mydri,
        SYSIA_Which, CLOSEIMAGE, IA_Height, s->BarHeight + 1, TAG_DONE);
    if (!o->image)
        return;
    o->gadget = NewObject(NULL, "buttongclass", GA_Left, 0, GA_Top, 0,
        GA_Width, ((struct Image *)o->image)->Width,
        GA_Height, ((struct Image *)o->image)->Height,
        GA_Highlight, GFLG_GADGHIMAGE, GA_Image, (ULONG)o->image, GA_RelVerify, TRUE,
        TAG_DONE);
    if (o->gadget)
        o->gadwin = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 0,
            WA_Width, ((struct Image *)o->image)->Width,
            WA_Height, ((struct Image *)o->image)->Height,
            WA_Flags, WFLG_BORDERLESS | WFLG_BACKDROP | WFLG_RMBTRAP,
            WA_IDCMP, IDCMP_GADGETUP, WA_CustomScreen, (ULONG)s,
            WA_Gadgets, (ULONG)o->gadget, TAG_DONE);
    if (!o->gadwin)
    {
        if (o->gadget) DisposeObject(o->gadget);
        DisposeObject(o->image);
        o->gadget = o->image = NULL;
        return;
    }
    if (!title)
        return;
    /* the title starts after the gadget: spaces in front of it */
    if (s->BarLayer && s->BarLayer->rp)
        sp = TextLength(s->BarLayer->rp, " ", 1);
    if (sp < 1)
        sp = 8;
    t = o->title;
    for (i = 0; i * sp < ((struct Image *)o->image)->Width + 2 && i < 63; i++)
        *t++ = ' ';
    scopy(t, title, 128);
    s->Title = s->DefaultTitle = o->title;
    ShowTitle(s, TRUE);
    ShowTitle(s, FALSE);
}

static void free_opened(struct Opened *o)
{
    if (o->gadwin) CloseWindow(o->gadwin);
    if (o->gadget) DisposeObject(o->gadget);
    if (o->image) DisposeObject(o->image);
    if (o->dri) FreeScreenDrawInfo(o->screen, o->dri);
    o->gadwin = NULL;
    o->gadget = o->image = NULL;
    o->dri = NULL;
}

/* Open the screen of desc for this (the screen's) process */
static BOOL open_screen(struct Opened *o, struct MUI_PubScreenDesc *d)
{
    LONG depth = d->DisplayDepth, ncol = depth >= 8 ? 256 : 1 << depth;
    int i, npens = GfxBase->LibNode.lib_Version > 37 ? 12 : 9;
    struct Screen *s;

    o->magic[0] = MAGIC1;
    o->magic[1] = MAGIC2;
    o->self = o;
    for (i = 0; i < npens; i++)
    {
        LONG p = d->SystemPens[i];
        o->pens[i] = p < 0 ? ncol + p : p;
    }
    o->pens[npens] = (UWORD)~0;
    scopy(o->name, d->Name, sizeof(o->name));
    scopy(o->title, d->Title, 128);
    if (d->Font[0])
        open_font(o, d->Font);
    o->backfill.h_Entry = (HOOKFUNC)backfill_func;
    o->backfill.h_Data = o;
    o->pubsig = d->AutoClose ? AllocSignal(-1) : -1;
    o->colors[0] = 1L << 16;
    o->colors[1] = d->Palette[0].red;
    o->colors[2] = d->Palette[0].green;
    o->colors[3] = d->Palette[0].blue;
    o->colors[4] = 0;
    s = OpenScreenTags(NULL, SA_Type, PUBLICSCREEN, SA_PubName, (ULONG)o->name,
        SA_Title, (ULONG)o->title, SA_Width, d->DisplayWidth, SA_Height, d->DisplayHeight,
        SA_Depth, depth, SA_Overscan, d->OverscanType + 1, SA_AutoScroll, d->AutoScroll,
        SA_Draggable, !d->NoDrag, SA_Exclusive, d->Exclusive, SA_Interleaved, d->Interleaved,
        SA_DisplayID, d->DisplayID, SA_SharePens, TRUE, SA_Pens, (ULONG)o->pens,
        SA_Behind, TRUE, SA_ShowTitle, FALSE, SA_PubTask, (ULONG)FindTask(NULL),
        SA_PubSig, o->pubsig, SA_Colors32, (ULONG)o->colors,
        o->font ? SA_Font : SA_SysFont, o->font ? (ULONG)&o->ta : 1,
        d->Background[0] ? SA_BackFill : TAG_IGNORE, (ULONG)&o->backfill,
        TAG_DONE);
    if (!(o->screen = s))
    {
        if (o->font) CloseFont(o->font);
        if (o->pubsig >= 0) FreeSignal(o->pubsig);
        return FALSE;
    }
    s->UserData = (APTR)o;
    /* the palette: pens 0-3 and the last four, kept for the screen */
    for (i = 0; i < 8; i++)
    {
        LONG pen = i < 4 ? i : ncol - 8 + i;

        if ((i >= 4 && ncol < 8) || (i >= 2 && ncol < 4))
            continue;
        if (GfxBase->LibNode.lib_Version >= 39)
        {
            SetRGB32(&s->ViewPort, pen, d->Palette[i].red, d->Palette[i].green,
                d->Palette[i].blue);
            ObtainPen(s->ViewPort.ColorMap, pen, 0, 0, 0, PEN_NO_SETCOLOR);
        }
        else
            SetRGB4(&s->ViewPort, pen, d->Palette[i].red >> 28, d->Palette[i].green >> 28,
                d->Palette[i].blue >> 28);
    }
    if (d->CloseGadget)
        close_gadget(o, (const char *)d->Title);
    if (d->Background[0])
    {
        struct BackFillMsg m;

        load_background(o, d->Background);
        m.l = NULL;
        m.r.MinX = 0;
        m.r.MinY = s->BarHeight + 1;
        m.r.MaxX = s->Width - 1;
        m.r.MaxY = s->Height - 1;
        m.ox = m.oy = 0;
        backfill_func(&o->backfill, &s->RastPort, &m);
    }
    if (!d->Behind)
        ScreenToFront(s);
    PubScreenStatus(s, 0);
    return TRUE;
}

/* Make the screen private and close it: FALSE (and nothing changed)
 * while visitors remain */
static BOOL close_screen(struct Opened *o)
{
    struct Screen *s = o->screen;
    BOOL gadget = o->gadwin != NULL;

    if (!(PubScreenStatus(s, PSNF_PRIVATE) & 1))
        return FALSE;
    ScreenToBack(s);
    free_opened(o);
    if (!CloseScreen(s))
    {
        if (gadget)
            close_gadget(o, NULL);
        PubScreenStatus(s, 0);
        return FALSE;
    }
    free_background(o);
    if (o->font)
        CloseFont(o->font);
    o->magic[0] = o->magic[1] = 0;
    return TRUE;
}

static void screen_process(void)
{
    struct ExecBase *sysbase = *(struct ExecBase **)4;
    struct Process *me;
    struct Startup *st;
    struct Opened *o;
    struct Library *self;

    SysBase = sysbase;
    me = (struct Process *)FindTask(NULL);
    WaitPort(&me->pr_MsgPort);
    st = (struct Startup *)GetMsg(&me->pr_MsgPort);
    /* the library stays open for the screen's lifetime */
    self = OpenLibrary(LIBNAME, 0);
    o = AllocVec(sizeof(*o), MEMF_PUBLIC | MEMF_CLEAR);
    st->ok = o && open_screen(o, st->desc);
    if (!st->ok)
    {
        if (o) FreeVec(o);
        Forbid();
        ReplyMsg(&st->msg);
        if (self) CloseLibrary(self);
        return;
    }
    ReplyMsg(&st->msg);
    tell_clients();
    for (;;)
    {
        ULONG win = o->gadwin ? 1UL << o->gadwin->UserPort->mp_SigBit : 0;
        ULONG got = Wait(win | SIGBREAKF_CTRL_C | (o->pubsig >= 0 ? 1UL << o->pubsig : 0));
        BOOL tryclose = (got & SIGBREAKF_CTRL_C) || (o->pubsig >= 0 && (got & (1UL << o->pubsig)));

        if (got & win)
        {
            struct IntuiMessage *im;
            while (o->gadwin && (im = (struct IntuiMessage *)GetMsg(o->gadwin->UserPort)))
            {
                if (im->Class == IDCMP_GADGETUP)
                    tryclose = TRUE;
                ReplyMsg(&im->ExecMessage);
            }
        }
        if (tryclose && close_screen(o))
            break;
    }
    tell_clients();
    if (o->pubsig >= 0)
        FreeSignal(o->pubsig);
    FreeVec(o);
    Forbid();
    CloseLibrary(self);
}

static STRPTR L_OpenPubScreen(REG(a0, struct MUI_PubScreenDesc *d))
{
    char pname[sizeof(PROC_PREFIX) + PSD_MAXLEN_NAME];
    struct List *list;
    struct Node *n;
    struct MsgPort *port;
    struct Startup st;
    struct Process *proc;
    STRPTR result = NULL;

    ObtainSemaphore(&Base->screens);
    /* a public screen of that name (any, ignoring case) is not opened again */
    list = LockPubScreenList();
    for (n = list->lh_Head; n->ln_Succ; n = n->ln_Succ)
        if (n->ln_Name && sameci(n->ln_Name, d->Name))
            break;
    UnlockPubScreenList();
    if (!n->ln_Succ && (port = CreateMsgPort()))
    {
        proc_name(pname, d->Name);
        st.msg.mn_Node.ln_Type = NT_MESSAGE;
        st.msg.mn_ReplyPort = port;
        st.msg.mn_Length = sizeof(st);
        st.desc = d;
        st.ok = FALSE;
        proc = CreateNewProcTags(NP_Entry, (ULONG)screen_process, NP_Name, (ULONG)pname,
            NP_StackSize, 16384,   /* the picture's datatype runs here */
            NP_Output, 0, NP_Input, 0, NP_CloseOutput, FALSE,
            NP_CloseInput, FALSE, NP_CurrentDir, 0, TAG_DONE);
        if (proc)
        {
            PutMsg(&proc->pr_MsgPort, &st.msg);
            WaitPort(port);
            GetMsg(port);
            if (st.ok)
                result = d->Name;
        }
        DeleteMsgPort(port);
    }
    ReleaseSemaphore(&Base->screens);
    return result;
}

/* Ask the screen's process to close it (it will not while visitors
 * remain); TRUE when muiscreen.library had opened a screen of that name */
static BOOL L_ClosePubScreen(REG(a0, STRPTR name))
{
    char pname[sizeof(PROC_PREFIX) + PSD_MAXLEN_NAME];
    struct Task *t;
    int n = 0;

    if (!name)
        return FALSE;
    /* a longer name is cut by proc_name and would find another screen */
    while (name[n])
        if (++n >= PSD_MAXLEN_NAME)
            return FALSE;
    proc_name(pname, name);
    ObtainSemaphore(&Base->screens);
    Forbid();
    if ((t = FindTask(pname)))
        Signal(t, SIGBREAKF_CTRL_C);
    Permit();
    ReleaseSemaphore(&Base->screens);
    return t != NULL;
}

static ULONG L_Private96(void)
{
    return 0;
}

/* ---- library housekeeping ---- */

static struct Library *L_Open(REG(a6, struct MSBase *b))
{
    b->lib.lib_OpenCnt++;
    b->lib.lib_Flags &= ~LIBF_DELEXP;
    return &b->lib;
}

static BPTR L_Expunge(REG(a6, struct MSBase *b))
{
    BPTR seg;

    if (b->lib.lib_OpenCnt)
    {
        b->lib.lib_Flags |= LIBF_DELEXP;
        return 0;
    }
    seg = b->seglist;
    Remove(&b->lib.lib_Node);
    if (DataTypesBase)
        CloseLibrary(DataTypesBase);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    CloseLibrary((struct Library *)DOSBase);
    FreeMem((UBYTE *)b - b->lib.lib_NegSize, b->lib.lib_NegSize + b->lib.lib_PosSize);
    return seg;
}

static BPTR L_Close(REG(a6, struct MSBase *b))
{
    if (--b->lib.lib_OpenCnt == 0 && (b->lib.lib_Flags & LIBF_DELEXP))
        return L_Expunge(b);
    return 0;
}

static ULONG L_Null(void)
{
    return 0;
}

static struct Library *L_Init(REG(d0, struct MSBase *b), REG(a0, BPTR seg), REG(a6, struct ExecBase *sys))
{
    SysBase = sys;
    b->seglist = seg;
    b->lib.lib_Node.ln_Type = NT_LIBRARY;
    b->lib.lib_Node.ln_Name = LIBNAME;
    b->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    b->lib.lib_Version = VERSION;
    b->lib.lib_Revision = REVISION;
    b->lib.lib_IdString = (APTR)(VSTRING + 0);
    InitSemaphore(&b->screens);
    InitSemaphore(&b->clientsem);
    b->clients.mlh_Head = (struct MinNode *)&b->clients.mlh_Tail;
    b->clients.mlh_Tail = NULL;
    b->clients.mlh_TailPred = (struct MinNode *)&b->clients.mlh_Head;
    Base = b;
    DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 39);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    if (!DOSBase || !IntuitionBase || !GfxBase)
    {
        if (GfxBase) CloseLibrary((struct Library *)GfxBase);
        if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
        if (DOSBase) CloseLibrary((struct Library *)DOSBase);
        FreeMem((UBYTE *)b - b->lib.lib_NegSize, b->lib.lib_NegSize + b->lib.lib_PosSize);
        return NULL;
    }
    return &b->lib;
}

static const APTR functable[] = {
    (APTR)L_Open, (APTR)L_Close, (APTR)L_Expunge, (APTR)L_Null,
    (APTR)L_AllocPubScreenDesc, (APTR)L_FreePubScreenDesc,
    (APTR)L_OpenPubFile, (APTR)L_ClosePubFile, (APTR)L_ReadPubFile, (APTR)L_WritePubFile,
    (APTR)L_OpenPubScreen, (APTR)L_ClosePubScreen,
    (APTR)L_AddInfoClient, (APTR)L_RemInfoClient,
    (APTR)L_FromWorkbench, (APTR)L_Private96,
    (APTR)-1
};

static const ULONG inittab[] = {
    sizeof(struct MSBase), (ULONG)functable, 0, (ULONG)L_Init
};

const struct Resident romtag = {
    RTC_MATCHWORD, (struct Resident *)&romtag, (APTR)(&romtag + 1),
    RTF_AUTOINIT, VERSION, NT_LIBRARY, 0, LIBNAME, VSTRING "\r\n", (APTR)inittab
};
