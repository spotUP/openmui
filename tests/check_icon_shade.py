#!/usr/bin/env python3
"""Prefs category icons on dark themes (workbench/prefs/Zune/iconshade.h).

The built-in icons are opaque ARGB art on MUI's light grey field; on a theme
with light text the Prefs list shows them inverted with the field left out.
The real art of every built-in icon is decoded here, shaded by the C code
compiled for the PC, and checked: no light block is left, and shading twice
gives the stock art back (a theme switched back to light shows it unchanged).
"""
import bz2
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'workbench/prefs/Zune'
FIELD = bytes((0xff, 0xd8, 0xd5, 0xd0))

HARNESS = r'''
#include <stdio.h>
#include "iconshade.h"
int main(int argc, char **argv)
{
    static unsigned char px[65536];
    size_t n = fread(px, 1, sizeof(px), stdin);
    if (argc > 1)
    {
        unsigned r, g, b;
        sscanf(argv[1], "%u,%u,%u", &r, &g, &b);
        return icon_dark_text(r, g, b);
    }
    icon_shade(px, n / 4);
    fwrite(px, 1, n, stdout);
    return 0;
}
'''


def icon_art(path):
    text = path.read_text(encoding='latin1')
    m = re.search(r'(?:icon32|default_icon)\[\]\s*=\s*\{(.*?)\};', text, re.S)
    if not m:
        return None
    data = bytearray()
    for tok in re.sub(r'//[^\n]*', '', m.group(1)).split(','):
        tok = tok.strip()
        if tok:
            data.append(0 if tok == "'\\0'" else ord(tok[1]) if tok[0] == "'" else int(tok, 0))
    assert data[8:11] == b'BZ2', path
    return bz2.decompress(bytes(data[16:]))


def main():
    cc = shutil.which('cc') or shutil.which('gcc')
    if not cc:
        print('check_icon_shade: no host C compiler, skipped')
        return 0
    arts = {p.name: a for p in sorted(SRC.glob('*p.c')) if (a := icon_art(p))}
    assert len(arts) == 12, sorted(arts)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / 'h.c').write_text(HARNESS)
        exe = tmp / 'shade'
        subprocess.run([cc, '-O1', '-Wall', '-Werror', '-I', str(SRC), '-o', str(exe),
                        str(tmp / 'h.c')], check=True)

        def shade(px):
            return subprocess.run([str(exe)], input=px, capture_output=True,
                                  check=True).stdout

        for name, art in arts.items():
            pixels = [art[i:i + 4] for i in range(0, len(art), 4)]
            assert all(p[0] == 0xff for p in pixels), name
            dark = shade(art)
            dpix = [dark[i:i + 4] for i in range(0, len(dark), 4)]
            for p, d in zip(pixels, dpix):
                if p == FIELD:
                    assert d[0] == 0, name           # field left out
                else:
                    assert d[0] == 0xff and d[1:] == bytes(255 - c for c in p[1:]), name
            assert FIELD not in dpix, name           # no light block
            assert shade(dark) == art, name          # light theme: stock art back

        dark_text = lambda rgb: subprocess.run([str(exe), rgb], input=b'').returncode
        assert dark_text('255,255,255') == 1 and dark_text('200,200,200') == 1
        assert dark_text('0,0,0') == 0 and dark_text('80,80,80') == 0
    print('check_icon_shade: %d icons OK' % len(arts))
    return 0


if __name__ == '__main__':
    sys.exit(main())
