/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.

*/

#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define DT_V44_SUPPORT

#include <datatypes/pictureclass.h>

#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/datatypes.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/layers.h>
#include <proto/cybergraphics.h>

//#define MYDEBUG 1
#include "debug.h"
#include "support.h"
#include "muimaster_intern.h"
#include "datatypescache.h"
#include "pngdecode.h"
#include "imspec_intern.h"
#include "modules.h"
#include "support_classes.h"
#include "classes/area.h"

extern struct Library *MUIMasterBase;

/* Built twice in the native build: the library has the image containers,
 * the masked blit and the size of a picture; the picture module
 * (modules.h, classes/zpicture.c) loads and draws pictures and custom
 * frames. Other builds have both halves in the library. */
#if !defined(ZUNE68_GCC_NATIVE)
#define DTC_LIBRARY 1
#define DTC_PICTURES 1
#elif defined(ZUNE_PICTURE_MODULE)
#define DTC_LIBRARY 0
#define DTC_PICTURES 1
#else
#define DTC_LIBRARY 1
#define DTC_PICTURES 0
#endif
#if DTC_PICTURES
#include "ilbmdecode.c"
static struct List dt_list;
static int dt_initialized;
#endif


struct LayerHookMsg
{
    STACKED struct Layer *layer;
    STACKED struct Rectangle bounds;
    STACKED LONG offsetx;
    STACKED LONG offsety;
};

struct BltMaskHook
{
    struct Hook hook;
    struct BitMap maskBitMap;
    struct BitMap *srcBitMap;
    LONG srcx, srcy;
    LONG destx, desty;
};

#define RECTSIZEX(r) ((r)->MaxX-(r)->MinX+1)
#define RECTSIZEY(r) ((r)->MaxY-(r)->MinY+1)

#define MOD(x,y) ((x)<0 ? (y)-((-(x))%(y)) : (x)%(y))

struct BackFillMsg
{
    struct Layer *Layer;
    struct Rectangle Bounds;
    LONG OffsetX;
    LONG OffsetY;
};

struct BackFillOptions
{
    WORD MaxCopyWidth;   // maximum width for the copy
    WORD MaxCopyHeight;  // maximum height for the copy
//      BOOL CenterX;    // center the tiles horizontally?
//      BOOL CenterY;    // center the tiles vertically?
    WORD OffsetX;      // offset to add
    WORD OffsetY;      // offset to add
    BOOL OffsetTitleY; // add the screen titlebar height to the vertical offset?
};

struct BackFillInfo
{
    struct Hook Hook;
    WORD Width;
    WORD Height;
    struct BitMap *BitMap;
    /*  struct Screen *Screen; */ /* Needed for centering */
    WORD CopyWidth;
    WORD CopyHeight;
    struct BackFillOptions Options;
    WORD OffsetX;
    WORD OffsetY;
};

#if DTC_LIBRARY
#ifndef __AROS__

/* A BltBitMaskPort() replacement which blits masks for interleaved bitmaps
   correctly */
#ifndef _DCC
VOID MyBltMaskBitMap(CONST struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
    struct BitMap *destBitMap, LONG xDest, LONG yDest, LONG xSize,
    LONG ySize, struct BitMap *maskBitMap)
{
    BltBitMap(srcBitMap, xSrc, ySrc, destBitMap, xDest, yDest, xSize, ySize,
        0x99, ~0, NULL);
    BltBitMap(maskBitMap, xSrc, ySrc, destBitMap, xDest, yDest, xSize,
        ySize, 0xe2, ~0, NULL);
    BltBitMap(srcBitMap, xSrc, ySrc, destBitMap, xDest, yDest, xSize, ySize,
        0x99, ~0, NULL);
}
#endif

ASM void HookFunc_BltMask(REG(a0, struct Hook *hook), REG(a1,
        struct LayerHookMsg *msg), REG(a2, struct RastPort *rp))
{
    struct BltMaskHook *h = (struct BltMaskHook *)hook;

    LONG width = msg->bounds.MaxX - msg->bounds.MinX + 1;
    LONG height = msg->bounds.MaxY - msg->bounds.MinY + 1;
    LONG offsetx = h->srcx + msg->offsetx - h->destx;
    LONG offsety = h->srcy + msg->offsety - h->desty;

#ifdef __SASC
    putreg(REG_A4, (long)hook->h_Data);
#endif

    MyBltMaskBitMap(h->srcBitMap, offsetx, offsety, rp->BitMap,
        msg->bounds.MinX, msg->bounds.MinY, width, height, &h->maskBitMap);
}

VOID MyBltMaskBitMapRastPort(struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
    struct RastPort *destRP, LONG xDest, LONG yDest, LONG xSize, LONG ySize,
    ULONG minterm, APTR bltMask)
{
    if (GetBitMapAttr(srcBitMap, BMA_FLAGS) & BMF_INTERLEAVED)
    {
        LONG src_depth = GetBitMapAttr(srcBitMap, BMA_DEPTH);
        struct Rectangle rect;
        struct BltMaskHook hook;

        /* Define the destination rectangle in the rastport */
        rect.MinX = xDest;
        rect.MinY = yDest;
        rect.MaxX = xDest + xSize - 1;
        rect.MaxY = yDest + ySize - 1;

        /* Initialize the hook */
        hook.hook.h_Entry = (HOOKFUNC) HookFunc_BltMask;
#ifdef __SASC
        hook.hook.h_Data = (void *)getreg(REG_A4);
#endif
        hook.srcBitMap = srcBitMap;
        hook.srcx = xSrc;
        hook.srcy = ySrc;
        hook.destx = xDest;
        hook.desty = yDest;

        /* Initialize a bitmap where all plane pointers points to the mask */
        InitBitMap(&hook.maskBitMap, src_depth, GetBitMapAttr(srcBitMap,
                BMA_WIDTH), GetBitMapAttr(srcBitMap, BMA_HEIGHT));
        while (src_depth)
            hook.maskBitMap.Planes[--src_depth] = bltMask;

        /* Blit onto the Rastport */
        DoHookClipRects(&hook.hook, destRP, &rect);
    }
    else
    {
        BltMaskBitMapRastPort(srcBitMap, xSrc, ySrc, destRP, xDest, yDest,
            xSize, ySize, minterm, bltMask);
    }
}

#endif
#endif /* DTC_LIBRARY */

#if DTC_PICTURES

/* The PNG module (modules.h, classes/zpng.c), looked up here so that the
 * library holds nothing for it; NULL without it, and datatypes then load
 * the picture. A process that could not load it does not look again, as
 * zune_module_get (modules.c). */
static __attribute__((noinline)) const struct ZunePngModule *png_module_get(
    Class **clp)
{
    static UBYTE failed;
    ULONG method = MUIM_ZuneModule_Get;
    const struct ZunePngModule *m;

    if (failed)
        return NULL;
    if (!(*clp = ZUNE_GetBuiltinClass(MUIC_Zpng, MUIMasterBase)))
    {
        if (FindTask(NULL)->tc_Node.ln_Type == NT_PROCESS
            && IoErr() != ERROR_NO_FREE_STORE)
            failed = 1;
        return NULL;
    }
    if (!(m = (APTR) CallHookPkt(&(*clp)->cl_Dispatcher, NULL, &method)))
        MUI_FreeClass(*clp);
    return m;
}

static struct png_pic *dt_png_load(CONST_STRPTR name, struct Screen *scr,
    UWORD *pw, UWORD *ph)
{
    Class *cl;
    const struct ZunePngModule *m = png_module_get(&cl);
    struct png_pic *pic;

    if (!m)
        return NULL;
    pic = m->load(name, scr, pw, ph);
    MUI_FreeClass(cl);
    return pic;
}

static BOOL dt_png_image(CONST_STRPTR name, struct Screen *scr,
    struct NewImage **pni)
{
    Class *cl;
    const struct ZunePngModule *m = png_module_get(&cl);
    BOOL done;

    if (!m)
        return FALSE;
    done = m->image(name, scr, pni);
    MUI_FreeClass(cl);
    return done;
}

/* these three apart from their callers, whose frames must not grow for a
 * picture that is no PNG */
