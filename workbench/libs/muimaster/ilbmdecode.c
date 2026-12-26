/* MUI brushes ("3:" and "4:" image specs): IFF ILBM files whose colour
 * numbers mean MUI's pens. The file's own palette is not used, so arrows
 * and check marks follow the user's pens. Measured with test pictures on
 * MUI 3.8 and MUI 5 (tests/lean/brushpix.c), which agree but for 9 (half
 * shadow in MUI 5) and 10 (half shine), used by two of MUI 5's 234
 * brushes; MUI 3.8's are taken. Colour 0 is transparent, whatever the
 * file says about its mask.
 *
 * Datatypes, which loaded these before, drew the palette's colours, on a
 * screen short of pens as a checkerboard of two, without transparency on
 * OS 3.1, and took tens of milliseconds for each picture of 300 bytes, at
 * every window opening.
 *
 * A file with a colour above 15 or anything unusual is not read here
 * (NULL) and datatypes loads it as before. Included by datatypescache.c. */

#include <cybergraphx/cybergraphics.h>
#include "ilbmdecode.h"

#define ILBM_BYTES  32768UL     /* longest FORM */
#define ILBM_PIXELS 65535UL
#define ILBM_ID(a, b, c, d) \
    ((ULONG)(a) << 24 | (ULONG)(b) << 16 | (ULONG)(c) << 8 | (ULONG)(d))

static void ilbm_free(struct ilbm_pic *pic)
{
    if (pic->bm)
    {
        WaitBlit();
        FreeBitMap(pic->bm);
    }
    FreeVec(pic->mask);
    FreeVec(pic);
}

/* The file's date and size from its lock or handle; FALSE: unknown.
 * Out of line: the FileInfoBlock is not on the caller's stack. */
static __attribute__((noinline)) BOOL ilbm_stamp(BPTR lock, BPTR file,
    LONG *stamp)
{
    struct FileInfoBlock *fib;
    BOOL ok = FALSE;

    if ((fib = AllocVec(sizeof(*fib), MEMF_ANY)))
    {
        if ((ok = file ? ExamineFH(file, fib) : Examine(lock, fib)))
        {
            stamp[0] = fib->fib_Date.ds_Days;
            stamp[1] = fib->fib_Date.ds_Minute;
            stamp[2] = fib->fib_Date.ds_Tick;
            stamp[3] = fib->fib_Size;
        }
        FreeVec(fib);
    }
    return ok;
}

/* The file, to be freed with FreeVec, *len bytes follow its FORM's ILBM
 * (12 bytes in); NULL when the file is not a whole ILBM. stamp: its date
 * and size, the size 0 when the handler does not tell. */
static UBYTE *ilbm_read(CONST_STRPTR name, LONG *len, LONG *stamp,
    BOOL *nofile)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    UBYTE *buf = NULL;
    ULONG head[3];
    LONG size, got = 0;
    APTR win;
    BPTR file;

    stamp[3] = 0;
    if (me->pr_Task.tc_Node.ln_Type != NT_PROCESS)
        return NULL;
    /* no requester for a missing volume */
    win = me->pr_WindowPtr;
    me->pr_WindowPtr = (APTR)-1;
    if ((file = Open(name, MODE_OLDFILE)))
    {
        /* with its size known the file is one Read, else two */
        if (ilbm_stamp(0, file, stamp))
            size = stamp[3];
        else
        {
            stamp[3] = 0;
            got = Read(file, head, sizeof(head));
            size = got == sizeof(head) ? head[1] + 8 : 0;
        }
        if (size > (LONG)sizeof(head) && size <= (LONG)ILBM_BYTES + 8
            && (buf = AllocVec(size, MEMF_ANY)))
        {
            const ULONG *h = (const ULONG *)buf;

            if (got)
                CopyMem(head, buf, got);
            if (Read(file, buf + got, size - got) != size - got
                || h[0] != ILBM_ID('F','O','R','M')
                || h[2] != ILBM_ID('I','L','B','M')
                || h[1] <= 4 || h[1] > ILBM_BYTES
                || h[1] + 8 > (ULONG)size)
            {
                FreeVec(buf);
                buf = NULL;
            }
            else
                *len = h[1] - 4;
        }
        Close(file);
    }
    else
    {
        LONG err = IoErr();

        *nofile = err == ERROR_OBJECT_NOT_FOUND
            || err == ERROR_DIR_NOT_FOUND
            || err == ERROR_DEVICE_NOT_MOUNTED;
    }
    me->pr_WindowPtr = win;
    return buf;
}

/* Is the kept picture still its file (looked at once after every
 * settings load: a program's start), and its bitmap what scr takes?
 * The pens were compared by the caller. */
