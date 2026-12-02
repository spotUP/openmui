/*
    Copyright (C) 1999, David Le Corfec.
    Copyright (C) 2002 - 2014, The AROS Development Team.
    All rights reserved.

*/

#ifndef _MUI_CLASSES_AREA_H
#define _MUI_CLASSES_AREA_H

#ifndef INTUITION_INTUITION_H
#include <stddef.h>
#include <intuition/intuition.h>
#endif

#ifndef GRAPHICS_GRAPHICS_H
#include <graphics/gfx.h>
#endif

#ifndef _MUI_CLASSES_WINDOW_H
#include "classes/window.h"     /* for MUI_EventHandlerNode, will be gone if this MUI_AreaData is moved to area.c */
#endif

/*** Name *******************************************************************/
#define MUIA_TextColor 0x8042dba6
#define MUIM_Relayout 0x8042b381
struct MUIP_Relayout { STACKED ULONG MethodID; STACKED ULONG flags; };
#define MUIC_Area                   "Area.mui"

/*** Identifier base (for Zune extensions) **********************************/
#define MUIB_Area                   (MUIB_ZUNE | 0x00000200)

/*** Methods ****************************************************************/
#define MUIM_AskMinMax \
    (MUIB_MUI | 0x00423874) /* MUI: V4  */        /* For Custom Classes only */
#define MUIM_Cleanup \
    (MUIB_MUI | 0x0042d985) /* MUI: V4  */        /* For Custom Classes only */
#define MUIM_ContextMenuBuild \
    (MUIB_MUI | 0x00429d2e)       /* MUI: V11 */
#define MUIM_ContextMenuChoice \
    (MUIB_MUI | 0x00420f0e)       /* MUI: V11 */
#define MUIM_CreateBubble \
    (MUIB_MUI | 0x00421c41)       /* MUI: V18 */
#define MUIM_CreateDragImage \
    (MUIB_MUI | 0x0042eb6f) /* MUI: V18 */ /* For Custom Classes only, undoc */
#define MUIM_CreateShortHelp \
    (MUIB_MUI | 0x00428e93)       /* MUI: V11 */
#define MUIM_CustomBackfill \
    (MUIB_MUI | 0x00428d73)       /* Undoc */
#define MUIM_DeleteBubble \
    (MUIB_MUI | 0x004211af)       /* MUI: V18 */
#define MUIM_DeleteDragImage \
    (MUIB_MUI | 0x00423037) /* MUI: V18 */ /* For Custom Classes only, undoc */
#define MUIM_DeleteShortHelp \
    (MUIB_MUI | 0x0042d35a)       /* MUI: V11 */
#define MUIM_DoDrag \
    (MUIB_MUI | 0x004216bb) /* MUI: V18 */ /* For Custom Classes only, undoc */
#define MUIM_DragBegin \
    (MUIB_MUI | 0x0042c03a)       /* MUI: V11 */
#define MUIM_DragDrop \
    (MUIB_MUI | 0x0042c555)       /* MUI: V11 */
#define MUIM_UnknownDropDestination \
    (MUIB_MUI | 0x00425550)       /* ZUNE */
#define MUIM_DragFinish \
    (MUIB_MUI | 0x004251f0)       /* MUI: V11 */
#define MUIM_DragQuery \
    (MUIB_MUI | 0x00420261)       /* MUI: V11 */
#define MUIM_DragReport \
    (MUIB_MUI | 0x0042edad)       /* MUI: V11 */
#define MUIM_Draw \
    (MUIB_MUI | 0x00426f3f) /* MUI: V4  */        /* For Custom Classes only */
#define MUIM_DrawBackground \
    (MUIB_MUI | 0x004238ca)       /* MUI: V11 */
#define MUIM_GoActive \
    (MUIB_MUI | 0x0042491a)       /* Undoc */
#define MUIM_GoInactive \
    (MUIB_MUI | 0x00422c0c)       /* Undoc */
#define MUIM_HandleEvent \
    (MUIB_MUI | 0x00426d66) /* MUI: V16 */        /* For Custom Classes only */
#define MUIM_HandleInput \
    (MUIB_MUI | 0x00422a1a) /* MUI: V4  */        /* For Custom Classes only */
#define MUIM_Hide \
    (MUIB_MUI | 0x0042f20f) /* MUI: V4  */        /* For Custom Classes only */
#define MUIM_Setup \
    (MUIB_MUI | 0x00428354) /* MUI: V4  */        /* For Custom Classes only */
#define MUIM_Show \
    (MUIB_MUI | 0x0042cc84) /* MUI: V4  */        /* For Custom Classes only */

struct MUIP_AskMinMax
{
    STACKED ULONG MethodID;
    STACKED struct MUI_MinMax *MinMaxInfo;
};

struct MUIP_Cleanup
{
    STACKED ULONG MethodID;
};

struct MUIP_ContextMenuBuild
{
    STACKED ULONG MethodID;
    STACKED LONG mx;
    STACKED LONG my;
};

