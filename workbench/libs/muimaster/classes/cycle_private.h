/* Cycle's instance data, shared with its popup in the cycle module
 * (cyclepop.c, Zcycle.mui). */
#ifndef _CYCLE_PRIVATE_H_
#define _CYCLE_PRIVATE_H_

#include <libraries/mui.h>

/* The open popup: made when it opens, freed when it closes */
struct CyclePopup
{
    struct Window *popwin;
    struct MUI_ImageSpec_intern *popbg;
    /* A MUI 4 theme's menu art on the popup (mui4draw.c): art is NULL for
     * the stock look; m4 is the library's zune_mui4draw (a module reads
     * no library data) */
    const struct ZuneMui4drawModule *m4;
    APTR art;
    WORD itemwidth;
    WORD itemheight;
    WORD offx;
    WORD offy;
    WORD active;            /* the highlighted entry, -1 none */
};

struct MUI_CycleData
{
    const char **entries;
    Object *pageobj;
    struct CyclePopup *pop; /* NULL while no popup is open */
    struct MUI_EventHandlerNode ehn;
    WORD entries_active;
    WORD entries_num;
};

#endif
