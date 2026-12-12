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


MODS = [
    (b"\xa7C=1", b"C", 1),
    (b"\xa7SC=1", b"C", -1),
    (b"\xa7BR=4 C=2", b"C", 2),
    (b"\xa7BR=11", b"C", -1),
    (b"\xa7SC=3\xa7C=1", b"SC", 3),
    (b"\xa7SC=3\xa7C=1", b"C", 1),
    (b"", b"C", -1),
]

# an edited frame keeps its tint and VIS: (spec, tint, fade, result)
FRAME_MODS = [
    (b"102211", 0x011fa6ff, 50, b"102211\xa7TI=1fa6ff VIS=50"),
    (b"102211", 0x011fa6ff, 0, b"102211\xa7TI=1fa6ff"),
    (b"102211", 0, 75, b"102211\xa7VIS=25"),
    (b"102211", 0, 100, b"102211\xa7VIS=0"),
    (b"102211", 0, 0, b"102211"),
]

# a frame tint item of the settings: (item, tint, fade)
FRAME_ITEMS = [
    (b"r1fa6ff", 0x011fa6ff, 0),
    (b"r1fa6ff/50", 0x011fa6ff, 50),
    (b"/25", 0, 75),
    (b"/0", 0, 100),
    (b"r1fa6ff/100", 0x011fa6ff, 0),
    (b"", 0, 0),
    (b"bad", 0, 0),
]

# an edited image keeps the old value's modifiers only on a "5:" picture:
# (new spec, old spec, size, result or None when it does not fit)
IMAGE_MODS = [
    (b"5:Pic/a.png", b"5:Pic/b.png\xa7BR=4 C=1", 64, b"5:Pic/a.png\xa7BR=4 C=1"),
    (b"0:128", b"5:Pic/b.png\xa7BR=4 C=1", 64, b"0:128"),
    (b"2:ff,0,0", b"\xa7BR=11", 64, b"2:ff,0,0"),
    (b"5:Pic/a.png\xa7C=1", b"5:Pic/b.png\xa7BR=4", 64, b"5:Pic/a.png\xa7C=1"),
    (b"5:Pic/a.png", b"5:Pic/b.png", 64, b"5:Pic/a.png"),
    (b"5:Pic/a.png", b"5:Pic/b.png\xa7BR=4 C=1", 16, None),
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

        for mods, key, want in MODS:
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

        for spec, tint, fade, want in FRAME_MODS:
            buf = ctypes.create_string_buffer(spec, 32)
            so.mui4_frame_mods(buf, ctypes.c_ulong(tint), fade)
            if buf.value != want:
                print("[ERROR] frame modifiers", spec, buf.value, "want", want)
                fails += 1

        for item, tint, fade in FRAME_ITEMS:
            t, f = ctypes.c_ulong(), ctypes.c_int()
            so.mui4_frame_item(item, ctypes.byref(t), ctypes.byref(f))
            if (t.value, f.value) != (tint, fade):
                print("[ERROR] frame item", item, hex(t.value), f.value)
                fails += 1

        for spec, old, size, want in IMAGE_MODS:
            buf = ctypes.create_string_buffer(size)
            ok = so.mui4_image_mods(buf, size, spec, old)
            if (buf.value if ok else None) != want:
                print("[ERROR] image modifiers", spec, old, ok, buf.value, "want", want)
                fails += 1

    total = len(GRADIENTS) + len(BAD_GRADIENTS) + len(SPECS) + len(FONTS) + len(MODS) \
        + len(FRAME_MODS) + len(FRAME_ITEMS) + len(IMAGE_MODS)
    print(("[OK]" if not fails else "[ERROR]"), f"{total - fails}/{total} MUI 4 values")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