struct MUIP_ContextMenuChoice
{
    STACKED ULONG MethodID;
    STACKED Object *item;
};

struct MUIP_CreateBubble
{
    STACKED ULONG MethodID;
    STACKED LONG x;
    STACKED LONG y;
    STACKED char *txt;
    STACKED ULONG flags;
};

struct MUIP_CreateDragImage
{
    STACKED ULONG MethodID;
    STACKED LONG touchx;
    STACKED LONG touchy;
    STACKED ULONG flags;
};

struct MUIP_CreateShortHelp
{
    STACKED ULONG MethodID;
    STACKED LONG mx;
    STACKED LONG my;
};

struct MUIP_CustomBackfill
{
    STACKED ULONG MethodID;
    STACKED LONG left;
    STACKED LONG top;
    STACKED LONG right;
    STACKED LONG bottom;
    STACKED LONG xoffset;
    STACKED LONG yoffset;
};

struct MUIP_DeleteBubble
{
    STACKED ULONG MethodID;
    STACKED APTR bubble;
};

struct MUIP_DeleteDragImage
{
    STACKED ULONG MethodID;
    STACKED struct MUI_DragImage *di;
};

struct MUIP_DeleteShortHelp
{
    STACKED ULONG MethodID;
    STACKED STRPTR help;
};

struct MUIP_DoDrag
{
    STACKED ULONG MethodID;
    STACKED LONG touchx;
    STACKED LONG touchy;
    STACKED ULONG flags;
};

struct MUIP_UnknownDropDestination
{
    STACKED ULONG MethodID;
    STACKED struct IntuiMessage *imsg;
};

struct MUIP_DragBegin
{
    STACKED ULONG MethodID;
    STACKED Object *obj;
};

struct MUIP_DragDrop
{
    STACKED ULONG MethodID;
    STACKED Object *obj;
    STACKED LONG x;
    STACKED LONG y;
};

struct MUIP_DragFinish
{
    STACKED ULONG MethodID;
    STACKED Object *obj;
};

struct MUIP_DragQuery
{
    STACKED ULONG MethodID;
    STACKED Object *obj;
};

struct MUIP_DragReport
{
    STACKED ULONG MethodID;
    STACKED Object *obj;
    STACKED LONG x;
    STACKED LONG y;
    STACKED LONG update;
};

struct MUIP_Draw
{
    STACKED ULONG MethodID;
    STACKED ULONG flags;
};

struct MUIP_DrawBackground
{
    STACKED ULONG MethodID;
    STACKED LONG left;
    STACKED LONG top;
    STACKED LONG width;
    STACKED LONG height;
    STACKED LONG xoffset;
    STACKED LONG yoffset;
    STACKED LONG flags;
};

struct MUIP_DrawBackgroundBuffered
{
    STACKED ULONG MethodID;
    STACKED struct RastPort *rp;
    STACKED LONG left;
    STACKED LONG top;
    STACKED LONG width;
    STACKED LONG height;
    STACKED LONG xoffset;
    STACKED LONG yoffset;
    STACKED LONG flags;
};

struct MUIP_GoActive
{
    STACKED ULONG MethodID;
};

struct MUIP_GoInactive
{
    STACKED ULONG MethodID;
};

struct MUIP_HandleEvent
{
    STACKED ULONG MethodID;
    STACKED struct IntuiMessage *imsg;
    STACKED LONG muikey;
};

struct MUIP_HandleInput
{
    STACKED ULONG MethodID;
    STACKED struct IntuiMessage *imsg;
    STACKED LONG muikey;
};

struct MUIP_Hide
{
    STACKED ULONG MethodID;
};

struct MUIP_Setup
{
    STACKED ULONG MethodID;
    STACKED struct MUI_RenderInfo *RenderInfo;
};

struct MUIP_Show
{
    STACKED ULONG MethodID;
};

#define MUIA_PointerType (MUIB_MUI | 0x0042b467) /* V20 isg LONG */
#define MUIM_WhichPointerType (MUIB_MUI | 0x0042e212) /* V20 */
struct MUIP_WhichPointerType
{
    STACKED ULONG MethodID;
    STACKED LONG mx;
    STACKED LONG my;
};

