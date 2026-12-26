/* roundpix: rounded frames' (type b) pixels. Every corner radius 0-15 with line widths 0-3 at
 * six inner sizes, with a plain pen, a pattern, no background of the object's own and a pen with
 * MUIA_FillArea FALSE, over a
 * group with MUII_SHINEBACK; toggles that are then selected. One line per object: its spec, box
 * and a checksum of every pixel's pen. Compare OpenMUI builds line for line (framepix.c has the
 * other types). Run by probe.sh. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>

struct Library *MUIMasterBase;
ULONG __stack = 65536;
#define NS 6
static const UBYTE sizes[NS][2] = { {1, 1}, {6, 3}, {9, 14}, {20, 8}, {33, 20}, {40, 35} };
static char specs[16][12];
static Object *objs[16][NS];

static void dump(struct RastPort *rp, Object *o, const char *name, const char *what)
{
    ULONG h = 2166136261UL;
    LONG x, y;
    for (y = _top(o); y <= _bottom(o); y++)
        for (x = _left(o); x <= _right(o); x++)
            h = (h ^ ReadPixel(rp, x, y)) * 16777619UL;
    printf("%s %s %ldx%ld %08lx\n", what, name, (long)_width(o), (long)_height(o), (unsigned long)h);
}

int main(void)
{
    static UWORD pens[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, (UWORD)~0 };
    static const char *bgn[] = { "pen", "pattern", "none", "nofill" };
    struct Screen *scr;
    int b, lw, r, s;

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    scr = OpenScreenTags(NULL, SA_Width, 1280, SA_Height, 512, SA_DisplayID, HIRESLACE_KEY,
        SA_Depth, 4, SA_Pens, (IPTR)pens, SA_Title, (IPTR)"RPix", SA_Type, CUSTOMSCREEN, TAG_DONE);
    if (!scr) { printf("no screen\n"); return 20; }
    for (b = 0; b < 4; b++)
        for (lw = 0; lw < 4; lw++)
        {
            Object *app, *win, *grid;
            struct Window *iw = NULL;

            grid = ColGroup(16), MUIA_Group_Spacing, 1, MUIA_Background, MUII_SHINEBACK, End;
            for (s = 0; s < NS; s++)
                for (r = 0; r < 16; r++)
                {
                    strcpy(specs[r], "b0333300");
                    specs[r][6] = "0123456789abcdef"[r];
                    specs[r][7] = '0' + lw;
                    objs[r][s] = RectangleObject, MUIA_Frame, (IPTR)specs[r],
                        b != 2 ? MUIA_Background : TAG_IGNORE,
                        b == 1 ? (IPTR)MUII_FILLBACK : (IPTR)"2:m5",
                        MUIA_FillArea, b != 3,
                        MUIA_InputMode, MUIV_InputMode_Toggle,
                        MUIA_FixWidth, sizes[s][0], MUIA_FixHeight, sizes[s][1], End;
                    DoMethod(grid, OM_ADDMEMBER, (IPTR)objs[r][s]);
                }
            app = ApplicationObject, MUIA_Application_Title, (IPTR)"RPix",
                MUIA_Application_Base, (IPTR)"RPix",
                SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"RPix",
                    MUIA_Window_Screen, (IPTR)scr, MUIA_Window_ID, 0,
                    WindowContents, (IPTR)grid, End), End;
            if (!app) { printf("no app\n"); break; }
            set(win, MUIA_Window_Open, TRUE);
            get(win, MUIA_Window_Window, &iw);
            if (!iw) { printf("no window %d %d\n", b, lw); MUI_DisposeObject(app); continue; }
            Delay(10);
            for (r = 0; r < 16; r++)
                for (s = 0; s < NS; s++)
                    dump(iw->RPort, objs[r][s], specs[r], bgn[b]);
            for (r = 0; r < 16; r++)
                set(objs[r][4], MUIA_Selected, TRUE);
            Delay(5);
            for (r = 0; r < 16; r++)
                dump(iw->RPort, objs[r][4], specs[r], "selected");
            MUI_DisposeObject(app);
        }
    CloseScreen(scr);
    CloseLibrary(MUIMasterBase);
    printf("done\n");
    return 0;
}
