/*
    Copyright  2002-2026, The AROS Development Team.
    All rights reserved.

*/

#include <string.h>
#include <stdio.h>

#include <exec/memory.h>

#include <libraries/asl.h>
#include <libraries/gadtools.h>
#include <libraries/mui.h>
#include <prefs/prefhdr.h>

#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <dos/var.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/iffparse.h>
#include <proto/muimaster.h>

#include <zune/prefswindow.h>

#include "systemp.h"
#include "buttonsp.h"
#include "groupsp.h"
#include "windowp.h"
#include "cyclesp.h"
#include "slidersp.h"
#include "scrollbarsp.h"
#include "listviewsp.h"
#include "stringsp.h"
#include "specialp.h"
#include "navigationp.h"
#include "framesp.h"
#include "themes.h"
#include "zunestuff.h"
#include "mui38import.h"

#define DEBUG 0
#include <aros/debug.h>

/************************************************************************/

#ifndef MAXFILENAMELENGTH
#define MAXFILENAMELENGTH 255
#endif

/************************************************************************/

#define MCC_Query(which) ({ \
    register struct Library *base __asm("a6") = mcclib; \
    register ULONG result __asm("d0") = (which); \
    __asm volatile("jsr a6@(-30:W)" : "+r"(result) : "r"(base) \
        : "d1", "a0", "a1", "cc", "memory"); \
    (struct MUI_CustomClass *)result; \
})


/* The name the Version command shows: OpenMUI and the release version
 * (the file VERSION, passed by the makefile). */
#define ZUNEVERSION "$VER: OpenMUI " ZUNE68_EDITION_NUMBER " (" OPENMUI_BUILD_DATE ") by Tobias Karlsson"

/* The catalogs (translations too) still say "Zune" in window titles and the
 * About menu item: show the same text with "OpenMUI" in its place. */
static char *openmui_text(const char *text, char *buf, size_t size)
{
    const char *z = strstr(text, "Zune");

    if (!z)
        return (char *)text;
    snprintf(buf, size, "%.*sOpenMUI%s", (int)(z - text), text, z + 4);
    return buf;
}

ULONG __stack = 65536;
struct Library *MUIMasterBase, *LocaleBase, *MUIScreenBase;
APTR *appaddr;
static int open_libs(void)
{
    MUIMasterBase = OpenLibrary("muimaster.library", 19);
    if (!MUIMasterBase) return 0;
    LocaleBase = OpenLibrary("locale.library", 38);
    MUIScreenBase = OpenLibrary("muiscreen.library", 0);
    return LocaleBase != NULL;
}
static void close_libs(void)
{
    if (MUIScreenBase) CloseLibrary(MUIScreenBase);
    if (LocaleBase) CloseLibrary(LocaleBase);
    if (MUIMasterBase) CloseLibrary(MUIMasterBase);
}


struct TagItem prefstags[] =
        {
        { ASLFR_DoPatterns,         (IPTR)TRUE       },
        { ASLFR_InitialPattern,     (IPTR)"#?.prefs" },
        { TAG_DONE,                 0                },
        };

/************************************************************************/

void load_prefs(CONST_STRPTR name);
BOOL save_prefs(CONST_STRPTR name, BOOL envarc);
void test_prefs(void);
void main_open_menu(void);
void main_saveas_menu(void);
void main_import_menu(void);
void restore_prefs(CONST_STRPTR name);

/************************************************************************/


static struct Hook main_open_menu_hook;
static struct Hook main_saveas_menu_hook;
static struct Hook main_import_menu_hook;
static struct Hook main_page_active_hook;
static struct Hook page_display_hook;

static Object *app;
static Object *open_menuitem;
static Object *saveas_menuitem;
static Object *import_menuitem;
static Object *aboutzune_menuitem;
static Object *quit_menuitem;
static Object *LastSavedConfigdata = NULL;
/* the settings of the file opened or imported last (open_file) */
static Object *OpenedConfigdata = NULL;
/* Only Test (including file import) changes the application's live prefs. */
static BOOL LiveTestActive = FALSE;
static STRPTR appname = NULL;

static Object *main_wnd;
static Object *main_page_list;
static Object *main_page_group; /* contains the selelected group */
static Object *main_page_group_displayed; /* The current displayed group */
static Object *main_page_space; /* a space object */

char titlebuf[255];
static char aboutbuf[64];

#ifdef PREFS_TIMING
static LONG ts_start = -1;
void ts(const char *what)
{
    struct DateStamp d;
    LONG t;
    DateStamp(&d);
    t = d.ds_Minute * 60 * 50 + d.ds_Tick;
    if (ts_start < 0) ts_start = t;
    Printf("%6ld ms %s\n", (t - ts_start) * 20, what);
    Flush(Output());
}
#define TS(x) ts(x)
#else
#define TS(x)
#endif

#ifdef PREFS_SIZES
/* the minimum size of every object under a page, four levels deep */
static void sizes_dump(Object *obj, int depth)
{
    struct List *l = (struct List *)XGET(obj, MUIA_Group_ChildList);
    Object *cstate = l ? (Object *)l->lh_Head : NULL, *child;
    static const char sp[] = "                ";

    while (cstate && (child = NextObject(&cstate)))
    {
        Class *c = OCLASS(child);
        while (c && !c->cl_ID) c = c->cl_Super;
        Printf("%s%3ld x %3ld %s\n", (LONG)(sp + 16 - 2 * depth),
            (LONG)_minwidth(child), (LONG)_minheight(child),
            (LONG)(c ? (CONST_STRPTR)c->cl_ID : (CONST_STRPTR)"?"));
        if (depth < 6)
            sizes_dump(child, depth + 1);
    }
}
#endif

void close_classes(void)
{
    delete_system_classes();
    delete_window_classes();
    delete_prefswindow_class();
    delete_listview_class();
}

int open_classes(void)
{
    if ((ClassListview_CLASS = create_listview_class()) != NULL)
    {
        if ((ClassPrefsWindow_CLASS = create_prefswindow_class()) != NULL)
            return 1;
    }

    close_classes();
    return 0;
}


