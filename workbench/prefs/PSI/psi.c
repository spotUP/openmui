/*
 * PSI: OpenMUI's public screen inspector, for muiscreen.library. Edits the
 * descriptions in ENV:OpenMUI/PublicScreens.iff (Use) and ENVARC: (Save),
 * opens and closes the screens; started from the settings program's
 * "Call Inspector". Written for OpenMUI after MUI 3.8's PSI's functions
 * (~/Projects/Knowledge/amiga/mui-38-muiscreen-library.md); its own code.
 *
 *   PSI [NAME screen] [OPEN] [CLOSE]
 *   without OPEN/CLOSE: the window; with them: that screen opened or
 *   closed, nothing shown (return code 5 when that failed, 10 for a bad
 *   command line).
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/rdargs.h>
#include <graphics/displayinfo.h>
#include <libraries/asl.h>
#include <libraries/gadtools.h>
#include <libraries/mui.h>
#include <libraries/muiscreen.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <proto/muiscreen.h>
#include <clib/alib_protos.h>
#include <string.h>
#include <stdio.h>

#ifndef IPTR
#define IPTR ULONG
#endif
#ifndef MUICFG_PublicScreen
#define MUICFG_PublicScreen 0x24
#endif
#ifndef MUIM_Application_SetConfigItem
#define MUIM_Application_SetConfigItem 0x80424a80
#endif

static const char version[] = "$VER: PSI 1.0 (06.12.2026) OpenMUI";

#define FILE_USE "ENV:OpenMUI/PublicScreens.iff"
#define FILE_SAVE "ENVARC:OpenMUI/PublicScreens.iff"
#define FILE_MUI "ENV:MUI/PublicScreens.iff"

struct Library *MUIMasterBase, *MUIScreenBase;

/* one screen: its description and its edit window */
struct Entry
{
    struct MUI_PubScreenDesc *d;
    Object *win;
    struct EditGadgets *g;
    ULONG serial;   /* its edit window's ReturnIDs: not the list position,
                     * which a Delete above it changes */
};

enum {
    ID_NEW = 1, ID_COPY, ID_DELETE, ID_EDIT, ID_OPEN, ID_CLOSE, ID_JUMP,
    ID_SAVE, ID_USE, ID_CANCEL, ID_LASTSAVED, ID_RESTORE, ID_ABOUT,
    /* an edit window's: ID_EDITWIN + serial * 4 + EDIT_OK, _CANCEL, _MODE */
    ID_EDITWIN = 0x1000, EDIT_OK = 0, EDIT_CANCEL, EDIT_MODE
};

static Object *app, *win, *list;
static char modebuf[DISPLAYNAMELEN + 16];

static const char *pen_names[] = {
    "Detail", "Block", "Text", "Shine", "Shadow", "Fill", "Fill text",
    "Background", "Highlight text", "Bar detail", "Bar block", "Bar trim", NULL };
static const char *pen_choices[] = {
    "Colour 0", "Colour 1", "Colour 2", "Colour 3",
    "Last colour 4", "Last colour 3", "Last colour 2", "Last colour 1", NULL };
static const char *overscan_names[] = { "Text", "Standard", "Maximum", "Video", NULL };
static const char *pal_names[] = {
    "Colour 0", "Colour 1", "Colour 2", "Colour 3",
    "Last colour 4", "Last colour 3", "Last colour 2", "Last colour 1", NULL };
static const char *pages[] = { "Attributes", "Display", "Colours", NULL };

/* ---- the list ---- */

static const char *mode_name(ULONG id)
{
    struct NameInfo ni;

    if (GetDisplayInfoData(NULL, (UBYTE *)&ni, sizeof(ni), DTAG_NAME, id) > 0)
        snprintf(modebuf, sizeof(modebuf), "%s", ni.Name);
    else
        snprintf(modebuf, sizeof(modebuf), "0x%08lx", id);
    return modebuf;
}

static BOOL is_open(const char *name)
{
    struct Screen *s = LockPubScreen((STRPTR)name);

    if (s)
        UnlockPubScreen(NULL, s);
    return s != NULL;
}

static char namebuf[48];

