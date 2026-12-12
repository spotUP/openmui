/*
 * Themes in the preferences program: see themes.h.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/utility.h>
#include <proto/intuition.h>
#include <string.h>
#include <stdio.h>

#include "themes.h"
#include "mui4conv.h"

/* A theme file's settings: its MUIC records, string values converted
 * from MUI 4 forms. One allocation: the records, then their data. */
struct theme_rec
{
    ULONG id;
    LONG len;
    UBYTE *data;
};

struct theme
{
    LONG count;
    struct theme_rec rec[1];
};

static ULONG be32(const UBYTE *p)
{
    return (ULONG)p[0] << 24 | (ULONG)p[1] << 16 | (ULONG)p[2] << 8 | p[3];
}

static void put32(UBYTE *p, ULONG v)
{
    p[0] = v >> 24;
    p[1] = v >> 16;
    p[2] = v >> 8;
    p[3] = v;
}

/* A string value: NUL-terminated at its end and nowhere before */
static BOOL is_string(const UBYTE *d, LONG len)
{
    LONG i;

    if (len < 2 || d[len - 1])
        return FALSE;
    for (i = 0; i < len - 1; i++)
        if (d[i] < 0x20 && d[i] != '\n' && d[i] != '\t')
            return FALSE;
    return TRUE;
}

static BOOL is_font(ULONG id)
{
    return (id >= MUICFG_Font_Normal && id <= MUICFG_Font_Big)
        || id == MUICFG_Font_Button;
}

/* The MUI 4 modifiers of a font, frame or background value s (id) as
 * their own record (configdata.h 0x519-0x533) in t, its data at d; the
 * data's next free byte. Picture frames keep theirs in the custom frame
 * (mui4_frame). */
static UBYTE *theme_mods(struct theme *t, ULONG id, const char *s, UBYTE *d)
{
    struct theme_rec *r = &t->rec[t->count];
    ULONG m;

    if (id >= MUICFG_Font_Normal && id <= MUICFG_Font_Big)
    {
        r->id = MUICFG_FontPen_Normal + id - MUICFG_Font_Normal;
        r->len = mui4_mod_string(s, 1, (char *)d, 256);
    }
    else if (id >= MUICFG_Frame_Button && id <= MUICFG_Frame_Slider)
    {
        r->id = MUICFG_FrameTint_Button + id - MUICFG_Frame_Button;
        r->len = mui4_mod_string(s, 0, (char *)d, 256);
    }
    else if (id >= MUICFG_Background_Window && id <= MUICFG_Background_List
        && (m = mui4_background_mod(s)))
    {
        r->id = MUICFG_BackgroundMod_Window + id - MUICFG_Background_Window;
        r->len = 4;
        d[0] = d[1] = d[2] = 0;     /* ULONG, big-endian as in the file */
        d[3] = m;
    }
    else
        return d;
    if (!r->len)
        return d;
    r->data = d;
    t->count++;
    return d + ((r->len + 3) & ~3);
}

/* Read THEMES_DIR<sub>/<name>.prefs; NULL without it */
static struct theme *theme_read(CONST_STRPTR sub, CONST_STRPTR name)
{
    char path[sizeof(THEMES_DIR) + 8 + THEME_NAME_SIZE + 8];
    struct theme *t = NULL;
    UBYTE *file = NULL, *p, *end, *muic = NULL;
    LONG size, muiclen = 0, count = 0;
    BPTR fh;

    snprintf(path, sizeof(path), "%s%s/%s.prefs", THEMES_DIR, sub, name);
    if (!(fh = Open(path, MODE_OLDFILE)))
        return NULL;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    if (size >= 12 && (file = AllocVec(size, MEMF_ANY))
        && Read(fh, file, size) != size)
    {
        FreeVec(file);
        file = NULL;
    }
    Close(fh);
    if (!file)
        return NULL;

