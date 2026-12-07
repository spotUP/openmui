/*
 * MorphOS MUI 4 settings values in OpenMUI's own forms: see mui4conv.h.
 * The parsing of the gradient and font forms is spotUP's (PR #7).
 */

#include <string.h>
#include <stdio.h>

#include "mui4conv.h"

static int hexval(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/* n hex digits at s; -1 if one is not */
static long hexn(const char *s, int n)
{
    long v = 0;
    int i, d;

    for (i = 0; i < n; i++)
    {
        if ((d = hexval(s[i])) < 0)
            return -1;
        v = v * 16 + d;
    }
    return v;
}

/* A colour stop after its 'r': "RRGGBB" or "RRRRRRRR,GGGGGGGG,BBBBBBBB"
 * (32-bit channels), as OpenMUI's 32-bit channels; its length, 0 if
 * neither */
static int stop(const char *s, unsigned long rgb[3])
{
    int i;
    long v;

    if (hexval(s[6]) >= 0)
    {
        for (i = 0; i < 3; i++)
        {
            /* 8 digits do not fit a long's sign: two halves */
            long hi = hexn(s + 9 * i, 4), lo = hexn(s + 9 * i + 4, 4);

            if (hi < 0 || lo < 0 || (i < 2 && s[9 * i + 8] != ','))
                return 0;
            rgb[i] = (unsigned long)hi << 16 | (unsigned long)lo;
        }
        return 26;
    }
    for (i = 0; i < 3; i++)
    {
        if ((v = hexn(s + 2 * i, 2)) < 0)
            return 0;
        rgb[i] = (unsigned long)v * 0x01010101u;
    }
    return 6;
}

/* The gradient body after "7:": "1|r010102|r2c3031" into OpenMUI's
 * "V,01010101,01010101,02020202-2c2c2c2c,30303030,31313131". MUI 5's
 * digit is the direction (seen on MorphOS 3.21): 0 left to right, 1 top
 * to bottom, 2 and 3 the same mirrored (start, end, start), drawn here
 * unmirrored. A middle stop and a trailing "|H" or "|V" change nothing
 * there; only the first and last stops are kept. */
static int gradient(const char *s, char *out, int outsize)
{
    unsigned long start[3], end[3];
    int stops = 0, n;
    char dir;

    if (s[0] < '0' || s[0] > '3' || s[1] != '|')
        return 0;
    dir = s[0] == '0' || s[0] == '2' ? 'H' : 'V';
    s += 2;
    for (;;)
    {
        if (s[0] == 'r' && (n = stop(s + 1, stops ? end : start)))
        {
            stops++;
            s += 1 + n;
        }
        else if (stops && (s[0] == 'H' || s[0] == 'h' || s[0] == 'V'
            || s[0] == 'v'))
            s++;
        else
            return 0;
        /* the end (Origo has a newline after one) or the next field */
        while (*s == '\n' || *s == ' ')
            s++;
        if (!*s)
            break;
        if (*s++ != '|')
            return 0;
    }
    if (stops < 2)
        return 0;
    return snprintf(out, outsize, "7:%c,%08lx,%08lx,%08lx-%08lx,%08lx,%08lx",
        dir, start[0], start[1], start[2], end[0], end[1], end[2]) + 1;
}

int mui4_frame(const char *s, int slot, char *spec, char *path,
    int pathsize)
{
    int i, n, v;

    if (s[0] != ':' || s[6] != ':' || slot < 0 || slot > 15)
        return 0;
    for (i = 1; i < 6; i++)
    {
        if ((v = hexval(s[i])) < 0)
        {
            /* MUI 4 spacing goes on in letters past f: OpenMUI's
             * largest is f */
            if (!(s[i] >= 'g' && s[i] <= 'z') && !(s[i] >= 'G'
                && s[i] <= 'Z'))
                return 0;
            v = 15;
        }
        if (i == 1 && v > 1)
            return 0;
        spec[i] = "0123456789abcdef"[v];
    }
    spec[0] = 'c' + slot;
    spec[6] = 0;
    /* the name, and the modifiers with it: the picture module applies
     * them */
    for (i = 0; s[7 + i] && (unsigned char)s[7 + i] != MUI4_MOD
        && s[7 + i] != '\n'; i++)
        ;
    for (n = i; s[7 + n] && s[7 + n] != '\n'; n++)
        ;
    if (!i || (int)sizeof(MUI4_FRAMES_DIR) + n > pathsize)
        return 0;
    if (memchr(s + 7, ':', i))
        path[0] = 0;
    else
        strcpy(path, MUI4_FRAMES_DIR);
    strncat(path, s + 7, n);
    return n;
}

/* a MUI 4 field after a font's size: colour "cRRGGBB", shadow "CRRGGBB"
 * or a one-letter style ("g", "s") */
static int is_mod_field(const char *f)
{
    int i;

    if (f[0] == 'c' || f[0] == 'C')
    {
        for (i = 1; i <= 6 && hexval(f[i]) >= 0; i++)
            ;
        if (i == 7 && (f[7] == 0 || f[7] == '/'))
            return 1;
    }
    return f[0] >= 'a' && f[0] <= 'z' && (f[1] == 0 || f[1] == '/');
}

/* The MUI 4 modifiers after the 0xa7 byte at mods that the library
 * draws (frames: tint TI, opacity VIS; backgrounds: a bare BR, C=1 for a
 * centred picture), appended to out as "\xa7TI=1fa6ff VIS=50"; others
 * (SC, ...) are dropped. 0 if out has no room. */
static int keep_mods(const char *mods, char *out, int outsize)
{
    static const char *const keys[] = { "TI=", "VIS=", "BR=", "C=" };
    int o = (int)strlen(out), first = 1, n, k;

    while (*mods && *mods != '\n')
    {
        if (*mods == ' ' || (unsigned char)*mods == MUI4_MOD)
        {
            mods++;
            continue;
        }
        for (n = 0; mods[n] && mods[n] != ' ' && mods[n] != '\n'
            && (unsigned char)mods[n] != MUI4_MOD; n++)
            ;
        for (k = 0; k < 4 && strncmp(mods, keys[k], strlen(keys[k])); k++)
            ;
        if (k < 4)
        {
            if (o + 1 + n >= outsize)
                return 0;
            out[o++] = first ? (char)MUI4_MOD : ' ';
            memcpy(out + o, mods, n);
            o += n;
            out[o] = 0;
            first = 0;
        }
        mods += n;
    }
    return 1;
}

int mui4_convert(const char *s, int font, char *out, int outsize)
{
    int n = 0;
    char *slash, colour[9] = "";

    while (s[n] && (unsigned char)s[n] != MUI4_MOD)
        n++;
    if (n >= outsize)
        return 0;
    memcpy(out, s, n);
    out[n] = 0;
    if (out[0] == '7' && out[1] == ':' && out[2] >= '0' && out[2] <= '9'
        && out[3] == '|')
    {
        char body[256];

        if (n - 2 >= (int)sizeof(body))
            return 0;
        strcpy(body, out + 2);
        return gradient(body, out, outsize);
    }
    if (font)
    {
        if (!n)
            return 0;
        /* the text colour "/cRRGGBB" stays (the library draws it); the
         * shadow colour and styles go */
        while ((slash = strrchr(out, '/')) && is_mod_field(slash + 1))
        {
            if (slash[1] == 'c' && !colour[0])
                memcpy(colour, slash, 8);
            *slash = 0;
        }
        /* no font name ("/-2": the screen font two smaller) and no
         * colour: unset */
        if ((!out[0] || out[0] == '/') && !colour[0])
            return 0;
        strcat(out, colour);
        return (int)strlen(out) + 1;
    }
    if (s[n] && !keep_mods(s + n, out, outsize))
        return 0;
    /* nothing kept, or a bare modifier other than BR (the library draws
     * that as the default): the setting's default applies */
    if (!out[0] || (!n && !strstr(out, "BR=")))
        return 0;
    return (int)strlen(out) + 1;
}
