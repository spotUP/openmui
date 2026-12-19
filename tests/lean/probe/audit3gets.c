/* audit3gets: what MUI 3.8 answers for the 2026-12-18 audit's items 12, 13,
 * 15, 16, 28-33 (docs/lean/audit-2026-12-18.md); no interaction. Run:
 * PROBE_LIBS=-lmui PROBE_CFLAGS="-I$PWD/build/muimaster/include
 * -I$PWD/workbench/libs/muimaster/include -DMUI_OBSOLETE"
 * tests/lean/scripts/probe.sh tests/lean/probe/audit3gets.c a1200-31-mui38 PORT */
#include <libraries/mui.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>

#ifndef MUIA_Gauge_InfoRate
#define MUIA_Gauge_InfoRate 0x804253c8
#endif
#ifndef MUIM_Dataspace_Merge
#define MUIM_Dataspace_Merge 0x80423e2b
#endif

struct Library *MUIMasterBase;
static LONG got0, got1, calls;

static ULONG hookfn(struct Hook *h __asm("a0"), Object *o __asm("a2"), LONG *m __asm("a1"))
{
    got0 = m[0]; got1 = m[1]; calls++;
    return 0;
}
static struct Hook hook = { {0}, (ULONG (*)())hookfn };

static IPTR g(Object *o, ULONG a) { IPTR v = 0xdeadbeef; get(o, a, &v); return v; }
static void pr(const char *s, Object *o, ULONG a) { IPTR v = 0xdeadbeef; ULONG r = get(o, a, &v); printf("%-34s get=%lu v=%ld (0x%lx)\n", s, (unsigned long)r, (long)v, (unsigned long)v); }

static const char *ents[] = { "a", "b", NULL };
static struct NewMenu nm[] = {
    { NM_TITLE, "Proj", 0,0,0,0 },
    { NM_ITEM, "X\0Xtitle", 0,0,0,(APTR)7 },
    { NM_ITEM, "Plain", "P",0,0,(APTR)8 },
    { NM_END, 0,0,0,0,0 } };

