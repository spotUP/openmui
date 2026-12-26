/* tiactive: how a Textinput gets the keys: MUIA_Window_ActiveObject before and after the window opens, MUIM_GoActive
 * sent by the program, DefaultObject; with and without a cycle chain, single and Textinputscroll. */
#include <stdio.h>
#include <string.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define TI(x) (((TAG_USER) | ((1307 << 16) + 0x712)) + (x))
static struct IOStdReq *io; static Object *app, *win, *o, *o2;
static void key(UBYTE code) { static struct InputEvent ie; int u; for (u = 0; u < 2; u++) { memset(&ie, 0, sizeof(ie)); ie.ie_Class = IECLASS_RAWKEY; ie.ie_Code = code | (u ? 0x80 : 0); io->io_Command = IND_WRITEEVENT; io->io_Data = &ie; io->io_Length = sizeof(ie); DoIO((struct IORequest *)io); } }
static void pump(int n) { ULONG z = 0; while (n--) { while (DoMethod(app, MUIM_Application_NewInput, &z), z && (SetSignal(0, 0) & z)) SetSignal(0, z); Delay(1); } }
int main(void)
{
    static const char *how[] = { "nothing", "ActiveObject before open", "ActiveObject after open", "MUIM_GoActive after open", "DefaultObject", "ActiveObject in WindowObject", "Next after open" }; int h, c, s; struct MsgPort *mp;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20; mp = CreateMsgPort(); io = (struct IOStdReq *)CreateIORequest(mp, sizeof(*io)); OpenDevice("input.device", 0, (struct IORequest *)io, 0);
    for (s = 0; s < 3; s++) for (c = 0; c < 2; c++) for (h = 0; h < 7; h++)
    {
        ULONG t = 0, a = 0, t2 = 0; struct Window *w = NULL;
        o = s == 2 ? StringObject, StringFrame, c ? MUIA_CycleChain : TAG_IGNORE, 1, End : MUI_NewObject(s ? "Textinputscroll.mcc" : "Textinput.mcc", StringFrame, c ? MUIA_CycleChain : TAG_IGNORE, 1, TI(100), s, TAG_DONE);
        app = ApplicationObject, MUIA_Application_Base, "TIAC", SubWindow, win = WindowObject, MUIA_Window_Title, "tiactive", h == 5 ? MUIA_Window_ActiveObject : TAG_IGNORE, o, h == 4 ? MUIA_Window_DefaultObject : TAG_IGNORE, o, WindowContents, VGroup, Child, o2 = StringObject, StringFrame, MUIA_CycleChain, 1, End, Child, o, End, End, End; if (!app) { puts("no app"); return 20; }
        if (h == 1) SetAttrs(win, MUIA_Window_ActiveObject, o, TAG_DONE);
        SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); GetAttr(MUIA_Window_Window, win, (ULONG *)&w); if (w) ActivateWindow(w); pump(6);
        if (h == 2) SetAttrs(win, MUIA_Window_ActiveObject, o, TAG_DONE); if (h == 3) DoMethod(o, MUIM_GoActive); if (h == 6) SetAttrs(win, MUIA_Window_ActiveObject, MUIV_Window_ActiveObject_Next, TAG_DONE);
        pump(3); key(0x21); key(0x22); pump(6); GetAttr(MUIA_String_Contents, o, &t); GetAttr(MUIA_String_Contents, o2, &t2); GetAttr(MUIA_Window_ActiveObject, win, &a);
        printf("%-16s chain %d %-28s: text \"%s\", other \"%s\", active %s\n", s == 2 ? "String" : s ? "Textinputscroll" : "Textinput", c, how[h], t ? (char *)t : "", t2 ? (char *)t2 : "", !a ? "none" : a == (ULONG)o ? "it" : a == (ULONG)o2 ? "the other" : "something in it"); fflush(stdout); MUI_DisposeObject(app);
    }
    CloseDevice((struct IORequest *)io); CloseLibrary(MUIMasterBase); return 0;
}
