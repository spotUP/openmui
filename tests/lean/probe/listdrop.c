/* listdrop: a sortable list's drop mark moved over the rows (the drag methods sent directly) and the drag ended without
 * a drop: pixels that differ from a full redraw after each. Then rows inserted above the active one: what each redraw
 * of the list draws (its display hook's calls), and the pixels at the end. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536; static Object *app, *win, *lv, *li;
static UBYTE pix[640 * 256], now[656]; static struct RastPort trp; static int shown;
static ULONG df(struct Hook *h __asm("a0"), char **a __asm("a2"), char *e __asm("a1")) { shown++; a[0] = e ? e : ""; return 0; }
static struct Hook dh = { { NULL, NULL }, (HOOKFUNC)df, NULL, NULL };
static void line(struct Window *w, int y, UBYTE *to) { static UBYTE buf[656]; ReadPixelLine8(w->RPort, 0, y, w->Width, buf, &trp); CopyMem(buf, to, 640); }
static void pump(int t) { ULONG z = 0; while (t--) { DoMethod(app, MUIM_Application_NewInput, &z); if (z) SetSignal(0, z); Delay(1); } }
static void check(const char *what)
{
    struct Window *w = NULL; int x, y, bad = 0, first = -1; GetAttr(MUIA_Window_Window, win, (ULONG *)&w);
    for (y = w->BorderTop; y < w->Height - w->BorderBottom; y++) line(w, y, pix + y * 640);
    MUI_Redraw(lv, MADF_DRAWOBJECT);
    for (y = w->BorderTop; y < w->Height - w->BorderBottom; y++) { line(w, y, now); for (x = 0; x < w->Width; x++) if (pix[y * 640 + x] != now[x]) { bad++; if (first < 0) first = y; } }
    printf("%-34s %d pixels differ, from line %d\n", what, bad, first); fflush(stdout);
}
int main(int argc, char **argv)
{
    static char *e[] = { "||||||||||", "Alpha |", "Beta |", "Gamma |", "Delta |", "Epsilon |", NULL }; struct Window *w = NULL; int i, y0;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 11))) return 20;
    app = ApplicationObject, MUIA_Application_Base, "LIDR", SubWindow, win = WindowObject, MUIA_Window_Title, "listdrop", MUIA_Window_Width, 260, MUIA_Window_Height, 120, WindowContents, VGroup,
        Child, lv = ListviewObject, MUIA_Listview_DragType, 1, MUIA_Listview_List, li = ListObject, InputListFrame, MUIA_List_DisplayHook, &dh, MUIA_List_SourceArray, e, MUIA_List_DragSortable, TRUE, MUIA_List_Active, 2, End, End, End, End, End;
    if (!app) return 20;
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(10); GetAttr(MUIA_Window_Window, win, (ULONG *)&w); if (!w) return 20;
    trp = *w->RPort; trp.Layer = NULL; trp.BitMap = AllocBitMap(640, 1, 8, 0, NULL); y0 = _mtop(li);
    check("open"); if (argc > 1) { ULONG a, was = 2; int t; for (t = 0; t < 1000; t++) { pump(1); GetAttr(MUIA_List_Active, li, &a); if (a != was) { printf("drag of row %ld: %ld\n", a, DoMethod(li, MUIM_DoDrag, 40, 28, 0)); SetAttrs(li, MUIA_List_Active, 2, TAG_DONE); pump(100); SetAttrs(li, MUIA_List_Active, 2, TAG_DONE); } } check("after a drag by hand"); goto end; }   /* (a row taken by tests/lean/mdrag.c) */
    DoMethod(li, MUIM_DragBegin, li);
    for (i = 0; i < 6; i++) { int r = DoMethod(li, MUIM_DragReport, li, _mleft(li) + 20, y0 + 8 * i + 2, 0); if (r == MUIV_DragReport_Refresh) DoMethod(li, MUIM_DragReport, li, _mleft(li) + 20, y0 + 8 * i + 2, 1); }
    DoMethod(li, MUIM_DragFinish, li); check("mark moved down, drag ended");
    DoMethod(li, MUIM_DragBegin, li);
    for (i = 1; i < 3; i++) { int r = DoMethod(li, MUIM_DragReport, li, _mleft(li) + 20, y0 + 8 * i + 2, 0); if (r == MUIV_DragReport_Refresh) DoMethod(li, MUIM_DragReport, li, _mleft(li) + 20, y0 + 8 * i + 2, 1); }
    DoMethod(li, MUIM_DragFinish, li); check("mark in the rows, drag ended");
    shown = 0; DoMethod(li, MUIM_List_InsertSingle, "new above", 1); { ULONG a; GetAttr(MUIA_List_Active, li, &a); printf("insert above the active: %d rows drawn, active %ld\n", shown, a); } check("insert above the active");
    shown = 0; DoMethod(li, MUIM_List_InsertSingle, "new at active", 3); { ULONG a; GetAttr(MUIA_List_Active, li, &a); printf("insert at the active: %d rows drawn, active %ld\n", shown, a); } check("insert at the active");
    shown = 0; DoMethod(li, MUIM_List_InsertSingle, "new top", 0); { ULONG a; GetAttr(MUIA_List_Active, li, &a); printf("insert at the top: %d rows drawn, active %ld\n", shown, a); } check("insert at the top");
end:
    FreeBitMap(trp.BitMap); MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