static __attribute__((noinline)) struct BitMap *dt_png_bitmap_for(
    struct png_pic *pic, struct RastPort *rp, LONG x, LONG y, LONG lw,
    LONG lh)
{
    Class *cl;
    const struct ZunePngModule *m = png_module_get(&cl);
    struct BitMap *bm;

    if (!m)
        return pic->bm;
    bm = m->bitmap_for(pic, rp, x, y, lw, lh);
    MUI_FreeClass(cl);
    return bm;
}

static __attribute__((noinline)) void dt_png_prepare(struct png_pic *pic,
    LONG pen)
{
    Class *cl;
    const struct ZunePngModule *m = png_module_get(&cl);

    if (m)
    {
        m->prepare(pic, pen);
        MUI_FreeClass(cl);
    }
}

static __attribute__((noinline)) void dt_png_free(
    struct png_pic *pic __asm("a0"))
{
    Class *cl;
    const struct ZunePngModule *m;

    if (pic && (m = png_module_get(&cl)))
    {
        m->free(pic);
        MUI_FreeClass(cl);
    }
}

/* a PNG brush on a planar screen gets its copy blended onto the pen
 * under it at MUIM_Show, once the parents' backgrounds are set up, so a
 * draw never remaps; Show and not Setup: the pen walk needs
 * MADF_CANDRAW. */
void dt_show_png(Object *obj, struct MUI_ImageSpec_intern *img)
{
    struct dt_node *node;
    LONG pen;
    UWORD i;

    if (!img || img->type != IST_BRUSH
        || !zune_background_fill_pen(obj, &pen) || pen < 0)
        return;
    for (i = 0; i < 2; i++)
    {
        node = img->u.brush.dt[i];
        if (node && node->png && (i == 0 || node != img->u.brush.dt[0]))
            dt_png_prepare(node->png, pen);
    }
}

/* a file datatypes know no picture type for: a PNG by its signature, as
 * on a system without a PNG descriptor. Takes the lock. */
static __attribute__((noinline)) BOOL dt_png_signature(BPTR lock)
{
    static const UBYTE png_id[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    UBYTE id[8];
    BPTR file;
    BOOL png;

    if (!(file = OpenFromLock(lock)))
    {
        UnLock(lock);
        return FALSE;
    }
    png = Read(file, id, sizeof(id)) == sizeof(id)
        && !memcmp(id, png_id, sizeof(id));
    Close(file);
    return png;
}

/* OpenMUI reads PNG pictures itself (pngdecode.c, the PNG module): the
 * png.datatype on a 3.x system may drop the alpha channel. TRUE when
 * datatypes identifies the file as a PNG picture, or as no picture and it
 * has the PNG signature; only the first bytes are read, so a PNG is
 * decoded once, by the module. Apart from its callers, so their frames
 * stay as they were. A NewDTObject made afterwards identifies the file
 * again: DTA_DataType is ignored for a file source (datatypes autodoc). */
static __attribute__((noinline)) BOOL dt_file_is_png(CONST_STRPTR filename)
{
    struct Process *myproc = (struct Process *)FindTask(NULL);
    APTR oldwindowptr = myproc->pr_Task.tc_Node.ln_Type == NT_PROCESS
        ? myproc->pr_WindowPtr : NULL;
    struct DataType *dtn;
    BPTR lock;
    BOOL png = FALSE, picture = FALSE;

    /* no requester for a missing volume; a plain task has no pr_WindowPtr */
    if (myproc->pr_Task.tc_Node.ln_Type == NT_PROCESS)
        myproc->pr_WindowPtr = (APTR) - 1;
    if ((lock = Lock(filename, SHARED_LOCK)))
    {
        if ((dtn = ObtainDataTypeA(DTST_FILE, (APTR) lock, NULL)))
        {
            png = !Stricmp(dtn->dtn_Header->dth_Name, "PNG");
            picture = dtn->dtn_Header->dth_GroupID == GID_PICTURE;
            ReleaseDataType(dtn);
        }
        if (picture)
            UnLock(lock);
        else
            png = dt_png_signature(lock);
    }
    if (myproc->pr_Task.tc_Node.ln_Type == NT_PROCESS)
        myproc->pr_WindowPtr = oldwindowptr;
    return png;
}

/* the picture's bitmap and mask plane, decoded here or by datatypes;
 * with rp, a decoded one blended for drawing at x, y of rp */
static struct BitMap *dt_node_bitmap(struct dt_node *node, APTR *mask,
    struct RastPort *rp, LONG x, LONG y)
{
    struct BitMap *bitmap = NULL;

    *mask = NULL;
    if (node->ilbm)
    {
        *mask = node->ilbm->mask;
        return node->ilbm->bm;
    }
    if (node->png)
    {
        *mask = node->png->mask;
        return rp ? dt_png_bitmap_for(node->png, rp, x, y, 0x7fff, 0x7fff)
            : node->png->bm;
    }
    GetDTAttrs(node->o, PDTA_DestBitMap, (IPTR) & bitmap, TAG_DONE);
    if (NULL == bitmap)
        GetDTAttrs(node->o, PDTA_BitMap, (IPTR) & bitmap, TAG_DONE);
    if (bitmap)
        GetDTAttrs(node->o, PDTA_MaskPlane, (IPTR) mask, TAG_DONE);
    return bitmap;
}

static Object *LoadDTPicture(CONST_STRPTR filename, struct Screen *scr, BOOL dtDoRemap, BOOL dtBMFree)
{
    struct Process *myproc = (struct Process *)FindTask(NULL);
    APTR oldwindowptr = myproc->pr_Task.tc_Node.ln_Type == NT_PROCESS
        ? myproc->pr_WindowPtr : NULL;
    Object *o;

    /* Suppress requesters; a plain task has no pr_WindowPtr. The type is
     * read again rather than kept, so the frame stays as it was */
    if (myproc->pr_Task.tc_Node.ln_Type == NT_PROCESS)
        myproc->pr_WindowPtr = (APTR) - 1;

    if (!scr)
    {
        dtDoRemap = FALSE;
    }

    o = !ZUNE_DATATYPES() ? NULL : NewDTObject((APTR) filename,
        DTA_SourceType,         DTST_FILE,
        DTA_GroupID,            GID_PICTURE,
        OBP_Precision,          PRECISION_EXACT,
        PDTA_DestMode,          PMODE_V43,
        (scr) ? PDTA_Screen : TAG_IGNORE ,
            (IPTR) scr,
        (scr) ? PDTA_UseFriendBitMap : TAG_IGNORE ,
            TRUE,
        TAG_DONE);

    /* restore window behaviour */
    if (myproc->pr_Task.tc_Node.ln_Type == NT_PROCESS)
        myproc->pr_WindowPtr = oldwindowptr;
    D(bug("[Zune:DTC] %s: picture datatype object @ 0x%p\n", __func__, o));

    if (o)
    {
        struct BitMapHeader *bmhd = NULL;
        struct FrameInfo fri = { 0 };

        GetDTAttrs(o, PDTA_BitMapHeader, (IPTR) &bmhd, TAG_DONE);
        if ((bmhd) && (bmhd->bmh_Masking == mskHasAlpha))
        {
            if (scr && GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) >= 15)
            {
                dtDoRemap = FALSE;
                dtBMFree = FALSE;
            }
        }
        SetAttrs(o, PDTA_Remap, dtDoRemap, TAG_DONE);
        SetAttrs(o, PDTA_FreeSourceBitMap, dtBMFree, TAG_DONE);

        D(bug("[Zune:DTC] %s:  DTM_FRAMEBOX\n", __func__, o));
        DoMethod(o, DTM_FRAMEBOX, NULL, (IPTR) & fri, (IPTR) & fri,
            sizeof(struct FrameInfo), 0);

        if (fri.fri_Dimensions.Depth > 0)
        {
            D(bug("[Zune:DTC] %s:  DTM_PROCLAYOUT\n", __func__, o));
            if (DoMethod(o, DTM_PROCLAYOUT, NULL, 1))
            {
                return o;
            }
        }
        DisposeDTObject(o);
    }
    return NULL;
}

/*
void dt_init(void)
{
}

void dt_cleanup(void)
{
}
*/

char *allocPath(const char *str)
{
    const char *s0, *s1;
    char *s;
    int l;

    s = NULL;
    s0 = str;

    s1 = PathPart(str);
    if (s1)
    {
        for (l = 0; s0 != s1; s0++, l++);
        s = AllocVec(l + 1, MEMF_CLEAR);
        if (s)
            strncpy(s, str, l);
    }
    return s;
}

