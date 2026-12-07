/* muiscreenprobe CASE [FILE]: muiscreen.library's functions, run against MUI 3.8's library
 * and OpenMUI's (they must print the same). Prints "CASE: ..." lines.
 *   alloc       AllocPubScreenDesc(NULL): the defaults
 *   write FILE  two descriptions (TESTA, TESTB) written to FILE
 *   read FILE   every description in FILE: name, title, mode, size, depth, flags, pens
 *   open        open a screen "TESTPUB" (AutoClose off), lock it, a window on it closes the
 *               screen? (ClosePubScreen while the window is open: still open), then close
 *   autoclose   a screen with AutoClose: a visitor comes and goes, the screen goes with it
 *   twice       OpenPubScreen of a name already open (Workbench, any case): NULL
 *   info        an info client is signalled at open and at close
 * Build: m68k-amigaos-gcc -Os -m68000 -noixemul -s -I<build>/include -I<build>/SDK/include
 *        -o muiscreenprobe muiscreenprobe.c */
#include <exec/types.h>
#include <dos/dos.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <libraries/mui.h>
#include <libraries/muiscreen.h>
#include <proto/muiscreen.h>
#include <stdio.h>
#include <string.h>

struct Library *MUIScreenBase;

static void show(const char *c, struct MUI_PubScreenDesc *d)
{
    int i;
    printf("%s: v%ld name \"%s\" title \"%s\" font \"%s\" bg \"%s\" id %08lx %ux%u depth %u "
        "os %u flags %u%u%u%u%u%u%u%u%u%u pens", c, d->Version, d->Name, d->Title, d->Font,
        d->Background, d->DisplayID, d->DisplayWidth, d->DisplayHeight, d->DisplayDepth,
        d->OverscanType, d->AutoScroll, d->NoDrag, d->Exclusive, d->Interleaved, d->SysDefault,
        d->Behind, d->AutoClose, d->CloseGadget, d->DummyWasForeign, 0);
    for (i = 0; i < 12; i++) printf(" %d", d->SystemPens[i]);
    printf(" pal");
    for (i = 0; i < 8; i++) printf(" %02lx%02lx%02lx", d->Palette[i].red >> 24,
        d->Palette[i].green >> 24, d->Palette[i].blue >> 24);
    printf("\n");
}

static BOOL is_open(const char *name)
{
    struct Screen *s = LockPubScreen((STRPTR)name);
    if (s) UnlockPubScreen(NULL, s);
    return s != NULL;
}

static void wait_closed(const char *name, int ticks)
{
    while (ticks-- > 0 && is_open(name)) Delay(1);
}

static struct MUI_PubScreenDesc *testdesc(const char *name, BOOL autoclose)
{
    struct MUI_PubScreenDesc *d = MUIS_AllocPubScreenDesc(NULL);
    if (!d) return NULL;
    strcpy(d->Name, name);
    strcpy(d->Title, "Probe screen");
    d->DisplayID = 0x8000;
    d->DisplayWidth = 640;
    d->DisplayHeight = 256;
    d->DisplayDepth = 2;
    d->AutoClose = autoclose;
    d->CloseGadget = 1;
    return d;
}

