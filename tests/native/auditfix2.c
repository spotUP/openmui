/* auditfix2: the 1.1b5 audit's lower-severity fixes
 * (docs/lean/audit-2026-12-18.md, #10-#33) that a program can check:
 * #10 InputBuffered calls signal input handlers as signalled, #12 Prop_Increase with
 * Visible > Entries, #13 MenustripNM's CommandKeyCheck, #28 get
 * Window_MenuAction, #29 Application_MenuHelp (gettable, WA_MenuHelp),
 * #31 Dataspace_Merge, #32 MUIO objects outside the cycle chain, #33 a
 * Min/Max that moves Value notifies it. Each expected value is MUI 3.8's
 * (probed on a1200-31-mui38), except #13's title, which MUI 3.8 keeps raw
 * ("X") and splits when it builds the menu (shown "Xtitle", key X).
 *
 * Build: m68k-amigaos-gcc -m68000 -noixemul -Os -DMUI_OBSOLETE \
 *   -I$BUILD/include -Iworkbench/libs/muimaster/include \
 *   tests/native/auditfix2.c -o auditfix2 -lmui -lamiga
 * Run it: prints one line per check and "all ok"; returns 10 on a failure.
 * No interaction. 1.1b5 fails 18 of 22; MUI 3.8 fails only #13's two get checks. */
#include <libraries/mui.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

#ifndef MUIM_Dataspace_Merge
#define MUIM_Dataspace_Merge 0x80423e2b
#endif
#define M_COUNT 0xfece0001

struct Library *MUIMasterBase;
static LONG got, calls, handled;
static int fails;

static ULONG hookfn(struct Hook *h __asm("a0"), Object *o __asm("a2"), LONG *m __asm("a1"))
{
    got = m[0];
    calls++;
    return 0;
}
static struct Hook hook = { {0}, (ULONG (*)())hookfn };

/* a Notify subclass that counts M_COUNT: the input handler's object */
static ULONG cdisp(struct IClass *cl __asm("a0"), Object *obj __asm("a2"), Msg msg __asm("a1"))
{
    if (msg->MethodID == M_COUNT) { handled++; return 0; }
    return DoSuperMethodA(cl, obj, msg);
}

static void check(const char *what, LONG have, LONG want)
{
    printf("%-44s got %ld want %ld %s\n", what, (long)have, (long)want, have == want ? "ok" : "FAIL");
    if (have != want) fails++;
}

static void checks(const char *what, const char *have, const char *want)
{
    int ok = have && !strcmp(have, want);
    printf("%-44s got '%s' want '%s' %s\n", what, have ? have : "(null)", want, ok ? "ok" : "FAIL");
    if (!ok) fails++;
}

static IPTR g(Object *o, ULONG a, ULONG *ok)
{
    IPTR v = 0xdeadbeef;
    *ok = get(o, a, &v);
    return v;
}

static const char *ents[] = { "a", "b", NULL };
static struct NewMenu nm[] = {
    { NM_TITLE, "Proj", 0, 0, 0, 0 },
    { NM_ITEM, "X\0Xtitle", 0, 0, 0, (APTR)7 },
    { NM_ITEM, "Y\0Ytitle", "Q", 0, 0, (APTR)8 },
    { NM_END, 0, 0, 0, 0, 0 } };