void freeString(char *str)
{
    if (str)
        FreeVec(str);
}

char *SkipChars(char *v)
{
    char *c;

    c = strstr(v, "=");
    return c ? c + 1 : NULL;
}

int GetInt(char *v)
{
    char *c;
    c = SkipChars(v);
    return c ? atol(c) : 0;
}

BOOL GetBool(char *v, char *id)
{
    if (strstr(v, id))
        return TRUE;
    else
        return FALSE;
}

void GetIntegers(char *v, int *v1, int *v2)
{
    char *c;
    long first;
    c = SkipChars(v);
    if (c)
    {
        /* Read decimal tokens without stdio startup or fixed-size buffers.
           Like the old "%s %s" scan, convert each whole token with atol. */
        while (*c && isspace((unsigned char)*c))
            c++;
        if (!*c)
            return;
        first = atol(c);
        while (*c && !isspace((unsigned char)*c))
            c++;
        while (*c && isspace((unsigned char)*c))
            c++;
        if (!*c)
        {
            *v1 = -1;
            *v2 = first;
        }
        else
        {
            *v1 = first;
            *v2 = atol(c);
        }
    }
}
#endif /* DTC_PICTURES */

#if DTC_LIBRARY
/* Function:   Create a new Image with the specified dimensions
 * Input:      UWORD   w, h:
    *                          width and height ofthe wished Image
 * Output:     NewImage:
    *                          Pointer to the Created image or NULL
    * Bugs:        Not known yet
    * NOTES:      Function will only return non-NULL if all allocations could be done
    *             so you have not to check something inside the NewImage structure
*/
struct NewImage *NewImageContainer(UWORD w, UWORD h)
{

    struct NewImage *ni;

    if (!w || !h || (ULONG)w > ((ULONG)-1 / 4) / h)
        return NULL;

    ni = AllocVec(sizeof(struct NewImage), MEMF_ANY | MEMF_CLEAR);
    if (ni)
    {
        ni->w = w;
        ni->h = h;
        ni->data = AllocVec((ULONG)w * h * 4, MEMF_ANY | MEMF_CLEAR);
        if (ni->data == NULL)
        {
            FreeVec(ni);
            ni = NULL;
        }
    }
    return ni;
}

#endif /* DTC_LIBRARY */

#if DTC_PICTURES
/* Function:   Remove all Memory used by an Image
 * Input:      NewImage ni:
    *                          Pointer to an Image to be deallocated
    * Bugs:        Not known
*/
void DisposeImageContainer(struct NewImage *ni)
{

    if (ni)
    {
        if (ni->data)
        {
            FreeVec(ni->data);
        }
        if (ni->o != NULL)
            DisposeDTObject(ni->o);
        dt_png_free(ni->png);
        FreeVec(ni);
    }
}

/* Function:   Load an Image from a file
 * Input:      char   name:
    *                          Filename of the Image to load
 * Output:     NewImage:
    *                          Pointer to the Created image or NULL
    * Bugs:        Not known yet
    * NOTES:      Function will only return non-NULL if all allocations could be done
    *             so you have not to check something inside the NewImage struct.
    *             This function uses DataTypes for loading images, so be sure to have
    *             the specific DataTypes installed
*/
#define NOT_PNG ((struct NewImage *)-1)

/* GetImageFromFile's PNG step, apart so ni needs no stack slot there:
 * the image, NULL when it could not be made, or NOT_PNG (no PNG, or the
 * PNG module failed) to go on with datatypes */
static __attribute__((noinline)) struct NewImage *png_image_file(
    CONST_STRPTR name, struct Screen *scr)
{
    struct NewImage *ni = NULL;

    if (!dt_file_is_png(name) || !dt_png_image(name, scr, &ni))
        return NOT_PNG;
    return ni;
}

struct NewImage *GetImageFromFile(char *name, struct Screen *scr)
{

    struct BitMapHeader *bmhd = NULL;
    struct NewImage *ni;

    struct pdtBlitPixelArray pa;
    Object *pic;
    UWORD w, h;
    ULONG a, depth;
    UBYTE mask;

    /* a PNG is read by the PNG module alone; anything else, or a PNG the
     * module failed on, by datatypes */
    if (ZUNE_DATATYPES() && (ni = png_image_file(name, scr)) != NOT_PNG)
        return ni;
    ni = NULL;

    pic = !ZUNE_DATATYPES() ? NULL : NewDTObject(name, DTA_SourceType, DTST_FILE,
        DTA_GroupID, GID_PICTURE,
        PDTA_Remap, FALSE, PDTA_DestMode, PMODE_V43, TAG_DONE);
    if (pic)
    {
        get(pic, PDTA_BitMapHeader, &bmhd);
        if (bmhd)
        {
            w = bmhd->bmh_Width;
            h = bmhd->bmh_Height;
            mask = bmhd->bmh_Masking;
            ni = NewImageContainer(w, h);
            if (ni)
            {
                pa.MethodID = PDTM_READPIXELARRAY;
                pa.pbpa_PixelData = (APTR) ni->data;
                pa.pbpa_PixelFormat = PBPAFMT_ARGB;
                pa.pbpa_PixelArrayMod = w * 4;
                pa.pbpa_Left = 0;
                pa.pbpa_Top = 0;
                pa.pbpa_Width = w;
                pa.pbpa_Height = h;
                DoMethodA(pic, (Msg) & pa);
                if (mask != mskHasAlpha)
                {
#if !AROS_BIG_ENDIAN
                    for (a = 0; a < (w * h); a++)
                        ni->data[a] |= 0x000000ff;
#else
                    for (a = 0; a < (w * h); a++)
                        ni->data[a] |= 0xff000000;
#endif
                }
                if (scr != NULL)
                {
                    depth = (ULONG) GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH);

                    /* remapped to the screen's pens: unremapped, a palette
                     * screen shows the file's pen numbers */
                    if (depth < 15)
                        ni->o = LoadDTPicture(name, scr, TRUE, FALSE);
                    if (ni->o != NULL)
                    {
                        GetDTAttrs(ni->o, PDTA_DestBitMap,
                            (IPTR) & ni->bitmap, TAG_DONE);
                        if (ni->bitmap == NULL)
                            GetDTAttrs(ni->o, PDTA_BitMap,
                                (IPTR) & ni->bitmap, TAG_DONE);

                        if (ni->bitmap)
                            GetDTAttrs(ni->o, PDTA_MaskPlane,
                                (IPTR) & ni->mask, TAG_DONE);
                    }
                }
            }
        }
        DisposeDTObject(pic);
    }
    return ni;


}

