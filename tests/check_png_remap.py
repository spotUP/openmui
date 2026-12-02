#!/usr/bin/env python3
"""PNG theme images on a planar (AGA) screen: shades, soft edges, pale lines.

Compiles workbench/libs/muimaster/pngremap.c on the host with cc and remaps
synthetic pictures to an 8-pen screen palette like the AGA Workbench one
(pen 0 = e8e8e8 background). No theme art is used.
"""
import ctypes
import subprocess
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "workbench/libs/muimaster/pngremap.c"
PAL = [0xe8e8e8, 0x000000, 0xffffff, 0x888888, 0x0094d6, 0x424242, 0xc0c0c0, 0xff0000]
FORCED = 0x100
BG = PAL[0]

PEN = ctypes.CFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int)
RGB = ctypes.CFUNCTYPE(ctypes.c_ulong, ctypes.c_void_p, ctypes.c_long)


def chans(c):
    return (c >> 16) & 255, (c >> 8) & 255, c & 255


def nearest(c, skip=None):
    return min((i for i in range(len(PAL)) if i != skip),
               key=lambda i: sum((a - b) ** 2 for a, b in zip(chans(c), chans(PAL[i]))))


def key4(c):
    return tuple(v >> 4 for v in chans(c))


@PEN
def pen(ctx, c, opaque):
    p = nearest(c)
    if p == 0 and opaque and key4(c) != key4(BG):
        return nearest(c, 0) | FORCED
    return p


@RGB
def rgb(ctx, p):
    return PAL[p & 0xff]


def remap(so, pixels, w, h):
    argb = (ctypes.c_ulong * (w * h))(*pixels)
    out = (ctypes.c_ubyte * (w * h))()
    err = (ctypes.c_short * (6 * (w + 2)))()
    so.png_remap(argb, w, h, BG, out, err, pen, rgb, None)
    return list(out)


def main():
    failed = 0
    with tempfile.TemporaryDirectory() as tmp:
        lib = Path(tmp) / "pngremap.so"
        subprocess.run(["cc", "-shared", "-fPIC", "-Wall", "-Werror", "-o", str(lib), str(SRC)],
                       check=True)
        so = ctypes.CDLL(str(lib))
        so.png_blend.restype = ctypes.c_ulong
        so.png_blend.argtypes = [ctypes.c_ulong, ctypes.c_ulong]
        so.png_remap.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong,
                                 ctypes.c_void_p, ctypes.c_void_p, PEN, RGB, ctypes.c_void_p]

        def check(ok, what):
            nonlocal failed
            print(("[OK] " if ok else "[ERROR] ") + what)
            failed += not ok

        # soft edges: alpha is blended onto the background, not cut at 128
        check(so.png_blend(0x80000000, BG) == 0x747474, "half alpha black on e8e8e8 blends to 747474")
        check(so.png_blend(0xff123456, BG) == 0x123456, "opaque pixel keeps its colour")
        edge = remap(so, [0x80000000, 0x40000000, 0x10000000, 0xff000000], 4, 1)
        check(PAL[edge[0]] not in (0x000000,) and edge[1] != 1,
              "antialiased black edge pixels draw as greys, not solid black (got pens %s)" % edge)
        check(edge[2] == 0 and edge[3] == 1, "alpha below 32 stays transparent, opaque black stays black")

        # shades: a grey ramp over few pens keeps its brightness by dithering
        # (000000-bfbfbf: paler opaque greys are kept off pen 0 undithered, below)
        w, h = 64, 8
        ramp = [0xff000000 | (v << 16) | (v << 8) | v for y in range(h) for v in
                [x * 191 // (w - 1) for x in range(w)]]
        out = remap(so, ramp, w, h)
        worst = plain = 0
        for bx in range(0, w, 8):
            cells = [(x, y) for y in range(h) for x in range(bx, bx + 8)]
            want = sum(ramp[y * w + x] & 255 for x, y in cells) / len(cells)
            got = sum(PAL[out[y * w + x]] & 255 for x, y in cells) / len(cells)
            undithered = sum(PAL[nearest(ramp[y * w + x] & 0xffffff)] & 255 for x, y in cells) / len(cells)
            worst = max(worst, abs(want - got))
            plain = max(plain, abs(want - undithered))
        check(worst < 6, "grey ramp 8x8 block brightness error %.1f (nearest pen alone: %.1f)" % (worst, plain))

        # pale lines: an opaque d7d7d7 line kept off pen 0 stays one solid pen
        line = remap(so, [0xffd7d7d7] * 16, 16, 1)
        check(len(set(line)) == 1 and line[0] != 0, "opaque d7d7d7 line on e8e8e8 stays solid, off pen 0")

        # near pen: on a 256 colour Workbench d7d7d7 shares a dedede pen
        # (PRECISION_IMAGE); dithering that small error dotted the line with cecece
        PAL.extend([0xdedede, 0xcecece])
        line = remap(so, [0xffd7d7d7] * 32, 32, 1)
        check(set(line) == {len(PAL) - 2}, "opaque d7d7d7 line with a dedede pen draws solid dedede (got %s)" % sorted(set(line)))
        del PAL[-2:]
    if failed:
        sys.exit(1)


if __name__ == "__main__":
    main()
