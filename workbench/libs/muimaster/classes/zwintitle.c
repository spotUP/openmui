/* The title gadget module (modules.h): the extra title bar gadgets
 * (Popup, Prefs, Snapshot, Iconify) and the Popup gadget's window menu
 * (wintitle.c). Off by default; the library calls it through modules.c
 * under the names modules.h gives them. */

#define zune_wintitle_create zmod_wintitle_create
#define zune_wintitle_menu zmod_wintitle_menu
#include "../wintitle.c"
#include <stdio.h>
#include <proto/dos.h>
#include <proto/layers.h>
#include <intuition/icclass.h>
#include "classes/application.h"
#include "classes/configdata.h"
#include "classes/dataspace.h"
#include "imspec.h"

/* MUIM_Window_Snapshot's change of the saved files (modules.h,
 * zune_window_save_snapshot): only explicit snapshots save, so the code
 * is loaded when a program or the user takes one (2026-11-13: it was in
 * the library) */
/* Edit only this ID in each saved position table. In particular, Save must
 * not copy session-only appearance preferences from ENV into ENVARC. */
static void zmod_window_save_snapshot(Object *obj, ULONG id, BOOL remember)
{
    Object *app = _app(obj), *config;
    CONST_STRPTR base = NULL;
    struct windowpos *current = NULL;
    struct {
        ULONG size;
        struct windowpos entries[MAXWINS];
    } *positions;
    int file;
    get(app, MUIA_Application_Base, &base);
    if (!base || !*base) return;
    set(app, MUIA_Application_SearchWinId, id);
    get(app, MUIA_Application_GetWinPos, &current);
    if (remember && !current) return;
    positions = AllocVec(sizeof(*positions), MEMF_PUBLIC | MEMF_CLEAR);
    config = MUI_NewObject(MUIC_Configdata, TAG_DONE);
    if (!positions || !config) goto done;
    for (file = 0; file < 2; file++)
    {
        char path[256];
        ULONG *saved, bytes = 0, count = 0, i;
        if (snprintf(path, sizeof(path), "%s:OpenMUI/%s.prefs",
                file ? "ENVARC" : "ENV", base) >= sizeof(path)) continue;
        BPTR existing = Lock(path, SHARED_LOCK);
        if (existing) UnLock(existing);
        DoMethod(config, MUIM_Dataspace_Clear);
        if (!DoMethod(config, MUIM_Configdata_Load, path) && existing)
            continue; /* Never replace an existing file that could not be read. */
        saved = (ULONG *)DoMethod(config, MUIM_Dataspace_Get,
            MUICFG_WindowPos, &bytes);
        if (saved)
        {
            if (bytes < sizeof(ULONG) || bytes > sizeof(*positions) ||
                *saved != bytes ||
                (bytes - sizeof(ULONG)) % sizeof(struct windowpos))
                continue; /* Preserve malformed data rather than reading past it. */
            count = (bytes - sizeof(ULONG)) / sizeof(struct windowpos);
            CopyMem(saved + 1, positions->entries,
                count * sizeof(struct windowpos));
        }
        for (i = 0; i < count; i++)
            if (positions->entries[i].id == id) break;
        if (remember)
        {
            if (i == count && count >= MAXWINS - 1) continue;
            positions->entries[i] = *current;
            if (i == count) count++;
        }
        else if (i < count)
        {
            memmove(&positions->entries[i], &positions->entries[i + 1],
                (count - i - 1) * sizeof(struct windowpos));
            count--;
        }
        positions->size = sizeof(ULONG) + count * sizeof(struct windowpos);
        if (count)
            DoMethod(config, MUIM_Dataspace_Add, positions, positions->size,
                MUICFG_WindowPos);
        else
            DoMethod(config, MUIM_Dataspace_Remove, MUICFG_WindowPos);
        DoMethod(config, MUIM_Configdata_Save, path);
    }
done:
    if (config) MUI_DisposeObject(config);
    FreeVec(positions);
}

/* One border arrow button; its gadget ID is allocated before it is made,
 * as before (the IDs come out in the same order) */