static LONG display_func(struct Hook *h, char **col, struct Entry *e)
{
    if (!e)
    {
        col[0] = "\33bName";
        col[1] = "\33bDisplay mode";
        col[2] = "\33bOpen";
        return 0;
    }
    snprintf(namebuf, sizeof(namebuf), "%s", e->d->Name);
    col[0] = namebuf;
    col[1] = (char *)mode_name(e->d->DisplayID);
    col[2] = is_open(e->d->Name) ? "\33c*" : "";
    return 0;
}

static struct Hook display_hook = { { NULL, NULL }, (HOOKFUNC)HookEntry, (HOOKFUNC)display_func, NULL };

static struct Entry *entry_new(struct MUI_PubScreenDesc *src)
{
    static ULONG serial;
    struct Entry *e = AllocVec(sizeof(*e), MEMF_CLEAR);

    if (e && !(e->d = MUIS_AllocPubScreenDesc(src)))
    {
        FreeVec(e);
        e = NULL;
    }
    if (e)
        e->serial = serial++;
    return e;
}

static void edit_close(struct Entry *e);

static void entry_free(struct Entry *e)
{
    edit_close(e);
    MUIS_FreePubScreenDesc(e->d);
    FreeVec(e);
}

static struct Entry *entry_at(LONG i)
{
    struct Entry *e = NULL;

    DoMethod(list, MUIM_List_GetEntry, i, (IPTR)&e);
    return e;
}

/* the entry whose edit window has this serial, or NULL */
static struct Entry *entry_serial(ULONG serial)
{
    struct Entry *e;
    LONG i;

    for (i = 0; (e = entry_at(i)); i++)
        if (e->serial == serial)
            break;
    return e;
}

static void list_clear(void)
{
    struct Entry *e;

    while ((e = entry_at(0)))
    {
        DoMethod(list, MUIM_List_Remove, 0);
        entry_free(e);
    }
}

/* the descriptions of a file into the list; FALSE: no such file */
static BOOL load(const char *file)
{
    APTR pf = MUIS_OpenPubFile((STRPTR)file, MODE_OLDFILE);
    struct MUI_PubScreenDesc *d;

    if (!pf)
        return FALSE;
    set(list, MUIA_List_Quiet, TRUE);
    list_clear();
    while ((d = MUIS_ReadPubFile(pf)))
    {
        struct Entry *e = entry_new(d);
        if (e)
            DoMethod(list, MUIM_List_InsertSingle, (IPTR)e, MUIV_List_Insert_Bottom);
    }
    MUIS_ClosePubFile(pf);
    set(list, MUIA_List_Quiet, FALSE);
    return TRUE;
}

static BOOL write_file(const char *file)
{
    APTR pf;
    struct Entry *e;
    LONG i;
    BOOL ok = TRUE;
    char drawer[64];
    BPTR lock;

    /* the drawer, if it is not there yet */
    snprintf(drawer, sizeof(drawer), "%s", file);
    *PathPart(drawer) = 0;
    if ((lock = CreateDir(drawer)))
        UnLock(lock);
    if (!(pf = MUIS_OpenPubFile((STRPTR)file, MODE_NEWFILE)))
        return FALSE;
    for (i = 0; (e = entry_at(i)); i++)
        ok &= MUIS_WritePubFile(pf, e->d);
    MUIS_ClosePubFile(pf);
    return ok;
}

/* ---- the edit window ---- */

struct EditGadgets
{
    Object *name, *title, *font, *bg, *flags[7], *mode, *width, *height, *depth,
        *overscan, *palette, *pens[12];
    struct MUI_Palette_Entry pal[9];
    ULONG modeid;
};

static UBYTE *flag_field(struct MUI_PubScreenDesc *d, int i)
{
    UBYTE *f[7] = { &d->AutoScroll, &d->NoDrag, &d->Exclusive, &d->Interleaved,
        &d->Behind, &d->AutoClose, &d->CloseGadget };
    return f[i];
}

static const char *flag_names[] = { "Auto scroll", "Not draggable", "Exclusive",
    "Interleaved", "Open behind", "Close when the last window leaves",
    "Close gadget", NULL };

static Object *label(const char *s)
{
    return TextObject, MUIA_Text_Contents, (IPTR)s, MUIA_Text_PreParse, (IPTR)"\33r",
        MUIA_Weight, 0, MUIA_InnerLeft, 0, MUIA_InnerRight, 0, End;
}

static void edit_mode_text(struct EditGadgets *g)
{
    set(g->mode, MUIA_Text_Contents, (IPTR)mode_name(g->modeid));
}