#define MAX_PAGE_ENTRIES 100

/* the name field is set in init_gui() */
struct page_entry main_page_entries[MAX_PAGE_ENTRIES + 1] =
{
/*  {"Info", NULL, NULL, NULL, NULL, NULL}, */
    { "",   NULL, NULL, NULL, NULL, &_MUIP_System_desc     },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Windows_desc    },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Groups_desc     },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Buttons_desc    },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Cycles_desc     },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Sliders_desc    },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Scrollbars_desc },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Listviews_desc  },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Strings_desc    },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Navigation_desc },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Special_desc    },
    { "",   NULL, NULL, NULL, NULL, &_MUIP_Frames_desc     },
    { NULL, NULL, NULL, NULL, NULL, NULL                   },
};

struct MUI_CustomClass *create_class(const struct __MUIBuiltinClass *desc)
{
    return MUI_CreateCustomClass(NULL,MUIC_Settingsgroup,NULL,desc->datasize,desc->dispatcher);
}


/****************************************************************
 The display function for the page listview
*****************************************************************/
static void main_page_list_display(struct Hook *h, char **strings, struct page_entry *entry)
{
    if (entry)
    {
        sprintf(entry->mcp_imagespec, "\33O[%p]", (void *)entry->mcp_listimage);
        *strings++ = entry->mcp_imagespec;
        *strings   = entry->name;
    }
}


/****************************************************************
 Pages are made when first shown: making all 17 at start took more
 time than anything else but opening the window. A page made later
 shows the settings the others were last given (LastSavedConfigdata);
 everything that reads or replaces all pages' settings makes the
 missing ones first (all_pages()).
*****************************************************************/
static Object *page_group(struct page_entry *p)
{
    if (!p->group && p->cl)
    {
        if ((p->group = NewObject(p->cl->mcc_Class, NULL, TAG_DONE))
            && LastSavedConfigdata)
            DoMethod(p->group, MUIM_Settingsgroup_ConfigToGadgets,
                (IPTR)LastSavedConfigdata);
    }
    return p->group;
}

static void all_pages(void)
{
    struct page_entry *p;

    for (p = main_page_entries; p->name; p++)
        page_group(p);
}

/****************************************************************
 A page larger than the screen. The window opens in the stage of fonts
 and spacing it fits the screen in with the page shown first (MUI 3.8's
 fitting, window.c); a larger page shown later would be cut off at the
 screen's edge, so the window is opened again, which fits it once more
 from the application's stage down. The window's own share of its size
 (borders, spacing) is taken when it opens, while the root object's box
 still matches the window.
*****************************************************************/
static struct Hook main_refit_hook;
static LONG window_extra_w, window_extra_h;

static void window_extra(void)
{
    struct Window *w = (struct Window *)XGET(main_wnd, MUIA_Window_Window);
    Object *root = (Object *)XGET(main_wnd, MUIA_Window_RootObject);

    if (w && root)
    {
        window_extra_w = w->Width - _width(root);
        window_extra_h = w->Height - _height(root);
    }
}

static BOOL page_fits(void)
{
    struct Window *w = (struct Window *)XGET(main_wnd, MUIA_Window_Window);
    Object *root = (Object *)XGET(main_wnd, MUIA_Window_RootObject);

    if (!w || !root)
        return TRUE;
    return _minwidth(root) + window_extra_w <= w->WScreen->Width
        && _minheight(root) + window_extra_h <= w->WScreen->Height;
}

static void main_refit(void)
{
    if (page_fits())
        return;
    set(main_wnd, MUIA_Window_Open, FALSE);
    set(main_wnd, MUIA_Window_Open, TRUE);
    window_extra();
}

/****************************************************************
 A new entry has been selected
*****************************************************************/
void main_page_active(void)
{
    int new_active = XGET(main_page_list,MUIA_List_Active);
    Object *new_group;

    if (new_active == -1)
        new_group = main_page_space;
    else
    {
        new_group = page_group(&main_page_entries[new_active]);
        if (!new_group)
            new_group = main_page_space;
    }

    if (new_group == main_page_group_displayed)
        return;

    DoMethod(main_page_group, MUIM_Group_InitChange);
    DoMethod(main_page_group, OM_REMMEMBER, (IPTR)main_page_group_displayed);
    DoMethod(main_page_group, OM_ADDMEMBER, (IPTR)new_group);
    DoMethod(main_page_group, MUIM_Group_ExitChange);
    main_page_group_displayed = new_group;
    /* after this input event: the list that called us is in the window */
    if (!page_fits())
        DoMethod(app, MUIM_Application_PushMethod, (IPTR)app, 2,
                 MUIM_CallHook, (IPTR)&main_refit_hook);
}

/****************************************************************
 Look for MCPs
*****************************************************************/
static BOOL known_mcp(struct MUI_CustomClass *candidate)
{
    struct page_entry *entry;

    for (entry = main_page_entries; entry->name; entry++)
    {
        if (!entry->mcp_library) continue;
        if (entry->cl == candidate ||
            (entry->cl->mcc_Class->cl_ID && candidate->mcc_Class->cl_ID &&
             Stricmp(entry->cl->mcc_Class->cl_ID,
                     candidate->mcc_Class->cl_ID) == 0))
            return TRUE;
    }
    return FALSE;
}

/* A real MUI's own drawer of classes: MUI:Libs, when it holds a
 * muimaster.library other than the one programs get (the first in LIBS:,
 * Zune's). Its classes are written for that MUI's private interface (MUI
 * 5's Listtree.mcp, LayGroup.mcp, ... jump past the end of Zune's jump
 * table; opening them all here reset the machine), and with "Use real
 * MUI" (SYS:OpenMUI) the real MUI gets them back: OpenMUI prefs leaves them
 * alone. Returns a lock on MUI:Libs, or 0. */