static __attribute__((noinline)) Object *border_button(Object *obj,
    Object *prev, struct Image *img, LONG relright, LONG relbottom,
    ULONG border)
{
    return NewObject(NULL, "buttongclass",
        GA_Image, (IPTR) img,
        GA_RelRight, relright,
        GA_RelBottom, relbottom,
        border, TRUE,
        GA_Previous, (IPTR) prev,
        GA_ID, DoMethod(obj, MUIM_Window_AllocGadgetID),
        ICA_TARGET, ICTARGET_IDCMP, TAG_DONE);
}

/* One border prop gadget: the four position and size tags are those of
 * the scroller's direction */
static __attribute__((noinline)) Object *border_prop(Object *obj,
    Object *prev, ULONG relpostag, LONG relpos, ULONG postag, LONG pos,
    ULONG sizetag, LONG size, ULONG relsizetag, LONG relsize,
    ULONG border, ULONG freedom)
{
    return NewObject(NULL, "propgclass",
        relpostag, relpos,
        postag, pos,
        sizetag, size,
        relsizetag, relsize,
        border, TRUE,
        GA_ID, DoMethod(obj, MUIM_Window_AllocGadgetID),
        prev ? GA_Previous : TAG_IGNORE, (IPTR) prev,
        PGA_Borderless, TRUE,
        PGA_NewLook, TRUE,
        PGA_Freedom, freedom,
        PGA_Top, 0,
        PGA_Total, 2,
        PGA_Visible, 1, ICA_TARGET, ICTARGET_IDCMP, TAG_DONE);
}

/* The window border scrollers (modules.h, zune_window_scrollers): with
 * gads NULL the system images they need that are not made yet, else
 * their gadgets */
static void zmod_window_scrollers(Object *obj, struct MUI_RenderInfo *mri,
    Object **gads, ULONG which)
{
    static const UBYTE sys[5] = {
        LEFTIMAGE, RIGHTIMAGE, UPIMAGE, DOWNIMAGE, SIZEIMAGE };
    static const UBYTE need[5] = {
        ZUNE_BS_BOTTOM, ZUNE_BS_BOTTOM, ZUNE_BS_RIGHT, ZUNE_BS_RIGHT,
        ZUNE_BS_RIGHT | ZUNE_BS_BOTTOM };
    Object **img = &mri->mri_LeftImage, *prev = NULL;
    struct Image *up, *down, *left, *right, *size;
    int i;

    if (!gads)
    {
        for (i = 0; i < 5; i++)
            if (!img[i] && (which & need[i]))
                img[i] = NewObject(NULL, "sysiclass", SYSIA_DrawInfo,
                    (IPTR)mri->mri_DrawInfo, SYSIA_Which, sys[i], TAG_DONE);
        return;
    }
    left = (struct Image *)img[0];
    right = (struct Image *)img[1];
    up = (struct Image *)img[2];
    down = (struct Image *)img[3];
    size = (struct Image *)img[4];
    if (!size)
        return;

    /* gads: the vertical prop, its up and down button, the horizontal
     * prop, its left and right button (window.c) */
    if ((which & ZUNE_BS_RIGHT) && up && down)
    {
        int voffset = down->Width / 4;

        prev = gads[0] = border_prop(obj, NULL,
            GA_RelRight, 1 - (up->Width - voffset),
            GA_Top, mri->mri_BorderTop + 2,
            GA_Width, up->Width - voffset * 2,
            GA_RelHeight, -(mri->mri_BorderTop + 2)
            - up->Height - down->Height - size->Height - 2,
            GA_RightBorder, FREEVERT);
        prev = gads[1] = border_button(obj, prev, up,
            1 - up->Width, 1 - up->Height - down->Height - size->Height,
            GA_RightBorder);
        prev = gads[2] = border_button(obj, prev, down,
            1 - down->Width, 1 - down->Height - size->Height,
            GA_RightBorder);
    }
    if ((which & ZUNE_BS_BOTTOM) && left && right)
    {
        int hoffset = right->Height / 4;

        prev = gads[3] = border_prop(obj, prev,
            GA_RelBottom, 1 - (left->Height - hoffset),
            GA_Left, mri->mri_BorderLeft,
            GA_Height, left->Height - hoffset * 2,
            GA_RelWidth, -(mri->mri_BorderLeft)
            - left->Width - right->Width - size->Width - 2,
            GA_BottomBorder, FREEHORIZ);
        prev = gads[4] = border_button(obj, prev, left,
            1 - left->Width - right->Width - size->Width, 1 - left->Height,
            GA_BottomBorder);
        gads[5] = border_button(obj, prev, right,
            1 - right->Width - size->Width, 1 - right->Height,
            GA_BottomBorder);
    }
}