BOOL ReadPropConfig(struct dt_node * data, struct Screen * scr)
{

    char buffer[256];
    char *line, *v;
    BPTR file;

    file = Open(data->filename, MODE_OLDFILE);
    if (file)
    {
        do
        {
            line = FGets(file, buffer, 256);
            if (line)
            {
                if ((v = strstr(line, "ContainerTop ")) == line)
                {
                    GetIntegers(v, &data->ContainerTop_o,
                        &data->ContainerTop_s);
                }
                else if ((v = strstr(line, "ContainerVertTile ")) == line)
                {
                    GetIntegers(v, &data->ContainerVertTile_o,
                        &data->ContainerVertTile_s);
                }
                else if ((v = strstr(line, "KnobTop ")) == line)
                {
                    GetIntegers(v, &data->KnobTop_o, &data->KnobTop_s);
                }
                else if ((v = strstr(line, "KnobTileTop ")) == line)
                {
                    GetIntegers(v, &data->KnobTileTop_o,
                        &data->KnobTileTop_s);
                }
                else if ((v = strstr(line, "KnobVertGripper ")) == line)
                {
                    GetIntegers(v, &data->KnobVertGripper_o,
                        &data->KnobVertGripper_s);
                }
                else if ((v = strstr(line, "KnobTileBottom ")) == line)
                {
                    GetIntegers(v, &data->KnobTileBottom_o,
                        &data->KnobTileBottom_s);
                }
                else if ((v = strstr(line, "KnobBottom ")) == line)
                {
                    GetIntegers(v, &data->KnobBottom_o,
                        &data->KnobBottom_s);
                }
                else if ((v = strstr(line, "ContainerBottom ")) == line)
                {
                    GetIntegers(v, &data->ContainerBottom_o,
                        &data->ContainerBottom_s);
                }
                else if ((v = strstr(line, "ContainerLeft ")) == line)
                {
                    GetIntegers(v, &data->ContainerLeft_o,
                        &data->ContainerLeft_s);
                }
                else if ((v = strstr(line, "ContainerHorTile ")) == line)
                {
                    GetIntegers(v, &data->ContainerHorTile_o,
                        &data->ContainerHorTile_s);
                }
                else if ((v = strstr(line, "KnobLeft ")) == line)
                {
                    GetIntegers(v, &data->KnobLeft_o, &data->KnobLeft_s);
                }
                else if ((v = strstr(line, "KnobTileLeft ")) == line)
                {
                    GetIntegers(v, &data->KnobTileLeft_o,
                        &data->KnobTileLeft_s);
                }
                else if ((v = strstr(line, "KnobHorGripper ")) == line)
                {
                    GetIntegers(v, &data->KnobHorGripper_o,
                        &data->KnobHorGripper_s);
                }
                else if ((v = strstr(line, "KnobTileRight ")) == line)
                {
                    GetIntegers(v, &data->KnobTileRight_o,
                        &data->KnobTileRight_s);
                }
                else if ((v = strstr(line, "KnobRight ")) == line)
                {
                    GetIntegers(v, &data->KnobRight_o, &data->KnobRight_s);
                }
                else if ((v = strstr(line, "ContainerRight ")) == line)
                {
                    GetIntegers(v, &data->ContainerRight_o,
                        &data->ContainerRight_s);
                }
            }
        }
        while (line);
        Close(file);
    }
    STRPTR path = allocPath(data->filename);
    if (path)
    {
        BPTR lock = Lock(path, ACCESS_READ);
        if (lock)
        {
            BPTR oldcd = CurrentDir(lock);
            data->img_verticalcontainer =
                GetImageFromFile("Container/Vertical", scr);
            data->img_verticalknob = GetImageFromFile("Knob/Vertical", scr);
            data->img_horizontalcontainer =
                GetImageFromFile("Container/Horizontal", scr);
            data->img_horizontalknob =
                GetImageFromFile("Knob/Horizontal", scr);
            data->img_up = GetImageFromFile("ArrowUp/default", scr);
            data->img_down = GetImageFromFile("ArrowDown/default", scr);
            data->img_left = GetImageFromFile("ArrowLeft/default", scr);
            data->img_right = GetImageFromFile("ArrowRight/default", scr);

            CurrentDir(oldcd);
            UnLock(lock);

        }
        freeString(path);
    }

    if (data->img_horizontalcontainer && data->img_horizontalknob
        && data->img_verticalcontainer && data->img_verticalknob
        && data->img_up && data->img_down && data->img_left
        && data->img_right)
        return TRUE;
    return FALSE;
}

void FreePropConfig(struct dt_node *data)
{
    DisposeImageContainer(data->img_verticalcontainer);
    DisposeImageContainer(data->img_verticalknob);
    DisposeImageContainer(data->img_horizontalcontainer);
    DisposeImageContainer(data->img_horizontalknob);
    DisposeImageContainer(data->img_up);
    DisposeImageContainer(data->img_down);
    DisposeImageContainer(data->img_left);
    DisposeImageContainer(data->img_right);

}

BOOL ReadFrameConfig(CONST_STRPTR filename, struct dt_frame_image *fi,
    struct Screen *scr)
{

    char buffer[256];
    char *line, *v;
    BPTR file;

    fi->noalpha = FALSE;

    file = Open(filename, MODE_OLDFILE);
    if (file)
    {
        do
        {
            line = FGets(file, buffer, 256);
            if (line)
            {
                if ((v = strstr(line, "TileLeft ")) == line)
                {
                    fi->tile_left = GetInt(v);
                }
                else if ((v = strstr(line, "TileTop ")) == line)
                {
                    fi->tile_top = GetInt(v);
                }
                else if ((v = strstr(line, "TileRight ")) == line)
                {
                    fi->tile_right = GetInt(v);
                }
                else if ((v = strstr(line, "TileBottom ")) == line)
                {
                    fi->tile_bottom = GetInt(v);
                }
                else if ((v = strstr(line, "InnerLeft ")) == line)
                {
                    fi->inner_left = GetInt(v);
                }
                else if ((v = strstr(line, "InnerTop ")) == line)
                {
                    fi->inner_top = GetInt(v);
                }
                else if ((v = strstr(line, "InnerRight ")) == line)
                {
                    fi->inner_right = GetInt(v);
                }
                else if ((v = strstr(line, "InnerBottom ")) == line)
                {
                    fi->inner_bottom = GetInt(v);
                }
                else if ((v = strstr(line, "NoAlpha ")) == line)
                {
                    fi->noalpha = GetBool(v, "Yes");
                }
            }
        }
        while (line);
        Close(file);
    }

    STRPTR path = allocPath(filename);
    if (path)
    {
        BPTR lock = Lock(path, ACCESS_READ);
        if (lock)
        {
            BPTR oldcd = CurrentDir(lock);
            fi->img_up = GetImageFromFile("up/default", scr);
            fi->img_down = GetImageFromFile("down/default", scr);

            CurrentDir(oldcd);
            UnLock(lock);

        }
        freeString(path);
    }
    if (fi->img_up && fi->img_down)
        return TRUE;
    return FALSE;
}

void FreeFrameConfig(struct dt_frame_image *fi)
{
    if (fi != NULL)
    {
        DisposeImageContainer(fi->img_up);
        DisposeImageContainer(fi->img_down);
    }
}

void dispose_custom_frame(struct dt_frame_image *fi)
{
    if (fi != NULL)
    {
        FreeVec(((struct dt_custom_frame *)fi)->inside);
        FreeFrameConfig(fi);
        FreeVec(fi);
    }
}

/* How far a picture frame reaches in along the middle of a side (n
 * pixels from p, step apart, from the cropped edge): one past its last
 * pixel that is not transparent, as MUI 5 makes the frame (MorphOS 3.21,
 * measured with test pictures: a line 1, lines at 0 and 3 4) */
static short frame_picture_reach(const ULONG *p, int step, int n)
{
    int i, r = 0;

    for (i = 0; i < n; i++)
        if (GET_A(p[i * step]))
            r = i + 1;
    return r;
}

/* A MUI 4 picture frame (MorphOS's MUIGfx/frames, a theme's picture
 * frames as the preferences program converts them): three squares side
 * by side, the frame up, the frame down and the inside's shape; each
 * square's corners are a third of it */
static BOOL ReadFramePicture(CONST_STRPTR filename, struct dt_frame_image *fi,
    struct Screen *scr)
{
    char name[256];
    struct NewImage *ni;
    CONST_STRPTR m;
    int s, i, vis = 100;