static __attribute__((noinline)) BOOL ilbm_kept_valid(struct ilbm_pic *pic,
    CONST_STRPTR name, struct Screen *scr)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    LONG stamp[4];
    BOOL ok = FALSE;
    APTR win;
    BPTR lock;

    if (GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) != pic->depth)
        return FALSE;
    if (pic->loads == MUIMB(MUIMasterBase)->CfgLoads)
        return TRUE;
    if (me->pr_Task.tc_Node.ln_Type != NT_PROCESS)
        return FALSE;
    win = me->pr_WindowPtr;
    me->pr_WindowPtr = (APTR)-1;
    if ((lock = Lock(name, SHARED_LOCK)))
    {
        ok = ilbm_stamp(lock, 0, stamp) && stamp[0] == pic->stamp[0]
            && stamp[1] == pic->stamp[1] && stamp[2] == pic->stamp[2]
            && stamp[3] == pic->stamp[3];
        UnLock(lock);
    }
    me->pr_WindowPtr = win;
    pic->loads = MUIMB(MUIMasterBase)->CfgLoads;
    return ok;
}

/* the BODY as one byte per pixel in chunky (cleared, a row is the plane
 * row's 8 * rb pixels long) and all its planes together in mask (cleared,
 * rb bytes a row); row: room for a plane's row. FALSE when it is too
 * short, a packed run crosses the end of a row or a colour is above 15. */
static BOOL ilbm_body(const UBYTE *s, const UBYTE *end,
    const struct BitMapHeader *bmhd, LONG rb, UBYTE *chunky, UBYTE *mask,
    UBYTE *row)
{
    LONG n, i, c;
    UBYTE p, b, bit, *d;
    UWORD y;

    for (y = 0; y < bmhd->bmh_Height; y++, chunky += 8 * rb, mask += rb)
        for (p = 0, bit = 1; p < bmhd->bmh_Depth; p++, bit <<= 1)
        {
            const UBYTE *r = row;

            if (!bmhd->bmh_Compression)
            {
                if (end - s < rb)
                    return FALSE;
                r = s;
                s += rb;
            }
            else
                for (n = 0; n < rb; n += i)
                {
                    if (s >= end)
                        return FALSE;
                    c = (BYTE)*s++;
                    if (c == -128)
                    {
                        i = 0;
                        continue;
                    }
                    i = c < 0 ? 1 - c : c + 1;
                    if (i > rb - n || end - s < (c < 0 ? 1 : i))
                        return FALSE;
                    if (c < 0)
                        memset(row + n, *s++, i);
                    else
                    {
                        memcpy(row + n, s, i);
                        s += i;
                    }
                }
            for (i = 0; i < rb; i++)
            {
                b = r[i];
                /* past the picture's right edge the file may have anything */
                if ((n = 8 * i + 8 - bmhd->bmh_Width) > 0)
                    b = n < 8 ? b >> n << n : 0;
                if (!b)
                    continue;
                if (p > 3)
                    return FALSE;
                mask[i] |= b;
                for (d = chunky + 8 * i; b; b <<= 1, d++)
                    if (b & 0x80)
                        *d |= bit;
            }
        }
    return TRUE;
}

/* the colour numbers c, rb * 8 a row, into the planes of an Amiga bitmap;
 * WriteChunkyPixels takes 9 ms for 16 x 16 pixels on an A1200, this under 2 */
static void ilbm_planes(struct BitMap *bm, const UBYTE *c, const UBYTE *pen,
    ULONG rb, UWORD h)
{
    /* a pen's bits, one a byte: planes 3 to 0 and 7 to 4 */
    ULONG lo[16], hi[16], a, b, i, line = 0, x;
    UBYTE p;

    for (i = 0; i < 16; i++)
        for (lo[i] = hi[i] = 0, p = 0; p < 4; p++)
        {
            lo[i] |= (ULONG)(pen[i] >> p & 1) << 8 * p;
            hi[i] |= (ULONG)(pen[i] >> (p + 4) & 1) << 8 * p;
        }
    for (; h; h--, line += bm->BytesPerRow)
        for (x = line; x < line + rb; x++)
        {
            for (a = b = 0, i = 8; i; i--, c++)
            {
                a = a + a + lo[*c];
                b = b + b + hi[*c];
            }
            for (p = 0; p < bm->Depth && p < 4; p++, a >>= 8)
                bm->Planes[p][x] = a;
            for (; p < bm->Depth; p++, b >>= 8)
                bm->Planes[p][x] = b;
        }
}

/* the picture's bitmap for the screen from its colour numbers, mod to a
 * row */
static BOOL ilbm_bitmap(struct ilbm_pic *pic, UBYTE *chunky, LONG mod,
    struct Screen *scr)
{
    static const UBYTE mpen[16] = {
        MPEN_BACKGROUND, MPEN_FILL, MPEN_TEXT, MPEN_SHINE, MPEN_SHADOW,
        MPEN_FILL, MPEN_HALFSHINE, MPEN_BACKGROUND, MPEN_HALFSHADOW,
        MPEN_MARK, MPEN_TEXT, MPEN_TEXT, MPEN_TEXT, MPEN_TEXT, MPEN_TEXT,
        MPEN_TEXT };
    struct BitMap *friend = scr->RastPort.BitMap;
    ULONG n = (ULONG)mod * pic->h, i, depth, rgb[3], *argb, colour[16];
    struct RastPort trp;