#define MUIV_PointerType_Parent (-1)
#define MUIV_PointerType_Normal 0
#define MUIV_PointerType_Busy 1
#define MUIV_PointerType_Alias 2
#define MUIV_PointerType_Cell 3
#define MUIV_PointerType_ColumnResize 4
#define MUIV_PointerType_ContextMenu 5
#define MUIV_PointerType_Copy 6
#define MUIV_PointerType_Cross 7
#define MUIV_PointerType_DragAndDrop 8
#define MUIV_PointerType_EastResize 9
#define MUIV_PointerType_EastWestResize 10
#define MUIV_PointerType_Hand 11
#define MUIV_PointerType_Help 12
#define MUIV_PointerType_Link 13
#define MUIV_PointerType_Menu 14
#define MUIV_PointerType_NoDrop 15
#define MUIV_PointerType_None 16
#define MUIV_PointerType_NorthEastResize 17
#define MUIV_PointerType_NorthEastSouthWestResize 18
#define MUIV_PointerType_NorthResize 19
#define MUIV_PointerType_NorthSouthResize 20
#define MUIV_PointerType_NorthWestResize 21
#define MUIV_PointerType_NorthWestSouthEastResize 22
#define MUIV_PointerType_NotAllowed 23
#define MUIV_PointerType_Progress 24
#define MUIV_PointerType_RowResize 25
#define MUIV_PointerType_ScrollAll 26
#define MUIV_PointerType_SouthEastResize 27
#define MUIV_PointerType_SouthResize 28
#define MUIV_PointerType_SouthWestResize 29
#define MUIV_PointerType_Text 30
#define MUIV_PointerType_VerticalText 31
#define MUIV_PointerType_WestResize 32
#define MUIV_PointerType_ZoomIn 33
#define MUIV_PointerType_ZoomOut 34
#define MUIV_PointerType_Pen 35
#define MUIV_PointerType_Rotate 36
#define MUIV_PointerType_Rubber 37
#define MUIV_PointerType_Select 38
#define MUIV_PointerType_Smudge 39
#define MUIV_PointerType_Rotation MUIV_PointerType_Rotate
#define MUIV_PointerType_Count 40

/* Public MUI layout carries absolute window coordinates. */
#define MUIM_Layout \
    (MUIB_MUI | 0x0042845b) /* MUI: V4 */

struct MUIP_Layout
{
    STACKED ULONG MethodID;
    STACKED LONG left;
    STACKED LONG top;
    STACKED LONG width;
    STACKED LONG height;
    STACKED ULONG flags;
};

/* Zune's existing callback uses geometry already stored in the object.
 * Keep its ID and one-word message compatible with existing MCCs. */
#define MUIM_Zune_Layout \
    (MUIB_Area | 0x00000000)
#define MUIM_DrawParentBackground \
    (MUIB_Area | 0x00000001)
#define MUIM_DragQueryExtended  /* PRIV */ \
    (MUIB_Area | 0x00000002)    /* PRIV - returns a object or NULL */
#define MUIM_Timer              /* PRIV */ \
    (MUIB_Area | 0x00000003)    /* PRIV */
#define MUIM_UpdateInnerSizes   /* PRIV */ \
    (MUIB_Area | 0x00000004)    /* PRIV for now */
#define MUIM_FindAreaObject     /* PRIV */ \
    (MUIB_Area | 0x00000005)    /* PRIV */
#define MUIM_DrawBackgroundBuffered /* PRIV */ \
    (MUIB_Area | 0x00000006)    /* PRIV */
#define MUIM_CreateFrameClippingRegion \
    (MUIB_Area | 0x00000007)
#define MUIM_QueryFrameCharacteristics \
    (MUIB_Area | 0x00000008)

struct MUIP_Zune_Layout
{
    STACKED ULONG MethodID;
};

struct MUIP_DrawParentBackground
{
    STACKED ULONG MethodID;
    STACKED LONG left;
    STACKED LONG top;
    STACKED LONG width;
    STACKED LONG height;
    STACKED LONG xoffset;
    STACKED LONG yoffset;
    STACKED LONG flags;
};

struct MUIP_DragQueryExtended /* PRIV */
{                             /* PRIV */
    STACKED ULONG MethodID;   /* PRIV */
    STACKED Object *obj;      /* PRIV */
    STACKED LONG x;           /* PRIV */
    STACKED LONG y;           /* PRIV */
};                            /* PRIV */

struct MUIP_Timer             /* PRIV */
{                             /* PRIV */
    STACKED ULONG MethodID;   /* PRIV */
};                            /* PRIV */

struct MUIP_UpdateInnerSizes  /* PRIV */
{                             /* PRIV */
    STACKED ULONG MethodID;   /* PRIV */
};                            /* PRIV */

struct MUIP_FindAreaObject    /* PRIV */
{                             /* PRIV */
    STACKED ULONG MethodID;   /* PRIV */
    STACKED Object *obj;      /* PRIV */
};                            /* PRIV */

struct MUI_DragImage
{
    struct BitMap *bm;
    WORD width;                 /* exact width and height of bitmap */
    WORD height;
    WORD touchx;                /* position of pointer click relative to bitmap */
    WORD touchy;
    ULONG flags;
};

/* Message structure for querying frame clipping information */
struct MUIP_QueryFrameCharacteristics
{
    STACKED ULONG MethodID;
    STACKED struct MUI_FrameCharacteristics *characteristics; /* OUT: Frame information */
};

/* Message structure for creating frame clipping region */
struct MUIP_CreateFrameClippingRegion
{
    STACKED ULONG MethodID;
    STACKED LONG left;
    STACKED LONG top;
    STACKED LONG width;
    STACKED LONG height;
    STACKED struct Region *clipinfo; /* OUT: Frame clipping region */
};