    /* modifiers after the name (the 0xa7 byte, MUI 4's): VIS=n, the
     * frame's opacity in percent; the others are not drawn */
    for (i = 0; filename[i] && (UBYTE)filename[i] != 0xa7; i++)
        if (i == sizeof(name) - 1)
            return FALSE;
    CopyMem((APTR)filename, name, i);
    name[i] = 0;
    for (m = filename + i; *m; )
    {
        /* each modifier follows the 0xa7 byte or a space */
        if (m[1] == 'V' && m[2] == 'I' && m[3] == 'S' && m[4] == '=')
            for (vis = 0, m += 5; *m >= '0' && *m <= '9'; m++)
                vis = vis * 10 + *m - '0';
        else
            m++;
        while (*m && *m != ' ')
            m++;
    }
    if (!(ni = GetImageFromFile(name, scr)))
        return FALSE;
    s = ni->h;
    if (ni->w >= 2 * s && s >= 3)
    {
        const ULONG *d = ni->data;
        int w = ni->w, c = 0, t;

        /* MUI 5 crops the picture to what is not transparent in the frame
         * up: that is the object's edge (MorphOS 3.21, test pictures).
         * The same margin all round here. */
        for (c = 0; 2 * c < s - 2; c++)
        {
            for (i = c; i < s - c; i++)
                if (GET_A(d[c * w + i]) || GET_A(d[(s - 1 - c) * w + i])
                    || GET_A(d[i * w + c]) || GET_A(d[i * w + s - 1 - c]))
                    break;
            if (i < s - c)
                break;
        }
        d += c * w + c;
        t = s / 3 - c;
        if (t < 1)
            t = 1;
        s -= 2 * c;
        if ((fi->img_up = NewImageContainer(s, s))
            && (fi->img_down = NewImageContainer(s, s)))
        {
            DrawPartToImage(ni, fi->img_up, c, c, s, s, 0, 0);
            DrawPartToImage(ni, fi->img_down, s + 3 * c, c, s, s, 0, 0);

            fi->tile_left = fi->tile_top = fi->tile_right
                = fi->tile_bottom = t;
            fi->inner_left = frame_picture_reach(d + s / 2 * w, 1, t);
            fi->inner_right = frame_picture_reach(d + s / 2 * w + s - 1, -1,
                t);
            fi->inner_top = frame_picture_reach(d + s / 2, w, t);
            fi->inner_bottom = frame_picture_reach(d + (s - 1) * w + s / 2,
                -w, t);
            /* the inside's shape, where the third square has it: black
             * (dark, opaque) is inside */
            if (w >= 3 * (s + 2 * c) && s < 256
                && (((struct dt_custom_frame *)fi)->inside = AllocVec(2 * s,
                    MEMF_ANY)))
            {
                UBYTE *in = ((struct dt_custom_frame *)fi)->inside;
                int y, x;

                ((struct dt_custom_frame *)fi)->inside_size = s;
                for (y = 0; y < s; y++)
                {
                    const ULONG *row = d + y * w + 2 * (s + 2 * c);

                    for (x = 0; x < s && (GET_A(row[x]) < 128
                        || GET_R(row[x]) >= 128); x++)
                        ;
                    in[2 * y] = x == s ? 0xff : x;
                    for (x = 0; x < s && (GET_A(row[s - 1 - x]) < 128
                        || GET_R(row[s - 1 - x]) >= 128); x++)
                        ;
                    in[2 * y + 1] = x == s ? 0xff : x;
                }
                /* all inside: the plain square needs no clipping */
                for (y = 0; y < 2 * s && !in[y]; y++)
                    ;
                if (y == 2 * s)
                {
                    FreeVec(in);
                    ((struct dt_custom_frame *)fi)->inside = NULL;
                }
            }
            if (vis < 100)
                for (i = 0; i < s * s; i++)
                {
                    ULONG *u = &fi->img_up->data[i];
                    ULONG *dn = &fi->img_down->data[i];

                    *u = SET_ARGB((UWORD)GET_A(*u) * vis / 100, GET_R(*u),
                        GET_G(*u), GET_B(*u));
                    *dn = SET_ARGB((UWORD)GET_A(*dn) * vis / 100, GET_R(*dn),
                        GET_G(*dn), GET_B(*dn));
                }
        }
    }
    DisposeImageContainer(ni);
    return fi->img_up && fi->img_down;
}

struct dt_frame_image *load_custom_frame(CONST_STRPTR filename,
    struct Screen *scr)
{
    struct dt_frame_image *fi;
    STRPTR part;
    BOOL config;

    /* Every window open tries all 16 custom frame slots; most are empty.
     * Decide on the name before allocating anything. */
    if (!filename || !filename[0])
        return NULL;
    /* Keep nested library calls separate: FilePart uses DOSBase,
     * while the outer inline Stricmp needs UtilityBase in A6. */
    part = FilePart(filename);
    config = Stricmp(part, "frame.config") == 0;
    fi = AllocVec(sizeof(struct dt_custom_frame), MEMF_ANY | MEMF_CLEAR);
    if (fi && !(config ? ReadFrameConfig(filename, fi, scr)
        : ReadFramePicture(filename, fi, scr)))
    {
        FreeFrameConfig(fi);
        FreeVec(fi);
        fi = NULL;
    }
    if (fi)
        dt_custom_frame_init((struct dt_custom_frame *)fi);
    return fi;
}

/* a picture datatypes identifies as PNG read by the PNG module alone, so
 * it is decoded once; FALSE (no PNG, or the module failed) goes on to
 * NewDTObject as before. Apart from dt_load_picture, so its frame stays
 * as it was */
static __attribute__((noinline)) BOOL dt_load_png(struct dt_node *node,
    CONST_STRPTR filename, struct Screen *scr)
{
    UWORD pw, ph;

    if (!ZUNE_DATATYPES() || !dt_file_is_png(filename)
        || !(node->png = dt_png_load(filename, scr, &pw, &ph)))
        return FALSE;
    node->width = pw;
    node->height = ph;
    node->mask = node->png->translucent ? mskHasAlpha : mskNone;
    MUIMB(MUIMasterBase)->PngLoaded = 1;
    return TRUE;
}

/* The pictures that are not there: settings that name pictures of an
 * uninstalled MUI had each looked for in up to eight places again, for
 * every image of every window opened. Checksums of the last ones, all
 * forgotten when settings are loaded (a program starts, or they change).
 * Under ZuneSemaphore. */
#define DT_MISSING 128
static ULONG dt_missing[DT_MISSING];
static UWORD dt_nmissing, dt_misspos;
static UBYTE dt_missloads;

/* Is filename known to be missing? With add: it did not load; keep it if
 * there is no such file (a picture that is there may load later, with
 * more memory). A name without a device means another file in each
 * program's current drawer: the task is in its checksum. */
static __attribute__((noinline)) ULONG dt_missing_sum(CONST_STRPTR filename)
{
    CONST_STRPTR s;
    ULONG sum = 1;

    if (dt_missloads != MUIMB(MUIMasterBase)->CfgLoads)
    {
        dt_missloads = MUIMB(MUIMasterBase)->CfgLoads;
        dt_nmissing = dt_misspos = 0;
    }
    if (!strchr(filename, ':'))
        sum = (ULONG)FindTask(NULL);
    for (s = filename; *s; s++)
        sum = (sum << 5) + sum + (UBYTE)*s;
    return sum;
}

/* filename is not there */
static __attribute__((noinline)) void dt_missing_add(CONST_STRPTR filename)
{
    dt_missing[dt_misspos] = dt_missing_sum(filename);
    if (++dt_misspos > dt_nmissing)
        dt_nmissing = dt_misspos;
    if (dt_misspos == DT_MISSING)
        dt_misspos = 0;
}

static __attribute__((noinline)) BOOL dt_is_missing(CONST_STRPTR filename,
    BOOL add)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    ULONG sum = dt_missing_sum(filename);
    UWORD i;
    BPTR lock;
    APTR win;

    if (!add)
    {
        for (i = 0; i < dt_nmissing; i++)
            if (dt_missing[i] == sum)
                return TRUE;
        return FALSE;
    }
    if (me->pr_Task.tc_Node.ln_Type != NT_PROCESS)
        return FALSE;
    win = me->pr_WindowPtr;
    me->pr_WindowPtr = (APTR)-1;
    if ((lock = Lock(filename, SHARED_LOCK)))
        UnLock(lock);
    else if (IoErr() != ERROR_NO_FREE_STORE)
        dt_missing_add(filename);
    me->pr_WindowPtr = win;
    return FALSE;
}

/* Brushes OpenMUI read itself are kept when their last window closes
 * (count 0, the newest last in dt_list): a window opened again, a popup,
 * a program started next to another had every arrow and check mark read
 * and made again, 9 files for an ordinary window. A kept one is plain
 * memory (a planar bitmap, no pens or datatypes objects of a screen), is
 * taken again for the same screen address, pens and depth, and after a
 * settings load only if its file's date and size are still the same. At
 * most DT_KEPT of them; all freed when the last program closes the
 * library (dt_free_kept). */
#define DT_KEPT 24
static UWORD dt_nkept;

static __attribute__((noinline)) void dt_node_free(struct dt_node *node)
{
    Remove((struct Node *)node);
    if (node->bfi != NULL)
    {
        if (node->bfi->BitMap != NULL)
        {
            WaitBlit();
            FreeBitMap(node->bfi->BitMap);
        }
        FreeVec(node->bfi);
    }
    if (node->mode == MODE_PROP)
        FreePropConfig(node);
    else if (node->ilbm)
        ilbm_free(node->ilbm);
    else if (node->png)
        dt_png_free(node->png);
    else
        DisposeDTObject(node->o);
    FreeVec(node->filename);
    FreeVec(node);
}

