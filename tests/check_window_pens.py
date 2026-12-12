#!/usr/bin/env python3
"""Run linked Window pen setup/cleanup on a 68000 with modeled OS services.

MUI_ObtainPen responses model owned, shared, borrowed and failed pens;
MUI_ReleasePen runs unmodified, so lost ownership bits cause a leak here.
This checks ownership and the public UWORD pen array, not color quality.
"""
import sys
from collections import Counter
from pathlib import Path
from check_class_lifetime import Harness, INTUITION, MASTER

CLASS, OBJECT, GLOBAL, PREFS = 0x70000, 0x71000, 0x72000, 0x73000
SCREEN, DRAWINFO, DRAWPENS, COLORMAP = 0x75000, 0x76000, 0x76100, 0x77000
GFX, SPECS, MESSAGE = 0x78000, 0x79000, 0x7a000
# Native offsets checked with offsetof against window.c and the classic SDK.
# The window's render info: 4 bytes into its data (wd_AreaRenderInfo first)
DATA = OBJECT + 68
import window_layout as W
INST = OBJECT + 64   # the window's instance data (class offset 64)
USER_SCREEN, CREATE_FLAGS = INST + W.USER_SCREEN, INST + W.CRT_FLAGS
PUBLIC_PENS = DATA + 72  # after mri_Fonts (9 pointers), which follow mri_Flags as in MUI 3.8


class PenHarness(Harness):
    def __init__(self, path, handles, derived):
        super().__init__(path)
        self.handles = handles
        self.derived = derived
        self.requests = []
        self.released = []
        self.mem.w16(CLASS + 32, 64)
        self.mem.w32(OBJECT, GLOBAL)
        self.mem.w32(GLOBAL + 20, PREFS)
        self.mem.w32(USER_SCREEN, SCREEN)
        # The render info's tail (mri_Tail, offset 88 of the window's data:
        # clip regions, buffer rastport, custom frames) as a window keeps
        # it from its first setup; the pen checks count allocations after it
        self.mem.w32(DATA + 88, 0x7d800)
        self.mem.w32(CREATE_FLAGS, 0x800)  # Borderless avoids unrelated sysiclass.
        self.mem.w16(SCREEN + 12, 640)
        self.mem.w16(SCREEN + 14, 256)
        self.mem.w32(SCREEN + 48, COLORMAP)
        self.mem.w32(DRAWINFO + 4, DRAWPENS)
        for i in range(12):
            self.mem.w16(DRAWPENS + 2 * i, i)
        size = self.mem.r32(self.symbols['_LibInitTable'])
        self.mem.w32(MASTER + size - 4, SPECS)
        for i in range(8):
            text = '' if derived and i in (1, 3) else f'r{i:08x},00000000,00000000'
            self.mem.w_block(SPECS + 32 * i, text.encode() + b'\0')
        self.mem.w32(self.symbols['_GfxBase'], GFX)
        self.trap(INTUITION - 690, lambda: self.cpu.w_reg(0, DRAWINFO))
        self.trap(INTUITION - 696, lambda: None)
        self.trap(GFX - 960, lambda: self.cpu.w_reg(0, 4))
        self.trap(GFX - 900, self.rgb)
        self.trap(GFX - 948, self.release_pen)
        # libgcc's 68000 division helper delegates to utility.library.
        self.trap(self.symbols['___divsi3'], lambda: self.cpu.w_reg(0,
            self.mem.r32(self.cpu.r_sp() + 4) //
            self.mem.r32(self.cpu.r_sp() + 8)))
        for name in ('_UtilityBase', '___UtilityBase'):
            if name in self.symbols:
                self.mem.w32(self.symbols[name], 0x7b000)
        self.trap(0x7b000 - 156, self.udiv)
        self.trap(self.symbols['_load_custom_frame'], lambda: self.cpu.w_reg(0, 0))
        self.trap(self.symbols['_dispose_custom_frame'], lambda: None)
        self.trap(self.symbols['_zune_imspec_setup'], lambda: self.cpu.w_reg(0, 0))
        self.trap(self.symbols['_zune_imspec_cleanup'], lambda: None)
        self.trap(self.symbols['_MUI_ObtainPen'], self.obtain_pen)

    def udiv(self):
        quotient, remainder = divmod(self.cpu.r_reg(0), self.cpu.r_reg(1))
        self.cpu.w_reg(0, quotient)
        self.cpu.w_reg(1, remainder)

    def rgb(self):
        assert self.cpu.r_reg(8) == COLORMAP
        for i in range(3):
            self.mem.w32(self.cpu.r_reg(9) + 4 * i, (self.cpu.r_reg(0) * 0x20) * 0x01010101)

    def obtain_pen(self):
        sp = self.cpu.r_sp()
        assert self.mem.r32(sp + 4) == DATA
        assert self.mem.r32(sp + 12) == 0
        spec = self.mem.r_cstr(self.mem.r32(sp + 8))
        if spec == '':
            # the active object's colour (the harness's empty settings):
            # no MUI pen, none to release
            self.cpu.w_reg(0, 0xffffffff)
            return
        if self.derived and spec == 'rc0c0c0c0,c0c0c0c0,c0c0c0c0':
            index = 1
        elif self.derived and spec == 'rd0d0d0d0,d0d0d0d0,d0d0d0d0':
            index = 3
        else:
            index = int(spec[1:9], 16)
            assert spec == f'r{index:08x},00000000,00000000', spec
        assert index not in self.requests and 0 <= index < 8
        self.requests.append(index)
        self.cpu.w_reg(0, self.handles[index] & 0xffffffff)

    def release_pen(self):
        assert self.cpu.r_reg(8) == COLORMAP
        self.released.append(self.cpu.r_reg(0))


