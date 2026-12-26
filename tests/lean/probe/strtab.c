#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 32768;
int main(void) { Object *app, *win, *a, *b; ULONG s = 0; if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
 app = ApplicationObject, MUIA_Application_Base, "TAB", SubWindow, win = WindowObject, MUIA_Window_Title, "strtab", MUIA_Window_Width, 200, WindowContents, VGroup, Child, a = StringObject, StringFrame, MUIA_CycleChain, 1, MUIA_String_Contents, "first", End, Child, b = StringObject, StringFrame, MUIA_CycleChain, 1, MUIA_String_Contents, "second", End, Child, MUI_NewObject("Textinput.mcc", StringFrame, MUIA_CycleChain, 1, MUIA_String_Contents, "third", TAG_DONE), End, End, End;
 if (!app) return 20; DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit); SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE);
 while (DoMethod(app, MUIM_Application_NewInput, &s) != MUIV_Application_ReturnID_Quit) if (s) s = Wait(s); MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0; }