// #define MUIF_DRAGIMAGE_HASMASK       (1<<0) /* Use provided mask for drawing */
                                               /* Not supported at the moment */
#define MUIF_DRAGIMAGE_SOURCEALPHA   (1<<1)     /* Use drag image source alpha
                                                 * information for transparent
                                                 * drawing */

/*** Attributes *************************************************************/
#define MUIA_Background \
    (MUIB_MUI | 0x0042545b)   /* MUI: V4  is. LONG              */
#define MUIA_BottomEdge \
    (MUIB_MUI | 0x0042e552)   /* MUI: V4  ..g LONG              */
#define MUIA_ContextMenu \
    (MUIB_MUI | 0x0042b704)   /* MUI: V11 isg Object *          */
#define MUIA_ContextMenuTrigger \
    (MUIB_MUI | 0x0042a2c1)   /* MUI: V11 ..g Object *          */
#define MUIA_ControlChar \
    (MUIB_MUI | 0x0042120b)   /* MUI: V4  isg char              */
#define MUIA_CustomBackfill \
    (MUIB_MUI | 0x00420a63)   /* undoc    isg BOOL              */
#define MUIA_CycleChain \
    (MUIB_MUI | 0x00421ce7)   /* MUI: V11 isg LONG              */
#define MUIA_Disabled \
    (MUIB_MUI | 0x00423661)   /* MUI: V4  isg BOOL              */
#define MUIA_DoubleBuffer \
    (MUIB_MUI | 0x0042a9c7)   /* MUI: V20 isg BOOL              */
#define MUIA_Draggable \
    (MUIB_MUI | 0x00420b6e)   /* MUI: V11 isg BOOL              */
#define MUIA_Dropable \
    (MUIB_MUI | 0x0042fbce)   /* MUI: V11 isg BOOL              */
#define MUIA_FillArea \
    (MUIB_MUI | 0x004294a3)   /* MUI: V4  is. BOOL              */
/* The object draws its own disabled look; MUI must not ghost it (TheBar's
 * buttons set it) */
#define MUIA_FrameDynamic \
    (MUIB_MUI | 0x004223c9)     /* MUI: V20 isg BOOL */
#define MUIA_FrameVisible \
    (MUIB_MUI | 0x00426498)     /* MUI: V20 isg BOOL */
#define MUIA_KnowsDisabled \
    (MUIB_MUI | 0x0042deef)   /* MUI: V20 isg BOOL              */
#define MUIA_FixHeight \
    (MUIB_MUI | 0x0042a92b)   /* MUI: V4  i.. LONG              */
#define MUIA_FixHeightTxt \
    (MUIB_MUI | 0x004276f2)   /* MUI: V4  i.. STRPTR            */
#define MUIA_FixWidth \
    (MUIB_MUI | 0x0042a3f1)   /* MUI: V4  i.. LONG              */
#define MUIA_FixWidthTxt \
    (MUIB_MUI | 0x0042d044)   /* MUI: V4  i.. STRPTR            */
#define MUIA_Font \
    (MUIB_MUI | 0x0042be50)   /* MUI: V4  i.g struct TextFont * */
#define MUIA_Frame \
    (MUIB_MUI | 0x0042ac64)   /* MUI: V4  i.. LONG              */
#define MUIA_FramePhantomHoriz \
    (MUIB_MUI | 0x0042ed76)   /* MUI: V4  i.. BOOL              */
#define MUIA_FrameTitle \
    (MUIB_MUI | 0x0042d1c7)   /* MUI: V4  i.. STRPTR            */
#define MUIA_Height \
    (MUIB_MUI | 0x00423237)   /* MUI: V4  ..g LONG              */
#define MUIA_HorizDisappear \
    (MUIB_MUI | 0x00429615)   /* MUI: V11 isg LONG              */
#define MUIA_HorizWeight \
    (MUIB_MUI | 0x00426db9)   /* MUI: V4  isg WORD              */
#define MUIA_InnerBottom \
    (MUIB_MUI | 0x0042f2c0)   /* MUI: V4  i.g LONG              */
#define MUIA_InnerLeft \
    (MUIB_MUI | 0x004228f8)   /* MUI: V4  i.g LONG              */
#define MUIA_InnerRight \
    (MUIB_MUI | 0x004297ff)   /* MUI: V4  i.g LONG              */
#define MUIA_InnerTop \
    (MUIB_MUI | 0x00421eb6)   /* MUI: V4  i.g LONG              */
#define MUIA_InputMode \
    (MUIB_MUI | 0x0042fb04)   /* MUI: V4  i.. LONG              */
#define MUIA_LeftEdge \
    (MUIB_MUI | 0x0042bec6)   /* MUI: V4  ..g LONG              */
#define MUIA_MaxHeight \
    (MUIB_MUI | 0x004293e4)   /* MUI: V11 i.. LONG              */
#define MUIA_MaxWidth \
    (MUIB_MUI | 0x0042f112)   /* MUI: V11 i.. LONG              */
