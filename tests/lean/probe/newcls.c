/* newcls: NList's striped rows (ENV:OpenMUI/global.prefs), TextEditor's horizontal scroller and placeholder text.
 * Waits for Ctrl-C or the close gadget. */
#include <stdio.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <mui/NListview_mcc.h>
#include <mui/TextEditor_mcc.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
int main(void)
{
    Object *app, *win, *nl, *te, *te2, *sb, *hb, *inp; ULONG s = 0; int i; static const char *rows[] = { "first row", "second row", "third row", "fourth row", "fifth row", "sixth row", NULL };
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    sb = ScrollbarObject, End; hb = ScrollbarObject, MUIA_Group_Horiz, TRUE, End;
    app = ApplicationObject, MUIA_Application_Base, "NEWC", SubWindow, win = WindowObject, MUIA_Window_Title, "newcls", MUIA_Window_Width, 500, MUIA_Window_Height, 200, WindowContents, VGroup,
        Child, HGroup, Child, NListviewObject, MUIA_NListview_NList, nl = NListObject, InputListFrame, MUIA_NList_Title, "Title", MUIA_NList_AutoVisible, TRUE, End, End,
          Child, VGroup, GroupSpacing(0), Child, HGroup, GroupSpacing(0), Child, te = TextEditorObject, InputListFrame, MUIA_TextEditor_Slider, sb, MUIA_TextEditor_HorizontalSlider, hb, MUIA_TextEditor_WrapMode, MUIV_TextEditor_WrapMode_NoWrap, End, Child, sb, End, Child, hb, End, End,
        Child, te2 = TextEditorObject, InputListFrame, MUIA_TextEditor_InactiveContents, "write something here", MUIA_FixHeightTxt, "\n", End,
        Child, inp = StringObject, StringFrame, End, End, End, End;
    if (!app) { puts("no app"); return 20; }
    for (i = 0; rows[i]; i++) DoMethod(nl, MUIM_NList_InsertSingle, rows[i], MUIV_NList_Insert_Bottom);
    SetAttrs(te, MUIA_TextEditor_Contents, "a line that is much longer than the window is wide, so it has to be scrolled to be read to its very end\nshort\nshort too\n", TAG_DONE);
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE);
    while (DoMethod(app, MUIM_Application_NewInput, &s) != MUIV_Application_ReturnID_Quit) if (s && ((s = Wait(s | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
