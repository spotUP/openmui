/*
    Copyright  2002, The AROS Development Team. 
    All rights reserved.
    
*/

#ifndef _MUI_DATATYPESCACHE_H
#define _MUI_DATATYPESCACHE_H

/* struct dt_node; */

/*void dt_init(void);*/
/*void dt_cleanup(void);*/

#include <stddef.h>

struct NewImage
{
    UWORD w;
    UWORD h;
    ULONG *data;
    Object *o;
    struct BitMap *bitmap;
    APTR mask;
    struct png_pic *png;    /* a PNG's planar copy: bitmap and mask are its */
};

#define MODE_DEFAULT    0
#define MODE_PROP       1

struct dt_frame_image
{
    Object *o;
    struct NewImage *img_up;
    struct NewImage *img_down;
    short tile_left;
    short tile_top;
    short tile_right;
    short tile_bottom;
    short inner_left;
    short inner_top;
    short inner_right;
    short inner_bottom;
    BOOL noalpha;
    short border_radius;    /* Corner radius for rounded frames */
    short frame_width;      /* Border width for clipping calculations */
    UBYTE corners_bg;       /* FRAME_CORNER_* already MPEN_BACKGROUND */
};

/* A custom frame as the picture module loads it (load_custom_frame): its
 * image and the two frame table entries, up and down, frame.c hands out
 * for it (ZuneFrameGfx in frame.h; ul is the state). The entries' draw
 * function tiles the image (frame_tile.c); the inner spacing is the
 * frame.config's. */
#include "frame.h"
struct dt_custom_frame
{
    struct dt_frame_image fi;
    struct ZuneFrameGfx gfx[2];
    /* a MUI 4 picture frame's inside (its third square), per row of the
     * square: where the inside begins from the left and from the right
     * (0xff: none on that row); NULL for others. The frames module clips
     * the background to it (arearound.c). */
    UBYTE *inside;
    UWORD inside_size;
};
/* The custom frame whose table entry zf is */
#define DT_CUSTOM_FRAME(zf) ((struct dt_custom_frame *)((UBYTE *)((zf) \
    - (zf)->ul) - offsetof(struct dt_custom_frame, gfx)))
void dt_custom_frame_init(struct dt_custom_frame *cf);

/* Bevel corner pixels the caller has just painted with MPEN_BACKGROUND
 * (classes/area.c); the frame then need not paint them itself */
#define FRAME_CORNER_TR 1
#define FRAME_CORNER_BL 2

struct dt_node
{
    struct MinNode node;
    char *filename;
    Object *o;
    int width, height;
    struct Screen *scr;
    int count;
    struct BackFillInfo *bfi;
    UBYTE mask;
    UWORD mode;
    UBYTE brush;          /* loaded with pens */
    ULONG namesum;        /* dt_name_sum(filename): looked at before Stricmp */
    ULONG specsum;        /* of the spec's name that led here (dt_load_brush) */
    UBYTE specloads;      /* ... at this count of settings loads */
    struct ilbm_pic *ilbm; /* set for a brush OpenMUI read itself (o is NULL) */
    struct png_pic *png;  /* set when OpenMUI decoded a PNG itself (o is NULL) */
    struct NewImage *img_verticalcontainer;
    struct NewImage *img_verticalknob;
    struct NewImage *img_horizontalcontainer;
    struct NewImage *img_horizontalknob;
    struct NewImage *img_up;
    struct NewImage *img_down;
    struct NewImage *img_left;
    struct NewImage *img_right;

    int ContainerTop_o, ContainerTop_s;
    int ContainerVertTile_o, ContainerVertTile_s;
    int ContainerBottom_o, ContainerBottom_s;
    int KnobTop_o, KnobTop_s;
    int KnobTileTop_o, KnobTileTop_s;
    int KnobVertGripper_o, KnobVertGripper_s;
    int KnobTileBottom_o, KnobTileBottom_s;
    int KnobBottom_o, KnobBottom_s;
    int ContainerLeft_o, ContainerLeft_s;
    int ContainerHorTile_o, ContainerHorTile_s;
    int ContainerRight_o, ContainerRight_s;
    int KnobLeft_o, KnobLeft_s;
    int KnobTileLeft_o, KnobTileLeft_s;
    int KnobHorGripper_o, KnobHorGripper_s;
    int KnobTileRight_o, KnobTileRight_s;
    int KnobRight_o, KnobRight_s;

};