/* MUI 5's scrollable contents for a window larger than the screen
 * (modules.h, zune_window_scrollwrap) */
static Object *zmod_window_scrollwrap(Object *obj, ULONG op)
{
    Object *virt = NULL, *root = NULL, *sg;
    struct List *children = NULL;
    APTR cstate;

    if (op == ZUNE_SW_IMAGES)
    {
        zmod_window_scrollers(NULL, (struct MUI_RenderInfo *)obj, NULL,
            ZUNE_BS_RIGHT | ZUNE_BS_BOTTOM);
        return NULL;
    }
    if (op == ZUNE_SW_WRAP || op == ZUNE_SW_WRAPBORDER)
    {
        /* obj is the window, its root set up no more: both groups made
         * empty first, so a failure leaves the root as it was */
        get(obj, MUIA_Window_RootObject, &root);
        virt = MUI_NewObject(MUIC_Virtgroup, TAG_DONE);
        sg = virt ? MUI_NewObject(MUIC_Scrollgroup,
            MUIA_Scrollgroup_UseWinBorder, op == ZUNE_SW_WRAPBORDER,
            MUIA_Scrollgroup_Contents, (IPTR)virt, TAG_DONE) : NULL;
        if (!sg)
        {
            if (virt)
                MUI_DisposeObject(virt);
            return NULL;
        }
        DoMethod(root, MUIM_DisconnectParent);
        DoMethod(virt, OM_ADDMEMBER, (IPTR)root);
        DoMethod(sg, MUIM_ConnectParent, (IPTR)obj);
        return sg;
    }
    get(obj, MUIA_Scrollgroup_Contents, &virt);
    if (virt)
        get(virt, MUIA_Group_ChildList, &children);
    if (children)
    {
        cstate = children->lh_Head;
        root = NextObject(&cstate);
    }
    if (op == ZUNE_SW_UNWRAP && root)
    {
        DoMethod(virt, OM_REMMEMBER, (IPTR)root);
        MUI_DisposeObject(obj);
    }
    return root;
}

/* The window back buffer (modules.h): the screen's size, so no resize
 * outgrows it; a layer over all of it, as drawing through a RastPort
 * without one is not clipped (MUI's clip regions are installed there too,
 * mui_addclipregion.c), and a buffer that cannot have one is not used */
static void zmod_window_buffer(struct MUI_RenderInfo *mri)
{
    struct Window *win = mri->mri_Window;
    struct RastPort *rp;
    struct Layer_Info *li;
    struct BitMap *bm;
    struct Layer *l;

    /* the RastPort is the module's too: the render info has a pointer */
    if (!(rp = AllocVec(sizeof(*rp), MEMF_ANY)))
        return;
    if ((bm = AllocBitMap(win->WScreen->Width, win->WScreen->Height,
        GetBitMapAttr(win->RPort->BitMap, BMA_DEPTH), 0, win->RPort->BitMap)))
    {
        if ((li = NewLayerInfo()))
        {
            if ((l = CreateUpfrontLayer(li, bm, 0, 0, win->WScreen->Width - 1,
                win->WScreen->Height - 1, LAYERSIMPLE, NULL)))
            {
                InitRastPort(rp);
                rp->BitMap = bm;
                rp->Layer = l;
                mri->mri_Tail->BufferRP = rp;
                mri->mri_BufferBM = bm;
                return;
            }
            DisposeLayerInfo(li);
        }
        FreeBitMap(bm);
    }
    FreeVec(rp);
}