#define MUIA_Pressed \
    (MUIB_MUI | 0x00423535)   /* MUI: V4  ..g BOOL              */
#define MUIA_RightEdge \
    (MUIB_MUI | 0x0042ba82)   /* MUI: V4  ..g LONG              */
#define MUIA_Selected \
    (MUIB_MUI | 0x0042654b)   /* MUI: V4  isg BOOL              */
#define MUIA_ShortHelp \
    (MUIB_MUI | 0x00428fe3)   /* MUI: V11 isg STRPTR            */
#define MUIA_ShowMe \
    (MUIB_MUI | 0x00429ba8)   /* MUI: V4  isg BOOL              */
#define MUIA_ShowSelState \
    (MUIB_MUI | 0x0042caac)   /* MUI: V4  i.. BOOL              */
#define MUIA_Timer \
    (MUIB_MUI | 0x00426435)   /* MUI: V4  ..g LONG              */
#define MUIA_TopEdge \
    (MUIB_MUI | 0x0042509b)   /* MUI: V4  ..g LONG              */
#define MUIA_VertDisappear \
    (MUIB_MUI | 0x0042d12f)   /* MUI: V11 isg LONG              */
#define MUIA_VertWeight \
    (MUIB_MUI | 0x004298d0)   /* MUI: V4  isg WORD              */
#define MUIA_Weight \
    (MUIB_MUI | 0x00421d1f)   /* MUI: V4  i.. WORD              */
#define MUIA_Width \
    (MUIB_MUI | 0x0042b59c)   /* MUI: V4  ..g LONG              */
#define MUIA_Window \
    (MUIB_MUI | 0x00421591)   /* MUI: V4  ..g struct Window *   */
#define MUIA_WindowObject \
    (MUIB_MUI | 0x0042669e)   /* MUI: V4  ..g Object *          */

#define MUIA_NestedDisabled \
    (MUIB_Area | 0x00000000)        /* Zune 20030530  isg BOOL        */

#ifdef MUI_OBSOLETE
#define MUIA_ExportID (MUIB_MUI | 0x0042d76e)     /* V4  isg ULONG */
#endif /* MUI_OBSOLETE */

struct MUI_ImageSpec_intern;

/* The nodes few objects use: MUI_RequestIDCMP's (old-style classes) and
 * the timer a pressed button repeats with; made when first needed */
struct MUI_AreaLiveX
{
    struct MUI_EventHandlerNode hiehn;  /* to simulate MUIM_HandleInput */
    struct MUI_InputHandlerNode Timer;  /* MUIA_Timer */
    struct ZMenu *ContextZMenu;         /* the open context menu */
};

/* Per-object state of an object that reacts to input, made at its first
 * setup (76 bytes with AllocVec's) */
struct MUI_AreaLive
{
    struct MUI_EventHandlerNode ehn;
    struct MUI_EventHandlerNode ccn;    /* gross hack for control char */
    struct MUI_AreaLiveX *x;            /* NULL until needed */
    struct MUI_ImageSpec_intern *SelBack;   /* selected state background */
    struct MUI_ImageSpec_intern *HoverBack; /* under the pointer, or NULL */
    ULONG Timeval;              /* MUIA_Timer, just to trigger notifications */
    WORD ClickX;                /* x position of the initial SELECTDOWN click */
    WORD ClickY;                /* y position of the initial SELECTDOWN click */
};
/* The open context menu of a live block, or NULL */
#define AREA_CONTEXTZMENU(live) ((live)->x ? (live)->x->ContextZMenu : NULL)

/* Attributes few objects set, made when one is: MUIA_FixWidthTxt,
 * MUIA_FixHeightTxt, MUIA_ContextMenu, MUIA_PointerType */
struct MUI_AreaRare
{
    CONST_STRPTR HardWidthTxt;
    CONST_STRPTR HardHeightTxt;
    Object *ContextMenu;        /* menu strip */
    IPTR PointerType;           /* built-in type or borrowed pointerclass */
    WORD MaxHeight;             /* MUIA_MaxHeight, with MADF_MAXHEIGHT */
    WORD MaxWidth;              /* MUIA_MaxWidth, with MADF_MAXWIDTH */
};
#define AREA_SELBACK(d) ((d)->mad_Live ? (d)->mad_Live->SelBack : NULL)
#define AREA_HOVERBACK(d) ((d)->mad_Live ? (d)->mad_Live->HoverBack : NULL)
/* PRIV: the background for an unselected object: the hover background while
 * PRIV: the pointer is over it, else bg. A list with row hover keeps its own
 * PRIV: background (only its row changes). Every background path (area.c,
 * PRIV: arearound.c) uses this, so none skips the hover state. */
#define AREA_HOVER(d, bg) /* PRIV */ \
    (((d)->mad_Flags2 & (MADF2_HOVERED | MADF2_HOVER | MADF2_HOVERROWS)) \
        == (MADF2_HOVERED | MADF2_HOVER) && (bg) == (d)->mad_Background \
        ? AREA_HOVERBACK(d) : (bg))
