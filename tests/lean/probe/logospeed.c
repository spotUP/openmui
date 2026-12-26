/* logospeed: opening and closing a window with a 320x100 5-plane logo (Bodychunk, ByteRun1 and plain; and a Bitmap),
 * against the same window without one; and a checksum of the pixels shown. Output to stdout. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/memory.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#define W 316
#define H 100
#define D 5
#define BPR 40
struct Library *MUIMasterBase; ULONG __stack = 65536;
static UBYTE body[BPR * D * H], packed[BPR * D * H * 2]; static ULONG colors[96]; static struct BitMap bm;
int main(void)
{
    int kind, i, n, y; UBYTE *q = packed; ULONG base = 0;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    for (i = 0; i < 96; i++) colors[i] = (i * 37 & 255) * 0x01010101UL;
    for (i = 0; i < sizeof(body); i++) body[i] = (i / 7) % 5 == 0 ? 0xaa : (i * 31 >> 3);
    for (y = 0; y < H * D; y++) { UBYTE *s = body + y * BPR; for (i = 0; i < BPR; ) { int r = 1; while (i + r < BPR && s[i + r] == s[i] && r < 128) r++; if (r > 1) { *q++ = 1 - r; *q++ = s[i]; i += r; } else { *q++ = 0; *q++ = s[i++]; } } }
    InitBitMap(&bm, D, W, H);
    for (i = 0; i < D; i++) { bm.Planes[i] = AllocRaster(W, H); for (y = 0; y < H; y++) CopyMem(body + (y * D + i) * BPR, bm.Planes[i] + y * bm.BytesPerRow, BPR); }
    for (kind = 0; kind < 4; kind++)
    {
        Object *app, *win, *o; struct DateStamp a, b; ULONG s, t, sum = 1; int x;
        o = kind == 0 ? RectangleObject, MUIA_FixWidth, W, MUIA_FixHeight, H, End
          : kind < 3 ? BodychunkObject, MUIA_FixWidth, W, MUIA_FixHeight, H, MUIA_Bitmap_Width, W, MUIA_Bitmap_Height, H, MUIA_Bodychunk_Depth, D, MUIA_Bodychunk_Body, kind == 1 ? packed : body, MUIA_Bodychunk_Compression, kind == 1, MUIA_Bodychunk_Masking, 0, MUIA_Bitmap_SourceColors, colors, MUIA_Bitmap_Transparent, 3, End
          : BitmapObject, MUIA_FixWidth, W, MUIA_FixHeight, H, MUIA_Bitmap_Width, W, MUIA_Bitmap_Height, H, MUIA_Bitmap_Bitmap, &bm, MUIA_Bitmap_SourceColors, colors, End;
        app = ApplicationObject, MUIA_Application_Base, "LOGO", SubWindow, win = WindowObject, MUIA_Window_Title, "logo", WindowContents, VGroup, Child, o, End, End, End;
        if (!app) return 20;
        SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); SetAttrs(win, MUIA_Window_Open, FALSE, TAG_DONE);
        DateStamp(&a);
        for (n = 0; n < 5; n++) { SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); DoMethod(app, MUIM_Application_NewInput, &s); if (n < 4) SetAttrs(win, MUIA_Window_Open, FALSE, TAG_DONE); }
        WaitBlit(); DateStamp(&b); t = ((b.ds_Minute - a.ds_Minute) * 3000 + b.ds_Tick - a.ds_Tick) * 20 / 5;
        for (y = 0; y < H; y++) for (x = 0; x < W; x++) sum = sum * 33 + ReadPixel(_rp(o), _mleft(o) + x, _mtop(o) + y);
        if (!kind) base = t; printf("%s: %ld ms, the logo %ld, sum %08lx\n", kind == 0 ? "none" : kind == 1 ? "Bodychunk packed" : kind == 2 ? "Bodychunk plain" : "Bitmap", t, t - base, sum); fflush(stdout);
        MUI_DisposeObject(app);
    }
    return 0;
}