/* May the brush be kept? Its file's date is known and its bitmap is plain
 * planar memory (a graphics card's would have to be freed at times when
 * that is not safe); its depth is remembered for the next window */
static __attribute__((noinline)) BOOL dt_keepable(struct ilbm_pic *pic)
{
    if (!pic->stamp[3]
        || !(GetBitMapAttr(pic->bm, BMA_FLAGS) & BMF_STANDARD))
        return FALSE;
    pic->depth = GetBitMapAttr(pic->bm, BMA_DEPTH);
    return TRUE;
}

/* the oldest kept brush, or all of them */
static void dt_kept_free(BOOL all)
{
    struct dt_node *node, *next;

    for (node = List_First(&dt_list); node && dt_nkept; node = next)
    {
        next = Node_Next(node);
        if (!node->count)
        {
            dt_node_free(node);
            dt_nkept--;
            if (!all)
                break;
        }
    }
}

/* The library's last close: no task is in here, no semaphore */
void dt_free_kept(void)
{
    MUIMB(MUIMasterBase)->PicturesKept = 0;
    if (dt_initialized)
        dt_kept_free(TRUE);
}

/* A name's checksum, letters folded: every lookup compared the name with
 * each loaded picture's (utility's Stricmp over 40 characters that mostly
 * begin alike, three lookups per brush, 18 pictures: 500 calls a window) */
static __attribute__((noinline)) ULONG dt_name_sum(CONST_STRPTR s)
{
    ULONG sum = 1;
    UBYTE c;

    while ((c = *s++))
        sum = (sum << 5) + sum + (c | 0x20);
    return sum;
}

/* A kept brush (count 0) is taken for a window again if it is still good
 * (ilbm_kept_valid), else freed: FALSE, the caller loads it */
static __attribute__((noinline)) BOOL dt_kept_take(struct dt_node *node,
    struct Screen *scr)
{
    dt_nkept--;
    if (ilbm_kept_valid(node->ilbm, node->filename, scr))
        return TRUE;
    dt_node_free(node);
    return FALSE;
}

/* pens: a brush's, NULL for a picture. drawers: for a name without a
 * device, or one of those places put before it: only these are remembered
 * as missing; a file a program names in full may be made at any time. */
static struct dt_node *dt_load(CONST_STRPTR filename, struct Screen *scr,
    const UWORD *pens, BOOL drawers)
{
    struct dt_node *node;
    ULONG sum = dt_name_sum(filename);
    ObtainSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
    if (!dt_initialized)
    {
        NewList(&dt_list);
        dt_initialized = 1;
    }

    node = List_First(&dt_list);
    while (node)
    {
        if (node->namesum == sum && scr == node->scr
            && !Stricmp(filename, node->filename)
            && (node->ilbm ? pens && !memcmp(pens, node->ilbm->pens,
                sizeof(node->ilbm->pens)) : node->brush == (pens != NULL)))
        {
            if (!node->count && !dt_kept_take(node, scr))
                break;
            node->count++;
            ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
            return node;
        }
        node = Node_Next(node);
    }

    if (drawers && dt_is_missing(filename, FALSE))
    {
        ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
        return NULL;
    }
    if ((node =
        (struct dt_node *)AllocVec(sizeof(struct dt_node), MEMF_CLEAR)))
    {

        if ((node->filename = StrDup(filename)))
        {
            node->namesum = sum;
            STRPTR part = FilePart(filename);
            /* create the datatypes object */
            D(bug("[Zune:DTC] %s: loading %s\n", __func__, filename));

            /* special configuration image for prop gadgets */
            if ((Stricmp(part, "prop.config") == 0)
                || (Stricmp(part, "config") == 0))
            {
                if (ReadPropConfig(node, scr))
                {

                    node->mode = MODE_PROP;
                    node->scr = scr;
                    node->count = 1;
                    AddTail((struct List *)&dt_list, (struct Node *)node);
                    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
                    return node;
                }
                else
                {
                    FreePropConfig(node);
                }
            }
            else
            {
                BOOL nofile = FALSE;

                if (pens && scr
                    && (node->ilbm = ilbm_load(filename, scr, pens,
                        &nofile)))
                {
                    node->width = node->ilbm->w;
                    node->height = node->ilbm->h;
                }
                /* no such file (the name alone and two of the three
                 * images drawers, for a brush of MUI's): nothing else is
                 * asked for it */
                if (nofile)
                {
                    FreeVec(node->filename);
                    FreeVec(node);
                    if (drawers)
                        dt_missing_add(filename);
                    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
                    return NULL;
                }
                if (node->ilbm || dt_load_png(node, filename, scr)
                    || (node->o = LoadDTPicture(filename, scr, TRUE, TRUE)))
                {
                    struct BitMapHeader *bmhd = NULL;
                    if (node->o)
                        GetDTAttrs(node->o, PDTA_BitMapHeader, (IPTR) & bmhd,
                            TAG_DONE);
                    D(bug("[Zune:DTC] %s: picture @ 0x%p\n", __func__, node->o));

                    if (bmhd)
                    {
                        node->width = bmhd->bmh_Width;
                        node->height = bmhd->bmh_Height;
                        node->mask = bmhd->bmh_Masking;
                        D(bug("[Zune:DTC] %s: picture @ 0x%p = %ldx%ld\n", __func__, node->o,
                                node->width, node->height));
                    }
                    node->brush = pens != NULL;
                    node->scr = scr;
                    node->count = 1;
                    AddTail((struct List *)&dt_list, (struct Node *)node);
                    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
                    return node;
                }
            }
            FreeVec(node->filename);
        }
        FreeVec(node);
        if (drawers)
            dt_is_missing(filename, TRUE);
    }
    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
    return NULL;
}

struct dt_node *dt_load_picture(CONST_STRPTR filename, struct Screen *scr)
{
    return dt_load(filename, scr, NULL, FALSE);
}

/* A brush by its spec's name: the name as it is, or for a name without a
 * device in the images drawers. That was four lookups from the library
 * for a brush of MUI's drawer (three that fail), each a call into this
 * module and a path made and freed, for every image at every opening of
 * a window. Now one call; the picture the name led to since the settings
 * were last loaded (a program's start: then the places are searched
 * again) is found by one walk of the pictures. */
static __attribute__((noinline)) LONG dt_len(CONST_STRPTR s)
{
    CONST_STRPTR e = s;

    while (*e)
        e++;
    return e - s;
}

static __attribute__((noinline)) BOOL dt_same_pens(const UWORD *a,
    const UWORD *b)
{
    UWORD i;

    for (i = 0; i < MPEN_COUNT; i++)
        if (a[i] != b[i])
            return FALSE;
    return TRUE;
}

struct dt_node *dt_load_brush(CONST_STRPTR name, struct Screen *scr,
    const UWORD *pens)
{
    static CONST_STRPTR const prefixes[] = {
        IMSPEC_EXTERNAL_PREFIX,
#ifdef IMSPEC_EXTERNAL_PREFIX2
        IMSPEC_EXTERNAL_PREFIX2,
#endif
#ifdef IMSPEC_EXTERNAL_PREFIX3
        IMSPEC_EXTERNAL_PREFIX3,
#endif
    };
    struct dt_node *node, *dt;
    ULONG sum;
    LONG ln, lf;
    int p, size;
    STRPTR fullpath;

    if (strchr(name, ':'))
        return dt_load(name, scr, pens, FALSE);
    sum = dt_name_sum(name);
    ln = dt_len(name);
    ObtainSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
    for (node = dt_initialized ? List_First(&dt_list) : NULL; node;
        node = Node_Next(node))
        if (node->specsum == sum && node->ilbm && node->scr == scr && pens
            && node->specloads == MUIMB(MUIMasterBase)->CfgLoads
            && dt_same_pens(pens, node->ilbm->pens)
            && (lf = dt_len(node->filename)) >= ln
            && !Stricmp(node->filename + lf - ln, name))
        {
            if (!node->count && !dt_kept_take(node, scr))
                break;
            node->count++;
            ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
            return node;
        }
    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);

    dt = dt_load(name, scr, pens, TRUE);
    for (p = 0; !dt && p < sizeof(prefixes) / sizeof(prefixes[0]); p++)
    {
        size = dt_len(prefixes[p]) + ln + 1;
        if ((fullpath = (STRPTR)AllocVec(size, MEMF_ANY)))
        {
            strcpy(fullpath, prefixes[p]);
            strcat(fullpath, name);
            fullpath[size - 1] = 0;
            dt = dt_load(fullpath, scr, pens, TRUE);
            FreeVec(fullpath);
        }
    }
    if (dt)
    {
        dt->specsum = sum;
        dt->specloads = MUIMB(MUIMasterBase)->CfgLoads;
    }
    return dt;
}