    depth = GetBitMapAttr(friend, BMA_DEPTH);
    if (!(pic->bm = AllocBitMap(pic->w, pic->h, depth, BMF_MINPLANES, friend)))
        return FALSE;
    InitRastPort(&trp);
    trp.BitMap = pic->bm;
    if (depth <= 8)
    {
        UBYTE pen[16], *c = chunky;

        for (i = 0; i < 16; i++)
            pen[i] = pic->pens[mpen[i]];
        if (GetBitMapAttr(pic->bm, BMA_FLAGS) & BMF_STANDARD)
            ilbm_planes(pic->bm, c, pen, mod >> 3, pic->h);
        else
        {
            for (i = n; i; i--, c++)
                *c = pen[*c];
            WriteChunkyPixels(&trp, 0, 0, pic->w - 1, pic->h - 1, chunky,
                mod);
        }
        return TRUE;
    }
    if (!ZuneOpenCyberGfx() || !(argb = AllocVec(n * 4, MEMF_ANY)))
        return FALSE;
    for (i = 0; i < 16; i++)
    {
        GetRGB32(scr->ViewPort.ColorMap, pic->pens[mpen[i]], 1, rgb);
        colour[i] = 0xff000000 | (rgb[0] >> 24) << 16 | (rgb[1] >> 24) << 8
            | rgb[2] >> 24;
    }
    for (i = 0; i < n; i++)
        argb[i] = colour[chunky[i]];
    WritePixelArray(argb, 0, 0, mod * 4, &trp, 0, 0, pic->w, pic->h,
        RECTFMT_ARGB);
    FreeVec(argb);
    return TRUE;
}

/* the brush name for a window with these pens (mri_Pens) on scr; NULL:
 * datatypes is to try it */
static __attribute__((noinline)) struct ilbm_pic *ilbm_load(CONST_STRPTR name,
    struct Screen *scr, const UWORD *pens, BOOL *nofile)
{
    const struct BitMapHeader *bmhd = NULL;
    const UBYTE *body = NULL, *s, *end;
    struct ilbm_pic *pic = NULL;
    UBYTE *buf, *chunky = NULL, all = 0xff;
    ULONG n = 0, size, rb = 0, i;
    BOOL ok = FALSE;
    LONG len;

    if (!(pic = AllocVec(sizeof(*pic), MEMF_CLEAR)))
        return NULL;
    if (!(buf = ilbm_read(name, &len, pic->stamp, nofile)))
    {
        FreeVec(pic);
        return NULL;
    }
    end = buf + 12 + len;
    for (s = buf + 12; end - s >= 8 && !body; s += (size + 1) & ~1UL)
    {
        ULONG id = ((const ULONG *)s)[0];

        size = ((const ULONG *)s)[1];
        s += 8;
        if (size > (ULONG)(end - s))
            break;
        if (id == ILBM_ID('B','M','H','D') && size >= sizeof(*bmhd))
            bmhd = (const struct BitMapHeader *)s;
        else if (id == ILBM_ID('B','O','D','Y'))
            body = s, len = size;
    }
    if (body && bmhd)
    {
        /* no planes: a damaged file, on which OS 3.1's datatype crashes */
        if (!bmhd->bmh_Depth)
            *nofile = TRUE;
        rb = ((bmhd->bmh_Width + 15UL) >> 4) << 1;
        n = rb * 8 * bmhd->bmh_Height;
        if (n && n <= ILBM_PIXELS && bmhd->bmh_Depth && bmhd->bmh_Depth <= 8
            && bmhd->bmh_Compression <= cmpByteRun1
            && bmhd->bmh_Masking != mskHasMask
            && (chunky = AllocVec(n + rb, MEMF_CLEAR))
            && (pic->mask = AllocVec(n >> 3, MEMF_CHIP | MEMF_CLEAR)))
        {
            pic->w = bmhd->bmh_Width;
            pic->h = bmhd->bmh_Height;
            CopyMem((APTR)pens, pic->pens, sizeof(pic->pens));
            pic->loads = MUIMB(MUIMasterBase)->CfgLoads;
            ok = ilbm_body(body, body + len, bmhd, rb, chunky, pic->mask,
                chunky + n)
                && ilbm_bitmap(pic, chunky, rb * 8, scr);
        }
    }
    if (ok)
    {
        /* no transparent pixel: no mask, drawn faster */
        const UBYTE *m = pic->mask;
        LONG left;

        for (i = pic->h; i; i--)
            for (left = 8 * rb; left > 0; left -= 8, m++)
            {
                /* the columns up to the row's end past the picture's */
                LONG pad = 8 * rb - pic->w;

                all &= *m | (left <= pad ? 0xff
                    : left - 8 < pad ? (1 << (pad - left + 8)) - 1 : 0);
            }
        if (all == 0xff)
        {
            FreeVec(pic->mask);
            pic->mask = NULL;
        }
    }
    else
    {
        ilbm_free(pic);
        pic = NULL;
    }
    FreeVec(chunky);
    FreeVec(buf);
    return pic;
}