def check(path):
    from check_window_lifecycle import WindowHarness
    for derived in (False, True):
        # Owned pens carry MUI 3.9's 0xffff0000 flag.
        for handles in ([0xffff0000 | i for i in range(8)],
                        [2, 0xffff0009, -1, 0xffff0009, 4, 0xffff0000, 6,
                         0xffff000b]):
            h = WindowHarness(path, 'root setup failure', handles, derived)
            try:
                for cycle in range(3):
                    h.requests.clear()
                    h.released.clear()
                    # Real open acquires pens, then the failed child setup
                    # takes the window's resource cleanup path.
                    h.opened(1)
                    assert len(h.requests) == 8, 'MARK must also be initialized'
                    pens = h.mem.r32(DATA + 12)
                    assert pens == PUBLIC_PENS
                    for i, handle in enumerate(handles):
                        # Failed BACKGROUND allocation borrows BACKGROUNDPEN=7.
                        expected = 7 if handle == -1 else handle & 0xffff
                        assert h.mem.r16(pens + 2 * i) == expected, (i, handle)
                    expected = [p & 0xffff for p in handles if p > 0xffff]
                    assert Counter(h.released) == Counter(expected), (cycle, h.released, expected)
                    # Cleanup consumes ownership; stale handles cannot release twice.
                    h.opened(0)
                    assert Counter(h.released) == Counter(expected)
                    assert not h.allocations, 'derived shades need no heap storage'
            finally:
                h.machine.cleanup()
    print(f'{path.name}: window owned/borrowed/failed/shared pens balance '
          'across repeated setup and cleanup; public pen ABI stays UWORD')