static void edit_close(struct Entry *e)
{
    if (!e->win)
        return;
    set(e->win, MUIA_Window_Open, FALSE);
    DoMethod(app, OM_REMMEMBER, (IPTR)e->win);
    MUI_DisposeObject(e->win);
    FreeVec(e->g);
    e->win = NULL;
    e->g = NULL;
}

static void edit_open(struct Entry *e)
{
    struct MUI_PubScreenDesc *d = e->d;
    struct EditGadgets *g;
    Object *flaggroup, *pengroup, *ok, *cancel, *modebutton;
    int i;

    if (e->win)
    {
        DoMethod(e->win, MUIM_Window_ToFront);
        set(e->win, MUIA_Window_Activate, TRUE);
        return;
    }
    if (!(g = AllocVec(sizeof(*g), MEMF_CLEAR)))
        return;
    for (i = 0; i < 8; i++)
    {
        g->pal[i].mpe_ID = i;
        g->pal[i].mpe_Red = d->Palette[i].red;
        g->pal[i].mpe_Green = d->Palette[i].green;
        g->pal[i].mpe_Blue = d->Palette[i].blue;
        g->pal[i].mpe_Group = 0;
    }
    g->pal[8].mpe_ID = MUIV_Palette_Entry_End;
    g->modeid = d->DisplayID;
    flaggroup = ColGroup(2), End;
    pengroup = ColGroup(4), End;
    e->win = WindowObject,
        MUIA_Window_Title, (IPTR)d->Name,
        MUIA_Window_ID, MAKE_ID('P','S','I','E'),
        WindowContents, VGroup,
            Child, RegisterGroup(pages),
                MUIA_CycleChain, 1,
                Child, VGroup,
                    Child, ColGroup(2),
                        Child, label("Public name:"),
                        Child, g->name = StringObject, StringFrame, MUIA_CycleChain, 1,
                            MUIA_String_MaxLen, PSD_MAXLEN_NAME,
                            MUIA_String_Contents, (IPTR)d->Name, End,
                        Child, label("Screen title:"),
                        Child, g->title = StringObject, StringFrame, MUIA_CycleChain, 1,
                            MUIA_String_MaxLen, PSD_MAXLEN_TITLE,
                            MUIA_String_Contents, (IPTR)d->Title, End,
                        Child, label("Font:"),
                        Child, PopaslObject, MUIA_Popasl_Type, ASL_FontRequest,
                            MUIA_Popstring_String, g->font = StringObject, StringFrame,
                                MUIA_CycleChain, 1, MUIA_String_MaxLen, PSD_MAXLEN_FONT,
                                MUIA_String_Contents, (IPTR)d->Font, End,
                            MUIA_Popstring_Button, PopButton(MUII_PopUp), End,
                        Child, label("Background:"),
                        Child, PopaslObject, MUIA_Popasl_Type, ASL_FileRequest,
                            MUIA_Popstring_String, g->bg = StringObject, StringFrame,
                                MUIA_CycleChain, 1, MUIA_String_MaxLen, PSD_MAXLEN_BACKGROUND,
                                MUIA_String_Contents, (IPTR)d->Background, End,
                            MUIA_Popstring_Button, PopButton(MUII_PopFile), End,
                        End,
                    Child, HGroup, Child, HSpace(0), Child, flaggroup, Child, HSpace(0), End,
                    Child, VSpace(0),
                    End,
                Child, VGroup,
                    Child, ColGroup(2),
                        Child, label("Display mode:"),
                        Child, HGroup,
                            Child, g->mode = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End,
                            Child, modebutton = SimpleButton("_Select..."),
                            End,
                        Child, label("Width:"),
                        Child, g->width = SliderObject, MUIA_CycleChain, 1,
                            MUIA_Numeric_Min, 320, MUIA_Numeric_Max, 2048,
                            MUIA_Numeric_Value, d->DisplayWidth, End,
                        Child, label("Height:"),
                        Child, g->height = SliderObject, MUIA_CycleChain, 1,
                            MUIA_Numeric_Min, 200, MUIA_Numeric_Max, 2048,
                            MUIA_Numeric_Value, d->DisplayHeight, End,
                        Child, label("Depth:"),
                        Child, g->depth = SliderObject, MUIA_CycleChain, 1,
                            MUIA_Numeric_Min, 1, MUIA_Numeric_Max, 8,
                            MUIA_Numeric_Value, d->DisplayDepth, End,
                        Child, label("Overscan:"),
                        Child, g->overscan = CycleObject, MUIA_CycleChain, 1,
                            MUIA_Cycle_Entries, (IPTR)overscan_names,
                            MUIA_Cycle_Active, d->OverscanType, End,
                        End,
                    Child, VSpace(0),
                    End,
                Child, HGroup,
                    Child, VGroup, GroupFrameT("Palette"),
                        Child, g->palette = PaletteObject, MUIA_CycleChain, 1,
                            MUIA_Palette_Entries, (IPTR)g->pal,
                            MUIA_Palette_Names, (IPTR)pal_names,
                            MUIA_Palette_Groupable, FALSE, End,
                        End,
                    Child, VGroup, GroupFrameT("System pens"),
                        Child, pengroup,
                        Child, VSpace(0),
                        End,
                    End,
                End,
            Child, HGroup,
                Child, ok = SimpleButton("_OK"),
                Child, HSpace(0),
                Child, cancel = SimpleButton("_Cancel"),
                End,
            End,
        End;
    if (!e->win)
    {
        FreeVec(g);
        return;
    }
    e->g = g;
    edit_mode_text(g);
    DoMethod(flaggroup, MUIM_Group_InitChange);
    for (i = 0; i < 7; i++)
    {
        g->flags[i] = MUI_MakeObject(MUIO_Checkmark, (IPTR)flag_names[i]);
        if (!g->flags[i])
            continue;
        set(g->flags[i], MUIA_Selected, *flag_field(d, i) != 0);
        set(g->flags[i], MUIA_CycleChain, 1);
        DoMethod(flaggroup, OM_ADDMEMBER, (IPTR)g->flags[i]);
        DoMethod(flaggroup, OM_ADDMEMBER, (IPTR)LLabel1((char *)flag_names[i]));
    }
    DoMethod(flaggroup, MUIM_Group_ExitChange);
    DoMethod(pengroup, MUIM_Group_InitChange);
    for (i = 0; i < 12; i++)
    {
        LONG p = d->SystemPens[i];
        DoMethod(pengroup, OM_ADDMEMBER, (IPTR)label(pen_names[i]));
        g->pens[i] = CycleObject, MUIA_CycleChain, 1, MUIA_Cycle_Entries, (IPTR)pen_choices,
            MUIA_Cycle_Active, p < 0 ? 8 + p : (p > 3 ? 3 : p), End;
        if (g->pens[i])
            DoMethod(pengroup, OM_ADDMEMBER, (IPTR)g->pens[i]);
    }
    DoMethod(pengroup, MUIM_Group_ExitChange);
    DoMethod(app, OM_ADDMEMBER, (IPTR)e->win);
    set(ok, MUIA_CycleChain, 1);
    set(cancel, MUIA_CycleChain, 1);
    set(modebutton, MUIA_CycleChain, 1);
    DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
        MUIM_Application_ReturnID, ID_EDITWIN + e->serial * 4 + EDIT_OK);
    DoMethod(cancel, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
        MUIM_Application_ReturnID, ID_EDITWIN + e->serial * 4 + EDIT_CANCEL);
    DoMethod(e->win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2,
        MUIM_Application_ReturnID, ID_EDITWIN + e->serial * 4 + EDIT_CANCEL);
    DoMethod(modebutton, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
        MUIM_Application_ReturnID, ID_EDITWIN + e->serial * 4 + EDIT_MODE);
    set(e->win, MUIA_Window_Open, TRUE);
}

