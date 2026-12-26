/* tipart: a text of several lines edited at random (letters, newlines, Backspace, Del, the cursor keys, paging), a few
 * steps at a time, each step drawing only what it changes; counts the pixels that differ from a full redraw (0: all was
 * drawn). ARG: rounds (default 60). ARG 2: a proportional font of FONTS: (helvetica.font), 13 high. ARG 3: the window stays 10 s */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/diskfont.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase, *DiskfontBase; static struct TextFont *font; ULONG __stack = 65536;
#define TI(x) (((TAG_USER) | ((1307 << 16) + 0x712)) + (x))
static Object *app, *win, *m; static char text[4000]; static UBYTE pix[640 * 256], now[656]; static struct RastPort trp;
static void line(struct Window *w, int y, UBYTE *to) { static UBYTE buf[656]; ReadPixelLine8(w->RPort, 0, y, w->Width, buf, &trp); CopyMem(buf, to, 640); }
static ULONG seed = 1; static int rnd(int n) { seed = seed * 1103515245 + 12345; return (seed >> 16) % n; }
static void pump(int t) { ULONG z = 0; while (t--) { DoMethod(app, MUIM_Application_NewInput, &z); if (z) SetSignal(0, z); Delay(1); } }
int main(int argc, char **argv)
{
    int rounds = argc > 1 ? atoi(argv[1]) : 60, i, k, x, y, total = 0; struct Window *w = NULL;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    for (i = 0; i < 40; i++) { char *e = text + strlen(text); strcpy(e, "Af line of the text with words that go on and on until the view ends"); strcpy(e + 3 + (i * 7) % 60, "\n"); }
    if (argc > 2) { static struct TextAttr ta; ta.ta_Name = argv[2]; ta.ta_YSize = 13; DiskfontBase = OpenLibrary("diskfont.library", 0); if (!DiskfontBase || !(font = OpenDiskFont(&ta))) { puts("no font"); return 20; } }
    app = ApplicationObject, MUIA_Application_Base, "TIPA", SubWindow, win = WindowObject, MUIA_Window_Title, "tipart", MUIA_Window_Width, 300, MUIA_Window_Height, 117, WindowContents, VGroup, Child, m = MUI_NewObject("Textinputscroll.mcc", StringFrame, MUIA_CycleChain, 1, font ? MUIA_Font : TAG_IGNORE, font, TI(100), 1, TI(104), text, TAG_DONE), End, End, End; if (!app) return 20;
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(5); GetAttr(MUIA_Window_Window, win, (ULONG *)&w); if (!w) return 20; ActivateWindow(w); Delay(10); pump(3); SetAttrs(win, MUIA_Window_ActiveObject, m, TAG_DONE); pump(3);
    trp = *w->RPort; trp.Layer = NULL; if (!(trp.BitMap = AllocBitMap(640, 1, 8, 0, NULL))) return 20;
    for (k = 0; k < rounds; k++)
    {
        int n = 2 + rnd(6), bad = 0, first = -1, fx = 0, was = 0, is = 0; char did[64]; did[0] = 0;
        for (i = 0; i < n; i++)
        {
            static const char keys[] = "xWf B<<<Dlr^v[]NUd"; static const UBYTE id[] = { 47, 47, 47, 47, 38, 38, 38, 38, 36, 23, 24, 25, 26, 34, 35, 47, 31, 32 };
            int j = rnd(18); char c = keys[j] == 'N' ? '\n' : keys[j]; did[i] = keys[j]; did[i + 1] = 0;
            if (keys[j] == 'N') DoMethod(m, TI(22), "\n", -1); else DoMethod(m, TI(id[j]), c, 0);
        }
        for (y = w->BorderTop; y < w->Height - w->BorderBottom; y++) line(w, y, pix + y * 640);
        MUI_Redraw(m, MADF_DRAWOBJECT);
        for (y = w->BorderTop; y < w->Height - w->BorderBottom; y++) { line(w, y, now); for (x = 0; x < w->Width; x++) if (pix[y * 640 + x] != now[x]) { bad++; if (first < 0) { first = y; fx = x; was = pix[y * 640 + x]; is = now[x]; } } }
        if (w->WLayer->ClipRegion) { puts("a clip region was left"); bad++; }
        if (bad) printf("round %d \"%s\": %d pixels differ, from %d,%d: pen %d, should be %d (the text from %d to %d)\n", k, did, bad, fx, first, was, is, (int)_mleft(m), (int)_mright(m)), fflush(stdout); total += bad;
    }
    { ULONG c = 0; GetAttr(TI(104), m, &c); printf("%d characters, were %d\n", (int)strlen((char *)c), (int)strlen(text)); }
    printf("%d rounds, %d pixels differ\n", rounds, total); if (argc > 3) pump(500);
    FreeBitMap(trp.BitMap); MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
