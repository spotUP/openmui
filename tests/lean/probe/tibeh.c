/* tibeh: how a Textinput behaves: cursor and top line after new, set, inserted and appended text, MaxLen and AutoExpand,
 * word wrap while characters come in, what Return does, notifications, \r. ARG "stay": the window stays 20 s. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define TI(x) (((TAG_USER) | ((1307 << 16) + 0x712)) + (x))
static Object *app, *win, *m, *s, *a, *ro, *ac; static int nc, nk;
static ULONG cf(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1")) { if (p[0]) nk++; else nc++; return 0; }
static struct Hook hook = { { NULL, NULL }, (HOOKFUNC)cf, NULL, NULL };
static void show(const char *w, Object *o) { ULONG c = 0, p = 77, t = 77, l = 77, b = 77, e = 77, ms = 77, ed = 77; char *x; GetAttr(TI(104), o, &c); GetAttr(TI(127), o, &p); GetAttr(TI(151), o, &t); GetAttr(TI(129), o, &l); GetAttr(TI(101), o, &b); GetAttr(TI(103), o, &e); GetAttr(TI(130), o, &ed); GetAttr(TI(124), o, &ms); x = (char *)c;
    printf("%-34s cursor %ld top %ld lines %ld maxlen %ld expand %ld editable %ld changed %ld, contents %d, acks %d, len %d \"", w, p, t, l, b, e, ed, ms, nc, nk, x ? (int)strlen(x) : -1); if (x) { int i, n = strlen(x); for (i = n > 60 ? n - 60 : 0; i < n; i++) if (x[i] == '\n') printf("|"); else if (x[i] == '\r') printf("<CR>"); else putchar(x[i]); } printf("\"\n"); fflush(stdout); nc = nk = 0; }
static void ty(Object *o, const char *t) { while (*t) DoMethod(o, TI(47), (ULONG)(UBYTE)*t++, 0); }
static void pump(int n) { ULONG z = 0; while (n--) { DoMethod(app, MUIM_Application_NewInput, &z); if (z) SetSignal(0, z); Delay(1); } }
int main(int argc, char **argv)
{
    static char big[400]; int i;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    app = ApplicationObject, MUIA_Application_Base, "TIBE", SubWindow, win = WindowObject, MUIA_Window_Title, "tibeh", MUIA_Window_Width, 420, MUIA_Window_Height, 200, WindowContents, VGroup,
        Child, m = MUI_NewObject("Textinputscroll.mcc", StringFrame, TI(100), 1, TI(104), "one\ntwo\nthree\nfour\nfive\nsix\nseven", TAG_DONE),
        Child, ro = MUI_NewObject("Textinputscroll.mcc", TextFrame, TI(100), 1, TI(136), 1, TI(104), "one\ntwo\nthree\nfour\nfive\nsix\nseven", TAG_DONE),
        Child, s = MUI_NewObject("Textinput.mcc", StringFrame, TI(104), "single", TAG_DONE), Child, a = MUI_NewObject("Textinput.mcc", StringFrame, TI(100), 1, TI(103), 1, TI(101), 40, TAG_DONE),
        Child, ac = MUI_NewObject("Textinput.mcc", StringFrame, TI(101), 10, TI(119), 1, TI(120), 5, TI(121), 50, TAG_DONE), End, End, End;
    if (!app) { puts("no app"); return 20; }
    show("closed multi", m); show("closed single", s);
    DoMethod(m, MUIM_Notify, TI(104), MUIV_EveryTime, app, 3, MUIM_CallHook, &hook, 0); DoMethod(m, MUIM_Notify, TI(113), MUIV_EveryTime, app, 3, MUIM_CallHook, &hook, 1);
    DoMethod(s, MUIM_Notify, TI(104), MUIV_EveryTime, app, 3, MUIM_CallHook, &hook, 0); DoMethod(s, MUIM_Notify, TI(113), MUIV_EveryTime, app, 3, MUIM_CallHook, &hook, 1);
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(5); show("open multi", m); show("open ro", ro);
    SetAttrs(m, TI(104), "a\nb\nc\nd\ne\nf\ng\nh\ni\nj\nk\nl", TAG_DONE); show("multi set 12 lines", m); SetAttrs(ro, TI(104), "a\nb\nc\nd\ne\nf\ng\nh\ni\nj\nk\nl", TAG_DONE); show("ro set 12 lines", ro);
    DoMethod(m, TI(22), "INS", -1); show("multi InsertText -1", m); DoMethod(m, TI(22), "xyz\nq", 5); show("multi InsertText 5", m); DoMethod(m, TI(15), "\nappended", 9); show("multi AppendText", m); DoMethod(ro, TI(15), "\nappended", 9); show("ro AppendText", ro); DoMethod(ro, TI(22), "INS", 3); show("ro InsertText", ro);
    SetAttrs(m, TI(127), 2, TAG_DONE); show("multi CursorPos 2", m); SetAttrs(m, TI(151), 5, TAG_DONE); show("multi TopLine 5", m);
    SetAttrs(m, TI(104), "with\r\nreturns\r\n", TAG_DONE); show("multi set CR LF", m);
    SetAttrs(m, TI(104), "", TAG_DONE); show("multi set empty", m); ty(m, "the quick brown fox jumps over the lazy dog and then it goes on to jump over another dog"); show("multi typed 87, wrap 70", m); ty(m, "\nshort"); show("multi typed newline", m);
    SetAttrs(m, TI(104), "", TI(118), 20, TAG_DONE); ty(m, "abcdefghijklmnopqrstuvwxyz no space"); show("wrap 20, one long word", m); SetAttrs(m, TI(104), "", TAG_DONE); ty(m, "> quoted text that is long enough"); show("wrap 20, quoted", m); SetAttrs(m, TI(104), "", TI(118), 0, TAG_DONE); ty(m, "no wrap here at all because it is off, really off, yes it is, quite off indeed, so there"); show("wrap 0", m);
    SetAttrs(m, TI(104), "", TI(118), 20, TAG_DONE); DoMethod(m, TI(22), "inserted text that is long enough to wrap", -1); show("wrap 20, InsertText", m);
    ty(s, "X"); show("single typed", s); ty(s, "\n"); show("single newline typed", s); SetAttrs(s, TI(104), "a\nb", TAG_DONE); show("single set with newline", s); DoMethod(s, TI(20), NULL); show("single Acknowledge method", s);
    for (i = 0; i < 300; i++) big[i] = i % 30 == 29 ? '\n' : 'a' + i % 26; SetAttrs(a, TI(104), big, TAG_DONE); show("AutoExpand, MaxLen 40, set 300", a); ty(a, "more"); show("  typed 4", a); DoMethod(a, TI(22), big, -1); show("  inserted 300", a);
    SetAttrs(s, TI(104), big, TAG_DONE); show("single set 300 (MaxLen 79)", s);
    ty(ac, "a12x"); show("numeric typed a12x", ac); SetAttrs(ac, TI(114), 99, TAG_DONE); show("numeric set 99 (5..50)", ac);
    if (argc > 1) { SetAttrs(m, TI(104), "a\nb\nc\nd\ne\nf\ng\nh\ni\nj\nk\nl", TAG_DONE); pump(1000); }
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
