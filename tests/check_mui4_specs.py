#!/usr/bin/env python3
"""Convert the MorphOS MUI 4 value forms of Simply Black (by Jambalah).

Compiles workbench/prefs/Zune/mui4conv.c on the host with cc and feeds it
every MUI 4 string the Simply Black prefs file holds (spotUP's list, PR #7):
gradients, frame and background modifiers after the 0xa7 byte, font colour
fields. The preferences program converts a theme's values with it once,
when it applies the theme; the library never sees these forms.
"""
import ctypes
import subprocess
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "workbench/prefs/Zune/mui4conv.c"
MOD = b"\xa7"


def g(d, a, b):
    """OpenMUI's gradient: direction, first and last stop as 8-bit triples"""
    f = lambda c: ",".join("%02x%02x%02x%02x" % (v, v, v, v) for v in c)
    return b"7:%s,%s-%s" % (d, f(a).encode(), f(b).encode())


# (value, font, expected result; None: the record is left out)
CASES = [
    # the digit is the direction, as MorphOS 3.21's MUI draws it: 0 (and 2,
    # mirrored) left to right, OpenMUI's H; 1 (and 3) top to bottom, V. A
    # trailing H or V changes nothing there.
    (b"7:1|r010102|r2c3031|H", 0, g(b"V", (1, 1, 2), (0x2c, 0x30, 0x31))),
    (b"7:1|r1b394a|r4b676f|H", 0, g(b"V", (0x1b, 0x39, 0x4a), (0x4b, 0x67, 0x6f))),
    (b"7:0|r12254c|r0074a6|H", 0, g(b"H", (0x12, 0x25, 0x4c), (0, 0x74, 0xa6))),
    (b"7:3|r163145|r778f9a|H", 0, g(b"V", (0x16, 0x31, 0x45), (0x77, 0x8f, 0x9a))),
    (b"7:1|r000000|r808080|rffffff|V", 0, g(b"V", (0, 0, 0), (0xff, 0xff, 0xff))),
    (b"7:2|rccd5eb|rffffff", 0, g(b"H", (0xcc, 0xd5, 0xeb), (0xff, 0xff, 0xff))),
    # MorphOS's own themes: no letter, 32-bit channels, a newline at the end
    (b"7:1|rd9e0ff|reff4ff", 0, g(b"V", (0xd9, 0xe0, 0xff), (0xef, 0xf4, 0xff))),
    (b"7:0|rbbb7bbb7,d1d0d1d0,fffcfffc|rffffffff,fffefffe,fffdfffd", 0,
     b"7:H,bbb7bbb7,d1d0d1d0,fffcfffc-ffffffff,fffefffe,fffdfffd"),
    (b"7:1|r000000|r4e4e4e|H\n", 0, g(b"V", (0, 0, 0), (0x4e, 0x4e, 0x4e))),
    # not a MUI 4 gradient: dropped (the setting's default applies)
    (b"7:1|r010102|H", 0, None),
    (b"7:1|r0101|r2c3031|H", 0, None),
    (b"7:1|r010102|r2c3031|Q", 0, None),
    (b"7:4|r010102|r2c3031", 0, None),
    (b"7:0|rbbb7bbb7,d1d0d1d0|rffffffff,fffefffe,fffdfffd", 0, None),
    (b"7:0|rbbb7bbb7,d1d0d1d0,fffcfff|rffffffff,fffefffe,fffdfffd", 0, None),
    # OpenMUI's own gradient stays
    (b"7:H,01010101,01010101,02020202-2c2c2c2c,30303030,31313131", 0,
     b"7:H,01010101,01010101,02020202-2c2c2c2c,30303030,31313131"),
    # modifiers cut off
    (b"102211" + MOD + b"TI=1fa6ff", 0, b"102211"),
    (b"002222" + MOD + b"VIS=50", 0, b"002222"),
    (b"603322" + MOD + b"TI=38a0f3 VIS=25", 0, b"603322"),
    (b"006644", 0, b"006644"),
    (MOD + b"BR=11", 0, None),
    (b"5:SYS:Prefs/Skins/SimplyBlack/BigBackground.png" + MOD + b"BR=4 C=2", 0,
     b"5:SYS:Prefs/Skins/SimplyBlack/BigBackground.png"),
    (b"2:r374e4f", 0, b"2:r374e4f"),
    # fonts
    (b"Verdana/15/g/cb7ffff/C234d4d", 1, b"Verdana/15"),
    (b"Verdana/16/cb3f3f3", 1, b"Verdana/16"),
    (b"Verdana/14/cace6e6/C355656", 1, b"Verdana/14"),
    (b"/-2/cace6e6", 1, None),
    (b"/-1/c9fcdf1/C326fa5", 1, None),
    (b"/c88b2d3", 1, None),
    (b"/s/cd6eef6/C15344d", 1, None),
    (b"topaz/8", 1, b"topaz/8"),
    (b"XHelvetica/11", 1, b"XHelvetica/11"),
    (b"fonts:cafe/12", 1, b"fonts:cafe/12"),
    # a font-like value of another setting is not cut
    (b"Verdana/15/g", 0, b"Verdana/15/g"),
]


