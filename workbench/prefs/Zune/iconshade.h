#ifndef ZUNE_ICONSHADE_H
#define ZUNE_ICONSHADE_H

/* The built-in category icons (*_get_icon) are opaque ARGB art drawn on
   MUI's light grey field (d8d5d0). On a dark theme that field shows as a
   light block, so there the art is shown inverted and its field left out.
   icon_shade() turns one form into the other and back: inverting twice
   gives the same pixels, and only the field is ever transparent. Plain C
   so tests/check_icon_shade.py can run it on the PC. */
#define ICON_FIELD_R 0xd8
#define ICON_FIELD_G 0xd5
#define ICON_FIELD_B 0xd0

static void icon_shade(unsigned char *argb, unsigned long pixels)
{
    for (; pixels; pixels--, argb += 4)
    {
        if (argb[0] == 0xff && argb[1] == ICON_FIELD_R
            && argb[2] == ICON_FIELD_G && argb[3] == ICON_FIELD_B)
            argb[0] = 0x00;
        else if (argb[0] == 0x00)
            argb[0] = 0xff;
        argb[1] = 255 - argb[1];
        argb[2] = 255 - argb[2];
        argb[3] = 255 - argb[3];
    }
}

/* A theme whose text is light has a dark background. */
static int icon_dark_text(unsigned r, unsigned g, unsigned b)
{
    return r * 299 + g * 587 + b * 114 >= 128 * 1000;
}

#endif
