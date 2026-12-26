#ifndef _ZUNE_ILBMDECODE_H
#define _ZUNE_ILBMDECODE_H

/* A MUI brush OpenMUI read itself (ilbmdecode.c, in the picture module);
 * datatypescache.c draws it from these fields. */

struct ilbm_pic
{
    struct BitMap *bm;      /* in the screen's format */
    PLANEPTR mask;          /* NULL: no transparent pixels */
    UWORD w, h;
    UWORD pens[MPEN_COUNT]; /* the window's pens it was made for */
    /* to keep it after its last window (datatypescache.c): its file's date
     * and size (size 0: unknown, not kept), the settings load count when
     * the file was last compared, and the bitmap's depth (0: not a plain
     * planar bitmap, not kept) */
    LONG stamp[4];
    UBYTE loads, depth;
};

#endif /* _ZUNE_ILBMDECODE_H */
