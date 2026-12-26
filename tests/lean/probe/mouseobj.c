/* mouseobj: MUIA_Window_MouseObject. Moves the pointer over a window's objects itself and prints each notification
 * and get; then the same with the window inactive, and without MUIA_Window_NeedsMouseObject. Output to stdout.
 * Also MUIA_Window_Menu (NoMenu and a NewMenu) and MUIA_Version of built-in objects. ARG: the version to open. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/memory.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#define MUI_OBSOLETE
#include <libraries/mui.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#ifndef MUIA_Window_Menu
#define MUIA_Window_Menu 0x8042db94
#endif
static struct IOStdReq *io; static Object *app, *win, *win2, *ob[8]; static int count;
static const char *names[] = { "root", "text", "group", "button", "rect", "list", "other-window", "window" };
static const char *nm(APTR o) { int i; static char b[16]; if (!o) return "NULL"; for (i = 0; i < 8; i++) if (ob[i] == o) return names[i]; sprintf(b, "%08lx", (ULONG)o); return b; }
static ULONG hf(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1")) { printf("   notify %s\n", nm((APTR)p[0])); count++; return 0; }
static struct Hook hook = { { NULL, NULL }, (HOOKFUNC)hf, NULL, NULL };
static void pump(int ticks) { ULONG s = 0; while (ticks-- > 0) { while (DoMethod(app, MUIM_Application_NewInput, &s), s && (SetSignal(0, 0) & s)) SetSignal(0, s); Delay(1); } }
static void move(struct Screen *s, int x, int y) {
    static struct InputEvent ie; static struct IEPointerPixel pp; memset(&ie, 0, sizeof(ie)); pp.iepp_Screen = s; pp.iepp_Position.X = x; pp.iepp_Position.Y = y;
    ie.ie_Class = IECLASS_NEWPOINTERPOS; ie.ie_SubClass = IESUBCLASS_PIXEL; ie.ie_EventAddress = &pp;
    io->io_Command = IND_WRITEEVENT; io->io_Data = &ie; io->io_Length = sizeof(ie); DoIO((struct IORequest *)io); pump(6); { struct Window *w = NULL; GetAttr(MUIA_Window_Window, win, (ULONG *)&w); printf("   (pointer %d,%d, idcmp %08lx, flags %08lx)\n", s->MouseX, s->MouseY, w->IDCMPFlags, w->Flags); fflush(stdout); } }
static void tour(const char *what) {
    int i; struct Window *w = NULL; APTR mo; GetAttr(MUIA_Window_Window, win, (ULONG *)&w); if (!w) { puts("no window"); return; }
    printf("%s\n", what);
    for (i = 1; i < 6; i++) { if (i == 2) { printf("  gap\n"); move(w->WScreen, w->LeftEdge + _right(ob[1]) + 2, w->TopEdge + _top(ob[1]) + 3); }
        else { printf("  %s\n", names[i]); move(w->WScreen, w->LeftEdge + (_left(ob[i]) + _right(ob[i])) / 2, w->TopEdge + (_top(ob[i]) + _bottom(ob[i])) / 2); }
        mo = (APTR)1; i = i; { ULONG r = GetAttr(MUIA_Window_MouseObject, win, (ULONG *)&mo); printf("   get %ld %s\n", r, r ? nm(mo) : "-"); } }
    printf("  same object again\n"); move(w->WScreen, w->LeftEdge + (_left(ob[5]) + _right(ob[5])) / 2 + 3, w->TopEdge + (_top(ob[5]) + _bottom(ob[5])) / 2);
    printf("  title bar\n"); move(w->WScreen, w->LeftEdge + w->Width / 2, w->TopEdge + 3);
    printf("  text\n"); move(w->WScreen, w->LeftEdge + (_left(ob[1]) + _right(ob[1])) / 2, w->TopEdge + (_top(ob[1]) + _bottom(ob[1])) / 2);
    printf("  outside\n"); move(w->WScreen, 0, 0);
    mo = (APTR)1; GetAttr(MUIA_Window_MouseObject, win, (ULONG *)&mo); printf("   get %s\n", nm(mo)); }
static struct NewMenu nmenu[] = { { NM_TITLE, "Win", 0, 0, 0, 0 }, { NM_ITEM, "One", "1", 0, 0, (APTR)1 }, { NM_END } };
static struct NewMenu amenu[] = { { NM_TITLE, "App", 0, 0, 0, 0 }, { NM_ITEM, "Two", "2", 0, 0, (APTR)2 }, { NM_END } };
int main(int argc, char **argv)
{
    int ver = argc > 1 ? atoi(argv[1]) : 19, k; struct MsgPort *port;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", ver))) { puts("no library"); return 20; }
    printf("muimaster %d.%d\n", MUIMasterBase->lib_Version, MUIMasterBase->lib_Revision);
    fflush(stdout); port = CreateMsgPort(); io = (struct IOStdReq *)CreateIORequest(port, sizeof(*io)); if (OpenDevice("input.device", 0, (struct IORequest *)io, 0)) return 20;
    for (k = 0; k < 2; k++)
    {
        app = ApplicationObject, MUIA_Application_Base, "MOBJ",
            SubWindow, win = WindowObject, MUIA_Window_Title, "mouseobj", MUIA_Window_LeftEdge, 60, MUIA_Window_TopEdge, 60, k ? TAG_IGNORE : MUIA_Window_NeedsMouseObject, TRUE,
              WindowContents, ob[0] = HGroup, GroupSpacing(8), Child, ob[1] = TextObject, TextFrame, MUIA_Text_Contents, "some text", End,
                Child, ob[2] = VGroup, Child, ob[3] = SimpleButton("Button"), Child, ob[4] = RectangleObject, MUIA_FixHeight, 20, End, End,
                Child, ob[5] = ListviewObject, MUIA_Listview_List, ListObject, InputListFrame, End, End, End, End,
            SubWindow, win2 = WindowObject, MUIA_Window_Title, "second", MUIA_Window_LeftEdge, 400, MUIA_Window_TopEdge, 150, WindowContents, VGroup, Child, ob[6] = TextObject, MUIA_Text_Contents, "other", End, End, End, End;
        if (!app) return 20; ob[7] = win;
        DoMethod(win, MUIM_Notify, MUIA_Window_MouseObject, MUIV_EveryTime, app, 3, MUIM_CallHook, &hook, MUIV_TriggerValue);
        SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(10); tour(k ? "without NeedsMouseObject" : "active");
        if (!k) { struct Window *w = NULL; SetAttrs(win2, MUIA_Window_Open, TRUE, TAG_DONE); pump(10); tour("other window active");
            SetAttrs(win2, MUIA_Window_Open, FALSE, TAG_DONE); pump(10); GetAttr(MUIA_Window_Window, win, (ULONG *)&w); ActivateWindow(w); pump(10);
            printf("removed\n"); move(w->WScreen, w->LeftEdge + (_left(ob[1]) + _right(ob[1])) / 2, w->TopEdge + (_top(ob[1]) + _bottom(ob[1])) / 2);
            DoMethod(ob[0], MUIM_Group_InitChange); DoMethod(ob[0], OM_REMMEMBER, ob[1]); DoMethod(ob[0], MUIM_Group_ExitChange); MUI_DisposeObject(ob[1]); ob[1] = NULL; pump(10);
            { APTR mo = (APTR)1; ULONG r = GetAttr(MUIA_Window_MouseObject, win, (ULONG *)&mo); printf("   get %ld %s\n", r, mo == (APTR)1 ? "1" : nm(mo)); }
            SetAttrs(win, MUIA_Window_Open, FALSE, TAG_DONE); { APTR mo = (APTR)1; GetAttr(MUIA_Window_MouseObject, win, (ULONG *)&mo); printf("   closed: get %s\n", mo == (APTR)1 ? "1" : nm(mo)); } }
        MUI_DisposeObject(app);
    }
    for (k = 0; k < 4; k++)
    {
        struct Window *w = NULL; struct Menu *m; ULONG v = 77, r = 77, a, b; Object *t, *strip = (Object *)1;
        app = ApplicationObject, MUIA_Application_Base, "MOBJ", MUIA_Application_Menu, amenu, SubWindow, win = WindowObject, MUIA_Window_Title, "menu",
            k == 1 ? MUIA_Window_Menu : TAG_IGNORE, -1, k == 2 ? MUIA_Window_Menu : TAG_IGNORE, nmenu, k == 3 ? MUIA_Window_Menu : TAG_IGNORE, 0, WindowContents, VGroup, Child, t = TextObject, MUIA_Text_Contents, "x", End, End, End, End;
        if (!app) { puts("no app"); return 20; }
        SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(5); GetAttr(MUIA_Window_Window, win, (ULONG *)&w); m = w ? w->MenuStrip : NULL;
        GetAttr(MUIA_Window_Menustrip, win, (ULONG *)&strip);
        printf("menu %s: %s, RMBTRAP %d, strip %s\n", k == 0 ? "not given" : k == 1 ? "NoMenu" : k == 2 ? "NewMenu" : "NULL", m ? (char *)m->MenuName : "none", !!(w && (w->Flags & WFLG_RMBTRAP)), strip ? "yes" : "NULL");
        if (!k) { Object *os[5]; int i; os[0] = t; os[1] = win; os[2] = app; GetAttr(MUIA_Parent, t, (ULONG *)&os[3]); os[4] = strip;
            for (i = 0; i < 5; i++) { v = r = 77; a = GetAttr(MUIA_Version, os[i], &v); b = GetAttr(MUIA_Revision, os[i], &r); printf("version of object %d: %ld/%ld (results %ld %ld)\n", i, v, r, a, b); } }
        MUI_DisposeObject(app);
    }
    CloseDevice((struct IORequest *)io); CloseLibrary(MUIMasterBase); return 0;
}
