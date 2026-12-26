/* setsgets: attributes MUI takes after OM_NEW or before the first layout, and answers: the inner spacing, a virtual
 * group's position set before the window opens, a frame title, Prop's gets, the iconify title. ARG: the version to open. */
#include <stdio.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define IconifyTitle 0x80422cb8
#define GadgetGadget 0x8042ec1a
static void g(const char *n, Object *o, ULONG a) { ULONG v = 77, r = GetAttr(a, o, &v); printf("%s: %ld %ld\n", n, r, (LONG)v); fflush(stdout); }
int main(int argc, char **argv)
{
    Object *app, *win, *t, *vg, *p, *vis; ULONG s; char *str;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", argc > 1 ? atoi(argv[1]) : 19))) return 20;
    printf("muimaster %d.%d\n", MUIMasterBase->lib_Version, MUIMasterBase->lib_Revision);
    app = ApplicationObject, MUIA_Application_Base, "SETG", MUIA_Application_Title, "title", SubWindow, win = WindowObject, MUIA_Window_Title, "sets", MUIA_Window_Height, 80, WindowContents, VGroup,
        Child, t = TextObject, TextFrame, MUIA_Text_Contents, "text", End,
        Child, ScrollgroupObject, MUIA_Scrollgroup_Contents, vg = VirtgroupObject, VirtualFrame, Child, vis = RectangleObject, MUIA_FixHeight, 400, MUIA_FixWidth, 60, End, End, End,
        Child, p = PropObject, PropFrame, MUIA_Prop_Horiz, TRUE, MUIA_Prop_Entries, 10, MUIA_Prop_Visible, 2, MUIA_Prop_DeltaFactor, 3, MUIA_FixHeight, 8, End,
        End, End, End;
    if (!app) return 20;
    SetAttrs(t, MUIA_InnerLeft, 9, MUIA_InnerTop, 5, MUIA_InnerRight, 1, MUIA_InnerBottom, 2, TAG_DONE);
    g("InnerLeft", t, MUIA_InnerLeft); g("InnerTop", t, MUIA_InnerTop); g("InnerRight", t, MUIA_InnerRight); g("InnerBottom", t, MUIA_InnerBottom);
    SetAttrs(vg, MUIA_Virtgroup_Top, 50, TAG_DONE); g("Virtgroup_Top before", vg, MUIA_Virtgroup_Top);
    g("Prop_Horiz", p, MUIA_Prop_Horiz); g("Prop_DeltaFactor", p, MUIA_Prop_DeltaFactor); g("Prop gadget closed", p, GadgetGadget);
    str = (char *)1; s = GetAttr(IconifyTitle, app, (ULONG *)&str); printf("IconifyTitle: %ld %s\n", s, str == (char *)1 ? "1" : str ? str : "NULL");
    SetAttrs(app, IconifyTitle, "short", TAG_DONE); str = NULL; s = GetAttr(IconifyTitle, app, (ULONG *)&str); printf("IconifyTitle set: %ld %s\n", s, str ? str : "NULL");
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); DoMethod(app, MUIM_Application_NewInput, &s); Delay(10);
    g("Virtgroup_Top open", vg, MUIA_Virtgroup_Top); printf("child at %d in the group\n", _top(vis) - _mtop(vg));
    printf("text inner box %d %d %d %d\n", _mleft(t) - _left(t), _mtop(t) - _top(t), _right(t) - _mright(t), _bottom(t) - _mbottom(t));
    { ULONG v = 0; GetAttr(GadgetGadget, p, &v); printf("Prop gadget open: %s\n", v ? "yes" : "NULL"); }
    SetAttrs(t, MUIA_InnerLeft, 20, TAG_DONE); printf("InnerLeft 20 set while open: %d\n", _mleft(t) - _left(t));
    SetAttrs(win, MUIA_Window_Open, FALSE, TAG_DONE); SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); printf("reopened: %d, group top ", _mleft(t) - _left(t)); g("", vg, MUIA_Virtgroup_Top);
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