# picture frames: (value, slot, expected spec, path; None: not a picture frame)
FRAMES = [
    (b":02264:FlatPapillon/Button.png", 15, b"r02264",
     b"LIBS:OpenMUI/Images/frames/FlatPapillon/Button.png"),
    (b":04445:FlatPapillon/InputTXT.png" + MOD + b"VIS=0", 0, b"c04445",
     b"LIBS:OpenMUI/Images/frames/FlatPapillon/InputTXT.png" + MOD + b"VIS=0"),
    (b":055AA:FlatPapillon/group_Shadow.png" + MOD + b"VIS=20\n", 4, b"g055aa",
     b"LIBS:OpenMUI/Images/frames/FlatPapillon/group_Shadow.png" + MOD + b"VIS=20"),
    (b":0BBD7:FlatPapillon/Tabulation.png", 3, b"f0bbd7",
     b"LIBS:OpenMUI/Images/frames/FlatPapillon/Tabulation.png"),
    (b":1KK00:x.png\n", 1, b"d1ff00", b"LIBS:OpenMUI/Images/frames/x.png"),
    (b":00000:Work:frames/y.png", 2, b"e00000", b"Work:frames/y.png"),
    (b":20000:x.png", 0, None, None),
    (b":0000:x.png", 0, None, None),
    (b":00000:", 0, None, None),
    (b":00000:" + MOD + b"VIS=0", 0, None, None),
    (b":00000:x.png", 16, None, None),
    (b"005555", 0, None, None),
]


# modifiers kept as items: (value, font, expected string item; None: none)
MODS = [
    (b"Verdana/15/g/cb7ffff/C234d4d", 1, b"rb7ffff"),
    (b"/-2/cace6e6", 1, b"race6e6"),
    (b"/s/C15344d", 1, None),
    (b"topaz/8", 1, None),
    (b"102211" + MOD + b"TI=1fa6ff VIS=50", 0, b"r1fa6ff/50"),
    (b"102211" + MOD + b"VIS=0", 0, b"/0"),
    (b"102211" + MOD + b"SC=3 TI=ffffff", 0, b"rffffff"),
    (b"102211" + MOD + b"VIS=100", 0, None),
    (b"102211", 0, None),
]

# background modifiers: (value, expected ULONG)
BGMODS = [
    (MOD + b"BR=11", 11),
    (b"5:x.png" + MOD + b"BR=4 C=1", 0x84),
    (b"5:x.png" + MOD + b"C=1", 0x80),
    (b"5:x.png" + MOD + b"BR=-20", 0),
    (b"2:r374e4f", 0),
]


def main():
    with tempfile.TemporaryDirectory() as tmp:
        lib = Path(tmp) / "mui4conv.so"
        subprocess.run(["cc", "-shared", "-fPIC", "-Wall", "-Werror", "-o", str(lib), str(SRC)],
                       check=True)
        so = ctypes.CDLL(str(lib))
        fails = 0
        for value, font, want in CASES:
            out = ctypes.create_string_buffer(256)
            n = so.mui4_convert(value, font, out, 256)
            got = out.raw[:n - 1] if n else None
            if got != want or (n and out.raw[n - 1] != 0):
                print("[ERROR]", value, "->", got, "want", want)
                fails += 1
        for value, slot, spec, path in FRAMES:
            sb, pb = ctypes.create_string_buffer(8), ctypes.create_string_buffer(256)
            n = so.mui4_frame(value, slot, sb, pb, 256)
            got = (sb.value, pb.value) if n else (None, None)
            if got != (spec, path):
                print("[ERROR] frame", value, "->", got, "want", (spec, path))
                fails += 1
        so.mui4_background_mod.restype = ctypes.c_ulong
        for value, font, want in MODS:
            out = ctypes.create_string_buffer(256)
            n = so.mui4_mod_string(value, font, out, 256)
            got = out.raw[:n - 1] if n else None
            if got != want:
                print("[ERROR] mods", value, "->", got, "want", want)
                fails += 1
        for value, want in BGMODS:
            got = so.mui4_background_mod(value)
            if got != want:
                print("[ERROR] background", value, "->", hex(got), "want", hex(want))
                fails += 1
    total = len(CASES) + len(FRAMES) + len(MODS) + len(BGMODS)
    print(("[OK]" if not fails else "[ERROR]"), f"{total - fails}/{total} MUI 4 values")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
