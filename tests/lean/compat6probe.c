/* compat6probe CASE: behaviour of compatibility round 6 (branch compat6), run on OpenMUI
 * before and after (and MUI 3.8 / MUI 5 where it says). Prints "CASE: ..." lines.
 *   rmbtrap    a window with a menu strip and a String; WFLG_RMBTRAP sampled every 0.4 s for
 *              6 s while the runner moves the pointer onto the String (at about 2 s) and off
 *              (at about 4 s). MUI 3.8: never set (no String menu)
 *   rmbnomenu  the same without a menu strip: OpenMUI's String menu traps the button
 *   framedyn   (opens muimaster.library 20: MUI 4/5 behaviour) two buttons with
 *              MUIA_FrameDynamic TRUE, open 8 s: the runner moves the pointer onto one and grabs
 * Build: m68k-amigaos-gcc -Os -m68000 -noixemul -s -I<build>/SDK/include -o compat6probe
 *        compat6probe.c -lmui -lamiga */
#include <libraries/mui.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

#ifndef IPTR
#define IPTR ULONG
#endif
struct Library *MUIMasterBase;

static struct NewMenu menu[] = {
    { NM_TITLE, (STRPTR)"Project", 0, 0, 0, 0 },
    { NM_ITEM, (STRPTR)"Quit", (STRPTR)"Q", 0, 0, (APTR)1 },
    { NM_END, 0, 0, 0, 0, 0 }
};

static LONG xget(Object *o, ULONG attr)
{
    IPTR v = 0;
    get(o, attr, &v);
    return (LONG)v;
}

static void case_rmbtrap(BOOL menus)
{
    Object *app, *win, *s;
    struct Window *w;
    char line[40];
    int i;
    s = StringObject, StringFrame, MUIA_String_Contents, (IPTR)"String", End;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Compat6Probe",
        MUIA_Application_Base, (IPTR)"COMPAT6PROBE",
        menus ? MUIA_Application_Menustrip : TAG_IGNORE,
            menus ? (IPTR)MUI_MakeObject(MUIO_MenustripNM, (IPTR)menu, 0) : 0,
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Compat6Probe",
            MUIA_Window_ID, 0,
            WindowContents, (IPTR)VGroup, Child, (IPTR)s,
                Child, (IPTR)VSpace(40), End, End), End;
    if (!app) { printf("rmbtrap: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    w = (struct Window *)xget(win, MUIA_Window_Window);
    printf("%s: open\n", menus ? "rmbtrap" : "rmbnomenu");
    fflush(stdout);
    for (i = 0; i < 15; i++) {
        ULONG sigs = 0;
        int k;
        for (k = 0; k < 20; k++) {
            DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
            sigs = 0;
            Delay(1);
        }
        line[i] = (w && (w->Flags & WFLG_RMBTRAP)) ? '1' : '0';
    }
    line[15] = 0;
    printf("%s: RMBTRAP %s\n", menus ? "rmbtrap" : "rmbnomenu", line);
    MUI_DisposeObject(app);
}

static void case_framedyn(void)
{
    Object *app, *win, *a, *b;
    ULONG sigs = 0;
    int i;
    a = TextObject, ButtonFrame, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Background, MUII_ButtonBack, MUIA_Text_Contents, (IPTR)"\33cFirst",
        MUIA_FrameDynamic, TRUE, End;
    b = TextObject, ButtonFrame, MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_Background, MUII_ButtonBack, MUIA_Text_Contents, (IPTR)"\33cSecond",
        MUIA_FrameDynamic, TRUE, End;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Compat6Probe",
        MUIA_Application_Base, (IPTR)"COMPAT6PROBE",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Compat6Probe",
            MUIA_Window_ID, 0,
            WindowContents, (IPTR)HGroup, Child, (IPTR)a, Child, (IPTR)b, End, End), End;
    if (!app) { printf("framedyn: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    printf("framedyn: open, FrameDynamic %ld\n", xget(a, MUIA_FrameDynamic));
    fflush(stdout);
    for (i = 0; i < 400; i++) {
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        sigs = 0;
        Delay(1);
    }
    MUI_DisposeObject(app);
}

int main(int argc, char **argv)
{
    const char *c = argc > 1 ? argv[1] : "";
    if (!(MUIMasterBase = OpenLibrary("muimaster.library",
        !strcmp(c, "framedyn") ? 20 : 19))) {
        printf("no muimaster.library\n");
        return 20;
    }
    if (!strcmp(c, "rmbtrap")) case_rmbtrap(TRUE);
    else if (!strcmp(c, "rmbnomenu")) case_rmbtrap(FALSE);
    else if (!strcmp(c, "framedyn")) case_framedyn();
    else printf("compat6probe: unknown case \"%s\"\n", c);
    CloseLibrary(MUIMasterBase);
    return 0;
}