/* the edit window's values into the description */
static void edit_apply(struct Entry *e)
{
    struct EditGadgets *g = e->g;
    struct MUI_PubScreenDesc *d = e->d;
    STRPTR s = NULL;
    IPTR v = 0;
    int i;

    get(g->name, MUIA_String_Contents, &s);
    strncpy(d->Name, s, PSD_MAXLEN_NAME - 1);
    get(g->title, MUIA_String_Contents, &s);
    strncpy(d->Title, s, PSD_MAXLEN_TITLE - 1);
    get(g->font, MUIA_String_Contents, &s);
    strncpy(d->Font, s, PSD_MAXLEN_FONT - 1);
    get(g->bg, MUIA_String_Contents, &s);
    strncpy(d->Background, s, PSD_MAXLEN_BACKGROUND - 1);
    for (i = 0; i < 7; i++)
        if (g->flags[i])
        {
            get(g->flags[i], MUIA_Selected, &v);
            *flag_field(d, i) = v ? 1 : 0;
        }
    d->DisplayID = g->modeid;
    get(g->width, MUIA_Numeric_Value, &v); d->DisplayWidth = v;
    get(g->height, MUIA_Numeric_Value, &v); d->DisplayHeight = v;
    get(g->depth, MUIA_Numeric_Value, &v); d->DisplayDepth = v;
    get(g->overscan, MUIA_Cycle_Active, &v); d->OverscanType = v;
    for (i = 0; i < 8; i++)
    {
        d->Palette[i].red = g->pal[i].mpe_Red;
        d->Palette[i].green = g->pal[i].mpe_Green;
        d->Palette[i].blue = g->pal[i].mpe_Blue;
    }
    for (i = 0; i < 12; i++)
        if (g->pens[i])
        {
            get(g->pens[i], MUIA_Cycle_Active, &v);
            d->SystemPens[i] = v < 4 ? v : (LONG)v - 8;
        }
    d->Changed = TRUE;
}