int main(int argc, char **argv)
{
    const char *c = argc > 1 ? argv[1] : "";
    const char *file = argc > 2 ? argv[2] : "RAM:ps.iff";
    if (!(MUIScreenBase = OpenLibrary("muiscreen.library", 0)))
    {
        printf("no muiscreen.library\n");
        return 20;
    }
    printf("library %d.%d\n", MUIScreenBase->lib_Version, MUIScreenBase->lib_Revision);
    if (!strcmp(c, "alloc"))
    {
        struct MUI_PubScreenDesc *d = MUIS_AllocPubScreenDesc(NULL);
        if (d) { show("alloc", d); MUIS_FreePubScreenDesc(d); }
    }
    else if (!strcmp(c, "write"))
    {
        APTR pf = MUIS_OpenPubFile((STRPTR)file, MODE_NEWFILE);
        struct MUI_PubScreenDesc *a = testdesc("TESTA", FALSE), *b = testdesc("TESTB", TRUE);
        if (!pf || !a || !b) { printf("write: failed\n"); return 10; }
        strcpy(b->Font, "topaz/11");
        b->Version = 7;
        printf("write: %d %d\n", MUIS_WritePubFile(pf, a), MUIS_WritePubFile(pf, b));
        printf("write: version after %ld\n", b->Version);
        MUIS_ClosePubFile(pf);
        MUIS_FreePubScreenDesc(a);
        MUIS_FreePubScreenDesc(b);
    }
    else if (!strcmp(c, "read"))
    {
        APTR pf = MUIS_OpenPubFile((STRPTR)file, MODE_OLDFILE);
        struct MUI_PubScreenDesc *d, *first = NULL;
        if (!pf) { printf("read: no file\n"); return 10; }
        while ((d = MUIS_ReadPubFile(pf)))
        {
            if (!first) first = d;
            show("read", d);
        }
        printf("read: same buffer %d\n", first == d || first != NULL);
        MUIS_ClosePubFile(pf);
    }
    else if (!strcmp(c, "open"))
    {
        struct MUI_PubScreenDesc *d = testdesc("TESTPUB", FALSE);
        STRPTR r = MUIS_OpenPubScreen(d);
        struct Screen *s;
        struct Window *w = NULL;
        printf("open: result %s, into desc %d, open %d\n", r ? (char *)r : "NULL", (char *)r == d->Name,
            is_open("TESTPUB"));
        if ((s = LockPubScreen("TESTPUB")))
        {
            w = OpenWindowTags(NULL, WA_PubScreen, (ULONG)s, WA_Width, 200, WA_Height, 50,
                WA_Title, (ULONG)"visitor", TAG_DONE);
            UnlockPubScreen(NULL, s);
        }
        printf("open: close with a visitor %d\n", MUIS_ClosePubScreen("TESTPUB"));
        Delay(50);
        printf("open: still open %d\n", is_open("TESTPUB"));
        if (w) CloseWindow(w);
        printf("open: close %d\n", MUIS_ClosePubScreen("TESTPUB"));
        wait_closed("TESTPUB", 100);
        printf("open: closed %d\n", !is_open("TESTPUB"));
        printf("open: close again %d\n", MUIS_ClosePubScreen("TESTPUB"));
        MUIS_FreePubScreenDesc(d);
    }
    else if (!strcmp(c, "autoclose"))
    {
        struct MUI_PubScreenDesc *d = testdesc("TESTAUTO", TRUE);
        struct Screen *s;
        printf("autoclose: opened %d\n", MUIS_OpenPubScreen(d) != NULL);
        Delay(25);
        printf("autoclose: open without a visitor %d\n", is_open("TESTAUTO"));
        if ((s = LockPubScreen("TESTAUTO")))
        {
            struct Window *w = OpenWindowTags(NULL, WA_PubScreen, (ULONG)s, WA_Width, 200,
                WA_Height, 50, TAG_DONE);
            UnlockPubScreen(NULL, s);
            Delay(25);
            if (w) CloseWindow(w);
        }
        wait_closed("TESTAUTO", 100);
        printf("autoclose: closed after the visitor %d\n", !is_open("TESTAUTO"));
        MUIS_ClosePubScreen("TESTAUTO");
        MUIS_FreePubScreenDesc(d);
    }
    else if (!strcmp(c, "twice"))
    {
        struct MUI_PubScreenDesc *d = testdesc("workbench", FALSE);
        printf("twice: open workbench %d\n", MUIS_OpenPubScreen(d) != NULL);
        MUIS_FreePubScreenDesc(d);
    }
    else if (!strcmp(c, "info"))
    {
        struct MUIS_InfoClient ic;
        struct MUI_PubScreenDesc *d = testdesc("TESTINFO", FALSE);
        ULONG got;
        ic.task = FindTask(NULL);
        ic.sigbit = SIGBREAKF_CTRL_E;
        SetSignal(0, SIGBREAKF_CTRL_E);
        MUIS_AddInfoClient(&ic);
        MUIS_OpenPubScreen(d);
        Delay(25);
        got = SetSignal(0, SIGBREAKF_CTRL_E);
        printf("info: signalled at open %d\n", (got & SIGBREAKF_CTRL_E) != 0);
        MUIS_ClosePubScreen("TESTINFO");
        wait_closed("TESTINFO", 100);
        Delay(10);
        got = SetSignal(0, SIGBREAKF_CTRL_E);
        printf("info: signalled at close %d\n", (got & SIGBREAKF_CTRL_E) != 0);
        MUIS_RemInfoClient(&ic);
        MUIS_FreePubScreenDesc(d);
    }
    else printf("muiscreenprobe: unknown case \"%s\"\n", c);
    CloseLibrary(MUIScreenBase);
    return 0;
}