/* Nobody shows node any more: kept (the newest last), or freed */
static __attribute__((noinline)) void dt_node_drop(struct dt_node *node)
{
    if (!node->ilbm || !dt_keepable(node->ilbm))
    {
        dt_node_free(node);
        return;
    }
    if (dt_nkept >= DT_KEPT)
        dt_kept_free(FALSE);
    Remove((struct Node *)node);
    AddTail((struct List *)&dt_list, (struct Node *)node);
    dt_nkept++;
    MUIMB(MUIMasterBase)->PicturesKept = 1;
}

void dt_dispose_picture(struct dt_node *node)
{
    ObtainSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
    if (node && node->count)
    {
        node->count--;
        if (!node->count)
        {
            dt_node_drop(node);
        }
    }
    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
}
#endif /* DTC_PICTURES */

#if DTC_LIBRARY
int dt_width(struct dt_node *node)
{
    if (node)
        return node->width;
    else
        return 0;
}

int dt_height(struct dt_node *node)
{
    if (node)
        return node->height;
    else
        return 0;
}
#endif /* DTC_LIBRARY */

#if DTC_PICTURES
void dt_put_on_rastport(struct dt_node *node, struct RastPort *rp, int x,
    int y)
{
    struct BitMap *bitmap = NULL;
    struct pdtBlitPixelArray pa;
    ULONG *img;
    Object *o;
    BOOL doAlpha = TRUE;

    o = node->o;
    if (NULL == o && NULL == node->png && NULL == node->ilbm)
        return;

#ifdef __mc68000
    /* WritePixelArrayAlpha is insanely expensive on slow
     * m68k machines in planar graphics modes
     */
    doAlpha = GetBitMapAttr(rp->BitMap, BMA_DEPTH) > 8;
#endif

    if (doAlpha && node->mask == mskHasAlpha && node->png)
        WritePixelArrayAlpha(node->png->argb, 0, 0, dt_width(node) * 4, rp, x, y,
            dt_width(node), dt_height(node), 0xffffffff);
    else if (doAlpha && node->mask == mskHasAlpha)
    {
        img =
            (ULONG *) AllocVec(dt_width(node) * dt_height(node) * 4,
            MEMF_ANY);
        if (img)
        {
            pa.MethodID = PDTM_READPIXELARRAY;
            pa.pbpa_PixelData = (UBYTE *) img;
            pa.pbpa_PixelFormat = PBPAFMT_ARGB;
            pa.pbpa_PixelArrayMod = dt_width(node) * 4;
            pa.pbpa_Left = 0;
            pa.pbpa_Top = 0;
            pa.pbpa_Width = dt_width(node);
            pa.pbpa_Height = dt_height(node);
            DoMethodA(o, (Msg) & pa);
            WritePixelArrayAlpha(img, 0, 0, dt_width(node) * 4, rp, x, y,
                dt_width(node), dt_height(node), 0xffffffff);
            FreeVec((APTR) img);
        }
    }
    else
    {
        APTR mask;

        bitmap = dt_node_bitmap(node, &mask, rp, x, y);
        if (bitmap)
        {
            if (mask)
            {
#ifndef __AROS__
                MyBltMaskBitMapRastPort(bitmap, 0, 0, rp, x, y,
                    dt_width(node), dt_height(node), 0xe0, (PLANEPTR) mask);
#else
                BltMaskBitMapRastPort(bitmap, 0, 0, rp, x, y,
                    dt_width(node), dt_height(node), 0xe0, (PLANEPTR) mask);
#endif
            }
            else
                BltBitMapRastPort(bitmap, 0, 0, rp, x, y,
                    dt_width(node), dt_height(node), 0xc0);
        }
    }
}

void dt_put_mim_on_rastport(struct dt_node *node, struct RastPort *rp,
    int x, int y, int state)
{
    struct BitMap *bitmap = NULL;
    struct pdtBlitPixelArray pa;
    ULONG *img;

    Object *o;

    o = node->o;
    if (NULL == o && NULL == node->png && NULL == node->ilbm)
        return;
    int width = dt_width(node) >> 1;
    BOOL doAlpha = TRUE;

#ifdef __mc68000
    /* As in dt_put_on_rastport: on a planar screen WritePixelArrayAlpha
     * draws nothing (not a CyberGraphX bitmap), so every redraw read the
     * whole picture for no result and the brush stayed invisible; the
     * bitmap and mask below draw it. */
    doAlpha = GetBitMapAttr(rp->BitMap, BMA_DEPTH) > 8;
#endif
    if (doAlpha && node->mask == mskHasAlpha && node->png)
        WritePixelArrayAlpha(node->png->argb, state * width, 0, dt_width(node) * 4,
            rp, x, y, width, dt_height(node), 0xffffffff);
    else if (doAlpha && node->mask == mskHasAlpha)
    {
        img =
            (ULONG *) AllocVec(width * dt_height(node) * 4, MEMF_ANY);
        if (img)
        {

            int height = dt_height(node);
            pa.MethodID = PDTM_READPIXELARRAY;
            pa.pbpa_PixelData = (UBYTE *) img;
            pa.pbpa_PixelFormat = PBPAFMT_ARGB;
            pa.pbpa_PixelArrayMod = width * 4;
            pa.pbpa_Left = state * width;
            pa.pbpa_Top = 0;
            pa.pbpa_Width = width;
            pa.pbpa_Height = height;
            DoMethodA(o, (Msg) & pa);
            WritePixelArrayAlpha(img, 0, 0, width * 4, rp, x, y, width,
                height, 0xffffffff);
            FreeVec((APTR) img);
        }
    }
    else
    {
        APTR mask;

        /* the sample point lies in the first state, so x + bgx is in the box for either */
        bitmap = dt_node_bitmap(node, &mask, rp, x, y);
        if (bitmap)
        {
            if (mask)
            {
#ifndef __AROS__
                MyBltMaskBitMapRastPort(bitmap, width * state, 0, rp, x, y,
                    width, dt_height(node), 0xe0, (PLANEPTR) mask);
#else
                BltMaskBitMapRastPort(bitmap, width * state, 0, rp, x, y,
                    width, dt_height(node), 0xe0, (PLANEPTR) mask);
#endif
            }
            else
                BltBitMapRastPort(bitmap, width * state, 0, rp, x, y,
                    width, dt_height(node), 0xc0);

        }

    }
}

static void CopyTiledBitMap(struct BitMap *Src, WORD SrcOffsetX,
    WORD SrcOffsetY, WORD SrcSizeX, WORD SrcSizeY, struct BitMap *Dst,
    struct Rectangle *DstBounds)
{
    WORD FirstSizeX;  // the width of the rectangle to blit as the first column
    WORD FirstSizeY;  // the height of the rectangle to blit as the first row
    WORD SecondMinX;  // the left edge of the second column
    WORD SecondMinY;  // the top edge of the second column
    WORD SecondSizeX; // the width of the second column
    WORD SecondSizeY; // the height of the second column
    WORD Pos;         // used as starting position in the "exponential" blit
    WORD Size;        // used as bitmap size in the "exponential" blit

    // the width of the first tile, this is either the rest of the tile right
    // to SrcOffsetX or the width of the dest rect, if the rect is narrow
    FirstSizeX = MIN(SrcSizeX - SrcOffsetX, RECTSIZEX(DstBounds));

    // the start for the second tile (if used)
    SecondMinX = DstBounds->MinX + FirstSizeX;

    // the width of the second tile (we want the whole tile to be SrcSizeX
    // pixels wide, if we use SrcSizeX-SrcOffsetX pixels for the left part
    // we'll use SrcOffsetX for the right part)
    SecondSizeX = MIN(SrcOffsetX, DstBounds->MaxX - SecondMinX + 1);