static void zmod_window_unbuffer(struct MUI_RenderInfo *mri)
{
    struct Layer *l = mri->mri_Tail->BufferRP->Layer;
    struct Layer_Info *li = l->LayerInfo;

    DeleteLayer(0, l);
    DisposeLayerInfo(li);
    /* DeleteLayer clears the layer's area with a blit that may still run:
     * freeing the bitmap under it corrupted the free memory list (the
     * next allocation crashed) */
    WaitBlit();
    FreeBitMap(mri->mri_BufferBM);
    mri->mri_BufferBM = NULL;
    FreeVec(mri->mri_Tail->BufferRP);
    mri->mri_Tail->BufferRP = NULL;
}

/* The hover background (spotUP's PR #6, for buttons): a button under the
 * pointer (RelVerify or Toggle, with a background of its own, shown and
 * not disabled) draws MUICFG_Background_Hover instead of its own. Its
 * background pointer is swapped while it is under the pointer
 * (MADF2_HOVERED), so no drawing code looks at hover at all; Area gives
 * the own one back before the object is hidden or given another
 * (zune_hover_gone). The same walk finds MUI 4/5's MUIA_FrameDynamic
 * objects (the window says it has some: window.c, MUIWF_FRAMEDYN): the
 * one under the pointer shows its frame (MADF2_FRAMEHIDDEN off, also
 * MADF2_HOVERED, the MUI 4/5 module hides it otherwise). One record per
 * window with a hovered object, each used only by its window's task; the
 * list linked under Forbid. */
struct hover
{
    struct hover *next;
    Object *win, *obj;
    struct MUI_ImageSpec_intern *own, *spec;
    Object *fobj;               /* the FrameDynamic object shown framed */
};
static struct hover *hovers;

static BOOL hover_button(Object *obj)
{
    struct MUI_AreaData *d = muiAreaData(obj);

    return (d->mad_InputMode == MUIV_InputMode_RelVerify
            || d->mad_InputMode == MUIV_InputMode_Toggle)
        && d->mad_Background
        && (d->mad_Flags & (MADF_CANDRAW | MADF_DISABLED)) == MADF_CANDRAW;
}

static BOOL hover_inside(Object *obj, LONG x, LONG y)
{
    return (_flags(obj) & MADF_CANDRAW) && x >= _left(obj)
        && x <= _right(obj) && y >= _top(obj) && y <= _bottom(obj);
}

/* What hover_find looks for at x,y: the innermost hover button (when
 * buttons) and FrameDynamic object; one pointer down the recursion */
struct hfind
{
    LONG x, y;
    Object *btn, *fd;
    BOOL buttons;
};

static void hover_find(Object *obj, struct hfind *f)
{
    struct List *children = NULL;
    Object *child;
    APTR state;

    if (!hover_inside(obj, f->x, f->y))
        return;
    get(obj, MUIA_Group_ChildList, &children);
    if (children)
        for (state = children->lh_Head; (child = NextObject(&state)); )
            hover_find(child, f);
    if (f->buttons && !f->btn && hover_button(obj))
        f->btn = obj;
    if (!f->fd && (muiAreaData(obj)->mad_Flags2 & MADF2_FRAMEDYNAMIC))
        f->fd = obj;
}

/* The hovered button's own background back (redrawn when draw) */
static void hover_end(struct hover *h, BOOL draw)
{
    struct MUI_AreaData *d = muiAreaData(h->obj);

    d->mad_Background = h->own;
    if (h->obj != h->fobj)
        d->mad_Flags2 &= ~MADF2_HOVERED;
    if (draw)
        MUI_Redraw(h->obj, MADF_DRAWOBJECT);
    zune_imspec_hide(h->spec);
    zune_imspec_cleanup(h->spec);
    h->obj = NULL;
}

/* The FrameDynamic object's frame shown (on) or hidden again */
static void frame_hover(struct hover *h, Object *obj, BOOL on, BOOL draw)
{
    struct MUI_AreaData *d = muiAreaData(obj);

    if (on)
    {
        h->fobj = obj;
        d->mad_Flags2 |= MADF2_HOVERED;
        if (!(d->mad_Flags2 & MADF2_FRAMEOFF))
            d->mad_Flags2 &= ~MADF2_FRAMEHIDDEN;
    }
    else
    {
        h->fobj = NULL;
        if (h->obj != obj)
            d->mad_Flags2 &= ~MADF2_HOVERED;
        if (d->mad_Flags2 & MADF2_FRAMEDYNAMIC)
            d->mad_Flags2 |= MADF2_FRAMEHIDDEN;
    }
    if (draw)
        MUI_Redraw(obj, MADF_DRAWOBJECT | MADF_DRAWFRAME);
}