/* the screen mode requester for the edit window's display page */
static void edit_mode(struct Entry *e)
{
    struct EditGadgets *g = e->g;
    struct ScreenModeRequester *req;
    IPTR w = 0, h = 0, depth = 0, os = 0;

    get(g->width, MUIA_Numeric_Value, &w);
    get(g->height, MUIA_Numeric_Value, &h);
    get(g->depth, MUIA_Numeric_Value, &depth);
    get(g->overscan, MUIA_Cycle_Active, &os);
    req = MUI_AllocAslRequestTags(ASL_ScreenModeRequest,
        ASLSM_TitleText, (IPTR)"Display mode", ASLSM_InitialDisplayID, g->modeid,
        ASLSM_InitialDisplayWidth, w, ASLSM_InitialDisplayHeight, h,
        ASLSM_InitialDisplayDepth, depth, ASLSM_InitialOverscanType, os + 1,
        ASLSM_DoWidth, TRUE, ASLSM_DoHeight, TRUE, ASLSM_DoDepth, TRUE,
        ASLSM_DoOverscanType, TRUE, TAG_DONE);
    if (!req)
        return;
    if (MUI_AslRequestTags(req, TAG_DONE))
    {
        g->modeid = req->sm_DisplayID;
        set(g->width, MUIA_Numeric_Value, req->sm_DisplayWidth);
        set(g->height, MUIA_Numeric_Value, req->sm_DisplayHeight);
        set(g->depth, MUIA_Numeric_Value, req->sm_DisplayDepth);
        set(g->overscan, MUIA_Cycle_Active, req->sm_OverscanType > 0 ? req->sm_OverscanType - 1 : 0);
        edit_mode_text(g);
    }
    MUI_FreeAslRequest(req);
}

/* ---- the command line ---- */

static int command_line(const char *name, BOOL open, BOOL close)
{
    APTR pf;
    struct MUI_PubScreenDesc *d;
    int rc = 5;

    if (close)
    {
        BOOL ok = MUIS_ClosePubScreen((STRPTR)name);
        Printf(ok ? "Screen closed\n" : "Failed to close screen\n");
        return ok ? 0 : 5;
    }
    if (!(pf = MUIS_OpenPubFile(FILE_USE, MODE_OLDFILE))
        && !(pf = MUIS_OpenPubFile(FILE_MUI, MODE_OLDFILE)))
    {
        Printf("Screen not found\n");
        return 5;
    }
    while ((d = MUIS_ReadPubFile(pf)))
        if (!Stricmp(d->Name, (STRPTR)name))
            break;
    if (!d)
        Printf("Screen not found\n");
    else if (MUIS_OpenPubScreen(d))
    {
        Printf("Screen opened\n");
        rc = 0;
    }
    else
        Printf("Failed to open screen\n");
    MUIS_ClosePubFile(pf);
    return rc;
}

/* ---- main ---- */

