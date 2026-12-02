#!/usr/bin/env python3
"""Parse the MorphOS MUI 4 value forms of Simply Black (by Jambalah).

Compiles workbench/libs/muimaster/mui4spec.c on the host with cc and feeds
it every MUI 4 string the Simply Black prefs file holds: gradients, frame
and background modifiers after the 0xa7 byte, font colour fields.
"""
import ctypes
import subprocess
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "workbench/libs/muimaster/mui4spec.c"
MOD = b"\xa7"

# value, angle, first stop, last stop
GRADIENTS = [
    (b"1|r010102|r2c3031|H", 90, (0x01, 0x01, 0x02), (0x2c, 0x30, 0x31)),
    (b"1|r1b394a|r4b676f|H", 90, (0x1b, 0x39, 0x4a), (0x4b, 0x67, 0x6f)),
    (b"1|r14263d|r54757f|H", 90, (0x14, 0x26, 0x3d), (0x54, 0x75, 0x7f)),
    (b"1|r444444|r000000|H", 90, (0x44, 0x44, 0x44), (0, 0, 0)),
    (b"1|r000000|r184e60|H", 90, (0, 0, 0), (0x18, 0x4e, 0x60)),
    (b"1|r184e60|r000000|H", 90, (0x18, 0x4e, 0x60), (0, 0, 0)),
    (b"0|r12254c|r0074a6|H", 90, (0x12, 0x25, 0x4c), (0x00, 0x74, 0xa6)),
    (b"3|r163145|r778f9a|H", 90, (0x16, 0x31, 0x45), (0x77, 0x8f, 0x9a)),
    (b"1|r2e3c54|r337092|H", 90, (0x2e, 0x3c, 0x54), (0x33, 0x70, 0x92)),
    (b"1|r000000|r808080|rffffff|V", 0, (0, 0, 0), (0xff, 0xff, 0xff)),
]
BAD_GRADIENTS = [b"1|r010102|H", b"1|r0101|r2c3031|H", b"1|r010102|r2c3031",
                 b"1|r010102|r2c3031|Q", b"H,0,0,0-1,1,1", b"x|r000000|r000000|H"]

# spec, length of the plain spec before the modifiers
SPECS = [
    (b"102211" + MOD + b"TI=1fa6ff", 6),
    (b"002222" + MOD + b"VIS=50", 6),
    (b"603322" + MOD + b"TI=38a0f3 VIS=25", 6),
    (b"006644", 6),
    (b":00000:gelb/square/BlackLight.png" + MOD + b"TI=008eff VIS=63 SC=3", 33),
    (MOD + b"BR=11", 0),
    (b"5:SYS:Prefs/Skins/SimplyBlack/BigBackground.png" + MOD + b"BR=4 C=2", 47),
    (b"2:r374e4f", 9),
    (b"", 0),
]

FONTS = [
    (b"Verdana/15/g/cb7ffff/C234d4d", b"Verdana/15"),
    (b"Verdana/16/cb3f3f3", b"Verdana/16"),
    (b"Verdana/15/ca3acb3/Ca2b5d3", b"Verdana/15"),
    (b"Verdana/14/cace6e6/C355656", b"Verdana/14"),
    (b"/-2/cace6e6", b""),
    (b"/-1/c9fcdf1/C326fa5", b""),
    (b"/c88b2d3", b""),
    (b"/s/cd6eef6/C15344d", b""),
    (b"/c84b5e4", b""),
    # MUI 3 specs stay as they are
    (b"topaz/8", b"topaz/8"),
    (b"XHelvetica/11", b"XHelvetica/11"),
    (b"fonts:cafe/12", b"fonts:cafe/12"),
    (b"", b""),
]


PICTURE_FRAMES = [
    (b":02264:FlatPapillon/Button.png", 7, (0, 2, 2, 6, 4)),
    (b":0BBD7:FlatPapillon/Tabulation.png", 7, (0, 11, 11, 13, 7)),
    (b":055AA:FlatPapillon/group_Shadow.png" + MOD + b"VIS=20", 7, (0, 5, 5, 10, 10)),
    (b"302211", 0, None),
    (b":0226:x.png", 0, None),
    (b":02264:", 0, None),
    (b":0226G:x.png", 0, None),
]