def check_font_pens(path):
    """MUI 4 font colours (mui4draw.c): the module obtains the pens at each
    window setup and gives them back at each cleanup; without the module or
    without memory the window opens and text keeps the text pen."""
    from check_window_lifecycle import WindowHarness
    FLAGS, TAIL, TAIL_SIZE, FONTPENS = DATA + 24, DATA + 88, 348, 1 << 31
    MUI4_DRAW, FONT_PEN_NORMAL, TEXT_PEN = PREFS + 1278, 1305, 5
    GET_STRING = 0x90420900
    AREA, FLAGS2, RENDERINFO = 0x7d800, 104, 28
    SPEC = 0x7a100
    COLOURS = {1: 0xffff0010, 6: 0xffff0015}  # Normal and Big have one

    class FontHarness(WindowHarness):
        def __init__(self, module):
            super().__init__(path)
            self.module, self.lookups = module, 0
            self.font_pens, self.drawn = [], []
            self.mem.w32(TAIL, self.alloc(TAIL_SIZE))
            self.mem.w16(MUI4_DRAW, 1)
            self.trap(self.symbols['_zune_module_get'], self.module_get)
            self.trap(self.symbols['_zune_text_draw_plain'], lambda:
                      self.drawn.append(self.mem.r8(self.rastport() + 25)))
            self.trap(GFX - 342, lambda: self.mem.w8(
                self.cpu.r_reg(9) + 25, self.cpu.r_reg(0) & 0xff))

        def rastport(self):
            return self.mem.r32(DATA + 20)

        def module_get(self):
            self.lookups += 1
            self.mem.w32(self.mem.r32(self.cpu.r_sp() + 8), 0)
            self.cpu.w_reg(0, self.symbols['_mui4draw_module']
                           if self.module else 0)

        def method(self):
            sp = self.cpu.r_sp()
            method, item = self.mem.r32(sp + 8), self.mem.r32(sp + 12)
            super().method()
            if method == GET_STRING:
                preset = item - FONT_PEN_NORMAL + 1
                self.mem.w_block(SPEC, (f'f{preset}' if preset in COLOURS
                                        else '').encode() + b'\0')
                self.cpu.w_reg(0, SPEC)

        def obtain_pen(self):
            spec = self.mem.r_cstr(self.mem.r32(self.cpu.r_sp() + 8))
            if not spec.startswith('f'):
                return super().obtain_pen()
            self.font_pens.append(COLOURS[int(spec[1:])])
            self.cpu.w_reg(0, self.font_pens[-1])

        def cycle(self, preset=1):
            """Open, draw a text in the text pen and one in another, close."""
            self.requests.clear()
            self.released.clear()
            self.font_pens.clear()
            self.drawn.clear()
            self.opened(1)
            self.mem.w32(AREA + RENDERINFO, DATA)
            self.mem.w32(AREA + FLAGS2, preset << 12
                         if self.mem.r32(FLAGS) & FONTPENS else 0)
            rp = self.rastport()
            for pen in (TEXT_PEN, 3):
                self.mem.w8(rp + 25, pen)
                self.call('zune_text_draw', 0x7da00, AREA, 0, 9, 0)
                assert self.mem.r8(rp + 25) == pen, 'the pen is put back'
            self.opened(0)
            owned = [0xffff0000 | i for i in range(8)] + self.font_pens
            assert Counter(self.released) == Counter(p & 0xffff for p in owned)
            assert len(self.allocations) == 1, 'only the tail stays'

    def run(module, steps):
        h = FontHarness(module)
        try:
            steps(h)
        finally:
            h.machine.cleanup()

    def loaded(h):
        for _ in range(3):
            h.cycle()
            assert h.font_pens == list(COLOURS.values())
            assert h.drawn == [0x10, 3]
            assert h.mem.r32(FLAGS) & FONTPENS
        assert h.lookups == 1, 'the table is kept'
        h.cycle(2)  # a preset without a colour
        assert h.drawn == [TEXT_PEN, 3]
        h.mem.w16(MUI4_DRAW, 0)  # the settings changed to MUI 3's
        h.cycle()
        assert not h.font_pens and h.drawn == [TEXT_PEN, 3]

    def plain(h):
        h.cycle()
        assert not h.font_pens and h.drawn == [TEXT_PEN, 3]
        assert not h.mem.r32(FLAGS) & FONTPENS
        assert h.mem.r32(TAIL) in h.allocations

    def no_memory(h):
        h.fail_alloc = True
        plain(h)
        assert not h.fail_alloc, 'the longer tail was asked for'
        h.cycle()  # memory is back
        assert h.drawn == [0x10, 3]

    def mui3(h):
        h.mem.w16(MUI4_DRAW, 0)
        plain(h)
        assert not h.lookups, 'MUI 3 settings do not ask for the module'

    run(True, loaded)
    run(False, plain)
    run(True, no_memory)
    run(True, mui3)
    print(f'{path.name}: MUI 4 font pens balance with the module, without '
          'it and without memory')


if __name__ == '__main__':
    for name in sys.argv[1:]:
        check(Path(name))
        check_font_pens(Path(name))
