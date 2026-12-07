#!/usr/bin/env python3
"""A theme update reaches settings saved with the theme's older version.

Runs the linked Prefs program's theme_strip/theme_underlay (themes.c) on a
68000 with a modeled Dataspace. Save lists the ids it laid under from the
theme (MUICFG_ThemeIds); strip takes out exactly those, whatever values the
theme file has now, and keeps the user's own. Before the list, strip
matched the current theme file only, so an older version's values stayed
in global.prefs as user settings for good.

    check_theme_update.py BUILD_DIR/Prefs/OpenMUI
"""
import struct
import sys
from pathlib import Path

from check_prefs_cancel import PrefsHarness, DS_FIND, DS_REMOVE

MUICFG_THEME_IDS = 0x518
CFG, LIST, VALUE = 0x7a000, 0x7b000, 0x7c000


class ThemeHarness(PrefsHarness):
    def __init__(self, path, records):
        super().__init__(path)
        self.records = dict(records)
        self.removed, self.found = [], []

    def method(self):
        obj, method, ident = self.arg(0), self.arg(1), self.arg(2)
        assert obj == CFG, hex(obj)
        if method == DS_FIND:
            self.found.append(ident)
            self.cpu.w_reg(0, self.records.get(ident, 0))
            return
        if method == DS_REMOVE:
            self.records.pop(ident, None)
            self.removed.append(ident)
            self.cpu.w_reg(0, 1)
            return
        raise AssertionError(hex(method))


def check(path):
    # saved with the theme: 0x400, 0x401 and a picture frame (0x4a9) laid
    # under; 0x402 the user's own. The older theme value at 0x401 must go
    # even though the theme file holds another value there now.
    listed = [0x400, 0x401, 0x4a9]
    records = {MUICFG_THEME_IDS: LIST, 0x400: VALUE, 0x401: VALUE + 16,
               0x402: VALUE + 32, 0x4a9: VALUE + 48}
    h = ThemeHarness(path, records)
    try:
        h.mem.w_block(LIST, struct.pack('>%dL' % (len(listed) + 1), *listed, 0))
        h.call('theme_strip', CFG)
        assert h.removed == listed + [MUICFG_THEME_IDS], [hex(i) for i in h.removed]
        assert set(h.records) == {0x402}, 'the user\'s own setting is kept'
    finally:
        h.machine.cleanup()

    # no list and no theme: nothing is the theme's
    h = ThemeHarness(path, {0x402: VALUE})
    try:
        h.call('theme_strip', CFG)
        assert h.removed == [] and set(h.records) == {0x402}
    finally:
        h.machine.cleanup()

    # a save with no theme drops an earlier save's list
    h = ThemeHarness(path, {MUICFG_THEME_IDS: LIST})
    try:
        h.mem.w_block(LIST, struct.pack('>2L', 0x400, 0))
        h.call('theme_underlay', CFG)
        assert h.removed == [MUICFG_THEME_IDS] and h.records == {}
    finally:
        h.machine.cleanup()
    print(f'{path.name}: theme update strips the older version\'s values OK')


if __name__ == '__main__':
    check(Path(sys.argv[1]))