void DisposeImageContainer(struct NewImage *ni);
/* Copy sw x sh pixels at sx, sy of src's ARGB data to dx, dy of dest's
 * (frame_tile.c) */
void DrawPartToImage(struct NewImage *src, struct NewImage *dest, UWORD sx,
    UWORD sy, UWORD sw, UWORD sh, UWORD dx, UWORD dy);
struct NewImage *NewImageContainer(UWORD w, UWORD h);

/* a picture in its own colours */
struct dt_node *dt_load_picture(CONST_STRPTR filename, struct Screen *scr);
void dt_dispose_picture(struct dt_node *node);
void dt_free_kept(void);
/* a brush picture, whose colour numbers mean pens (mri_Pens; ilbmdecode.c),
 * by its spec's name: the name as it is, or for a name without a device
 * in the images drawers */
struct dt_node *dt_load_brush(CONST_STRPTR name, struct Screen *scr,
    const UWORD *pens);
struct MUI_ImageSpec_intern;
/* make the planar copies of a PNG brush for the background of obj, which
 * shows it; only when PngLoaded (muimaster_intern.h) is set */
void dt_show_png(Object *obj, struct MUI_ImageSpec_intern *img);

int dt_width(struct dt_node *node);
int dt_height(struct dt_node *node);
void dt_put_on_rastport(struct dt_node *node, struct RastPort *rp, int x,
    int y);
void dt_put_mim_on_rastport(struct dt_node *node, struct RastPort *rp,
    int x, int y, int state);

void dt_put_on_rastport_tiled(struct dt_node *node, struct RastPort *rp,
    int x1, int y1, int x2, int y2, int xoffset, int yoffset);
void dt_put_on_rastport_quicktiled(struct RastPort *rp,
    struct dt_node *node, UWORD x, UWORD y, UWORD w, UWORD h);
struct dt_frame_image *load_custom_frame(CONST_STRPTR filename,
    struct Screen *scr);
void dispose_custom_frame(struct dt_frame_image *fi);
/* Draw a custom frame's picture ni into rp (frame_tile.c) */
void dt_do_frame_rects(struct RastPort *rp, struct dt_frame_image *fi,
    struct NewImage *ni, int gl, int gt, int gw, int gh, int left, int top,
    int width, int height);

#ifndef __AROS__
/* BltMaskBitMapRastPort() that also works with an interleaved source
 * bitmap (the screen-friend bitmaps of OS 3.x), where the OS call takes
 * the single-plane mask for every plane wrongly */
VOID MyBltMaskBitMapRastPort(struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
    struct RastPort *destRP, LONG xDest, LONG yDest, LONG xSize, LONG ySize,
    ULONG minterm, APTR bltMask);
#define ZuneBltMaskBitMapRastPort MyBltMaskBitMapRastPort
#else
#define ZuneBltMaskBitMapRastPort BltMaskBitMapRastPort
#endif

#if AROS_BIG_ENDIAN
#define GET_A(rgb) ((rgb >> 24) & 0xff)
#define GET_R(rgb) ((rgb >> 16) & 0xff)
#define GET_G(rgb) ((rgb >> 8) & 0xff)
#define GET_B(rgb) (rgb & 0xff)
#define SET_ARGB(a, r, g, b) a << 24 | r << 16 | g << 8 | b
#else
#define GET_A(rgb) (rgb & 0xff)
#define GET_R(rgb) ((rgb >> 8) & 0xff)
#define GET_G(rgb) ((rgb >> 16) & 0xff)
#define GET_B(rgb) ((rgb >> 24) & 0xff)
#define SET_ARGB(a, r, g, b) b << 24 | g << 16 | r << 8 | a
#endif

#endif