    // the same values are calculated for y direction
    FirstSizeY = MIN(SrcSizeY - SrcOffsetY, RECTSIZEY(DstBounds));
    SecondMinY = DstBounds->MinY + FirstSizeY;
    SecondSizeY = MIN(SrcOffsetY, DstBounds->MaxY - SecondMinY + 1);

    // blit the first piece of the tile
    BltBitMap(Src, SrcOffsetX, SrcOffsetY, Dst, DstBounds->MinX,
        DstBounds->MinY, FirstSizeX, FirstSizeY, 0xC0, -1, NULL);

    // if SrcOffset was 0 or the dest rect was to narrow, we won't need a
    // second column
    if (SecondSizeX > 0)
        BltBitMap(Src, 0, SrcOffsetY, Dst, SecondMinX, DstBounds->MinY,
            SecondSizeX, FirstSizeY, 0xC0, -1, NULL);

    // is a second row necessary?
    if (SecondSizeY > 0)
    {
        BltBitMap(Src, SrcOffsetX, 0, Dst, DstBounds->MinX, SecondMinY,
            FirstSizeX, SecondSizeY, 0xC0, -1, NULL);
        if (SecondSizeX > 0)
            BltBitMap(Src, 0, 0, Dst, SecondMinX, SecondMinY, SecondSizeX,
                SecondSizeY, 0xC0, -1, NULL);
    }

    // this loop generates the first row of the tiles
    for (Pos = DstBounds->MinX + SrcSizeX, Size =
        MIN(SrcSizeX, DstBounds->MaxX - Pos + 1); Pos <= DstBounds->MaxX;)
    {
        BltBitMap(Dst, DstBounds->MinX, DstBounds->MinY, Dst, Pos,
            DstBounds->MinY, Size, MIN(SrcSizeY, RECTSIZEY(DstBounds)),
            0xC0, -1, NULL);
        Pos += Size;
        Size = MIN(Size << 1, DstBounds->MaxX - Pos + 1);
    }

    // this loop blit the first row down several times to fill the whole
    // dest rect
    for (Pos = DstBounds->MinY + SrcSizeY, Size =
        MIN(SrcSizeY, DstBounds->MaxY - Pos + 1); Pos <= DstBounds->MaxY;)
    {
        BltBitMap(Dst, DstBounds->MinX, DstBounds->MinY, Dst,
            DstBounds->MinX, Pos, RECTSIZEX(DstBounds), Size, 0xC0, -1,
            NULL);
        Pos += Size;
        Size = MIN(Size << 1, DstBounds->MaxY - Pos + 1);
    }
}

AROS_UFH3S(void, WindowPatternBackFillFunc,
    AROS_UFHA(struct Hook *, Hook, A0),
    AROS_UFHA(struct RastPort *, RP, A2),
    AROS_UFHA(struct BackFillMsg *, BFM, A1))
{
    AROS_USERFUNC_INIT

    WORD OffsetX;    // the offset within the tile in x direction
    WORD OffsetY;    // the offset within the tile in y direction

    // get the data for our backfillhook
    struct BackFillInfo *BFI = (struct BackFillInfo *)Hook;

#ifdef __SASC
    putreg(12, (long)Hook->h_Data);
#endif

    // The first tile normally isn't totally visible => calculate the offset
    // (offset 0 would mean that the left edge of the damage rectangle
    // coincides with the left edge of a tile). BFM->OffsetX/Y is the
    // position of the rectangle in layer coordinates; BFM->Bounds is where
    // to paint it in RP->BitMap and, for a backed up (hidden) ClipRect, is
    // relative to that ClipRect's own bitmap, so it must not be used here.
    OffsetX = BFM->OffsetX - BFI->Options.OffsetX;
//      if (BFI->Options.CenterX) // horizontal centering?
//              OffsetX -= (BFI->Screen->Width-BFI->Width)/2;

    // The same values are calculated for y direction
    OffsetY = BFM->OffsetY - BFI->Options.OffsetY;

/*
        if (BFI->Options.OffsetTitleY) // shift the tiles down?
                OffsetY -= BFI->Screen->BarHeight+1;
*/

//    if (BFI->Options.CenterY) // horizontal centering?
//        OffsetY -= (BFI->Screen->Height - BFI->Height)/2;

    CopyTiledBitMap(BFI->BitMap, MOD(OffsetX + BFI->OffsetX, BFI->Width),
        MOD(OffsetY + BFI->OffsetY, BFI->Height), BFI->CopyWidth,
        BFI->CopyHeight, RP->BitMap, &BFM->Bounds);

    AROS_USERFUNC_EXIT
}

static void CalculateCopySizes(struct BackFillInfo *BFI)
{
    BFI->CopyWidth =
        (BFI->Width >
        BFI->Options.MaxCopyWidth) ? BFI->Width : BFI->Options.
        MaxCopyWidth - BFI->Options.MaxCopyWidth % BFI->Width;
    BFI->CopyHeight =
        (BFI->Height >
        BFI->Options.MaxCopyHeight) ? BFI->Height : BFI->Options.
        MaxCopyHeight - BFI->Options.MaxCopyHeight % BFI->Height;
}

/*
**********************************************************/
void dt_put_on_rastport_tiled(struct dt_node *node, struct RastPort *rp,
    int x1, int y1, int x2, int y2, int xoffset, int yoffset)
{
    struct Screen *scr = node->scr;
    struct BitMap *bitmap = NULL;
    Object *o;

    APTR mask;

    o = node->o;
    if ((!o && !node->png && !node->ilbm) || dt_width(node) <= 0 || dt_height(node) <= 0
        || x2 < x1 || y2 < y1)
        return;

    bitmap = dt_node_bitmap(node, &mask, NULL, 0, 0);
    if (NULL == bitmap)
        return;

    ObtainSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);

    if (!node->bfi)
    {
        struct BackFillInfo *bfi =
            (struct BackFillInfo *)AllocVec(sizeof(struct BackFillInfo),
            MEMF_CLEAR);
        if (bfi)
        {
            LONG depth = GetBitMapAttr(bitmap, BMA_DEPTH);
            bfi->Hook.h_Entry = (HOOKFUNC) WindowPatternBackFillFunc;
#ifdef __SASC
            bfi->Hook.h_Data = (APTR) getreg(12);       /* register A4 */
#endif

            bfi->Options.MaxCopyWidth = 256;
            bfi->Options.MaxCopyHeight = 256;
//          bfi->Options.CenterX = FALSE; /* center the tiles horizontally? */
//          bfi->Options.CenterY = FALSE; /* center the tiles vertically? */
            bfi->Options.OffsetX = 0;   /* offset to add */
            bfi->Options.OffsetY = 0;   /* offset to add */

            /* add the screen titlebar height to the vertical offset? */
            bfi->Options.OffsetTitleY = TRUE;
            bfi->Width = dt_width(node);
            bfi->Height = dt_height(node);

            CalculateCopySizes(bfi);

            if ((bfi->BitMap =
                    AllocBitMap(bfi->CopyWidth, bfi->CopyHeight, depth,
                        BMF_INTERLEAVED | BMF_MINPLANES,
                        scr->RastPort.BitMap)))
            {
                struct Rectangle CopyBounds;
                CopyBounds.MinX = 0;
                CopyBounds.MinY = 0;
                CopyBounds.MaxX = bfi->CopyWidth - 1;
                CopyBounds.MaxY = bfi->CopyHeight - 1;

                CopyTiledBitMap(bitmap, 0, 0, bfi->Width, bfi->Height,
                    bfi->BitMap, &CopyBounds);
            }
            else
            {
                FreeVec(bfi);
                bfi = NULL;
            }
        }
        node->bfi = bfi;
    }

    if (node->bfi)
    {
        struct BackFillInfo *bfi = node->bfi;
        struct Rectangle rect;

        rect.MinX = x1;
        rect.MinY = y1;
        rect.MaxX = x2;
        rect.MaxY = y2;

        /* xoffset/yoffset are in layer coordinates, like the hook's offsets */
        bfi->OffsetX = xoffset;
        bfi->OffsetY = yoffset;

        DoHookClipRects((struct Hook *)bfi, rp, &rect);
    }
    ReleaseSemaphore(&MUIMB(MUIMasterBase)->ZuneSemaphore);
}
#endif /* DTC_PICTURES */