static struct NewMenu menu[] = {
    { NM_TITLE, "Project", NULL, 0, 0, NULL },
    { NM_ITEM, "About...", "?", 0, 0, (APTR)ID_ABOUT },
    { NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL },
    { NM_ITEM, "Quit", "Q", 0, 0, (APTR)MUIV_Application_ReturnID_Quit },
    { NM_TITLE, "Edit", NULL, 0, 0, NULL },
    { NM_ITEM, "Last saved", "L", 0, 0, (APTR)ID_LASTSAVED },
    { NM_ITEM, "Restore", "R", 0, 0, (APTR)ID_RESTORE },
    { NM_END, NULL, NULL, 0, 0, NULL }
};

int main(int argc, char **argv)
{
    static const char tmpl[] = "NAME,OPEN/S,CLOSE/S";
    LONG args[3] = { 0, 0, 0 };
    struct RDArgs *rda = NULL;
    Object *b[10];
    struct MUIS_InfoClient ic;
    ULONG sigs = 0;
    int rc = 0;
    LONG id;
    BOOL running = TRUE;

    if (!(MUIScreenBase = OpenLibrary("muiscreen.library", 19)))
    {
        if (argc)
            Printf("PSI needs muiscreen.library\n");
        return 20;
    }
    if (argc)
    {
        if (!(rda = ReadArgs((STRPTR)tmpl, args, NULL)))
        {
            Printf("Syntax Error in command line\n");
            CloseLibrary(MUIScreenBase);
            return 10;
        }
        if (args[1] || args[2])
        {
            rc = args[0] ? command_line((char *)args[0], args[1], args[2]) : 10;
            if (!args[0])
                Printf("Syntax Error in command line\n");
            FreeArgs(rda);
            CloseLibrary(MUIScreenBase);
            return rc;
        }
    }
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19)))
    {
        if (rda) FreeArgs(rda);
        CloseLibrary(MUIScreenBase);
        return 20;
    }
    app = ApplicationObject,
        MUIA_Application_Title, (IPTR)"PSI",
        MUIA_Application_Version, (IPTR)version,
        MUIA_Application_Copyright, (IPTR)"OpenMUI",
        MUIA_Application_Description, (IPTR)"Public screen inspector",
        MUIA_Application_Base, (IPTR)"PSI",
        MUIA_Application_Menustrip, (IPTR)MUI_MakeObject(MUIO_MenustripNM, (IPTR)menu, 0),
        SubWindow, (IPTR)(win = WindowObject,
            MUIA_Window_Title, (IPTR)"Public Screen Inspector",
            MUIA_Window_ID, MAKE_ID('P','S','I','M'),
            WindowContents, VGroup,
                Child, HGroup,
                    Child, ListviewObject, MUIA_CycleChain, 1,
                        MUIA_Listview_List, (IPTR)(list = ListObject, InputListFrame,
                            MUIA_List_Format, (IPTR)"BAR,BAR,",
                            MUIA_List_Title, TRUE,
                            MUIA_List_MinLineHeight, 0,
                            MUIA_List_AdjustWidth, TRUE,
                            MUIA_List_DisplayHook, (IPTR)&display_hook, End),
                        End,
                    Child, VGroup, MUIA_Weight, 0,
                        Child, b[0] = SimpleButton("_New"),
                        Child, b[1] = SimpleButton("Co_py"),
                        Child, b[2] = SimpleButton("_Delete"),
                        Child, b[3] = SimpleButton("_Edit"),
                        Child, VSpace(0),
                        Child, b[4] = SimpleButton("_Open"),
                        Child, b[5] = SimpleButton("C_lose"),
                        Child, b[6] = SimpleButton("_Jump"),
                        End,
                    End,
                Child, HGroup,
                    Child, b[7] = SimpleButton("_Save"),
                    Child, HSpace(0),
                    Child, b[8] = SimpleButton("_Use"),
                    Child, HSpace(0),
                    Child, b[9] = SimpleButton("_Cancel"),
                    End,
                End,
            End),
        End;
    if (!app)
    {
        CloseLibrary(MUIMasterBase);
        if (rda) FreeArgs(rda);
        CloseLibrary(MUIScreenBase);
        return 20;
    }
    for (id = 0; id < 10; id++)
    {
        /* MUIO buttons are not in the cycle chain by themselves */
        set(b[id], MUIA_CycleChain, 1);
        DoMethod(b[id], MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
            MUIM_Application_ReturnID, ID_NEW + id);
    }
    DoMethod(list, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, (IPTR)app, 2,
        MUIM_Application_ReturnID, ID_EDIT);
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2,
        MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    if (!load(FILE_USE))
        load(FILE_MUI);
    if (args[0])
    {
        struct Entry *e;
        for (id = 0; (e = entry_at(id)); id++)
            if (!Stricmp(e->d->Name, (STRPTR)args[0]))
                set(list, MUIA_List_Active, id);
    }
    ic.task = FindTask(NULL);
    ic.sigbit = SIGBREAKF_CTRL_E;
    MUIS_AddInfoClient(&ic);
    set(win, MUIA_Window_Open, TRUE);

    while (running)
    {
        struct Entry *e;
        LONG active = MUIV_List_Active_Off;

        id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        get(list, MUIA_List_Active, &active);
        e = active >= 0 ? entry_at(active) : NULL;
        if (id >= ID_EDITWIN)
        {
            ULONG which = (id - ID_EDITWIN) & 3;
            struct Entry *ed = entry_serial((id - ID_EDITWIN) >> 2);
            if (ed && ed->win)
            {
                if (which == EDIT_MODE)
                    edit_mode(ed);
                else
                {
                    if (which == EDIT_OK)
                        edit_apply(ed);
                    edit_close(ed);
                    DoMethod(list, MUIM_List_Redraw, MUIV_List_Redraw_All);
                }
            }
            id = 0;
        }
        switch (id)
        {
        case MUIV_Application_ReturnID_Quit:
        case ID_CANCEL:
            running = FALSE;
            break;
        case ID_NEW:
        case ID_COPY:
            if (id == ID_COPY && !e)
                break;
            {
                struct Entry *n = entry_new(id == ID_COPY ? e->d : NULL);
                if (n)
                {
                    if (id == ID_COPY)
                    {
                        char copy[PSD_MAXLEN_NAME];
                        snprintf(copy, sizeof(copy), ">%s", e->d->Name);
                        strcpy(n->d->Name, copy);
                        n->d->UserData = NULL;
                    }
                    DoMethod(list, MUIM_List_InsertSingle, (IPTR)n, MUIV_List_Insert_Bottom);
                    set(list, MUIA_List_Active, MUIV_List_Active_Bottom);
                    edit_open(n);
                }
            }
            break;
        case ID_DELETE:
            if (e)
            {
                MUIS_ClosePubScreen(e->d->Name);
                DoMethod(list, MUIM_List_Remove, active);
                entry_free(e);
            }
            break;
        case ID_EDIT:
            if (e)
                edit_open(e);
            break;
        case ID_OPEN:
            if (e && !MUIS_OpenPubScreen(e->d))
                DisplayBeep(NULL);
            DoMethod(list, MUIM_List_Redraw, MUIV_List_Redraw_All);
            break;
        case ID_CLOSE:
            if (e && !MUIS_ClosePubScreen(e->d->Name))
                DisplayBeep(NULL);
            break;
        case ID_JUMP:
            if (e && is_open(e->d->Name))
                DoMethod(app, MUIM_Application_SetConfigItem, MUICFG_PublicScreen,
                    (IPTR)e->d->Name);
            break;
        case ID_SAVE:
            write_file(FILE_SAVE);
            /* fall through: Save is also Use */
        case ID_USE:
            if (!write_file(FILE_USE))
                DisplayBeep(NULL);
            running = FALSE;
            break;
        case ID_LASTSAVED:
            load(FILE_SAVE);
            break;
        case ID_RESTORE:
            if (!load(FILE_USE))
                load(FILE_MUI);
            break;
        case ID_ABOUT:
            MUI_Request(app, win, 0, (char *)"PSI", (char *)"*_OK",
                (char *)"\33cPSI 1.0\n\nOpenMUI's public screen inspector\n"
                "for muiscreen.library", TAG_DONE);
            break;
        }
        if (running && sigs)
        {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_E);
            if (sigs & SIGBREAKF_CTRL_C)
                running = FALSE;
            if (sigs & SIGBREAKF_CTRL_E)
                DoMethod(list, MUIM_List_Redraw, MUIV_List_Redraw_All);
        }
    }
    MUIS_RemInfoClient(&ic);
    set(win, MUIA_Window_Open, FALSE);
    list_clear();
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    if (rda)
        FreeArgs(rda);
    CloseLibrary(MUIScreenBase);
    return 0;
}