/* The record of win (or holding obj), taken out of the list; NULL if none */
static struct hover *hover_take(Object *win, Object *obj)
{
    struct hover *h, **link;

    Forbid();
    /* by object, or by window: a record with no obj or fobj (every hover
     * background, FrameDynamic) must not match a NULL obj, or another
     * program's record is taken (the list is shared) */
    for (link = &hovers; (h = *link) && (obj ? h->obj != obj
        && h->fobj != obj : h->win != win); link = &h->next)
        ;
    if (h)
        *link = h->next;
    Permit();
    return h;
}

/* A record back into the list while it holds an object, else freed */
static void hover_keep(struct hover *h)
{
    if (h && (h->obj || h->fobj))
    {
        Forbid();
        h->next = hovers;
        hovers = h;
        Permit();
    }
    else
        FreeVec(h);
}

static void zmod_window_hover(Object *win, LONG x, LONG y)
{
    struct hover *h = hover_take(win, NULL);
    struct hfind f = { x, y, NULL, NULL, FALSE };
    Object *obj, *fobj;

    if (x >= 0)
    {
        BOOL buttons = *muiGlobalInfo(win)->mgi_Prefs->hover_background;

        if (buttons && h && h->obj && hover_inside(h->obj, x, y))
            f.btn = h->obj;
        if (h && h->fobj && hover_inside(h->fobj, x, y))
            f.fd = h->fobj;
        f.buttons = buttons && !f.btn;
        if (f.buttons || !f.fd)
            hover_find((Object *)XGET(win, MUIA_Window_RootObject), &f);
    }
    obj = f.btn;
    fobj = f.fd;
    if (h && h->obj && h->obj != obj)
        hover_end(h, TRUE);
    if (h && h->fobj && h->fobj != fobj)
        frame_hover(h, h->fobj, FALSE, TRUE);
    if (!h && (obj || fobj))
    {
        if (!(h = AllocVec(sizeof(*h), MEMF_CLEAR)))
            return;
        h->win = win;
    }
    if (obj && !h->obj && (h->spec = zune_imspec_setup(
        (IPTR)muiGlobalInfo(obj)->mgi_Prefs->hover_background,
        muiRenderInfo(obj))))
    {
        zune_imspec_show(h->spec, obj);
        h->obj = obj;
        h->own = muiAreaData(obj)->mad_Background;
        muiAreaData(obj)->mad_Background = h->spec;
        muiAreaData(obj)->mad_Flags2 |= MADF2_HOVERED;
        MUI_Redraw(obj, MADF_DRAWOBJECT);
    }
    if (fobj && !h->fobj)
        frame_hover(h, fobj, TRUE, TRUE);
    /* a record only while an object of the window is hovered */
    hover_keep(h);
}

/* obj is being hidden or given another background: its own back, its
 * dynamic frame hidden, and the window's record kept only for the other
 * object it holds */
static void zmod_hover_gone(Object *obj)
{
    struct hover *h = hover_take((Object *)-1, obj);

    if (h)
    {
        if (h->obj == obj)
            hover_end(h, FALSE);
        if (h->fobj == obj)
            frame_hover(h, obj, FALSE, FALSE);
        hover_keep(h);
    }
}

static const struct ZuneWintitleModule wintitle_module = {
    zmod_wintitle_create, zmod_wintitle_menu, zmod_window_scrollwrap,
    zmod_window_save_snapshot, zmod_window_buffer, zmod_window_unbuffer,
    zmod_window_hover, zmod_hover_gone, zmod_window_scrollers
};

BOOPSI_DISPATCHER(IPTR, Zwintitle_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&wintitle_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zwintitle_desc =
{
    MUIC_Zwintitle,
    ROOTCLASS,
    0,
    (void *) Zwintitle_Dispatcher
};
