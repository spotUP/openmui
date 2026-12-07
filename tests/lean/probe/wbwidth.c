/* wbwidth: a window whose Scrollgroup uses the window border (MUIA_Scrollgroup_UseWinBorder),
 * vertical only (FreeHoriz FALSE: the HTMLtext demo), both ways, and none: the window's size,
 * borders and the root's minimum/default, on MUI 3.8 and OpenMUI (the HTMLtext demo's window
 * is 143 wide on MUI 3.8 for a root of default width 120 and borders 4 + 18).
 * Build: m68k-amigaos-gcc -Os -m68000 -noixemul -s -I<build>/SDK/include -o wbwidth wbwidth.c
 *        -lmui -lamiga */
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>

struct Library *MUIMasterBase;

static void one(const char *name, int mode)
{
    Object *app, *win, *root, *v;
    struct Window *w = NULL;

    v = VirtgroupObject, Child, TextObject, MUIA_Text_Contents, (IPTR)"virtual contents", End,
        Child, TextObject, MUIA_Text_Contents, (IPTR)"second", End, End;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"WBWidth",
        MUIA_Application_Base, (IPTR)"WBWIDTH",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"WBWidth",
            MUIA_Window_ID, 0,
            mode ? MUIA_Window_UseRightBorderScroller : TAG_IGNORE, TRUE,
            mode == 2 ? MUIA_Window_UseBottomBorderScroller : TAG_IGNORE, TRUE,
            WindowContents, (IPTR)(root = VGroup,
                Child, TextObject, TextFrame, MUIA_Text_Contents, (IPTR)"Header", End,
                Child, ScrollgroupObject,
                    MUIA_Scrollgroup_FreeHoriz, mode == 2,
                    MUIA_Scrollgroup_UseWinBorder, mode != 0,
                    MUIA_Scrollgroup_Contents, (IPTR)v, End,
                End), End), End;
    if (!app) { printf("%s: no application\n", name); return; }
    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Window, &w);
    if (w)
        printf("%s: window %dx%d borders l%d t%d r%d b%d root min %dx%d def %dx%d box %dx%d\n",
            name, w->Width, w->Height, w->BorderLeft, w->BorderTop, w->BorderRight,
            w->BorderBottom, _minwidth(root), _minheight(root), _defwidth(root),
            _defheight(root), _width(root), _height(root));
    MUI_DisposeObject(app);
}

int main(void)
{
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    one("none", 0);
    one("right", 1);
    one("both", 2);
    CloseLibrary(MUIMasterBase);
    return 0;
}
