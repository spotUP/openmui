/* def2d: the default size of grids (ColGroup/RowGroup) and plain groups whose children have
 * weight 0, on MUI 3.8 and OpenMUI (TinyMeterPrefs: ColGroup(2) of a Poppen with MUIA_Weight 0
 * and an HVSpace, default 34x26 on MUI 3.8). Each case is a group in its own window row; the
 * tree is printed with min/def/max. A "pen" is a Poppen with MUIA_Weight 0 (min 15x13, def
 * 28x26 on both), "pen100" one with the default weight; "listview" a Listview of
 * MUIA_VertWeight 0 (what the 2026-11-06 vertical rule was measured with).
 * Build: m68k-amigaos-gcc -Os -m68000 -noixemul -s -I<build>/SDK/include -o def2d def2d.c
 *        -lmui -lamiga */
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <string.h>
#include "dumptree.h"

struct Library *MUIMasterBase;

static Object *pen(LONG weight)
{
    return MUI_NewObject(MUIC_Poppen, MUIA_Weight, weight, TAG_DONE);
}

static Object *lv(void)
{
    return ListviewObject, MUIA_VertWeight, 0, MUIA_Listview_List, (IPTR)(ListObject,
        InputListFrame, End), End;
}

int main(void)
{
    Object *app, *win, *root;
    static const char *names[] = {
        "A ColGroup(2) pen0 HVSpace", "B ColGroup(2) pen0 pen0", "C ColGroup(2) pen100 HVSpace",
        "D RowGroup(2) pen0 HVSpace", "E HGroup pen0 HVSpace", "F VGroup pen0 HVSpace",
        "G ColGroup(2) pen0 HSpace(0)", "H ColGroup(2) pen0 VSpace(0)",
        "I ColGroup(2) 4 cells pen0 HVSpace pen0 HVSpace",
        "J VGroup listview(VertWeight 0) HVSpace", "K VGroup listview(VertWeight 0) button",
        "L VGroup listview(VertWeight 0)", NULL };
    Object *g[12];
    int i;

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    g[0] = ColGroup(2), Child, pen(0), Child, HVSpace, End;
    g[1] = ColGroup(2), Child, pen(0), Child, pen(0), End;
    g[2] = ColGroup(2), Child, pen(100), Child, HVSpace, End;
    g[3] = RowGroup(2), Child, pen(0), Child, HVSpace, End;
    g[4] = HGroup, Child, pen(0), Child, HVSpace, End;
    g[5] = VGroup, Child, pen(0), Child, HVSpace, End;
    g[6] = ColGroup(2), Child, pen(0), Child, HSpace(0), End;
    g[7] = ColGroup(2), Child, pen(0), Child, VSpace(0), End;
    g[8] = ColGroup(2), Child, pen(0), Child, HVSpace, Child, pen(0), Child, HVSpace, End;
    g[9] = VGroup, Child, lv(), Child, HVSpace, End;
    g[10] = VGroup, Child, lv(), Child, SimpleButton("Button"), End;
    g[11] = VGroup, Child, lv(), End;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"Def2D",
        MUIA_Application_Base, (IPTR)"DEF2D",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"Def2D",
            MUIA_Window_ID, 0,
            WindowContents, (IPTR)(root = VGroup,
                Child, (IPTR)g[0], Child, (IPTR)g[1], Child, (IPTR)g[2], Child, (IPTR)g[3],
                Child, (IPTR)g[4], Child, (IPTR)g[5], Child, (IPTR)g[6], Child, (IPTR)g[7],
                Child, (IPTR)g[8], Child, (IPTR)g[9], Child, (IPTR)g[10],
                Child, (IPTR)g[11], End), End), End;
    if (!app) { printf("no application\n"); return 20; }
    set(win, MUIA_Window_Open, TRUE);
    for (i = 0; names[i]; i++)
    {
        printf("== %s\n", names[i]);
        dumptree(g[i], 1);
    }
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    return 0;
}
