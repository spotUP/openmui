/* startbench: what a MUI program's start costs, step by step, in EClock time
 * (emulated time on an emulator). Run it twice after a cold boot: the first
 * run loads muimaster.library and its class files, the second finds the
 * library in memory (startbench hold keeps it open until Ctrl-C).
 * Any muimaster.library: MUI 3.8 API only. Build:
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -DMUI_OBSOLETE -I$BUILD/include
 *     -Iworkbench/libs/muimaster/include tests/lean/startbench.c -o startbench -lamiga
 */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <devices/timer.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/timer.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>

struct Library *MUIMasterBase;
struct Device *TimerBase;
static struct timerequest tr;
static struct EClockVal last;
static ULONG freq;

static Object *new_object(CONST_STRPTR name, ...)
{
    va_list t; Object *o;
    va_start(t, name); o = MUI_NewObjectA(name, (struct TagItem *)t); va_end(t);
    return o;
}
#undef MUI_NewObject
#define MUI_NewObject new_object
static Object *make_object(LONG type, ...)
{
    va_list t; Object *o;
    va_start(t, type); o = MUI_MakeObjectA(type, (IPTR *)t); va_end(t);
    return o;
}
#undef MUI_MakeObject
#define MUI_MakeObject make_object

static void step(const char *what)
{
    struct EClockVal now;
    ULONG us;
    ReadEClock(&now);
    us = (ULONG)((unsigned long long)(now.ev_lo - last.ev_lo) * 1000000ULL / freq);
    printf("%-24s %7lu.%lu ms\n", what, us / 1000, (us % 1000) / 100);
    ReadEClock(&last);
}

int main(int argc, char **argv)
{
    Object *app, *win, *list;
    static const char *rows[] = { "One", "Two", "Three", "Four", "Five", NULL };
    ULONG open = 0;

    if (OpenDevice(TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&tr, 0)) return 20;
    TimerBase = tr.tr_node.io_Device;
    freq = ReadEClock(&last);
    ReadEClock(&last);
    MUIMasterBase = OpenLibrary("muimaster.library", 19);
    step("open library");
    if (!MUIMasterBase) return 20;
    app = ApplicationObject, MUIA_Application_Base, "STARTBENCH",
        MUIA_Application_Title, "startbench",
        SubWindow, win = WindowObject, MUIA_Window_Title, "startbench",
            WindowContents, VGroup,
                Child, ColGroup(2), GroupFrameT("Group"),
                    Child, Label2("Name"), Child, StringObject, StringFrame, End,
                    Child, Label1("Size"), Child, SliderObject, MUIA_Numeric_Max, 9, End,
                End,
                Child, ListviewObject, MUIA_Listview_List, list = ListObject,
                    InputListFrame, MUIA_List_SourceArray, rows, End, End,
                Child, HGroup, Child, SimpleButton("OK"), Child, SimpleButton("Cancel"), End,
            End,
        End,
    End;
    step("create application");
    if (!app) return 20;
    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Open, &open);
    step("open window");
    set(win, MUIA_Window_Open, FALSE);
    step("close window");
    set(win, MUIA_Window_Open, TRUE);
    step("open window again");
    set(win, MUIA_Window_Open, FALSE);
    ReadEClock(&last);
    MUI_DisposeObject(app);
    step("dispose");
    fflush(stdout);
    if (argc > 1) Wait(SIGBREAKF_CTRL_C);
    CloseLibrary(MUIMasterBase);
    CloseDevice((struct IORequest *)&tr);
    return open ? 0 : 5;
}
