/* audit2probe CASE: one case of the 2026-11-27 audit's second fix round (branch audit2,
 * docs/lean/audit-2026-11-27.md), run on OpenMUI before and after. Prints "CASE: ..." lines.
 *   rows       RowGroup(1) with one child, a second added while open: beside it? (#54)
 *   page       a page group given ActivePage 2 before its Child tags (#60)
 *   numeric    Increase/Decrease near the LONG limits saturate, not wrap (#42)
 *   lvcompare  MUIM_List_Compare sent to a Listview: the List's answer (#38)
 *   sleep      a window put to sleep, closed and opened again: asleep, size locked (#61)
 *   paste      a String accepting digits, the clipboard "12ab34": the runner presses
 *              Amiga-V within 6 s (#43, #89)
 *   slider     a Slider 0..9 whose Max becomes 1000000 while open: for a grab (#41)
 *   floattext  a Floattext window to resize from outside: for a grab (#80: the change
 *              was tried and taken back, the case stays)
 *   register   a Register group switched to its second page: for a grab (#94)
 *   popup      MUIM_Menustrip_Popup at a button: the runner clicks "Second" or presses Esc;
 *              prints the item's UserData and the CPU's idle loops meanwhile (#83)
 * Build: m68k-amigaos-gcc -Os -m68000 -noixemul -s -I<build>/SDK/include -o audit2probe audit2probe.c -lmui -lamiga */
#include <libraries/mui.h>
#include <libraries/iffparse.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/iffparse.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

#ifndef IPTR
#define IPTR ULONG
#endif
struct Library *MUIMasterBase, *IFFParseBase;

static Object *app_with(Object *contents, Object **win)
{
    return ApplicationObject, MUIA_Application_Title, (IPTR)"Audit2Probe",
        MUIA_Application_Base, (IPTR)"AUDIT2PROBE",
        SubWindow, (IPTR)(*win = WindowObject, MUIA_Window_Title, (IPTR)"Audit2Probe",
            MUIA_Window_ID, 0, WindowContents, (IPTR)contents, End), End;
}

/* the application's input for ticks/50 s */
static void run(Object *app, LONG ticks)
{
    struct DateStamp a, b;
    ULONG sigs = 0;
    DateStamp(&a);
    for (;;) {
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        DateStamp(&b);
        if ((b.ds_Minute - a.ds_Minute) * 3000 + b.ds_Tick - a.ds_Tick >= ticks)
            break;
        Delay(1);
        sigs = 0;
    }
}

static LONG xget(Object *o, ULONG attr)
{
    IPTR v = 0;
    get(o, attr, &v);
    return (LONG)v;
}