#define AREA_CONTEXTMENU(d) ((d)->mad_Rare ? (d)->mad_Rare->ContextMenu : NULL)
#define AREA_POINTERTYPE(d) \
    ((d)->mad_Rare ? (d)->mad_Rare->PointerType : MUIV_PointerType_Parent)
#define AREA_HARDWIDTHTXT(d) ((d)->mad_Rare ? (d)->mad_Rare->HardWidthTxt : NULL)
#define AREA_HARDHEIGHTTXT(d) ((d)->mad_Rare ? (d)->mad_Rare->HardHeightTxt : NULL)
#define AREA_MAXWIDTH(d) ((d)->mad_Rare ? (d)->mad_Rare->MaxWidth : 0)
#define AREA_MAXHEIGHT(d) ((d)->mad_Rare ? (d)->mad_Rare->MaxHeight : 0)
/* The object's rare block, made on first use; NULL without memory. */
struct MUI_AreaData;
struct MUI_AreaRare *zune_area_rare(struct MUI_AreaData *data);
/* The object's live block, made on first use; NULL without memory. */
struct MUI_AreaLive *zune_area_live(Object *obj, struct IClass *cl);
/* Its rarely used nodes, made on first use; NULL without memory. */
struct MUI_AreaLiveX *zune_area_livex(Object *obj, struct MUI_AreaLive *live);

struct MUI_AreaData
{
    struct MUI_RenderInfo *mad_RenderInfo;      /* RenderInfo for this object */
    struct MUI_ImageSpec_intern *mad_Background;        /* bg setting - *private* ! */
    struct TextFont *mad_Font;  /* Font which is used to draw */
    struct MUI_MinMax mad_MinMax;       /* min/max/default dimensions */
    struct IBox mad_Box;        /* coordinates and dim of this object after layout */
    BYTE mad_addleft;           /* left offset (frame & innerspacing) */
    BYTE mad_addtop;            /* top offset (frame & innerspacing) */
    BYTE mad_subwidth;          /* additional width (frame & innerspacing) */
    BYTE mad_subheight;         /* additional height (frame & innerspacing) */
    ULONG mad_Flags;            /* some flags; see below */
// 40 bytes up to here

    /* The private data up to offset 80 follows MUI's layout, because
     * applications read it through MUI's private macros (Voyager's
     * _vtop and _shorthelp). Offsets are within the area data. */
    /* START PRIV */
    UWORD mad_HorizWeight;      /* 40: weight values for layout. default 100 */
    UWORD mad_VertWeight;       /* 42 */
    WORD mad_HorizDisappear;    /* 44 */
    WORD mad_VertDisappear;     /* 46 */
    ULONG mad_IDCMP;            /* 48: IDCMP flags this listens to (for HandleInput) */
    CONST_STRPTR mad_BackgroundSpec;    /* 52 */
    IPTR mad_FontPreset;        /* 56: MUIV_Font_xxx or pointer to struct TextFont */
    CONST_STRPTR mad_ShortHelp; /* 60: bubble help */
    LONG mad_FixWidth;          /* 64: MUIA_FixWidth as MUI keeps it */
    LONG mad_FixHeight;         /* 68: MUIA_FixHeight as MUI keeps it */
    LONG mad_VirtualTop;        /* 72: _top() as a LONG, kept up to date */
    ULONG mad_Flags2;           /* 76 */
// 80: MUI keeps its own (not yet understood) data at 80-87, with a 0x80
// byte at 83; Zune's fields here are placed so that the measured ones match.
    CONST_STRPTR mad_FrameTitle;        /* 80: for groups. Req. mad_Frame > 0 */
    /* The event and timer nodes, click position and context menu state
     * are in mad_Live, made at the first MUIM_Setup (or MUI_RequestIDCMP)
     * and kept until OM_DISPOSE: objects in windows that never open do
     * not carry them. Never free them at Cleanup: a window can close
     * inside a notification of its own button, which is then still in
     * its input code. */
    struct MUI_AreaLive *mad_Live;      /* 84 */
    BYTE mad_InnerLeft;         /* 88: where MUI 3.8 keeps them (measured) */
    BYTE mad_InnerTop;          /* 89 */
    BYTE mad_InnerRight;        /* 90 */
    BYTE mad_InnerBottom;       /* 91 */
    IPTR mad_Frame;             /* 92 */
    TEXT mad_ControlChar;       /* 96: key shortcut, as MUI 3.8 (measured) */
    BYTE mad_TitleHeightAdd;    /* 97: frame title height = mad_TitleBelow + mad_TitleBaseline */
    BYTE mad_TitleHeightBelow;  /* 98: height below frame */
    BYTE mad_TitleHeightAbove;  /* 99: height above frame */
    /* MUIA_FixWidth/FixHeight are mad_FixWidth/mad_FixHeight above (with
     * MADF_FIXWIDTH/MADF_FIXHEIGHT), MUIA_MaxWidth/MaxHeight in mad_Rare.
     * The selected background and MUIA_Timer are in mad_Live, the rarely
     * set attributes in mad_Rare (NULL until one is set): 108 bytes per
     * object instead of 136, as MUI 3.8's Area data */
    struct MUI_AreaRare *mad_Rare;      /* 100 */
    BYTE mad_ehnPriority;       /* 104: priority for mad_Live->ehn */
    BYTE mad_InputMode;         /* 105: how to react to events */
    /* MUIA_Disabled in the top bit (AREA_DISABLED_SELF), the
     * MUIA_NestedDisabled count in the others */
    UWORD mad_DisableCount;     /* 106 */
    /* END PRIV */
// only 148 bytes for the struct in MUI !
};

