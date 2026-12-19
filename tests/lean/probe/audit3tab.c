/* audit3tab (interactive, KEEP=1 probe.sh): audit 2026-12-18 #32 which MUIO
 * objects Tab reaches (MUI 3.8: none, only the explicit String), #17
 * Popasl_Active notifications (MUI 3.8: none either way), #21 a slider's
 * Max grown while shown (the Grow button; MUI 3.8 draws the knob over its
 * neighbour too). Close the window to end. */
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>

struct Library *MUIMasterBase;
static Object *objs[12];
static const char *names[12];
static int nobjs;

static ULONG hookfn(struct Hook *h __asm("a0"), Object *o __asm("a2"), LONG *m __asm("a1"))
{
    int i;
    if (m[0] == 1) {
        for (i = 0; i < nobjs; i++) if (objs[i] == (Object *)m[1]) break;
        printf("ActiveObject %s\n", i < nobjs ? names[i] : (m[1] ? "other" : "none"));
    } else printf("Popasl_Active %ld\n", (long)m[1]);
    fflush(stdout);
    return 0;
}
static struct Hook hook = { {0}, (ULONG (*)())hookfn };
static const char *ents[] = { "one", "two", NULL };

static Object *add(Object *o, const char *n) { objs[nobjs] = o; names[nobjs++] = n; return o; }

int main(void)
{
    Object *app, *win, *grow, *sl, *pop, *t;
    ULONG sigs = 0, id;
    IPTR v;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    t = TextObject, MUIA_CycleChain, 1, End;
    v = 0xdead; get(t, MUIA_CycleChain, &v); printf("explicit CycleChain 1 on Text: get %ld\n", (long)v);
    MUI_DisposeObject(t);
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Prb3", MUIA_Application_Base, (IPTR)"PRB3",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Prb3", MUIA_Window_ID, 0,
            MUIA_Window_LeftEdge, 100, MUIA_Window_TopEdge, 30,
            WindowContents, VGroup,
                Child, (IPTR)HGroup,
                    Child, (IPTR)add(MUI_MakeObject(MUIO_Button, (IPTR)"Btn"), "Button"),
                    Child, (IPTR)add(MUI_MakeObject(MUIO_Checkmark, (IPTR)"c"), "Checkmark"),
                    Child, (IPTR)add(MUI_MakeObject(MUIO_Cycle, (IPTR)"c", (IPTR)ents), "Cycle"),
                    End,
                Child, (IPTR)add(MUI_MakeObject(MUIO_Radio, (IPTR)"r", (IPTR)ents), "Radio"),
                Child, (IPTR)add(MUI_MakeObject(MUIO_String, (IPTR)"s", 20), "String"),
                Child, (IPTR)add(MUI_MakeObject(MUIO_NumericButton, (IPTR)"n", 0, 10, (IPTR)"%ld"), "NumericButton"),
                Child, (IPTR)HGroup,
                    Child, (IPTR)add(sl = MUI_MakeObject(MUIO_Slider, (IPTR)"s", 0, 10), "Slider"),
                    Child, TextObject, MUIA_Text_Contents, (IPTR)"Neighbour", TextFrame, End,
                    End,
                Child, (IPTR)add(StringObject, StringFrame, MUIA_CycleChain, 1, End, "ExplicitString"),
                Child, (IPTR)(pop = PopaslObject, MUIA_Popstring_String, (IPTR)StringObject, StringFrame, End,
                    MUIA_Popstring_Button, (IPTR)PopButton(MUII_PopFile), End),
                Child, (IPTR)(grow = MUI_MakeObject(MUIO_Button, (IPTR)"Grow")),
            End, End),
        End;
    if (!app) { printf("no app\n"); return 20; }
    DoMethod(win, MUIM_Notify, MUIA_Window_ActiveObject, MUIV_EveryTime, (IPTR)app, 4, MUIM_CallHook, (IPTR)&hook, 1, MUIV_TriggerValue);
    DoMethod(pop, MUIM_Notify, MUIA_Popasl_Active, MUIV_EveryTime, (IPTR)app, 4, MUIM_CallHook, (IPTR)&hook, 2, MUIV_TriggerValue);
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    DoMethod(grow, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2, MUIM_Application_ReturnID, 5);
    set(win, MUIA_Window_Open, TRUE);
    printf("ready\n"); fflush(stdout);
    for (;;) {
        id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        if (id == MUIV_Application_ReturnID_Quit) break;
        if (id == 5) {
            SetAttrs(sl, MUIA_Numeric_Max, 100000000, MUIA_Numeric_Value, 100000000, TAG_DONE);
            printf("grown\n"); fflush(stdout);
        }
        if (sigs) { sigs = Wait(sigs | SIGBREAKF_CTRL_C); if (sigs & SIGBREAKF_CTRL_C) break; }
    }
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    printf("done\n");
    return 0;
}