int main(void)
{
    Object *app, *win, *prop, *num, *o, *ds1, *ds2, *strip, *counter;
    struct MUI_CustomClass *mcc;
    struct MUI_InputHandlerNode ihn;
    struct Window *w = NULL;
    BYTE sig;
    ULONG ok;
    IPTR v;

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Aud2", MUIA_Application_Base, (IPTR)"AUD2",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Aud2", MUIA_Window_ID, 0,
            WindowContents, VGroup,
                Child, (IPTR)(prop = PropObject, MUIA_Prop_Entries, 5, MUIA_Prop_Visible, 12, End),
                Child, (IPTR)(num = SliderObject, MUIA_Numeric_Min, 0, MUIA_Numeric_Max, 10,
                    MUIA_Numeric_Value, 5, End),
            End, End),
        End;
    if (!app) { printf("no app\n"); return 20; }

    /* #10: InputBuffered calls a signal handler only when its signal is there */
    mcc = MUI_CreateCustomClass(NULL, MUIC_Notify, NULL, 4, (APTR)cdisp);
    counter = mcc ? NewObject(mcc->mcc_Class, NULL, TAG_DONE) : NULL;
    sig = AllocSignal(-1);
    if (counter && sig >= 0)
    {
        memset(&ihn, 0, sizeof(ihn));
        ihn.ihn_Object = counter;
        ihn.ihn_Signals = 1UL << sig;
        ihn.ihn_Method = M_COUNT;
        DoMethod(app, MUIM_Application_AddInputHandler, (IPTR)&ihn);
        SetSignal(0, 1UL << sig);
        DoMethod(app, MUIM_Application_InputBuffered);
        check("#10 InputBuffered, handler signal clear", handled, 1);
        handled = 0;
        Signal(FindTask(NULL), 1UL << sig);
        DoMethod(app, MUIM_Application_InputBuffered);
        check("#10 InputBuffered, handler signal set", handled, 1);
        DoMethod(app, MUIM_Application_RemInputHandler, (IPTR)&ihn);
    }
    else
    {
        printf("#10 no class or signal\n");
        fails++;
    }

    /* #12 */
    calls = 0; got = -99;
    DoMethod(prop, MUIM_Notify, MUIA_Prop_First, MUIV_EveryTime, (IPTR)prop, 3, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue);
    DoMethod(prop, MUIM_Prop_Increase, 1);
    check("#12 Prop_Increase Visible>Entries: notifies", calls, 0);
    check("#12 Prop_Increase Visible>Entries: First", (LONG)g(prop, MUIA_Prop_First, &ok), 0);

    /* #33 */
    DoMethod(num, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime, (IPTR)num, 3, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue);
    SetAttrs(num, MUIA_Numeric_Value, 8, TAG_DONE);
    calls = 0; got = -1;
    set(num, MUIA_Numeric_Max, 6);
    check("#33 Max 6 under Value 8: notifies", calls, 1);
    check("#33 Max 6 under Value 8: TriggerValue", got, 6);
    nnset(num, MUIA_Numeric_Max, 10);
    calls = 0; got = -1;
    set(num, MUIA_Numeric_Min, 7);
    check("#33 Min 7 over Value 6: TriggerValue", got, 7);
    calls = 0;
    nnset(num, MUIA_Numeric_Min, 0);
    nnset(num, MUIA_Numeric_Max, 3);
    check("#33 nnset Max moving Value: notifies", calls, 1);
    nnset(num, MUIA_Numeric_Value, 1);
    calls = 0; got = -1;
    SetAttrs(num, MUIA_Numeric_Value, 50, MUIA_Numeric_Max, 100, TAG_DONE);
    check("#33 Value 50 then Max 100: old range", got, 3);

    /* #28, #29 */
    v = g(win, MUIA_Window_MenuAction, &ok);
    check("#28 get Window_MenuAction answered", ok != 0, 1);
    check("#28 get Window_MenuAction", v, 0);
    v = g(app, MUIA_Application_MenuHelp, &ok);
    check("#29 get Application_MenuHelp answered", ok != 0, 1);
    check("#29 get Application_MenuHelp", v, 0);
    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Window, &w);
    check("#29 window has IDCMP_MENUHELP", w && (w->IDCMPFlags & IDCMP_MENUHELP) != 0, 1);
    set(win, MUIA_Window_Open, FALSE);

    /* #31 */
    ds1 = MUI_NewObject(MUIC_Dataspace, TAG_DONE);
    ds2 = MUI_NewObject(MUIC_Dataspace, TAG_DONE);
    if (ds1 && ds2)
    {
        static char a[] = "one", b[] = "two", c[] = "ONE";
        DoMethod(ds1, MUIM_Dataspace_Add, (IPTR)a, 4, 1);
        DoMethod(ds2, MUIM_Dataspace_Add, (IPTR)b, 4, 2);
        DoMethod(ds2, MUIM_Dataspace_Add, (IPTR)c, 4, 1);
        check("#31 Merge result", DoMethod(ds1, MUIM_Dataspace_Merge, (IPTR)ds2), 2);
        checks("#31 merged id 2", (char *)DoMethod(ds1, MUIM_Dataspace_Find, 2), "two");
        checks("#31 merged id 1 replaced", (char *)DoMethod(ds1, MUIM_Dataspace_Find, 1), "ONE");
    }
    MUI_DisposeObject(ds1);
    MUI_DisposeObject(ds2);

    /* #32 */
    o = MUI_MakeObject(MUIO_Button, (IPTR)"b");
    check("#32 MUIO_Button CycleChain", (LONG)g(o, MUIA_CycleChain, &ok), 0);
    MUI_DisposeObject(o);
    o = MUI_MakeObject(MUIO_Cycle, (IPTR)"c", (IPTR)ents);
    check("#32 MUIO_Cycle CycleChain", (LONG)g(o, MUIA_CycleChain, &ok), 0);
    MUI_DisposeObject(o);

    /* #13 */
    if ((strip = MUI_MakeObject(MUIO_MenustripNM, (IPTR)nm, MUIO_MenustripNM_CommandKeyCheck)))
    {
        Object *it = (Object *)DoMethod(strip, MUIM_FindUData, 7);
        checks("#13 \"X\\0Xtitle\": shortcut", it ? (char *)g(it, MUIA_Menuitem_Shortcut, &ok) : NULL, "X");
        checks("#13 \"X\\0Xtitle\": title", it ? (char *)g(it, MUIA_Menuitem_Title, &ok) : NULL, "Xtitle");
        it = (Object *)DoMethod(strip, MUIM_FindUData, 8);
        checks("#13 \"Y\\0Ytitle\" with CommKey Q: shortcut", it ? (char *)g(it, MUIA_Menuitem_Shortcut, &ok) : NULL, "Q");
        MUI_DisposeObject(strip);
    }

    printf("%s (%d failed)\n", fails ? "FAILED" : "all ok", fails);
    MUI_DisposeObject(app);
    if (counter) DisposeObject(counter);
    if (mcc) MUI_DeleteCustomClass(mcc);
    if (sig >= 0) FreeSignal(sig);
    CloseLibrary(MUIMasterBase);
    return fails ? 10 : 0;
}