#ifdef __GNUC__
_Static_assert(offsetof(struct MUI_AreaData, mad_InnerLeft) == 88, "InnerLeft");
_Static_assert(offsetof(struct MUI_AreaData, mad_InnerBottom) == 91, "InnerBottom");
_Static_assert(offsetof(struct MUI_AreaData, mad_ControlChar) == 96, "ControlChar");
_Static_assert(sizeof(struct MUI_AreaData) == 108, "Area data size");
#endif

/* Flags during MUIM_Draw */
/* Internal flags stored in mad_Flags2; the public prefix stays fixed. */
#define MADF2_CUSTOMBACKFILL   (1UL << 0)
#define MADF2_BACKFILL_ACTIVE  (1UL << 1)
#define MADF2_ISGROUP          (1UL << 2)
#define MADF2_ISTITLE          (1UL << 3)
#define MADF2_BGCHECKED        (1UL << 4) /* PRIV: MADF2_BUILTINBG is valid */
#define MADF2_BUILTINBG        (1UL << 5) /* PRIV: all classes down to Area built-in */
#define MADF2_KNOWSDISABLED    (1UL << 6) /* MUIA_KnowsDisabled: do not ghost */
#define MADF2_FRAMEHIDDEN      (1UL << 7) /* MUIA_FrameVisible FALSE (MUI 4/5) */
#define MADF2_FRAMEDYNAMIC     (1UL << 8) /* MUIA_FrameDynamic (MUI 4/5): kept only */
#define MADF2_PLAINGROUP       (1UL << 9) /* PRIV: of the Group class itself, not virtual */
#define MADF2_HOVER            (1UL << 10) /* PRIV: has a hover background */
#define MADF2_HOVERROWS        (1UL << 11) /* PRIV: a List with row hover */
#define MADF2_HOVERED          (1UL << 12) /* PRIV: the window's mouse object */
/* mad_DisableCount's MUIA_Disabled bit (the field is a UWORD: (1 << 31)
 * fell off it, so no object was ever disabled by MUIA_Disabled) */
#define AREA_DISABLED_SELF     0x8000

#define MADF_DRAWOBJECT        (1<< 0)  /* draw object completely */
#define MADF_DRAWUPDATE        (1<< 1)  /* update object */

#define MADF_DRAWALL           (1<< 31)


/* mad_Flags, private one */
#define MADF_DRAW_XXX          (1<< 2)  /* PRIV - mui verified, what use ? */
#define MADF_DRAGGABLE         (1<< 3)  /* PRIV - mui verified */
#define MADF_MAXHEIGHT         (1<< 4)  /* PRIV - share bit 6 in mui */
#define MADF_CYCLECHAIN        (1<< 5)  /* PRIV - mui verified */
#define MADF_MAXWIDTH          (1<< 6)  /* PRIV - share bit 6 in mui */
#define MADF_DRAGGING          (1<< 7)  /* PRIV - zune-specific ? */
#define MADF_OWNBG               (1<< 8)  /* PRIV - zune-specific ? */
#define MADF_SHOWME            (1<< 9)  /* PRIV - mui verified */
#define MADF_BORDERGADGET      (1<< 10) /* PRIV - is a border gadget; zune-specific ? */
#define MADF_DRAWFRAME         (1<< 11) /* PRIV - nearly mui verified */
#define MADF_DRAW_XXX_2        (1<< 12) /* PRIV - mui verified, what use ? */
#define MADF_DROPABLE          (1<< 13) /* PRIV - mui verified */
#define MADF_CANDRAW           (1<< 14) /* PRIV - roughly mui equivalent */
#define MADF_DISABLED          (1<< 15) /* PRIV - mui verified */
#define MADF_SHOWSELSTATE      (1<< 16) /* PRIV - mui verified */
#define MADF_PRESSED           (1<< 17) /* PRIV - nearly mui verified */
#define MADF_SELECTED          (1<< 18) /* PRIV - mui verified */
#define MADF_FIXHEIGHT         (1<< 19) /* PRIV - zune-specific */
#define MADF_FILLAREA          (1<< 20) /* PRIV - mui verified */
#define MADF_DISAPPEARED       (1<< 21) /* PRIV - zune-specific, disappeared */
#define MADF_FIXWIDTH          (1<< 22) /* PRIV - zune-specific */
#define MADF_FIXHEIGHTTXT      (1<< 22) /* PRIV - mui verified (unused in zune) */
#define MADF_INNERLEFT         (1<< 23) /* PRIV - mui verified */
#define MADF_INNERTOP          (1<< 24) /* PRIV - mui verified */
#define MADF_INNERRIGHT        (1<< 25) /* PRIV - mui verified */
#define MADF_INNERBOTTOM       (1<< 26) /* PRIV - mui verified */
#define MADF_FRAMEPHANTOM      (1<< 27) /* PRIV - mui verified */
#define MADF_SETUP             (1<< 28) /* PRIV - zune-specific */

