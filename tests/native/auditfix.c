/* auditfix: the 1.1b5 audit's fixes (docs/lean/audit-2026-12-18.md) on a
 * live window: #2 TriggerValues, #7 Popstring/Popasl getters, #8 a disposed
 * remembered active object, #6 MUI_Request's ReturnIDs, #1 empty disabled
 * objects under a pen background (no freeze).
 *
 * Build: m68k-amigaos-gcc -m68000 -noixemul -Os -DMUI_OBSOLETE \
 *   -I$BUILD/include -Iworkbench/libs/muimaster/include \
 *   tests/native/auditfix.c -o auditfix -lmui -lamiga
 * Run it, and answer the requester "Aud6Req" with Escape (wasabi key press
 * esc). Prints one line per check and "all ok"; returns 10 on a failure.
 * 1.1b5 fails all 13. */
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <stdlib.h>

struct Library *MUIMasterBase;
static LONG got;
static int fails;

static ULONG hookfn(struct Hook *h __asm("a0"), Object *o __asm("a2"), LONG *m __asm("a1"))
{
    got = m[0];
    return 0;
}
static struct Hook hook = { {0}, (ULONG (*)())hookfn };

static void check(const char *what, LONG want)
{
    printf("%-40s got %ld want %ld %s\n", what, (long)got, (long)want, got == want ? "ok" : "FAIL");
    if (got != want) fails++;
}

static void watch(Object *o, ULONG attr)
{
    DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, (IPTR)o, 3, MUIM_CallHook, (IPTR)&hook, MUIV_TriggerValue);
}

static const char *ents[] = { "a", "b", "c", "d", "e", NULL };

int main(void)
{
    Object *app, *win, *list, *cyc, *pages, *s1, *s2, *pop, *popbut, *asl, *res;
    IPTR v = 0xdeadbeef;
    ULONG sigs = 0, id;
    LONG r;

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    popbut = PopButton(MUII_PopUp);
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Aud6", MUIA_Application_Base, (IPTR)"AUD6",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Aud6", MUIA_Window_ID, 0,
            WindowContents, VGroup,
                Child, (IPTR)(list = ListObject, MUIA_List_SourceArray, (IPTR)ents, End),
                Child, (IPTR)(cyc = CycleObject, MUIA_Cycle_Entries, (IPTR)ents, End),
                Child, (IPTR)(pages = VGroup, MUIA_Group_PageMode, TRUE,
                    Child, TextObject, MUIA_Text_Contents, (IPTR)"p0", End,
                    Child, TextObject, MUIA_Text_Contents, (IPTR)"p1", End,
                    Child, TextObject, MUIA_Text_Contents, (IPTR)"p2", End, End),
                Child, (IPTR)(s1 = StringObject, StringFrame, MUIA_CycleChain, 1, End),
                Child, (IPTR)(s2 = StringObject, StringFrame, MUIA_CycleChain, 1, End),
                Child, (IPTR)(pop = PopstringObject, MUIA_Popstring_String, (IPTR)StringObject, StringFrame, End,
                    MUIA_Popstring_Button, (IPTR)popbut, End),
                Child, (IPTR)(asl = PopaslObject, MUIA_Popstring_String, (IPTR)StringObject, StringFrame, End,
                    MUIA_Popstring_Button, (IPTR)PopButton(MUII_PopFile), MUIA_Popasl_Type, ASL_FontRequest, End),
                /* #1: empty, disabled objects under a pen background */
                Child, (IPTR)HGroup, MUIA_Background, MUII_FILL,
                    Child, TextObject, MUIA_Text_Contents, (IPTR)"", MUIA_Disabled, TRUE, End,
                    Child, RectangleObject, MUIA_Weight, 0, MUIA_Disabled, TRUE, End,
                    Child, TextObject, MUIA_Text_Contents, (IPTR)"x", End,
                    End,
            End, End),
        End;
    if (!app) { printf("no app\n"); return 20; }

    watch(list, MUIA_List_Active);
    watch(cyc, MUIA_Cycle_Active);
    watch(pages, MUIA_Group_ActivePage);
    watch(win, MUIA_Window_ActiveObject);

    set(list, MUIA_List_Active, 2);
    set(list, MUIA_List_Active, MUIV_List_Active_Down);  check("List Active_Down", 3);
    set(list, MUIA_List_Active, MUIV_List_Active_Bottom); check("List Active_Bottom", 4);
    set(list, MUIA_List_Active, MUIV_List_Active_Top);   check("List Active_Top", 0);
    set(cyc, MUIA_Cycle_Active, MUIV_Cycle_Active_Next); check("Cycle Active_Next", 1);
    set(cyc, MUIA_Cycle_Active, MUIV_Cycle_Active_Prev); check("Cycle Active_Prev", 0);
    set(pages, MUIA_Group_ActivePage, MUIV_Group_ActivePage_Next); check("Group ActivePage_Next", 1);
    set(pages, MUIA_Group_ActivePage, MUIV_Group_ActivePage_Last); check("Group ActivePage_Last", 2);

    get(pop, MUIA_Popstring_Button, &v); got = v == (IPTR)popbut; check("Popstring get Button", 1);
    v = 0xdeadbeef; get(pop, MUIA_Popstring_Toggle, &v); got = v; check("Popstring get Toggle", 0);
    v = 0xdeadbeef; get(asl, MUIA_Popasl_Type, &v); got = v; check("Popasl get Type", ASL_FontRequest);

    set(win, MUIA_Window_Open, TRUE);
    set(win, MUIA_Window_ActiveObject, s1);
    set(win, MUIA_Window_ActiveObject, MUIV_Window_ActiveObject_Next);
    got = got == (LONG)s2; check("Window ActiveObject_Next is s2", 1);

    /* #8: the remembered active object disposed while the window is closed */
    set(win, MUIA_Window_Open, FALSE);
    {
        Object *grp = NULL;
        get(win, MUIA_Window_RootObject, &grp);
        DoMethod(grp, MUIM_Group_InitChange);
        DoMethod(grp, OM_REMMEMBER, (IPTR)s2);
        DoMethod(grp, MUIM_Group_ExitChange);
        MUI_DisposeObject(s2);
    }
    set(win, MUIA_Window_Open, TRUE);
    printf("reopened after disposing the remembered active object\n");

    /* #6: a ReturnID of the program's own queued before the requester */
    DoMethod(app, MUIM_Application_ReturnID, 2);
    printf("requester open\n"); fflush(stdout);
    r = MUI_Request(app, win, 0, "Aud6Req", "_One|_Two|_Cancel", "Press Escape");
    got = r; check("Request answered by Escape", 0);
    id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
    got = id; check("program's ReturnID kept", 2);

    printf("%s (%d failed)\n", fails ? "FAILED" : "all ok", fails);
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    return fails ? 10 : 0;
}