# spec, image dir, frames/ subdir, file name
FRAME_NAMES = [
    (b":02264:FlatPapillon/Button.png", b"MUI:Images/", 1, b"MUI:Images/frames/FlatPapillon/Button.png"),
    (b":02264:FlatPapillon/Button.png", b"MUI:Images/", 0, b"MUI:Images/FlatPapillon/Button.png"),
    (b":00000:gelb/square/BlackLight.png" + MOD + b"TI=008eff", b"LIBS:OpenMUI/Images/", 1,
     b"LIBS:OpenMUI/Images/frames/gelb/square/BlackLight.png"),
    (b":00000:", b"MUI:Images/", 1, None),
    (b":00000:" + b"x" * 300, b"MUI:Images/", 1, None),
]


def thickness_image(cell, left, right, top, bottom):
    """3 cells of cell x cell, 0xAARRGGBB: two grey frame cells, then the
    thickness map, white with a black content rectangle (none if left < 0)."""
    w = 3 * cell
    px = [0xff808080] * (w * cell)
    for y in range(cell):
        for x in range(cell):
            black = left >= 0 and left <= x < cell - right and top <= y < cell - bottom
            px[y * w + 2 * cell + x] = 0xff000000 if black else 0xffffffff
    return px


# cell, black inset left, right, top, bottom (-1: all white), want
THICKNESS = [
    (36, 4, 4, 4, 4, (4, 4, 4, 4)),        # FlatPapillon Button.png
    (54, 13, 13, 13, 13, (13, 13, 13, 13)),  # group_Shadow.png
    (24, 0, 0, 0, 0, (0, 0, 0, 0)),          # Tabulation.png: all black
    (24, 2, 5, 1, 4, (2, 5, 1, 4)),          # Readme_frames.txt example
    (24, -1, 0, 0, 0, (0, 0, 0, 0)),         # no content area
]

FONT_COLORS = [
    (b"Verdana/15/ca3acb3/Ca2b5d3", 0xa3acb3),
    (b"/c88b2d3", 0x88b2d3),
    (b"Verdana/15", -1),
    (b"Verdana/15/Ca2b5d3", -1),           # shadow colour only
    (b"Verdana/15/c12345", -1),            # five digits
]

MODS = [
    (b"102211" + MOD + b"TI=1fa6ff VIS=50", b"TI", 1, 0x1fa6ff),
    (b"102211" + MOD + b"TI=1fa6ff VIS=50", b"VIS", 0, 50),
    (b"102211" + MOD + b"VIS=0", b"VIS", 0, 0),
    (MOD + b"BR=-12", b"BR", 0, -12),
    (MOD + b"BR=36", b"BR", 0, 36),
    (b"5:x.png" + MOD + b"BR=4 C=2", b"C", 0, 2),
    (b"102211" + MOD + b"TI=1fa6ff", b"VIS", 0, None),
    (b"102211", b"TI", 1, None),
    (MOD + b"XBR=3", b"BR", 0, None),
]

# (function, colour, argument, result); blend packs (b << 8) | percent
COLOURS = [
    ("mui4_blend", 0xff0000, (0x0000ff << 8) | 50, 0x7f007f),
    ("mui4_blend", 0x1fa6ff, (0x000000 << 8) | 100, 0x1fa6ff),
    ("mui4_blend", 0x1fa6ff, (0xffffff << 8) | 0, 0xffffff),
    ("mui4_brighten", 0x808080, 50, 0xbfbfbf),
    ("mui4_brighten", 0x808080, -50, 0x404040),
    ("mui4_brighten", 0x808080, 0, 0x808080),
    ("mui4_brighten", 0x808080, 200, 0xffffff),
]


ART_MODS = [
    (b"\xa7C=1", b"C", 1),
    (b"\xa7SC=1", b"C", -1),
    (b"\xa7BR=4 C=2", b"C", 2),
    (b"\xa7BR=11", b"C", -1),
    (b"\xa7SC=3\xa7C=1", b"SC", 3),
    (b"\xa7SC=3\xa7C=1", b"C", 1),
    (b"", b"C", -1),
]


