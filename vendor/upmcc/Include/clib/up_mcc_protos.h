/* Automatically generated header (sfdc 1.12)! Do not edit! */

#ifndef CLIB_UP_MCC_PROTOS_H
#define CLIB_UP_MCC_PROTOS_H

/*
**   $VER: up_mcc_protos.h 5.0 $Id: up-mcc_lib.sfd 5.0 (14.12.2026) $
**
**   C prototypes. For use with 32 bit integers only.
**
**   Copyright (c) 2001 Amiga, Inc.
**       All Rights Reserved
*/

#include <exec/types.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/* UP- MUI class package support library (design 2026-11-06-mui-mcc-package.md section 8.4). Table order = the ADDTABL order in lib/support_libheader.c. */
LONG UP_ThemeLoad(STRPTR path);
LONG UP_ThemeReload(void);
LONG UP_ThemeSetTokens(const ULONG * rgb, ULONG count);
const ULONG * UP_ThemeTokens(void);
LONG UP_IconFind(STRPTR name);
LONG UP_SetFontFile(STRPTR path);
LONG UP_ThemeAttach(APTR key, APTR obj, APTR app, APTR hook);
LONG UP_ThemeDetach(APTR key);
ULONG UP_ThemeObjects(void);
VOID UP_Log(STRPTR fmt, APTR args);
APTR UP_FontFiles(void);
APTR UP_IconBody(LONG icon, LONG w, LONG h, LONG * bwh);

/* I1491a2: the draw layer (aa_*, aatip_*) behind the library, version 2. */
LONG UP_DrawSetup(APTR ctx, APTR obj, const ULONG * rgb, ULONG nsize);
VOID UP_DrawCleanup(APTR ctx);
VOID UP_DrawFont(APTR ctx, APTR obj, LONG px, LONG flags);
LONG UP_DrawPen(APTR ctx, ULONG rgb, LONG hold);
VOID UP_DrawShape(APTR ctx, APTR rp, APTR obj, const void * shape);
LONG UP_DrawTextSize(APTR ctx, APTR obj, STRPTR str);
VOID UP_DrawText(APTR ctx, APTR obj, APTR rp, const void * text);
LONG UP_DrawLive(APTR obj);
ULONG UP_TipFire(APTR obj, APTR ctx, APTR slot);
ULONG UP_TipSuperSet(APTR cl, APTR obj, APTR msg, ULONG slotoff);
LONG UP_TipGet(APTR msg, APTR slot);
VOID UP_TipEvent(APTR obj, APTR slot, APTR imsg, LONG in);
VOID UP_TipDrop(APTR obj);

/* Version 3 (U6): UP_SetLogHook (U3) and UP_DrawBar, appended after the v2 draw vectors, so every earlier vector stays put. */
VOID UP_SetLogHook(APTR hook);

/* Version 3: the UP-Scroller bar (UP-Scroller, UP-TextArea). */
LONG UP_DrawBar(APTR ctx, APTR rp, APTR bar);

/* Version 4: 1 when the theme tokens are in force, 0 when the classes follow the MUI look. */
ULONG UP_ThemeActive(void);

/* Version 5 (ledger 1786): the tokens one object draws with (its application's Up Rough OpenMUI theme, the user theme, or NULL: MUI pens). */
const ULONG * UP_ThemeObjTokens(APTR obj);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CLIB_UP_MCC_PROTOS_H */
