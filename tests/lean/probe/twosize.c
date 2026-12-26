/* twosize: a window whose height follows its page is switched to a small page and, before Intuition or the
 * program's input loop has dealt with that, to a larger one. Counts the pixels that differ from a full redraw
 * (0: all was drawn). ARG: the version to open. */
#include <stdio.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536; static Object *app, *win, *pages, *root;
static UBYTE pix[640 * 256];
static void pump(int ticks) { ULONG s = 0; while (ticks-- > 0) { while (DoMethod(app, MUIM_Application_NewInput, &s), s && (SetSignal(0, 0) & s)) SetSignal(0, s); Delay(1); } }
static void put(int h) { static Object *cur; Object *n = VGroup, Child, RectangleObject, TextFrame, MUIA_FixHeight, h, End, End;
    if (DoMethod(pages, MUIM_Group_InitChange)) { if (cur) { DoMethod(pages, OM_REMMEMBER, cur); MUI_DisposeObject(cur); } DoMethod(pages, OM_ADDMEMBER, cur = n); DoMethod(pages, MUIM_Group_ExitChange); } }
static void check(const char *what, int n)
{
    struct Window *w = NULL; int x, y, bad = 0, first = -1;
    GetAttr(MUIA_Window_Window, win, (ULONG *)&w); if (!w) { printf("%s: closed\n", what); return; }
    for (y = w->BorderTop; y < w->Height - w->BorderBottom; y++) for (x = 0; x < w->Width; x++) pix[y * 640 + x] = ReadPixel(w->RPort, x, y);
    SetAPen(w->RPort, 0); RectFill(w->RPort, w->BorderLeft, w->BorderTop, w->Width - w->BorderRight - 1, w->Height - w->BorderBottom - 1);
    MUI_Redraw(root, MADF_DRAWOBJECT);
    for (y = w->BorderTop; y < w->Height - w->BorderBottom; y++) for (x = 0; x < w->Width; x++) if (pix[y * 640 + x] != ReadPixel(w->RPort, x, y)) { bad++; if (first < 0) first = y; }
    printf("%s %d: %dx%d, %d pixels missing, from line %d\n", what, n, w->Width, w->Height, bad, first); fflush(stdout);
}
int main(int argc, char **argv)
{
    static const int gaps[] = { 0, 1, 2, 3, 5, 10 }; int i, k;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", argc > 1 ? atoi(argv[1]) : 19))) return 20;
    app = ApplicationObject, MUIA_Application_Base, "TWOS", SubWindow, win = WindowObject, MUIA_Window_Title, "twosize", WindowContents,
        root = VGroup, Child, pages = VGroup, End,
            Child, HGroup, Child, SimpleButton("Save"), Child, SimpleButton("Use"), Child, SimpleButton("Cancel"), End, End, End, End;
    if (!app) return 20;
    put(170); SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(20); check("open", 0);
    for (k = 0; k < 2; k++) for (i = 0; i < 6; i++)
    {
        put(170); pump(25);
        put(40); if (k) pump(gaps[i]); else if (gaps[i]) Delay(gaps[i]);
        put(120); pump(25); check(k ? "input" : "delay", gaps[i]);
    }
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
