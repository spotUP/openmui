/* listadjust: the size and rows of a List with and without a title and MUIA_List_AdjustHeight, for
 * 1, 6 and 11 entries (audit of 2026-12-24). Output to stdout. */
#include <stdio.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
int main(void)
{
    int t, a, n; if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    for (t = 0; t < 2; t++) for (a = 0; a < 2; a++) for (n = 1; n < 12; n += 5) {
        Object *app, *win, *lv, *li; int i; ULONG vis = 0;
        app = ApplicationObject, SubWindow, win = WindowObject, WindowContents, VGroup,
          Child, lv = ListviewObject, MUIA_Listview_List, li = ListObject, InputListFrame, t ? MUIA_List_Title : TAG_IGNORE, "Title", MUIA_List_AdjustHeight, a, End, End,
          Child, RectangleObject, End, End, End, End;
        for (i = 0; i < n; i++) DoMethod(li, MUIM_List_InsertSingle, "entry", MUIV_List_Insert_Bottom);
        SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE);
        GetAttr(MUIA_List_Visible, li, &vis);
        printf("title %d adjust %d entries %2d: list min %d max %d def %d inner %d visible %ld; lv min %d max %d\n", t, a, n, _minheight(li), _maxheight(li), _defheight(li), _mheight(li), vis, _minheight(lv), _maxheight(lv));
        MUI_DisposeObject(app);
    }
    return 0;
}
