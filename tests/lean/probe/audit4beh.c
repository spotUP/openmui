/* behaviours the 2026-12-24 review could not settle by reading; output to stdout */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/dos.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
static Object *app, *win, *lv, *li, *radio, *str, *str2, *win2, *lv2, *li2;
static char col[3][60] = { "aa", "bb", "cc" };
static LONG calls, notif = -7;
static LONG DispF(struct Hook *h __asm("a0"), char **a __asm("a2"), char *e __asm("a1"))
{ calls++; if (!e) { a[0] = "T1"; a[1] = "T2"; } else { a[0] = col[e[0] - '0']; a[1] = "|x"; } return 0; }
static struct Hook disp = { {0}, (HOOKFUNC)DispF };
static LONG NotF(struct Hook *h __asm("a0"), Object *o __asm("a2"), LONG *p __asm("a1")) { notif = *p; return 0; }
static struct Hook nothook = { {0}, (HOOKFUNC)NotF };
static ULONG G(Object *o, ULONG a) { ULONG v = 0xdead; if (!GetAttr(a, o, &v)) printf("(no) "); return v; }
static void S(Object *o, ULONG a, ULONG v) { SetAttrs(o, a, v, TAG_DONE); }
static void pump(int n) { ULONG s; while (n--) { DoMethod(app, MUIM_Application_NewInput, &s); Delay(5); } }
/* where column 2's bar "|" is: the x of the leftmost lit pixel run cannot be told simply, so the column widths by TestPos */
static LONG colx(Object *l) { struct MUI_List_TestPos_Result r; LONG x; 
  for (x = _mleft(l); x < _mright(l); x++) { r.column = -1; r.entry = -1; DoMethod(l, MUIM_List_TestPos, x, _mtop(l) + 14, &r); if (r.entry >= 0 && r.column == 1) return x - _mleft(l); } return -1; }
int main(void)
{
    static const char *ents[] = { "one", "two", "three", NULL };
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    app = ApplicationObject, MUIA_Application_Base, "BEH", 
      SubWindow, win = WindowObject, MUIA_Window_Title, "beh", MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 20, WindowContents, VGroup,
        Child, lv = ListviewObject, MUIA_Listview_List, li = ListObject, InputListFrame, MUIA_List_Title, TRUE, MUIA_List_Format, ",", MUIA_List_DisplayHook, &disp, MUIA_List_AdjustHeight, TRUE, End, End,
        Child, radio = RadioObject, MUIA_Radio_Entries, ents, End,
        Child, str = StringObject, StringFrame, MUIA_CycleChain, 1, End,
        Child, str2 = StringObject, StringFrame, MUIA_CycleChain, 1, End,
      End, End,
      SubWindow, win2 = WindowObject, MUIA_Window_Title, "beh2", MUIA_Window_LeftEdge, 300, MUIA_Window_TopEdge, 20, WindowContents, VGroup,
        Child, lv2 = ListviewObject, MUIA_Listview_List, li2 = ListObject, InputListFrame, MUIA_List_Format, ",", MUIA_List_DisplayHook, &disp, End, End, End, End,
    End;
    if (!app) return 20;
    DoMethod(li, MUIM_List_InsertSingle, "0", MUIV_List_Insert_Bottom);
    DoMethod(li, MUIM_List_InsertSingle, "1", MUIV_List_Insert_Bottom);
    DoMethod(li, MUIM_List_InsertSingle, "2", MUIV_List_Insert_Bottom);
    DoMethod(li2, MUIM_List_InsertSingle, "0", MUIV_List_Insert_Bottom);
    DoMethod(li2, MUIM_List_InsertSingle, "1", MUIV_List_Insert_Bottom);
    S(win, MUIA_Window_Open, TRUE); pump(5);
    printf("L-1 title+AdjustHeight, 3 entries: Visible %ld, inner height %d, font %d\n", G(li, MUIA_List_Visible), _mheight(li), _font(li)->tf_YSize);
    printf("L-6 listview gets: InsertPosition %lx", G(lv, MUIA_List_InsertPosition));
    printf(" Title %lx", G(lv, MUIA_List_Title)); printf(" DropMark %lx", G(lv, MUIA_List_DropMark));
    printf(" AutoVisible %lx", G(lv, MUIA_List_AutoVisible)); printf(" DragSortable %lx", G(lv, MUIA_List_DragSortable));
    printf(" ShowDropMarks %lx\n", G(lv, MUIA_List_ShowDropMarks));
    DoMethod(radio, MUIM_Notify, MUIA_Radio_Active, MUIV_EveryTime, app, 3, MUIM_CallHook, &nothook, MUIV_TriggerValue);
    S(radio, MUIA_Radio_Active, 1); printf("R-1 set 1: notified %ld", notif); notif = -7;
    S(radio, MUIA_Radio_Active, 1); printf(", again 1: %ld", notif); notif = -7;
    S(radio, MUIA_Radio_Active, 99); printf(", 99: %ld, active %ld\n", notif, G(radio, MUIA_Radio_Active));
    S(win2, MUIA_Window_Open, TRUE); pump(5);
    printf("L-4 column 2 at %ld", colx(li2));
    strcpy(col[0], "a much longer first column"); DoMethod(li2, MUIM_List_Redraw, MUIV_List_Redraw_All); printf(", long and redraw: %ld", colx(li2));
    DoMethod(li2, MUIM_List_Clear); strcpy(col[0], "aa");
    DoMethod(li2, MUIM_List_InsertSingle, "0", MUIV_List_Insert_Bottom);
    DoMethod(li2, MUIM_List_InsertSingle, "1", MUIV_List_Insert_Bottom);
    printf(", clear and short refill: %ld\n", colx(li2));
    S(win2, MUIA_Window_Open, FALSE); pump(2); S(win2, MUIA_Window_Open, TRUE); pump(3);
    printf("L-3 reopened, short: %ld (calls %ld)", colx(li2), calls);
    S(win2, MUIA_Window_Open, FALSE); pump(2); strcpy(col[1], "changed while it was closed"); calls = 0;
    S(win2, MUIA_Window_Open, TRUE); pump(3); printf(", changed while closed: %ld (hook calls %ld)\n", colx(li2), calls);
    /* B2: focus given back */
    ActivateWindow(_window(li)); pump(8); S(win, MUIA_Window_ActiveObject, (ULONG)str); pump(4);
    printf("B2 active %s", (Object *)G(win, MUIA_Window_ActiveObject) == str ? "str" : "other");
    ActivateWindow(_window(li2)); pump(8); printf(", other window: %s", G(win, MUIA_Window_ActiveObject) ? "some" : "none");
    ActivateWindow(_window(li)); pump(8); printf(", back: %s", (Object *)G(win, MUIA_Window_ActiveObject) == str ? "str" : "none/other");
    S(win, MUIA_Window_ActiveObject, MUIV_Window_ActiveObject_None); pump(4); printf(", set None: %lx", G(win, MUIA_Window_ActiveObject));
    ActivateWindow(_window(li2)); pump(8); ActivateWindow(_window(li)); pump(8);
    printf(", away and back: %s\n", (Object *)G(win, MUIA_Window_ActiveObject) == str ? "str" : "none/other");
    S(win, MUIA_Window_Open, FALSE); pump(3); S(win, MUIA_Window_Open, TRUE); pump(5);
    printf("B2 closed with none, reopened: %s\n", (Object *)G(win, MUIA_Window_ActiveObject) == str ? "str" : "none/other");
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); printf("rc=0\n"); return 0;
}
