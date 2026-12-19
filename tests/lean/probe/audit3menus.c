/* audit3menus: menus (audit 2026-12-18 #14 multi-select through NextSelect,
 * #28 get Window_MenuAction, #29 Application_MenuHelp). Interactive, with
 * KEEP=1 probe.sh: right button down on the window, left click AAAA, release
 * over CCCC (both picked); then Help over BBBB; close the window. MUI 3.8
 * and 1.1b6 print the same lines. */
#include <libraries/mui.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>

struct Library *MUIMasterBase;

static ULONG hookfn(struct Hook *h __asm("a0"), Object *o __asm("a2"), LONG *m __asm("a1"))
{
    printf("notify %s = %ld\n", (char *)m[0], (long)m[1]); fflush(stdout);
    return 0;
}
static struct Hook hook = { {0}, (ULONG (*)())hookfn };

static struct NewMenu nm[] = {
    { NM_TITLE, "Proj", 0,0,0,0 },
    { NM_ITEM, "AAAA", 0,0,0,(APTR)101 },
    { NM_ITEM, "BBBB", 0,0,0,(APTR)102 },
    { NM_ITEM, "CCCC", 0,0,0,(APTR)103 },
    { NM_END, 0,0,0,0,0 } };

static IPTR g(Object *o, ULONG a) { IPTR v = 0xdeadbeef; get(o, a, &v); return v; }

int main(void)
{
    Object *app, *win, *strip;
    ULONG sigs = 0, id;
    struct Window *w = NULL;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    strip = MUI_MakeObject(MUIO_MenustripNM, (IPTR)nm, 0);
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Prb2", MUIA_Application_Base, (IPTR)"PRB2",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Prb2", MUIA_Window_ID, 0,
            MUIA_Window_Menustrip, (IPTR)strip,
            MUIA_Window_LeftEdge, 100, MUIA_Window_TopEdge, 60, MUIA_Window_Width, 200, MUIA_Window_Height, 80,
            WindowContents, VGroup,
                Child, TextObject, MUIA_Text_Contents, (IPTR)"menus", End,
            End, End),
        End;
    if (!app) { printf("no app\n"); return 20; }
    DoMethod(app, MUIM_Notify, MUIA_Application_MenuAction, MUIV_EveryTime, (IPTR)app, 4, MUIM_CallHook, (IPTR)&hook, (IPTR)"AppMenuAction", MUIV_TriggerValue);
    DoMethod(app, MUIM_Notify, MUIA_Application_MenuHelp, MUIV_EveryTime, (IPTR)app, 4, MUIM_CallHook, (IPTR)&hook, (IPTR)"AppMenuHelp", MUIV_TriggerValue);
    DoMethod(win, MUIM_Notify, MUIA_Window_MenuAction, MUIV_EveryTime, (IPTR)app, 4, MUIM_CallHook, (IPTR)&hook, (IPTR)"WinMenuAction", MUIV_TriggerValue);
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Window, &w);
    if (w) printf("IDCMPFlags 0x%08lx MENUHELP %s MoreFlags 0x%08lx\n", (unsigned long)w->IDCMPFlags,
        (w->IDCMPFlags & IDCMP_MENUHELP) ? "yes" : "no", (unsigned long)w->MoreFlags);
    printf("ready\n"); fflush(stdout);
    for (;;) {
        id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        if (id == MUIV_Application_ReturnID_Quit) break;
        if (id) {
            printf("ReturnID %ld; get WinMenuAction %ld AppMenuAction %ld AppMenuHelp %ld\n", (long)id,
                (long)g(win, MUIA_Window_MenuAction), (long)g(app, MUIA_Application_MenuAction), (long)g(app, MUIA_Application_MenuHelp));
            fflush(stdout);
        }
        if (sigs) { sigs = Wait(sigs | SIGBREAKF_CTRL_C); if (sigs & SIGBREAKF_CTRL_C) break; }
    }
    printf("end: get WinMenuAction %ld AppMenuAction %ld AppMenuHelp %ld\n",
        (long)g(win, MUIA_Window_MenuAction), (long)g(app, MUIA_Application_MenuAction), (long)g(app, MUIA_Application_MenuHelp));
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    printf("done\n");
    return 0;
}