    /* FORM <size> PREF, then chunks: the MUIC one has the records */
    if (be32(file) == MAKE_ID('F','O','R','M')
        && be32(file + 8) == MAKE_ID('P','R','E','F'))
        for (p = file + 12; p + 8 <= file + size; )
        {
            LONG len = be32(p + 4);

            if (len < 0 || p + 8 + len > file + size)
                break;
            if (be32(p) == MAKE_ID('M','U','I','C'))
            {
                muic = p + 8;
                muiclen = len;
                break;
            }
            p += 8 + ((len + 1) & ~1);
        }

    /* records: id, length, data; at most 256 bytes more each converted,
     * up to 16 more: the custom frames of its picture frames, and one
     * more per record: its MUI 4 modifiers as an item (theme_mods) */
    end = muic + muiclen;
    for (p = muic; muic && p + 8 <= end && p + 8 + (LONG)be32(p + 4) <= end;
        p += 8 + be32(p + 4))
        count++;
    if (count && (t = AllocVec(sizeof(*t) + (2 * count + 16)
        * (sizeof(t->rec[0]) + 4 + 256) + muiclen, MEMF_ANY)))
    {
        UBYTE *d = (UBYTE *)&t->rec[2 * count + 16];
        /* the pictures of its picture frames, each a custom frame from
         * the last (16) down: a user's own custom frames, if any, are
         * likely the first ones */
        const UBYTE *fname[16];
        UBYTE *fpath[16];
        int flen[16], fplen[16], frames = 0, k, n;
        char spec[8], path[256];

        t->count = 0;
        for (p = muic; p + 8 <= end && p + 8 + (LONG)be32(p + 4) <= end;
            p += 8 + be32(p + 4))
        {
            ULONG id = be32(p);
            LONG len = be32(p + 4);
            struct theme_rec *r = &t->rec[t->count];

            /* not the theme's own name, nor window places */
            if (!id || len < 1 || id == MUICFG_Theme
                || id == MUICFG_WindowPos)
                continue;
            r->id = id;
            r->data = d;
            if (is_string(p + 8, len) && (n = mui4_frame((char *)p + 8,
                0, spec, path, sizeof(path))))
            {
                for (k = 0; k < frames && (flen[k] != n
                    || memcmp(fname[k], p + 15, n)); k++)
                    ;
                if (k == 16)
                    continue;
                if (k == frames)
                {
                    fname[k] = p + 15;
                    flen[k] = n;
                    fpath[k] = d;
                    fplen[k] = strlen(path) + 1;
                    CopyMem(path, d, fplen[k]);
                    d += (fplen[k] + 3) & ~3;
                    r->data = d;
                    frames++;
                }
                spec[0] = 'c' + 15 - k;
                CopyMem(spec, d, 7);
                r->len = 7;
            }
            else if (is_string(p + 8, len))
            {
                d = theme_mods(t, id, (char *)p + 8, d);
                r = &t->rec[t->count];
                r->id = id;
                r->data = d;
                if (!(r->len = mui4_convert((char *)p + 8, is_font(id),
                    (char *)d, 256 + len)))
                    continue;
                /* a picture of a background without a modifier item (the
                 * slider track) keeps them in the value, where the library
                 * reads the centring */
                if (d[0] == '5' && d[1] == ':' && !is_font(id)
                    && (id < MUICFG_Background_Window
                        || id > MUICFG_Background_List)
                    && strchr((char *)p + 8, (char)MUI4_MOD))
                    r->len = strlen(strcat((char *)d,
                        strchr((char *)p + 8, (char)MUI4_MOD))) + 1;
            }
            else
            {
                CopyMem(p + 8, d, len);
                r->len = len;
            }
            d += (r->len + 3) & ~3;
            t->count++;
        }
        for (k = 0; k < frames; k++, t->count++)
        {
            t->rec[t->count].id = MUICFG_CustomFrame_16 - k;
            t->rec[t->count].data = fpath[k];
            t->rec[t->count].len = fplen[k];
        }
    }
    FreeVec(file);
    return t;
}

/* The theme cfg names, or NULL; sub "" its file, THEMES_OLD its file
 * of before MUICFG_ThemeIds */
