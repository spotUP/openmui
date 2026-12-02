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
    # as datatypescache.c png_pen_get: opaque colours kept off the background's pen
    bgpen = PAL.index(BG)
    p = nearest(c)
    if p == bgpen and opaque and key4(c) != key4(BG):
        return nearest(c, bgpen) | FORCED
    return p


@RGB
def rgb(ctx, p):
    return PAL[p & 0xff]


def remap(so, pixels, w, h, cell=False, bg_in=None, cls=None):
    argb = (ctypes.c_ulong * (w * h))(*pixels)
    out = (ctypes.c_ubyte * (w * h))()
    err = (ctypes.c_short * (6 * (w + 2)))()
    bg_in = BG if bg_in is None else bg_in
    if cell:
        so.png_remap_cell(argb, w, BG, bg_in, cls, out, err, pen, rgb, None)
    else:
        so.png_remap(argb, w, w, h, BG, bg_in, cls, out, err, pen, rgb, None)
    return list(out)


def main():
    global BG
    failed = 0
    with tempfile.TemporaryDirectory() as tmp:
        lib = Path(tmp) / "pngremap.so"
        subprocess.run(["cc", "-shared", "-fPIC", "-Wall", "-Werror", "-o", str(lib), str(SRC)],
                       check=True)
        so = ctypes.CDLL(str(lib))
        so.png_blend.restype = ctypes.c_ulong
        so.png_blend.argtypes = [ctypes.c_ulong, ctypes.c_ulong]
        so.png_remap.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong,
                                 ctypes.c_ulong, ctypes.c_ulong, ctypes.c_void_p,
                                 ctypes.c_void_p, ctypes.c_void_p, PEN, RGB, ctypes.c_void_p]
        so.png_remap_cell.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong,
                                      ctypes.c_ulong, ctypes.c_void_p,
                                      ctypes.c_void_p, ctypes.c_void_p, PEN, RGB, ctypes.c_void_p]
        so.png_bg_classes.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong,
                                      ctypes.c_void_p]
        so.png_bg_sample.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong,
                                     ctypes.c_ulong, ctypes.c_ulong, ctypes.c_void_p, ctypes.c_int,
                                     ctypes.POINTER(ctypes.c_long), ctypes.POINTER(ctypes.c_long)]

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

        # background under the picture: soft pixels blend onto the pen read at a
        # transparent pixel beside them (datatypescache.c png_bitmap_for), not pen 0
        pic = [0x00000000, 0x00000000, 0x80000000, 0xff000000,
               0x00000000, 0x80000000, 0xff000000, 0xff000000]
        sx, sy = ctypes.c_long(), ctypes.c_long()
        found = so.png_bg_sample((ctypes.c_ulong * 8)(*pic), 4, 2, 2, 2, None, 0,
                                 ctypes.byref(sx), ctypes.byref(sy))
        check(found and (sx.value, sy.value) == (1, 0),
              "background sample at the transparent pixel beside a soft one (got %d %d,%d)"
              % (found, sx.value, sy.value))
        check(not so.png_bg_sample((ctypes.c_ulong * 2)(0xff000000, 0x00000000), 2, 1, 2, 1,
                                   None, 0, ctypes.byref(sx), ctypes.byref(sy)),
              "no background sample when nothing is blended")
        on_light = remap(so, [0x80000000] * 4, 4, 1)
        BG = PAL[5]
        on_dark = remap(so, [0x80000000] * 4, 4, 1)
        BG = PAL[0]
        check(set(on_dark) <= {1, 5} and set(on_light) != set(on_dark),
              "half black on a 424242 background draws 000000/424242, not the e8e8e8 blend "
              "(dark %s, light %s)" % (on_dark, on_light))

        # a frame ring: soft pixels outside the opaque ring blend onto the parent
        # (sampled outside), those inside onto the frame's inside (sampled in the
        # hole), so the inner antialiasing of a frame round a dark list is not lit
        # by the light window behind it. 9x9: soft outer ring, opaque ring, soft
        # inner ring, transparent hole.
        n = 9
        def ring(x, y):
            d = min(x, y, n - 1 - x, n - 1 - y)
            return {0: 0x00000000, 1: 0x80000000, 2: 0xff000000, 3: 0x80000000}.get(d, 0x00000000)
        rp = [ring(x, y) for y in range(n) for x in range(n)]
        argb = (ctypes.c_ulong * (n * n))(*rp)
        cls = (ctypes.c_ubyte * (n * n))()
        soft_in = so.png_bg_classes(argb, n, n, cls)
        check(soft_in and cls[1 * n + 4] == 0 and cls[3 * n + 4] == 1 and cls[4 * n + 4] == 1
              and cls[0] == 0,
              "ring: soft pixels inside the opaque ring are inner, outside ones outer")
        inner = so.png_bg_sample(argb, n, n, n, n, cls, 1, ctypes.byref(sx), ctypes.byref(sy))
        check(inner and cls[sy.value * n + sx.value] == 1 and rp[sy.value * n + sx.value] == 0,
              "ring: inner sample is a hole pixel (got %d,%d)" % (sx.value, sy.value))
        outer = so.png_bg_sample(argb, n, n, n, n, cls, 0, ctypes.byref(sx), ctypes.byref(sy))
        check(outer and cls[sy.value * n + sx.value] == 0 and rp[sy.value * n + sx.value] == 0,
              "ring: outer sample stays outside the ring (got %d,%d)" % (sx.value, sy.value))
        out = remap(so, rp, n, n, bg_in=PAL[1], cls=cls)
        check(out[3 * n + 4] == 1 and out[1 * n + 4] != 1,
              "ring: inner soft pixel blends onto the inside 000000, outer onto e8e8e8 (%d %d)"
              % (out[3 * n + 4], out[1 * n + 4]))
        check(not so.png_bg_classes((ctypes.c_ulong * 4)(0x80000000, 0xff000000, 0, 0), 2, 2,
                                    (ctypes.c_ubyte * 4)()),
              "no inner pixels without an enclosing opaque ring")

        # frame cells: sides and centre repeat (frame_tile.c); dither carried along
        # them breaks at each repeat. A 0x606060 cell (between pens 424242 and
        # 888888) must give each side line one pen along its repeat direction.
        s, c = 12, 4
        cell = [0xff606060] * (s * s)
        for name, out in (("whole", remap(so, cell, s, s)), ("cell", remap(so, cell, s, s, True))):
            rows = all(len({out[y * s + x] for x in range(c, s - c)}) == 1
                       for y in list(range(c)) + list(range(s - c, s)))
            cols = all(len({out[y * s + x] for y in range(c, s - c)}) == 1
                       for x in list(range(c)) + list(range(s - c, s)))
            corner = len({out[y * s + x] for y in range(c) for x in range(c)}) > 1
            if name == "whole":
                print("     (whole-cell dither: sides constant %s)" % (rows and cols))
            else:
                check(rows and cols, "frame cell sides constant along their repeat (seam free)")
                check(corner, "frame cell corners still dithered")
    if failed:
        sys.exit(1)


if __name__ == "__main__":
    main()
