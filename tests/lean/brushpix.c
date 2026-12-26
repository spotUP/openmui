/* brushpix [-w] [-s] SPEC WIDTH HEIGHT ... or brushpix [-w] [-s] @LIST FIRST: draws
 * picture image specs (3:FILE, in MUI's Images drawer) as Image objects in
 * a window, each on a plain red area, and prints every pixel's pen: a line
 * "DUMP SPEC W H", then one pixel a line. For comparing MUI 3.8, MUI 5 and
 * OpenMUI builds. Up to 30 pictures; LIST has "SPEC W H" lines, FIRST is
 * the first line to take (0...). On the default public screen, or with -s
 * on a screen of its own with 32 colours, all different, and each of MUI's
 * pens (MPEN_...) another of them; MPEN lines tell which. -w: only show them until Ctrl-C, for a
 * picture of the window (on a true colour screen, which has no pens). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>

struct Library *MUIMasterBase;
ULONG __stack = 65536;

int main(int argc, char **argv)
{
    Object *app, *win, *grp, *img[30];
    struct Window *w = NULL;
    struct Screen *scr = NULL;
    ULONG rgb[3];
    static char line[30][100], ws[30][8], hs[30][8], *av[92];
    int n = 0, i, x, y, show = 0;

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19)))
        return 20;
    if (argc > 1 && !strcmp(argv[1], "-w"))
        show = 1, argv++, argc--;
    if (argc > 1 && !strcmp(argv[1], "-s"))
    {
        /* DrawInfo pens: text and shadow, fill and highlight apart */
        static UWORD pens[] = { 0, 1, 4, 2, 1, 3, 5, 0, 6, (UWORD)~0 };

        argv++, argc--;
        if (!(scr = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 256, SA_Depth, 5,
            SA_DisplayID, 0x8000, SA_Pens, (ULONG)pens, SA_SharePens, TRUE, SA_Title, (ULONG)"brushpix",
            TAG_DONE)))
            return 20;
    }
    if (argc > 2 && argv[1][0] == '@')
    {
        FILE *f = fopen(argv[1] + 1, "r");
        char buf[120];
        int skip = atoi(argv[2]);

        for (argc = 1; f && argc < 90 && fgets(buf, sizeof(buf), f);)
            if (skip-- <= 0 && sscanf(buf, "%99s %7s %7s", line[argc / 3], ws[argc / 3], hs[argc / 3]) == 3)
            {
                av[argc] = line[argc / 3], av[argc + 1] = ws[argc / 3], av[argc + 2] = hs[argc / 3];
                argc += 3;
            }
        if (f)
            fclose(f);
        argv = av;
    }
    app = ApplicationObject, MUIA_Application_Title, "brushpix",
        SubWindow, win = WindowObject, MUIA_Window_Title, "brushpix",
            scr ? MUIA_Window_Screen : TAG_IGNORE, scr,
            WindowContents, grp = ColGroup(6), MUIA_Background, "2:ffffffff,00000000,00000000", End,
        End, End;
    if (!app)
        return 20;
    for (i = 1; i + 2 < argc && n < 30; i += 3, n++)
    {
        img[n] = ImageObject, MUIA_Image_Spec, argv[i], MUIA_FixWidth, atoi(argv[i + 1]),
            MUIA_FixHeight, atoi(argv[i + 2]), End;
        DoMethod(grp, OM_ADDMEMBER, img[n]);
    }
    set(win, MUIA_Window_Open, TRUE);
    Delay(50);
    get(win, MUIA_Window_Window, &w);
    if (show)
        Wait(SIGBREAKF_CTRL_C);
    else if (w)
    {
        struct RastPort *rp = w->RPort;

        for (i = 0; i < 1 << GetBitMapAttr(rp->BitMap, BMA_DEPTH) && i < 256; i++)
        {
            GetRGB32(w->WScreen->ViewPort.ColorMap, i, 1, rgb);
            printf("PEN %d %02lx%02lx%02lx\n", i, rgb[0] >> 24, rgb[1] >> 24, rgb[2] >> 24);
        }
        for (i = 0; i < MPEN_COUNT; i++)
            printf("MPEN %d = %d\n", i, muiRenderInfo(grp)->mri_Pens[i]);
        for (i = 0; i < n; i++)
        {
            printf("DUMP %s %ld %ld\n", argv[i * 3 + 1], (long)_width(img[i]), (long)_height(img[i]));
            for (y = _top(img[i]); y <= _bottom(img[i]); y++)
                for (x = _left(img[i]); x <= _right(img[i]); x++)
                    printf("%lx 0\n", ReadPixel(rp, x, y));
        }
    }
    MUI_DisposeObject(app);
    if (scr)
        CloseScreen(scr);
    CloseLibrary(MUIMasterBase);
    return 0;
}