static BPTR real_mui_libs(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    BPTR muilibs = BNULL, theirs, ours, ourdir;

    /* no "please insert volume MUI" without the assign */
    me->pr_WindowPtr = (APTR)-1;
    if ((theirs = Lock("MUI:Libs/muimaster.library", ACCESS_READ)))
    {
        if ((ours = Lock("LIBS:muimaster.library", ACCESS_READ)))
        {
            if (SameLock(theirs, ours) != LOCK_SAME
                && (ourdir = ParentDir(ours)))
            {
                muilibs = Lock("MUI:Libs", ACCESS_READ);
                if (muilibs && SameLock(muilibs, ourdir) == LOCK_SAME)
                {
                    UnLock(muilibs);
                    muilibs = BNULL;
                }
                UnLock(ourdir);
            }
            UnLock(ours);
        }
        UnLock(theirs);
    }
    me->pr_WindowPtr = oldwin;
    return muilibs;
}

void find_mcps(void)
{
    static CONST_STRPTR const searchpaths[] =
    {
        "OpenMUI/#?.(mcp|mcc)",
        "Classes/OpenMUI/#?.(mcp|mcc)",
        /* MUI's drawer: settings classes only. Opening every .mcc there
         * to ask it for a settings class loaded ~35 class files (most of
         * the start-up time from disk, all kept until a flush), and
         * none of them has one: an .mcc's settings come as its .mcp */
        "MUI/#?.mcp",
        NULL,
    };
    CONST_STRPTR const *pathptr;
    struct DevProc *dp = NULL;
    struct page_entry *pe;
    WORD   num_page_entries = 0;
    BPTR olddir, muilibs;
    
    for(pe = main_page_entries; pe->name; pe++)
    {
        num_page_entries++;
    }
    
    muilibs = real_mui_libs();
    olddir = CurrentDir(BNULL);
    
    while((dp = GetDeviceProc("LIBS:", dp)))
    {
        if (muilibs && SameLock(dp->dvp_Lock, muilibs) == LOCK_SAME)
        {
            if (!(dp->dvp_Flags & DVPF_ASSIGN)) break;
            continue;
        }
        CurrentDir(dp->dvp_Lock);
        
        for(pathptr = searchpaths; *pathptr; pathptr++)
        {
            struct AnchorPath *ap;
            LONG               match;
            
            ap = (struct AnchorPath *)AllocVec(sizeof(struct AnchorPath) + 256, MEMF_CLEAR);
            if (ap)
            {
                ap->ap_Strlen = 256;
                
                for(match = MatchFirst((STRPTR)*pathptr, ap);
                    match == 0;
                    match = MatchNext(ap))
                {
                    struct Library *mcclib;
                    
                    if (num_page_entries < MAX_PAGE_ENTRIES)
                    {
                        /* MUI 3.8 and MUI 5 list a settings class only
                         * from version 11 on (measured: 10 hidden, 11
                         * shown). UP-MCC.mcp 1.0 (version 1) hangs in
                         * its first page call on every MUI: hidden, as
                         * there */
                        if ((mcclib = OpenLibrary(ap->ap_Buf, 11)))
                        {
                            struct MUI_CustomClass *mcp;

                            if ((mcp = MCC_Query(1)) && !known_mcp(mcp))
                            {
                                char *sp;
                                
                                pe->cl = mcp;
                                pe->mcp_library = mcclib;
                                TS(ap->ap_Buf);
                                pe->mcp_icon = (Object *)MCC_Query(2); /* Get MCP image */
                                TS("icon");
                                D(bug("[Zune Prefs/find_mcps] image %p\n", pe->mcp_icon));

                                mcclib = NULL;
                                
                                strncpy(pe->mcp_namebuffer, mcp->mcc_Class->cl_ID, sizeof(pe->mcp_namebuffer) - 1);
                                
                                if ((sp = strrchr(pe->mcp_namebuffer, '.')))
                                    *sp = '\0';
                                
                                pe->name = pe->mcp_namebuffer;
                                                
                                pe++;
                                num_page_entries++;
                                
                            } /* if ((mcp = MCC_Query(1))) */

                            if (mcclib) CloseLibrary(mcclib);
                            
                        } /* if ((mcclib = OpenLibrary(ap->ap_Buf, 0))) */

                    } /* if (num_page_entries < MAX_PAGE_ENTRIES) */
                    
                } /* for(match = ... */
                
                MatchEnd(ap);
                
                FreeVec(ap);
                
            } /* if (ap) */
            
        } /* for(pathptr = searchpaths; *pathptr; pathptr++) */
        
        if (!(dp->dvp_Flags & DVPF_ASSIGN)) break;
        
    } /* while((dp = GetDeviceProc("LIBS:", dp))) */
    
    FreeDeviceProc(dp);
    
    CurrentDir(olddir);
    UnLock(muilibs);
}

/****************************************************************
 Deallocates all gui resources
*****************************************************************/
void deinit_gui(void)
{
    int i;

    if (app)
        MUI_DisposeObject(app);

    for (i = 0; main_page_entries[i].name; i++)
    {
        if ((main_page_entries[i].group != NULL) &&
            (main_page_entries[i].group != main_page_group_displayed))
        {
            DisposeObject(main_page_entries[i].group);
        }

        /* Dispose the icons which were created by MUI_Query for extenal classes
           and xxxclass_get_icon() for internal classes: before the .mcp
           library closes, the icon may be of a class in it */
        DisposeObject(main_page_entries[i].mcp_icon);
        main_page_entries[i].mcp_icon = NULL;

        if (main_page_entries[i].mcp_library)
        {
            main_page_entries[i].cl = NULL; /* Prevent MUI_DeleteCustomClass call below */

            /* Its page group is disposed by now (above, or with the
             * application if it was shown). Objects hold no open of
             * their class's library, so this program's own open is
             * closed here in both cases (the shown page's used to be
             * closed by MUI_DisposeObject(app) as a side effect). */
            CloseLibrary(main_page_entries[i].mcp_library);
            main_page_entries[i].mcp_library = NULL;
        }
        
        main_page_entries[i].group = NULL;
        
        if (main_page_entries[i].cl != NULL)
        {
            MUI_DeleteCustomClass(main_page_entries[i].cl);
            main_page_entries[i].cl = NULL;
        }
    }

    if (main_page_group_displayed != main_page_space)
        MUI_DisposeObject(main_page_space);
}

