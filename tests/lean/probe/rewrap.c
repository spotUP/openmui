/* rewrap: a window that fits the screen with one font and not with another, the font changed twice through
 * ENV:OpenMUI/global.prefs while it is open. Prints the window's size and whether it scrolls. ARG: the version to open. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libraries/iffparse.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536; static Object *app, *win, *row;
static void prefs(const char *font, int n) {
    static ULONG b[32]; int len = 24, i = 0; BPTR f; UBYTE *p = (UBYTE *)b; memset(b, 0, sizeof(b));
    b[i++] = MAKE_ID('F','O','R','M'); b[i++] = 4 + 14 + 8 + 8 + len; b[i++] = MAKE_ID('P','R','E','F'); b[i++] = MAKE_ID('P','R','H','D'); b[i++] = 6;
    p = (UBYTE *)&b[i] + 6; memcpy(p, "MUIC", 4); p += 4; *(UWORD *)p = 0; *(UWORD *)(p + 2) = 8 + len; p += 4;
    *(UWORD *)p = 0; *(UWORD *)(p + 2) = FONTID; *(UWORD *)(p + 4) = 0; *(UWORD *)(p + 6) = len; p += 8; strcpy((char *)p, font); p += len;
    if ((f = Open("ENV:OpenMUI/global.prefs", MODE_NEWFILE))) { Write(f, b, p - (UBYTE *)b); Close(f); } }
static void pump(int ticks) { ULONG s = 0; while (ticks-- > 0) { while (DoMethod(app, MUIM_Application_NewInput, &s), s && (SetSignal(0, 0) & s)) SetSignal(0, s); Delay(1); } }
static void show(const char *what) { struct Window *w = NULL; GetAttr(MUIA_Window_Window, win, (ULONG *)&w); if (w) printf("%s: %dx%d, %s\n", what, w->Width, w->Height, w->FirstGadget && (w->Flags & WFLG_SIZEBRIGHT) ? "scrolls" : "no scroller"); else printf("%s: closed\n", what); 
    if (w) { struct Gadget *g; int n = 0; for (g = w->FirstGadget; g; g = g->NextGadget) n++; printf("   %d gadgets, font %s %d\n", n, _font(row)->tf_Message.mn_Node.ln_Name, _font(row)->tf_YSize); } fflush(stdout); }
int main(int argc, char **argv)
{
    Object *v; int i;
    { BPTR l = CreateDir("ENV:OpenMUI"); if (l) UnLock(l); } prefs("topaz/8", 8);
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", argc > 1 ? atoi(argv[1]) : 21))) return 20;
    app = ApplicationObject, MUIA_Application_Base, "REWR", SubWindow, win = WindowObject, MUIA_Window_Title, "rewrap", WindowContents, v = VGroup, End, End, End;
    if (!app) return 20;
    for (i = 0; i < 18; i++) { row = TextObject, MUIA_Text_Contents, "a row of text", End; DoMethod(v, OM_ADDMEMBER, row); }
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(20); show("topaz 8");
    prefs("helvetica/24", 24); pump(200); show("helvetica 24");
    prefs("topaz/8", 8); pump(200); show("topaz 8 again");
    SetAttrs(win, MUIA_Window_Open, FALSE, TAG_DONE); SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(5); show("reopened");
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); DeleteFile("ENV:OpenMUI/global.prefs"); return 0;
}
