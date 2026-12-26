/* tisize: Textinput.mcc's and Textinputscroll.mcc's sizes (min, default, max) for each attribute that matters, and what
 * they answer; the default font is the Workbench's (topaz 8). For the original (MUI 3.8 or OpenMUI) and OpenMUI's own. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define TI(x) (((TAG_USER) | ((1307 << 16) + 0x712)) + (x))
static const char S1[] = "some text", S3[] = "first line\nsecond longer line here\nthird\n\nfifth", SW[] = "a long line of words that goes on and on well past forty characters so that it is wrapped somewhere\nshort";
static struct T { const char *name; int scroll; ULONG t[12]; } tests[] = {
 { "single", 0, { TI(104), (ULONG)S1 } }, { "single, empty", 0, { TI(104), (ULONG)"" } }, { "single NoInput", 0, { TI(104), (ULONG)S1, TI(136), 1 } },
 { "single SetMin", 0, { TI(104), (ULONG)S1, TI(137), 1 } }, { "single SetMax", 0, { TI(104), (ULONG)S1, TI(138), 1 } }, { "single SetMin SetMax", 0, { TI(104), (ULONG)S1, TI(137), 1, TI(138), 1 } },
 { "NoInput SetMin", 0, { TI(104), (ULONG)S1, TI(136), 1, TI(137), 1 } }, { "single MinimumWidth 100", 0, { TI(104), (ULONG)S1, TI(156), 100 } }, { "single MaxLen 20", 0, { TI(104), (ULONG)S1, TI(101), 20 } },
 { "multi", 0, { TI(100), 1, TI(104), (ULONG)S3 } }, { "multi, empty", 0, { TI(100), 1, TI(104), (ULONG)"" } }, { "multi NoInput", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(136), 1 } },
 { "multi AutoExpand", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(103), 1 } }, { "multi SetMin", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(137), 1 } }, { "multi SetVMin", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(143), 1 } }, { "multi SetVMax", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(139), 1 } },
 { "multi SetVMax 0", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(139), 0 } }, { "multi SetMax", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(138), 1 } }, { "multi MaxLines 3", 0, { TI(100), 1, TI(104), (ULONG)S3, TI(102), 3 } }, { "multi WordWrap 40", 0, { TI(100), 1, TI(104), (ULONG)SW, TI(118), 40 } },
 { "multi WordWrap 40 SetMin SetVMin", 0, { TI(100), 1, TI(104), (ULONG)SW, TI(118), 40, TI(137), 1, TI(143), 1 } }, { "multi long", 0, { TI(100), 1, TI(104), (ULONG)SW } }, { "multi long NoInput", 0, { TI(100), 1, TI(104), (ULONG)SW, TI(136), 1 } },
 { "scroll", 1, { TI(100), 1, TI(104), (ULONG)S3 } }, { "scroll NoInput", 1, { TI(100), 1, TI(104), (ULONG)S3, TI(136), 1 } }, { "scroll VertScrollerOnly", 1, { TI(100), 1, TI(104), (ULONG)S3, TI(135), 1 } }, { "scroll SetVMin", 1, { TI(100), 1, TI(104), (ULONG)S3, TI(143), 1 } } };
int main(void)
{
    Object *app, *win, *g, *o[40]; int i, n = sizeof(tests) / sizeof(*tests), first; struct Library *l;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    for (first = 0; first < n; first += 9)
    {
        app = ApplicationObject, MUIA_Application_Base, "TISZ", SubWindow, win = WindowObject, MUIA_Window_Title, "tisize", WindowContents, g = VirtgroupObject, End, End, End;
        if (!app) return 20;
        for (i = first; i < n && i < first + 9; i++) if ((o[i] = MUI_NewObject(tests[i].scroll ? "Textinputscroll.mcc" : "Textinput.mcc", MUIA_Frame, MUIV_Frame_String, TAG_MORE, tests[i].t))) DoMethod(g, OM_ADDMEMBER, o[i]); else printf("%s: no object\n", tests[i].name);
        SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE);
        if (_win(g) == NULL || !(_flags(g) & 1)) printf("window not open\n");
        for (i = first; i < n && i < first + 9; i++) if (o[i]) { ULONG c = 0, ln = 77, ml = 77, mx = 77, ww = 77, rc = GetAttr(TI(129), o[i], &ln); GetAttr(TI(100), o[i], &ml); GetAttr(TI(101), o[i], &mx); GetAttr(TI(118), o[i], &ww); GetAttr(TI(104), o[i], &c);
            printf("%-33s w %3d %3d %5d  h %3d %3d %5d  lines %ld(%ld) multi %ld maxlen %ld wrap %ld len %d\n", tests[i].name, _minwidth(o[i]), _defwidth(o[i]), _maxwidth(o[i]), _minheight(o[i]), _defheight(o[i]), _maxheight(o[i]), ln, rc, ml, mx, ww, c ? (int)strlen((char *)c) : -1); fflush(stdout); }
        MUI_DisposeObject(app);
    }
    CloseLibrary(MUIMasterBase); return 0;
}