static void case_rows(void)
{
    Object *app, *win, *g, *a, *b;
    g = GroupObject, MUIA_Group_Rows, 1,
        Child, (IPTR)(a = TextObject, TextFrame, MUIA_Text_Contents, (IPTR)"first", End),
        End;
    app = app_with(g, &win);
    if (!app) { printf("rows: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    run(app, 25);
    b = TextObject, TextFrame, MUIA_Text_Contents, (IPTR)"second", End;
    DoMethod(g, MUIM_Group_InitChange);
    DoMethod(g, OM_ADDMEMBER, (IPTR)b);
    DoMethod(g, MUIM_Group_ExitChange);
    run(app, 25);
    printf("rows: first at %ld,%ld second at %ld,%ld: %s\n",
        xget(a, MUIA_LeftEdge), xget(a, MUIA_TopEdge),
        xget(b, MUIA_LeftEdge), xget(b, MUIA_TopEdge),
        xget(a, MUIA_TopEdge) == xget(b, MUIA_TopEdge) ? "one row" : "one column");
    MUI_DisposeObject(app);
}

static void case_page(void)
{
    Object *g = PageGroup, MUIA_Group_ActivePage, 2,
        Child, (IPTR)TextObject, MUIA_Text_Contents, (IPTR)"0", End,
        Child, (IPTR)TextObject, MUIA_Text_Contents, (IPTR)"1", End,
        Child, (IPTR)TextObject, MUIA_Text_Contents, (IPTR)"2", End,
        End;
    if (!g) { printf("page: no object\n"); return; }
    printf("page: ActivePage %ld (given 2)\n", xget(g, MUIA_Group_ActivePage));
    MUI_DisposeObject(g);
}

static void case_numeric(void)
{
    Object *n = SliderObject, MUIA_Numeric_Min, 0x7fffff00,
        MUIA_Numeric_Max, 0x7fffffff, MUIA_Numeric_Value, 0x7ffffffa, End;
    if (!n) { printf("numeric: no object\n"); return; }
    DoMethod(n, MUIM_Numeric_Increase, 100);
    printf("numeric: Increase 100 from 0x7ffffffa: 0x%08lx (Max 0x7fffffff)\n",
        (unsigned long)xget(n, MUIA_Numeric_Value));
    SetAttrs(n, MUIA_Numeric_Min, 0x80000000, MUIA_Numeric_Max, 0x800000ff,
        MUIA_Numeric_Value, 0x80000005, TAG_DONE);
    DoMethod(n, MUIM_Numeric_Decrease, 100);
    printf("numeric: Decrease 100 from 0x80000005: 0x%08lx (Min 0x80000000)\n",
        (unsigned long)xget(n, MUIA_Numeric_Value));
    MUI_DisposeObject(n);
}

static void case_lvcompare(void)
{
    Object *lv = ListviewObject, MUIA_Listview_List, (IPTR)(ListObject,
        MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String, End), End;
    if (!lv) { printf("lvcompare: no object\n"); return; }
    printf("lvcompare: Compare(\"apple\", \"pear\") on the Listview: %ld\n",
        (long)DoMethod(lv, MUIM_List_Compare, (IPTR)"apple", (IPTR)"pear", 0, 0));
    MUI_DisposeObject(lv);
}

static void case_sleep(void)
{
    Object *app, *win;
    struct Window *w = NULL;
    app = app_with(VGroup, Child, (IPTR)SimpleButton("Button"), End, &win);
    if (!app) { printf("sleep: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    run(app, 10);
    set(win, MUIA_Window_Sleep, TRUE);
    set(win, MUIA_Window_Open, FALSE);
    set(win, MUIA_Window_Open, TRUE);
    run(app, 10);
    get(win, MUIA_Window_Window, &w);
    if (w)
        printf("sleep: reopened, Sleep %ld, size %dx%d, limits %dx%d-%dx%d: %s\n",
            xget(win, MUIA_Window_Sleep), w->Width, w->Height, w->MinWidth,
            w->MinHeight, w->MaxWidth, w->MaxHeight,
            w->MinWidth == w->Width && w->MaxWidth == w->Width
            && w->MinHeight == w->Height && w->MaxHeight == w->Height
            ? "locked" : "not locked");
    else
        printf("sleep: reopened, no window\n");
    set(win, MUIA_Window_Sleep, FALSE);
    run(app, 10);
    if (w)
        printf("sleep: awake, limits %dx%d-%dx%d\n", w->MinWidth, w->MinHeight,
            w->MaxWidth, w->MaxHeight);
    MUI_DisposeObject(app);
}

static void clip_write(const char *text)
{
    struct IFFHandle *iff;
    if (!(IFFParseBase = OpenLibrary("iffparse.library", 37))) return;
    if ((iff = AllocIFF())) {
        if ((iff->iff_Stream = (ULONG)OpenClipboard(0))) {
            InitIFFasClip(iff);
            if (!OpenIFF(iff, IFFF_WRITE)) {
                PushChunk(iff, MAKE_ID('F','T','X','T'), ID_FORM, IFFSIZE_UNKNOWN);
                PushChunk(iff, 0, MAKE_ID('C','H','R','S'), IFFSIZE_UNKNOWN);
                WriteChunkBytes(iff, (APTR)text, strlen(text));
                PopChunk(iff);
                PopChunk(iff);
                CloseIFF(iff);
            }
            CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
        }
        FreeIFF(iff);
    }
    CloseLibrary(IFFParseBase);
}

static void case_paste(void)
{
    Object *app, *win, *s;
    clip_write("12ab34\nxyz");
    s = StringObject, StringFrame, MUIA_String_Accept, (IPTR)"0123456789",
        MUIA_String_MaxLen, 40, End;
    app = app_with(VGroup, Child, (IPTR)s, End, &win);
    if (!app) { printf("paste: no application\n"); return; }
    set(win, MUIA_Window_ActiveObject, (IPTR)s);
    set(win, MUIA_Window_Open, TRUE);
    printf("paste: ready\n");
    fflush(stdout);
    run(app, 300);
    printf("paste: contents \"%s\" (digits only: \"1234\")\n",
        (char *)xget(s, MUIA_String_Contents));
    MUI_DisposeObject(app);
}

static void case_slider(void)
{
    Object *app, *win, *sl;
    sl = SliderObject, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 9,
        MUIA_Numeric_Value, 5, End;
    app = app_with(VGroup, Child, (IPTR)sl, Child, (IPTR)HSpace(300), End, &win);
    if (!app) { printf("slider: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    run(app, 25);
    SetAttrs(sl, MUIA_Numeric_Max, 1000000, MUIA_Numeric_Value, 999999, TAG_DONE);
    printf("slider: Max 1000000 set\n");
    fflush(stdout);
    run(app, 250);
    MUI_DisposeObject(app);
}

static const char ftext[] =
    "OpenMUI sets a Floattext's lines again when its width changes. Before, the old "
    "lines were drawn at the new width first and then everything again. This text is "
    "long enough to wrap into several lines at any width the window takes.";

static void case_floattext(void)
{
    Object *app, *win;
    app = app_with(VGroup, Child, (IPTR)ListviewObject, MUIA_Listview_Input, FALSE,
        MUIA_Listview_List, (IPTR)(FloattextObject, ReadListFrame,
            MUIA_Floattext_Text, (IPTR)ftext, End), End, End, &win);
    if (!app) { printf("floattext: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    printf("floattext: open\n");
    fflush(stdout);
    run(app, 500);
    MUI_DisposeObject(app);
}

static const char *pages[] = { "First", "Second", NULL };

static void case_register(void)
{
    Object *app, *win, *reg;
    reg = RegisterGroup(pages),
        Child, (IPTR)VGroup, Child, (IPTR)SimpleButton("Page one"), End,
        Child, (IPTR)VGroup, Child, (IPTR)SimpleButton("Page two"),
            Child, (IPTR)SimpleButton("More"), End,
        End;
    app = app_with(reg, &win);
    if (!app) { printf("register: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    run(app, 50);
    set(reg, MUIA_Group_ActivePage, 1);
    printf("register: page %ld\n", xget(reg, MUIA_Group_ActivePage));
    fflush(stdout);
    run(app, 250);
    MUI_DisposeObject(app);
}

/* a task at the lowest priority counting while the popup is open: the
 * popup's loop polling at 50 Hz takes CPU time from it */
static volatile ULONG idle_count, idle_stop;
static void idle_task(void)
{
    while (!idle_stop)
        idle_count++;
    idle_stop = 2;
    Wait(0);
}

static void case_popup(void)
{
    Object *app, *win, *b, *strip;
    struct Task *t;
    IPTR r;
    strip = MenustripObject,
        Child, (IPTR)MenuObjectT("Popup"),
            Child, (IPTR)MenuitemObject, MUIA_Menuitem_Title, (IPTR)"First",
                MUIA_UserData, 1, End,
            Child, (IPTR)MenuitemObject, MUIA_Menuitem_Title, (IPTR)"Second",
                MUIA_UserData, 2, End,
        End, End;
    b = SimpleButton("Button");
    app = app_with(VGroup, Child, (IPTR)b, Child, (IPTR)HSpace(120), End, &win);
    if (!app || !strip) { printf("popup: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    run(app, 25);
    t = CreateTask("audit2idle", -120, (APTR)idle_task, 4096);
    printf("popup: open\n");
    fflush(stdout);
    r = DoMethod(strip, MUIM_Menustrip_Popup, (IPTR)b, 0, 10, 10);
    idle_stop = 1;
    while (idle_stop != 2) Delay(1);
    if (t) { Forbid(); RemTask(t); Permit(); }
    printf("popup: returned %ld, idle loops %lu\n", (long)r, (unsigned long)idle_count);
    MUI_DisposeObject(app);
    MUI_DisposeObject(strip);
}

int main(int argc, char **argv)
{
    const char *c = argc > 1 ? argv[1] : "";
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) {
        printf("no muimaster.library\n");
        return 20;
    }
    if (!strcmp(c, "rows")) case_rows();
    else if (!strcmp(c, "page")) case_page();
    else if (!strcmp(c, "numeric")) case_numeric();
    else if (!strcmp(c, "lvcompare")) case_lvcompare();
    else if (!strcmp(c, "sleep")) case_sleep();
    else if (!strcmp(c, "paste")) case_paste();
    else if (!strcmp(c, "slider")) case_slider();
    else if (!strcmp(c, "floattext")) case_floattext();
    else if (!strcmp(c, "register")) case_register();
    else if (!strcmp(c, "popup")) case_popup();
    else printf("audit2probe: unknown case \"%s\"\n", c);
    CloseLibrary(MUIMasterBase);
    return 0;
}