int main(void)
{
    Object *app, *win, *txt, *sl, *prop, *gauge, *ds1, *ds2, *strip, *num, *o;
    LONG r;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Prb1", MUIA_Application_Base, (IPTR)"PRB1",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Prb1", MUIA_Window_ID, 0,
            WindowContents, VGroup,
                Child, (IPTR)(txt = TextObject, MUIA_Text_Contents, (IPTR)"t", End),
                Child, (IPTR)(sl = SliderObject, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 10, MUIA_Numeric_Value, 5, End),
                Child, (IPTR)(prop = PropObject, MUIA_Prop_Entries, 5, MUIA_Prop_Visible, 12, MUIA_Prop_First, 0, End),
                Child, (IPTR)(gauge = GaugeObject, MUIA_Gauge_Horiz, TRUE, End),
            End, End),
        End;
    if (!app) { printf("no app\n"); return 20; }

    /* #16 */
    DoMethod(txt, MUIM_Notify, MUIA_Selected, TRUE, (IPTR)txt, 4, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue, MUIV_NotTriggerValue);
    set(txt, MUIA_Selected, TRUE);
    printf("#16 fixed TRUE notify: calls %ld args %ld %ld (0x%lx)\n", calls, got0, got1, (unsigned long)got0);
    calls = 0;
    DoMethod(sl, MUIM_Notify, MUIA_Numeric_Value, 7, (IPTR)sl, 4, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue, MUIV_NotTriggerValue);
    set(sl, MUIA_Numeric_Value, 7);
    printf("#16 fixed 7 notify: calls %ld args %ld %ld (0x%lx)\n", calls, got0, got1, (unsigned long)got0);
    calls = 0;
    DoMethod(txt, MUIM_Notify, MUIA_Disabled, FALSE, (IPTR)txt, 4, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue, MUIV_NotTriggerValue);
    set(txt, MUIA_Disabled, TRUE); set(txt, MUIA_Disabled, FALSE);
    printf("#16 fixed FALSE notify: calls %ld args %ld %ld (0x%lx)\n", calls, got0, got1, (unsigned long)got0);

    /* #28, #29 */
    pr("#28 Window_MenuAction initial", win, MUIA_Window_MenuAction);
    set(win, MUIA_Window_MenuAction, 42);
    pr("#28 Window_MenuAction after set 42", win, MUIA_Window_MenuAction);
    pr("#28 App_MenuAction", app, MUIA_Application_MenuAction);
    pr("#29 App_MenuHelp", app, MUIA_Application_MenuHelp);

    /* #30 */
    pr("#30 Gauge_InfoRate initial", gauge, MUIA_Gauge_InfoRate);
    set(gauge, MUIA_Gauge_InfoRate, 10);
    pr("#30 Gauge_InfoRate after set 10", gauge, MUIA_Gauge_InfoRate);

    /* #31 */
    ds1 = MUI_NewObject(MUIC_Dataspace, TAG_DONE);
    ds2 = MUI_NewObject(MUIC_Dataspace, TAG_DONE);
    if (ds1 && ds2) {
        static char a[] = "one", b[] = "two", c[] = "ONE";
        char *f;
        DoMethod(ds1, MUIM_Dataspace_Add, (IPTR)a, 4, 1);
        DoMethod(ds2, MUIM_Dataspace_Add, (IPTR)b, 4, 2);
        DoMethod(ds2, MUIM_Dataspace_Add, (IPTR)c, 4, 1);
        r = DoMethod(ds1, MUIM_Dataspace_Merge, (IPTR)ds2);
        printf("#31 Merge returned %ld\n", (long)r);
        f = (char *)DoMethod(ds1, MUIM_Dataspace_Find, 2);
        printf("#31 ds1 find 2: %s\n", f ? f : "(null)");
        f = (char *)DoMethod(ds1, MUIM_Dataspace_Find, 1);
        printf("#31 ds1 find 1: %s\n", f ? f : "(null)");
        f = (char *)DoMethod(ds2, MUIM_Dataspace_Find, 2);
        printf("#31 ds2 find 2 after: %s\n", f ? f : "(null)");
        MUI_DisposeObject(ds1); MUI_DisposeObject(ds2);
    }

    /* #32 */
    o = MUI_MakeObject(MUIO_Button, (IPTR)"b"); pr("#32 Button CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_Checkmark, (IPTR)"c"); pr("#32 Checkmark CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_Cycle, (IPTR)"c", (IPTR)ents); pr("#32 Cycle CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_Radio, (IPTR)"r", (IPTR)ents); pr("#32 Radio CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_Slider, (IPTR)"s", 0, 10); pr("#32 Slider CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_String, (IPTR)"s", 20); pr("#32 String CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_NumericButton, (IPTR)"n", 0, 10, (IPTR)"%ld"); pr("#32 NumericButton CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_PopButton, (IPTR)MUII_PopUp); pr("#32 PopButton CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_Label, (IPTR)"l", 0); pr("#32 Label CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);
    o = SliderObject, End; pr("#32 plain Slider CycleChain", o, MUIA_CycleChain); MUI_DisposeObject(o);

    /* #13 */
    strip = MUI_MakeObject(MUIO_MenustripNM, (IPTR)nm, MUIO_MenustripNM_CommandKeyCheck);
    if (strip) {
        Object *it = (Object *)DoMethod(strip, MUIM_FindUData, 7);
        IPTR t = 0, k = 0;
        if (it) { get(it, MUIA_Menuitem_Title, &t); get(it, MUIA_Menuitem_Shortcut, &k);
            printf("#13 item title '%s' shortcut '%s'\n", t ? (char *)t : "(null)", k ? (char *)k : "(null)"); }
        else printf("#13 no item\n");
        MUI_DisposeObject(strip);
    }

    /* #33 */
    num = SliderObject, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 10, MUIA_Numeric_Value, 5, End;
    DoMethod(num, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)num, 4, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue, 0);
    calls = 0; got0 = -1;
    SetAttrs(num, MUIA_Numeric_Value, 50, MUIA_Numeric_Max, 100, TAG_DONE);
    printf("#33 Value 50 then Max 100: value %ld, calls %ld got %ld\n", (long)g(num, MUIA_Numeric_Value), calls, got0);
    calls = 0; got0 = -1;
    SetAttrs(num, MUIA_Numeric_Max, 200, MUIA_Numeric_Value, 150, TAG_DONE);
    printf("#33 Max 200 then Value 150: value %ld, calls %ld got %ld\n", (long)g(num, MUIA_Numeric_Value), calls, got0);
    calls = 0; got0 = -1;
    set(num, MUIA_Numeric_Max, 20);
    printf("#33 Max 20 (value was 150): value %ld, calls %ld got %ld\n", (long)g(num, MUIA_Numeric_Value), calls, got0);
    calls = 0; got0 = -1;
    SetAttrs(num, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 100, MUIA_Numeric_Value, 3, TAG_DONE);
    calls = 0; got0 = -1;
    set(num, MUIA_Numeric_Min, 10);
    printf("#33 Min 10 (value was 3): value %ld, calls %ld got %ld\n", (long)g(num, MUIA_Numeric_Value), calls, got0);
    calls = 0; got0 = -1;
    SetAttrs(num, MUIA_Numeric_Value, 0, MUIA_Numeric_Min, 0, TAG_DONE);
    printf("#33 Value 0 then Min 0 (min was 10): value %ld, calls %ld got %ld\n", (long)g(num, MUIA_Numeric_Value), calls, got0);
    MUI_DisposeObject(num);

    /* #12 */
    calls = 0; got0 = -99;
    DoMethod(prop, MUIM_Notify, MUIA_Prop_First, MUIV_EveryTime, (IPTR)prop, 4, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue, 0);
    DoMethod(prop, MUIM_Prop_Increase, 1);
    printf("#12 Prop Increase vis>ent: first %ld, calls %ld got %ld\n", (long)g(prop, MUIA_Prop_First), calls, got0);

    /* #15 */
    calls = 0; got0 = -99;
    DoMethod(win, MUIM_Notify, MUIA_Window_Open, MUIV_EveryTime, (IPTR)win, 4, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue, 0);
    set(win, MUIA_Window_Open, TRUE);
    printf("#15 open: calls %ld got %ld\n", calls, got0);
    calls = 0; got0 = -99;
    set(app, MUIA_Application_Iconified, TRUE);
    printf("#15 iconified %ld: calls %ld got %ld; get Open %ld\n", (long)g(app, MUIA_Application_Iconified), calls, got0, (long)g(win, MUIA_Window_Open));
    calls = 0; got0 = -99;
    set(app, MUIA_Application_Iconified, FALSE);
    printf("#15 uniconified: calls %ld got %ld; get Open %ld\n", calls, got0, (long)g(win, MUIA_Window_Open));
    calls = 0; got0 = -99;
    set(win, MUIA_Window_Open, FALSE);
    set(app, MUIA_Application_Iconified, TRUE);
    printf("#15 closed+iconified: calls %ld got %ld; get Open %ld\n", calls, got0, (long)g(win, MUIA_Window_Open));
    calls = 0; got0 = -99;
    set(win, MUIA_Window_Open, TRUE);
    printf("#15 set Open TRUE while iconified: calls %ld got %ld; get Open %ld\n", calls, got0, (long)g(win, MUIA_Window_Open));
    calls = 0; got0 = -99;
    set(app, MUIA_Application_Iconified, FALSE);
    printf("#15 uniconified: calls %ld got %ld; get Open %ld\n", calls, got0, (long)g(win, MUIA_Window_Open));

    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    printf("done\n");
    return 0;
}
