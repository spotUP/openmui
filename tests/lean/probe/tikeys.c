/* tikeys: keys sent quickly to a Textinputscroll of several lines through input.device: where the cursor ends, and the
 * time for each. ARG: number of downs (default 40) */
#include <stdio.h>
#include <stdlib.h>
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
static struct IOStdReq *io; static Object *app, *win, *m; static char text[4000];
static void key(UBYTE code) { static struct InputEvent ie; int u; for (u = 0; u < 2; u++) { memset(&ie, 0, sizeof(ie)); ie.ie_Class = IECLASS_RAWKEY; ie.ie_Code = code | (u ? 0x80 : 0); io->io_Command = IND_WRITEEVENT; io->io_Data = &ie; io->io_Length = sizeof(ie); DoIO((struct IORequest *)io); } }
static ULONG ms(void) { struct DateStamp d; DateStamp(&d); return (d.ds_Minute * 3000 + d.ds_Tick) * 20; }
static void pump(void) { ULONG z = 0; int idle = 0; while (idle < 3) { DoMethod(app, MUIM_Application_NewInput, &z); if (z && (SetSignal(0, 0) & z)) { SetSignal(0, z); idle = 0; } else { idle++; Delay(1); } } }
int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 40, i; ULONG t, p = 0, top = 0; struct MsgPort *mp; struct Window *w = NULL;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20; mp = CreateMsgPort(); io = (struct IOStdReq *)CreateIORequest(mp, sizeof(*io)); OpenDevice("input.device", 0, (struct IORequest *)io, 0);
    for (i = 0; i < 100; i++) sprintf(text + strlen(text), "line %03d of the text\n", i);
    app = ApplicationObject, MUIA_Application_Base, "TIKE", SubWindow, win = WindowObject, MUIA_Window_Title, "tikeys", MUIA_Window_Width, 300, MUIA_Window_Height, 120, WindowContents, VGroup, Child, m = MUI_NewObject("Textinputscroll.mcc", StringFrame, MUIA_CycleChain, 1, TI(100), 1, TI(104), text, TAG_DONE), End, End, End; if (!app) return 20;
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(); GetAttr(MUIA_Window_Window, win, (ULONG *)&w); ActivateWindow(w); Delay(10); pump(); SetAttrs(win, MUIA_Window_ActiveObject, m, TAG_DONE); pump();
    for (i = 0; i < n; i++) key(0x4d); t = ms(); pump(); t = ms() - t; GetAttr(TI(127), m, &p); GetAttr(TI(151), m, &top); printf("%d downs: line %ld, top %ld, %ld ms\n", n, p / 21, top, t);
    for (i = 0; i < n; i++) key(0x20); t = ms(); pump(); t = ms() - t; { ULONG c = 0; GetAttr(TI(104), m, &c); printf("%d letters: %d more, %ld ms\n", n, c ? (int)strlen((char *)c) - (int)strlen(text) : -1, t); }
    /* where nothing scrolls: 250 letters and 250 Backspaces, 25 at a time on a short line in the middle of 2100
     * characters, less what as many pumps take without keys */
    { ULONG took[2]; int k, l; text[0] = 0; for (i = 0; i < 700; i++) strcat(text, "ab\n"); SetAttrs(m, TI(104), text, TAG_DONE); SetAttrs(m, TI(127), 350 * 3 + 2, TAG_DONE); pump();
      for (k = 0; k < 2; k++) { t = ms(); for (l = 0; l < 20; l++) { for (i = 0; k && i < 25; i++) key(l & 1 ? 0x41 : 0x20); pump(); } took[k] = ms() - t; }
      printf("a letter or Backspace where nothing scrolls: %ld us\n", (took[1] - took[0]) * 2); }
    MUI_DisposeObject(app); CloseDevice((struct IORequest *)io); CloseLibrary(MUIMasterBase); return 0;
}
