/* stringifybuf: the size of MUIM_Numeric_Stringify's buffer (1.1b5 audit
 * #58). For result lengths 8..80 a fresh Numeric gets a Format of that many
 * 'x' (no %), Stringify, then reads back Format/Min/Max/Value/Default: the
 * first length that changes one of them overflowed the buffer. An object
 * whose fields were overwritten is not disposed (leaked on purpose).
 * MUI 3.8 (Amiberry, 2026-12-18): the result lies 136 bytes into the
 * object; at 33 characters Min changes (0x78000003): a 32-byte buffer with
 * no bound. OpenMUI 1.1b6: cut at 31 characters, nothing changes.
 * Run: PROBE_LIBS=-lmui tests/lean/scripts/probe.sh
 *      tests/lean/probe/stringifybuf.c MACH PORT [LIB] */
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

struct Library *MUIMasterBase;
static char fmt[100];

int main(void)
{
    int L;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    for (L = 8; L <= 80; L++)
    {
        Object *n; ULONG f = 0, mi = 0, ma = 0, v = 0, d = 0; char *r;
        memset(fmt, 'x', L); fmt[L] = 0;
        n = MUI_NewObject(MUIC_Numeric, MUIA_Numeric_Format, (ULONG)fmt,
            MUIA_Numeric_Min, 3, MUIA_Numeric_Max, 77, MUIA_Numeric_Value, 5,
            MUIA_Numeric_Default, 6, TAG_DONE);
        if (!n) { printf("L %d: create failed\n", L); continue; }
        r = (char *)DoMethod(n, MUIM_Numeric_Stringify, 1);
        get(n, MUIA_Numeric_Format, &f); get(n, MUIA_Numeric_Min, &mi);
        get(n, MUIA_Numeric_Max, &ma); get(n, MUIA_Numeric_Value, &v);
        get(n, MUIA_Numeric_Default, &d);
        if (f != (ULONG)fmt || mi != 3 || ma != 77 || v != 5 || d != 6
            || L == 8 || L == 80)
            printf("L %d: len %ld off %ld fmt %s min %lu max %lu val %lu def %lu\n",
                L, (long)strlen(r), (long)(r - (char *)n),
                f == (ULONG)fmt ? "ok" : "CHANGED", mi, ma, v, d);
        if (f == (ULONG)fmt && mi == 3 && ma == 77)
            MUI_DisposeObject(n);
    }
    CloseLibrary(MUIMasterBase);
    return 0;
}