static struct theme *cfg_theme(Object *cfg, CONST_STRPTR sub)
{
    char name[THEME_NAME_SIZE];
    CONST_STRPTR s = (CONST_STRPTR)DoMethod(cfg, MUIM_Dataspace_Find,
        MUICFG_Theme);

    if (!s || !*s || strlen(s) >= sizeof(name))
        return NULL;
    strcpy(name, s);
    return theme_read(sub, name);
}

/* Take out of cfg the values equal to t's (the theme's of before
 * MUICFG_ThemeIds); free t */
static void strip_equal(Object *cfg, struct theme *t)
{
    LONG i;

    if (!t)
        return;
    for (i = 0; i < t->count; i++)
    {
        UBYTE *v = (UBYTE *)DoMethod(cfg, MUIM_Dataspace_Find, t->rec[i].id);

        if (v && !memcmp(v, t->rec[i].data, t->rec[i].len))
            DoMethod(cfg, MUIM_Dataspace_Remove, t->rec[i].id);
    }
    FreeVec(t);
}

void theme_strip(Object *cfg)
{
    const UBYTE *ids = (const UBYTE *)DoMethod(cfg, MUIM_Dataspace_Find,
        MUICFG_ThemeIds);
    ULONG id;

    /* the values the last save laid under, whatever the theme file holds
     * now: an updated theme's new values take their place */
    if (ids)
    {
        for (; (id = be32(ids)); ids += 4)
            DoMethod(cfg, MUIM_Dataspace_Remove, id);
        DoMethod(cfg, MUIM_Dataspace_Remove, MUICFG_ThemeIds);
    }
    /* and, list or not, the values equal to the theme file's, or to its
     * first release's (THEMES_OLD), which it may have replaced: a theme
     * value the pages hold (settings saved before the list, or a copy of
     * the theme file) is the theme's, not the user's. Kept, the pages
     * would save it under the next theme, or under none */
    strip_equal(cfg, cfg_theme(cfg, ""));
    strip_equal(cfg, cfg_theme(cfg, THEMES_OLD));
}

void theme_underlay(Object *cfg)
{
    struct theme *t = cfg_theme(cfg, "");
    UBYTE *ids;
    LONG i, n = 0;

    DoMethod(cfg, MUIM_Dataspace_Remove, MUICFG_ThemeIds);
    if (!t)
        return;
    /* the ids laid under, 0-ended, so the next strip takes exactly these
     * out (themes.h) */
    if ((ids = AllocVec((t->count + 1) * 4, MEMF_ANY)))
    {
        for (i = 0; i < t->count; i++)
            if (!DoMethod(cfg, MUIM_Dataspace_Find, t->rec[i].id)
                && DoMethod(cfg, MUIM_Dataspace_Add, (IPTR)t->rec[i].data,
                    t->rec[i].len, t->rec[i].id))
                put32(ids + 4 * n++, t->rec[i].id);
        put32(ids + 4 * n, 0);
        if (n)
            DoMethod(cfg, MUIM_Dataspace_Add, (IPTR)ids, (n + 1) * 4,
                MUICFG_ThemeIds);
        FreeVec(ids);
    }
    FreeVec(t);
}

int theme_list(char (*names)[THEME_NAME_SIZE], int max)
{
    struct FileInfoBlock *fib;
    BPTR dir;
    int count = 0;
    LONG n;

    if (!(dir = Lock(THEMES_DIR, SHARED_LOCK)))
        return 0;
    if ((fib = AllocDosObject(DOS_FIB, NULL)))
    {
        if (Examine(dir, fib))
            while (count < max && ExNext(dir, fib))
            {
                n = strlen(fib->fib_FileName) - 6;
                /* a name too long for the list is left out, not cut */
                if (fib->fib_DirEntryType >= 0 || n < 1
                    || n >= THEME_NAME_SIZE
                    || Stricmp(fib->fib_FileName + n, ".prefs"))
                    continue;
                memcpy(names[count], fib->fib_FileName, n);
                names[count][n] = 0;
                count++;
            }
        FreeDosObject(DOS_FIB, fib);
    }
    UnLock(dir);
    return count;
}
