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

    /* the colour is read by mui4_font_color; shortcut: shadow colour
     * and style are dropped, upgrade if a theme needs them */
    while ((slash = strrchr(name, '/')) && is_mod_field(slash + 1))
        *slash = 0;
    /* shortcut: a spec with no font name ("/-2": screen font two
     * smaller) is unset and takes the usual fallback; upgrade if a
     * theme needs exact relative sizes */
    if (name[0] == '/')
        name[0] = 0;
}
int mui4_mod_int(const char *mods, const char *key)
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

static unsigned long hex6val(const char *s)
{
    unsigned long v = 0;
    int i;

    for (i = 0; i < 6; i++)
        v = (v << 4) | (unsigned long)hexval(s[i]);
    return v;
}

/* The text colour of a MUI 4 font spec, "Verdana/15/ca3acb3/Ca2b5d3":
 * 0xRRGGBB from the "/c" field, -1 when there is none. */
long mui4_font_color(const char *name)
{
    const char *p = name;

    while ((p = strchr(p, '/')))
    {
        p++;
        if (p[0] == 'c' && is_hex6(p + 1) && (p[7] == 0 || p[7] == '/'))
            return (long)hex6val(p + 1);
    }
    return -1;
}

/* The value of one MUI 4 modifier, "KEY=value", in the fields after the
 * \xa7 of a spec: "102211\xa7TI=1fa6ff VIS=50". hex selects base 16.
 * Returns 1 and sets *val when the key is there. */
int mui4_mod_value(const char *s, const char *key, long *val, int hex)
{
    size_t klen = strlen(key);
    const char *p = s + mui4_spec_len(s);

    if (!*p)
        return 0;
    p++;
    while (*p)
    {
        while (*p == ' ')
            p++;
        if (!strncmp(p, key, klen) && p[klen] == '=')
        {
            const char *q = p + klen + 1;
            int neg = *q == '-', d, n = 0;
            long v = 0;

            for (q += neg; (d = hexval(*q)) >= 0 && d < (hex ? 16 : 10); q++)
                v = v * (hex ? 16 : 10) + d, n++;
            if (!n)
                return 0;
            *val = neg ? -v : v;
            return 1;
        }
        while (*p && *p != ' ')
            p++;
    }
    return 0;
}

/* A frame tint item of the settings, "rRRGGBB[/VIS]" or "/VIS": sets
 * *tint to 0x1RRGGBB and *fade to 100 - VIS, each only when it is there */
void mui4_frame_item(const char *s, unsigned long *tint, int *fade)
{
    const char *p = strchr(s, '/');
    int v = 0;

    if (s[0] == 'r' && is_hex6(s + 1))
        *tint = 0x1000000 | hex6val(s + 1);
    if (p && p[1])
    {
        while (*++p >= '0' && *p <= '9' && v < 100)
            v = v * 10 + (*p - '0');
        *fade = v >= 100 ? 0 : 100 - v;
    }
}

/* pct percent of colour a over colour b, both 0xRRGGBB */
unsigned long mui4_blend(unsigned long a, unsigned long b, int pct)
{
    unsigned long out = 0;
    int sh;

    if (pct < 0)
        pct = 0;
    if (pct > 100)
        pct = 100;
    for (sh = 16; sh >= 0; sh -= 8)
    {
        unsigned long ca = (a >> sh) & 0xff, cb = (b >> sh) & 0xff;

        out |= ((ca * pct + cb * (100 - pct)) / 100) << sh;
    }
    return out;
}

/* The MUI 4 "BR=n" brightness: n percent toward white, toward black when
 * n is negative. */
unsigned long mui4_brighten(unsigned long rgb, long n)
{
    return n >= 0 ? mui4_blend(0xffffff, rgb, n > 100 ? 100 : (int)n)
                  : mui4_blend(0x000000, rgb, n < -100 ? 100 : (int)-n);
}

void mui4_frame_mods(char *spec, unsigned long tint, int fade)
{
    static const char hex[] = "0123456789abcdef";
    char *p = spec + strlen(spec), sep = (char)MUI4_MOD;
    int i, v;

    if (tint)
    {
        *p++ = sep;
        sep = ' ';
        memcpy(p, "TI=", 3);
        p += 3;
        for (i = 20; i >= 0; i -= 4)
            *p++ = hex[(tint >> i) & 15];
    }
    if (fade > 0 && fade <= 100)
    {
        *p++ = sep;
        memcpy(p, "VIS=", 4);
        p += 4;
        v = 100 - fade;
        if (v >= 10)
            *p++ = '0' + v / 10;
        *p++ = '0' + v % 10;
    }
    *p = 0;
}

int mui4_image_mods(char *out, int size, const char *spec, const char *old)
{
    const char *mods = old + mui4_spec_len(old);
    int n = mui4_spec_len(spec), m = 0;

    if (spec[n])
        n = (int)strlen(spec);
    else if (spec[0] == '5' && spec[1] == ':')
        m = (int)strlen(mods);
    if (n + m >= size)
        return 0;
    memcpy(out, spec, n);
    memcpy(out + n, mods, m);
    out[n + m] = 0;
    return 1;
}
