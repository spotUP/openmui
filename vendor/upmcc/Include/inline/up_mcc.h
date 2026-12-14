/* Automatically generated header (sfdc 1.12)! Do not edit! */

#ifndef _INLINE_UP_MCC_H
#define _INLINE_UP_MCC_H

#ifndef _SFDC_VARARG_DEFINED
#define _SFDC_VARARG_DEFINED
#ifdef __HAVE_IPTR_ATTR__
typedef APTR _sfdc_vararg __attribute__((iptr));
#else
typedef ULONG _sfdc_vararg;
#endif /* __HAVE_IPTR_ATTR__ */
#endif /* _SFDC_VARARG_DEFINED */

#ifndef __INLINE_MACROS_H
#include <inline/macros.h>
#endif /* !__INLINE_MACROS_H */

#ifndef UP_MCC_BASE_NAME
#define UP_MCC_BASE_NAME UPMCCBase
#endif /* !UP_MCC_BASE_NAME */

#define UP_ThemeLoad(___path) \
      LP1(0x1e, LONG, UP_ThemeLoad , STRPTR, ___path, a0,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeReload() \
      LP0(0x24, LONG, UP_ThemeReload ,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeSetTokens(___rgb, ___count) \
      LP2(0x2a, LONG, UP_ThemeSetTokens , const ULONG *, ___rgb, a0, ULONG, ___count, d0,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeTokens() \
      LP0(0x30, const ULONG *, UP_ThemeTokens ,\
      , UP_MCC_BASE_NAME)

#define UP_IconFind(___name) \
      LP1(0x36, LONG, UP_IconFind , STRPTR, ___name, a0,\
      , UP_MCC_BASE_NAME)

#define UP_SetFontFile(___path) \
      LP1(0x3c, LONG, UP_SetFontFile , STRPTR, ___path, a0,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeAttach(___key, ___obj, ___app, ___hook) \
      LP4(0x42, LONG, UP_ThemeAttach , APTR, ___key, a0, APTR, ___obj, a1, APTR, ___app, a2, APTR, ___hook, a3,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeDetach(___key) \
      LP1(0x48, LONG, UP_ThemeDetach , APTR, ___key, a0,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeObjects() \
      LP0(0x4e, ULONG, UP_ThemeObjects ,\
      , UP_MCC_BASE_NAME)

#define UP_Log(___fmt, ___args) \
      LP2NR(0x54, UP_Log , STRPTR, ___fmt, a0, APTR, ___args, a1,\
      , UP_MCC_BASE_NAME)

#define UP_FontFiles() \
      LP0(0x5a, APTR, UP_FontFiles ,\
      , UP_MCC_BASE_NAME)

#define UP_IconBody(___icon, ___w, ___h, ___bwh) \
      LP4(0x60, APTR, UP_IconBody , LONG, ___icon, d0, LONG, ___w, d1, LONG, ___h, d2, LONG *, ___bwh, a0,\
      , UP_MCC_BASE_NAME)

#define UP_DrawSetup(___ctx, ___obj, ___rgb, ___nsize) \
      LP4(0x66, LONG, UP_DrawSetup , APTR, ___ctx, a0, APTR, ___obj, a1, const ULONG *, ___rgb, a2, ULONG, ___nsize, d0,\
      , UP_MCC_BASE_NAME)

#define UP_DrawCleanup(___ctx) \
      LP1NR(0x6c, UP_DrawCleanup , APTR, ___ctx, a0,\
      , UP_MCC_BASE_NAME)

#define UP_DrawFont(___ctx, ___obj, ___px, ___flags) \
      LP4NR(0x72, UP_DrawFont , APTR, ___ctx, a0, APTR, ___obj, a1, LONG, ___px, d0, LONG, ___flags, d1,\
      , UP_MCC_BASE_NAME)

#define UP_DrawPen(___ctx, ___rgb, ___hold) \
      LP3(0x78, LONG, UP_DrawPen , APTR, ___ctx, a0, ULONG, ___rgb, d0, LONG, ___hold, d1,\
      , UP_MCC_BASE_NAME)

#define UP_DrawShape(___ctx, ___rp, ___obj, ___shape) \
      LP4NR(0x7e, UP_DrawShape , APTR, ___ctx, a0, APTR, ___rp, a1, APTR, ___obj, a2, const void *, ___shape, a3,\
      , UP_MCC_BASE_NAME)

#define UP_DrawTextSize(___ctx, ___obj, ___str) \
      LP3(0x84, LONG, UP_DrawTextSize , APTR, ___ctx, a0, APTR, ___obj, a1, STRPTR, ___str, a2,\
      , UP_MCC_BASE_NAME)

#define UP_DrawText(___ctx, ___obj, ___rp, ___text) \
      LP4NR(0x8a, UP_DrawText , APTR, ___ctx, a0, APTR, ___obj, a1, APTR, ___rp, a2, const void *, ___text, a3,\
      , UP_MCC_BASE_NAME)

#define UP_DrawLive(___obj) \
      LP1(0x90, LONG, UP_DrawLive , APTR, ___obj, a0,\
      , UP_MCC_BASE_NAME)

#define UP_TipFire(___obj, ___ctx, ___slot) \
      LP3(0x96, ULONG, UP_TipFire , APTR, ___obj, a0, APTR, ___ctx, a1, APTR, ___slot, a2,\
      , UP_MCC_BASE_NAME)

#define UP_TipSuperSet(___cl, ___obj, ___msg, ___slotoff) \
      LP4(0x9c, ULONG, UP_TipSuperSet , APTR, ___cl, a0, APTR, ___obj, a1, APTR, ___msg, a2, ULONG, ___slotoff, d0,\
      , UP_MCC_BASE_NAME)

#define UP_TipGet(___msg, ___slot) \
      LP2(0xa2, LONG, UP_TipGet , APTR, ___msg, a0, APTR, ___slot, a1,\
      , UP_MCC_BASE_NAME)

#define UP_TipEvent(___obj, ___slot, ___imsg, ___in) \
      LP4NR(0xa8, UP_TipEvent , APTR, ___obj, a0, APTR, ___slot, a1, APTR, ___imsg, a2, LONG, ___in, d0,\
      , UP_MCC_BASE_NAME)

#define UP_TipDrop(___obj) \
      LP1NR(0xae, UP_TipDrop , APTR, ___obj, a0,\
      , UP_MCC_BASE_NAME)

#define UP_SetLogHook(___hook) \
      LP1NR(0xb4, UP_SetLogHook , APTR, ___hook, a0,\
      , UP_MCC_BASE_NAME)

#define UP_DrawBar(___ctx, ___rp, ___bar) \
      LP3(0xba, LONG, UP_DrawBar , APTR, ___ctx, a0, APTR, ___rp, a1, APTR, ___bar, a2,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeActive() \
      LP0(0xc0, ULONG, UP_ThemeActive ,\
      , UP_MCC_BASE_NAME)

#define UP_ThemeObjTokens(___obj) \
      LP1(0xc6, const ULONG *, UP_ThemeObjTokens , APTR, ___obj, a0,\
      , UP_MCC_BASE_NAME)

#endif /* !_INLINE_UP_MCC_H */
