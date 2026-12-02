/*
 * MorphOS MUI 4 prefs value syntax. See mui4spec.h.
 * Value forms verified against Simply Black by Jambalah.
 */

#include <string.h>

#include "mui4spec.h"

int mui4_spec_len(const char *s)
{
    int n = 0;

    while (s[n] && (unsigned char)s[n] != MUI4_MOD)
        n++;
    return n;
}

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

/* "RRGGBB" followed by '|' or the end; 1 on success */
static int rgb6(const char *s, unsigned long rgb[3])
{
    int i, hi, lo;

    for (i = 0; i < 3; i++)
    {
        hi = hexval(s[2 * i]);
        lo = hi < 0 ? -1 : hexval(s[2 * i + 1]);
        if (lo < 0)
            return 0;
        rgb[i] = (unsigned long)(hi * 16 + lo);
    }
    return s[6] == '|' || s[6] == 0;
}

int mui4_gradient(const char *s, unsigned long *angle,
    unsigned long start[3], unsigned long end[3])
{
    int stops = 0;

    /* shortcut: the type digit (0 to 3 in Simply Black) is not read and
     * every type draws as a two-colour linear gradient; upgrade when the
     * MUI 4 gradient types are documented */
    if (s[0] < '0' || s[0] > '9' || s[1] != '|')
        return 0;
    s += 2;
    for (;;)
    {
        if (s[0] == 'r')
        {
            /* shortcut: only the first and last stops are drawn, middle
             * stops are dropped; upgrade if a theme uses three or more */
            if (!rgb6(s + 1, stops ? end : start))
                return 0;
            stops++;
            s += 7;
        }
        else if ((s[0] == 'H' || s[0] == 'h') && !s[1])
        {
            *angle = 90;
            break;
        }
        else if ((s[0] == 'V' || s[0] == 'v') && !s[1])
        {
            *angle = 0;
            break;
        }
        else
            return 0;
        if (*s != '|')
            return 0;
        s++;
    }
    if (stops < 2)
        return 0;
    return 1;
}

static int is_hex6(const char *s)
{
    int i;

    for (i = 0; i < 6; i++)
        if (hexval(s[i]) < 0)
            return 0;
    return s[6] == 0 || s[6] == '/';
}

/* a MUI 4 field after the size: colour "cRRGGBB", shadow "CRRGGBB" or a
 * one-letter style ("g", "s") */
static int is_mod_field(const char *f)
{
    if ((f[0] == 'c' || f[0] == 'C') && is_hex6(f + 1))
        return 1;
    return f[0] >= 'a' && f[0] <= 'z' && (f[1] == 0 || f[1] == '/');
}

void mui4_font_cut(char *name)
{
    char *slash;

    /* shortcut: font colour, shadow colour and style are dropped, as
     * OpenMUI has no per-font colour; upgrade if text pens become
     * per font */
    while ((slash = strrchr(name, '/')) && is_mod_field(slash + 1))
        *slash = 0;
    /* shortcut: a spec with no font name ("/-2": screen font two
     * smaller) is unset and takes the usual fallback; upgrade if a
     * theme needs exact relative sizes */
    if (name[0] == '/')
        name[0] = 0;
}

int mui4_picture_frame(const char *s, unsigned char v[5])
{
    int i, d;

    if (s[0] != ':')
        return 0;
    for (i = 0; i < 5; i++)
    {
        d = hexval(s[1 + i]);
        if (d < 0)
            return 0;
        v[i] = (unsigned char)d;
    }
    if (s[6] != ':' || s[7] == 0 || (unsigned char)s[7] == MUI4_MOD)
        return 0;
    return 7;
}

int mui4_frame_name(char *name, int size, const char *dir, int frames,
    const char *s)
{
    const char *sub = frames ? "frames/" : "";
    int len = mui4_spec_len(s) - 7; /* after ":SLRTB:" */

    if (len <= 0 || (int)(strlen(dir) + strlen(sub)) + len >= size)
        return 0;
    strcpy(name, dir);
    strcat(name, sub);
    strncat(name, s + 7, len);
    return 1;
}

void mui4_frame_thickness(const unsigned int *argb, int w, int h,
    unsigned short t[4])
{
    int x, y, x0 = h, x1 = -1, y0 = h, y1 = -1;

    for (y = 0; y < h; y++)
        for (x = 0; x < h; x++)
            if (((argb[y * w + 2 * h + x] >> 16) & 0xff) < 128)
            {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
    if (x1 < 0)
        x0 = y0 = 0, x1 = y1 = h - 1;
    t[0] = x0;
    t[1] = h - 1 - x1;
    t[2] = y0;
    t[3] = h - 1 - y1;
}

int mui4_mod_value(const char *mods, const char *key)
{
    const char *p;

    for (p = mods; *p; p++)
    {
        int n = 0, v = 0;

        if (p != mods && p[-1] != ' ' && (unsigned char)p[-1] != MUI4_MOD)
            continue;
        while (key[n] && p[n] == key[n])
            n++;
        if (key[n] || p[n] != '=')
            continue;
        for (p += n + 1; *p >= '0' && *p <= '9'; p++)
            v = v * 10 + (*p - '0');
        return v;
    }
    return -1;
}