def main():
    with tempfile.TemporaryDirectory() as tmp:
        lib = Path(tmp) / "mui4spec.so"
        subprocess.run(["cc", "-shared", "-fPIC", "-Wall", "-Werror", "-o", str(lib), str(SRC)],
                       check=True)
        so = ctypes.CDLL(str(lib))
        fails = 0

        u3 = ctypes.c_ulong * 3
        for value, angle, first, last in GRADIENTS:
            a, s, e = ctypes.c_ulong(), u3(), u3()
            ok = so.mui4_gradient(value, ctypes.byref(a), s, e)
            got = (ok, a.value, tuple(s), tuple(e))
            if got != (1, angle, first, last):
                print("[ERROR] gradient", value, got)
                fails += 1
        for value in BAD_GRADIENTS:
            a, s, e = ctypes.c_ulong(), u3(), u3()
            if so.mui4_gradient(value, ctypes.byref(a), s, e):
                print("[ERROR] accepted bad gradient", value)
                fails += 1

        for value, n in SPECS:
            got = so.mui4_spec_len(value)
            if got != n:
                print("[ERROR] spec length", value, got, "want", n)
                fails += 1

        for mods, key, want in ART_MODS:
            got = so.mui4_mod_int(mods, key)
            if got != want:
                print("[ERROR] modifier", mods, key, got, "want", want)
                fails += 1

        for value, want in FONTS:
            buf = ctypes.create_string_buffer(value, len(value) + 1)
            so.mui4_font_cut(buf)
            if buf.value != want:
                print("[ERROR] font", value, buf.value, "want", want)
                fails += 1

        u5 = ctypes.c_ubyte * 5
        for value, off, digits in PICTURE_FRAMES:
            v = u5()
            got = so.mui4_picture_frame(value, v)
            if got != off or (off and tuple(v) != digits):
                print("[ERROR] picture frame", value, got, tuple(v))
                fails += 1

        for value, d, frames, want in FRAME_NAMES:
            buf = ctypes.create_string_buffer(256)
            ok = so.mui4_frame_name(buf, 256, d, frames, value)
            if (buf.value if ok else None) != want:
                print("[ERROR] frame name", value, d, frames, ok, buf.value)
                fails += 1

        for cell, l, r, t, b, want in THICKNESS:
            px = thickness_image(cell, l, r, t, b)
            arr = (ctypes.c_uint * len(px))(*px)
            out = (ctypes.c_ushort * 4)()
            so.mui4_frame_thickness(arr, 3 * cell, cell, out)
            if tuple(out) != want:
                print("[ERROR] thickness", cell, (l, r, t, b), tuple(out), "want", want)
                fails += 1

        so.mui4_font_color.restype = ctypes.c_long
        for value, want in FONT_COLORS:
            got = so.mui4_font_color(value)
            if got != want:
                print("[ERROR] font colour", value, hex(got))
                fails += 1
        for value, key, hexa, want in MODS:
            v = ctypes.c_long()
            got = so.mui4_mod_value(value, key, ctypes.byref(v), hexa)
            if (v.value if got else None) != want:
                print("[ERROR] modifier", value, key, got, v.value)
                fails += 1
        so.mui4_blend.restype = ctypes.c_ulong
        so.mui4_brighten.restype = ctypes.c_ulong
        for fn, a, b, want in COLOURS:
            got = getattr(so, fn)(ctypes.c_ulong(a), ctypes.c_long(b)) if fn == "mui4_brighten" \
                else so.mui4_blend(ctypes.c_ulong(a), ctypes.c_ulong(b >> 8), b & 0xff)
            if got != want:
                print("[ERROR]", fn, hex(a), b, hex(got))
                fails += 1

    total = len(ART_MODS) + len(FONT_COLORS) + len(MODS) + len(COLOURS) + len(PICTURE_FRAMES) + len(FRAME_NAMES) + len(THICKNESS) + len(GRADIENTS) + len(BAD_GRADIENTS) + len(SPECS) + len(FONTS)
    print(("[OK]" if not fails else "[ERROR]"), f"{total - fails}/{total} MUI 4 values")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
