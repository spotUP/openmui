#!/usr/bin/env python3
"""Framed components in the bundled themes fill with the paper colour.

GroupFrameT groups (MUII_GroupBack), register pages (MUII_RegisterBack) and
page groups (MUII_PageBack) take MUICFG_Background_Framed, _Register and
_Page. Up Rough Dark had them on the window background, so on screen its
frames drew only their outlines. Each must be the theme's paper colour, the
UP-MCC surface that list and text fields (MUICFG_Background_List) use, and
differ from the window background.

    check_theme_panels.py
"""
import struct
import sys
from pathlib import Path

THEMES = Path(__file__).resolve().parent.parent / 'dist/Themes'
WINDOW, LIST = 0x37, 0x3a
PANELS = {0x5a: 'Background_Framed', 0x54: 'Background_Register',
          0x95: 'Background_Page'}


def records(path):
    """The MUIC records of a FORM PREF settings file: id -> bytes"""
    data, out, i = path.read_bytes(), {}, 12
    while i + 8 <= len(data):
        cid, size = data[i:i + 4], struct.unpack('>I', data[i + 4:i + 8])[0]
        body, i = data[i + 8:i + 8 + size], i + 8 + size + (size & 1)
        j = 0
        while cid == b'MUIC' and j + 8 <= len(body):
            rid, rlen = struct.unpack('>II', body[j:j + 8])
            out[rid] = body[j + 8:j + 8 + rlen]
            j += 8 + rlen
    return out


def main():
    themes = sorted(THEMES.glob('*.prefs'))
    if not themes:
        sys.exit(f'no themes in {THEMES}')
    bad = []
    for path in themes:
        rec = records(path)
        paper, window = rec.get(LIST), rec.get(WINDOW)
        for rid, name in PANELS.items():
            if rec.get(rid) != paper or rec.get(rid) == window:
                bad.append(f'{path.name}: {name} {rec.get(rid)!r}, paper '
                           f'{paper!r}, window {window!r}')
    for line in bad:
        print('[ERROR]', line)
    if bad:
        sys.exit(1)
    print(f'[OK] {len(themes)} themes: framed, register and page '
          'backgrounds are the paper colour')


if __name__ == '__main__':
    main()