#define MADF_INVIRTUALGROUP        (1<<29) /* PRIV UNDOC: The object is inside a virtual group */
#define MADF_ISVIRTUALGROUP        (1<<30) /* PRIV UNDOC: The object is a virtual group */

#define MADF_DRAWFLAGS (MADF_DRAWOBJECT | MADF_DRAWUPDATE | MADF_DRAW_XXX \
    | MADF_DRAWFRAME | MADF_DRAW_XXX_2 | MADF_DRAWALL)


// offset 94 (byte) (frame << 1) (lsb is SETUP_DONE flag)
/* Unsigned long like the MUII_ values: a frame passed as an int in a
   varargs tag list gets garbage in its upper half on 64-bit targets. */
#define MUIV_Frame_None        0UL
#define MUIV_Frame_Button      1UL
#define MUIV_Frame_ImageButton 2UL
#define MUIV_Frame_Text        3UL
#define MUIV_Frame_String      4UL
#define MUIV_Frame_ReadList    5UL
#define MUIV_Frame_InputList   6UL
#define MUIV_Frame_Prop        7UL
#define MUIV_Frame_Gauge       8UL
#define MUIV_Frame_Group       9UL
#define MUIV_Frame_PopUp       10UL
#define MUIV_Frame_Virtual     11UL
#define MUIV_Frame_Slider      12UL
#define MUIV_Frame_Knob        13UL
#define MUIV_Frame_Drag        14UL
/* Values reserved for existing MUI4/MUI5 types*/
#define MUIV_Frame_Menu        20UL /* private: MUI 4 menu picture frame */
#define MUIV_Frame_Register    21UL
#define MUIV_Frame_RegisterTab 22UL /* private: MUI 4 register tab */
#define MUIV_Frame_ListCursor  23UL /* private: MUI 4 list cursor */
/* Values reserved for existing MUI4/MUI5 types*/
#define MUIV_Frame_Count       24UL

// offset 95
enum
{
    MUIV_InputMode_None = 0,    // 0x00
    MUIV_InputMode_RelVerify,   // 0x40 (1<<6)
    MUIV_InputMode_Immediate,   // 0x80 (1<<7)
    MUIV_InputMode_Toggle,      // 0xc0 (1<<7 | 1<<6)
};



enum
{
    MUIV_DragQuery_Refuse = 0,
    MUIV_DragQuery_Accept,
};

enum
{
    MUIV_DragReport_Abort = 0,
    MUIV_DragReport_Continue,
    MUIV_DragReport_Lock,
    MUIV_DragReport_Refresh,
};

#define MUIV_CreateBubble_DontHidePointer (1<<0)

/* A private functions and macros */
void __area_finish_minmax(Object *obj, struct MUI_MinMax *MinMaxInfo); /* PRIV */

/*#define DRAW_BG_RECURSIVE (1<<1)*/
#define _vweight(obj)                                              /* PRIV */ \
    (muiAreaData(obj)->mad_VertWeight)    /* accesses private members PRIV */
#define _hweight(obj)                                              /* PRIV */ \
    (muiAreaData(obj)->mad_HorizWeight)   /* accesses private members PRIV */


/**************************************************************************
  Frame clipping
 **************************************************************************/

extern const struct __MUIBuiltinClass _MUI_Area_desc;   /* PRIV */

IPTR zune_draw_background(Object *obj, LONG left, LONG top, LONG width, LONG height, LONG xoffset, LONG yoffset, ULONG flags); /* PRIV: MUIM_DrawBackground without the dispatch when no class could intercept it */
BOOL zune_window_background_is_pen(Object *win, LONG muipen); /* PRIV */
BOOL zune_window_background_is_position_free(Object *win); /* PRIV */
BOOL zune_window_background_fill_pen(Object *win, LONG *pen); /* PRIV */
BOOL zune_background_fill_pen(Object *obj, LONG *pen); /* PRIV: classes/area.c */
BOOL zune_background_is_position_free(Object *obj); /* PRIV: classes/area.c */
IPTR zune_window_draw_background(Object *win, LONG left, LONG top, LONG width, LONG height, LONG xoffset, LONG yoffset, ULONG flags); /* PRIV: MUIM_Window_DrawBackground likewise */

#endif /* _MUI_CLASSES_AREA_H */