/****************************************************************
 Allocate resources for gui
*****************************************************************/
int init_gui(void)
{
    STRPTR wintitle;
    
    TS("init_gui");
    main_page_entries[ 0].name = (char *)_(MSG_DSC_SYSTEM);
    main_page_entries[ 0].mcp_icon = systemclass_get_icon();
    main_page_entries[ 1].name = (char *)_(MSG_DSC_WINDOWS);
    main_page_entries[ 1].mcp_icon = windowsclass_get_icon();
    main_page_entries[ 2].name = (char *)_(MSG_DSC_GROUPS);
    main_page_entries[ 2].mcp_icon = groupsclass_get_icon();
    main_page_entries[ 3].name = (char *)_(MSG_DSC_BUTTONS);
    main_page_entries[ 3].mcp_icon = buttonsclass_get_icon();
    main_page_entries[ 4].name = (char *)_(MSG_DSC_CYCLES);
    main_page_entries[ 4].mcp_icon = cyclesclass_get_icon();
    main_page_entries[ 5].name = (char *)_(MSG_DSC_SLIDERS);
    main_page_entries[ 5].mcp_icon = slidersclass_get_icon();
    main_page_entries[ 6].name = (char *)_(MSG_DSC_SCROLLBARS);
    main_page_entries[ 6].mcp_icon = scrollbarsclass_get_icon();
    main_page_entries[ 7].name = (char *)_(MSG_DSC_LISTVIEWS);
    main_page_entries[ 7].mcp_icon = listviewsclass_get_icon();
    main_page_entries[ 8].name = (char *)_(MSG_DSC_STRINGS);
    main_page_entries[ 8].mcp_icon = stringsclass_get_icon();
    main_page_entries[ 9].name = (char *)_(MSG_DSC_NAVIGATION);
    main_page_entries[ 9].mcp_icon = navigationclass_get_icon();
    main_page_entries[10].name = (char *)_(MSG_DSC_SPECIAL);
    main_page_entries[10].mcp_icon = specialclass_get_icon();
    main_page_entries[11].name = (char *)_(MSG_DSC_FRAMES);
    main_page_entries[11].mcp_icon = framesclass_get_icon();

    TS("icons made");
    main_open_menu_hook.h_Entry = HookEntry;
    main_open_menu_hook.h_SubEntry = (HOOKFUNC)main_open_menu;

    main_saveas_menu_hook.h_Entry = HookEntry;
    main_saveas_menu_hook.h_SubEntry = (HOOKFUNC)main_saveas_menu;
    main_import_menu_hook.h_Entry = HookEntry;
    main_import_menu_hook.h_SubEntry = (HOOKFUNC)main_import_menu;

    main_page_active_hook.h_Entry = HookEntry;
    main_page_active_hook.h_SubEntry = (HOOKFUNC)main_page_active;
    main_refit_hook.h_Entry = HookEntry;
    main_refit_hook.h_SubEntry = (HOOKFUNC)main_refit;

    page_display_hook.h_Entry = HookEntry;
    page_display_hook.h_SubEntry = (APTR)main_page_list_display;

    if (!strcmp(appname, "global"))
        wintitle = (STRPTR) openmui_text(_(MSG_WINTITLE1), titlebuf, 255);
    else
    {
        char fmt[160];

        snprintf(titlebuf, 255, openmui_text(_(MSG_WINTITLE2), fmt, sizeof(fmt)), appname);
        wintitle = titlebuf;
    }

    app = ApplicationObject,
        MUIA_Application_Title, (IPTR) "OpenMUI",
        MUIA_Application_Version, (IPTR) ZUNEVERSION,
        MUIA_Application_Copyright, (IPTR) " 2002-2026, The AROS Development Team and contributors",
        MUIA_Application_Description, wintitle,
        MUIA_Application_SingleTask, TRUE,
        MUIA_Application_Base, "ZUNEPREF",
        MUIA_Application_Menustrip, MenustripObject,
            MUIA_Family_Child, MenuObject,
                MUIA_Menu_Title, _(MSG_MEN_PROJECT),
                MUIA_Family_Child, open_menuitem = MenuitemObject,
                    MUIA_Menuitem_Title, _(MSG_MEN_OPEN), MUIA_Menuitem_Shortcut, _(MSG_MEN_OPEN_SC),
                End,
                MUIA_Family_Child, saveas_menuitem = MenuitemObject,
                    MUIA_Menuitem_Title, _(MSG_MEN_SAVEAS), MUIA_Menuitem_Shortcut, _(MSG_MEN_SAVEAS_SC),
                End,
                MUIA_Family_Child, import_menuitem = MenuitemObject,
                    MUIA_Menuitem_Title, "Import MUI 3.8 settings...",
                End,
                MUIA_Family_Child, MenuitemObject, MUIA_Menuitem_Title, NM_BARLABEL, End,
                MUIA_Family_Child, aboutzune_menuitem = MenuitemObject,
                    MUIA_Menuitem_Title, openmui_text(_(MSG_MEN_ABOUT), aboutbuf, sizeof(aboutbuf)), MUIA_Menuitem_Shortcut, _(MSG_MEN_ABOUT_SC),
                End,
                MUIA_Family_Child, MenuitemObject, MUIA_Menuitem_Title, NM_BARLABEL, End,
                MUIA_Family_Child, quit_menuitem = MenuitemObject,
                    MUIA_Menuitem_Title, _(MSG_MEN_QUIT), MUIA_Menuitem_Shortcut, _(MSG_MEN_QUIT_SC),
                End,
            End,
        End,
        SubWindow, main_wnd = NewObject(ClassPrefsWindow_CLASS->mcc_Class, NULL,
            MUIA_Window_Title, (IPTR)wintitle,
            MUIA_Window_Activate, TRUE,
            MUIA_Window_ID, MAKE_ID('Z','W','I','N'),

            WindowContents, VGroup,
                MUIA_Group_VertSpacing, 10,
                Child, HGroup,
                  Child, VGroup,
                    Child, (NewObject(ClassListview_CLASS->mcc_Class, NULL,
                        MUIA_CycleChain, 1,
                        MUIA_Listview_List, main_page_list = ListObject,
                            InputListFrame,
                            MUIA_List_AdjustWidth, TRUE,
                            MUIA_List_Format, ",",
                            MUIA_List_DisplayHook, &page_display_hook,
                            End,
                        TAG_DONE)),
                    Child, HGroup,
                        Child, MUI_NewObject(MUIC_Popframe,
                                             MUIA_FixHeight, 20,
                                             MUIA_Window_Title, (IPTR) _(MSG_FRAME_CLIPBOARD),
                                             TAG_DONE),
                        Child, MUI_NewObject(MUIC_Popimage,
                                             MUIA_FixHeight, 20,
                                             MUIA_Imageadjust_Type, MUIV_Imageadjust_Type_All,
                                             MUIA_Window_Title, (IPTR) _(MSG_IMAGE_CLIPBOARD),
                                             TAG_DONE),
                        End, /* HGroup */
                    End,
                    Child, VGroup,
                        TextFrame,
                        InnerSpacing(6,6),
                        MUIA_Background, MUII_PageBack,
                        MUIA_Group_VertSpacing, 0,
                        Child, main_page_group = VGroup,
                            Child, main_page_group_displayed = main_page_space = HVSpace,
                            End,
                        /* a page of fixed height (UP-MCC, Busy, Listtree) would
                         * make the window as low as itself: this stretches in its
                         * place. Weight 1: other pages keep their height; no
                         * spacing: the window just fits 256 lines */
                        Child, RectangleObject, MUIA_VertWeight, 1, End,
                        End,
                    End,
                End,
            End,
        End;

    TS("app made");
    if (app)
    {
        int i;

        DoMethod(quit_menuitem, MUIM_Notify, MUIA_Menuitem_Trigger,
                 MUIV_EveryTime, (IPTR)main_wnd, 1,
                 MUIM_PrefsWindow_Cancel);
        DoMethod(open_menuitem, MUIM_Notify, MUIA_Menuitem_Trigger,
                 MUIV_EveryTime, (IPTR)app, 2, MUIM_CallHook,
                 (IPTR)&main_open_menu_hook);
        DoMethod(saveas_menuitem, MUIM_Notify, MUIA_Menuitem_Trigger,
                 MUIV_EveryTime, (IPTR)app, 2, MUIM_CallHook,
                 (IPTR)&main_saveas_menu_hook);
        DoMethod(import_menuitem, MUIM_Notify, MUIA_Menuitem_Trigger,
                 MUIV_EveryTime, (IPTR)app, 2, MUIM_CallHook,
                 (IPTR)&main_import_menu_hook);
        /* MUI 3.8's global settings go into the global editor only */
        if (strcmp(appname, "global"))
            set(import_menuitem, MUIA_Menuitem_Enabled, FALSE);
        DoMethod(aboutzune_menuitem, MUIM_Notify, MUIA_Menuitem_Trigger,
                 MUIV_EveryTime, (IPTR)app, 2, MUIM_Application_AboutMUI,
                 (IPTR)main_wnd);

        for (i = 0; main_page_entries[i].name != NULL; i++)
        {
            struct page_entry *p = &main_page_entries[i];

            if (!p->cl && p->desc) p->cl = create_class(p->desc);

            /* the page itself is made when first shown (page_group()) */
            if (!p->cl)
            {
                if (p->mcp_library) continue;
                deinit_gui();
                return 0;
            }

            DoMethod(main_page_list, MUIM_List_InsertSingle, (IPTR)p,
                     MUIV_List_Insert_Bottom);
        }

        DoMethod(main_page_list, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime,
                 (IPTR)app, 3, MUIM_CallHook, (IPTR)&main_page_active_hook);

        /* Activate first entry */
        set(main_page_list,MUIA_List_Active,0);

        return 1;
    }
    /* no application, mostly because the program runs already: the page
     * icons and the .mcp libraries go (40 KB a time) */
    deinit_gui();
    return 0;
}

/* What Cancel and Revert after a Test put back: the settings file and
 * (for the global settings) ENV:OpenMUI/BehaveAs as they were when the
 * window opened, byte for byte, or their absence (-1). Writing the
 * Configdata read at the start instead wrote the global settings merged
 * into a program's own file, and an Import then Cancel left a
 * global.prefs of defaults (no MUI 3.8 import offered again). */
static void reload_behave_as(void);
void restore_env(CONST_STRPTR name);   /* global: check_prefs_cancel.py traps it */
static UBYTE *OrigPrefs;
static LONG OrigPrefsSize = -1;
static char OrigBehave[ZUNE_BEHAVE_AS_SIZE];
static LONG OrigBehaveLen = -1;

static void env_prefs_name(char *buf, CONST_STRPTR name)
{
    snprintf(buf, 255, "ENV:OpenMUI/%s.prefs", name);
}

static __attribute__((noinline)) void snapshot_env(CONST_STRPTR name)
{
    char buf[255];
    BPTR fh;

    env_prefs_name(buf, name);
    if ((fh = Open(buf, MODE_OLDFILE)))
    {
        LONG size;

        Seek(fh, 0, OFFSET_END);
        size = Seek(fh, 0, OFFSET_BEGINNING);
        if (size >= 0 && (OrigPrefs = AllocVec(size + 1, MEMF_ANY)))
        {
            if (Read(fh, OrigPrefs, size) == size)
                OrigPrefsSize = size;
            else
            {
                FreeVec(OrigPrefs);
                OrigPrefs = NULL;
            }
        }
        Close(fh);
    }
    if (!strcmp(name, "global"))
        OrigBehaveLen = GetVar("OpenMUI/BehaveAs", OrigBehave,
            sizeof(OrigBehave), GVF_GLOBAL_ONLY | GVF_BINARY_VAR);
}

__attribute__((noinline)) void restore_env(CONST_STRPTR name)
{
    char buf[255];
    BPTR fh;

    env_prefs_name(buf, name);
    if (OrigPrefsSize < 0)
        DeleteFile(buf);
    else if ((fh = Open(buf, MODE_NEWFILE)))
    {
        Write(fh, OrigPrefs, OrigPrefsSize);
        Close(fh);
    }
    if (!strcmp(name, "global"))
    {
        if (OrigBehaveLen < 0)
            DeleteVar("OpenMUI/BehaveAs", GVF_GLOBAL_ONLY);
        else
            SetVar("OpenMUI/BehaveAs", OrigBehave, OrigBehaveLen,
                GVF_GLOBAL_ONLY);
        reload_behave_as();
    }
}

/****************************************************************
 Load the given prefs
*****************************************************************/
void load_prefs(CONST_STRPTR name)
{
    Object *configdata;

    configdata = MUI_NewObject(MUIC_Configdata,
                               MUIA_Configdata_ApplicationBase, (IPTR)name,
                               TAG_DONE);
    if (configdata != NULL)
    {
        int i;

/*      D(bug("zune::load_prefs: created configdata %p\n", configdata)); */
        /* the pages show the user's own settings, not the theme's */
        /* (appname: name is the argument, NULL without one) */
        if (!strcmp(appname, "global"))
            theme_strip(configdata);
        LastSavedConfigdata = configdata;
        LiveTestActive = FALSE;

        /* Call MUIM_Settingsgroup_ConfigToGadgets for every group */
        for (i=0;main_page_entries[i].name;i++)
        {
            struct page_entry *p = &main_page_entries[i];
            if (p->group)
                DoMethod(p->group, MUIM_Settingsgroup_ConfigToGadgets,
                         (IPTR)configdata);
        }

/*      D(bug("zune::save_prefs: disposed configdata %p\n", configdata)); */
    }
}

/* write prefs to env: */
void test_prefs(void)
{
    Object *cfg;

    /* Configdata_Save has no success result. Conservatively remember the
     * write attempt so Cancel can restore even after a partial write. */
    LiveTestActive = TRUE;
    save_prefs(appname, FALSE);
/*      load_prefs(); */
    cfg = MUI_NewObject(MUIC_Configdata, MUIA_Configdata_Application, (IPTR)app, TAG_DONE);
    set(app, MUIA_Application_Configdata, (IPTR)cfg);
}

void restore_prefs(CONST_STRPTR name)
{
    Object *cfg;
    int i;

    if (!LastSavedConfigdata)
        return;

    /* an opened or imported file's settings go too, with the items no
     * page shows */
    if (OpenedConfigdata)
    {
        MUI_DisposeObject(OpenedConfigdata);
        OpenedConfigdata = NULL;
    }

    /* Restore the preferences which were active when the window opened. */
    for (i = 0; main_page_entries[i].name; i++)
    {
        struct page_entry *p = &main_page_entries[i];

        if (p->group)
            DoMethod(p->group, MUIM_Settingsgroup_ConfigToGadgets,
                     (IPTR)LastSavedConfigdata);
    }

    /* Revert still resets edited gadgets. Untested edits never reached
     * ENV, so writing here would needlessly reopen the target's windows. */
    if (!LiveTestActive)
        return;

    restore_env(name);
    LiveTestActive = FALSE;

    /*
     * MUIA_Application_Configdata transfers ownership to Application,
     * therefore never pass LastSavedConfigdata itself here.
     */
    cfg = MUI_NewObject(MUIC_Configdata,
                        MUIA_Configdata_Application, (IPTR)app,
                        TAG_DONE);
    if (cfg)
        set(app, MUIA_Application_Configdata, (IPTR)cfg);
}


void main_test_pressed(void)
{
    test_prefs();
}

void main_revert_pressed(void)
{
    restore_prefs(appname);
}

void main_save_pressed(void)
{
    if (!save_prefs(appname, TRUE))
    {
        MUI_Request(app, main_wnd, 0, "OpenMUI", "*_OK",
            "The settings could not be saved.\n"
            "Is the disk with ENVARC: full or write-protected?\n"
            "They are in use until the next reboot.");
        return;
    }
    DoMethod(app, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
}

void main_use_pressed(void)
{
    save_prefs(appname, FALSE);
    DoMethod(app, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
}

void main_cancel_pressed(void)
{
    restore_prefs(appname);
    DoMethod(app, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
}


/****************************************************************
 open given prefs file from menue
*****************************************************************/

/* Show a settings file's settings in every page and Test them (Save or
 * Use keeps them, Cancel goes back) */
static void open_file(CONST_STRPTR filename)
{
    Object *configdata;

    configdata = MUI_NewObject(MUIC_Configdata,
                 MUIA_Configdata_ApplicationBase,appname,
                 TAG_DONE);

    if (configdata != NULL)
    {
        int i;

        DoMethod(configdata, MUIM_Configdata_Load,filename);
        if (!strcmp(appname, "global"))
            theme_strip(configdata);

        /* kept as the base of Test, Use and Save: the file's items that
         * no page has a gadget for (other classes' without their .mcp,
         * MUI 5's, the screen ones) go on with it */
        if (OpenedConfigdata)
            MUI_DisposeObject(OpenedConfigdata);
        OpenedConfigdata = configdata;

        all_pages(); /* every page takes the file's settings */

        /* Call MUIM_Settingsgroup_ConfigToGadgets for every group */
        for (i=0;main_page_entries[i].name;i++)
        {
            struct page_entry *p = &main_page_entries[i];

            if (p->group) DoMethod(p->group, MUIM_Settingsgroup_ConfigToGadgets, (IPTR)configdata);
        }

        /* activate prefs in test mode */
        test_prefs();
    }
}

void main_open_menu(void)
{
    static char dirpart[500]="ENVARC:OpenMUI",filepart[500],filename[1000];

    if (aslfilerequest ("Load an OpenMUI Prefs File", (char *)&dirpart, (char *)&filepart, (char *)&filename, prefstags))
        open_file(filename);
}

/****************************************************************
 Import MUI 3.8's settings (ENVARC:MUI, only read): every program's own
 file that OpenMUI has none of into ENVARC:OpenMUI and ENV:OpenMUI, the global
 settings into this editor as Open does (Save or Use keeps them)
*****************************************************************/
void main_import_menu(void)
{
    static const char tmp[] = "ENV:OpenMUI/MUI38-import.prefs";
    char from[300];
    LONG programs = mui38_import_programs();
    BOOL global = mui38_global_file(from, sizeof(from))
        && mui38_convert_file(from, tmp);

    if (global)
    {
        open_file(tmp);
        DeleteFile(tmp);
    }
    MUI_Request(app, main_wnd, 0, "OpenMUI", "*_OK", global
        ? "MUI 3.8's settings are shown and in use for a test:\n"
          "Save or Use keeps them, Cancel goes back.\n"
          "Programs' own MUI 3.8 settings copied: %ld."
        : "No global MUI 3.8 settings in ENVARC:MUI.\n"
          "Programs' own MUI 3.8 settings copied: %ld.", programs);
}

/****************************************************************
 Saves the done prefs
*****************************************************************/
/* Set by the System page: which MUI programs get (see systemp.c) */
char zune_behave_as[ZUNE_BEHAVE_AS_SIZE];

/* Have the library read ENV:OpenMUI/BehaveAs again, when it is OpenMUI: its
 * reserved vector with 'ZnID' in D0 (muimaster_lib.c LibReserved). The
 * base this program opened serves: a base handed out for a "Behave as"
 * identity is a copy of the jump table, and its call reaches the one
 * library. Called from this process, outside Forbid: the library reads
 * the variable with DOS. */
static void reload_behave_as(void)
{
    struct Library *lib = MUIMasterBase;

    if (lib && lib->lib_IdString
        && strstr((const char *)lib->lib_IdString, "OpenMUI"))
    {
        register struct Library *a6 __asm("a6") = lib;
        register ULONG d0 __asm("d0") = 0x5A6E4944;

        __asm__ volatile ("jsr -24(a6)" : "+r"(d0) : "r"(a6)
            : "d1", "a0", "a1", "cc", "memory");
    }
}

/* A file's size, -1 when it is not there (this and save_envarc global:
 * check_prefs_cancel.py traps them, DOS is not modelled there) */
LONG file_size(CONST_STRPTR name);
BOOL save_envarc(Object *configdata, CONST_STRPTR name, LONG size);
__attribute__((noinline)) LONG file_size(CONST_STRPTR name)
{
    BPTR fh = Open(name, MODE_OLDFILE);
    LONG size = -1;

    if (fh)
    {
        Seek(fh, 0, OFFSET_END);
        size = Seek(fh, 0, OFFSET_BEGINNING);
        Close(fh);
    }
    return size;
}

/* The settings to ENVARC:, as name.new first: the old file goes only when
 * the new one is whole (size: the same settings' in ENV:), so a full or
 * protected disk leaves it as it was. FALSE: not saved. */
__attribute__((noinline)) BOOL save_envarc(Object *configdata,
    CONST_STRPTR name, LONG size)
{
    char file[160], temp[160];

    snprintf(file, sizeof(file), "ENVARC:OpenMUI/%s.prefs", name);
    snprintf(temp, sizeof(temp), "ENVARC:OpenMUI/%s.new", name);
    DoMethod(configdata, MUIM_Configdata_Save, (IPTR)temp);
    if (size >= 0 && file_size(temp) == size)
    {
        DeleteFile(file);
        if (Rename(temp, file))
            return TRUE;
    }
    DeleteFile(temp);
    return FALSE;
}

/* FALSE: the settings are in use but could not be saved to ENVARC: */
BOOL save_prefs(CONST_STRPTR name, BOOL envarc)
{
    Object *configdata;
    BOOL saved = TRUE;

    all_pages(); /* every page writes its settings */

    /* the base name too: Configdata uses appaddr (the program that
     * opened these settings, for its window positions) only while that
     * program still runs, and otherwise works by the name */
    /* after Open or Import: that file's settings, the pages' over them */
    configdata = OpenedConfigdata ? OpenedConfigdata
        : MUI_NewObject(MUIC_Configdata,
                               MUIA_Configdata_ApplicationBase, name,
                               MUIA_Configdata_Application,appaddr,
                               TAG_DONE);
    if (configdata != NULL)
    {
        int i;
        char buf[255];

/*      D(bug("zune::save_prefs: created configdata %p\n", configdata)); */

        /* the theme (themes.h): the file's theme values out, the pages'
         * settings in, the chosen theme's values under them. Only the
         * global settings have one. */
        if (!strcmp(name, "global"))
            theme_strip(configdata);

        /* Call MUIM_Settingsgroup_GadgetsToConfig for every group */
        for (i=0;main_page_entries[i].name;i++)
        {
            struct page_entry *p = &main_page_entries[i];
            if (p->group)
                DoMethod(p->group, MUIM_Settingsgroup_GadgetsToConfig,
                         (IPTR)configdata);
        }
        if (!strcmp(name, "global"))
            theme_underlay(configdata);
        else
            DoMethod(configdata, MUIM_Dataspace_Remove, MUICFG_Theme);

        snprintf(buf, 255, "ENV:OpenMUI/%s.prefs", name);
        DoMethod(configdata, MUIM_Configdata_Save, (IPTR)buf);
        if (envarc)
            saved = save_envarc(configdata, name, file_size(buf));
        /* The MUI programs get is global, not per program's settings */
        if (!strcmp(name, "global") && zune_behave_as[0])
        {
            SetVar("OpenMUI/BehaveAs", zune_behave_as, -1,
                GVF_GLOBAL_ONLY | (envarc ? GVF_SAVE_VAR : 0));
            reload_behave_as();
        }

        if (configdata != OpenedConfigdata)
            MUI_DisposeObject(configdata);
/*      D(bug("zune::save_prefs: disposed configdata %p\n", configdata)); */
    }
    return saved;
}


/****************************************************************
 SaveAS the done prefs from menu
*****************************************************************/

void main_saveas_menu(void)
{
    static char dirpart[500]="ENVARC:OpenMUI",filepart[500],filename[1000];

    if (aslfilerequest("Save an OpenMUI Prefs File", (char *)&dirpart, (char *)&filepart, (char *)&filename, prefstags))
    {
        Object *configdata;

        configdata = MUI_NewObject(MUIC_Configdata,
                     MUIA_Configdata_ApplicationBase, "dummyfile",
                     TAG_DONE);

        all_pages(); /* every page writes its settings */

        /* check for ".prefs" suffix in filename, add if not existing */
        if ( !strstr( filename, ".prefs") ) strcat(filename, ".prefs");

        if (configdata != NULL)
        {
            int i;

            /*      D(bug("zune::save_prefs: created configdata %p\n", configdata)); */

            /* Call MUIM_Settingsgroup_GadgetsToConfig for every group */
            for (i=0;main_page_entries[i].name;i++)
            {
                struct page_entry *p = &main_page_entries[i];
        
                if (p->group) DoMethod(p->group, MUIM_Settingsgroup_GadgetsToConfig, (IPTR)configdata);
            }

            DoMethod(configdata, MUIM_Configdata_Save, filename);

            MUI_DisposeObject(configdata);
            /*      D(bug("zune::save_prefs: disposed configdata %p\n", configdata)); */
        }

    }

}


/****************************************************************
 The message loop
*****************************************************************/
void loop(void)
{
    ULONG sigs = 0;

    while((LONG) DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs)
          != MUIV_Application_ReturnID_Quit)
    {
        if (sigs)
        {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D);
            /* a break is a Cancel: a Test is taken back */
            if (sigs & (SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D))
            {
                restore_prefs(appname);
                break;
            }
        }
    }
}

/****************************************************************
 The main entry point
*****************************************************************/

int main(void)
{
    BPTR OldDir = BNULL, NewDir;
    int  retval = RETURN_OK;
    struct RDArgs *rda = NULL;
//    APTR *proc=0;
    IPTR args[] = { 0,0 };
    enum { ARG_APPNAME = 0,ARG_APPADDR=1 };

    TS("start");
    if (!open_libs()) { close_libs(); return RETURN_FAIL; }
    Locale_Initialize();

    if (Cli())
    {
        rda = ReadArgs("/A,/N", args, NULL);
        appname=(STRPTR)args[ARG_APPNAME];
        appaddr=(APTR)args[ARG_APPADDR];
        if (appaddr)appaddr=*(appaddr);
    }
    else
    {
        appname = 0;
    }

    if (retval == RETURN_OK)
    {
        if (!appname)
            appname = "global";

        if (open_classes())
        {
            TS("classes");
            find_mcps();
            TS("mcps found");
            NewDir = Lock("RAM:", SHARED_LOCK);
            if (NewDir)
                OldDir = CurrentDir(NewDir);
            if (init_gui())
            {
                TS("gui made");
                /* An earlier edition's settings, the first time */
                openmui_import_old();
                snapshot_env(appname);
                load_prefs((STRPTR)args[ARG_APPNAME]);
                TS("prefs loaded");
                set(main_wnd, MUIA_Window_Open, TRUE);
                window_extra();
                TS("window open");
                /* First run: no OpenMUI settings yet, MUI 3.8's there */
                if (XGET(main_wnd, MUIA_Window_Open)
                    && !strcmp(appname, "global") && mui38_first_run()
                    && MUI_Request(app, main_wnd, 0, "OpenMUI",
                        "_Import|_Not now",
                        "OpenMUI has no settings yet, and MUI 3.8's settings\n"
                        "were found. Import them?") == 1)
                    main_import_menu();
#ifdef PREFS_SIZES
                /* every page's minimum size and the window's, in the
                 * fonts the window opened with (see "Zune prefs fits
                 * 640x256" in docs/lean/README.md) */
                if (XGET(main_wnd, MUIA_Window_Open))
                {
                    struct Window *w = (struct Window *)XGET(main_wnd, MUIA_Window_Window);
                    Object *root = (Object *)XGET(main_wnd, MUIA_Window_RootObject);
                    int i;

                    Printf("screen %ld x %ld\n", (LONG)w->WScreen->Width, (LONG)w->WScreen->Height);
                    for (i = 0; main_page_entries[i].name; i++)
                    {
                        set(main_page_list, MUIA_List_Active, i);
                        w = (struct Window *)XGET(main_wnd, MUIA_Window_Window);
                        Printf("page %2ld %-12s page %3ld x %3ld  root %3ld x %3ld  window %3ld x %3ld\n",
                            (LONG)i, (LONG)main_page_entries[i].name,
                            (LONG)_minwidth(main_page_group_displayed),
                            (LONG)_minheight(main_page_group_displayed),
                            (LONG)_minwidth(root), (LONG)_minheight(root),
                            (LONG)(w ? w->Width : -1), (LONG)(w ? w->Height : -1));
                        sizes_dump(main_page_group_displayed, 1);
                        Flush(Output());
                    }
                    /* ENV:PrefsPage=n: leave page n shown (for screenshots) */
                    {
                        char buf[8];
                        LONG n = 0;
                        if (GetVar("PrefsPage", buf, sizeof(buf), 0) > 0)
                            StrToLong(buf, &n);
                        set(main_page_list, MUIA_List_Active, n);
                    }
                }
#endif
                /* or started iconified (settings, System page) */
                if (XGET(main_wnd,MUIA_Window_Open)
                    || XGET(app, MUIA_Application_Iconified))
                {
                    loop();
                }
                if (LastSavedConfigdata)
                    MUI_DisposeObject(LastSavedConfigdata);
                if (OpenedConfigdata)
                    MUI_DisposeObject(OpenedConfigdata);
                FreeVec(OrigPrefs);
                deinit_gui();
            }
            if (NewDir) {
                CurrentDir(OldDir);
                UnLock(NewDir);
            }
            close_classes();
        }
    }
    
    if (rda) FreeArgs(rda);

    Locale_Deinitialize();
    close_libs();
    return retval;
}
