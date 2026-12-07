# Zune68, lean edition

> **Renamed 2026-11-11: this edition is now OpenMUI** (first beta
> 0.1b1), earlier test builds were "Zune68k lean". OpenMUI is not MUI and
> is not affiliated with MUI's authors; MUI was created by Stefan
> Stuntz; MUI 4 and 5 come from the MUI team. The notes below keep the
> names of their time ("Zune", "Zune68k", "lean") where they describe what was done then. The rename changed
> texts only: the library file `muimaster.library`, the version numbers,
> `LIBS:Zune`, `ENV:Zune` and `ENVARC:Zune` are as they were; the prefs program is `SYS:Prefs/OpenMUI`,
> the installer drawer `SYS:OpenMUI` (was `SYS:Zune68k`), the switch tool
> `OpenMUISwitch` (was `ZuneSwitch`, source `workbench/tools/openmuiswitch`).
> The archive is `OpenMUI-0.1b1-DATE-amigaos3-m68k.lha`. See the
> [root README](../../README.md).
>
> **One library since 2026-11-11:** OpenMUI is `muimaster.library` only.
> `zunemaster.library` (the same library under a second name, which the
> prefs program opened first) is no longer built or installed; the
> installer takes an old one away ([below](#one-library-zunemasterlibrary-gone-2026-11-11)).
> Notes before that date that name both libraries describe their time.

Branch `lean`: Zune68 with the memory diet of Zune68k ported, so that it
reports MUI 5 (21.227) and stays close to MUI 3.8 in memory. The goal:
stock OS 3.1 works (68000 build the default, 68020 too), every feature
programs use is kept, Zune68's behaviour is kept (smart refresh, as MUI
3.8), and only MUI 5-only parts and rarely used classes become on-demand.
Each program sees the MUI it asks for: MUI 3 programs 19.35 (MUI 3.8),
MUI 4 programs 20.x, MUI 5 programs 21.227, unless Zune prefs' "Behave
as" says otherwise ([below](#each-program-gets-the-mui-it-asked-for-2026-11-06-phase-8)).

MUI-Demo, cold, OS 3.1 + 4 MB fast (FS-UAE, 68000 build):

| | library file | library alone | first program | each further | first window |
|---|---|---|---|---|---|
| MUI 3.8 | 166 KB | 238 KB | 460 KB | 211-219 KB | 1.48-1.5 s |
| Zune68 main | 429 KB | 535 KB | 832 KB | 334 KB | 1.9-2.0 s |
| lean | 277 KB (+215 KB in 44 class and module files) | 289 KB | 497 KB | 222 KB | 1.5 s |
| smaller | 262 KB (+236 KB in 47 class and module files) | 275 KB | 477 KB | 212 KB | 1.4 s |
| memory | 263 KB (+236 KB in 47 class and module files) | 276 KB | 468 KB | 203 KB | 1.4 s |
| realmem | 263 KB (+236 KB in 47 class and module files) | 276 KB | 465 KB | 200 KB | 1.4 s |
| mui45 | 265 KB (+ class and module files; Hyperlink.mcc, Settings.mui, Settingsgroup.mui new) | 278 KB | 467 KB | 200 KB | 1.4-1.5 s |
| smaller2 | 261 KB (+ Zmui45, Zprefs, Crawling as files) | 274 KB | 463 KB | 200 KB | 1.4 s |

(lean measured 2026-11-05 with GCC 16.2, after the modules below; smaller
2026-11-06 (branch `smaller`, [below](#a-smaller-library-2026-11-06-phase-3));
memory 2026-11-06 (branch `memory`, [below](#memory-per-program-2026-11-06-phase-4):
479,064 / 207,736 bytes, MUI 3.8 the same session 460,296 / 210,696-218,824;
this table is in KiB); realmem 2026-11-06 (branch `realmem`,
[below](#real-programs-memory-against-mui-38-2026-11-06-phase-4-follow-up):
476,368 / 204,456-204,504 bytes),
where lean measured the same session gave 289 / 490 / 212 KB; the other
rows 2026-11-04; mui45 2026-11-10, branch `mui45`,
[below](#mui-45-programs-a-wider-test-set-and-what-they-missed-2026-11-10-phase-6):
271,132-byte file, 284,536 / 478,016 / 204,520-204,584 bytes; `lean` the same session 285,136 /
478,616 / 204,520-204,584; smaller2 2026-11-11,
[below](#a-smaller-library-second-round-2026-11-11-phase-3): 267,400-byte file, 280,808 /
474,312 / 204,520-204,584 bytes, `lean` the same session 271,676 / 285,128 / 478,560 /
204,520-204,584.)

perfbench (68EC020, same session): lean is faster than MUI 3.8 in seven of
eight batches; "list active" is 4% slower (Zune68 main 7%).
opbench (27 operations one at a time, cycle-exact FS-UAE, 2026-11-12, branch `speed1`): 19 at
least as fast as MUI 3.8, typing, a Cycle set, a list scroll by a row and creating an
application slower ([below](#speed-round-1-every-common-operation-timed-against-mui-38-2026-11-12-gate-3)).

Details: [measurements.md](measurements.md), the class split:
[class-split.md](class-split.md), GCC 16.2 against GCC 6.5 (16.2 is 6 KB
smaller in memory and 1-3% faster in some batches):
[compiler.md](compiler.md).

## What differs from upstream

One commit per change, each meant to be able to stand as its own pull
request. Checked with `git cherry-pick` onto main: the commits with "-"
apply alone, the others on top of what "depends" names.

| commit | change | saving (MUI-Demo, OS 3.1) | depends |
|---|---|---|---|
| be74ee7d `muimaster: open rexxsyslib.library v36 so it starts on stock OS 3.1` | 3.1 has rexxsyslib 36; asking for 37 made the library fail to open | makes it open at all | - |
| 294fa0af `muimaster: open optional libraries on first use` | asl, commodities, rexxsyslib, datatypes, iffparse, diskfont, icon, workbench and the IEEE double libraries opened when a feature needs them (`lazylib.h`); a missing one fails only its feature; fonts in memory come from OpenFont | library alone -104 KB, first program -79 KB | be74ee7d (the rexxsyslib line) |
| 7f31a15e `muimaster: smaller per-application and per-list memory` | window positions on demand (was 6 KB per application), one block per notification, List title entry outside the pool, 1 KB list and window pools, list columns reserved as needed (at least 16) instead of 64 | each further -33 KB | 294fa0af (one line in notify.c) |
| 2475c0fd `Area: make the event and timer nodes at the first setup` | event/timer nodes, click position and context menu state in a block made at first setup, kept until dispose; Area 238 -> 136 bytes | each further -35 KB | - |
| f949dc3d `muimaster: MUI 3.8 behaviour that TheBar and YAM rely on` | MUIA_Group_Horiz settable after OM_NEW, MUIA_KnowsDisabled, draw mode restored after JAM2 drawing, Numericbutton formatting codes not drawn | none (fixes TheBar demo2/demo3, YAM labels) | - |
| cdecd1a7 `muimaster: rarely used and MUI 5-only classes as files loaded on demand` | 35 classes as `LIBS:Zune/<Name>.mui`, made through the built-in path; release and installer carry them | library file -109 KB, library alone -102 KB, first program -85 KB | 294fa0af (leave out its tests/lean/scripts/putlib.sh, lean tooling) |
| cd4f882e `Build: turn off bebbo GCC 6.5's auto-increment pass` | bebbo's `-fbbb` pass "i" made `(a2)+` and left later offsets from a2 unchanged: Numeric's OM_SET compared the wrong fields and relaid out the parent group on every set; `-fbbb=abcefhlmnprsz0` when the compiler has `-fbbb` | no memory change (+508 bytes); slider set 23.8 -> 2.75 ms, perfbench notify chain 31.3 -> 0.60 s | - |
| 3bde59da `Group: keep the children in the group, not in a Family object` | the child list in Group's instance data, Family's methods on it directly; no Family object per group | each further -5.5 KB, first program -5.3 KB (116 objects fewer), create+dispose -10% | - |
| fbba14ed `muimaster: 64-by-32-bit division of its own instead of libgcc's` | ZuneDiv64 for Numeric, Prop and String's 64-bit integers; libgcc's __udivdi3/__umoddi3 (3.2 KB) no longer linked | library file -3.5 KB, library alone and first program -3.3 KB | - |
| 6e32efa3 `Configdata: the screen's font by default, as MUI 3.8` | Tiny/Title/Big default to the screen font (were helvetica/9 and /15): no diskfont.library and no font from disk without saved prefs. **Visible**: frame titles in the screen font, as with MUI 3.8 | first program -18 KB, first window -0.05..0.1 s | - |
| 140d5b1f `List: make the horizontal scroller at the first setup` | MUI 3.9's horizontal list scroller (~1.3 KB of objects per list) made at the list's first setup instead of with the list | first program and each further -17.4 KB, first window -0.15..0.2 s | - |
| 08e1f52e `muimaster: Dtpic as a class file` | Dtpic in `LIBS:Zune/Dtpic.mui` (MUI 3.8 also ships it as a file); `zune_cf_refresh()` takes the library bases over again after a window opened cybergraphics.library | library file -4.9 KB (Dtpic.mui 6.3 KB), library alone and first program -4.6 KB | cdecd1a7 |
| 1978585e `muimaster: never load a real MUI .mui as an external class` | a `.mui` Zune has not built in (Pixmap.mui) is opened only if its id string says Zune68, read from its Resident tag before any of its code runs; real MUI 4/5's own Pixmap.mui, Popfrimage.mui... were loaded into Zune and crashed. Upstream candidate (cherry-picks onto main and builds) | none (+0.4 KB code) | - |
| 3170592b `muimaster: a private copy of each class file per library` | each library base LoadSegs its own copy of a class file; one shared copy served only the first of muimaster.library and zunemaster.library, so Zune prefs (zunemaster, with custom classes on muimaster) lost Balance.mui and opened no window | first program +136 bytes, each further 0 | cdecd1a7, 1978585e |
| e078b8d4 `Installer: classes into the first LIBS: directory, Pixmap.mui to LIBS:Zune` | Libs/MUI to `<first LIBS: dir>/MUI`, not MUI 4/5's own MUI:Libs/mui; Pixmap.mui with the class files in LIBS:Zune | none | cdecd1a7 |

The tools and reports (`tests/lean/`, `tools/lean/`, `docs/lean/`) are
for measuring only; they are not part of any of these changes.

## Audit fixes (2026-11-05)

A code review of the lean changes and of the unchanged Zune code, one
commit per area. Most are upstream bugs (every commit but the first and
the class-file check applies to main as well). Checked in FS-UAE: a clean
build, fullcheck (19 demos + MUI-Demo's 8 sub-windows, no alert, memory as
before) and the Popasl case below on OS 3.1 and 3.2.1.

| commit | fix |
|---|---|
| 60254ec4 Dataspace | ReadIFF/WriteIFF with the program's own IFF handle called iffparse through a NULL base (lean's lazy libraries) |
| 532b1ef9 List | a failed MUIA_List_Format no longer leaves the list without a format (crash at the next redraw); entries sized for the allocated columns; list images cleaned up at Cleanup (leak per reopen) and DeleteImage safe before setup; StringArray rows read only the columns they have (strlen() past short arrays); Remove_Selected in one pass; no ZText allocation per measured column |
| 1738c596, 4f22a12f Popasl | quitting with a requester open freed it under the requester's process; OS 3.0/3.1's asl.library has no AbortAslRequest (V44), Cleanup called it anyway. `tests/lean/popaslquit.c`: old library on 3.1 resets the machine, fixed one waits for Cancel (3.1) or aborts (3.2.1) |
| 1f9333ae Application | failed timer allocation left a stale pointer for RemInputHandler; timers a class forgot are aborted at dispose |
| ec22e098 Cycle | popup texts leaked when the popup window did not open |
| beee6061 Dtpic, Bitmap, brushes | ARGB read in little-endian order (wrong colours on RTG); masked blits through MyBltMaskBitMapRastPort (interleaved bitmaps); alpha brushes on planar screens read the picture on every draw and drew nothing |
| cd8c2341 Floattext, Dirlist, Pixmap | quiet list while typesetting; one notification per directory instead of four per file; CLUT matches remembered, rows written with WritePixelLine8 |
| cfb5ddda String, Slider | BufferPos clamped; new buffer starts empty; no strlen(NULL) |
| cf83a36e class files | the generator refuses register-argument functions in the jump table (the jumps use a0) |
| 1ceed3ab lean tests | REALDIR instead of a test machine's volume name |
| 78f0145e Group | 2-D groups keep their row and column arrays between AskMinMax passes (freed and allocated again every pass) |
| 00739c0a List | a cursor move clips only when a row needs it (on OS 3.1 a clip costs ~1.5 ms): cursor moves inside the view -33% |
| 8a36e810 Scrollbar | the scroller position goes to the prop only, not to both arrow buttons as well |
| 4b8072cc Notify | 24-byte nodes; MUIV_EveryTime messages with up to 7 parameters built on the stack, not kept twice: -4.4 KB per MUI-Demo |
| 92475b94 Image specs | built-in image and pattern spec strings shared, not copied per object |
| e2205d20 class files | Register, Bitmap, Bodychunk, ChunkyImage as class files: library -11.8 KB |
| 06caea05 Group | a virtual group's state in a block of its own: Group's data 168 -> 96 bytes (MUI 3.8: 42) |
| 329644e9 Area | setup-only and rarely set fields out of every object: Area's data 136 -> 114 bytes (MUI 3.8: 108); with Group -14.4 KB per MUI-Demo window |

Not changed, and why: Window's explicit cycle chain sorts in O(n^2) per added object (only programs that
call MUIM_Window_SetCycleChain, short chains); a `.mui` in LIBS:MUI is
read twice the first time (once to check its id, once by OpenLibrary);
Floattext still draws twice on a width change (old lines, then the
retypeset ones: typesetting first and drawing once left the text empty,
reverted); two programs starting at
the same moment can get the same ARexx port name.

## Settings and the image chooser (2026-11-05)

| commit | change |
|---|---|
| 63da03c4 Configdata | an application's own settings file is laid over the global settings instead of replacing them, and quitting with remembered windows writes only the window positions into it (measured on MUI 5: a 102-byte positions-only file, global settings kept). Before, the first quit froze an application's settings: the Zune prefs program ignored a saved Cycle image |
| dee49cc9 Imageadjust | the External page is a tree of the image drawers (double-click opens and closes a pack) with a preview of every image, names aligned; the chosen image's pack is open and the image centred when the page opens |
| dce5fcc2 Imageadjust | no preview for pictures larger than a gadget image (64x40, from the IFF or PNG header): one 96x48 logo made every row 50 px tall on the A1200; Workbench icons not listed |
| c86d5731 muimaster | external classes as MUI: each opened once and kept while used (MUI_GetClass references, objects); objects hold no open, so DisposeObject() instead of MUI_DisposeObject() leaks nothing; unused ones closed when a program closes the library. A1200: Rawimage.mcc had 96 opens and nothing could leave memory; now all leave on a flush |
| e5f03897 Coloradjust | an object behind "cond ? Child : TAG_IGNORE" was made anyway: one Rectangle lost per image chooser opened |
| afd238c0 Zune prefs | the System page's two classes deleted at the end; preference module libraries always closed |

## `make check` (2026-11-05)

The project's own checks (`tests/check_*.py`, linked 68000 code run in
amitools/vamos) need the Python that comes with the toolchain:
`make check PYTHON=~/opt/amiga-gcc16/libexec/amitools/bin/python` (the
system Python's amitools is too old: `Machine.from_name`). Until
2026-11-05 they had not been run on this branch; they then failed in 8
places, all where the checks fake an object or the library base at fixed
byte offsets that the lean edition moved (Area 238 -> 136 bytes, the
Application's window positions, the library base's new fields), or test a
behaviour the lean edition changed on purpose (screen font by default, one
block per notification, graphics.library asked before diskfont), plus two
from the audit fixes (Pixmap's row drawing, the BMA_FLAGS query). The
checks were updated, the library base keeps its class list and default
pens last as the checks expect, and with class files on, `check-core`
runs on a second build with every class inside the library
(`$(BUILD)/check-builtin`). Upstream main passes all of them unchanged.

## MUI 3.8's window gadgets and stack (2026-11-05)

| commit | change |
|---|---|
| 155c5539, d7c0325e, 89b40e94 Window, Zune prefs | the extra title bar gadgets as MUI 3.8 has them: Popup (window menu: Iconify, Snapshot, Unsnapshot, Settings..., About MUI...), Prefs, Snapshot (click stores position and size in ENV: and ENVARC:, double-click forgets), Iconify; 23 px boxes the height of the title bar, left of zoom and depth, in Intuition 3.1's style; no Snapshot without a window ID, none without a depth gadget; all off by default, switched on the Windows page. Written clean-room from a description of MUI 3.8's behaviour (studied running, not disassembled); the drawings are our own. Library +808 bytes |
| fc7643d2 muimaster | runs on a 4 KB stack: MUI-Demo crashed after its Backfill window (Zune used 9.3 KB of stack, MUI 3.8 3.6 KB). Group's draw no longer keeps 1.1 KB of buffers per nesting level, big rarely used helpers are no longer inlined into the dispatchers (9.3 -> 4.9 KB), and with less than 6000 bytes left an application's input methods and window opening run on an 8 KB spare stack kept until the application is disposed. All demos on a 4 KB stack, no crash, memory as before |

## Modules: non-class code loaded on demand (2026-11-05)

Rarely used parts of the library that are not classes now live in files of
their own too, `LIBS:Zune/Z<name>.mui`, loaded through the class-file loader
the first time a program needs them (`modules.h`, `modules.c`,
`classes/z*.c`). Each module is a private class (`Zmenu.zmod`, ...: names
only Zune asks for, never looked for as external classes) whose
dispatcher, called with no object, returns a table of the module's
functions. The library keeps every function under its old name
(`modules.c`); each looks the class up (`ZUNE_GetBuiltinClass`), calls the
module's function, and gives the class reference back, so a module stays in
memory while it runs and leaves with the library's expunge, as class files
do. The module sources include the original files (`menu.c`,
`dragndrop.c`, ...) with their exported names renamed; `datatypescache.c`,
`requesters.c` and `mui_request.c` are built twice (library half, module
half). `CLASSFILES=` builds the modules into the library, where the same
lookup finds them among the built-in classes (`make check` runs on that
build).

| module | what moved | library code saved | glue in the library | file |
|---|---|---|---|---|
| Zmenu.mui | `menu.c`: Zune's own menus, used for context menus and `MUIM_Menustrip_Popup` | 7,720 | 346 (4%) | 9,596 |
| Zpicture.mui | `datatypescache.c` minus the image containers, the masked blit and `dt_width`/`dt_height`: datatype pictures for brush (`4:`) and bitmap (`5:`) image specs, menu images, custom frames (`frame.config`) | 6,116 | 526 (9%) | 9,568 |
| Zdragdrop.mui | `dragndrop.c`: the drag image of drag and drop | 3,836 | 560 (15%) | 5,536 |
| Zrequest.mui | `requesters.c` (`MUI_AllocAslRequest`, `MUI_AslRequest`, `MUI_FreeAslRequest`) and `MUI_RequestA`'s requester window (`mui_request.c`; `MUI_RequestA` without an application stays: EasyRequest) | 4,688 | 276 (6%) | 6,888 |
| Zgradient.mui | `imspec_gradientdraw.c`: gradients on a true colour screen (the planar start-pen fill stays in the library and needs no module) | 3,072 | 378 (12%) | 5,112 |
| shared | lookup (`zune_module_get`), names, failure flags, 40 bytes of jump table | | ~250 | |

Library file 301,904 -> 276,796 bytes, code (text) 282,900 -> 259,448.
MUI-Demo, cold, OS 3.1 + 4 MB fast (FS-UAE, 68000 build, GCC 16.2,
`measure.sh` twice, `libonly.sh`): library alone 312.2 -> 288.7 KB, first
program 520.7 -> 497.2 KB, each further 222.3 -> 222.3 KB, first window
1.46-1.48 -> 1.46 s. MUI-Demo loads none of the modules.

- **If a module cannot be loaded** (file missing, no memory, a caller that
  is not a process the first time), its feature fails as on low memory: no
  context menu, no drag, `MUI_RequestA` returns 0, `MUI_AllocAslRequest`
  NULL, no picture, gradients as the start-pen fill. A failure is not
  retried while the library is in memory (a missing file would otherwise
  be looked for on every draw), except one from a task that is not a
  process or with `ERROR_NO_FREE_STORE`. Tested with the five files
  deleted: no crash, the rest of every program as before.
- **Checks:** `make check` (`check_resources.py` calls the picture module's
  `zmod_load_custom_frame` and `zmod_put_on_rastport_tiled` directly);
  fullcheck (19 demos + MUI-Demo's 8 sub-windows, no alert; lost bytes
  MUI-Demo 128, AppWindow 112, Layout 24, Virtual -24, rest 0); `real.sh`
  (NList, NListtree, TextEditor, TheBar 1-10, YAM) with the same windows,
  lost bytes and pixel-identical screenshots as lean before; by hand,
  pixel-identical to lean before: MUI-Demo's string context menu with its
  Edit submenu, the About requester (`MUI_RequestA`), Popup's file
  requester, a brush, a bitmap background and a gradient (`tests/lean/pictest.c`), NList
  drag-sort (drag image, drop) and its title context menu, TextEditor
  selection by dragging, TheBar demo1's buttons. Wasabi's mouse moves carry
  no button qualifier, so Area's drag never starts from them; the drags
  were done with `tests/lean/mdrag.c`, which sends the left button and
  the moves with `IEQUALIFIER_LEFTBUTTON`. Gradients were drawn on AGA only
  (start-pen fill, no module): not tested on an RTG screen.
- **Not moved:** `pointer.c` (2.5 KB): String sets a text pointer on every
  string gadget, so the module would load as soon as the mouse crosses one
  in almost any program, and cost a file's overhead on top. Inside the big
  classes (Window's title gadgets and snapshot ~3.5 KB, off by default;
  List's edit and drag parts ~2.4 KB; String's context menu 0.35 KB) there
  is no clean cut: the code works on the classes' private instance data,
  which would have to move into shared headers, for a few KB.
  (2026-11-06: the title gadgets and List's edit and drag parts were
  moved after all, through small interfaces and `classes/list_private.h`:
  "A smaller library" below. The snapshot stays: positions are remembered
  on exit by default.)

## MUI 3.8's sizes (2026-11-05)

| commit | change |
|---|---|
| 1d7331d7 Window | windows larger than the screen are fitted in MUI 3.8's three stages (helvetica 9 and 1 pixel spacing; no inner frame spacing; topaz 8), measured with a column of buttons: same heights as MUI 3.8 for 17 to 22 buttons, NListtree-Demo now opens (it never did on Zune). MUIA_Window_Width/Height read back the whole window as on MUI 3.8 (Zune returned the inner size) |
| 1fa6f196 Configdata | MUI 3.8's defaults, read from its settings program: frames with 1 pixel of top/bottom inner spacing (were 2), groups 6/3 (were 4/4), window spacing top/bottom 3, group titles above, cycle popup background shine, positions remembered on exit, bubble help after 2.0 s / 0.3 s from the settings (Zune ignored them). A column of buttons now gives MUI 3.8's window heights exactly. Redraw stays "without clear" (same pixels, drawn once) |
| b3d303f3 Frames | MUI 3.8's "Frame thickness" (auto/thick/thin; auto, the default, is thick when the screen is at least twice as wide as tall; decided per window at setup through MUIMRI_THINFRAMES). Thick frames have 2-pixel left and right lines that count in the size: types 1 and 2 are 2 pixels wider, 3 and 9 4 pixels, 4 keeps its size and fills its gap ring. Setting `MUICFG_Frame_Thickness` (0x50b, Zune's own id, MUI's is unknown; old files give auto), cycle on the prefs Windows page. With the next two rows: library code +1.6 KB (file 276,900 -> 278,632 bytes), no memory per object |
| 0898009f Frames | type 8 (round thin border) 3 pixels wide as in MUI 3.8 (was 4), with MUI 3.8's corner pixels |
| d994c0d3 Text | the default width is the minimum, as MUI 3.8: Text added the frame and inner spacing a second time. SimpleButton "B" 16, "Abc"/"WWW"/"iii" 32, "_Ok" 24, "Button" 56, "ButtonText" 88 on a thick screen (2 less on a thin one), exactly MUI 3.8's; two buttons in a column 72x54 as MUI 3.8 (were 76x54) |

How it was checked (FS-UAE, OS 3.1 + 4 MB fast, 68000 build, GCC 16.2), from a
black-box description of MUI 3.8 (measured on MUI 3.8, not disassembled):

- `tests/lean/framethick.c` opens a 16-colour screen with a pen of its own
  for every MUI pen and draws a text button in every frame type, raised and
  recessed; `tools/lean/framecmp.py` compares its pixels with MUI 3.8's
  maps. Types 0-4, 8 and 9 are pixel for pixel MUI 3.8's (its 9 is MUI
  3.8's 6), raised and recessed, on 640x256 and on 640x512 interlaced, with
  auto, thick and thin (auto: thick on 640x256, thin on 640x512). Button
  widths as in the table above in all six cases.
- **Frame type numbers 5-10 are MUI 4/5's, not MUI 3.8's**, and stay so.
  MUI 3.8's 5 is Zune's 6 raised, its 6 Zune's 9, its 7 Zune's 10; its 9
  and 10 differ from Zune's 7 and 5 by a few corner pixels and the length
  of two lines. A first try that drew 6 as MUI 3.8 does took the frames off
  every TheBar button: TheBar's default button frame is "602222" (MUI 4/5's
  xen look; MUI 3.8's 6 is in the half pens, which on a 4-colour Workbench
  are the background). MUI 3.8 takes no frame spec in MUIA_Frame, so only
  MUI 4/5 programs (and Zune's own settings files) ever name these numbers.
- `make check` passes unchanged. fullcheck: 19 demos and MUI-Demo's 8
  sub-windows (default button rows) open and close, no alert, memory as
  before (each program writes its positions file once: 152-264 bytes,
  MUI-Demo 608). `real.sh`: NList, NListtree, TextEditor, TheBar 1-10 and
  YAM open and behave as before; screenshots differ only by the wider
  frames and narrower buttons (TheBar's own bars pixel-identical).
- Zune prefs: the cycle reads and writes the setting; "thin" + Use makes the
  next window thin (two buttons 70x54), "auto" again 72x54.
- Not done: the two small preview boxes MUI 3.8 shows beside each choice.

## Crashes found by the real-program suite (2026-11-06)

Four programs that reset or hung on Zune and not on MUI 3.8
([tests/lean/real-programs.md](../../tests/lean/real-programs.md)). Each
cause was found on the machine, not guessed: a trap recorder (the exception
vectors moved to a table of our own, frame, registers and stack kept in
memory that survives the reboot, exec's Alert() recorded too), the saved
context of a looping task sampled, and trace builds printing setup,
cleanup and window opening. MUI 3.8 and MUI 5 were measured by calling them
from test programs (not read from their code).

| commit | fix |
|---|---|
| 31b35e04 muimaster | MUI 3.8's whole jump table (down to LVO -306, lib_NegSize 308); Zune's ended at -240. AmIRC 3.6.2 calls the private -264 at start: the call went into whatever lay below the library base, a guru (8000000B, 80000008 or 80000004 by what was there), which on OS 3.1 reboots. On MUI 3.8 and MUI 5, -264 returns one global object (a Semaphore subclass, MUI 5's Applist.mui) whose private method 0x8042e50f finds an application by an attribute's string (AmIRC: a free ARexx base name); Zune now has both, the other private slots return 0. Zune68 main had the same hole |
| 907955da Dtpic | NewDTObject() and GetDTAttrs() called through the global DataTypesBase (the varargs forms of the inline headers are made at #include time), not the base Dtpic opens: NULL in Dtpic.mui and in the library until something else opens datatypes. HomeBank 3.1 jumped to address -48 at start (guru 8000000B, reset). Now only NewDTObjectA/GetDTAttrsA |
| 6b2c626f Group | a child's failed MUIM_Setup left the group's own Area part set up; Window's dispose then sent the group MUIM_Cleanup, passed on to children never set up. MUIMine 1.2 (its mine field window does not fit, as on MUI 3.8) reset the machine when it quit. The group now undoes its own setup too. Upstream bug, harmless there until the next row's change |
| 1aab8260 Area | MUIM_Cleanup does nothing on an object that is not set up: since mad_Live is made at the first setup, a Cleanup of a never set up object read its handler nodes and selected-state image through NULL, wrote into the exception vectors (vector 21) and freed a pointer read from them (exec alert 0100000F) |
| ec9d8706 Menuitem | a Menuitem with items directly in a Menustrip is a menu, as on MUI 3.8 (where every object of the strip is a menu). Zune (AROS, 2015) made it an item, so Archiver 2.3.24's NewMenu array began with an item and gadtools' LayoutMenusA() never returned: no window, task busy. Archiver's menu strip now dumps identical to MUI 3.8's. A childless Menuitem after a menu stays an item (MUI 3.8: an empty menu; MUI 5 not checked) |

Checked: `make check` passes after each commit; the whole MUI 3.x suite on
Zune with all five gives 32 of 36 lines as before them and the 4 that differ
are AmIRC, HomeBank, MUIMine and Archiver, now as on MUI 3.8 (memory kept by a
second run: -56, -4232, 0, -56 bytes).

Not fixed: IBrowse 3.0a and 2.5.9 "freeze" at a later run because the
emulator process itself dies (FS-UAE 3.2.35 aborts with "malloc(): unaligned
tcache chunk detected" in its filesystem thread: host heap corruption), 4 of
4 times on Zune, 0 of 3 on MUI 3.8 (two runs each). IBrowse's DOS packets to
the drive are the same on both up to the crash (logged with a PutMsg patch);
what in Zune sets it off is not found. IBrowse 2.5.9's "Couldn't open
initial window" is the window fitting: its main window's minimum height is
361-370 pixels in every fitting stage, the screen 256.
| 08ed5791 muimaster | "Behave as: MUI 3.8 / MUI 5" in Zune prefs (System page), MUI 3.8 by default: the library reports 19.35 (MUI 3.8) unless ENV:Zune/Identity says MUI5 (21.227, as Zune68), read when the library loads. Classes choose their code paths by this version: TheBar sized its virtual bars the MUI 5 way (demo9 cut off at 640, as on real MUI 5). Real-program suite with MUI 3.8: no new failure, 14 of 36 programs as on MUI 3.8 (12 before), TheBar demos within 1-2 px of MUI 3.8 (up to 22 before). Programs that require MUI 4/5 need the MUI 5 setting |

## MUI 3.8's behaviour for the suite's differences (2026-11-06, phase 6 part 1)

The differences the real-program suite found
([tests/lean/real-programs.md](../../tests/lean/real-programs.md)), fixed in
order of how many programs they touched. MUI 3.8 was measured black-box only:
test programs that dump every object's minimum, default and maximum size, frame
spacing and font (public MUI_AreaData fields; another program's windows found
through a patch on intuition's NewObjectA), screenshots compared pixel by
pixel, asl.library's calls logged by patching them in the test program's own
task. Nothing of MUI 3.8 was disassembled or read. The test programs are in
`tests/lean/probe/` (`zspy` + `objdump TITLE` dump a running program's windows,
`stage`, `wide`, `tall`, `widef` the fitting stages, `reqtest` MUI_Request,
`ghost` disabled objects, `asltrace` the ASL calls, `tagspy` the tags of new
groups, `pubscr` a tall default public screen to see a window's unfitted sizes).

| commit | change |
|---|---|
| 36fb3297 Area | MUIA_Disabled set bit 31 of a WORD: no object was ever disabled by it (get returned FALSE after set TRUE), nothing was ghosted and disabled buttons could be pressed. Now the WORD's top bit. Ghosting is pixel-identical to MUI 3.8's (buttons, string, cycle, text, list; a disabled group and its children; MUIA_Window_Sleep ghosts nothing on either). MultiRen, TextEditor-Demo's Undo/Redo, AmFTP behind its notice. Upstream bug |
| 50945ad0 Window | fitting a too large window in MUI 3.8's five stages, measured with a row as well as a column of buttons: helvetica 11 (tiny and title 9, big 13); helvetica 9; spacing 2 beside and 1 above; no inner spacing; topaz 8 (fixed font always topaz). Zune had three, which never tried a smaller font with the normal spacing, and spaced 1 beside. Rows of 10-22 and columns of 14-22 buttons: MUI 3.8's sizes, fonts and spacing in every case |
| 8c42267b Window | an application's later windows open in the highest stage any of its windows needed, as on MUI 3.8 (its MUI_Request after a fitted window comes in the small font, also without a reference window). Kept in MUI_GlobalInfo's private first field, no size change |
| 1b1828cc Area | group frame titles: the frame line on the row above the baseline, contents at MAX(font height, baseline - 1 + frame + inner spacing), measured with title fonts of 8 to 13 pixels and in every stage. Topaz 8: 11 (Zune 10). The Textinput demo now needs the small font as on MUI 3.8 (240x256; was 454x256 in topaz) |
| 34667b84 List | at least 40 and by default 100 pixels of content inside the frame (Zune: 40 with the frame, 80): Listviews 66/126 wide as MUI 3.8 |
| 10fb2ac8 Scrollbar | arrow images as high as the font asks (5 in topaz 8, 6 in helvetica 11, 8 in 13), as MUI 3.8 |
| 6e9cb755 Group | a horizontal group's default width counts a weight-0 child's default (MUI 3.8: 112 + 6 + 32), a vertical one keeps the minimum height. AmFTP 561 wide as MUI 3.8 (was 428) |
| 4ad2cb25 Group | a 2-D group fills a partial last row (26 objects in 4 columns: 7 rows), instead of one row of all children: MultiRen's preferences (2168 pixels wide, never opened) open 523x220 as MUI 3.8 |
| 2d7155df Register | titles never widen the group (MUI 3.8 cuts them; Zune's "truncate titles" setting now on by default), the group may always grow, pages 6 pixels from the sides with thick frames (5 thin). Archiver's window 321 wide in the same stage as MUI 3.8 (was 427, and fitted in topaz without a size gadget) |
| 8da6eed7 Slider | MUIA_Group_Horiz FALSE makes a vertical slider (MUI 3.8's autodoc and own example; Archiver's sliders) |
| 8b26c440 Scrollgroup | MUIA_Scrollgroup_FreeHoriz/FreeVert (declared, ignored): an axis that may not move has no scroller. ToDo 313x158 as MUI 3.8 (was 167, a horizontal scroller under its list); one Scrollbar less per such group |
| 9120eecc MUI_RequestA | MUI 3.8's layout: 4 pixels round, 8 between text and buttons, the text a framed Text with 8 inside, buttons sharing the width with 4 pixel gaps and spaces. Five measured requesters have MUI 3.8's object tree and size; WookieChat's "Quit Program?" and Archiver's "Problem!" as MUI 3.8 |
| 62a34d5f List | behaving as MUI 3.8, no MUI 4 horizontal scroller unless the program asks (MUIV_List_HScrollerVisibility_Always); ~1.3 KB less per list. Behaving as MUI 5 unchanged |
| a76f4c5f MUI_AslRequest | behaving as MUI 3.8, asl.library's AllocAslRequest/AslRequest/FreeAslRequest with the program's tags, as MUI 3.8 makes them (logged on both: the same tags, the same pointers, asl's window). Contact Manager's drawer requester is ASL's again. Behaving as MUI 5 unchanged (Zune's panel) |

YAM 2.5's configuration window came after 15 s (MUI 3.8: 12 s; before: not
within 60 s, about 40 s in the suite's run). Each setup of it loads YAM's ~50
pictures, which fail on OS 3.1 ("Error messages"), and the old fitting set
YAM's windows up in more stages; how many setups that cost was not counted, so
the cause is inferred, not traced.

Library file 279,404 -> 279,844 bytes (+440); no memory per object (the list
and scrollgroup changes save one Scrollbar each where they apply).

Checked (FS-UAE, OS 3.1, 68000 build, GCC 16.2): `make check` passes after the
last commit and every commit builds; fullcheck: the 19 MUI 3.8 demos open and
close, no alert, memory as before (MUI-Demo 608 bytes, the others 152-264: the
positions file); the 18 demos and 7 of MUI-Demo's 8 sub-windows now open at MUI
3.8's sizes (before: 14 demos and 1 sub-window), MUI-Demo's Listviews 290x213 against
MUI 3.8's 292x199; the real-program suite against MUI
3.8: **30 of 36 programs as on MUI 3.8 (14 before)**, none that matched before
differs now; the MUI 4/5 group with the MUI 5 identity (`--groups mui5`) runs as
before: the same status, windows and memory for all five programs, `lean` and
`suitefix` run the same day; only the MUI_Request windows changed their layout
(YAM 2.10dev's "Confirmation Request" 388x88 -> 249x103, AmigaGPT's error
564x91, was 580x91: the requester layout is Zune's look for both identities, as
the frames are).

Still different, and why:
- TheBar demo2's control window and demo3 18 pixels wider; AmIRC's server
  window opens 256 high (MUI 3.8 236), AmTelnet 248 at y 4 (MUI 3.8 256 at
  0): window default sizes, not measured further yet.
- IBrowse 2.5.9: "Couldn't open initial window" (its main window does not
  fit even in the last stage on Zune); its later freeze is FS-UAE crashing.
- MultiRen: the suite marks MUI 3.8's run as "still running after quit";
  Zune's quits. Same windows and sizes.
- An empty group: MUI 3.8 gives it a negative height (minus the spacing)
  and caps its parent's maximum width; Zune gives it 0x0.
- A Cycle's internal structure (Zune: a page group of texts; MUI 3.8: one
  text) and a List's (an entry area inside the list group) differ; the
  outer sizes are the same.

## Each program gets the MUI it asked for (2026-11-06, phase 8)

Branch `identity`. Programs and classes choose their code paths by the
version muimaster.library's base reports (TheBar sizes its virtual bar
itself only below MUI 4; NList, TextEditor and BetterString branch on MUI 4
revisions), so one number for the whole machine was wrong for somebody:
19.35 kept MUI 4/5 programs out, 21.227 gave MUI 3 programs MUI 5's
behaviour. Now each program sees the MUI it asked for, with no setting to
change:

- **How exec helps.** OpenLibrary() checks lib_Version against the version
  asked for *before* it calls the library's Open, and returns whatever Open
  returns. So the base in the library list reports MUI 5 (21.227) and lets
  every program in, and Open hands out a base for the program: that base
  itself for MUI 5, or a copy reporting 19.35 (MUI 3.8) or 20.6000 (MUI 4).
  A copy is the jump table and the Library structure (342 bytes), made the
  first time it is needed and shared by every program of that identity; its
  vectors are the same functions, so a call costs nothing more. Close and
  Expunge through a copy work on the shared base.
- **Where the version is.** The RKRM's example library takes it in D0; exec
  40.10 (OS 3.1) and 47.8 (OS 3.2) call Open with the base in D0 and the
  version in D2 (measured: D2 was 0, 5, 19, 20, 21 as asked, through
  OldOpenLibrary too, and for a library ramlib had just loaded). Open takes
  D0 when it is not the base, else D2.
- **Automatic** (the default): asked for 0-19 MUI 3.8, 20 MUI 4, 21 or
  more MUI 5. Zune prefs, System page, "MUI version": **Behave as**
  Automatic / MUI 3.8 / MUI 4 / MUI 5 for all programs, and a list of
  programs with a MUI of their own (the program's file name: the Shell's
  command name or, from Workbench, the task name; no path, no case), which
  wins over the setting for all. Saved as ENV:Zune/BehaveAs (first line
  `Auto`, `MUI3.8`, `MUI4` or `MUI5`, then one `MUI5 YAM` line per
  program). Open runs under Forbid and cannot read it: the library reads it
  when it is loaded, and Zune prefs has the libraries in memory read it
  again when it saves or uses (their reserved vector, LVO -24, with 'ZnID'
  in D0), so the change holds for the next program started.
  `tests/lean/idtest reload` does the same after an edit by hand.
  ENV:Zune/Identity of the earlier "MUI 3.8 / MUI 5" setting is no longer
  read.
- **The program, not the machine.** The program's task is remembered while
  it has the library open (32 records of 12 bytes in the base: task, its
  stack, count, identity): its later opens keep its identity, its
  application object keeps it (MUI_GlobalInfo's private first field, high
  byte), and Zune's own MUI 3.8 / MUI 5 differences (List's horizontal
  scroller, MUI_AslRequest with asl.library's requester) follow the
  application, or the calling task where there is no object.
- **Classes.** External classes (.mcc) open muimaster.library in their init,
  which ramlib runs in its own task; Zune sets the identity of the program
  it is loading the class for around the load, and ramlib's opens get it
  (else the rules with the version the class asks for). A class library
  then serves every program with that identity while it is loaded. When
  nobody uses it any more and a program of another identity asks for it,
  Zune removes it from memory first (RemLibrary) so that it is loaded again
  for the new program: TheBar demo9 alone, Automatic, has MUI 3.8's layout
  (fits on 640 with the small font), and with a `MUI5 demo9` line MUI 5's
  (cut off at 640, topaz), one after the other.

Measured (FS-UAE A1200, OS 3.1, 68000 build, GCC 16.2):

| | lean | identity |
|---|---|---|
| library file | 279,844 | 282,084 (+2,240) |
| library + first program (idtest, in use) | 355,344 | 358,200 (+2,856: code, the records in the base, the MUI 3.8 copy) |
| each further program | 72,352 | 72,352 (+0) |
| the first MUI 4 program | - | +352 (its copy, once) |

`tests/lean/idtest.c` opens the library with a version and prints the base's
version, the list's and the identity Zune gave its application object:
0 and 19 -> 19.35 (identity MUI 3.8), 20 -> 20.6000 (MUI 4), 21 -> 21.227
(MUI 5) on OS 3.1 and 3.2.1; a second open of the same program with another
version keeps the first; three running at once (19, 21, 20) each keep their
own to the end. The settings for all and per program (also a line for a
program not running, names in other case) give what they say; Zune prefs'
list adds, changes and removes lines, saves, and the next program gets the
new setting.

What the suite's MUI 4/5 programs ask for (traced): YAM 2.10dev, IBrowse
3.0a, AmigaGPT 3.4 and MQTTExplorer 19 (IBrowse also 17), DizzyTorrent 20;
classes from ramlib 19 and 11. They are MUI 3.8 programs that use MUI 4/5
features when the version says so: Automatic gives them MUI 3.8 (they run
as they do on MUI 3.8); a line in the list gives one MUI 5.

Checked (FS-UAE, OS 3.1 unless said, 68000 build, GCC 16.2): `make check`
passes (its 68000 harness now models FindTask and opens with version 21);
fullcheck: the 19 MUI 3.8 demos and MUI-Demo's sub-windows exactly as on
`lean` (same windows, sizes and memory, run the same day); the real-program
suite, Automatic: **MUI 3.x group 30 of 36 as on MUI 3.8, all 36 the same
as `lean`'s run** (the same six differences, see above); MUI 4/5 group:
4 of 5 the same as with the MUI 5 setting before, AmigaGPT's window 2
pixels lower (590x253, was 255: it asks for 19 and now gets MUI 3.8).

Found on the way, also on `lean` (commit "Window: a remembered size is
kept within the window's own limits"): TheBar's demos all use application
base THEBAREXAMPLE and window ID MAIN, so demo1 started after demo9 opened
at demo9's remembered 627x220, above its maximum height, and drew nothing.
The remembered size is now clamped to the window's minimum and maximum.

Limits:
- A class loaded once serves all programs with the identity of the one it
  was loaded for while any program uses it (TheBar decides its MUI 4 mode
  at init; NList and TextEditor read their own base's version each time,
  and that base is the first program's). It is loaded again for another
  identity only once nobody uses it.
- Two programs loading classes at the same moment can swap the loading
  identity (no lock: a class whose init loads another class through ramlib
  would deadlock on one).
- A class a program opens itself with OpenLibrary (not through MUI) gets
  the rules with the version the class asks for, not the program's.
- SetFunction() on muimaster.library patches the listed base; programs
  holding a copy call the original functions.
- More than 32 programs with the library open at once: the others get the
  rules but no record (their objects fall back to the setting for all,
  else MUI 3.8).
- The version detection relies on exec 40/47 keeping the version in D2;
  another exec that passes neither D0 nor D2 would make every program
  MUI 3.8 under Automatic (the per-program list still works).

## The demo set pixel by pixel against MUI 3.8 (2026-11-06, phase 2)

`tests/lean/scripts/demopix.sh` shoots the 19 MUI 3.8 demos and MUI-Demo's
eight sub-windows on Zune (`a1200-31` with the library) and on MUI 3.8
(`a1200-31-mui38`), both with 8 MB fast RAM, default settings (no ENV:MUI,
no ENV:Zune), the same 640x256 4-colour Workbench and topaz 8; each shot
waits until two grabs in a row are the same. `demopix-compare.py` crops every
window, matches them by title, counts the differing pixels and writes
`$ZWORK/demopix/report.html` (both windows, a difference picture, the
counts) and `results.tsv`. One run of both sides takes about 3 minutes;
`--only zune` re-shoots one side, `SHOT...` some shots.

```
make -C workbench/libs/muimaster -f GNUmakefile core prefs plugins BUILD=/tmp/b LDFLAGS=-s
tests/lean/scripts/demopix.sh --lib /tmp/b/muimaster.library      # ports 1442 and 1443
```

**Result: 8 of 27 windows pixel-identical on `lean`, 19 now** (25 can be
compared: Layout places its buttons at random, InputHandler's text changes
every second). Every one of the 27 has MUI 3.8's size but MUI-Demo's
Listviews (2 pixels narrower). MUI 3.8 was measured black-box only:
screenshots, test programs reading public fields (`tests/lean/probe/`:
`propvis` the scrollbars of 232 lists, `objdump`/`zspy` object trees,
`tests/native/hdist.c` group distribution), its autodocs and examples.
All changes are for programs that get MUI 3.8 (identity, phase 8); MUI 3.9+
programs keep MUI 3.9's behaviour.

| commit | change (demopix windows it fixed) |
|---|---|
| 3ca0136c Text | a shortcut underline as long as the letter's advance (MUI 3.9: one pixel shorter). Popup |
| (dropped) Images | MUI 3.8's 10-row PopDrawer glyph was measured but not taken: copying artwork from screenshots is outside the clean-room rules; Zune keeps its own drawing. Popup |
| 226976dd List | whole rows only, the spare pixels shared above and below them (MUI 3.9: a cut-off last row); the scrollbar gets entries, visible and first in pixels (rows x row height, delta factor the row height): Intuition's prop gadget rounds those into other knobs than rows, `propvis` measured 232 lists, now all knobs as MUI 3.8's (137 differed). Groups, Notify, DragnDrop, Strings, ... |
| d11963cd Floattext | justifies to the whole entry area (MUI 3.9 leaves 4 pixels). Cycle |
| bd517f42, 49da8e37 Rectangle | with thick frames a VBar is two dark and two light columns and bars are at least 4 pixels wide (`objdump`: MUIO_VBar 1 and 2). Menus |
| 898869bf Text | a line with bold parts is centred as if wider by each part's overhang plus one (sizes unchanged). MUI-Demo's title |
| ae436362 Area | background patterns start at the window's corner, not the object's. Backfill |
| dbd7b283 Dirlist | sorted as MUIA_Dirlist_SortType/SortDirs/SortHighLow ask (drawers first, then by name: it was ExNext order, for every identity); behaving as MUI 3.8 no drawers with FilterDrawers and no accept pattern, sizes grouped with dots whatever the locale (6.468 on a United States locale). EnvBrowser |
| a6248bfb Volumelist | only devices whose handler runs (no CON:, PIPE:...), each kind sorted by name, a disk image for DF0:/DH0:, a chip for RAM:. Listviews |
| 66ef521b, ba21361a List | the title is the first row of the entry area, one empty pixel row below it, no separator (MUI 3.9's title buttons above the frame are not MUI 3.8's); a too long entry shows only its whole characters that end before the area's last column. Listviews (height), Strings |
| 23a0600c Register | spare pixels widen the last tabs, the right corner rounded in the fill pen, titles centred on the tab's own width, the active one a row lower, the page frame's sides doubled with thick frames. Pages |
| 01882b1b Text | a line starting in italics moves right by the italics' overhang left of its start (the flag in a padding byte). Virtual's "Hello User !" |

Measured (FS-UAE, OS 3.1, 4 MB fast, MUI-Demo cold, three runs each,
`lean` / now): first program 501,048 / 501,848 bytes (+800: the library
file is 900 bytes larger), each further 218,392-218,504 / 217,224 (1.2 KB
less: no title strip, whole rows), first window 1.44-1.48 / 1.42 s.
`make check`, fullcheck (MUI-Demo with 8 sub-windows and the 18 others:
no alert, the same "lost" figures as `lean`, which are its ENV: window
records) and the real-program suite pass: MUI 3.x 30 of 36 as on MUI 3.8,
the same six as before, every program as on `identity`'s run but one
AmTelnet reset at its second quit in one of two whole runs (three runs of
it alone after that were clean); MUI 4/5 group all five as before.

Still different (`$ZWORK/demopix/report.html`):

- **Balancing** (1,085 pixels) and **Subtask** (450): how a group shares
  out spare pixels. MUI 3.8 gives them to the first children where a
  child of fixed size or a Balance is in the group (Balancing's rows,
  Subtask's Start button 10/8/9 against Zune's 9/8/10), but to the last ones
  in `hdist`'s rows of free objects (99/99/101), and leaves a child with a
  maximum of 40 at 39 (`tests/lean/probe/hdist-mui38.txt`,
  `vdist-mui38.txt`: 393 + 253 measured rows; Zune's MUI 3.9 algorithm
  matches 375 and every MUI 3.9 row). No rule found that fits all rows: a
  search of about 2,000 variants of the MUI 3.9 algorithm (initial split,
  divisor, rounding, which end gets the rest) got to 18 rows off.
- **Virtual** (432): the window-border scrollers of the first page show
  other knobs (MUI 3.8: horizontal about 64 %, vertical 44 %, which is the
  page's view against its virtual size; Zune 48 % and 50 %). The same
  Scrollgroup alone (`tests/lean/probe/borderprop.c`) gives its two Props
  the same numbers on both (432/282, 240/99), so the difference is in how
  the demo's window updates its border gadgets. Not traced further.
- **Listviews** (6,227): the Volumelist has 2 more pixels of inner spacing
  on the left (`objdump`: add 6 against Dirlist's 4), which makes the window
  292 wide; the assign image differs.
- **Images** (2,334): MUI 3.8 scales the vector images to the space given
  (the "Scale Engine" column), and its HardDisk, Disk, Chip and Drawer
  images differ from Zune's in a few pixels each. Copying the images pixel
  by pixel from screenshots would be copying artwork: left for a decision.
- **Slidorama** (6,921): MUI 3.8's Knob and Levelmeter look different
  (a dial, readable numbers): the same artwork question.

## A smaller library (2026-11-06, phase 3)

Branch `smaller`. More rarely used code into the on-demand modules
(`LIBS:Zune/Z*.mui`, see "Modules" above), one switch made a table. In each
case the library keeps what layout and the common path need (sizes, the
decision whether a feature is on at all) and calls the module only when the
feature is used, so a program that does not use it never loads it.

| commit | what moved | library file | module |
|---|---|---|---|
| 73579d3b Frames | drawing a custom frame (`frame.config`'s tiled pictures, `frame_tile.c`) into Zpicture.mui, which loaded the frame's pictures anyway | -2,288 | Zpicture 9,568 -> 12,044 |
| f7fda3ce Window | MUI 3.8's extra title bar gadgets (Popup, Prefs, Snapshot, Iconify; off by default) and the Popup gadget's window menu (`wintitle.c`); the window keeps the decision and the clicks | -3,124 | Zwintitle 4,764 |
| 7e27ee4a Frames | the rounded frame types 5, 7, 8, A and B (`frame_round.c`), which no default setting uses; their sizes stay in the library's table, only the drawing comes from the module (looked up once and kept: modules leave only at expunge). muigfx.library's frame table, made at library init, now asks for sizes only (`zune_zframe_get_sizes()`): `make check` showed that init would otherwise have loaded the module | -4,336 | Zframes 6,848 |
| 28d173c8, 8ede6a9c, 908a5702 Images | tried and taken back: the vector images 10-23 (MUII_Drawer ... MUII_TapeDown) as a module. The suite's LoadSeg trace showed it loaded in ten of 36 programs: NListtree's default node images are TapePlay, TapeDown and Drawer. With those (and the drawer-based ones) back in the library it still loaded in CManager, RO and ViewCSV (which images was not traced; probably volume images in the file manager and the tape arrows as sort markers), so every vector image is in the library again, as on `lean` | 0 | - |
| 35debed5 Window | MUIM_Window_DragObject and a window's event handling during a drag (`dragwin.c`) into Zdragdrop.mui, which a drag loads anyway for its image | -1,244 | Zdragdrop 5,536 -> 6,928 |
| 6a978479 Menus | MUIM_Menustrip_Popup (`menupopup.c`) into Zmenu.mui, which draws the pop-up menu anyway | -836 | Zmenu 9,596 -> 10,616 |
| 02594a0c List | MUIM_List_Edit/EndEdit (MUI 5's in-place editing) and List's MUIM_DragReport, MUIM_DragDrop, MUIM_CreateDragImage (`listx.c`; List's instance data in `classes/list_private.h`); called only for an editable list, an open editor or a drag (setting MUIA_List_Format no longer goes near it). Also: class files compiled without LTO and their table made with `gcc-nm` under `LTO=1` | -1,828 | Zlist 3,824 |
| b4450875 Configdata | the 58-case switch that stored each string setting became a field offset in the defaults table; start-up stores each string straight through its entry | -964 | - |

Library file **283,196 -> 268,572 bytes** (-14.3 KB, -5.2%; code 265,388
-> 251,548 bytes); the class and module files 221,204 -> 241,528 bytes on
disk (47 files), loaded only when used. MUI 3.8's muimaster.library:
166,412.

MUI-Demo, cold, OS 3.1 + 4 MB fast (FS-UAE, 68000 build, GCC 16.2; `m.sh`,
two `measure.sh` runs and `libonly.sh` each, `lean` and `smaller` in the
same session; emulator figures):

| | library file | library alone | first program | each further | first window |
|---|---|---|---|---|---|
| lean | 283,196 | 295,616 | 501,784 | 217,224-217,288 | 1.46-1.52 s |
| smaller | 268,572 | 281,800 | 487,920-487,968 | 217,224-217,288 | 1.42 s |

The library is in memory once, so the 13.8 KB come off the library alone and
the first program; each further program costs the same as before. The first
window opens as fast. Deepest stack use (`tests/lean/scripts/stackrun.sh`, MUI-Demo
with its eight sub-windows, Layout, Virtual, Pages, Slidorama): 5,388 /
2,264 / 2,676 / 2,236 / 2,300 bytes on both, unchanged.

perfbench (68EC020, `bench.sh`, 15 repetitions, `lean` and `smaller` (at
8ede6a9c) side by side, twice): create+dispose +0.1 / +1.4%, open+close 0.0 / 0.0%, redraw
-0.0 / +0.1%, relayout +0.6 / +0.4%, list insert +1.5 / -0.1%, list active
+3.3 / +2.1%, notify -0.3 / -0.4%, text set -0.1 / -0.3%. The same
library on both instances (`lean` against `lean`) differs as much: open+close
+3.3%, list active +1.0%, list insert +0.7%; `lean`'s "list active" ranged
1,141,552-1,179,850 ticks over four instances, `smaller`'s 1,165,608-1,179,167.
No batch is slower beyond that spread; the moved code is not on these paths.

**Which modules a MUI 3 program loads** (`wasabi snoop` during the runs,
every LoadSeg of a `LIBS:Zune/` file, `tests/lean/scripts/snooplog.sh`):
fullcheck (MUI-Demo with its eight sub-windows and the 18 other MUI 3.8
demos) loads exactly the class files `lean` loads and no module. The whole
real-program suite (36 entries) loaded none of the new modules except the
image module of the first try (above), which is gone; the programs that had
loaded it (CManager, RO, ViewCSV, the NListtree demo, YAM 2.5) were run
again on the final build: no new module. The other module loads are
`lean`'s: Zrequest.mui where a program shows a MUI requester (MUIMine,
Archiver, IBrowse 2.5.9, NewsCoaster, RO) and Zpicture.mui for the
TextEditor demo's pictures.

Checked:

- `make check` after every commit.
- Screenshots: `tests/lean/smaller.c` (the five rounded frames, the fourteen
  images, the pop-up menu strip open, the window menu of the Popup title
  gadget with all four title gadgets on through `tools/lean/mkprefs.py`)
  pixel-identical to `lean` after each step and on the final build.
- fullcheck: MUI-Demo with eight sub-windows and the 18 other demos open and
  close, no alert, the same "lost" figures as `lean` in the same session
  (they are the programs' window position records in ENV:).
- Demo pixel comparison (`demopix.sh`): 18 of 27 windows identical, the same
  as `lean` (Popup differs by its PopDrawer glyph since 639730ba: Zune's own
  drawing); every count as `lean`'s.
- Real-program suite: MUI 3.x group 30 of 36 as on MUI 3.8 (the same six
  differ: TheBar demo2/demo3, IBrowse 2.5.9, AmIRC, AmTelnet, MultiRen) and
  36 of 36 as `lean`'s (`demopix`) run; MUI 4/5 group 5 of 5 as `lean`'s.
- The whole suite ran with the image module still in (28d173c8), demopix
  and perfbench on 8ede6a9c; on the final build (908a5702: every image in
  the library as on `lean`) make check, fullcheck, the stack, the
  `smaller.c` screenshots, the memory figures and the five programs that had
  loaded the image module were run again, all as above.

**LTO** (`LTO=1`, GCC 16.2, measured, not switched on): -14.0 KB more (on
02594a0c: 265,744 -> 251,408 bytes; the screenshots of `tests/lean/smaller.c`
identical), but stack use grows: MUI-Demo's deepest stack 5,388 -> 5,992
bytes, Virtual 2,676 -> 3,312 (functions called once inlined across files
into the dispatchers). With `-fno-inline-functions-called-once` the gain is
11.2 KB, but that build did not load its modules and MUI-Demo did not
start: not looked into further. And `make check` cannot run on an LTO
build: the checks read the library's hunk symbols, which the m68k linker
writes wrong under LTO (the harness ends in a memory error). Class files must be compiled without
LTO (else they pull in libnix's stdio and do not link) and their function
table needs `m68k-amigaos-gcc-nm` (the GNUmakefile does both now).
`-ffunction-sections -fdata-sections` with `--gc-sections` makes the hunk
library 7.5 KB larger: no use.

**What is left toward 166 KB** (per-function sizes with `nm -n` on the
symbol build): the rest is the core classes' own code that every program
runs: List 29 KB, Window 27 KB, Group 21 KB, String 20 KB, Area 16 KB,
Application 15 KB, text engine 10 KB, Configdata 8 KB, vector images 8
KB, frames 9 KB. Most of the gap is in what every program runs, not in
rarely used features.
Still movable, small: String's Textinput-compatible attributes and 64-bit
integers (MUI 4/5), Configdata's setters (prefs programs only, ~0.7 KB),
the private Applist object (LVO -264, AmIRC only, ~0.5 KB), the Aboutmui,
Settings, Settingsgroup and Mccprefs classes as one file (~1.3 KB). Beyond
that it means rewriting the big classes smaller (roadmap "Later").

## Memory per program (2026-11-06, phase 4)

Branch `memory`. Target: first program <= 460 KB, each further <= 210 KB
(MUI-Demo; MUI 3.8 460 / 211-219 KB). Measured first where the memory
goes, then made the instance data of the classes every program uses as
small as MUI 3.8's or smaller, and moved what only an open window needs
into blocks made when it opens. All figures FS-UAE (A1200, OS 3.1 + 4 MB
fast, 68000 build, GCC 16.2), emulator figures, bytes; `m.sh` (two
`measure.sh` runs and `libonly.sh`), `lean` and MUI 3.8 in the same session:

| | library file | library alone | first program | each further | first window |
|---|---|---|---|---|---|
| lean (= smaller) | 268,572 | 281,848 | 487,968-488,016 | 217,224-217,288 | 1.42-1.44 s |
| memory | 269,188 | 282,368 | 479,064 | 207,704-207,768 | 1.42-1.44 s |
| MUI 3.8 | 166,412 | 238,480 | 460,296 | 210,696 / 218,824 (it alternates) | 1.46 s |

Each further program: -9.5 KB, below the target and below MUI 3.8. The
first program: -8.9 KB, the target is not reached; what is left is library
code (below). The library itself grew by 616 bytes of code (library alone
+520 bytes). ("KB" here is 1,000 bytes, as in the targets; the table at the
top of this file is in KiB.)

**Where the memory is** (`tally.sh`: the second MUI-Demo's own blocks,
AllocMem/FreeMem patched; `libtally.sh`: every task's blocks while the
library is opened or the first program runs; `tools/lean/mtreport2.py ...
cats|tasks`):

| second MUI-Demo's own task | lean | memory | MUI 3.8 |
|---|---|---|---|
| total | 144.6 KB / 949 blocks | 135.5 KB / 950 | 138.8 KB / 128 |
| objects (instance data) | 84.9 KB / 334 | 76.2 KB / 334 | in ten 8 KB pool puddles (80 KB with notifications and strings) |
| lists (pools, entries, columns) | 19.3 KB | 19.3 KB | 13 x 2 KB pools |
| smart refresh backing store | 15.2 KB | 15.2 KB | 14.9 KB |
| notifications | 8.4 KB | 8.4 KB | (pool) |
| text engine, strings, Text contents | 8.8 KB | 8.3 KB | (pool) |

- **The library alone is code.** `memtally lib`: ramlib holds 256.6 KB for
  Zune (the hunks, 251.5 KB of code, and the 1,282-byte base), 204.5 KB for
  MUI 3.8 (muimaster, muigfx, muilowlevel) plus 9 KB MUI 3.8 allocates in
  the opener's Open; the other ~25 KB of `libonly.sh`'s figure is HoldLib's
  process, the same on both. Zune's first program on top of the library
  costs *less* than MUI 3.8's (206 against 222 KB: `memtally runall`,
  the program's task 149 KB + 8.7 KB loaded by ramlib, against 136.6 KB
  + 37 KB of class files and muirexx), so the 19 KB still missing for
  460 KB are the 43 KB of extra code ("A smaller library" above).
- **AllocMem rounds to 8 bytes**: an object is 12 (BOOPSI) + 28 (Notify) +
  Area + its class's data, so data sizes count in steps of 8. MUI-Demo
  holds 334 objects: 72 Text, 72 Image, 58 groups, 45 Rectangle, 20 Prop,
  18 lists, 13 scrollbars, 13 listviews, 9 windows (one open).

| commit | change | object size (bytes) |
|---|---|---|
| 072a96c4 Area, Group | Area 114 -> 108 (MUI 3.8's size): MUIA_FixWidth/FixHeight are read from mad_FixWidth/mad_FixHeight (offsets 64/68, the same values), MUIA_MaxWidth/MaxHeight go into the rare block (16 -> 20 bytes, the same 24-byte AllocVec), the event node's priority uses the unused mad_FrameOBSOLETE byte. Group 96 -> 68: counts, spacings and same-size values WORDs, no pointer to its own child list | every object -8; a group 256 -> 216 |
| ca772188 Window | the render info's clip region stack, buffer rastport and custom frames (244 bytes, `mri_Tail`) made at the window's first setup and kept until dispose; Window data 730 -> 490 | a window 770 -> 536 (530 in the tally) |
| b732b9e9 Image, Text | flags, states and modes as bytes: Image 36 -> 28, Text 50 -> 38 | image 192 -> 176, Text 208 -> 192 |
| b99e43d4 Text | `zune_text_compact()`: a Text's parse, kept from setup to cleanup, is copied into a block of the size it used (the 192-byte arena's rest given back; links and inline strings moved, chunks from outside the arena relinked); `tests/check_ztext_compact.py` | -72..112 per shown title with a preparse or shortcut |
| e7dfd36c List | the BOOLs, enums and small modes as bytes at the end: List 420 -> 392 (MUI 3.8: 390) | a list 640 -> 608 |
| d6f43f8e | stack use as before (below) | |

The objects the checks fake at fixed offsets (Area's DisableCount, Group's
update/virt/child list, window data, render info) follow the new layouts;
the offsets were taken with `offsetof` from the real sources.

**Stack**: the smaller data first cost stack: GCC kept one more register
in Group's dispatcher, AskMinMax and FindAreaObject (+4 bytes per nesting
level), Image's AskMinMax, Text's and Window's dispose, List's OM_SET
(`-fstack-usage` on `lean` and this branch, compared per function).
d6f43f8e keeps Group's flags a ULONG (the two forwarding switches are bits:
still 68 bytes), takes the child list through a pointer the compiler cannot
see through, puts Image's and Text's byte fields first, keeps List's update
mode an int: every function's frame is now that of `lean` or smaller.
`stackrun.sh`: MUI-Demo with its eight sub-windows 5,388 -> 5,384 bytes,
Layout 2,264, Pages 2,236, Slidorama 2,300 as before; Virtual 2,672 four
times in a row (`lean`: 2,676, 2,732, 2,408, 2,740 and 2,676 in five runs:
Virtual's figure moves by about 60 bytes between runs of the same library,
a task switch at the deepest point puts the saved registers on the stack).

**Speed** (perfbench, 68EC020, `bench.sh`, 15 repetitions, `lean` and
`memory` on two instances, then swapped): create+dispose +0.6 / -1.1%,
open+close +4.9 / -0.0%, redraw -0.2 / -0.1%, relayout -0.5 / -0.4%, list
insert +0.2 / +0.8%, list active +0.7 / +3.2%, notify 0.0 / 0.0%, text set
-0.0 / -0.1%. The same library on two instances differs as much
(`memory` open+close 269,550 and 282,992 ticks; `lean` list active 823,763
and 801,332): no batch is slower beyond that spread.

Checked:

- `make check` after every commit (36 checks; the new
  `check_ztext_compact.py`).
- fullcheck: MUI-Demo with eight sub-windows and the 18 other demos open and
  close, no alert; "lost" 176-264 bytes per demo, 608 for MUI-Demo, as
  `lean` in the same session (the programs' window position files).
- Demo pixel comparison (`demopix.sh --only zune` against `smaller`'s MUI
  3.8 shots): 18 of 27 identical, every count as `smaller`'s except Layout
  (3,221 -> 3,168 differing pixels: the demo places its buttons at random).
- Real-program suite (`suite.sh`): MUI 3.x group 30 of 36 as on MUI 3.8
  (the same six differ), 36 of 36 as `smaller`'s run; MUI 4/5 group 5 of 5
  as `smaller`'s. Memory in use per real program (the suite's new column,
  [real-programs.md](../../tests/lean/real-programs.md)): 34 MUI 3.x programs
  212,584 bytes less together (0.3-26.7 KB each: RO -26.7, MultiRen -25.8,
  WookieChat -24.3, AmigaAMP-Prefs -20.1, NewsCoaster -19.1 KB), YAM 2.10
  -92.6 KB, AmigaGPT -17.4, DizzyTorrent -7.2. Most still hold 10-110 KB
  more than on MUI 3.8 (RO 410 against 299 KB): not traced yet.

**Left open**: the first program (19 KB of library code, phase 3/"Later");
the list pools (13 x 1 KB in a further MUI-Demo, MUI 3.8 13 x 2 KB), the
notifications (8.4 KB, 32 bytes each) and the smart refresh backing store
(as MUI 3.8) were not touched; Window's pens, title gadgets and snapshot
state (~60 bytes) could join `mri_Tail`; `Register`'s titles could use
`zune_text_compact()` too (class file, not measured).

## Real programs' memory against MUI 3.8 (2026-11-06, phase 4 follow-up)

Branch `realmem`. The suite's "memory in use" column (the second run,
windows open) showed Zune 10-110 KB above MUI 3.8 in most real MUI 3
programs (RO 410 against 299 KB, AmFTP 406 against 308, AmigaAMP-Prefs 326
against 213) while MUI-Demo's objects were below MUI 3.8's. Traced
black-box with memtally on both sides: every task's AllocMem/FreeMem with
its callers, LoadSeg'd code told apart from data; MUI 3.8 only from outside
(which library asked, which task, block sizes, what stays after a quit).
Emulator figures (FS-UAE, A1200, OS 3.1, 8 MB fast, 68000 build, GCC 16.2),
bytes.

**Most of the gap was the measurement.** MUI 3.8 keeps its object pools'
8 KB puddles when a program quits, and the suite's second run fills them
again without asking exec for much. `memtally lib muimaster.library`
started before the first run and dumped after the program quit
(`suite.sh --tally`, `TALLY_RUN=keep`): MUI 3.8 still holds 112 KB of
puddles for AmFTP (in the program's task and in a subtask's), 80 KB for RO,
56 KB for AmigaAMP-Prefs, until a flush; Zune holds none. Everything that
stays after the quit apart from code: MUI 3.8 154 / 118 / 93 KB, Zune 33 /
28 / 28 KB (fonts on both). So the second-run column compares all that Zune
needs with what MUI 3.8 adds to memory it kept from the first run.

The fair comparison is the first run from a freshly booted machine. The
suite now records it too (results.tsv's seventh column, printed by
`suite-compare.py`), and the tally splits it into code (all that ramlib
loaded and every LoadSeg'd hunk: libraries, class files, the program) and
data (all the rest), `tools/lean/mtlib.py`, `mtsizes.py`; every task:

| first run, windows open | lean data | realmem data | MUI 3.8 data | lean code | realmem code | MUI 3.8 code |
|---|---:|---:|---:|---:|---:|---:|
| AmFTP 1.91 | 297,334 | 272,346 | 326,309 | 520,094 | 520,646 | 474,035 |
| RO 1.27 | 271,800 | 238,060 | 230,689 | 450,178 | 450,730 | 395,229 |
| AmigaAMP-Prefs 1.25a | 281,989 | 246,189 | 224,598 | 397,978 | 398,530 | 338,371 |

The code is larger on Zune: its library is 269 KB against MUI 3.8's 166
KB, and Zune's class files are LoadSeg'd in the program's task (counted
here as code: RO 22 KB of them), MUI 3.8's by ramlib.

**What Zune really spent more**, per caller (memtally `runall`, Zune's
function names from a build with symbols), and what was done:

| commit | what | before |
|---|---|---|
| b89663cb Area | an object's live block (event, IDCMP, control-char and timer nodes, 120 bytes) was made at every object's first setup; labels, images, groups and spacers never get an event. Now only for objects with an input mode, a context menu, a shortcut or in the cycle chain, or on MUI_RequestIDCMP / MUIA_Timer; a shortcut, cycle chain or context menu set while shown makes it then. MUIA_Disabled on a shown object without one skips the simulated button release (the first build wrote through NULL there: YAM 2.5's configuration window reset the machine; `tests/check_area_live.py`) | RO 230 blocks, 27.6 KB; AmigaAMP-Prefs 34.8 KB; AmFTP 23.9 KB |
| 8fee6ff2 Image specs | MUII_BACKGROUND, SHADOW, SHINE and FILL (the settings' "0:128" and friends, the background most objects get) allocated a 50-byte spec per object at every setup. Four shared constants now, as the pattern specs already were; a MUI pen is read from the render info it is drawn with (`zune_penspec_pen`), so one spec serves every window and screen | RO 360 blocks, 19.4 KB; AmFTP 6.5 KB; AmigaAMP-Prefs 5.9 KB |
| 5106711a Area | the MUI_RequestIDCMP node (old-style classes) and a pressed button's repeat timer moved out of the live block into one made at first use: 80 bytes per button, string or cycle gadget | RO 177 x 120 bytes |
| 898e030d | stack as on `lean` (below) | |

Library file 269,188 -> 269,572 bytes (+384 bytes of code). MUI-Demo
(`m.sh`, OS 3.1 + 4 MB fast): first program 479,064 -> 476,368, each
further 207,704-207,768 -> 204,456-204,504, library alone 282,392 ->
282,920, first window 1.42-1.44 s as before.

Real-program suite, memory in use (`suite-compare.py`, `lean` and MUI 3.8
the same session; [real-programs.md](../../tests/lean/real-programs.md) has
every program): 32 MUI 3.x programs 284,744 bytes less together in the
second run (RO -33.8 KB, AmigaAMP-Prefs -35.8, AmFTP -24.9, Archiver -18.7,
WookieChat -16.7, YAM 2.5 -15.0), the first run from boot 274,672 bytes
less; MUI 4/5 group: YAM 2.10 -222.8 KB, DizzyTorrent -11.7, AmigaGPT
-11.1. InstallerNG, AmiTradeCenter and Annotate hold the same as before
(as on every branch; not looked into).

**Stack**: `-fstack-usage` of every changed file against `lean`, per
function: the first build had `setup_control_char` 4 -> 20 bytes (it made
the live block itself; OM_SET makes it now) and `zune_imspec_free` 8 -> 12
(two ranges for the shared specs; one array now), and a guard inside
`handle_release` cost 4 bytes (it is in OM_SET's call now): every
function's frame is `lean`'s. `stackrun.sh` twice: MUI-Demo with its eight
sub-windows 5,384, Layout 2,264, Virtual 2,672, Pages 2,236, Slidorama
2,300 bytes, as `lean` (whose Virtual gave 2,672 and 2,736: its known
noise).

**Speed** (perfbench, 68EC020, `bench.sh`, 15 repetitions, this branch and
`lean` on two instances at once, then swapped): create+dispose -1.1 /
-2.1%, open+close -3.5 / -3.5%, redraw 0.0 / -0.0%, relayout +0.4 / +0.2%,
list insert +1.2 / -0.3%, list active +1.2 / -0.4%, notify +0.2 / +0.1%,
text set -0.0 / -0.1%. Opening a window is faster (fewer allocations); no
batch is slower beyond the known spread.

Checked:

- `make check` after every commit; the new `check_area_live.py` fails
  on the first build's bug and passes now.
- fullcheck: MUI-Demo with eight sub-windows and the 18 other demos open and
  close, no alert, the same "lost" figures as `lean` in the same session;
  all 26 screenshots pixel-identical to `lean`'s.
- Demo pixel comparison (`demopix.sh --only zune` against `memory`'s MUI 3.8
  shots): 18 of 27 identical, every count as before except Layout (its
  random buttons).
- Real-program suite: MUI 3.x group 35 of 36 as `lean`'s run of the same
  session, 30 of 36 windows as on MUI 3.8 (the same six differ); the one
  other difference is ViewCSV's second quit, which reset the machine on
  `lean` and on MUI 3.8 and not here (FS-UAE, as AmTelnet's). MUI 4/5
  group 5 of 5 as `lean`'s. YAM 2.5 was run by hand too (configuration
  window open for a minute).

**Left open**: each shown Text keeps its parse (~110 bytes per label:
AmigaAMP-Prefs 131 of them, 15 KB; RO's 104 empty texts 56 bytes each):
dropping it means parsing at every draw (slower) or a parse buffer on the
stack (deeper), so it stays. Notifications (24 bytes + 4 per parameter),
Text contents copies and object data are about MUI 3.8's. What is left
against MUI 3.8 in data: RO +7 KB, AmigaAMP-Prefs +22 KB (AmFTP -54 KB).
The code is the larger difference now (library and class files).

## The installer, image classes and the External list (2026-11-06)

Branch `installer`. Our partner: "Make a good installer that handles
things".

| commit | change |
|---|---|
| 7e6c547a Version | `$VER` of the libraries and class files: "muimaster.library 21.227 (DD.MM.YYYY) Zune68k lean", the date of the build (`$(BUILD)/build-date.h`, written only when it changes; `ZUNE68_DATE=DD.MM.YYYY` for a fixed one). Was "Zune68 Beta 2" and 02.11.2026 by hand. lib_Version and the identity logic unchanged; "Zune68" stays in the id string for what looks for it. The archive is `Zune68k-lean-YYYY.MM.DD-amigaos3-m68k.lha` |
| fdd845c1 Installer | `dist/Install` rewritten, `ZuneSwitch` (`workbench/tools/zuneswitch`), SYS:Zune68k with Use real MUI / Use Zune / Uninstall, a readme for the lean edition, `tests/check_installer.py` in `make check` |
| d0e433d8 Image specs | "3:<name>.image" (external BOOPSI image classes) drawn |
| d99e67f7 Imageadjust | the External page's previews made only for the rows on screen |
| ac600950 Zune prefs | a real MUI's own classes (MUI:Libs/mui) not opened |
| f4bf2d84 check_resources | the "3:" spec's class library answered "not found" in the host harness |
| 6be56048 ZuneSwitch | the Zune68k drawer also removed after an uninstall from a Shell |

### What the installer does

- **Looks first, changes nothing of MUI.** It reports a MUI (MUI: or
  SYS:MUI, its muimaster.library version: 19 MUI 3, 20 MUI 4, 21 MUI 5),
  MUI's block in S:User-Startup (`Search ";BEGIN MUI"`), muimaster.library
  in every LIBS: directory (Zune or not, `ZuneSwitch ISZUNE` looks for
  "Zune68" in the file; the directories from `ZuneSwitch LIBSDIR n`,
  Installer cannot walk a multi-assign), an earlier Zune, ENVARC:Zune and
  ENVARC:MUI. Zune goes into the first LIBS: directory (`expandpath
  "LIBS:"`), which ramlib searches before MUI:Libs; nothing is written to
  the startup files (Zune needs no assign).
- **A record of everything.** SYS:Zune68k/Data/Manifest: `NEW path`,
  `REPLACED path` + `BACKUP name` (the old file in Data/Backup), `DIR
  path`, paths as SYS:... when on the boot volume. Installer 43's strings
  end at 10,000 characters (measured: `cat` fails above), so the lines
  are appended in parts (`textfile` with `include` of the file so far).
- **MCCs.** A bundled class is installed into <first LIBS:>/MUI unless the
  same or a newer one is in a LIBS:MUI drawer (the first, or another LIBS:
  directory, up to three); an older one there goes to the backup. MUI's
  own drawer (MUI:Libs/mui) does not count: its classes are that MUI's
  (MUI 5's Aboutbox, Busy, Calltips, Clock, Lamp, Listtree, Rawimage,
  Textinput are all newer than Zune's and written for MUI 5's private
  interface); Zune uses its own and "Use real MUI" gives MUI its own back.
  The last page lists what happened to each class.
- **Update and remove.** Install again: "Install this version over it"
  (the earlier installation is removed first with `ZuneSwitch UNINSTALL
  QUIET`, so the backups come back and the new installation starts from
  the user's own files; settings kept) or "Remove Zune68k" (asks whether
  to keep ENVARC:Zune).
- **SYS:Zune68k**: Use real MUI, Use Zune (only when a real MUI was found),
  Uninstall, ReadMe; project icons whose default tool is
  SYS:Zune68k/Data/ZuneSwitch with `ACTION=MUI|ZUNE|UNINSTALL`. From a
  Shell: `ZuneSwitch MUI|ZUNE|UNINSTALL [SETTINGS] [QUIET] [HOME=dir]`,
  `STATUS`. Use real MUI moves every recorded file in the LIBS: directory
  (both libraries, LIBS:Zune's files, the classes) to Data/Parked and the
  user's replaced files back, after checking that a real MUI will then be
  found; a failed move undoes the ones before it. Uninstall deletes Zune's
  files, puts back the backups, removes the drawers it made when empty;
  from Workbench the drawer it runs from is deleted by a script started
  after it (`T:Zune68k-remove`, tries for two minutes: a Workbench window
  of the drawer locks it).
- **Installer versions.** 43 or newer (OS 3.1: 43.3, the one MUI 3.8's
  archive carries; OS 3.2.1: 47.19). The Installer on the OS 3.1 Install
  disk reports @installer-version 0: the script stops with a message
  naming Installer 43.3. Novice installs everything without questions,
  Intermediate/Expert ask about the translations, pretend mode changes
  nothing (checked: the drive identical to before).

### Tested (FS-UAE, the three test machines, every step a reboot between)

Screenshots in `/tmp/installer/shots/` (not kept in git).

| machine | install | program gets | Use real MUI | Use Zune | update | remove | after removal |
|---|---|---|---|---|---|---|---|
| a1200-31 (3.1, no MUI; Installer 43.3 put in C:) | Intermediate, 250 files | Zune (MUI-Demo) | not offered | - | - | Uninstall icon, "Remove all": nothing of Zune left (drive compared with the clean machine) | - |
| a1200-31-mui38 (MUI 3.8) | Intermediate, 254 files; Busy and Listtree: MUI 3.8's stay for MUI 3.8 | Zune | icon: MUI 3.8 19.35 after reboot | Shell: Zune after reboot | Intermediate, settings kept | Install again, "Remove Zune68k", settings removed | drive identical to the clean machine; MUI-Demo on MUI 3.8 |
| a1200-32-mui5 (3.2.1, MUI 5, Installer 47.19) | Expert pretend (nothing changed), Novice 253 files; a user Busy.mcc 16.36 replaced (backup), a user Listtree.mcc 21.40 kept | Zune | Shell: MUI 5 after reboot, the user's Busy 16.36 back | Shell: Zune | Expert, translations skipped | Uninstall icon, both "keep settings" and "Remove all" | user's Busy/Listtree byte-identical to before, MUI-Demo on MUI 5 |

Found on the way:
- **Zune prefs reset the MUI 5 machine** 3 s after its start: it opens
  every .mcc/.mcp of every LIBS: directory, MUI 5's own Listtree.mcp,
  LayGroup.mcp, Hyperlink.mcp... among them (lean before this branch too).
  Fixed in Zune prefs (ac600950). It still needs 84 s to open its window on
  the emulated 68020: 60 s without a DOS call after the settings are read
  (`wasabi snoop`), presumably the window fitting stages of its large
  window on a 640x256 screen; not looked into further.
- The "user's newer class is kept" rule also keeps a newer copy of a real
  MUI's own class that a user put in SYS:Libs/MUI (the test's MUI 5
  Listtree.mcc 21.40): Zune then loads it. Not changed: the rule is the
  user's choice; the installer says so on its last page.
- Two packs with an image class of the same file name: exec finds an
  already loaded library by its name, so the first one loaded serves both.

Regression checks on the final build (FS-UAE, 2026-11-06/07): `make check`
passes (with `check_installer.py`); fullcheck: 19 demos + MUI-Demo's 8
sub-windows open and close, no alert, lost bytes as before (MUI-Demo 608,
the others 176-264: the positions files); demopix 18 of 27 windows
pixel-identical (as before); suite: MUI 3 group 29 of 36 as on MUI 3.8 -
the six known differences plus SimpleMail "nowindow", which the lean
baseline run (suitefix `after`) also had (SimpleMail takes wasabid down);
MUI 4/5 group: all five run, 4 of 5 the same as the lean baseline, AmigaGPT
2 pixels lower (as noted for `identity`).

### External BOOPSI image classes ("3:<name>.image")

`imspec_boopsi.c`, in the picture module: OpenLibrary of the file by path
(the image drawers LIBS:Zune/Images/ and MUI:Images/, or the name as it is
with a volume; Lock first, pr_WindowPtr -1), NewObject of the public class
(file name, then without ".image", then a ClassLibrary's cl_Class),
DrawImageState at the object's size (IA_Width/IA_Height set when the area
differs), IDS_SELECTED for a selected image, DisposeObject + CloseLibrary at
cleanup. The sizes: an image class written for MUI answers method
0x80427157 (longs at 12..32: minimum, maximum, default width/height; at 36
the MUI_RenderInfo it keeps for MUI's pens), seen in the dispatcher of the
kmel images that ship with MUI 5 (third-party code, not MUI's); MUI 5 shows
a fixed image at its minimum. Other classes get their object's size (an
imageclass object without a size is 80x40, no IM_DOMAINFRAME in the kmel
classes, `tests/lean/probe/imgclass.c`).

Measured (FS-UAE, OS 3.2.1, `tests/lean/boopsiimg.c`, black box against
MUI 5): the 19 kmel images and Misc/mui-stdcycle.image have the same sizes
as on MUI 5 (4x4 arrows, 8x8 for the "2" ones, 12x8 checkmark, 16x8 cycle,
3x3/7x7 knobs, 6x8 popfile/popup, 15x9 stdcycle), a 40x24 stretched image
too; the pictures look the same. Library +416 bytes (the setup, cleanup,
size and draw cases and two module calls), Zpicture.mui +1,264 bytes.

### The External page

Every listed file got its preview when it was listed: an Image object whose
picture datatypes loaded at the list's setup, about 0.6 s each on the
emulated 14 MHz 68020. Now files are listed by name and the previews of the
rows on screen are made afterwards (the list notifies MUIA_List_Visible and
MUIA_List_First; opening a drawer asks too), one per pushed method so that
rows that grow make fewer of them visible and input is handled in between;
the header check that keeps logos out moved with them. Closing a drawer
frees its previews as before.

| FS-UAE A1200 3.2.1, MUI 5's MUI:Images (emulator) | before | after |
|---|---|---|
| External page shown (MUI:Images: 10 drawers, 13 pictures) | 8.2 s | 0.6-1.2 s |
| default_OS3 opened (39 pictures) | 11.2 s | 4.2 s (the 4-5 on screen) |
| kmel opened (19 image classes) | - | 0.6 s |

Imageadjust.mui +492 bytes.

## Zune prefs opens in 6 s instead of 84 (2026-11-07)

Branch `prefsfast`. SYS:Prefs/Zune took 84 s to open its window in
FS-UAE (A1200 68EC020, OS 3.1, 8 MB fast RAM, 640x256 Workbench, 68000
build), about 60 s of it CPU with no disk access. Measured with time
stamps in the program (`-DPREFS_TIMING` builds print them) and a small
profiler (`tests/lean/pcsample.c`: every tick it keeps the saved PC and
48 stack longs of the named task while that task is ready; it finds
the hunks of the program, muimaster/zunemaster, their class files and of
class libraries; `tests/lean/scripts/pcsample.py` maps it to functions
through the unstripped files, `CHAINS=label` prints callers).

Where the time went and what was done (emulator times, cold boot):

| | before | after |
|---|---|---|
| NBitmap dithering the five MCP icons (256-colour nearest search, three software multiplies per colour per pixel, 256 ObtainBestPen per setup) | 55 s | 0.2 s |
| Pixmap bzip2 of the twelve page icons (small mode: a search per output byte) | 2.1 s | 0.8 s |
| making all 17 pages before the window | 2.4 s | 0.2 s (the shown page only) |
| opening every .mcc in LIBS:MUI to ask for a settings class | 1.9 s | 0.9 s (.mcp files only) |
| five window setups (the window does not fit 640x256 at stage 0, see below), list images dithered again each time | 5 x 1.3 s | 0.6 s + 4 x 0.3 s |
| **window open, from the command** | **84 s** | **5.7 s** |

- **NBitmap.mcc** (`DitherImage.c`, `NBitmap.c`): the default colour map
  is a 3-3-2 cube, so the nearest colour is the nearest level per channel
  (checked equal to the full search, ties included, for every colour on
  the PC); other maps search with 16-bit multiplies, and a pixel the same
  colour as the one before is not searched again. Pens are obtained only
  for the colours the images use (all 256 before, on every setup).
- **Pixmap** (`classes/pixmap.c`, the Rawimage/Pixmap.mui file): bzip2 fast
  mode for images up to 64 KB (a few KB of tables for an icon); a small
  dithered image (<= 4096 pixels) is kept over a cleanup with its pens
  given back, and the next setup uses it if the same colours get the same
  pens again (the pixels are pen numbers: the picture is exactly what
  dithering again gives; other pens: dithered again). No division per
  pixel for a solid image or a repeated colour. `tests/check_pixmap_render.py`
  checks both the reuse and the dither-again path.
- **Zune prefs** (`zune.c`): pages are made when first shown, with the
  settings last given to all pages; Save, Use, Test, Save As and Open make
  the missing pages first (the first Test or Save in a run takes up to
  2 s more for that). Saved settings are the same as before (compared
  byte by byte from the same start: equal except one item, below).
  `find_mcps` opens only `#?.mcp` in LIBS:MUI (MUI's `.mcc` files give no
  settings class; the AROS drawers Zune/ and Classes/Zune/ still take both).

Found then, fixed on branch `rtgfix` (next section): the window did not
fit 640x256 at its normal fonts (670 x 257); one 6-byte item of
global.prefs held different bytes on every Save; Pixmap.mui carried
bzip2's compressor.

## RTG: MUI_AslRequest, Zune prefs on 640x256 (2026-11-07)

Branch `rtgfix`.

**The asl requester that returned at once on the A1200** (roadmap "Bugs
found from outside" 1). Reproduced in FS-UAE on an RTG screen: A1200 OS
3.2.1 (the `a1200-32-mui5` machine, its MUI 5 classes moved aside) with a
68030, `graphics_card = uaegfx-z3`, Picasso96 3.6.3 (iComp, from the
user's Picasso96.adf; FS-UAE has its own uaegfx.card, the monitor needs
the tool type `BOARDTYPE=uaegfx`) and a 1280x1024 24-bit Workbench.
`asltest 19` and `asltest 21` returned FALSE at once there, as on the
A1200; `asltest 19 raw` (asl.library called directly) too. The test
passed `_window(win)` as `ASLFR_Window`, as PFS3Doctor 0.1b1 did. With
`MUIA_Window_Window` all of them opened the requester: the window pointer
was the fault.

`_window()`, `_screen()`, `_rp()`, ... are the SDK's macros for area
objects: they read the long after the notify data as a `MUI_RenderInfo`
pointer. On a Window object Zune had its own render info there, so its
first field (the window object) was read as the render info and
`_window(win)` gave a pointer into the notify data (`mnd_NotifyList`'s
area), which asl.library took for a window: FALSE on the RTG screen, a
jump into garbage (the A1200's illegal-instruction reset) when called
directly. On planar 640x256 machines the garbage happened to pass.
MUI 3.8, measured black-box (`winprobe`: the object's longs, FS-UAE
a1200-31-mui38): the long points to a block whose public fields are all
0, so `_window(win)` and `_screen(win)` are NULL, open or closed, and the
requester opens on the default public screen. Zune's Window now starts
with a pointer to such a block (`window_area_renderinfo`, 32 bytes of
zeros; 4 bytes more per Window object). Checked: all four `asltest`
variants with `macro` open the requester on the RTG screen.

**Zune prefs fits 640x256 at the default fonts.** Every page's minimum
size, printed by a `-DPREFS_SIZES` build (stage 0, RTG 1280x1024; the
page list and the buttons add 178 x 40, the window 16 x 21 more, so a
page may be 446 x 195 on 640x256):

| page | before | after |
|---|---|---|
| System | 472 x 217 | 407 x 162 |
| Windows, Groups, Listviews, Navigation | 470-486 wide | the same |
| TextEditor, NListviews, NListtree (MCPs) | 502 x 230, 536 x 272, 442 x 221 | the same |
| the other 8 | fit | fit |

The System page's groups are two columns of their own (a 2-column grid
gave each row the height of its larger group) and the Public screen
group's rows no longer share one label column ("Pop to front:" widened
the name's label column). On the OS 3.1 640x256 Workbench the window now
opens at once in the normal fonts: one list setup instead of five, window
open 4.7 -> 3.3 s (FS-UAE, `PREFS_TIMING`, same instance and boot state).
The seven pages that are still larger than 640x256 at stage 0 were cut
off at the screen's edge when shown (seen on the Listviews page): Zune
prefs now opens its window again when a page does not fit, after the
input event, and the window's fitting takes it from the application's
stage down as at the first opening (Listviews then shows in helvetica;
the stage stays for the rest of the run).

**global.prefs changed on every Save**: TextEditor.mcp's `ExportKeys`
set only the key list's end marker's code; its qualifier and action (6
bytes, offsets 577-582 of a default file) came from `AllocVec`. Two Saves
now give the same file (before: 4 of the 6 bytes differed).

**Pixmap.mui without bzip2's compressor**: `bzlib.c`'s compressor behind
`BZ_NO_COMPRESS`, `blocksort.c` and `compress.c` not linked. Code hunk
37,976 -> 22,856 bytes, file 44,120 -> 28,708 (68000 build with symbols).

Checks: `make check` passes (four window checks' instance offsets moved
by 4); fullcheck (19 demos, 8 MUI-Demo sub-windows) all open and close,
no alert, the same memory figures as `lean`'s build in the same session;
real-program suite, MUI 3 programs with file requesters or settings
windows (cmanager, ro, yam25, amftp, multiren, archiver) as before.

## Every settings page fits 640x256; a window that grows past the screen (2026-11-07)

Branch `prefsfit`.

**Every page of Zune prefs fits a 640x256 screen at the default fonts.**
Measured with a `-DPREFS_SIZES` build (it now prints every object four
levels deep, and `ENV:PrefsPage=n` leaves page n shown) on FS-UAE
`a1200-31`'s 640x256 Workbench, topaz 8, thick frames (the screen is
2:1): a page may be 440 x 195 there (446 x 195 with thin frames, as on
the 640x1024 screen of `tests/lean/probe/pubscr.c`, where the first
numbers were taken). Page minimum sizes:

| page | before (thin frames) | after (640x256, thick) | what changed |
|---|---|---|---|
| Windows | 470 x 165 | 432 x 165 | "Frames:" for "Frame thickness:" |
| Groups | 478 x 180 | 414 x 163 | columns of their own widths; "Truncate titles:" beside its checkmark |
| Listviews | 486 x 133 | 422 x 129 | columns of their own widths, Design beside Control |
| Navigation | 467 x 154 | 434 x 154 | "Active:" for "Color of active object:"; the drag frame in the rows above "Look:" |
| TextEditor.mcp | 502 x 230 | 415 x 171 | the Settings tab split: Control, Design (two columns), Separator; a new tab "Cursor" (its catalog string) with Fonts and Cursor |
| NListviews.mcp | 536 x 272 | 428 x 192, still too tall (below) | Options split into Options, Drag&Drop and Miscellaneous (their catalog strings); the colour options on Miscellaneous; Layout beside the fonts; the two scrolling checkmarks in one row |
| NListtree.mcp | 442 x 221 | 394 x 172 | images and pens in two rows with the labels beside; the example's buttons one above the other |
| TheBar.mcp | 8 x 8 | 314 x 8 | Scrollgroup fix below |
| the other 9 | fit | fit (System 421 x 162) | |

Every setting is still there, with the same objects and the same
catalog strings; only three labels are new English text (the catalog's
were too long; translations of the other strings may still be wider).
On the 640x256 Workbench the window now opens and stays in topaz 8 on
every page but NListviews (below): the other pages no longer trigger Zune prefs' "open again smaller"
(kept as a safety net). Screenshots of all 17 pages were taken in the
session (`/tmp/prefsfit/shots3/page-N.png`, kept outside the repository).

**TheBar's settings page measured 8 x 8.** For MUI 3 (the version Zune
reports to a MUI 3.8 program) TheBar.mcp puts its settings into a
Scrollgroup with `MUIA_Scrollgroup_FreeHoriz` FALSE and
`MUIA_Scrollgroup_AutoBars` TRUE around a virtual group. Zune's
Scrollgroup with AutoBars took the virtual group's own minimum, 8 x 8,
also on the axis that does not scroll. MUI 3.8, measured with
`tests/lean/probe/sgfree.c` (a 300-pixel-wide, 640-pixel-tall column):
min 318 x 34 with or without AutoBars (it ignores that MUI 4 tag); Zune
gave 318 x 34 without and 8 x 8 with it. Now an axis without a scroller
takes the contents' whole minimum plus the other axis' scroller in both
cases: 318 x 8 with AutoBars (the height stays free: the bar appears when
needed). The TheBar page is 314 x 8 and shows its settings at full width.

**A window whose contents grow past the screen** (a library limit found
with Zune prefs). Measured black-box on MUI 3.8 (`tests/lean/probe/grow.c`:
a window with one button, then N "Button" buttons added with
InitChange/OM_ADDMEMBER/ExitChange, or a page of N buttons added to a
page group and shown; FS-UAE `a1200-31-mui38`, 640x256):

| N | MUI 3.8 | Zune before | Zune now |
|---|---|---|---|
| 10 (fits the screen, not below the window's top) | moved up just enough: 288,105 64x45 -> 288,64 72x192, same fonts | sized to 72 x 151 (Intuition stops at the screen's edge), contents cut | as MUI 3.8 |
| 15 (does not fit at topaz 8) | closed and opened again: fitted stage by stage (helvetica 9) and centred, 298,4 44x247 | 72 x 151, contents cut | as MUI 3.8, the window pixel-identical |
| 30 (fits no stage) | the window closes (MUIA_Window_Open FALSE) | 72 x 151, contents cut | as MUI 3.8 |

The page-group variant behaves the same. In Zune: WindowResize moves the
window (ChangeWindowBox) when the new size would leave the screen;
RecalcDisplay, when the new minimum does not fit the screen at all, pushes
a private MUIM_Window_Refit to the application's input loop (the change
may come from an object inside the window), which closes the window and
opens it again at its default size: the opening's fitting does the rest,
and the application keeps the higher stage for its later windows as at
an opening. Nothing happens if the window was closed in between. Stack:
Window_Dispatcher 28 bytes as before, RecalcDisplay 68 (88 before), the
new code not inlined (`-fstack-usage`); Scrollgroup's frames unchanged.

**Not finished: NListviews.mcp.** Its page is now 428 x 192 (the Layout
options beside the Fonts, Options keeps Multiselect and Balancing), but
on the 640x256 Workbench Zune prefs still opens in helvetica when that
page is shown (seen 2026-11-07 with the page at 195 and at 192 high): the
window's real vertical extra is larger than the 21 pixels the budget
assumed (TextEditor's root, 211 high, fits; 232 does not). The tallest
tabs are Scrolling (137) and Fonts (132) plus the 31-pixel crawling
banner; about 20 pixels less are still needed. The other 16 pages open
and stay in topaz 8.

Checks (FS-UAE, final library; NListviews.mcp's last change after them):
`make check` passes; fullcheck: MUI-Demo's 8 sub-windows and the 18 other
demos open and close, no alert, lost bytes as on `rtgfix` (608, 200,
AppWindow 264); demopix: 18 of 27 windows pixel-identical with MUI 3.8,
the same 9 differing as before; real-program suite, MUI 3 group, a subset
(yam25 with its settings and address book, amftp, cmanager, ro, multiren
with its settings, archiver, the NList, NListtree, TextEditor and TheBar
demo9 demos): all ok, the six programs' windows identical to `rtgfix`'s
run. The whole MUI 3 group (36 programs, about 70 minutes) was not run.

## The suite's last differences against MUI 3.8 (2026-11-07)

Branch `diffs`. Each cause measured black-box on FS-UAE `a1200-31-mui38`
with a probe in `tests/lean/probe/` (object dumps of the programs' windows
with `zspy` + `objdump`), then Zune made to give the same:

| program | before | MUI 3.8 | cause | fix |
|---|---|---|---|---|
| TheBar demo2's control window, demo3 | 399 wide | 381 | a horizontal Radio's entries 4 px apart (Zune prefs' radio spacing); MUI 3.8: 1, a button and its label 4, no setting (`radio.c`) | Radio: 1 and 4 for MUI 3 programs (MUI 4/5 programs keep the setting) |
| AmTelnet | "amtelnet.1", 640x248 at y 4 | "AMTELNET.1", 640x256 at 0 | MUIA_Application_Base reads back upper case on MUI 3.8 (`appbase.c`); the window's inner maximum took the bottom border with the size gadget (10) although AmTelnet's size gadget is in the right border (2): 8 px too low, the terminal lost a row | base name upper case; the maximum from the real borders |
| AmIRC's server window | 550x256 at 45,0 | 550x236 at 45,10 | Zune's Listtree (a List around an NListtree) took NList's default size (359 x 255); MUI 3.8's Listtree.mcc is sized as a List: 3/8 rows of at least 10 px, 40/100 wide; MUI 3.8's List also uses MUIA_List_MinLineHeight for those rows (`lvrows.c`) | List: rows from MinLineHeight when higher, a replaced entry area sized by List's rules; Listtree: rows of at least 10, MUIA_Font passed on |
| IBrowse 2.5.9 | no main window (min height 367) | 480x192 at 80,32 | its toolbar buttons (40x36 on MUI 3.8) measured 998x276: 248 px a character. MUI 3.8's render info holds every preset's font at offsets 32-60, all open by AskMinMax (`rpminmax.c`); IBrowse reads its font there, Zune had its pens there and opened presets only on use (248 = 0x00F8, what a UWORD read through a NULL font gives from the ROM vectors) | `mri_Fonts` right after the public fields; for MUI 3 programs every preset's font opened after each setup of the root |

IBrowse 2.5.9's window now has the same objects and sizes as on MUI 3.8
(its object dump differs only in a few maximum heights). The other item,
**Zune prefs' NListviews.mcp page** (192 high, Zune prefs fell back to
helvetica on 640x256 when it was shown): the credits crawl through one
line instead of three and the Scrolling tab lost two empty spaces: 428 x
171, Zune prefs opens and stays in topaz 8 with that page on FS-UAE's
640x256 Workbench (screenshot taken). Every setting is still there.

Stack (`-fstack-usage` against `lean`): no function grew. The new code
sits in helpers that are not inlined (WindowScreenMax 28 bytes,
OpenAllPresetFonts 36, AppBaseName 44, all shallow calls); Radio's setup
160 (168).

Not done: MUI-Demo's Listviews window (2 px narrower) and the group
spare-pixel distribution (item 5 of the session's list): no time left.
Seen on the way, not fixed: Zune has no ARexx port right after
ApplicationObject (`appbase.c`: MUI 3.8 has it at once); AmIRC's and
AmTelnet's logos (Bitmap.mui objects of the same size) stay empty on Zune.

Checks (FS-UAE, final library): `make check` passes; fullcheck: MUI-Demo's
8 sub-windows and the 18 other demos open and close, no alert, lost bytes
as before (608, 200, AppWindow 264); demopix: 18 of 27 windows
pixel-identical with MUI 3.8, the same 9 differing; real-program suite:
MUI 3 group 35 of 36 as on MUI 3.8 (was 30; SimpleMail windowless in
FS-UAE as before), MUI 4/5 group 5 of 5 as `lean`'s. Details in
[tests/lean/real-programs.md](../../tests/lean/real-programs.md),
"Update, branch `diffs`".

## The leftovers: ARexx port, logos, Listviews, group spare pixels (2026-11-10)

Branch `leftovers`, the four items left open by `diffs`, measured
black-box on FS-UAE `a1200-31-mui38` (and `a1200-32-mui5` where Zune
follows the program's MUI) with probes in `tests/lean/probe/`:

| item | MUI 3.8 (measured) | cause in Zune | fix |
|---|---|---|---|
| ARexx port | made by OM_NEW, named as MUIA_Application_Base reads back (LOWBASE.1, LOWBASE.2; SINGLE for a single-task one), also without Commands or a RexxHook; none with MUIA_Application_UseRexx FALSE; gone after dispose; the name is not checked against other programs' ports (a foreign PREBASE.1 gives a second PREBASE.1) (`rexxport.c`) | the port was made only with Commands or a RexxHook | made unless UseRexx FALSE |
| ARexx commands | a host's own CreateRexxMsg (`wasabi arexx PORT QUIT`) runs; a command it does not know answers -3, a bad INFO item or missing argument -4 | `IsRexxMsg()` is TRUE only for messages ARexx itself sent: every other host's command was replied unread (QUIT did nothing); unknown commands answered 10 | any RXCOMM message runs; -3 and -4 as MUI 3.8 |
| AmIRC's and AmTelnet's logos | drawn | Bitmap's remap read the source with ReadPixelLine8 through a one-plane temporary rastport; the graphics autodoc wants "a copy of rp", a plane for each: on OS 3.1 a 5-plane logo came out in pens 0 and 1 (grey with a few white dots) | the temporary row gets the source's depth (Bodychunk had the same one-plane row for WritePixelLine8) |
| MUI-Demo's Listviews window | 292 wide | a List's MUIA_InnerLeft replaces its frame's inner spacing on MUI 3.8, and a Volumelist has InnerLeft 4 unless given, with or without a frame (`vlinner.c`: add 6/4/2/4 for InputListFrame, + InnerLeft 2, + InnerLeft 0, no frame); MUI 5 has neither | for MUI 3 programs a List's inner spacing goes to its entry area (where Zune's frame is) and Volumelist asks for 4 on the left |

AmTelnet's logo tags were logged with `tagspy` (now `tagspy TAG...`):
a Bitmap of its own 50x37 5-plane chip BitMap, 32 SourceColors,
Precision 0; `bmlogo.c` makes the same and is pixel-identical with MUI
3.8 now. The Listviews window is 292x199 as on MUI 3.8 (6,227 differing
pixels -> 1,136): what is left is the lists' column widths (MUI 3.8 shows
the start of the Dirlist's date column and three letters of each volume,
Zune none and two) and the assign image.

Not matched (seen): with four applications in one task MUI 3.8 refuses a
fifth, single-task one, and Zune gives a sixth no port (both look like
running out of signal bits: *proposed*); MUI 3.8's INFO TITLE and VERSION
of an application without them give "Unnamed" and "$VER: Unnamed 0.0",
Zune "?".

**Group spare pixels: a rule for the test groups, not yet for every
group.** Fitted against `hdist-mui38.txt` and `vdist-mui38.txt` with a
script trying variants of MUI 3.9's way (which Zune has: 95 of the 644
rows off), then checked on two more MUI 3.8 runs of `tests/native/hdist.c`
made for it (`hdist s`/`vs`: the children 4 apart, `hdist d`/`vd`: the
window at its default size; `*-s4-mui38.txt`, `*-def-mui38.txt`). The
model, `tools/lean/groupfit.py`, gets 1,308 of the 1,312 rows:

1. First split: every child gets its weight's share of the whole,
   truncated (Zune: of what the children before it left), of the group's
   space less **twice** the minimum of each child of weight 0.
2. MUI 3.9's passes: clamp every child, give each child that can move its
   weight's share of the remainder over all children's weight, truncated;
   eight times.
3. Up to eight more passes that give **each** child that can move one
   pixel towards the remainder (so with equal weights the free children
   come out equal and a clamped child takes the odd pixel: `maxed` 345 is
   39 153 153, its max-40 child one below its maximum; `mins` 207 is
   54 53 100).
4. The rest a pixel at a time from the last child back.

Built into Zune (commit 0d821437) it gave the same 642 of 644 rows on
FS-UAE, Balancing came closer (1,085 differing pixels -> 204), but
MUI-Demo's Groups window (0 -> 2,113) and the Pages demo (0 -> 952) then
differed, Subtask more (450 -> 1,031): demopix 16 of 27 instead of 18, so
it was taken out again (3946c1cb). The counter-example, measured
(`groups-objdump-mui38.txt`): Groups' root VGroup, 186 pixels for four
children of weight 100 (Listview min 34 def 76; "Group Types" min = def
52; two rows fixed at 29): MUI 3.8 gives 46 82 29 29, the model 61 67 29
29, Zune's MUI 3.9 way the same as MUI 3.8. 46 is the Listview's first
share (186 / 4) and the "Group Types" child takes all the rest, so here
the remainder is not shared by weight at all. Next: test groups with two
fixed children and one clamped at its minimum, and nested frames.
Things tried that fit fewer rows: plain proportional with the rest to the
last or first child, sequential shares from the first or the last child,
floor instead of truncation for negative remainders (fits `mins`, breaks
`fix0`), the remainder over the movable children's weight only, one
extra pixel pass that stops at zero.

Stack (`-fstack-usage` against `lean`, the changed files): no function
grew. Bitmap's setup 320 -> 316; List_InnerToArea 16 is new, not inlined,
called from List's OM_NEW, whose frame is unchanged. (The group rule,
taken out again, had cost Layout1D_mui_redistrib 48 -> 52.)

Checks (FS-UAE, the final library of the branch): `make check` passes
(the ARexx harness now sends RXCOMM messages and expects -3 for a command
nobody knows); fullcheck: MUI-Demo's 8 sub-windows and the 18 other demos
open and close, no alert, lost bytes as before (608, 200, AppWindow 264);
demopix: 18 of 27 windows pixel-identical with MUI 3.8 (Listviews now the
same size, 6,227 -> 1,136 differing pixels; Layout 3,321 -> 3,154); suite
MUI 3 group: 35 of 36 as on MUI 3.8 (SimpleMail windowless in FS-UAE as
before; IBrowse 2.5.9's frozen and AmTelnet's reset second quit and
MultiRen's "still running" are the known FS-UAE and quit differences),
AmIRC's and AmTelnet's logos drawn; MUI 4/5 group: 5 of 5 as `diffs`'
run. Memory: each program's first run from boot 160-224 bytes more (its
ARexx port, which MUI 3.8 has too), second runs within 112 bytes. Library
file (stripped): 271,256 bytes. Details in
[tests/lean/real-programs.md](../../tests/lean/real-programs.md),
"Update, branch `leftovers`".

## Settings: against MUI 3.8's, and reading its files (2026-11-10, phase 7)

Branch `prefs38`. The full inventory, the file format and what is left:
[settings-mui38.md](settings-mui38.md). In short, all measured black-box on
FS-UAE `a1200-31-mui38`:

- Zune prefs already offered every setting of MUI 3.8's settings program
  except the pages of two third-party classes MUI 3.8 ships (Listtree,
  Busy). The library ignored the ARexx switch, the drag settings and the
  iconification settings (now honoured, below), the cycle popup speed, the
  middle-button drag, the drag look and the active object colour (still).
- MUI 3.8's files are Zune's own format (Zune took its ids from them) with
  differences found by changing one setting at a time: ten items under
  other ids (System page, frame thickness, refresh) and the title gadgets
  as four items, frame types 5-10 numbered differently, brushes as `3:`,
  window positions in a `MUIW` chunk. MUI 3.8 writes only what differs from
  its defaults.

| commit | what | library |
|---|---|---|
| 91bf8549 Zune prefs | "Import MUI 3.8 settings..." in the Project menu, and a question when Zune has no settings yet and ENVARC:MUI has MUI 3.8's: the global file into the editor (tested; Save or Use keeps it), each program's file into ENVARC:zune and ENV:zune unless Zune has one; pictures that cannot be found left out; the MUI files only read. `tests/check_mui38_import.py` runs the converter on the PC | none (Zune prefs +2.9 KB) |
| fb82c055 muimaster | the ARexx switch (no port when off) and the drag settings (autostart and its distance, the left-button qualifier) honoured; defaults as before | +136 bytes |
| 4b98b612 muimaster | the iconification settings honoured (icon, Tools menu item, iconified at start, the hotkey; measured on MUI 3.8 first); MUIM_Application_NewInput returns the commodities port's signal too (Exchange's commands and the hotkey waited for other input) | +412 bytes (library file, stripped: 271,256 -> 271,804 bytes for the branch) |

Tests with the branch's last library (FS-UAE, 2026-11-10): `make check`
(with the new `check_mui38_import.py`); fullcheck: MUI-Demo's 8
sub-windows and the 18 other demos open and close, no alert, lost bytes as
before (608, 200, AppWindow 264); demopix: 18 of 27 windows pixel-identical
with MUI 3.8, as `leftovers`; suite MUI 3 group: 35 of 36 as on MUI 3.8
(SimpleMail windowless in FS-UAE as before, also run again on its own with
the other late programs; IBrowse 2.5.9's frozen second quit and MultiRen's
"still running" are the known differences); MUI 4/5 group: 5 of 5 with the
same results as the earlier Zune run. Zune prefs' window unchanged (the
import is a menu item and requesters). Stack: no new deep paths (the drag
check is inlined into the motion handler).

## MUI 4/5 programs: a wider test set and what they missed (2026-11-10, phase 6)

Branch `mui45`. The rule (our partners'): MUI 3, 4 and 5 programs run as fully as possible,
but a MUI 3 program never pays for MUI 4/5: every MUI 4/5-only piece is a file loaded on
demand (a class file or a module) or behind the per-program identity, and a MUI 3 program
loads none of it; its memory, speed and the library's code do not grow.

**The test set** (tests/lean/real-programs.md): the MUI 4/5 group grew from 5 to 24 entries.
Programs that need MUI 4/5 on a 68k Amiga are still rare (Aminet's readme search for
"MUI 5", "MUI 4", "MUI 3.9"); most want MUI 3.8 and use MUI 4/5 extras. Added: MUI 5's own
15 demos that MUI 3.8 does not have (from MUI-5.0-20210831-os3.lha, whose `SDK/MUI` also has
the autodocs and the demos' sources), PassPocket 1.1 (MUI 3.9+), Ticklish 1.1.1 (made with
Hollywood), the TabGroup.mcc 19.2 demo and LumiZip 1.0 (both 2026). LayGroup and GIFAnim
come with MUI 5; Zune and MUI 3.8 get the classic Aminet classes. What each asks for
(snooped): the MUI 5 demos and PassPocket version 20 (so Automatic gives them MUI 4),
TabGroup 19, Ticklish 0, LumiZip 11 (MUI 3.8).

**What they missed, and where it went** (black-box against MUI 5 and its public autodocs,
SDK headers and ChangeLog; never MUI's code):

| commit | what | where (MUI 3 programs) |
|---|---|---|
| 29b037f1, b3e001f4 | Hyperlink.mcc (MUI 5 brings it; MUI 3.8 has none): a Text that follows its URI when clicked, link look (underlined, the fill pen: blue on a 4-colour Workbench, as MUI 5) or a button when made with a frame; about:, amigados:, workbench: in the class, the rest through openurl.library; HoverTip, Copy, Encode, Decode. MUI 5's Hyperlink demo ended at once on Zune | class file `LIBS:MUI/Hyperlink.mcc` (10.6 KB), opened only by name |
| d766f14a | MUI 5's "Z" compressed images (zlib streams) in Pixmap.mui and Rawimage.mcc, by a small inflate written from RFC 1950/1951 (checked on the PC against zlib: stored, fixed and dynamic blocks, levels 1/6/9). MUI 5's EmbeddedImages demo ended ("Is z.library missing?") | Pixmap class file +1.8 KB (Pixmap is a MUI 4/5 class) |
| e6f5c774 | MUI 5's answer to a window larger than the screen (its ChangeLog, 5.0-2018R1; its Pointers demo opens 640x256 with scrollers): the root goes into a Scrollgroup with a Virtgroup for that window only, MUI 3.8's smaller stages stay the fallback; a new root object disposes the added Scrollgroup; MUIA_Window_RootObject still gives the program's root. Only for programs that get MUI 5 | the groups are made and taken apart in the title gadget module (Zwintitle.mui +408 bytes); the library keeps the decision in the fitting loop |
| 592f40ce | an elided text (MUIA_Text_Shorten) has no minimum width but the whole text by default (MUI 5's ElidedText demo opens with every line whole; Zune gave three W's) | Text, a path only MUIA_Text_Shorten takes (+4 bytes) |
| d71e900a | Textdata to Latin-1: U+2018/U+2019 as \` and ', U+2013/2014 as -, U+201C/201D as " (MUI 5's Textdata demo; Zune showed ?) | Textdata class file |
| fe4c589d | **a MUI 3.8 fix** found by TabGroup.mcc (MUI 3.8+): Group's OM_NEW added its Child objects by sending OM_ADDMEMBER through the object's own class; TabGroup forwards that to a page group it has not made yet, so every child was lost (an empty line under each title). MUI 3.8 and MUI 5 show the tabs: Group now adds them itself (CoerceMethod). The demo is now 166x143 as on MUI 3.8 | library, same size |
| 0f2df272 | suite: Aminet LayGroup and GIFAnim for Zune and MUI 3.8, TabGroup.mcc for all | - |
| c61d64ba, 39335297 | to keep the library from growing: the Settings and Settingsgroup classes (made only by settings programs) became class files. Mccprefs was tried too and kept in the library: the LoadSeg trace showed AmIRC, a MUI 3 program, loading Textinput.mcp and NListviews.mcp, whose classes are Mccprefs subclasses | `LIBS:Zune/Settings.mui`, `Settingsgroup.mui` |

**Proof that MUI 3 programs pay nothing** (FS-UAE A1200 OS 3.1, 68000 build, GCC 16.2;
`lean` at 6de7fb8f against this branch's last library, the same session):

- **Library file** 271,804 -> 271,132 bytes (-672): the MUI 5 additions cost +200 bytes in the
  library (the scrollable-window decision, the Text path, the glue to the title gadget module),
  the two settings classes moved out -872. Library alone in memory (`libonly.sh`, 4 MB fast):
  285,136 -> 284,536 bytes.
- **No MUI 4/5 file loaded by a MUI 3 program**: a LoadSeg trace (`snooplog.sh`) of the whole
  MUI 3 group (36 entries) and of fullcheck: no Hyperlink.mcc, Zwintitle.mui, Pixmap.mui,
  Rawimage.mcc, Textdata.mui, Zlist.mui, Settings.mui or Settingsgroup.mui. The trace is how
  Mccprefs was caught: with it as a file, AmIRC and AmTelnet loaded it (through Textinput.mcp
  and NListviews.mcp); with it back in the library AmIRC's trace is `lean`'s set.
- **Memory**: MUI-Demo (`measure.sh` twice each, 4 MB fast): first program 478,616 -> 478,016
  bytes, each further 204,520-204,584 on both. Real programs without a trace running (a `wasabi
  snoop` attached during a run adds tens of KB to the in-use figures: measured, AmigaGPT +110 KB,
  NewsCoaster +2.9 KB): AmigaGPT, NewsCoaster, ViewCSV, YAM 2.5 second-run in use the same to
  48 bytes, first runs 600 bytes less (the library).
- **Speed**: MUI-Demo's first window 1.60-1.62 s (`lean`) and 1.44-1.50 s (this branch), within
  the emulator's spread; no MUI 3 path got code except Group's OM_NEW, which calls Group's own
  dispatcher instead of the object's (one call less).
- **Stack** (`stackrun.sh`, twice each): MUI-Demo 5,388, Layout 2,268, Pages 2,240, Slidorama
  2,304 bytes on both; Virtual varies from run to run on both libraries (lean 2,408-2,672, this
  branch 2,672-2,736).
- `make check` passes. fullcheck: MUI-Demo's 8 sub-windows and the 18 other demos open and
  close, no alert, lost bytes identical to `lean`'s (608, 200, AppWindow 264), the whole output
  identical. demopix: 18 of 27 pixel-identical with MUI 3.8, every window's figure as
  `prefs38`'s (Layout, not comparable, varies). MUI 3 group: 35 of 36 as `lean`'s run (windows,
  status), SimpleMail windowless in FS-UAE as always (reset or frozen at its quit).

**Results, the MUI 4/5 group** (Zune before = `lean`'s library, after = this branch; "Auto":
each program gets the MUI it asks for; MUI 5 = FS-UAE a1200-32-mui5, MUI 5.0-20210831):

| ID | MUI 5 | Zune before, Auto | Zune after, Auto | Zune before, MUI 5 forced | after, MUI 5 forced |
|---|---|---|---|---|---|
| yam210 | ok, reset at quit 376x201 | ok 400x98 | ok 400x98 | - | - |
| ibrowse30 | ok 480x192 | ok 480x192 | ok 480x192 | - | - |
| dizzytorrent | ok 372x256 | ok 378x256 | ok 378x256 | - | ok 378x256 |
| amigagpt | ok 576x230 | ok 590x253 | ok 590x253 | - | ok 590x255 |
| mqttexplorer | exited | exited | exited | - | - |
| mui5-aboutbox | ok 208x53 | ok 200x39 | ok 200x39 | ok 200x39 | - |
| mui5-animals | ok 328x61 | ok 320x47 | ok 320x47 | ok 320x47 | - |
| mui5-calltips | ok 304x65 | ok 296x52 | ok 296x52 | ok 296x52 | - |
| mui5-class4 | ok 296x85 | ok 288x65 | ok 288x65 | ok 288x65 | - |
| mui5-clock | nowindow,busy 224x249 | ok 184x77 | ok 184x77 | ok 184x77 | - |
| mui5-elidedtext | ok 599x189 | ok 154x141 | ok 590x141 | ok 154x141 | ok 590x141 |
| mui5-embeddedimages | exited | exited | exited | exited | window 640x256 (after 150 s) |
| mui5-gifanim | ok 388x98 | exited | ok 394x53 | exited | ok 394x53 |
| mui5-hyperlink | ok 436x125 | exited | ok 438x105 | exited | ok 438x105 |
| mui5-laygroup | ok 294x207 | exited | ok 300x102 | exited | ok 300x102 |
| mui5-list1 | ok 344x181 | ok 327x132 | ok 327x132 | ok 327x132 | - |
| mui5-menuimages | ok 408x93 | ok 400x83 | ok 400x83 | ok 400x83 | - |
| mui5-pointers | ok 640x256 | ok 364x248 | ok 364x248 | ok 364x248 | ok 640x246 |
| mui5-textdata | ok 180x81 | ok 174x68 | ok 174x68 | ok 174x68 | ok 174x68 |
| mui5-title | ok 358x177 | ok 490x117 | ok 490x117 | ok 490x117 | ok 490x117 |
| passpocket | ok 254x101 | ok 313x87 | ok 313x87 | ok 313x87 | ok 313x87 |
| ticklish | ok 253x81 | ok 258x56 | ok 258x56 | ok 258x56 | - |
| tabgroup-demo | ok 172x165 | ok 166x81 | ok 166x143 | ok 166x81 | ok 166x143 |
| lumizip | ok 505x256 | ok, reset at 2nd quit 611x256 | ok, reset at quit 611x256 | ok 627x256 | ok 627x256 |

"after" in the Automatic column is this branch's library from before the last two
commits (the settings classes; they touch no program here), the MUI 5 forced column the final
one. Sizes are the first window's, screen pixels. MUI 5 uses its own settings (helvetica,
other spacing), so most windows differ by a few pixels on every line; that is the look, not a
fault. What the lines say:

- **Fixed**: Hyperlink (Zune's new class), GIFAnim and LayGroup (the Aminet classes in the
  suite; LayGroup 19.2 shows the demo's window but none of its 30 objects: the demo needs MUI
  5's newer LayGroup), ElidedText (whole lines), the TabGroup demo (its tabs and pages),
  Pointers with MUI 5 forced (640x256 with scrollers, as MUI 5), EmbeddedImages with MUI 5
  forced (its window opens, 640x256 with scrollers; it unpacks and dithers its pictures for over
  two minutes in FS-UAE, so the suite still counts it "exited"; by hand it opens; before, it
  ended with "Is z.library missing?"). Textdata's quotes (not visible in the table).
- **Automatic gives the MUI 5 demos MUI 4** (they ask for version 20), so Pointers and
  EmbeddedImages get MUI 3.8's smaller stages, not MUI 5's scrollers; with "Behave as MUI 5"
  (or a per-program MUI5 line) they get MUI 5's behaviour.
- **Same on both**: Ticklish stops at Hollywood's "Error allocating bitmap!" on the AGA
  machines (MUI 5 too); MQTTExplorer ends at once; PassPocket opens its password window.
- **On MUI 5, not on Zune**: the Clock demo never opened its window on MUI 5 (busy), EmbeddedImages
  ended at once there; YAM 2.10dev reset MUI 5's machine at quit (known).
- **Open** (fixed on `mui45b`, next section): LumiZip 1.0 resets the OS 3.1 machine when it quits on Zune with the MUI 3.8 identity
  (4 of 4 suite runs, `lean`'s library too), never with MUI 5 forced, never on MUI 3.8 or MUI 5;
  three quits by hand with `trapcap` running were clean and the suite run with trapcap recorded no
  exception and no alert. Cause not found.
- **Seen, not done** (MUI 4/5 look and features left for later, with what uses them):
  Title's tabs are flat boxes where MUI 5 draws register tabs, and the demo's animated
  "throbber" Pixmap does not show on the 4-colour screen; List's sort mark on a SORTABLE
  column's title (MUI 5 List1); MUIM_FindObject (IBrowse 3.0a uses it), MUIA_FrameDynamic and
  MUIA_FrameVisible (YAM 2.10dev), MUIM_Mccprefs_RegisterGadget (the popup menu on mcp
  gadgets: YAM's and IBrowse's mcps; harmless without it), MUIA_Application_UseScreenNotify
  (LumiZip), MUIM_Application_BuildSettingsPanel (Animals' settings). Found by scanning the
  programs' executables for the SDK's ids that Zune's sources lack (a hint, not a trace).

Tools on the way (not committed; in this session's /tmp/mui45/scripts): a side-by-side crop of a
program's windows from two suite runs, the id scan, a LoadSeg logger that survives reboots.

## LumiZip's reset found; MUI 4/5 calls programs use (2026-11-11, phase 6)

Branch `mui45b` (from `lean`). The rule is the same as in the section above: MUI 3, 4 and 5
programs run as fully as possible, and a MUI 3 program pays nothing for MUI 4/5.

**LumiZip 1.0's reset at quit** (open since `mui45`: it reset the machine at quit with the MUI 3.8
identity in 4 of 4 suite runs, never with MUI 5 forced, never on MUI 3.8 or MUI 5). Found and
fixed (e3e69e1e):

- **Caught**: a loop that starts and quits LumiZip on one boot (no reboot between rounds, `trapcap`
  running) reset in round 11, 1, 1 and 1 of four tries. The trap record: an illegal instruction at
  a garbage address, reached from `CloseLibrary()` called by `MUI_FreeClass()`, called by
  `MUI_DeleteCustomClass()` (the return addresses on the stack, matched in the library's
  disassembly). A temporary debug build (RawPutChar, `wasabi debug`) printed every
  `MUI_CreateCustomClass()` call: LumiZip makes an Area subclass with supername "Area.mui" **and
  garbage in A2 (supermcc) and A0 (base)**. Zune took A2 as the superclass descriptor, so the
  new class's superclass was the name string itself; at quit `MUI_DeleteCustomClass()` passed that
  "class" to `MUI_FreeClass()`, which closed its dispatcher data as a library: a jump into
  garbage. What the garbage pointed at changed from run to run, so most quits survived; the class
  is never used for an object, so nothing showed while LumiZip ran.
- **What MUI does** (black box, `tests/lean/ccprio.c`: a class with both a supername and a
  supermcc): MUI 3.8 (19.35) and MUI 5 (21.227) both take **the name**. Zune does too now. And
  `MUI_DeleteCustomClass()` gives back only a superclass it took by name (a supermcc's class is
  borrowed from its owner; a private flag after `mcc_Module` remembers which). Library +24 bytes;
  each custom class +4 bytes (the flag).
- **Proof**: the same loop with the fix: 16 of 16 quits clean, then 10 of 10 with the final
  library; `ccprio` on Zune prints MUI's answer ("super: name").
- Why only with the MUI 3.8 identity: not traced; with MUI 5 forced LumiZip probably does not
  make that class (its window differs too, 627 against 611 pixels wide).

**MUI 4/5 calls the programs use** (from the id scan of the section above), black-box against
MUI 3.8 and MUI 5 with `tests/lean/m45probe.c`:

| commit | what | MUI 3 programs pay |
|---|---|---|
| 055933c5 | **MUIM_FindObject** (IBrowse 3.0a): the found object or 0. MUI 3.8 answers it from a Group and the object itself only (from a Window or Application: 0); MUI 5 also from Window (its root) and Application (its windows). Zune now gives MUI 5's answers everywhere (m45probe's lines are MUI 5's): it walks the tree as MUIM_FindUData does, only the comparison differs | library +84 bytes (MUI 3.8 has the method too) |
| 6b487894 | **MUIA_FrameVisible / MUIA_FrameDynamic** (YAM 2.10, ISG BOOL, defaults TRUE/FALSE as MUI 5 answers them). FrameVisible FALSE draws the frame as a phantom (room kept, not drawn). FrameDynamic is kept and answered; showing the frame while the pointer is over the object is not done | library +250 bytes (six switch cases in Area and a draw test) |
| 1418ad37 | **List's sort mark** (MUI 5 List1): an outlined triangle after the sort column's title, up for ascending, down for descending, and room for it in a SORTABLE column's title | drawing in the list module `Zlist.mui` (+312 bytes), called only for a SORTABLE column (MUI 3.8's format has no SORTABLE); library +172 bytes (the call, the room, the glue) |
| bb090f6f | **Title's tabs** drawn as register tabs (MUI 5's Title demo): shine left and top with cut corners, shadow right, the active tab 2 pixels higher and open at the bottom | class file `Title.mui` +336 bytes; library unchanged |

- **MUIA_Application_UseScreenNotify** (LumiZip, [I..]): FALSE asks MUI not to close and reopen the
  windows when the Workbench screen closes. Zune never does that (no screen notification on OS 3.x
  here), so a program gets what FALSE asks for; nothing was added.
- **Not done**: MUIM_Mccprefs_RegisterGadget's popup menu (Reset to defaults / Last saved /
  Restore on mcp gadgets: needs the prefs program's dataspaces; the method still answers 0, which
  the mcps ignore); FrameDynamic's hover; Title's white inactive tabs and the frame round the
  pages; MUIM_Application_BuildSettingsPanel.

**THE RULE, measured** (FS-UAE A1200 OS 3.1, 68000 build, GCC 16.2):

- **Library file** 271,132 (`lean`) -> 271,676 bytes (+544): the LumiZip fix 24, FindObject 84
  (a MUI 3.8 method), FrameVisible/FrameDynamic 250, the sort mark's call and room 172. So a MUI 3
  program carries about 420 bytes of library code for MUI 4/5 features it never calls; it runs
  none of it but a flag test per Area draw and a column test per title cell. **This bends the
  rule**: the Area attributes are the candidate to pay back (they could move into a module the way
  Zwintitle did, or something else could leave the library), left for the next round.
- **No new file and no new load for MUI 3 programs**: the sort mark's module is the one List
  already had for drag and drop and in-place editing, and it is called only for a SORTABLE column;
  Title.mui is loaded only by programs that make a Title (MUI 4/5).
- **Stack**: no new recursion or locals on the MUI 3 paths (one LONG in List's title width).

**Results** (final library 271,676 bytes, commit of Title's tabs; FS-UAE A1200 OS 3.1):

- `make check` passes.
- **LumiZip**: 26 of 26 start/quit rounds clean on one boot with `trapcap` running (16 with the
  fix alone, 10 with the final library); before the fix, resets in round 11, 1, 1 and 1. In the
  suite's MUI 4/5 group: "ok", both quits clean (before: "reset at quit").
- **fullcheck**: the whole output identical between the first and the final library of this
  branch, and `lean`'s figures: MUI-Demo's 8 sub-windows
  and the 18 other demos open and close, lost 608, 200 each, AppWindow 264, no alert.
- **demopix**: 18 of 27 pixel-identical with MUI 3.8, every window's size as before (Layout and
  InputHandler not comparable, as always).
- **MUI 3 group**: 35 of 36 as `mui45`'s run: every window's title and size identical, the
  second run's memory in use identical (to 48 bytes; NewsCoaster 2.9 KB and ViewCSV 552 bytes
  less), SimpleMail windowless and reset at its quit as always in FS-UAE. The first-run figures of
  this session are 15 KB above `mui45`'s session for every program, `lean`'s library included
  (thebar-demo1: `lean` 589,184, this branch 589,680 bytes in the same session: +496, the library).
- **MUI 4/5 group** (Automatic): all 24 as `mui45`'s "after" column, window sizes identical;
  LumiZip now quits cleanly; IBrowse 3.0a "frozen at 2nd quit" as in `mui45`'s run (FS-UAE
  itself crashes there, see "Finding why an OS 3.1 machine resets", Amiberry is clean).
- **Stack** (`stackrun.sh`, twice each, the same session): Layout 2,268, Pages 2,240, Slidorama
  2,304 bytes on both; MUI-Demo 5,388 or 5,420 on `lean` (three runs), 5,420 on this branch (two
  runs); Virtual varies on both (2,408-2,732 and 2,680-2,740).
- **Library alone in memory** (`libonly.sh`, 4 MB fast): 284,488 -> 285,080 bytes (+592; the file
  grew 544).

Scripts of this session (in /tmp/mui45b/scripts, not committed): `lzloop.sh` (start/quit rounds
on one boot with trapcap, saving the trap record and the FS-UAE log at a reset), `cmp.sh` (two
suite runs line by line), `findbytes.py` (a trap record's code bytes in the files on the host).


## A smaller library, second round (2026-11-11, phase 3)

Branch `smaller2` (from `lean`). First the ~420 bytes of MUI 4/5 code that `mui45b` put in the
library came back out ("this bends the rule", above), then more rarely used code left it. Same
rule as the first round: the library keeps what layout and the common path need and the decision
whether a feature is used at all; a program that does not use it never loads the file. Two moves
were taken back when the suite's LoadSeg trace showed a MUI 3 program loading the new file.

| commit | what | library file | file |
|---|---|---|---|
| 4e11580a Modules | the library's names for the modules' functions (`modules.c`) were 45 C functions of ~80 bytes each (look the module up, call it, give the class back). Now each is a 10-byte stub, `move.l #code,d0` / `bra.w zune_modcall`, and one routine in assembly does the rest with the caller's own arguments. The code holds the number of arguments, "fail when the first argument is NULL", the function's offset in the module's table (checked against the module structures at compile time), the module, and the value returned when it cannot be loaded. `modules.o` 3,732 -> 1,560 bytes; seven functions with logic of their own stay C | -2,200 with the next line | |
| 4e11580a Area | MUIA_FrameVisible / MUIA_FrameDynamic (`mui45b`, YAM 2.10) into a new module, Zmui45.mui (`mui45.c`); Area keeps two case labels per method and one call | (above) | Zmui45 1,404 |
| 11445ec2 Configdata | its setters MUIM_Configdata_SetULong ... SetString (`configset.c`) into a new module, Zprefs.mui; the default tables stay (`classes/configdata_private.h` describes them for both) | -920 | Zprefs 1,756 |
| 13d90c8b Classes | Aboutmui and Crawling as class files, as MUI 3.8 ships them (MUI:Libs/mui/Aboutmui.mui, Crawling.mcc) | -1,184 | Aboutmui 1,848, Crawling 1,900 |
| d3e745c7 String | the Textinput values String only keeps and answers (Changed, ResetMarkOnCursor, IsNumeric, SetMin/Max/VMin/VMax, MinVal, MaxVal, WordWrap, Styles, Font) and MUIA_String_Integer64 with its 64-bit decimal conversion into Zmui45.mui (String's instance data in `classes/string_private.h`); the marks and everything the editing uses stay. String's OM_SET also no longer calls a function for every tag it does not know (a `default:` did) | -728 | Zmui45 2,376 |
| 96ae4baf Area | **found by the trace**: TheBar demo10, a MUI 3 program, loaded Zmui45.mui. TheBar's TheButton.mcc sets MUIA_FrameVisible FALSE whatever MUI it runs on (`mcc/button/class.c`, "NtRaiseActive"). MUI 3.8 does not know the two attributes (GetAttr 0, the set ignored), so a program that gets MUI 3.8 now gets exactly that and no module (demo10's screenshot is pixel-identical either way); a program that gets MUI 4 or 5 gets them from the module (`m45probe 21`: the same lines as before; `m45probe` alone now prints MUI 3.8's "get 0") | +56 | |
| a541f90c String, Configdata | `-fstack-usage` against `lean`: String's OM_GET frame had grown by 8 bytes and Configdata's dispatcher by 4 (the module calls' arguments); each call now sits in a small function of its own | +68 | |
| 9665ed4f Configdata | **found by the trace**: AmTelnet (MUI 3) loaded Zprefs.mui at start: MUIM_Application_SetConfigItem, which MUI 3.8 has, calls MUIM_Configdata_SetString. SetString is back in the library; the module keeps the five setters only the prefs program uses | +132 | |
| 6528c28e Classes | **found by the trace**: ViewCSV (MUI 3) loaded Aboutmui.mui at start (it makes its About MUI object then; MUI 3.8 would load its own file there too). Aboutmui is built in again; Crawling stays a file (no program of the suite or the demos makes one) | +500 | Crawling 1,900 |

List's sort mark (`mui45b`) keeps its test, its room and its call in the library: it is called
only for a SORTABLE column, which MUI 3.8's format does not have; its glue is now a 10-byte stub.

**Library file 271,676 -> 267,400 bytes** (-4,276; before `mui45b` it was 271,132, so the MUI 4/5
code of that round is paid back and 3,732 bytes more). Code and data in the link 254,984 ->
250,728 bytes. New files: Zmui45.mui 2,376, Zprefs.mui 1,756, Crawling.mui 1,900.

MUI-Demo, cold, OS 3.1 + 4 MB fast (FS-UAE, 68000 build, GCC 16.2; `m.sh`, two `measure.sh`
runs and `libonly.sh` each, `lean` and `smaller2` in the same session; emulator figures, bytes):

| | library file | library alone | first program | each further | first window |
|---|---|---|---|---|---|
| lean | 271,676 | 285,128 | 478,560 | 204,520-204,584 | 1.42-1.44 s |
| smaller2 | 267,400 | 280,808 | 474,312 | 204,520-204,584 | 1.42-1.44 s |

The library is in memory once: the 4.3 KB come off the library alone and the first program;
each further program and the first window are as before.

Stack (`stackrun.sh`, twice each, side by side): MUI-Demo with its eight sub-windows 5,420 ->
5,404 bytes, Layout 2,268, Pages 2,240 (`lean` once 2,268), Slidorama 2,304 as before, Virtual 2,680
-> 2,676. `-fstack-usage` of every library function against `lean`: none larger; String's OM_SET
120 -> 104, OM_NEW 112 -> 108, Area's dispatcher 136 -> 132; the assembly stub routine holds 20
bytes plus the arguments it copies, less than the C functions it replaced (16-92 bytes each).

perfbench (68EC020, `bench.sh`, 15 repetitions, `lean` and `smaller2` on two instances, then
swapped): create+dispose -2.0 / +0.9%, open+close -3.3 / +0.4%, redraw -0.1 / -0.0%, relayout
-0.8 / -0.5%, list insert -0.6 / -0.1%, list active -1.1 / -0.3%, notify -0.5 / -0.4%, text set
-0.1 / -0.1%: no batch slower beyond the spread of two instances.

**Which files a MUI 3 program loads** (`wasabi snoop` through every run, `snooplog.sh`; the
final build): fullcheck (MUI-Demo with its eight sub-windows and the 18 other demos) loads the
class files `lean` loads and no module. The MUI 3 group (36 programs) loads only
`lean`'s modules where `lean` loads them (Zrequest.mui in MUIMine, Archiver, NewsCoaster, RO;
Zpicture.mui in the NList and TextEditor demos): no Zmui45, Zprefs or Crawling. It was the trace
that found TheBar demo10, AmTelnet and ViewCSV above. The MUI 4/5 group loads the same files as on
`lean` too (Zlist.mui only in MUI 5's List1, for its sort mark).

Checked (final build unless said):

- `make check` after every commit (`check_string_selection.py` now hands out the MUI 4/5 module's
  table in its harness: String's Integer64 goes through the module).
- fullcheck: MUI-Demo with eight sub-windows and the 18 other demos open and close, the whole
  output identical to `lean`'s (lost 608 / 200 / AppWindow 264, no alert), on four builds of the
  branch.
- demopix: 18 of 27 pixel-identical with MUI 3.8, every window's size and count as `mui45b`'s
  (Layout places its buttons at random).
- MUI 3 group: 35 of 36 as `mui45b`'s run, windows and sizes identical, the second run's memory in
  use identical (to 48 bytes), SimpleMail windowless and reset at quit as always in FS-UAE.
- MUI 4/5 group (24): all as `mui45b`'s, windows identical, except YAM 2.10, which showed an extra
  "Error messages" window (YAM's own: a theme picture it could not load through datatypes) in all
  three group runs of this branch. Run alone, it is exactly `lean`'s (no error window, the same
  windows, the same memory lost, -392 bytes), and `lean` alone the same: not traced further; it
  came in the group runs with five instances busy. (Found on `listslim`: it was the LoadSeg
  trace attached to the group runs, not Zune; "List made smaller" below.)
- `tests/lean/string45.c` (String's Integer64 init/set/get with the 64-bit extremes and the twelve
  Textinput values), `tests/lean/cfgset.c` (every Configdata setter, set and back to its default),
  `m45probe` (MUI 3.8 identity and `m45probe 21`): the same output as before the moves (MUI 3.8
  identity: FrameVisible/FrameDynamic now "get 0", as MUI 3.8).
- `tests/lean/smaller.c`'s pop-up menu strip (Zmenu through the new stubs) pixel-identical to
  `lean`; `tests/lean/aboutcrawl.c` (a Crawling object and the About MUI window) pixel-identical
  to `lean`.

Not done or not taken: `-fomit-frame-pointer` changes nothing with GCC 16.2 at `-Os` (the -2.7 KB
measured before was GCC 6.5). A drag in the DragnDrop demo with `tests/lean/mdrag.c` did not start
on `lean` either in this session (the press selected an entry, no drag image), so the drag module
was not driven by hand; its stubs share the one routine that the menu, requester, picture, list
and MUI 4/5 calls exercise.

**What is left toward 166 KB** (per object file, code and data): List 28.9 KB, Window 25.9, Group
21.6, String 19.5, Area 16.5, Application 16.0, text engine 10.5, vector images 8.2, frames 6.8,
Configdata 6.6. What could still leave without a MUI 3 program loading it on its normal path is
small: the trace showed that even "rare" things (About MUI, SetConfigItem, a MUI 4 frame
attribute) are on some MUI 3 program's start-up path; Window's snapshot runs at every quit,
Virtgroup is used by every Scrollgroup, the pointer code by every string gadget. About 16.5 KB of
the file are relocations (4,140 absolute references: ~2,300 into the code, ~1,800 to the library
bases and other globals): they cost disk, not memory. The rest means rewriting the big classes
smaller (roadmap "Later").


## Settings the library ignored: popup speed, active object colour (2026-11-11, phase 7)

Branch `setleft`. Measured black-box on FS-UAE `a1200-31-mui38` first (details in
[settings-mui38.md](settings-mui38.md#popup-speed-and-active-object-colour-2026-11-11-branch-setleft);
new test tools `tests/lean/setleft.c` and `tests/lean/mpress.c`):

| commit | what | library |
|---|---|---|
| 3fbcad3b Window, Area | the active object's frame in the settings' "colour of active object" (MUI 3.8: the same solid line one pixel outside, in that pen; shine by default). Pixel-identical with MUI 3.8 at the default and at `m5` | +132 bytes |
| 94fa0bfb Cycle | the popup speed: MUI 3.8 opens the popup at once at every speed and rolls it out from the top in about speed * height / 400 frames (0: at once, the default). Zune draws it a band of rows a frame through the menu module (Zmenu.mui, loaded only when the speed is above 0); at 50 rows 14/30/55 after 0/2/6 frames against MUI 3.8's 1/3/7 | +162 bytes (Cycle 152, stub 10) |

Library file (stripped) 267,400 -> 267,716 bytes. Unregistered MUI 3.8 ignores the Cycles page's
popup control (position, level, speed) in its files; its settings program's test mode applies
them to running programs. Not done: the middle-button drag and the drag look (no drag starts
from synthetic input in FS-UAE on MUI 3.8, so nothing could be measured), YAM 2.10's "Error messages" window in the MUI 4/5 group runs (explained on `listslim`: the LoadSeg trace).

Checked: `make check` (`check_window_pens.py` knows the extra pen request); fullcheck (below);
the popup at speeds 0, 10, 30, 50 and the active frame on a1200-31 with the branch's library.

## Settings pages for Listtree and Busy (2026-11-11, phase 7)

Branch `ltbusy`. The two outside classes MUI 3.8 ships with got their pages in Zune
prefs, as class files like NListtree.mcp (`LIBS:MUI/Listtree.mcp` 8 KB and
`Busy.mcp` 8.8 KB, built by `tools/imageclass`; **the library did not change**, no
source of it was touched). MUI 3.8's item ids were measured first (its settings
program on `a1200-31-mui38`, one setting at a time, the file dumped; ids, ranges
and defaults in [settings-mui38.md](settings-mui38.md)).

| what | in short |
|---|---|
| `Busy.mcp` | the sample bar (live), Color 1 / 2, Style (Old, Queue, KnightRider, StarTrek), Speed (1-250 ms, 251 = OFF), Size (Old only), Number, Fade, Frame (the other three styles) |
| `Listtree.mcp` | Right / Down images, Lines / Shadow pens, Style (Normal, Inserted, Lines, Win95, Mac, Lines3D), Space (0-16), Remember status. Left out: MUI 3.8's sample tree (the tree reads its settings in Setup) and "Display opened" (item 0x15, meaning unknown; an item that is there is kept) |
| `Busy.mcc` | reads the eight items; `MUIA_Busy_Speed` is honoured in OM_NEW (it was always 50 ms), `MUIV_Busy_Speed_User` = the setting, 251 = still; the three new styles are our own drawing (what MUI 3.8 draws for Number / Fade / Frame is not known) |
| `Listtree.mcc` | gives Right / Down / Lines / Shadow / Space / Remember / Style (as line type) to its NListtree; without items the MUI 3.8 default (Win95: dotted lines, space 6) |

Seen on `a1200-31` (FS-UAE, 8 MB fast): both pages open, fit 640x256 (`PREFS_SIZES`
build: Listtree 247 x 78, Busy 359 x 118, room 446 x 195; first draft of Listtree 504
wide because of a long credit line, shortened), show MUI 3.8's saved file
(Mac / space 0 / no remember, Old / size 20 / speed 1 ms) correctly, and
`tests/lean/ltbusy.c` shows the classes honouring it. Screenshots
`~/Documents/zune68-ltbusy/` (pg-listtree.png, pg-busy.png, t2.png defaults, t3.png the
imported file, m38-lt.png / m38-busy.png MUI 3.8's own pages for comparison).
Known: the default "1:17" / "1:23" images are drawn stretched in the Right / Down boxes
(MUI 3.8 shows small arrows); Zune prefs shows Lines / Shadow / Right / Down enabled in
every style (MUI 3.8 enables by style); Save writes only items that differ from the
defaults (MUI 3.8 writes all).

## List made smaller (2026-11-11, phase 3)

Branch `listslim` (from `lean`). List was the largest class (`classes/list.o` 28,824 bytes of code).
Measured per function (`m68k-amigaos-nm --size-sort` on the object, `-fstack-usage` against `lean`
after every step), then: what only lists of programs that get MUI 4/5 use went into the list module
(`Zlist.mui`, `listx.c`), and code paths that were there twice became one. Same rules as the rounds
before: the library keeps what layout and the common path need and the decision whether a feature is
used; a MUI 3 program never loads the module for it; no stack frame larger than `lean`'s.

| commit | what | List's code |
|---|---|---|
| 499ea190 | into Zlist.mui: MUI 3.9's horizontal scroller and title buttons (a list has them only in a program that gets MUI 4/5, or asks with `MUIA_List_HScrollerVisibility` Always: `MUIM_Setup`, `List_TitleStrip()`), ISOBJECT cells and `MUIA_List_ColumnOrder` (MUI 5); one function changes the drag event mask | 28,824 -> 26,556 |
| d34ca31f | the dispatcher's cases only pick the method, one call for all; the title's and the entries' column bars one function; `struct ColumnInfo` 64 bytes instead of 66 (its flags as UBYTE), so `data->ci[col]` is a shift at ~110 places | -> 25,840 |
| 6ea458b0 | `MUIM_List_Sort` and `MUIM_List_SortEntries` compared through two copies of one function: now one (`zune_list_compare`); SortEntries (MUI 5) into the module | -> 25,516 |
| d04adeaf, 8daad8bf | `MUIA_List_HideColumn`/`ShowColumn`/`TitleArray` and the format's FIXWIDTH, ISOBJECT, ELIDE, HIDDEN, SORTABLE, ORDER (none of them in MUI 3.8) into the module, called only when a program passes one | -> 25,028 |
| 73e26528, 35201178 | the horizontal check's early outs (quiet, not set up) stay in the library, so a quiet insert never calls the module; `data->area` and the event's message read once | -> 24,984 |
| e8259a6d, 898ca289 | the scrollbar made in one place and its three notifications in a loop; the 15 attributes OM_NEW and OM_SET both stored in one function (OM_SET reaches it through explicit case labels: a foreign tag calls nothing) | -> 24,676 |
| 320680bb, 0182e888 | a cell's four text calls (ELIDE, laid out format, MUI 3.8's cut, plain) one call after working out where the text ends; one `MUIM_List_Jump` call for the keys | -> 24,564 |
| e2a66931 | **found by stackrun**: the bar function made the entry area's clip itself, one frame deeper (Virtual's deepest stack 2,676 -> 2,704 on the first build); now it returns "needs the clip" and `MUIM_Draw` makes it and draws the bars again (the same pixels) | -> 24,636 |

**List's code 28,824 -> 24,636 bytes (-4,188, -14.5%)**; Zlist.mui 4,220 -> 7,820 bytes. Library file
(stripped) 267,716 -> 263,480 bytes (-4,236).

Not reached: the 25-35% aimed at. What is left is code every MUI 3 program runs (per function, bytes:
Draw 2,546, OM_SET 1,946, HandleEvent 1,878, the format parser 1,494, OM_NEW 1,326, DrawEntry 940, Insert
882, dispatcher 902). Tried and taken back or left: GCC already merges identical tails (four inline "remove
the event handler, change the mask, add it" blocks as one function saved 20 bytes); a shared function for
`MUIA_List_Active`'s special values made OM_SET's frame 4 bytes larger for 16 bytes of code, and loops over
the three highlight images in MUIM_Setup/Cleanup 4 bytes each (both taken back); an OM_GET table would be
smaller but slower than GCC's compare tree on every get (not done); the StringArray display/compare hooks
(MUI 4/5) stay in the library because a module call per row costs a class lookup (`zune_module_get`); a
format parser without ReadArgs might save ~1 KB but has to match ReadArgs' rules exactly (not tried).

**Programs that get MUI 4/5 now load Zlist.mui** with their first list (every such list has the
horizontal scroller, laid out by the module): MUI 5's demos and PassPocket in the suite. MUI 3 programs
never: LoadSeg trace below.

Checked (FS-UAE, emulator figures): `make check` after every commit; `-fstack-usage` of every List function against `lean`: none larger (dispatcher -16, DrawEntry -24, LayoutFunction -24, Draw -4); stackrun on the final build: MUI-Demo 5,404 -> 5,368, Layout 2,268, Virtual 2,676, Pages 2,240, Slidorama 2,304 (as `lean`); perfbench (68EC020, 15 reps, `lean` and the branch side by side, then swapped): list insert +0.6 / -0.5%, list active +1.8 / -0.2%, all batches within the spread of two instances. MUI 3 group (on 6ea458b0+, the module moves): 35 of 36 as `lean`'s spread (SimpleMail reset at quit as always), the LoadSeg trace shows no Zlist.mui in any MUI 3 program, only `lean`'s Zrequest/Zpicture loads; AmIRC's tree now has dotted lines, which is `lean`'s own Listtree default (ltbusy), not this branch. MUI 4/5 group (first 12 of 24): identical to `lean`'s except the clock demo's time; YAM 2.10 without a trace: no error window, -392 bytes as alone. Not finished at hand-back: the final build's suite runs, fullcheck and demopix.

**YAM 2.10's "Error messages" window** (smaller2's MUI 4/5 group runs): the LoadSeg trace attached to those runs, not Zune. OS 3.1 has no PNG datatype, YAM tries its 50 theme pictures through datatypes, `wasabi snoop --output full` traces every DOS call and YAM then answers nothing for minutes (its close gadget and Close button do nothing, it does not quit). yam210 alone with a snoop: the window three times of three; without: never. The suite's dismiss hook now ends after two quiet checks; snooplog.sh and real-programs.md say not to trace YAM 2.10.


## Window, Group and String made smaller (2026-11-11, phase 3)

Branch `slim2` (from `lean`). The List round's method on the next three classes: measured per
function (`m68k-amigaos-nm --size-sort` on each object, `-fstack-usage` of every function against
`lean` after every step), then code paths that were there twice became one, and what only programs
that get MUI 4/5 use went into the MUI 4/5 module (`Zmui45.mui`, `mui45.c`). Same rules: the
library keeps the decision whether a feature is used; a MUI 3 program never loads the module for it;
no stack frame larger than `lean`'s. Six tries made a frame 4 bytes larger and were taken back or
narrowed (below).

| commit | what | code |
|---|---|---|
| 7ac59d21 | Window: the dispatcher's cases pick the method, one call for all | 25,972 -> 25,804 |
| 59118ea1 | Window: the four border arrow buttons and the two border props made by one function each (gadget IDs in the same order); the zoomed size and position (width/height, left/top) one function each | -> 25,480 |
| 19af14d4 | Window: the active object's, its parents' and the default object's key handler loops one function (`KeyToObject`); the case-sensitive menu shortcut a function of its own (its copy of the item and its guard left the frame every key passes); MatchIX gets the input event made for MUIA_Window_InputEvent. HandleRawkey's frame 200 -> 160 | -> 25,424 |
| 629106fa | Window: OM_NEW's 13 flag attributes from a table, they and its plain stores one function from its default label (OM_SET keeps its cases: through the function its frame grew by 4) | -> 25,176 |
| c8b7f15b | Window: the four border arrow buttons' clicks one path | -> 25,044 |
| daa66774 | Window: the native menus made in one place (DisplayWindow, UpdateMenu); ToFront, ToBack, ScreenToFront, ScreenToBack one method | -> 24,880 |
| 17d72d42, b125fb8f | Window: the six border gadgets and the five system images freed in loops; the screen released in one place | -> 24,532 |
| a7260d90 | Window: Next and Prev active object one walk with a direction (two iterator functions through a pointer before) | -> 24,444 |
| 5c966035, c8410078 | Window: the contents' limits through one function (WindowResize keeps its call: +4 frame through it); `DeinstallBackbuffer` gone: the buffer bitmap's allocation was never enabled (`#if 0`), so it never had anything to free | -> 24,368 |
| fe34cce5 | Group: the dispatcher picks the method; its frame, on every nesting level's draw, layout and event path, 64 -> 40 | 21,552 -> 21,464 |
| 16aa7319 | Group: `group_layout_horiz` and `group_layout_vert` were mirror copies: one function along either axis (a horizontal group without weights keeps its zero remainder). Its 1D helpers stay out of line and the direction is read from the flags where used, so Group__MUIM_Layout's frame stays 128 (the first build had +36, then +8) | -> 21,140 |
| 9229e5a4, 4241f8a5 | Group: `group_minmax_horiz`/`_vert` as one function along either axis (keeping their three measured differences), -264 bytes. **Taken back (fe7ed791)**: perfbench's relayout was 0.7% slower with an index per child, 0.47% with pointers per axis (side by side with `lean`, whose own figure varied by 0.05%); builds of the branch's steps showed it was this merge (below) | (21,140 kept) |
| c602438e | Group: one constraint and one redistribution call per child (each was there once per axis); the helpers' frames 108 -> 64 and 84 -> 60 | -> 21,000 |
| b6fc0a0f | String: a Multiline String (MUIA_Textinput_Multiline, MUI 4/5's Textinput API) drawn, scrolled to its cursor and hit by the pointer in Zmui45.mui, and MUI 5's placeholder (MUIA_String_Placeholder, V21) drawn there; MUI 3.8 has neither. The library keeps the decision, the marked range and the multiline keys. Draw's frame 140 -> 104 | 19,340 -> 17,720 |
| 28a6d74a | String: the dispatcher picks the method; `String_Textinput` (the Textinput methods every key passes through) out of line: the dispatcher's frame, on every String method, 104 -> 20 | -> 17,656 |
| 32863c27 | String: the SGWork, StringInfo, Gadget and GadgetInfo an edit hook gets are made in a function of their own: HandleEvent's frame, which every key and click passes, 344 -> 144; the list keys from a table | -> 17,644 |
| b6dc0b4f | String: its event handler's events changed through one function (GoActive, GoInactive, MOUSEMOVE on/off); their frames 60 -> 40 | -> 17,580 |

**Window 25,972 -> 24,368 bytes of code (-1,604, -6.2%), Group 21,552 -> 21,000 (-552, -2.6%),
String 19,340 -> 17,580 (-1,760, -9.1%)**; Zmui45.mui 2,376 -> 4,568 bytes. Library file (stripped)
263,208 -> 259,096 bytes (-4,112).

Tried and taken back (each made a frame 4 bytes larger or the code larger): Group's and String's
OM_NEW/OM_SET plain attributes as one function (as List's; +4 on both frames, and String's without
OM_SET was 4 bytes larger, not smaller); Window's MUIA_Window_Width/Height requests as one function
(+4 on WindowSelectDimensions); WindowResize's limits through the shared function (+4); leaving the
never-allocated buffer bitmap out of the opening too (+4 on OM_SET); String's eight cursor methods
from a table (+44: GCC's jump table was smaller). Moving a call that goes deep into a helper puts
the helper's frame on the deepest path: Group's merged layout was checked for that (`-fstack-usage`
of Layout, which nests with the groups). And Group's merged MinMax, smaller and with no frame larger,
cost relayout time (above): an axis picked per child costs more than two copies of the loop.

Not reached: what is left is code every program runs (Window: OM_SET 4.2 KB with the opening
inlined, DisplayWindow 2.5 KB, HandleWindowEvent 1.4 KB, HandleRawkey 1.1 KB, the dispatcher's
compare tree 0.7 KB; Group: AskMinMax 3.3 KB and Layout 2.9 KB with the 2D and page layouts,
group_draw_frame_and_gaps 1.4 KB, Draw 1.3 KB; String: HandleEvent 3.0 KB, Textinput 2.3 KB, Draw
1.6 KB, OM_SET/OM_NEW/OM_GET 1.1-1.4 KB each). A dispatcher table with a binary search would save
~300 bytes per class (estimated) but is slower than GCC's compare tree on every method (not done). String's key
input goes through MUI 5's Textinput methods for every program (`Ti_Call`); a direct path for MUI 3
programs would be faster and smaller but is a rewrite of the editing (not tried).

**Programs that get MUI 4/5 load Zmui45.mui** when they draw a Multiline String or a String with a
placeholder (or set the module's attributes, as before). MUI 3 programs never: LoadSeg trace below.

Checked on the final build (fe7ed791; FS-UAE, emulator figures, `lean` measured in the same session):

- `make check` after every commit.
- `-fstack-usage` of every library function against `lean`: none larger; smaller: String's
  HandleEvent 344 -> 144, its dispatcher 104 -> 20, Draw 140 -> 104, GoActive/GoInactive 60 -> 40,
  Window's HandleRawkey 200 -> 160, DisplayWindow 196 -> 184, UpdateMenu 40 -> 28, WindowClose 52 ->
  48, Group's dispatcher 64 -> 40, its 1D/2D constraint helpers 108 -> 64 and 84 -> 60.
- stackrun (twice each, side by side, then swapped): MUI-Demo with its eight sub-windows 5,368 ->
  5,248, Virtual 2,676/2,400 -> 2,388/2,388 (`lean`'s varies between the two), Layout 2,268, Pages
  2,240, Slidorama 2,304 as `lean`. (On the build with the merged MinMax Layout once showed 2,312,
  then 2,268 in four more runs.)
- perfbench (68EC020, 15 repetitions, side by side, then swapped): create+dispose -3.9 / +0.2%,
  open+close -2.6 / -0.6%, redraw -0.3 / -0.3%, relayout -0.1 / -0.0%, list insert -1.7 / -0.7%,
  list active -3.6 / +0.2%, notify +0.1 / -0.2%, text set +0.2 / -0.1%: no batch slower beyond
  0.2%. (With the merged MinMax relayout was +0.8 / +0.6%, then +0.47 / +0.48%: taken back, above.
  Builds of the steps, five instances at once: Window's commits alone relayout as `lean`, the Group
  commits made it slower, and reversing the dispatcher, the layout merge or the constraint merge
  alone did not bring it back.)
- demopix: 18 of 27 pixel-identical with MUI 3.8 as before; every Zune window pixel-identical to
  `lean`'s, with the same sizes and positions, except Layout (it places its buttons at random).
- fullcheck: MUI-Demo with eight sub-windows and the 18 other demos open and close, the same lost
  figures as `lean` (608 / 200 / AppWindow 264), no alert; LoadSeg: 15 class files (Balance,
  Gauge, Scale, Register, Scrollgroup ...), no module (Z*.mui).
- MUI 3 group (36): all 36 behave as in the reference run (`listslim`'s last, whose Window, Group and
  String are `lean`'s), windows and sizes identical, SimpleMail windowless as always; memory in use on the
  second run identical (to 8 bytes), on the first run from boot 4.5 KB less (the smaller library).
  LoadSeg trace through all 36: only `lean`'s modules where `lean` loads them (Zpicture.mui in the
  NList and TextEditor demos, Zrequest.mui in MUIMine, NewsCoaster, RO, Archiver), no Zmui45.mui.
- MUI 4/5 group (24): the 21 programs of the reference run behave as there (mqttexplorer and
  mui5-embeddedimages exit as always), the three added since (Ticklish, the TabGroup demo, LumiZip)
  run; memory in use on the second run identical (to 48 bytes). YAM 2.10 showed its "Error
  messages" window (its theme PNGs through datatypes) in these runs without a LoadSeg trace too,
  with seven or eight instances running: load, not only the trace, brings it.
- The MUI 5 probes of `make check` run on the emulator (`mui5-*-probe`: string, string_input with
  the edit hook, textinput, marking, selection, layout, pointer, title, text, classes, data, menu,
  menu_input, panel): the same output as `lean` (data and string differ by object addresses only;
  the panel probe fails or passes depending on the load, on both, and passed on both run alone).
- `tests/lean/stringml.c` (three Multiline Strings, one marked, one active, and a placeholder):
  the window pixel-identical to `lean`'s, before and after a click into it.
- Memory, MUI-Demo cold, OS 3.1 + 4 MB fast (`m.sh`, two runs each, side by side): first program
  470,264 -> 466,368 bytes (-3,896, the smaller library), each further 204,512-204,576 as `lean`,
  first window 1.46-1.61 s against 1.54-1.60 s (eight instances running: within the noise).


## Toward the core: what the compiler and the link can still give (2026-11-11, phase 3)

Branch `core` (from `lean`). The three rounds before took the rarely used code out and rewrote the
four largest classes smaller; the file was 259,096 bytes against MUI 3.8's 166,412. This round
looked at the gap structurally before touching code: where the bytes of the stripped library are,
and what every compiler- and link-level lever gives, measured, not assumed. The result is small
(file 259,096 -> 257,712 bytes, -1,384) and the measurements say why the gap will not close that
way: it is the C code of the core classes.

**Where the file's bytes are** (68000 build, GCC 16.2, `hunktool info`, `objdump -r`): code hunk
242,428 bytes (of which ~9.2 KB are strings and ~2.1 KB pointer tables inside `.text`; this target
has no separate rodata), data 364, BSS 3,040, and 4,030 relocations at 4 bytes each = 16.1 KB:
2,272 into the code (1,178 `jsr` to functions in other files, 203 `lea` of functions, 101 `jmp`,
~700 addresses in tables and strings), 1,736 into BSS and 22 into data (1,562 of them `movea.l
_SysBase/_GfxBase/_IntuitionBase/...,a6`: 460 SysBase, 450 GfxBase, 288 IntuitionBase, 121
UtilityBase, 78 DOSBase). The AROS compatibility layer costs nothing: `AROS_LH*`, `AROS_UFH*` and
`BOOPSI_DISPATCHER` are plain function declarations with register arguments (`support_amigaos.h`),
`DoMethod`/`DoSuperMethodA` are libamiga's, `D()` is compiled out, lazylib is one compare per call.

**Measured and not taken:**

- **`-fbaserel`** (data through a4, as MUI 3.8's SAS/C build does). The 1,736 base and global
  loads lose their relocation and 2 bytes each: file 259,096 -> 253,588 (-5.5 KB, measured through a
  wrapper that turns the `lea _f,a0 / jsr (a0)` call sequence `-fbaserel` implies back into
  `jsr _f`, since `-fbaserel` sets PIC and `-fno-pic` cancels it). But the code hunk grows 242,428 ->
  244,204 (+1.8 KB): a4 is no longer a register, so functions under register pressure reload from
  the stack (Area's `Draw_handle_frame` 1,384 -> 1,604 bytes). On top of that every entry from
  outside (45 dispatchers, the hooks, the gates, the process entry) would need `__saveds`
  (`move.l a4,-(sp); jsr ___restore_a4; ...; move.l (sp)+,a4`: 14 bytes and ~60 cycles each, on
  every method of every dispatch chain). More memory, slower dispatch, less file: not taken.
- **`--relax`** (jsr to bsr by the linker): the m68k-amigaos linker changes nothing (byte-identical).
  `-mpcrel` needs 68020 for 32-bit displacements; on a 68000 pc-relative reaches 32 KB, the library
  is 242.
- **LTO.** Rebuilt properly: the library's objects are compiled with `-flto` and linked once with
  `-r -flinker-output=rel` into `core-lto.o`; the final link is an ordinary one, so the hunk
  symbols stay right (the earlier LTO=1 did the LTO at the final link, which the linker writes wrong
  symbols for, and it did not link at all once the module stubs were assembly: LTO made
  `zune_module_get/put` local; they are `externally_visible` now, as `builtinDraw` was). With
  `-fno-inline-functions-called-once` (the stack rule): **252,288 bytes (-6,808)**; with that
  inlining allowed 250,904 (and whole helpers inside the dispatchers); an LTO final link
  (localizing every function nothing outside references) only 536 bytes less than the relocatable
  one, so the -14 KB measured in the first round was the called-once inlining. Partitions make no
  difference (`-flto-partition=one`/`none`/balanced byte-identical). Two things stop it:
  the dispatchers' frames grow even so (estimated from the prologues of the symbol builds,
  `tools`: Notify's dispatcher 4 -> 36 bytes, Poplist 16 -> 68, Window 8 -> 24, Prop/Popobject
  4 -> 32; with `--param inline-unit-growth=0 --param max-inline-insns-auto=0` only Cycle +12,
  Scrollbar/Semaphore +8 and `builtinDraw` +12 remain, for 253,244 bytes), and **`make check`
  cannot run on an LTO build**: the vamos checks (`tests/check_*.py`) trap library functions by
  name (`_zune_window_message`, `zune_imspec_setup`, `zune_font_get`, `Group__MUIM_Layout`,
  `String__MUIM_ClearSelected`, ~60 of them) and LTO inlines some of them into their callers, so
  `check_native_init.py`'s `L_InitLib` runs past its traps into the fake bases (PC in unmapped
  memory after 200,000 cycles). It stays `LTO=1` off by default; the makefile keeps the working
  relocatable-link path and says why.
- **Compiler switches** (48 tried on the whole library, `/tmp/core/s/flagsweep.sh`, stripped file):
  none beyond 0.4 KB without a speed cost. Smaller: `-fipa-pta` -380 (taken, below),
  `-fno-tree-sra` -224, `-fno-ipa-cp-clone -fno-ipa-sra` -224, `-fno-if-conversion` -292,
  `-fno-optimize-sibling-calls` -292, `-fno-tree-loop-im` -216, `-fno-caller-saves` -92 (all
  of these take away an optimization that is also speed: not taken); larger: `-fno-inline` +5.0
  KB, `-fno-guess-branch-probability` +2.3 KB, `-fno-gcse` +1.7 KB, `-fno-ivopts` +1.6 KB,
  `-fno-jump-tables` +1.3 KB, `-fno-inline-functions-called-once` +1.4 KB, `-fno-ipa-icf` +540.
  Nothing: `-fomit-frame-pointer`, `-fno-align-*`, `-fno-tree-loop-distribute-patterns`,
  `-fmerge-all-constants`, `-fno-shrink-wrap`, `-freorder-blocks-algorithm=simple`,
  `-fno-inline-small-functions` (-28). Not in this GCC: `-mregparm`, `-mfastcall`,
  `-mshort-branch`; `-mrtd` is an internal compiler error. `-fconserve-stack` +92.
- **Dead code**: `-ffunction-sections` + `--gc-sections --print-gc-sections` on the library link
  (class table and gates linked, so what the class files and the LVOs reach stays) names 1,644
  bytes nothing calls; 1,060 of them removed (below), the rest are empty gate stubs and
  4-24-byte method stubs the dispatchers reach through tables.
- **Virtgroup as a file** (MUI 3.8 ships Virtgroup.mui): 492 bytes of code against a file's
  ~1.4 KB overhead, and every Scrollgroup loads it. Left in, as decided in class-split.md.

**Taken** (two commits, each building and passing `make check`):

| commit | what | library file |
|---|---|---|
| 097ef113 | Prop's three tiled-image helpers (called only from its AROS-only display hook, `#ifdef __AROS__` now covers them too), the two gradient `to_string` functions (only the debug `zune_imspec_to_string` under MYDEBUG used them), `ZuneLayoutObject`, `ZuneRedraw`, `zune_penspec_draw` (no caller anywhere: library, class files, modules, prefs, tools, checks) | 259,096 -> 258,036 |
| 6a8504fa | `-fipa-pta` in LIB_CFLAGS (whole-unit points-to analysis: fewer reloads, no code shape change; textengine -240, List -196); LTO=1 as the relocatable link above, off | -> 257,712 |

Per object (code bytes, `lean` -> `core`): prop 4,648 -> 3,924, textengine 10,544 -> 10,304, List
24,388 -> 24,192, mui_layoutobj 656 -> 448, penspec 1,248 -> 1,208, mui_redraw 1,404 -> 1,392,
Group 21,000 -> 21,052 (+52, ipa-pta's choice), String +4; Window, Area, Application and the rest
unchanged. Code hunk 242,428 -> 241,064 (-1,364). Class files: unchanged within 50 bytes.

**What this says about the 91 KB left.** Compiler and link together have at most ~8 KB
(LTO 6.8 + ipa-pta + dead code) and the LTO part fights the stack rule and the check harness.
Everything else is the C of the eleven core classes and the engines, all of it on MUI 3
programs' normal paths (List 24.2 KB, Window 24.4, Group 21.1, String 17.6, Area 16.6,
Application 16.0, text engine 10.3, vector images 8.2, frames 6.8, Configdata 6.6, Menuitem 5.0,
Cycle 4.8, Prop 3.9, Text 4.3). Toward 166 KB that is a 35% cut across them: the List round
reached 15%, Window/Group/String 3-9% with the same method. The next wins, in order of size and
certainty: (1) LTO with the check harness taught to run on it (mark the ~60 trapped functions
`noinline, noclone, used, externally_visible` through one header list generated from the checks,
and take the inline-growth params so the dispatchers' frames stay; -5.5 to -6.8 KB); (2) the
string gadget's direct key path for MUI 3 programs (every key goes through MUI 5's Textinput
methods, 2.3 KB; a rewrite of the editing); (3) Area (16.6 KB) and Application (16.0 KB) with the
List round's method (per-function sizes, duplicated paths, MUI 4/5-only parts into Zmui45.mui);
(4) the 16 KB of relocations only go with `-fbaserel`, which costs memory and dispatch time here;
(5) the ARexx command table and help text (~1 KB of strings, Application) into a module if the
trace allows (AmIRC and IBrowse use ARexx at start).

Checked on the final build (4ff62a77; FS-UAE, emulator figures, `lean` built in the same session
from ac762c55 as /tmp/core/base):

- `make check` after every commit (the dead code, the build change, the per-file flag).
- `-fstack-usage` of all 934 library functions, `lean`'s flags against `core`'s
  (`/tmp/core/s/sucmp.sh`): none larger; List's Draw 132 -> 124, zune_text_new 288 -> 272. (The
  first build had `-fipa-pta` everywhere: Group's Layout 128 -> 136; that is the per-file
  exception.)
- stackrun, side by side: MUI-Demo with its eight sub-windows 5,248 bytes, Layout 2,268, Virtual
  2,388, Pages 2,240, Slidorama 2,304 on both.
- perfbench (68EC020, 15 repetitions, side by side, then swapped; this perfbench has no "list
  active" batch): create+dispose +0.8 / -0.7%, open+close -0.2 / +0.2%, redraw +0.1 / -0.2%,
  relayout +0.0 / -0.2%, list insert -0.6 / +0.2%, notify -0.2 / +0.2%, text set +0.1 / -0.1%;
  `lean` against itself on the two instances differed by up to 0.7%: nothing slower beyond that.
- fullcheck: MUI-Demo with eight sub-windows and the 18 other demos open and close, lost 608 /
  200 / AppWindow 264, no alert, as `lean`'s documented figures (the `lean` instance started
  beside it froze in FS-UAE after MUI-Demo with ten instances running and was not rerun).
- demopix: 18 of 27 pixel-identical with MUI 3.8 (the same 18); the 27 Zune windows against
  `lean`'s shots from the same session: 26 identical, Layout differs (its buttons are random).
- MUI 3 group (36, two halves): half 1: 17 of 18 ok, SimpleMail windowless and reset at quit as always in FS-UAE (35 of 36 as every round); half 2: all 18 ok, windows identical to the run
  before the per-file flag.
- MUI 4/5 group (24): 22 of 24 ok, mqttexplorer and mui5-embeddedimages exit as they do every run. (A first run without the plugins built next to the library
  had the MUI 5 demos that need them exit: the suite takes `Libs/MUI` from the build; build
  `core prefs plugins` before `suite.sh`.)
- No module or class file changed hands: nothing moved into or out of `LIBS:Zune/`, so which
  files a MUI 3 program loads is as on `lean` (its LoadSeg trace, the two rounds above); the
  class files are within 50 bytes of `lean`'s.


## LTO, done right, and why it stays off (2026-11-11, phase 3)

Branch `lto` (from `lean`). The round before measured LTO at -5.5 to -6.8 KB and left it off
because the vamos checks could not run on it and the dispatchers' frames grew. This round made
`make check` run on an LTO build, measured every function's frame on it, and found that the
bytes LTO gives *are* the frame growth: LTO stays off. The shipped library (LTO=0) is byte for
byte `lean`'s (257,660 bytes with `LDFLAGS=-s`; `strip --strip-all` gives 258,268 for the same
file, the figure the table below uses for all builds).

**What was wrong before.** The "relocatable LTO link" (`-r -flinker-output=rel`) of the round
before did not compile anything: `rel` means "merge the GIMPLE for a later LTO link" (`nm` on
its output says "plugin needed to handle lto object"), so the real LTO happened in the final
link after all, with the symbol-hunk damage the round had blamed on a final-link LTO.
`nolto-rel` does compile, but it must keep every exported symbol, and then LTO has nothing to
work with: 258,876 bytes, 608 more than `lean`. The library is linked with `-flto` in its final
link now. What that link does to the symbol hunk is harmless and understood: every symbol the
link made local is still listed, all at one address at the end of the code (the plugin's
placeholder), and the names the checks use are kept global, so theirs are right.

**`make check` on an LTO build.** The checks trap and call library functions by name; LTO inlines
a function into its callers or makes it local, and a trap on it is never reached (or the
address is the placeholder). Now:

- `tests/symbols.py` gives every check its symbol table and records each name looked up;
  `tests/trapped-symbols.txt` (315 names: 136 functions, the 85 class descriptors, the
  library bases, and names that live in class files, the prefs program or libnix) is written by
  `make trapped-list` from a run of the checks on an LTO=0 build, and a check that looks up a
  name the list lacks fails and says so, so the list cannot go stale unnoticed. The class walk
  in `check_class_lifetime.py` looks the descriptors up by name for that reason.
- `gcc/trapped.py` turns the list into `$(BUILD)/trapped.h`, included (`-include`) after
  `clib/muimaster_protos.h` in every LTO compile: for each name defined in the library's
  sources a declaration with `noinline, noclone, no_icf, used, externally_visible` (functions)
  or `externally_visible` (data). A declaration without a prototype, `TYPE name();`, needs only
  the return type, read from the definition line (or the AROS_LH*/BOOPSI_DISPATCHER macros'
  arguments), and is compatible with any definition whose parameters are int or wider (C17
  6.7.6.3p15); where a parameter is narrower (BOOL, UWORD, TEXT) or the function is variadic
  the parameter list is copied, the library's own struct typedefs (ZText) written as their tags,
  and each struct tag forward-declared. The module files' `#include "../x.c"` with their
  `#define name zmod_name` renames are followed, so `zmod_load_custom_frame` is found in
  datatypescache.c. Data (`const struct __MUIBuiltinClass _MUI_Area_desc = ...`,
  `struct DosLibrary *DOSBase;`) becomes an `extern` with the tag forward-declared. The
  compiler reports any declaration that does not match its definition: that is how locale.h's
  `VOID Locale_Initialize(VOID)` against the definition's `BOOL` was found (fixed; a plain build
  never sees both in one unit).
- `modules.c` stays a plain object: its ZMC stubs are top-level asm, which an LTO object shows
  to no `nm`, and `gcc/classfiles.py` builds the class files' jump table from the objects'
  symbols (that was the `Zmenu.mui: undefined reference to dt_load_picture`).
- `--param` options are recorded per object at compile time; given only at the link they
  change nothing (`LTO_PARAMS` goes into the compile).

With that, `make check` passes on `LTO=1` (all checks, including the check-builtin build with
every class inside).

**The frames, measured.** `-fstack-usage` does write `.su` files for an LTO link: run the link
from a directory with `-save-temps`, and `muimaster.library.ltransN.ltrans.su` appear there
with every function, local ones too (the round before concluded it did not and estimated from
prologues). Compared by name against `lean`'s `.su` of all objects (clone suffixes stripped,
the largest of a name counts; scripts in `/tmp/lto/s/` this session: `ltosu.sh`, `sucmp.py`):

| build (`strip --strip-all`) | bytes | against `lean` | frames larger than `lean`'s |
|---|---:|---:|---|
| `lean` | 258,268 | | |
| LTO, `-fno-inline-functions-called-once`, trapped list only | 253,516 | -4,752 | 60: Aboutmui's dispatcher 16 -> 136, Poplist 16 -> 124, Listview 84, Slider and Scrollbutton 72, Prop and Popobject 64, Popstring, Notify, Rectangle, Radio, Common 52-60, ten more dispatchers; Text's OM_SET 76 -> 168, area_draw_parent_background 60 -> 104, Group's Layout1D/2D 64 -> 100 / 60 -> 92, Image's Draw +24, zune_imspec_setup/draw +16/+12 |
| + `--param inline-unit-growth=0 --param max-inline-insns-auto=0` (at compile) | 254,616 | -3,652 | the same dispatchers |
| + the methods out of line (`LTO_KEEP`, every `Class__OM_*`/`Class__MUIM_*`) | 257,452 | -816 | 40: Text's OM_SET +92, area_draw_parent_background +44, Layout1D/2D +36/+32, Image's Draw +24, Window's dispatcher +16, ... and 25 of +4 to +8 |
| every function visible, `lean`'s own called-once inlining | 257,080 | -1,188 | 28: Group's Layout 128 -> 136 (every nesting level), MUI_LayoutObj +12, external_load +12, 20 of +4 |
| `nolto-rel` (keeps every symbol) | 258,876 | +608 | |

Why the dispatchers: with LTO a method its dispatcher alone calls is local and called once, and
GCC inlines it whenever that removes the out-of-line copy (a size win at -Os that no
`--param` and not `-fno-inline-functions-called-once` prevents; `optimize("no-inline")` on the
dispatcher does not either). The dispatcher's frame then becomes that method's, and every
other method of the class, and the superclass path, carries it. That inlining is where LTO's
bytes are: with the methods kept out of line 3.9 KB of the 4.7 come back, and the rest of the
growth (+4 in twenty leaf functions, Group's Layout +8) is the cross-file inlining of small
helpers and the IPA register effects, which are the remaining 0.8-1.2 KB. With `LDFLAGS=-s` as
the release builds, the methods-out-of-line LTO library is 257,452 bytes against `lean`'s
257,660: 208 bytes. Under the rules (no frame larger, stack not deeper) there is nothing to
take. The LTO=1 path is kept, documented in the makefile with its knobs (`LTO_ONCE`,
`LTO_PARAMS`, `LTO_KEEP`), so the next measurement starts from a build that checks.

**Checked on the final build** (commits 6e24b55a, 64b2f770; FS-UAE, emulator figures):

- `make check` on LTO=0 and on LTO=1 (every check, both libraries, the check-builtin build).
- The LTO=0 library stripped is byte-identical to `lean`'s (`cmp`), so its speed, stack,
  demopix, suite and fullcheck figures are `lean`'s ("Toward the core" above) by construction.
- The LTO=1 library (methods out of line, stripped, with its class files and plugins), as a
  smoke test of the path, not as a release: stackrun MUI-Demo with its eight sub-windows
  **5,348 bytes against `lean`'s 5,248** (the +4..+92 frames add up on the deepest path: the
  stack rule fails on the real program too), Layout 2,192 (2,268), Virtual 2,340 (2,388), Pages
  2,164 (2,240), Slidorama 2,228 (2,304); fullcheck: MUI-Demo with its eight sub-windows opens
  and closes, the 18 other demos too, lost 608 / 200 / AppWindow 264 as `lean`, no alert: the LTO path works, it just does not pay.

## String's keys edit directly for MUI 3.8; the Textinput methods in Zmui45.mui (2026-11-11, phase 3)

Branch `strkey` (from `lean` at f4534771). The first item "Left open" named after the
compiler and link rounds: String's key input went through MUI 5's Textinput methods for every
program. Each key: HandleEvent -> String_KeyToTextinput -> Ti_Call -> DoMethod -> the dispatcher
-> String_Textinput (2,254 bytes) -> String_HandleVanillakey (1,042) or String_CursorKey (414),
with Ti_Done collecting what to redraw. A MUI 3 program has nothing to catch there (the
MUIM_Textinput_* IDs are MUI 4's), so it paid a method dispatch per key, and the library carried
the MUI 5-only operations (word and line deletes, mark all, toggle case, increment, insert and
append, files, next gadget) for it.

Now (commit 2980f001):

- **One editing function, `String_Edit(cl, obj, data, op, arg)`**: an `SE_*` operation
  (string_private.h: the cursor movements are the MUIKEY values 2-13, then the character,
  Backspace and Shift-Backspace, Del and Shift-Del, copy, cut, paste, and "eaten, nothing")
  on the buffer, the cursor and the mark, answering TIP_EDITED (the contents changed,
  MSDF_CHANGED set) and TIP_UPDATE (a redraw is due). It is HandleVanillakey, CursorKey and the
  tail of String_Textinput folded into one switch with the same results; the caller notifies
  and redraws as before.
- **A program that gets MUI 3.8 calls it straight from HandleEvent** (`String_Key`: the flag
  MSDF_DIRECT59 lines identical on `lean` and the branch (the 45 steps' contents, cursors and notification counts)., set at MUIM_Setup from the application's identity, "Each program gets the
  MUI it asked for" above), and Return acknowledges directly (`String_Acknowledge`) instead of
  through MUIM_Textinput_Acknowledge. The key-to-operation mapping (`String_KeyOp`) is what
  MUI 5's was: Amiga-C/X/V/Z, Ctrl-U/K/X/A/Z, Shift with Backspace and Del, Return as a newline
  in a Multiline String.
- **A program that gets MUI 4/5 has its keys sent as the Textinput methods as before** (`String_Key`
  -> `ti_methods[op]` -> DoMethod with MSDF_INEVENT, so a subclass sees them: the textinput
  probe logs them), and **the methods themselves are in Zmui45.mui** (`zune_string_textinput`,
  mui45.c): what they share with the keys goes back into the library's `String_Edit` through a
  table of the library's editing functions the dispatcher hands over (`struct ZuneStringOps`:
  edit, kill the mark, delete, insert, word bounds, freeze the mark, clipboard write,
  acknowledge); the MUI 5-only ones edit through the same table. The dispatcher reaches the
  module through a three-argument stub (`String_Textinput45`) so its frame stays 20 bytes (the
  fourth argument made it 24). Without the module (not installed, no memory) a Textinput method
  does nothing and answers 0; keys still edit for MUI 3.8 programs, and for MUI 4/5 programs
  the Ti_Call path then edits nothing (the module is loaded with the first key or method).
- The context menu's Cut, Copy and Paste go through `String_Edit` too (Copy leaves the cursor
  where it is now, as Amiga-C does; it jumped to the mark's end).

Found on the way: HandleVanillakey opened the locale for every character typed
(`OpenLocale(NULL)` for `IsPrint`) and closed it only when nothing was added, so each typed
character left the default locale's use count one higher; now ASCII (32-126) needs no locale
and the rest closes it on every path. Amiga-V reported an edit (a notification) even with an
empty clipboard; it reports one when something was pasted or a mark removed (the context
menu's Paste always did).

**String's code 17,580 -> 15,772 bytes (-1,808, -10.3%)**, Zmui45.mui 4,568 -> 6,552 bytes
(stripped). Library file (stripped) 258,268 -> 256,424 bytes (-1,844). Per function (bytes):
HandleEvent 2,920 -> 2,834, String_Edit 1,634 against String_Textinput + HandleVanillakey +
CursorKey + Ti_* 3,970; the module's method 1,282 with its table of 21 methods (126).

Stack: `-fstack-usage` of every library function against `lean`: none larger (ContextChoice 48
-> 44); String_Edit's frame 52, String_Key 24, String_Acknowledge 64; the module's method 72
(its number helper and file reader out of line, 100 and 36). A key in a MUI 3.8 program is now
HandleEvent 144 -> String_Key 24 -> String_Edit 52 against HandleEvent 144 -> Ti_Call 20 ->
DoMethod -> dispatcher 20 -> String_Textinput 104 -> HandleVanillakey 60 before; in a MUI 4/5
program dispatcher 20 -> stub -> modcall 28 -> module 72 -> String_Edit 52 against dispatcher
20 -> String_Textinput 104 -> HandleVanillakey 60: about the same.

**tests/lean/strkeys.c**: the same 45 keystroke steps into nine Strings (plain, Accept, Reject,
Integer, Secret, MaxLen 6, AdvanceOnCR, an edit hook) through input.device on any
muimaster.library, each step's contents, cursor and notification counts printed. Run on `lean`
(the Textinput-method path), this branch and MUI 3.8 at once (a1200-31 twice, a1200-31-mui38):
**`lean` and `strkey` identical in every step**; MUI 3.8 the same except what Zune adds
(Ctrl-cursor moves a word, MUI 3.8 one character; Amiga-C/X/V use the clipboard, MUI 3.8 types
the letter and Amiga-X clears; Alt marks, MUI 3.8 has no marks) -- Accept, Reject, the integer
(742 after Backspace and 7), the secret, MaxLen, AdvanceOnCR (the next String becomes active)
and the edit hook (called 5 times for ab, Backspace, Left, Return) are the same on all three.
Its pointer part does not reach the gadget on either library (input.device takes the events
differently); the mouse marking is tested by the marking probe (below) instead. perfbench has a
"string keys x100" batch now (60 characters and 40 Backspaces as the window hands them to the
active String, each redrawn).

Checked on the final build (2980f001 + docs; FS-UAE, emulator figures, `lean` = the branch
point f4534771 measured in the same session):

- `make check` after the commit (b1 and b2 builds).
- `-fstack-usage` of every library function against `lean`: none larger (above).
- **tests/lean/strkeys.c**: 45 steps (keys; the pointer steps print the unchanged contents on
  every library) identical on `lean` and the branch; MUI 3.8 as described above.
- perfbench (68EC020, 15 repetitions, `lean` and the branch side by side, then swapped):
  **string keys x100 -5.9% / -5.8%** (the direct path); create+dispose -2.3 / +0.5%, open+close
  -0.2 / -1.0%, redraw +0.0 / +0.0%, relayout -0.1 / -0.0%, list insert -1.8 / -0.1%, list
  active -3.2 / -0.4%, notify +0.1 / +0.0%, text set +0.0 / -0.4%: nothing slower beyond the
  spread of two instances (eight instances were running).
- MUI 3 group (36, in two halves with the LoadSeg trace): **36 behave as in the reference run**
  (`slim2`'s final, whose String is `lean`'s; suite-compare: "18 behave the same, 0 differ" for
  each half), windows and sizes identical, SimpleMail windowless as always; memory in use on the
  second run identical except InstallerNG (713,104 against 729,504, its own variation) and
  ViewCSV (+480), on the first run from boot 2.5 KB less everywhere (the smaller library). The
  trace shows **no Zmui45.mui in any MUI 3 program**: only Zpicture.mui (2) and Zrequest.mui (4)
  where `lean` loads them. (The first run of the first half fell over at NList-Demo's menu step
  under the load of twelve instances, a script variable; rerun alone: all 18.)
- MUI 4/5 group (24): **all 24 behave as in the reference run** (suite-compare: "24 behave the same, 0
  differ"; mqttexplorer and mui5-embeddedimages exit as always), memory in use on the second run
  identical to within 24 bytes (AmigaGPT, the gifanim demo).
- fullcheck (with the trace): MUI-Demo with its eight sub-windows and the 18 other demos open
  and close, lost 608 / 200 as `lean`, no alert, the same windows at the same places; modules:
  15 class files (Gauge, Scale, Floattext, Dirlist, Volumelist, Scrollgroup, Register, Poppen,
  Popasl, Pendisplay, Numericbutton, Levelmeter, Knob, Boopsi, Balance), no module (Z*.mui), as
  `lean`.
- demopix: **18 of 27 pixel-identical with MUI 3.8** as before (the same 18); every Zune window
  pixel-identical to `slim2`'s final run except Layout (random button placement): 26 of 27
  screens, MUIDemo-Strings among them.
- The MUI 5 probes on the emulator (a1200-31): string, string_input (13 hook calls), marking,
  selection, data, menu, pointer, text, title PASS; their output identical to `lean`'s run (string and data differ by object addresses only;
  classes and textinput fail the same way on both: Calendar.mcc etc. and Textinput.mcc are not
  installed; menu_input rc=20 on both; panel failed on the branch under the load of twelve
  instances and passed on `lean` alone, as the README notes it depends on the load).
- tests/lean/stringml.c (three Multiline Strings and a placeholder, version 19 = MUI 3.8
  identity, so its multiline keys take the direct path): the window pixel-identical to `lean`'s (on the same session's base build), before
  and after the click into the first one, and the same printed cursor position.
- stackrun (twice each, side by side, then swapped): MUI-Demo with its eight sub-windows 5,248 on both and both times,
  Layout 2,268, Virtual 2,388 (`lean` 2,384 once, as its own variation before), Pages 2,240,
  Slidorama 2,304: as `lean`.


## Area and Application: the dispatcher picks the method, the big buffers off the frames (2026-11-11, phase 3)

Branch `areaapp` (from `lean` at f41e5783). The "Left open" item after String's keys: Area
(16,560 bytes of code, every object's base class) and Application (16,052) still had every
method inlined into the dispatcher (Area's 9,648 bytes with a 132-byte frame, Application's
5,050 with 140), the pattern the List, Window, Group and String rounds replaced with a dispatcher
that picks the method and makes one call. Area's frame is paid on every method of every object,
and at every nesting level of a window's Draw, Layout, AskMinMax, Setup and Show (Group's
methods reach Area's through DoSuperMethod); Application's Load and Save carried a 1 KB file
name each (frames 1,080 and 1,088), its OM_NEW a port name buffer and the commodities broker
(336), its OM_DISPOSE a file name (328).

| commit | what | code |
|---|---|---|
| 95caaab8 | Application: the dispatcher picks the method (frame 140 -> 28); `MUIM_Application_Load` and `Save`, mirror copies, one function with a 280-byte buffer (frames 1,080 / 1,088 -> 344; ENV(ARC):MUI/<base>.cfg, the old ENV(ARC):Zune name still read, the MUI drawer made for Save); the Dataspace's Import/Export on every window through one helper, which CheckRefresh uses too, and `app_windows()` for the eight loops over the windows; OM_NEW's port name and single-task check (`app_make_base`) and its broker (`app_make_broker`) out of line (frame 336 -> 88); OM_DISPOSE's position saving (`app_save_positions`) out of line (328 -> 56) | 16,052 -> 16,044 |
| cf86c5a7 | Area: the dispatcher picks the method; eleven tiny methods (GoActive, DragBegin, CreateShortHelp, FindAreaObject, DeleteBubble, DrawBackground, ContextMenuBuild/Choice, CreateBubble, Relayout, DrawParentBackground) stay inlined, which costs no frame: 132 -> 28. The event handler's events changed through one function (`area_events`: remove, set, add; written out seven times), the repeat timer stopped through one (`area_stop_timer`, three times), the active-object outline's four strips and the drop outline's four edge rectangles in loops | 16,560 -> 17,392 -> 16,964 |
| 556a0ada | Area: the frame title's 3D shadow copy and the outline's four shine copies (eight Move/Text pairs) one loop over a table of offsets, in a function of its own so that `Area_Draw_handle_frame`'s frame stays 176 (inline it was 180); OM_SET's MUIA_ControlChar and MUIA_CycleChain re-registered through one function (`area_rechar`) | -> 16,776 |

| 74ed167d | Area: the hot methods (Draw, AskMinMax, Setup, Cleanup, Show, Hide, HandleEvent) stay inlined in the dispatcher: no extra call on the paths every object takes at every nesting level, and their prologues and INST_DATA loads gone again; the dispatcher's frame 28 -> 84 (what the biggest of them needs; lean's 132). Out of line stay the rare and big ones (OM_NEW/SET/GET, the drag methods, the background drawing, the bubbles, Timer, the frame queries) | -> 16,600 |

**Area 16,560 -> 16,600 bytes of code (+40), Application 16,052 -> 16,044 (-8)**; library
file (stripped) 256,424 -> 256,316 (-108). Zmui45.mui unchanged (6,552).

**Not smaller, and why.** Out of line, Area's 36 methods cost their prologues, epilogues and
their own `INST_DATA` loads: +832 bytes with everything out of line (dispatcher frame 20), won
back in part by the merges above. The tiny methods inlined cost nothing on the frame (28 with
eleven); each further one did: 32 with three frameless methods more, 40 with Import and Export,
48 with OM_DISPOSE, 52 with Hide, Show and QueryFrameCharacteristics. The first full build (the
eleven tiny ones inlined, Area 16,776) showed perfbench's redraw and relayout +0.2-0.4% in both
directions under a load of 17-19, the extra call on every Draw, AskMinMax and Setup of every
object; so the hot methods are inlined too (74ed167d): frame 84, no call, and the bytes back. Tried and taken back: the dispatcher as 16-bit switches on the ID's
lower word after a switch on the upper one (every ID the class answers has 0x8042, 0x9042 or 0
there): GCC's m68k backend widens a switch on a UWORD back to 32-bit compares (`andil #65535`
then `cmpil`), 836 -> 972 bytes. What is left in Area is code every program runs (per function:
OM_SET 1,566, HandleEvent 1,504, OM_NEW 1,350, the background and frame drawing 1,162 and
778, OM_GET 1,108, the dispatcher's compare tree with its eleven inlined methods 1,012). An
OM_GET table would be smaller but slower on every get (not done, as the List round said).

**MUI 4/5-only paths.** Area has none left in the library: its MUI 4/5 attributes
(MUIA_FrameVisible, MUIA_FrameDynamic) have been in Zmui45.mui since `slim2`, and a program that
gets MUI 3.8 skips even the call. Application's non-3.8 parts are MUI 4's
MUIM_Application_Execute/Run (an input loop, 82 bytes) and Zune's own window-position
attributes (which Window and the Configdata use for every program): nothing worth a module
load. So no new module path this round, and the LoadSeg trace below shows, as before, no
Zmui45.mui in any MUI 3 program.

Checked on the final build (74ed167d + the suite script fix 0003043d; FS-UAE, emulator figures, `lean` = the branch point
f41e5783 built in the same session):

- `make check` after every commit (the LTO check build too).
- `-fstack-usage` of every library function against `lean`: none larger; smaller: Application's
  dispatcher 140 -> 28, OM_NEW 336 -> 88, OM_DISPOSE 328 -> 56, Load/Save 1,080/1,088 -> 344
  (one function); Area's dispatcher 132 -> 84 (with Draw, AskMinMax, Setup, Cleanup, Show, Hide,
  HandleEvent and the eleven tiny methods inlined), the others as their own functions now
  (OM_SET 72, OM_GET 44, OM_NEW 40, GoInactive 68, DrawBackgroundBuffered 88, CreateDragImage 184
  as before), area_draw_title 44 under Area_Draw_handle_frame's unchanged 176.
- perfbench (68EC020, 15 repetitions, `lean` and the branch side by side, then swapped, eight
  instances running, load 14-19): **redraw +0.0 / +0.0%, relayout +0.0 / -0.0%**, notify +0.0 /
  -0.0%, open+close -0.3 / -0.9%, create+dispose +1.7 / +0.2%, list insert +0.9 / -0.6%, list
  active +1.6 / -0.1%, text set +0.5 / +0.4%, string keys +0.2 / +0.4%: the batches that move
  move both ways but text set and string keys (+0.4-0.5%, 1,000 ticks of 260,000 over 100
  sets; neither touches what changed: a Text's set redraws through Area's Draw, inlined as
  before). The first full build, with the hot methods out of line, had redraw +0.2 / +0.4% and
  relayout +0.4 / +0.3% in both directions: that was the extra call, and why 74ed167d exists.
- fullcheck (with the LoadSeg trace): MUI-Demo with its eight sub-windows and the 18 other
  demos open and close, the same windows at the same places and sizes, lost 200 / AppWindow 264
  as `lean`, no alert; the result file identical to `strkey`'s final run but for the path of
  the demos; modules: 15 class files (Gauge, Scale, Floattext, Dirlist, Volumelist,
  Scrollgroup, Register, Poppen, Popasl, Pendisplay, Numericbutton, Levelmeter, Knob, Boopsi,
  Balance), no module (Z*.mui), as `lean`.
- demopix: **18 of 27 pixel-identical with MUI 3.8** as before (the same 18); every Zune window
  pixel-identical to `strkey`'s final run except Layout (random button placement) and
  InputHandler (its counter; the compare lists both as not comparable): 25 of 27.
- MUI 3 group (36, in two halves with the LoadSeg trace): **36 behave as in the reference run** (`strkey`'s final, whose Area and Application are `lean`'s; suite-compare: "18 behave the same, 0 differ" for each half), windows and sizes identical, SimpleMail windowless as always; memory in use on the second run identical in every program, on the first run from boot +32 bytes everywhere (InstallerNG 752,912 -> 769,312, its own variation as always). The trace shows
  **no Zmui45.mui in any MUI 3 program**: only Zpicture.mui (2, the NList and TextEditor
  demos) and Zrequest.mui (3: MUIMine, NewsCoaster, RO/Archiver) where `lean` loads them.
- MUI 4/5 group (24): **all 24 behave as in the reference run** (suite-compare: "24 behave the same, 0 differ"; mqttexplorer and mui5-embeddedimages exit as always), memory in use on the second run identical to within 24 bytes (the gifanim demo).
- stackrun (twice each, side by side, then swapped): MUI-Demo with its eight sub-windows **5,248 -> 5,196** (both times), Virtual **2,452 / 2,388 -> 2,212** (`lean`'s own figure varies, 2,384-2,676 in the rounds before; the branch's the same both times), Layout 2,268, Pages 2,240, Slidorama 2,304 as `lean`: the smaller Area and Application frames on the nested paths.
- tests/lean/strkeys.c (45 steps into nine Strings): 59 lines identical on `lean` and the branch (the 45 steps' contents, cursors and notification counts).
- Found on the way: the suite's menu step died on an unbound variable when C:menupos answered
  "failed" (the window gone under load); only numbers are a position now (0003043d).


## Testing on Amiberry (2026-11-11)

Branch `amiberry`. Our partner trusts Amiberry (8.5, `/usr/bin/amiberry`) more than FS-UAE, and
FS-UAE had given the suite false alarms (IBrowse's frozen second quit, AmTelnet's and ViewCSV's
resets, YAM 2.10 stalls, SimpleMail's missing window). The whole test bed now runs on Amiberry
headless, FS-UAE stays selectable.

**The runner**: `tests/lean/scripts/amiberry-test` takes `amiga-test`'s commands and options
(`start | stop | status | dir | reset | env`, `--as --port --label --fresh --wasabid --window
--cpu 030 --config 'key = value' --rtg [MB]`) and boots the same copies in `~/.cache/amiga-test/NAME`
in Amiberry with no window on any display (SDL offscreen, no DISPLAY), one systemd user scope per
instance (2 GB at most), its own runtime folder for Amiberry's IPC socket (one socket per
`XDG_RUNTIME_DIR`, at most 11 instances otherwise), the Unix x bit given to every file without a
`.uaem` (Amiberry maps it to the Amiga e bit, FS-UAE ignores it), a scope kill at `stop` (Amiberry
ignores SIGTERM), the FS-UAE config keys of the scripts translated to `.uae` ones. `scripts/emu.sh`,
sourced by every script that boots a machine, sends `amiga-test` to it (`EMU=amiberry`, the
default) or to FS-UAE's `amiga-test` (`EMU=fsuae`); `demopix.sh --names PREFIX` names its
instances. Verified: a stop and start is a fresh boot (a RAM: marker gone), 2 s from start to
wasabid (FS-UAE: 15-20 s), nothing on the desktop.

**Capacity** (16 cores, 30 GB; `/tmp/amiberry/capacity.sh`): one instance is one core at 100%
(`cpu_speed=max`) and about 220 MB. Twelve instances of the MUI 3.8 machine started at once all
had wasabid in 2.5 s and all opened MUI-Demo within a second of a 3 s settle after the Workbench
(load 15 with three suite runs beside them); sixteen at once the same (MUI-Demo within 1.3 s,
3.5 GB in all, load 16). Seven suite and demopix runs side by side gave load 7. So the cores are
the limit, not memory: up to about 12 at once with room for the rest of the PC. A `wasabi run`
sent the moment the Workbench window appears was lost under that load: settle 2-3 s first (the
suite's `boot()` does). One MUI 3 program of the final run (TheBar demo3) was "frozen" while
16 capacity instances ran beside it and fine when run again alone: keep the load sane.

**Baselines on Amiberry** (the final library of the branch; details and the result folders in
tests/lean/real-programs.md): MUI 3 group **35 of 36 as on MUI 3.8** (MultiRen's quit as always);
MUI 4/5 group against MUI 5 the known window-size differences, EmbeddedImages and Pointers now as
MUI 5 (below); demopix **18 of 27 pixel-identical with MUI 3.8**, 25 comparable, as on FS-UAE, in
2 minutes; fullcheck: MUI-Demo with its eight sub-windows and the 18 demos open and close, lost
608 / 200 / AppWindow 264, as on FS-UAE; `make check` passes. **stackrun on Amiberry is not a
measurement**: MUI-Demo 5,196 and Virtual 2,212 both runs (as `areaapp`'s FS-UAE figures), but
Layout 2,268 / 536, Pages 508 / 2,240 and Slidorama 2,304 / 1,320 from one run to the next: the
probe reads the demo before it has drawn at this speed. Stack figures stay FS-UAE's
(`EMU=fsuae stackrun.sh`).

**FS-UAE's oddities, sorted** (OpenMUI, MUI 3.8 and MUI 5 each run on both emulators):

| seen on FS-UAE | on Amiberry | so |
|---|---|---|
| IBrowse 2.5.9 and 3.0a frozen at the second quit (OpenMUI) | clean, -64 bytes | FS-UAE's (its heap corruption, known) |
| AmTelnet's resets at the second quit; "exited" at start on Amiberry's drive | from RAM: ok, -8,192 on MUI 3.8 | FS-UAE's; Amiberry's host drive cannot start it (`RAMRUN`) |
| ViewCSV's reset at the second quit (MUI 3.8) | ok | FS-UAE's |
| YAM 2.5 frozen at the second quit (MUI 3.8) | ok, +58,096 | FS-UAE's |
| MUI 5's Clock demo "nowindow,busy", EmbeddedImages "exited" (MUI 5) | both open | FS-UAE's |
| SimpleMail never opening its window (all three) | opens within 5 s on both, both MUIs | the suite's: `wasabi ps` cuts the task name, fixed; its quit resets the machine on both |
| YAM 2.10 stalls, "Error messages" window not closing (OpenMUI) | the same, and the same on MUI 3.8 | YAM's modal request underneath; the hook answers it, YAM quits now |
| MQTTExplorer exits at once (all) | the same | the program's |
| mui5-embeddedimages "exited" on OpenMUI | no window: OpenMUI's, fixed below | OpenMUI's |
| TabGroup freeze under load | not seen in any run of this round | load-dependent, open |
| InstallerNG ok | **freezes the whole Amiga at its start, OpenMUI and MUI 3.8 alike** | Amiberry's (with and without FPU, `cpu_compatible`, `cpu_speed=real`; the 68000 build resets instead); run it with `EMU=fsuae` |

**OpenMUI's fault, fixed**: a window larger than the screen went into MUI 5's scrollable group
only for a program that gets MUI 5; MUI 5's own EmbeddedImages and Pointers demos ask for
muimaster version 20 (MUI 4 under Automatic) and open scrollable on real MUI 5, so the fallback
is for MUI 4 and 5 now (never MUI 3.8: the condition for them is the one it was, in the same
branch of the fitting loop, no new code on their path). EmbeddedImages opens 640x256 as on MUI 5
(it waited for ever without a window before), Pointers 640x246 (MUI 5: 640x256; was 364x248).
Against the FS-UAE run of the same library the MUI 4/5 group is otherwise 22 of 24 the same (YAM
2.10 and IBrowse 3.0a the two, both for the better).

**RTG**: `amiberry-test --rtg` gives the uaegfx Zorro III board and `scripts/rtg-setup.sh` installs
Picasso96 3.6.3 for it by hand (the libraries, the monitor with its tool type set on the Amiga by
tests/lean/settt.c, the settings with the board name, screenmode.prefs): Picasso96 sees the board
(CheckBoards: "UAE, 16 MB", rtg.library 43.787), **but headless Amiberry offers one 320x200 mode**
(8/16/24 bit): its Picasso96 mode list comes from the host display's modes, and with SDL's
offscreen or dummy driver there is none; `gfx_width/height_fullscreen` adds nothing. An RTG
Workbench stays FS-UAE's (rtgfix) until a round with a display.

Knowledge: ~/Projects/Knowledge/amiga/amiberry-headless.md (updated from
/tmp/amiberry/knowledge-amiberry-headless.md).

## One library: zunemaster.library gone (2026-11-11)

Branch `onelib`. Our partner's decision: OpenMUI ships one library,
`muimaster.library`. `zunemaster.library` was the same library built and
installed under a second name, from Zune's OS4 days, so that Zune's prefs
could run beside a real MUI. OpenMUI prefs opened it first, so prefs
beside a running program loaded a second copy of the whole library; the
installer has its own switch between OpenMUI and a real MUI
(OpenMUISwitch), so nothing needs the second name.

- **The library:** `zunemaster_lib.c` (LibInit, Open/Close/Expunge, the
  reserved vector prefs calls, MUI 3.8's private slots) is the library's
  own init, now `muimaster_lib.c` with the name fixed; the SFD is
  `muimaster_lib.sfd`. The OS4 and SAS/C files for zunemaster (smakefile,
  makefile.aos4, zunemaster_68k.c, the idltool files) built nothing here
  and are gone. `MUIMASTER_NAME` in the SDK header was
  "zunemaster.library": the SDK examples and opentest opened that name;
  it is "muimaster.library". `muimaster.library` itself is byte for byte
  the same as before (stack unchanged).
- **Class files** stay private `LoadSeg` copies (3170592b), though two
  libraries no longer meet: the copy has no library base of its own, and
  nothing is shared by name with a real MUI's .mui. Going back to
  `OpenLibrary` would save its ~0.5 KB of code and cost a library base per
  loaded file; kept.
- **Prefs** opens `muimaster.library` only, and after Save/Use calls the
  reserved vector through the base it already has when its id string says
  OpenMUI (an identity base is a copy of the jump table; the call reaches
  the one library). Checked: "Behave as" MUI 3.8 saved, a program asking
  for 21 got 19.35; Automatic saved, without a reboot the next got 21.227.
- **Installer** (Install 2.2): installs no zunemaster.library. An update
  removes the earlier installation first (as before), so a
  zunemaster.library it put there goes with its record. One still there
  after that (the user's own from before OpenMUI, put back by the earlier
  record, or a hand-installed Zune) is moved to Data/Backup and written
  down as `REPLACED` with no file in its place, when `OpenMUISwitch
  ISZUNE` says it is a Zune's: Uninstall and Use real MUI put it back,
  Use OpenMUI takes it away again. **OpenMUISwitch 1.1** handles it only
  as a record says; STATUS names one left in a LIBS: directory.
- **Release:** the archive has one library (about 150 KB smaller, 256 KB
  less on disk); `tools/release.py` names the release from
  muimaster.library alone.

Tested on a copy of a1200-31-mui38 (FS-UAE, OS 3.1 + MUI 3.8, Installer
43.3, 4 MB fast):

| step | result |
|---|---|
| install the previous package (two libraries) | `NEW SYS:Libs/zunemaster.library` in the record |
| install this one over it | no zunemaster.library left, none in the record or the backup |
| Uninstall (Shell, SETTINGS) | the drive as the clean machine (only wasabid's port line differs) |
| again, with a user's zunemaster.library in SYS:Libs before the first install | first install: REPLACED + backup; update: the user's file in the backup, written down; Use real MUI: it is back, real MUI 19.35 served; Use OpenMUI: away again; Uninstall: back, byte-identical, the drive otherwise as the clean machine |
| prefs | opens (window after 3 s), saves, "Behave as" reloaded without a reboot |

Memory, cold boot, MUI-Demo started, then OpenMUI prefs beside it (Avail
after "avail flush", twice each, the same to 64 bytes):

| | MUI-Demo | prefs beside it | in use with both | libraries in memory |
|---|---:|---:|---:|---|
| before (two libraries) | 463,688 | 885,632 | 2,192,520 | muimaster, zunemaster |
| after (one library) | 463,688 | 635,736-635,800 | 1,942,624-1,942,688 | muimaster |

Prefs beside a program costs **244 KB less** (249,896 bytes): the second
copy of the library is gone. `make check` and the release build pass;
fullcheck (Amiberry, a1200-31): MUI-Demo with its eight sub-windows and the
18 demos open and close, lost 608 / 200 / AppWindow 264, as before.

## Compatibility round 1: 48 more programs, 49 class demos, BWin's window (2026-11-11)

Branch `compat1` (from `lean`). Our partner's top goal is full compatibility with MUI 3/4/5
programs, so this round widened the real-program suite (tests/lean/real-programs.md) from 60 to
157 entries and baselined every new entry on real MUI 3.8, real MUI 5 and OpenMUI, on Amiberry:

- **48 more programs** (group `mui3`), chosen by Aminet's download counts and its 2026 uploads:
  Voyager 3.5.3 (freeware since this month), EvenMore, iGame 2.6.1, YAM 2.9p1, AmiGG, Apdf, MCP's,
  ScreenTab's, TinyMeter's and AHI's preferences, NewsRog, MicroDot-II, AMPlifier, MakeCD, Fiasco,
  Amster, BeeBase 1.2, AmiModRadio, AmFinger, Abacus, Address, RequestChoiceMUI, Cyclone, and the
  2026 wave (LumiAMP, LumiPass, LumiTorrent, LumiFTP, TuneFinderMUI, u64ctl, AmiFritzi, NFS-GUI,
  AmiHomeassist, AmiAtari2600, AmiPG, xSysInfo, Kompensator, RSGUI, LayView, 3doc,
  Aminet-Uploader, JMRIController, AmiDrop), plus six that turn out to need something the test
  machines lack (Freeciv, D.A.S. ModulePlayer, Assampler, AmigaMARK, ALI, ami2ha). Every one asks
  for muimaster 19 or less (snooped): all MUI 3 programs under Automatic.
- **49 add-on class demos** (new group `mcc`): each third-party class's own demo program from its
  Aminet archive, 35 archives in all (HTMLview, Toolbar, Lamp, SpeedBar, BWin, Calendar,
  MonthNavigator, Busy 2.4, HexEdit, TWFmultiLED, TearOff, CompactWindow, TableGroup, Mailtext,
  MathString, TipOfDay, TransferAnim, MiniMailer, HTMLtext, SettingsWindow, MysticView, Icon,
  DateString, TimeString, Envelope, Pkb, Wheel, HotkeyString, Popph, Urltext, Guigfx, LayGroup,
  GIFAnim, NBitmap, NList 0.102's demo, MUI 3.8's Tron). The class files go to every target as the
  suite's other classes do.

**Results** (Amiberry headless, every program on a fresh boot; `/tmp/compat1/zwork/suite-real/`,
tags `r1-new-*` and `r1-mcc-*` for the baselines, `fin1`..`fin6` for the whole suite on the final
library):

- New programs, OpenMUI against MUI 3.8: **36 of 48 behave the same**. OpenMUI's: Voyager resets
  the machine at its second quit (below), NFS-GUI ends with return code 20 before its window
  (below), and four windows a few pixels off (TinyMeterPrefs 549x237 against 553x250, NewsRog's
  first window 272x166 against 280x170, the three Lumi programs 556 wide against 552, u64mui
  500x226 against 500x218). MUI 3.8's or the emulator's: iGame froze that machine once, AHI's
  preferences reset it once, AmiDrop did not end at quit there once. Abacus "still running after
  quit" was the suite's: its "Quit Abacus now?" has no key letters and `wasabi ui click` finds
  buttons on MUI 3.8 only; the suite presses Return (the default button) now. Against MUI 5 the
  sizes differ as the MUI 3 group's always did (other fonts and spacing on the OS 3.2.1 machine);
  AmiPG opens on MUI 5 (OS 3.2.1) and ends at once on both OS 3.1 machines, so that is the OS.
- Class demos, OpenMUI against MUI 3.8: **37 of 49 the same** before the fix. **BWin's demo1 and
  demo3 opened no window on OpenMUI** (fixed below, 39 of 49 after). Left: Lamp's demo 346x227
  against 640x256 (MUI 3.8's Coloradjust takes much more room by default), the TipOfDay demo's
  window title and list scroller, TearOff's second window 326 against 256 wide, Busy 2.4's demo
  on OpenMUI's own Busy.mcc (thinner bars, 136x130 against 148x151), and HexEdit, TableGroup,
  HTMLtext, GIFAnim, SpeedBar demo6 within 1-58 pixels. Thirteen demos fail on all three targets
  alike (an argument, a file, a library or the OS 3.1 PNG datatype they want): the demo's, kept
  for the record.

**Fixed: a Window subclass's OM_SET ran inside Window's OM_NEW** (22c687f6). Window's OM_NEW
applied its tags (ID, Title, ScreenTitle, DefaultObject, RootObject) with `set(obj, ...)`, which
dispatches to the *subclass*, whose OM_SET then runs before its own OM_NEW has finished. BWin.mcc
catches MUIA_Window_RootObject in its OM_SET (it wraps the root into its own group with the drag
bar) and, called that early, never passed it on: the window had no root object and `WindowOpen`
gave up at its first test. Found with a temporary `kprintf` at each of WindowOpen's exits ("WO
fail 1": no root) and one in OM_SET (the subclass saw only the ID). On MUI 3.8 and MUI 5 the demo
opens, so their OM_NEW does not go through the subclass. OM_NEW now calls Window's own OM_SET
directly (`OwnSet`: a two-tag array and an opSet on the stack). The same `set(obj, ...)` inside
OM_NEW exists in Application (Iconified), Group (Disabled), List (Draggable, LayoutHook),
Panelgroup, Scale (Font) and the Popobject family: not changed (no program failed on them), noted
for the next round.

**Open, found this round:**

- **Voyager 3.5.3 resets the machine after a quit by its close gadget** (not by ARexx `QUIT`: 8 of
  8 clean on one boot). `trapcap` records no CPU exception but exec's alert 0100000C
  (AN_MemoryInsane) in the next run's or the next quit's AllocMem/FreeMem, so something
  overwrote or freed memory wrongly during that quit; MUI 3.8 and MUI 5 quit clean (-19,304 and
  -3,512 bytes). `memtally guard` could not be used as it is: run under memtally, Voyager cannot
  find its MIMEPrefs and shows a requester instead of its page. The close-gadget path in Zune
  (IDCMP_CLOSEWINDOW: reply, `set(win, MUIA_Window_CloseRequest, TRUE)`, return) touches no
  window data afterwards, so the overwrite is in what Voyager's close notification does (closing
  and disposing its window object, probably) rather than in the event loop; a guard build is the
  next step.
- **NFS-GUI 1.1 ends with return code 20 on OpenMUI** before opening a window and without a
  message; no `MUI_NewObjectA` fails (a kprintf on both failure exits printed nothing) and
  WindowOpen is never reached, so the program itself decides to quit after creating its
  application (its only strings: "NFS-GUI needs MUI 3.8 or better", "Could not create the
  application"). It opens on MUI 3.8 and MUI 5. Its source would tell (not on this PC).
- The TipOfDay demo's `set(window, MUIA_Window_Title, ...)` after `MUIM_Tip_Show` never reaches
  Window's OM_SET on OpenMUI (a kprintf there saw only the two titles set at creation): either
  `MUIA_Tip_WindowObject` answers 0 on OpenMUI or tipwindow.mcc's OM_SET swallows it; not traced
  further.
- MUI 3.8's Coloradjust is much larger by default (Lamp's demo); OpenMUI's own Busy.mcc draws a
  thinner, smaller bar than MUI 3.8's Busy 2.4 (the Busy demo).

**THE RULES, measured:**

- Library file 278,184 -> 278,236 bytes (+52: `OwnSet` and five calls in place of five `set()`
  calls). No new class or module file, nothing loaded on demand: MUI 3 programs pay the 52 bytes
  and nothing else; a LoadSeg trace was not needed for a change that adds no file.
- Stack: `-fstack-usage` of every file against `lean` (`/tmp/compat1/su-lean`, `su-new`): one new
  frame, `OwnSet` 40 bytes (the tag array and the opSet), called from Window's OM_NEW in place of
  `set()` (SetAttrs in ROM plus Window_Dispatcher's 28 bytes), so OM_NEW's deepest path is about
  what it was; every other function's frame is `lean`'s.
- Speed and features: nothing removed; OM_NEW makes one direct call fewer per tag than before.
- `make check` passes (with the toolchain's Python, `PYTHON=~/opt/amiga-gcc16/libexec/amitools/bin/python`).

**The final library, the whole bed** (Amiberry, 2026-11-11 22:28-23:00, six suite instances side
by side under a PC load of about 20 from other sessions' FS-UAE instances; results
`/tmp/compat1/zwork/suite-real/fin` (merged from `fin1`..`fin6` and the re-run `finx`), `res/full-fin.txt`,
`demopix/report.html`):

- fullcheck: MUI-Demo with its eight sub-windows and the 18 demos open and close, lost 608 / 200 /
  AppWindow 264, as every round before.
- demopix: **19 of 27 windows pixel-identical** with MUI 3.8, 25 comparable (18 before; not looked
  into which one joined).
- MUI 3 group (the 36 of before): **35 of 36 as the previous OpenMUI run** (`ab-z3f`), 33 of 36 as
  on MUI 3.8 (MultiRen's quit and SimpleMail's reset as always, and AmiTradeCenter: this round
  it opens its Server Manager window instead of its 194x65 toolbar, with `lean`'s window.c as well
  (an A/B run, `ab-lean` / `ab-new`), so it is the widened install, a class or library the new
  entries add, not the library; open). TextEditor-Demo, RO and the TipOfDay demo were "frozen"
  under the load and fine run again alone (`finx`); InstallerNG freezes Amiberry as known.
- MUI 4/5 group: **24 of 24 as the previous run** (`ab-z5f`); against MUI 5 the known size
  differences.
- New programs: 46 of 48 as the baseline run of the same day (MicroDot-II ends at once this time,
  as on MUI 5; Abacus quits now), **36 of 48 as on MUI 3.8**.
- Class demos: **39 of 49 as on MUI 3.8** (BWin's demo1 and demo3 open now; the HTMLview demo
  246x242 against 247x245 and still running after the suite's quit; HTMLtext's untitled window
  85x256 this time, 85x71 before, 143x83 on MUI 3.8; the rest as listed above).
- `make check` passes.

Traps met this round: the suite's table uses `|` as its field separator, so a program argument
with a `|` (RequestChoiceMUI's `Yes|No`) ends the table parse for every entry after it and the
run says "done" after 23 programs; `pkill -f PATTERN` from a shell whose command line holds
PATTERN kills that shell (known, met again); `wasabi reboot` did not reboot the Amiberry instance
(a stale process's window stayed), `amiberry-test stop`/`start` does; under a PC load above 20
Amiberry runs report "frozen" programs that are fine alone (known); a `TRACE=1` build of the
library opens no window at all here (every program stayed windowless under it), temporary
`kprintf` lines in a normal build with `wasabi debug` are the way.

## Compatibility round 2: NFS-GUI, TipOfDay, the OM_NEW audit, Voyager's quit (2026-11-12)

Branch `compat2` (from `lean`). The ranked leftovers of round 1, each taken black-box against
MUI 3.8 on Amiberry (OS 3.1 + OpenMUI, OS 3.1 + MUI 3.8, OS 3.2.1 + MUI 5 side by side).

**NFS-GUI 1.1 ended with return code 20 before any window: the Register's frame spacing in
the fitting stages (fixed, 3 pixels).** Its binary (disassembled for interoperability; it has
symbols) opens muimaster 11, makes its application, sets `MUIA_Window_Open` and quits with 20
when `get(MUIA_Window_Open)` answers FALSE, its "Could not create the application" message going
to a console it opened itself (the suite runs programs with `>NIL:`). A kprintf at WindowOpen's
exits: the window did not fit the 640x256 screen in any of the five stages (`KK nofit fb 0 min
392x316 ... fb 5 min 366x238`, the bottom border 10 with the size gadget there, as on MUI 3.8).
On MUI 3.8 the same window opens 446x256 at the topaz stage with a root minimum of 358x229;
OpenMUI's was 366x238 (`zspy` + `objdump` on both): the Register around the pages was 362x187
against 354x179 around the same 350x163 page. Register's SetHardCoord added the group frame's
inner spacing (4 beside, 4 above and below) to its tab height in every stage; MUI 3.8 drops
it from the no-inner-spacing stage on, as Area already did for other frames. Fixed in
`register.c` (fallback >= FALLBACK_NOINNER: a zero frame spec); NFS-GUI opens 446x256 at 97,0
as on MUI 3.8, pixel-near (its list is 1 pixel taller: 37 against 36, left). Also found on the
way: the stages are measured against the *screen font* here (topaz 8 is the normal font of the
test machine's defaults), so stage 1 (helvetica 11) makes a window *taller* than stage 0
(316 -> 351 for NFS-GUI) before stages 2-5 shrink it; MUI 3.8 ends at the same topaz stage.

**The TipOfDay demo's title: Window's OM_GET stored 0 for an unknown attribute (fixed).**
tipwindow.mcc (disassembled: interoperability) answers `MUIA_Tip_WindowObject` with the object
itself, writes it into `opg_Storage` and then calls the superclass; Window's OM_GET began with
`STORE = 0` before its switch, so the value came back 0 and the demo's `set(0, MUIA_Window_Title,
...)` went nowhere (a kprintf in Window's OM_SET saw no title after the two creation titles).
MUI 3.8 leaves the storage alone (the demo works there). Window and Process (the two OM_GETs
that cleared storage first) store nothing for an attribute they do not know; the demo shows
"Custom titles roxx!" now. Its list scroller is still open (below).

**AmiTradeCenter's Server Manager: the program's own doing (documented).** Bisected by halving
the suite's install on fresh copies (`/tmp/compat2/scripts/atcbisect.sh`: the whole install
minus the named files): the control reproduces it, without the eight libraries the round added
the toolbar is back, without the 41 class files the Server Manager stays; then one library at a
time: **reqtools.library** (MCP's archive) is the trigger. On MUI 3.8 with the same install
AmiTradeCenter opens its Server Manager too (573x256 there, 409x256 on OpenMUI). Not OpenMUI's:
with reqtools.library present the program opens the Server Manager at start. The suite keeps
reqtools (MCP's preferences need it); the row says so.

**The set()-in-OM_NEW audit, measured on MUI 3.8 (`tests/lean/probe/newset.c`).** A subclass of
Group, List, Scale, Popobject, Popasl, Poplist, Popscreen and Application, whose OM_SET notes
every attribute it sees while OM_NEW still runs:

| class | MUI 3.8 | OpenMUI before | after |
|---|---|---|---|
| Group (Disabled TRUE) | none | none | none |
| List (DragSortable) | none | Group_LayoutHook | none |
| Scale | none | Font | none |
| Popobject | none | Popstring_OpenHook, CloseHook, Toggle | none |
| Popasl | none | the same three | none |
| Poplist | Popobject_StrObjHook, ObjStrHook | the three + the two | the two |
| Popscreen | StrObjHook, ObjStrHook, WindowHook | the three + the two | the two |
| Application (Base only) | none | none | none |

So MUI 3.8 applies a superclass attribute inside OM_NEW without the subclass, and Poplist and
Popscreen set their Popobject hooks through it (OpenMUI does the same there: kept). List,
Scale, Popobject and Popasl now set those through the superclass (`superset`, `SetSuperAttrs`,
or a constant OM_SET message for Scale). Popscreen's WindowHook is not set on OpenMUI at all
(its Popscreen has no window hook): a difference a subclass could notice, left. Application's
iconify-at-startup set (a settings path) is not measurable without that setting; left as is.

**Voyager 3.5.3's reset after a close-gadget quit: found to be a write into Voyager's own
freed bitmap, by its own task, after its own free; the writer not named yet (open).** Three new
tools, kept in `tests/lean/memtally/`:

- `memcheck`: patches AllocMem/FreeMem for every task and walks every memory header's chunk
  list before and after each call; the first damage goes into chip RAM at 0x1A0000 (it survives
  the reset) with the call, the task, up to eight return addresses, the last 16 calls, the
  allocations and frees whose block covers the damaged chunk (a ring of 1024 each), the hunks of
  the calling process's program and of muimaster.library, 128 bytes around the chunk, and freed
  chip blocks of 4 KB or more filled with 0xDB (so a later write shows). `memcheck read` after
  the reboot.
- `gfxwatch`: patches 19 graphics.library drawing calls and reports one whose RastPort's (or
  BitMap's) plane 0 lies in a free chunk, with callers (checked with `gwtest`: a RectFill into
  a freed bitmap is reported at once).
- `chipwatch ADDR`: a VBlank server watching one long (a free chunk's mc_Bytes) for 0; records
  the task running at that moment and the supervisor stack.

What they say (`/tmp/compat2/zwork/vmemcheck-1772.txt`, the records in the report): the chunk
at 0x19510 in chip RAM gets `mc_Bytes` 0 (and 69 more zero bytes, then rows of 72 bytes cleared
555 pixels wide: a bit-exact 2-plane clear, 0x1B where the DB fill was masked). That chunk is a
32,688-byte block (576 x 227 pixels x 2 planes, the page area of Voyager's 572-wide window)
that *Voyager's own code* allocated (called from a library method, i.e. in its class's setup)
and *Voyager's own quit routine freed* (call 6112 of 6274; callers in Voyager's main hunk, not
through the library), after which Voyager disposes its objects one by one (MUI_DisposeObject
from its quit routine, the 0x34/0x28 frees of their notify nodes) and somewhere in there the
clear lands: once inside a FreeMem call's window, once between two of them; chipwatch: the
write happens while Voyager's own task runs (not another task). gfxwatch saw no drawing call
into free memory, so the clear does not go through RectFill, SetRast, EraseRect, ScrollRaster,
Text, Blt*, Clip/Mask/Template/Pattern blits, Draw or the pixel-array writes; with the About
page's plugin (voyager_about.vlib) and Voyager's own classes as loaded modules outside the
program's hunks, the writer is most likely a blit of its own. Why MUI 3.8 survives the same quit
(a different order of Voyager's teardown, or a draw request OpenMUI still delivers during
dispose) is the open question; the ARexx `QUIT` path, clean on OpenMUI, is Voyager's own too.
Under `memtally guard` (now with the program's own PROGDIR: and name, so Voyager finds its
MIMEPrefs) the quit does not reset: the guard's padding moves the block.

**The root object keeps its frame (fixed): TinyMeterPrefs 549x237 -> 553x239.** `objdump` of
TinyMeterPrefs on both: every minimum the same but the root group's: `add 6,4` on MUI 3.8,
`add 4,3` on OpenMUI. `tests/lean/probe/rootframe.c` (a framed and a plain root group): MUI 3.8
160x54 with `add 8,5` for the framed root against 144x50 `add 4,3` for the plain one; OpenMUI
152x50 and `add 4,3` for both: Area's Setup turned the root object's frame into
MUIV_Frame_None ("no frame allowed for root object (see Area.doc)"). MUI 3.8 draws it, inside
the window's inner spacing. The block is gone; the probe gives MUI 3.8's figures. TinyMeterPrefs'
remaining 11 pixels are its default height (MUI 3.8 opens at 250, its Register page's default
182 against 143; the minimum 553x239 is the same).

**Looked at, left:** Lamp's demo: MUI 3.8's Coloradjust is 60x84 (default 126x84) against
OpenMUI's 62x72 (126x72): its labels are 9 pixels high there and 11 here, and below the colour
wheel MUI 3.8 has a Popobject (14x12, a gradient control beside the wheel in the picture) that
OpenMUI's Coloradjust lacks; the window is 640x256 there (default larger than the screen) and
338x219 here. The NFS-GUI list 1 pixel taller (37 against 36). The TipOfDay list scroller, Busy
2.4's look, the other windows within pixels: not reached.

**THE RULES, measured:**

- Nothing removed; MUI 3 programs pay nothing new (no new file, nothing loaded on demand; the
  changes are a few instructions in Register, Window, Process, Area, List, Scale, Popobject and
  Popasl).
- Stack (`-fstack-usage` of every function against `lean`, `/tmp/compat2/zwork/sudiff.txt`):
  Window__OM_GET 24 -> 20; Register's SetHardCoord and Scale's OM_NEW as before (a static zero
  frame spec, a constant OM_SET message); Popobject__OM_NEW 56 -> 60 and Popasl__OM_NEW 64 -> 72
  (SetSuperAttrs carries the class pointer where SetAttrs did not; object creation only, not on
  the layout or draw paths; a static hook per class would take it back, not done).
- Library file: see the commit sizes (278,236 before the round).
- `make check` passes.

**Results, the final library** (Amiberry, 2026-11-12 00:26-01:10, nine instances side by side under
a PC load of about 19 from other sessions; `/tmp/compat2/zwork/suite-real/fin` merged from
`fin1`..`fin6`, `res/full-fin.txt`, `demopix/report.html`; the baselines are round 1's `r1-*` and
the `ab-*` runs):

- fullcheck: MUI-Demo with its eight sub-windows and the 18 demos open and close, lost 608 / 200 /
  AppWindow 264, as every round before.
- demopix: 17 of 27 windows pixel-identical with MUI 3.8 (19 in round 1): InputHandler (a timer
  demo, listed as not comparable) and ShowHide (its checkmarks toggle; the grab caught another
  state, 20 pixels) left the identical set; the eight others as before.
- MUI 3 group of 36: 35 as the previous OpenMUI run (AmiTradeCenter: the Server Manager, reqtools),
  33 as on MUI 3.8 (AmiTradeCenter, MultiRen's quit, SimpleMail's reset as always).
- MUI 4/5 group: 23 of 24 as the previous run; DizzyTorrent 386 wide against 378 (its root group
  has a frame now, as on MUI 3.8; 372 on MUI 5 with its other fonts).
- New programs: **39 of 48 as on MUI 3.8** (36 in round 1): NFS-GUI opens, u64mui 500x218 and
  NewsRog's first window 280x170 are MUI 3.8's sizes now (the root frame). Still differing:
  Voyager (the reset), TinyMeterPrefs 553x239 against 553x250 (its default height), the three Lumi
  programs 556 against 552 wide, and iGame, MicroDot-II, AHI's preferences and AmiDrop where MUI
  3.8's run froze, reset or was left running once (the baseline's).
- Class demos: **39 of 49 as on MUI 3.8** (39): the TipOfDay demo and TableGroup's (286x151) are
  MUI 3.8's now; Calendar's demo2 differs only by the date's weekday ("Thursday" is a character
  shorter), Wheel's by the MUI 3.8 baseline's frozen quit; left: HTMLview (still running after
  quit), Lamp (Coloradjust), SpeedBar demo6, Busy, HexEdit, TearOff, HTMLtext, GIFAnim within pixels.
- `make check` passes; stack as in THE RULES above.

## Compatibility round 3: the frames repaired, Voyager's write named, Coloradjust, List, Busy, 27 more entries (2026-11-12)

Branch `compat3` (from `lean`). The rule break of round 2 first, then round 2's open items, each taken
black-box against MUI 3.8 on Amiberry (OS 3.1 + OpenMUI, OS 3.1 + MUI 3.8, OS 3.2.1 + MUI 5 side by side).

**The stack frames of round 2 put back (fixed).** Round 2 left Popobject__OM_NEW 56 -> 60 and
Popasl__OM_NEW 64 -> 72 (`SetSuperAttrs` carries the class pointer, 4 bytes more of arguments, and
keeping `cl` live across the later call costs a saved register), and its own `sudiff` had Scale__OM_NEW
36 -> 40 too (reported "as before" by mistake). Now Popstring builds the OM_SET for its subclasses'
hooks in its own frame (`Popstring_SetHooks`, classes/popstring.c) and the two call it before their tag
loops, where `cl` is live anyway: 44 and 60. Scale sends its constant tiny-font message before `data`
is live: 36. The superclass path of round 2 is kept (newset.c measures the same).

**demopix's 17 of 27 in round 2 was MUI 3.8's side, not the code (proved).** OpenMUI's shots of
ShowHide and InputHandler are byte-identical between round 1's and round 2's runs (`cmp` of the crops);
MUI 3.8's own two runs differ (its checkmark glyph one pixel row lower in round 2, 40 pixels; the
InputHandler timer window as always). This round's demopix: 19 of 27 windows pixel-identical with MUI 3.8 (ShowHide and InputHandler identical again; the eight others as every round: Balancing, Layout, Popup, Slidorama, Subtask, Virtual, Images, Listviews).

**Voyager 3.5.3's reset: the write is a blit of Voyager's own, still running when Voyager frees the
bitmap, and the bitmap exists only on OpenMUI; why the last part differs is narrowed to Voyager's own
layout state (open, decided).** A new tool, `tests/lean/memtally/mccspy`, patches
MUI_CreateCustomClass and wraps every class a program creates, so each method the library sends to the
program's own classes is recorded in order (plus MUI_DisposeObject, MUI_Redraw, CloseWindow, AllocMem/
FreeMem of 2 KB and more with callers, AllocBitMap with its sizes, and the 19 drawing calls of gfxwatch
when they target a chip block the record saw allocated), into chip RAM that survives the reset; it runs
unchanged on MUI 3.8 and OpenMUI (on OpenMUI it opens the library with the program's version: each
identity has its own jump table). Nine runs on each (`/tmp/compat3/zwork/spy-*.txt`) say:

- With Amiberry's `immediate_blits=true` the close-gadget quit does not reset. So the 555-pixel clear
  into the freed block is a blit started before Voyager's own FreeBitMap and finished after it: the
  missing `WaitBlit()` before freeing a bitmap the blitter may still use. None of the 19 graphics
  drawing calls ever targets that block (0 records on OpenMUI, the block does not exist on MUI 3.8),
  so it is Voyager's own blitter code, and no library call sits between its blit and its free where a
  WaitBlit could be put.
- The block is Voyager's double buffer: `AllocBitMap(554, 227, 2, flags, friend)` from its page class's
  MUIM_Draw (its main program `V` disassembled for interoperability: a temp bitmap of the page's
  right/bottom edge, cached globally with a hook layer, offsets 0x4a6bc and 0x4b942). Draw takes that
  path when a flag in the page's data (+256) is set: set by the routine that adds a page's content and
  calls ExitChange, cleared after a buffered draw. On OpenMUI the page's second Draw (after the content's
  ExitChange and the Hide/Layout/Show of its group) allocates; on MUI 3.8 the same Draw, at the same
  point of the same sequence, draws plainly. The method traffic into Voyager's classes is the same in
  kind and order on both; MUI 3.8 sends three private methods (0x8042bcd2, 0x8042ffbf before Show,
  0x80424d50 before Layout) that Voyager's binary does not know, so they do not change its state. What
  does differ is a number Voyager computes in its own layout hook (data+20 from +176/+180) or gets from
  the Virtgroup: not found within the round. MUI 3.8 also sets `MUIA_Virtgroup_Top` 0 on the page
  through set() between Show and the next Draw, which OpenMUI does not; a lead for round 4.
- Decision for the gate: Voyager's bug (no WaitBlit before FreeBitMap), reproducible only on OpenMUI
  because only there Voyager's double buffer is made for the About page; the ARexx and menu quits are
  clean on both; on a real 68030 the blit window is smaller but exists.

**Coloradjust as MUI 3.8 measures it (fixed).** `tests/lean/probe/labels.c` (the label objects, plain
Texts with the frames, and a Coloradjust, dumped) on both: Label1/Label2/FreeLabel1 and the phantom
frames measure the same on both (12/14/12 high in topaz 8), so the Coloradjust difference was its own
labels: MUI 3.8's are plain Texts (8 high, `Label()`), OpenMUI's were single-frame labels (12). Under the
gradient slider MUI 3.8 has a Popobject 18x14 (an ImageButton-framed popup image) in a spacing-0 column
with the slider (min 1x16), the column 18 wide. OpenMUI's Coloradjust now measures exactly MUI 3.8's
(93x83 min, 188x83 default in the probe; 60x84/126x84 in Lamp's demo, was 62x72/126x72); its popup opens
a palette of the screen's pens (made on first open; what MUI 3.8's lists was not seen: clicking it on the
test screen opened nothing). The new code is in its own frames (`GradColumn`, `MakePalette`,
`PaletteOpen`, `PaletteFunc`): OM_NEW 368 -> 360, Setup and Cleanup unchanged.

**The TipOfDay list scroller: a List on its own has no scrollbar (fixed).** `objdump` of the demo on
both: tipwindow's Tipboard embeds a bare Floattext, 48x31 min with a frame on MUI 3.8, 66x34 with a
Scrollbar child on OpenMUI (Zune's List made its own scroller unless told
MUIV_Listview_ScrollerPos_None; the scroller belongs to Listview). List now defaults to none and
Listview sets the position it was asked for, or the default (right). The demo's window: 365x166 min
365x121 on both (was min 365x124).

**Busy.mcc's look and size (fixed in part).** `objdump` of Busy 2.4's demo: Busy.mcc min 12x6, default
28x10, a thin recessed frame with one pixel beside the bar (`add 2,1`); OpenMUI's own class was 50x4 with
no frame. Now the class draws the thin recessed frame itself and sizes as Busy 2.4; its bar is black with
white blocks where Busy 2.4's blocks are white, blue and grey (its fade), left. The same dump showed
**Rectangle bar titles 12 pixels wider and 1 taller than their text on MUI 3.8** (84x9 for "Speed: 20";
Lamp's demo 40x10 with 3D titles), OpenMUI added nothing: fixed in rectangle.c. The demo's window is
148x151 min 148x139 on both (was 136x130).

**27 more entries in the suite (16 programs, 11 class demos):** Aminet's most downloaded 68k archives
whose readme names MUI (NetSurf 3.6, Haracz, amifish, AlbIn, AmiChess, AmiNetChess, AnimMaker, DPoker,
MonkeyClock, ScaleIcon, Voodoo-X, AmiPlexAmp, amifleet68, Ilona, AmiMDC800, PVTreeMUI) and dev/mui by
downloads (the demos of DateString, DateText, Envelope, HotkeyString, MimeEditor, Readargsgroup,
SettingsWindow, TimeText, Tron, ImageButton, BetterBalance; their classes installed). 132 programs and
60 class demos now (the gate asks 120 and 60). Results: all 26 with a baseline have the same status on OpenMUI and MUI 3.8 (AlbIn and AmiChess freeze both machines in the suite quit, NetSurf, amifish, AmiNetChess, ScaleIcon and the Readargsgroup demo end at once on both, the Envelope and ImageButton demos open no window on both, Ilona freezes at quit on both), 23 of 26 the same windows (AnimMaker Frame Control 388x73 against 364x61, BetterBalance 506 against 507 wide, MonkeyClock placed 7 pixels apart); Haracz froze the MUI 3.8 machine in the baseline run.

**Not reached:** HTMLview's demo still running after its quit, the pixel-level windows (Lumi* 556
against 552, HexEdit, HTMLtext, GIFAnim, TearOff, SpeedBar demo6, NFS-GUI's list 1 pixel, TinyMeterPrefs'
default height), Popscreen's WindowHook, Application's iconify-at-startup through the subclass, Busy's
block colours.

**THE RULES, measured:**

- Nothing removed; MUI 3 programs pay nothing new (the changes are a few instructions in Popstring,
  Popobject, Popasl, Scale, List, Listview, Rectangle, and in the Coloradjust and Busy class files that
  load only when used).
- Stack (`-fstack-usage` of every function against `lean`, `/tmp/compat3/sudiff.txt`): Popobject__OM_NEW
  56 -> 44, Popasl__OM_NEW 64 -> 60, Scale__OM_NEW 36 (was 40 after round 2), Window__OM_GET 24 -> 20,
  Coloradjust__OM_NEW 368 -> 360; new functions only otherwise (Popstring_SetHooks 56, GradColumn 220,
  MakePalette 108, PaletteFunc 52, PaletteOpen 8). stackrun on FS-UAE: MUI-Demo with its eight sub-windows 5,196 (round 2: 5,196; a first run gave 5,260, the figure varies), Layout 2,268, Virtual 2,212, Pages 2,240, Slidorama 2,304: not deeper.
- `make check` passes (check_coloradjust reads the class's data at fixed offsets: new fields go last).
- Library file 278,384 bytes (278,220 at the start of the round: Rectangle's two constants, List's
  default, Listview's set and Popstring's helper).

**Results, the final library** (the whole suite of 181 entries in six chunks against round 2 final: 151 entries the same, the 27 new ones, Tron demo opens now (its class installed), Lamp 336x231 (was 338x219; MUI 3.8 640x256, its default), Busy 148x151 as MUI 3.8 (was 136x130), AmigaGPT 590x255 (bar titles 1 px taller; MUI 5: 576x230), HTMLtext demo 85x256 against 85x71 before and MUI 3.8 143x83 (looked at below), mui5-class4 frozen once under a load of 30 (rerun: ok, Process Class Demo 288x65; HTMLtext demo 85x256 again in the suite (88x71 min 62x71 on a kept instance, dumped: the demo window sizes to its loaded text), AmigaGPT 590x255 again); fullcheck lost 608 / 200 / AppWindow 264 as every round; make check passes).

## Compatibility round 4: the identity's records, MUI 5's geometry for MUI 4/5 programs, the spare pixels, the iconify setting (2026-11-12)

Branch `compat4` (from `lean`). The possible regression of round 3 first, then round 3's leads, each
black-box against MUI 3.8 and MUI 5 on Amiberry (OS 3.1 + OpenMUI, OS 3.1 + MUI 3.8, OS 3.2.1 + MUI 5
side by side; the probes in `tests/lean/probe/`).

**Round 3's bar titles were MUI 3.8's for every program; MUI 5 measures differently, and now each
program gets its own (fixed).** `tests/lean/probe/bars.c` (titled and plain bars, a bare Floattext, a
Busy.mcc, a Text in each preset font, dumped) on the three machines: MUI 5 makes a bar title 4 pixels
wider than its text and no taller, in its title font (58x6 for "Speed: 20" against MUI 3.8's 84x9 in
topaz 8; the bar line runs through the glyphs on MUI 5 too), and with a topaz 8 screen font its unset
Tiny and Title fonts are topaz 6, Big is topaz 10 and Knob topaz 7 (MUI 3.8: the screen font for all).
MUI 5's bare List has a scrollbar of its own (56x46 with a Scrollbar child; MUI 3.8's has none, round 3)
and its own Busy.mcc is 18x11 minimum and default. OpenMUI now follows the program's identity in all
four: MUI 3.8's numbers for a MUI 3 program (as round 3 measured them), MUI 5's for a MUI 4/5 one
(Rectangle, List's OM_NEW through `ZUNE_MUI38()`, Busy's AskMinMax, and `zune_font_derived` in font.c:
an unset Tiny/Title/Big/Knob preset opens the screen font two sizes smaller, two larger, one smaller
through diskfont, falling back to Normal as before when that fails). Measured as version 21: titles
58x6 and 34x6, fonts 6/6/10/7, Busy 18x11, the Floattext with its scrollbar; as version 19 everything
as round 3. AmigaGPT itself asks for muimaster.library version 19 (`moveq #19,d0` before its
OpenLibrary, its binary read for that number only), so under the Automatic rule it is a MUI 3.8
program and keeps MUI 3.8's geometry (590x255; on MUI 5 it is a MUI 5 program, 576x230): by design,
unless its line in "Behave as" says MUI 5.

**A program lost its identity after another program had used a class library (found and fixed).**
`tests/lean/probe/idprobe.c` (open with a version, make an application, print the identity byte of its
global info; letters add a Busy.mcc, a window, dumptree's 32 MUI_GetClass calls, a Floattext, a bar, a
tiny-font text, a 5 s stay) run in sequences of versions: after one program with a Busy.mcc, every
later one got the right library base (19.35, 20.6000, 21.227 by its version) but identity byte 1 (MUI
3.8) in its application, so its objects measured as MUI 3.8's. Traced from inside the library (a
temporary RawDoFmt ring in chip RAM, read with `peek`, since neither libdebug's kprintf nor RawPutChar
reaches `wasabi debug` here): a class library cached from the earlier program with another identity is
dropped by `RemLibrary` when the new program loads it (`drop_other_identity`); its expunge (mccinit.c's
`LibExpunge`, as in every MCC) closes muimaster.library *on the new program's task*, which took the
program's only count and freed its record; the class's reload then opened the library on the same task
with the class's own version (19) and made a fresh record with identity 1. Now the record carries a
nesting depth, raised around every OpenLibrary/CloseLibrary/RemLibrary of a class module the library
makes itself (support_classes.c, mui_freeclass.c): opens and closes inside it neither count nor change
the record. A record also stores a hash of the program's name and matches only with it: a Shell's `run`
gives every command the same task address and stack, so a stale record (a program that ended without
closing the library) no longer gives the next program its identity. Rebooted sequences 21/20/19/21 now
give 3/2/1/3 (`avail flush` does not reload the library while a cached class holds it open: the earlier
"fixed" runs that still failed ran the old library; a reboot after `put` is the way).

**The spare pixels of a group (measured, not changed).** The bars probe showed the same window laid
out 31/32/32 on MUI 3.8 and 32/32/31 on OpenMUI; `tests/lean/probe/vsplit.c` (a column of children
with minimums, maximums and weights from the command line, their heights printed) found four cases
alike and one apart: four children of weight 100, the second fixed at 20, in 123 pixels: 35/20/34/34 on
MUI 3.8, 33/20/35/35 on OpenMUI (the last pixels to the first children there, to the last here).
Taken to `tests/native/hdist.c`'s 1,312 rows against the stored MUI 3.8 files: with the rest from the
first child the rows improved (28 of 393 off instead of 46, 46 instead of 73 with spacing) and the
columns worsened (81 of 253 instead of 49); the rest from the first child in a row and from the last in
a column made every file equal or better, but it moved the Menus demo's VBar by a pixel (1,471 pixels
off where round 3 had it identical): MUI 3.8's rule is not the direction, and the change was taken
out (`/tmp/compat4/zwork/hdist-*`). The probe, the counter-example and the hdist figures stay for the
next attempt.

**Scrollgroup's default size as MUI 3.8's (fixed).** `tests/lean/probe/virtsize.c` (six Scrollgroups
with contents of known sizes, one with a layout hook) measured MUI 3.8's Scrollgroup default as
100x84 kept within the contents' default and maximum plus the scrollers, at least the minimum (134x74,
62x46, 100x84, 138x46, 100x54, 92x64; OpenMUI gave the contents' default alone: 62x46, 90x54, 62x48
for the last three, the probe window's minimum 380 wide against 418). Built into the layout hook's
MINMAX for a Scrollgroup with scrollers (window-border and automatic scrollers as before); the six
match now and the window minimum is 418. demopix and the suite's Scrollgroup demos unchanged by it.

**Voyager's close-gadget reset: the lead was Voyager's own set (narrowed, open).** Round 3's
`MUIA_Virtgroup_Top` 0 is sent by Voyager itself: in its page method the records show
`851ba046`, `851ba047`, `851ba046`, `851ba0dd` on its classes and then the OM_SET on MUI 3.8, and
its code at 0x4b360 (`V` disassembled for interoperability) reads the page's `MUIA_Virtgroup_Left` and
`_Top`, compares them with its own data, asks its content list for a position with `851ba0dd` and sets
Left and Top when that returns non-zero. On OpenMUI the same method runs and returns zero, so there is
no set; the set would fire Voyager's own notification on `MUIA_Virtgroup_Top` (registered at start),
which is what clears or sets the buffered-draw flag. What `851ba0dd` computes in Voyager's List subclass
(its handlers sit behind a chain of `subil`/`beq` dispatchers, `/tmp/compat4/scripts/vdisp.py` lists
the candidates) was not reached within the round: the gate's decision stands (Voyager's bug: no
WaitBlit before its FreeBitMap), with a sharper lead.

**The HTMLtext demo's 85x256 (narrowed, open).** Round 3's dumps side by side: the Scrollgroup's
HTMLtext (a Virtgroup subclass with a layout hook) reports `def 28x24 max 9999x9999` on MUI 3.8 and
`def 54x12 max 58x9999` on OpenMUI, and the demo's scrollers are in the window border (no Scrollbar
children on MUI 3.8). `tests/lean/probe/virtsize.c` (five Virtgroups in Scrollgroups with contents of
known sizes, one with a layout hook returning fixed min/def/max): a Virtgroup reports the same
minimum, default and maximum on both (its contents' default and maximum plus its frame, the minimum
the frame plus 8; the hook's values plus the frame), so the difference is HTMLtext's own hook measuring
its text on OpenMUI (54 and 58, a line's width) and not yet on MUI 3.8 (its fixed 28x24 and no
maximum) when MUILM_MINMAX is asked: when it loads its text relative to the first AskMinMax. The same
probe found MUI 3.8's **Scrollgroup default: 100x84 clamped into [contents default + bars, contents
maximum + bars]**, at least the minimum (134x74, 62x46, 100x84, 138x46, 100x54, 92x64 for the six
cases; OpenMUI 134x74, 62x46, 62x46, 138x46, 90x54, 62x48): not built in this round.

**The iconify-at-startup setting goes through the class's own OM_SET (fixed).** With
`MUICFG_Iconification_OnStartup` in a prefs file on MUI 3.8 (`tools/lean/mkprefs.py global.prefs
0x704=1` into ENV:MUI), a program opens no window (iconified), and `tests/lean/probe/newset.c`'s
Application subclass sees no OM_SET during OM_NEW; OpenMUI's `set(obj, MUIA_Application_Iconified)`
went through the subclass. Now `app_iconify_at_start` (register arguments, its own frame) calls
Application's OM_SET; OpenMUI opens no window with the setting either, and newset reports none.

**Popscreen's WindowHook (measured, left).** newset on MUI 3.8: Popscreen's OM_NEW sets
`MUIA_Popobject_StrObjHook`, `MUIA_Popobject_ObjStrHook` and `MUIA_Popobject_WindowHook` through the
subclass; OpenMUI the first two. What MUI 3.8's window hook does to the popup window was not seen;
setting an empty one to match the list would be theatre, so it is left as it is.

**Not reached:** Busy's block colours (MUI 3.8's Busy 2.4 is black with white blocks, as OpenMUI's;
MUI 5's own is grey with blue blocks in a thin frame: a MUI 5-identity look, not done), the Lumi
programs' 556 against 552, HexEdit, GIFAnim, TearOff, SpeedBar demo6, NFS-GUI's list pixel,
TinyMeterPrefs' default height, AnimMaker, BetterBalance, MonkeyClock, Lamp's default size, HTMLview's
demo still running after quit.

**THE RULES, measured:**

- Nothing removed; MUI 3 programs pay nothing new: the identity checks are a byte compare in
  Rectangle, List, Busy and font.c; the record's nesting is a byte and a hash in the base (16 bytes per
  record instead of 12, 32 records); Group's rest loop walks from the other end for rows.
- Stack (`-fstack-usage` of every function against `lean`, `/tmp/compat4/sudiff.txt`): no function larger;
  smaller: zune_identity_open 56 -> 28, zune_identity_close 16 -> 8, LibClose 12 -> 8 (their work in
  helpers with register arguments and their own frames: opener_identity 64, opener_of 8, record_opener 4,
  name_hash 28, zune_identity_nest 8, zune_identity_release, zune_module_close/remove 8; find_opener, 0,
  replaced by opener_of), plus round 3's (Popobject 44, Popasl 60, Window__OM_GET 20, Coloradjust 360).
  New otherwise: app_iconify_at_start 32, zune_font_derived 12. The lesson written down: a C call added
  inside a loop of inline Amiga stubs costs a saved register per loop variable (external_load +8,
  ZUNE_ReleaseExternalClasses +4 on the first try); the nesting now sits around those loops.
- stackrun on FS-UAE: MUI-Demo with its eight sub-windows 5,196, Layout 2,268, Virtual 2,212, Pages
  2,240, Slidorama 2,304: exactly round 3's figures.
- `make check` passes (the first try failed: the harness gives objects an unset identity, 0, and no
  screen, so the MUI 5 paths now test identity >= MUI 4, not != MUI 3.8).
- Library file 279,112 bytes (278,384 at the start of the round: the identity branches, the derived
  fonts, the record hash and nesting, the iconify helper).

**Results, the final library** (the whole suite of 181 entries in six chunks against round 3's final,
`/tmp/compat4/zwork/suite-real/fin`, 03:33-04:26, nine instances beside other sessions' load of ~19):
173 entries the same; mui5-class4 and AlbIn ok (frozen under load in round 3); AmiHomeassist, AnimMaker
and PVTree frozen or reset under load in the run and ok on a rerun of their own (as round 3); and the
three MUI 4/5-identity programs resized toward MUI 5 by the round's geometry: LayGroup.mcc's demo
292x151 (was 300x102; MUI 5 294x207), PassPocket 250x83 (was 313x87; MUI 5 254x101), Elided text
590x139 (was 590x141; MUI 5 599x189). demopix 17 of 27 identical, the eight of every round plus
ShowHide (20 pixels) and InputHandler (791) on MUI 3.8's side (OpenMUI's shots of both, and of Menus
and Virtual, byte-identical to round 3's; Menus had moved under the group change, which was taken
out for that). fullcheck lost 608 / 200 / AppWindow 264 as every round. AmigaGPT 590x255 as round 3
(a version-19 opener).

## Stability round 1: fault injection, soak, the 68000, the parsers (2026-11-12, gate 2)

Branch `stab1`. Gate 2 of [production.md](../production.md) starts here: a test for each of
its rows, built as a tool in the repository, run, and what it found fixed. Everything measured
on Amiberry 8.5 headless (A1200 OS 3.1, A600 OS 3.1, MUI 3.8 beside) or in the vamos harness on
the PC; MUI 3.8 black-box. Figures are emulator figures.

### The tests and how to run them

| Test | Tool | Run |
|---|---|---|
| Out of memory: the Nth resource call from library code fails | `tests/lean/memtally/failn` (C + asm stubs on 16 functions: exec AllocMem/AllocVec/AllocPooled/CreatePool/CreateMsgPort/AllocSignal/OpenLibrary, graphics AllocBitMap/AllocRaster/OpenFont/NewRegion, intuition OpenWindow(TagList)/NewObjectA/MakeClass, dos LoadSeg) | `failsweep.sh NAME PORT PROG N0 N1` (one instance; `count all` prints the count; `FLUSH=1`, `MASK=hex`, `MACH=a1200-31-mui38 LIB=` for real MUI 3.8), `failsweep-par.sh NAME PORT0 PROG K N0 N1` (K instances, interleaved), `failsym.py LIB TSV` names the callers of the abnormal lines |
| Soak: hours of open/close/scroll/type/iconify/resize | `soak.sh NAME PORT MINUTES` | MUI-Demo (eight sub-windows worked in), Pages, Virtual, Slidorama; a memory sample per cycle into `$ZWORK/soak/NAME.tsv`, "lost" after everything quit and `avail flush` |
| Start/quit loops of every suite program | `suite.sh ... --loops K` | K more start/quit cycles per program; `TAG/loops.tsv` (id, K, done, failed, kept) and `,loops=done/K,fail=N,kept=BYTES` in the status |
| A stock 68000 | `smallcheck.sh NAME PORT FASTKB` | fullcheck's 19 demos + MUI-Demo's sub-windows on `a600-31` with 0, 1024 or 2048 KB fast RAM |
| Settings files | `prefsfuzz.sh NAME PORT N0 N1 [PROG]` with `tools/lean/prefsmutate.py SEED FILE` | every setting the library reads, from the sources, damaged twelve ways; `WAIT=20` (a full settings file makes a start take seconds) |
| ARexx commands | `rexxfuzz.sh NAME PORT CASES` | built-ins with wrong/missing/too many/1000-character/binary arguments, unknown commands, over `wasabi arexx` |
| The string parsers (PC) | `tests/check_fuzz_parsers.py LIB` (in `make check`) | pen, frame and gradient specs and the text engine, inputs at the end of emulated RAM so an overread stops the machine; `FUZZ_CASES`, `FUZZ_SEED` |
| The MUI 3.8 settings importer (PC) | `tests/check_mui38_fuzz.py` (in `make check`) | the converter under ASAN/UBSAN on mutated files |

### What was found

- **Fault injection, MUI-Demo's start and quit (2,175 calls, every one failed once).** No crash of
  OpenMUI's: the two resets of the sweep were dos.library's own OpenLibrary inside `Open()` (ROM
  code dereferencing the NULL; failn no longer counts OpenLibrary calls made from ROM). 839 N's
  still opened the window (a class made later, a notification lost), 1,138 refused cleanly
  (MUI-Demo's own "no window"), 26 left a window that ignored its close gadget: a failed 28-byte
  AllocVec in the program's own `MUIM_Notify` of `MUIA_Window_CloseRequest`; MUI gives MUIM_Notify no
  result, ARexx QUIT still works (recorded, not a bug of ours). **Memory kept on failure**: 8-27 KB
  when the Window object could not be made (its pool, its superclass), 102 KB when the Application
  could not (its message port, signal, Dataspace, the base name's StrDup, the timer) — the children
  the program had passed in the tag list, never disposed. MUI's rule (Group.mui autodoc): a failed
  call leaves no previously created object behind. Fixed: `zune_dispose_children()` (mui_newobject.c)
  disposes the objects of the child-carrying tags where nothing has read the list yet (MUI_NewObjectA
  with no class; Group, Family, Window, Application whose superclass failed; Window's pool;
  Application's nine early failures; Scrollgroup's layout hook). The same N's keep 0 after the fix
  (`/tmp/stab1/verify-*.tsv`). Left: when intuition's own NewObjectA fails (the instance's AllocMem)
  the class's OM_NEW never ran and MUI_NewObjectA cannot tell that from an OM_NEW that ran and
  disposed them (a double free otherwise): those N's keep the children (8-27 KB in MUI-Demo). **MUI 3.8
  under the same sweep** (`MACH=a1200-31-mui38 LIB=`, its first 691 calls): no crash, and 33 N's kept
  more than 1 KB, among them the very figures OpenMUI kept before the fix (-26,720, -26,504, -23,352,
  -9,696: MUI-Demo's window contents when the Window cannot be made) and 1-7 KB cases of its own; so
  MUI 3.8 does not follow its documented rule there, and OpenMUI now does, except for intuition's
  own failure.
- **Soak** (70 minutes, 127 cycles of eight sub-windows opened and worked in, page switches,
  scrolling, typing, HIDE/SHOW over ARexx every third cycle, a resize every second): the windows
  stayed five all along; the memory in use rose from 1,900,320 to 1,930,688 bytes in the first
  hour (most of it in the first ten cycles, flat from cycle 60 on) and **after the four programs
  quit, lost 0 bytes** (avail flush before and after): working memory, not a leak.
- **The 68000**: every fullcheck demo and MUI-Demo with its eight sub-windows run and quit on the
  A600 (OS 3.1, 1 MB chip) with 0, 1 and 2 MB fast RAM, the same "lost" figures as the A1200
  (608 / 200 / AppWindow 264); MUI-Demo needs about 620 KB.
- **Settings files**: a run with a 6 s window wait reported hangs that were a slow start under load
  (a full settings file opens eight fonts and sixteen custom frames); with 20 s every mutated file so
  far starts MUI-Demo or is rejected, no reset. **ARexx**: 314 commands answered, no crash, 1,128
  bytes kept after QUIT and flush (not chased). **Parsers**: 6,000 inputs per seed, five seeds, no
  overread or leak; the importer 5,500 mutated files under the sanitizer, no finding.
- **The rules**: `-fstack-usage` of all 3,778 functions against lean: none grew (the helper has
  register arguments and is noinline; Scrollgroup reads its contents after the allocation that can
  fail, else its frame grew 160 -> 164; a class file cannot call a register-argument helper,
  gcc/classfiles.py refuses). Library file 279,116 -> 279,404 bytes (the helper, 288 bytes). No hot
  path touched (error paths only). `make check` passes with the two new checks.

### Results of the final build

- `make check`: passes (with the two new checks).
- **demopix** against MUI 3.8 (Amiberry, both sides fresh): 27 windows, 17 pixel-identical, 25
  comparable, the known differences with round 4's figures exactly (Balancing 1,085, Subtask 450,
  Slidorama 6,921, Images 2,321, Listviews 1,132, Virtual 432, InputHandler 791, Popup 30, ShowHide
  20, Layout random): no OpenMUI window changed.
- **Frames**: `-fstack-usage` of all 3,778 functions against lean, none grew; one new function
  (zune_dispose_children, 16 bytes).
- **fullcheck** (A1200 OS 3.1, Amiberry): MUI-Demo with its eight sub-windows lost 608, every other
  demo 200, AppWindow 264: lean's figures.
- **Settings-file fuzz** with the right wait: seeds 0-89 and on, every file either starts MUI-Demo
  or is refused, no reset, no hang.
- **stackrun** (FS-UAE, lean's library and this one in turn): MUI-Demo 5,196, Layout 2,268, Virtual
  2,212, Pages 2,240, Slidorama 2,304 bytes, both the same: not deeper.

## Stability round 2: fault sweeps over real programs, the start/quit loops, the code audit (2026-11-12, gates 2 and 5)

Branch `stab2` (from `lean` at f4c7c3f8). Round 1's tools run wide, a new one for real
programs, and an audit of the library's code. Amiberry 8.5 headless (A1200 OS 3.1, MUI 3.8
beside, black box) unless marked; FS-UAE for the RTG machine and stackrun. Emulator figures.

### New and changed tools

| Tool | What it does |
|---|---|
| `failreal.sh NAME PORT ID N0 N1` | failsweep.sh for a suite program: installed as suite.sh does (that program only), quit through the suite's own hooks and menus; `SAMPLES=K` spreads K N's over the count; a warm-up run after every boot (a program's first run from boot keeps what it loads: AmIRC 353 KB); `MASK=dfff` (below); `TRAPCAP=FILE` keeps trapcap running and saves its record after a reset to `NAME-N.trap` |
| `runkeep.sh NAME PORT ID [RUNS]` | what a program keeps per run, flushed: memtally (`lib` mode) dumps after each start/quit and the blocks each run added |
| `cfflush.sh NAME PORT LIB` | the regression test for the class-file reset below |
| `probe.sh SRC MACHINE PORT [LIB]`, `probe/nullchild.c`, `probe/mcfail.c` | a small C probe built, run on a machine and its output printed |
| failn | names the library whose code made the failed call (`in=NAME vec=K+OFF`, from the jump tables) |
| failsweep.sh, failreal.sh | **a reset that passed between two pings is seen**: Amiberry reboots in 2 s, and round 1 looked only at `wasabi ping` (a reset then showed as "ok", and every later N ran nothing). The marker is RAM:failn, tested by `list`'s exit code: its "not found" message names the file too, so grepping the output for it (the first cut) saw no reset either |
| suite.sh | the `--loops` figure flushed on OpenMUI (below); `ZMACH`, `BOOTOPTS`, `NORESET` for another machine copy |

**MASK=dfff (NewObjectA left out)**: intuition's NewObjectA with a class pointer runs the
class's OM_NEW; the instance is allocated in rootclass's OM_NEW, which the AllocMem hook sees
(called from DoSuperMethodA in Notify's OM_NEW). Failing the NewObjectA call itself is a
failure that never happens, and it is what kept the tag list's children in round 1 ("left
open" there: an artefact of the tool). **A program run under failn loses a constant amount per
run** that a plain start/quit does not (NList-Demo 1.7 KB, HomeBank 4.2 KB, TheBar demo9 7.3 KB,
WookieChat 52 KB under failn; runkeep.sh: 0 for each): subtract the baseline before calling a
figure a leak.

### Fault sweeps (failn, sampled): what they found

Programs: NList-Demo, NListtree-Demo, TheBar demo1, Annotate, AmIRC (IRC), LumiFTP (FTP),
HomeBank, CManager, MultiRen, MysticView-Demo, MUI's Pages, Popup and Menus demos (YAM 2.5
and Scout give no count under failn: YAM's quit is too slow for it, Scout starts a process of
its own). Three rounds: the first on lean's library, the second
with the class-file fix, the third with the MakeClass fix too; `SAMPLES` 90-170 N's spread over
each count, `FLUSH=1`, `MASK=dfff` from the second round on. About 1,000 N's gave a report
(those after an undetected reset or a program that would not end ran nothing and are not
counted; NListtree-Demo, MultiRen and MysticView-Demo gave no usable runs: the first hung at its
fifth N and stayed, failreal.sh now reboots then; the others count nothing on their task):

| Program | N's | window | refused cleanly | reset | frozen |
|---|---|---|---|---|---|
| Pages (MUI demo) | 258 | 104 | 147 | 5 (round 1: the class-file bug) | 0 |
| Popup (MUI demo) | 83 | 49 | 34 | 0 (3 in the hand runs below) | 0 |
| NList-Demo | 171 | 123 | 48 | 0 | 0 |
| TheBar demo1 | 79 | 51 | 26 | 0 | 2 |
| HomeBank | 184 | 140 | 38 | 6 (HomeBank's own, 2 without a record) | 0 |
| CManager | 94 | 23 | 71 | 0 | 0 |
| AmIRC | 62 | 41 | 18 | 1 (no record) | 2 |
| LumiFTP | 26 | 26 | 0 | 0 | 0 |
| Annotate | 20 | 17 | 0 | 3 (its own loader) | 0 |
| Menus (MUI demo) | 4 | 4 | 0 | 0 | 0 |

- **OpenMUI's, fixed: a reset at the next flush after a class file could not be loaded.** When
  the private LoadSeg of LIBS:Zune/X.mui fails, MUI_NewObjectA tries the class by name as an
  external class and OpenLibrary's the same file; ramlib runs its Resident init and the library
  stays in the list with its bases never copied in (cf_query copies them, for the library's
  private copy only). The next expunge (`avail flush`, or exec freeing memory for a failing
  allocation) ran cf_expunge's `Remove()` through a NULL SysBase: guru 8000000B, a reset (Pages,
  five resets in the first round). Fix: cf_init takes SysBase from address 4 (from the a6
  argument GCC saved a6: a frame of 4 bytes where there was none). `cfflush.sh`: lean "FAIL:
  reset", the fix "ok: no reset".
- **OpenMUI's, fixed: 250-300 KB kept after one failed class.** The most common figure of the
  sweeps (Pages, Popup, Menus, HomeBank, CManager, LumiFTP): muimaster.library itself staying in
  memory, open count 0, its delayed expunge refused. OS 3.1's MakeClass counts the new subclass
  in its superclass before its own AllocMem and leaves the count raised when that allocation
  fails (`probe/mcfail.c`: count 0 -> 1, the class not made); a built-in class with a subclass
  count is never freed, so the library stayed until a reboot. `zune_make_class()` (register
  arguments, noinline) takes the count back down; built-in classes and MUI_CreateCustomClass use
  it. The same Pages N keeps 0 bytes now (was -269,000).
- **OpenMUI's, fixed: Popasl kept its string and button, and with them the library.** Its OM_NEW
  returned before DoSuperNew when asl.library or the requester could not be had: four String and
  four Image objects stayed alive in the Popup demo (`probe/zclasses.c` lists what keeps the
  library: built-in classes with references, objects or subclasses), and the library could not
  be expunged (-270,160 bytes; -2,648 now). A class file cannot call zune_dispose_children
  (register arguments): popasl_dispose_parts(), noinline.
- **OpenMUI's, fixed: a double dispose.** Round 1's zune_dispose_children disposed every
  child-carrying tag of the whole chain; Popstring hands its string and button to Group as
  children with its own tag list after them (TAG_MORE), Listview its list, so a Group whose
  superclass failed met each of them twice. The last occurrence in the chain disposes now. Popup
  reset at two N's in the third round (rootclass's AllocMem failing under Notify's OM_NEW); after
  the fix one N reset once more with the trap recorder off and none in 16 N's with it on: left
  open, no record.
- **The programs' own**: HomeBank resets when a class cannot be made (trapcap's stack: HomeBank's
  code calling intuition's SetAttrsA on the NULL that MUI_NewObject returned); MUI's Pages and
  Popup demos wait for ever when the window's Setup fails (they do not check MUIA_Window_Open);
  Annotate's three resets are in its own loader (only 18 calls counted on its task, none of them
  OpenMUI's); TheBar.mcc keeps 9-23 KB when its own OpenLibrary/AllocMem fails; AmIRC's
  vapor_toolkit 353 KB on a first run. OpenMUI's class files are failure points MUI 3.8 does not
  have (its built-ins are inside the library), and these programs do not check every result.
- MUI 3.8 and OpenMUI both fail a Group, Window, Application, Listview and Menustrip given a NULL
  child (`probe/nullchild.c`).

### Start/quit loops (`suite.sh --loops 5`, all 181)

Lean's library, four instances, 181 programs, 5 extra start/quit cycles each after the first
run (705 cycles of 140 programs that ran; the others end by themselves or need what the test
machine lacks, as in lean's run). **No quit crash of OpenMUI's**: 139 of 140 programs ran all five
cycles clean; Voyager reset in its first loop (its own, decided in round 3 of the compatibility
work); SimpleMail's reset at quit and InstallerNG's freeze are theirs, as in lean's run. Three
programs "frozen before a window" (NewsCoaster, ViewCSV, ALI) under a load of 20: run again
alone they started and looped 5/5 (ALI ends by itself, as in lean's run). Statuses otherwise
the same as lean's last run, program by program (178 of 181).

**The kept figure needed a flush.** Unflushed, TheBar's demos "kept" 15-280 KB over five runs,
WookieChat 259 KB, CManager 170 KB; **MUI 3.8 shows the same** (TheBar demo1 137,160 bytes on
both, demo9 278,280 on both, demo3 138,752 against 130,560, WookieChat 305,176 against 259,304,
HomeBank 20,880 against 21,160, NList-Demo 19,744 against 8,680). Flushed and dumped by memtally
after each run (`runkeep.sh`), every one of the ten largest keeps 0 by its third run: libraries
and datatypes loaded again, not leaks. suite.sh now flushes the loops' figure on OpenMUI.
One steady keeper: ViewCSV, 2,952 bytes a run flushed on OpenMUI (runkeep, runs 2 and 3; memtally: pieces of MUI objects made on its own task, a Text's contents, an Area's rare block, a notification, two pens), and on MUI 3.8 17,488 bytes over five runs unflushed: objects ViewCSV makes each run and does not dispose, as far as the black box shows. Recorded, not chased.

### The code audit (gate 5)

- **Risky calls**: every sprintf/strcpy/strcat/strncpy/memcpy/CopyMem of the library read (about
  170): the copies are sized from their source (StrDup style) or bounded; the sprintf ones are
  debug-only (MYDEBUG, 64-byte buffers) or penspec's 28 bytes into 32. Clipboard text (cn_Size a
  LONG, checked > 0), settings (Dataspace's length check), ARexx (round 1's fuzz) fine.
- **Allocation results**: a scan for results not tested within three lines (47 sites read).
  Fixed: Configdata's public-screen list (an AllocVec written through unchecked).
- **Dispose and set paths**: PanelTitle freed its text and then copied the freed block when a
  program set the string it had got from it (fixed: the same pointer is left alone); Gauge's
  InfoText passed NULL to strcmp (fixed); the -Wextra implicit-fallthrough list read: Boopsi's
  get(MUIA_Boopsi_Object) fell into the default case and get() answered FALSE (fixed).
- **Integer overflow**: List's growth computed its byte size from a count that wraps for a bogus
  Insert count and then copied past the small block (fixed: a count over 0x1FFFFFFF fails).
- **Not changed, by the stack rule**: Popasl's file requester passes the string's contents to
  PathPart unchecked (a Popstring whose string object answers no contents); every form of the
  check grew Popasl_Open_Function's frame 56 -> 60/64. A String always answers; left, recorded.
- **Warnings**: `-Wall`, the library and its class files: 4 -> 0 (Area's title colour switch,
  a dead counter in the gradient drawers, Window's event cursor: a GCC false -Wdangling-pointer,
  the cursor is unlinked on every path and OM_DISPOSE clears it). `-Wextra`: about 800, almost
  all unused parameters (BOOPSI dispatchers and hooks) and sign comparisons; the sign comparisons
  in String's and List's buffer code read, none wrong. The bundled third-party classes (TextEditor,
  NList, NListtree, LoginWindow, Graph) keep their 29 `-Wall` warnings (theirs; NListtree's
  pointer-against-'\0' compares are against a constant 0, harmless).

### RTG

FS-UAE (Amiberry has no RTG modes headless), the a1200-32-mui5 machine with a 68030, the uaegfx
Zorro III board and Picasso96 3.6.3 put in by `rtg-setup.sh`, MUI 5's classes and library moved
aside, OpenMUI and the suite's programs and classes installed (`suite.sh` with `ZMACH`,
`NORESET`, `BOOTOPTS`): a 1024x1024 24-bit Workbench. The suite itself was too slow there
(FS-UAE's 68030 with the PC at load 20: a program's run took minutes, `wasabi` timed out), so
20 programs were started by hand (/tmp/stab2/rtgmanual.sh, not kept): **19 of 20 opened their
windows, drawn right, none crashed**; AmFTP's first start runs AmFTPPrefs, a process of its own
the script did not follow. The windows' sizes differ from the planar run as the screen does
(heights to 1024 lines, OS 3.2.1's fonts: NList-Demo 463x282 against 475x256, HomeBank 848x291
against 640x256, Annotate 640x640 against 640x240); CManager asked for its database folder
(a first start). Screenshots: /tmp/stab2/z/rtg-manual/.

### The rules

- **Frames**: `-fstack-usage` of all 3,779 functions against lean (`/tmp/stab2/sucmp.sh`): none
  grew; three new ones (zune_make_class 12, zune_dispose_if_last 16, popasl_dispose_parts 12
  bytes). Three fixes were reshaped for it: cf_init read SysBase from address 4 (from its a6
  argument GCC saved a6: 0 -> 4), zune_dispose_children hands the tag item to its helper as it
  handed the object to MUI_DisposeObject (other shapes: 16 -> 24 or 28), and Popasl's NULL check
  was left out (56 -> 60/64 in every form).
- **stackrun** (FS-UAE, lean's library and the final one in turn): MUI-Demo 5,196, Layout 2,268, Virtual
  2,212, Pages 2,240, Slidorama 2,304 bytes on both: not deeper.
- **Speed**: no hot path touched: the changes are on error paths (failed allocations, a failed
  MakeClass, disposal after a failed OM_NEW), in set/get of PanelTitle, Gauge's InfoText and
  Boopsi's object, and in List's growth after its early return; perfbench not run.
- **MUI 3 programs pay nothing new**: no MUI 4/5 feature added. Library file 279,404 -> 279,648
  bytes (+244), class files 333,860 -> 334,648 bytes (+788, Popasl's helper and the 52 cf_init's
  a few bytes each).
- **Clean room**: MUI 3.8 only black box (probe/nullchild.c's results, the suite on MUI 3.8);
  OS 3.1's MakeClass also black box (probe/mcfail.c).

### Results of the final build

- `make check`: passes (45 checks).
- **demopix** against MUI 3.8 (both sides fresh): 27 windows, 18 pixel-identical, 25 comparable;
  the known differences with round 4's figures exactly (Balancing 1,085, Subtask 450, Slidorama
  6,921, Images 2,321, Listviews 1,132, Virtual 432, Popup 30, ShowHide 20; Layout and
  InputHandler not comparable): no OpenMUI window changed.
- **fullcheck** (A1200 OS 3.1): MUI-Demo with its eight sub-windows lost 608, every other demo
  200, AppWindow 264: lean's figures.
- **The 181 suite programs** on six instances (2026-11-12 08:41-09:11), program by program
  against lean's last run (stab1's): 177 the same status and windows; AmIRC and TheBar demo4
  "frozen" under load and CompactWin-Demo "frozen" for lean's "exited": run again alone, all three
  as lean; HTMLtext-Demo 85x71 where lean's run had 85x256: lean's library gives 85x71 today too
  (the demo measures its text itself, "Left open"). The second run's lost figures as lean's
  (NList-Demo -1,736 on both libraries run again; EvenMore and AnimMaker vary run to run).
- **stackrun** (FS-UAE): MUI-Demo 5,196, Layout 2,268, Virtual 2,212, Pages 2,240, Slidorama
  2,304 bytes, lean's library and the final one the same: not deeper.

## Speed round 1: every common operation timed against MUI 3.8 (2026-11-12, gate 3)

Branch `speed1` (from `lean` at 146a3269). Gate 3 asks that every common operation be at least
as fast as on MUI 3.8, measured per operation on a cycle-exact emulated A1200, and that the
first program fit MUI 3.8's figure. All figures are **emulator figures** (FS-UAE 3.2.35,
a1200-31-mui38: A1200, 68EC020, OS 3.1, 2 MB chip + 4 MB fast, cycle-exact), not real hardware.

### The benchmark: tests/native/opbench.c

One binary for any muimaster.library: it asks for version 19 and uses only MUI 3.8's classes,
attributes and methods, so the same file runs on MUI 3.8 and on OpenMUI. 27 operations, each
REPS samples (9 here) of a batch, the median time per operation from the EClock. What a user
does (a button click, typing, backspace, the menu) is written into input.device
(IND_WRITEEVENT: the pointer as IECLASS_NEWPOINTERPOS/IESUBCLASS_PIXEL, buttons and keys as
RAWMOUSE/RAWKEY) and the program's own MUI loop runs until the result shows (the button's
notification fired, the string has its length, the window is on the screen and gone again),
with a 3-second guard; both toolkits take the same path from the event to the result. The
second window holds a Register group, a Popobject and is resized with ChangeWindowBox.
`opbench prof NAME N` repeats one operation for the profiler (below). It prints the main
window's IDCMP and window flags and the screen's windows while a popup is open.

| Script | What it does |
|---|---|
| `opbench.sh NAME PORT OUT [LIBDIR] [REPS]` | cold boot of a1200-31-mui38 with `uae_cpu_cycle_exact`, `uae_blitter_cycle_exact`, `uae_cycle_exact` and warp mode (the EClock counts emulated time: warp mode and the PC's load do not change it), MUI 3.8 or LIBDIR's OpenMUI, opbench, output to OUT |
| `opprof.sh NAME PORT LIBDIR OP N SECONDS` | one operation profiled: opbench waits (not running) at OP until pcsample runs, then repeats it N times; no warp, so pcsample's 20 ms ticks are emulated time |
| `pcsample-full.py SAMPLES PROGRAM LIBDIR` | pcsample.py's report with the static functions: the library's hunk symbols hold only globals, so a static function was counted under the global before it ("List__OM_SET 37%" was CalcWidths) |
| `opbench-compare.py A B ...` | outputs side by side, ratios to the first |

**Repeatability**: the same library gives the same medians to 0.1% at a PC load of 14 to 24, in
warp mode or not. Two instances of MUI 3.8 in the same session do differ for some operations
(full redraw 150.7 / 140.5 ms, create 235.2 / 239.4, register page 53.8 / 49.5, resize 220.1 /
230.1); OpenMUI's do not (149.8 / 150.0). So every figure below is from two instances at once
and then swapped (MUI 3.8 on sp-a, OpenMUI on sp-b, then the other way round); both are given
where they differ by more than 1%.

### Every operation: MUI 3.8, lean and this branch

ms per operation, median of 9 (2026-11-12 10:55-11:00, PC load 14-19; the same figures to
0.2% under load 24 and in earlier runs at load 17):

| operation (ms per operation) | MUI 3.8 | OpenMUI lean | OpenMUI speed1 | speed1 / MUI 3.8 |
|---|---:|---:|---:|---:|
| prefs+app (empty) | 89.7 / 93.7 | 47.4 | 47.2 / 48.5 | 0.50-0.54 |
| app+windows create | 235.2 / 239.4 | 254.4 | 248.2 / 257.7 | 1.04-1.10 |
| window open+close | 520.3 | 521.0 | 440.9 | 0.84 |
| full redraw | 150.7 / 140.5 | 149.8 | 149.8 | 0.99-1.07 |
| relayout | 207.3 / 197.7 | 260.1 | 195.2 | 0.94-0.99 |
| slider set | 4.04 / 4.09 | 2.91 | 2.92 | 0.71 |
| notify chain | 7.82 / 7.93 | 6.03 | 6.03 | 0.76 |
| cycle set | 2.44 | 4.58 / 4.43 | 2.79 | 1.14 |
| radio set | 15.6 | 19.6 | 9.74 | 0.62 |
| text set | 2.51 | 2.41 | 2.41 | 0.96 |
| list insert 1 | 10.3 | 33.7 | 9.11 | 0.88 |
| list insert 100 | 832.4 | 86.4 | 87.0 | 0.10 |
| list insert 1000 | 6654.4 | 475.7 | 475.9 | 0.07 |
| list active | 21.2 | 22.5 | 21.0 | 0.99 |
| list scroll line | 14.6 | 17.6 | 15.7 | 1.07 |
| list scroll page | 44.4 | 43.1 | 41.6 | 0.94 |
| list sort 1000 | 659.2 | 110.9 | 109.2 | 0.17 |
| button click | 22.3 / 22.6 | 21.0 | 21.0 | 0.93 |
| string type | 7.75 / 7.90 | 10.2 | 9.34 | 1.18-1.20 |
| string backspace | 7.66 / 7.79 | 9.99 | 9.13 | 1.17-1.19 |
| menu open+close | 13.2 | 20.0 | 13.1 | 1.00 |
| iconify | 83.6 | 79.9 | 79.5 / 81.0 | 0.94-0.97 |
| uniconify | 446.0 | 795.3 | 371.5 | 0.83 |
| register page | 53.8 / 49.5 | 59.0 / 57.7 | 53.4 / 54.8 | 0.99-1.11 |
| popup open+close | 120.0 | (popup on another screen) | 120.0 | 1.00 |
| window resize | 220.1 / 230.1 | 220.5 | 220.1 | 0.96-1.00 |

At least as fast as both MUI 3.8 instances now: 19 of the 26 operations (lean: 12); as fast as
one of them: a full redraw and a register page (MUI 3.8's other instance is 7-8% faster there).
Slower: typing and backspace (1.17-1.20), a Cycle set (1.14), a list scroll by one row (1.07),
creating the application with both windows (1.04-1.10). Before this branch: list insert 1 3.26, uniconify 1.78, menu 1.52, cycle 1.88, string
1.32, relayout 1.26, radio 1.26, list scroll line 1.20, register 1.10.

### What was slow, and the fixes (in the order found, biggest ratio first)

| commit | operation | cause | before -> after (MUI 3.8) |
|---|---|---|---|
| a6280e3b List | list insert 1 (list shown) | `CalcDimsOfEntry` reported every new entry as a height change (its own height grows from 0 as it is measured), so every insert repainted the whole list. Only a new maximum row height counts now; an insert that changes no height, column width or visible count repaints only the rows from it to the bottom of the view, none below the view, all of them (one background) from the first visible row | 33.6 -> 9.1 ms (10.3) |
| 917501f6 List | relayout (200 entries) | List's AskMinMax measured every entry's text at every relayout. `LIST_DIMSVALID` keeps CalcWidths' results until a method that can change them (entry changes, events, drops, a hook or column set; format and title redraw everything); the clear sits in the dispatcher's cases, not before the switch (a call per method cost sort 1000 +14%, a tag scan per OM_SET list active +2%) | 260 -> 195 ms (207 / 198) |
| 917501f6 Window | menu open+close | IDCMP_MENUVERIFY (there for MUI 4/5's `MUIM_Menustrip_WillOpen`) made intuition wait for the program's task at every menu opening. MUI 3.8's windows do not ask for it (their IDCMPFlags: `0x034c076e`), so MUI 3 programs' windows do not (`Window_EventsMask`) | 20.0 -> 13.1 ms (13.2) |
| 158dd434 List | uniconify, window open | a setup measured every entry again although nothing changed: the font (pointer, size) and the line spacing are kept with the sizes (in the pool-size fields only OM_NEW uses: no memory) and compared; lists with object columns or images measure again | uniconify 790 -> 372 ms (446), open+close 521 -> 441 (520) |
| e077ef5c Radio | radio set | MUIA_Selected went to each entry's row group, which passed it to the image and the label (each redrew) and then redrew itself and both again for its own selected state, which nothing shows; the image and the label are set directly (`Radio_SelectRow`). radiopix: MUI 3.8, lean and this branch give the same pixels after two sets | 19.6 -> 9.7 ms (15.6) |
| e077ef5c, 92c80d3b Group | cycle set, register page | a page switch in redraw-without-clear mode built a region of the group minus its children and installed it to paint a background the new page covers entirely (`group_page_covers`: skipped then, the same pixels); and Group__OM_SET sent every page an OM_SET of tags it had turned into TAG_IGNORE (`group_forward_filter`: not passed on when nothing is left) | cycle 4.6 -> 2.8 ms (2.4); register 59.0 -> 53.4 (53.8 / 49.5) |
| 38e32d2b List | list scroll line, list active | a scroll installed the entry clip at once (two InstallClipRegion, about 1.5 ms on OS 3.1) for the cut-off last row MUI 3.9 shows; MUI 3.8 shows whole rows, so a scroll whose rows all end inside the area clips like a cursor move, only for a row that needs it | scroll line 17.6 -> 15.7 ms (14.6), list active 22.5 -> 21.0 (21.2) |
| e077ef5c, 38e32d2b, e0bcc2dd Window | typing, backspace | every key event asked commodities' MatchIX for all 23 MUI keys (now only those whose code can match, `MatchMuiKey`); a released key nobody eats was offered to every parent up to the application, a walk of the handler list and a get of MUIA_Parent per level (`KeyHandlerAbove` first: none of them has a key handler) | 10.2 -> 9.3 ms (7.8) |
| b0a29b88 Popobject | popup open+close | not a speed problem: **the popup opened on the default public screen** when its window had MUIA_Window_Screen (a program on its own screen), behind the program; MUI 3.8 opens it on the parent's screen (opbench lists the screen's windows: MUI 3.8's 344x76 borderless popup is there, lean's is not). Fixed (`Popobject_OpenWindow`); lean's 140 ms were a window opened elsewhere | (popup elsewhere) -> 120.0 ms (120.0) |

**Assembly**: none. The profiles of what is left show OS time (graphics, layers, exec's allocator:
ROM:07200, ROM:3d500, ROM:00c00 are 30-60% of every sample set) and MUI's method dispatch spread
thinly over many functions; no loop of ours where hand-written 68000 code would pay clearly.

**What is still slower** (profiles in `opprof.sh`, not changed): typing (+1.5 ms a key: the key
event path, String's own handling and the window's other key handlers, which MUI's rules give
every key nobody eats; HandleRawkey's FindAreaObject walk of the whole tree per key), the Cycle
(Hide, a layout of the page group and Show for a text change), the row scroll (ScrollRaster and
the scroller's own clip), creating objects (one AllocMem per object where MUI 3.8 allocates from
pools: a memory trade-off).

### Memory (MUI-Demo cold, OS 3.1 + 4 MB fast, FS-UAE, the same session, bytes)

| | first program | each further | library alone |
|---|---:|---:|---:|
| MUI 3.8 | 460,296 | 210,632 / 218,888 (it alternates) | 238,520 |
| lean | 465,024 | 204,576 | 271,504 |
| speed1 | 465,872 | 204,512-204,576 | 272,352 |

- The gate's "474 KB" was an older build; lean is 4.7 KB above MUI 3.8 in this session, this
  branch 5.6 KB (its code is 848 bytes larger: the helpers that keep the frames as lean's, the
  size cache, the filters). Each further program stays 6-14 KB below MUI 3.8.
- **The gap is library code, all of it.** The library's 3 hunks take 244,948 bytes in memory
  (code 241.7 KB; data 376 bytes and BSS 2,940); MUI 3.8's three libraries 204.5 KB plus 9 KB
  it allocates in the opener's Open ("Memory per program" above). On top of the library a
  first MUI-Demo costs OpenMUI 193.5 KB and MUI 3.8 221.8 KB.
- **Class files at start**: MUI-Demo loads Dirlist, Floattext, Gauge, Scale and Volumelist
  (17.8 KB, seen with pcsample's SEG list one second after start); it creates objects of all
  five at start (its sub-windows are built with the main window), so none can wait.
- **Per-open allocations**: 1.3 KB (the base); nothing else at OpenLibrary.
- **Next candidates** (not done this round): pointer.c (2.5 KB of code: MUI 4/5's pointer
  shapes, MUIA_PointerType is V20; normal and busy pointers are intuition's) into the Zmui45
  module, with check_pointer.py taught to load it as check_string_selection.py does; more of
  List and Window's MUI 4/5 parts. Together not yet 5.6 KB.

### The rules

- **Frames**: `-fstack-usage` of every function against lean (every `.su` line of both builds compared): none
  larger. Seven new noinline helpers keep them so: group_draw_page_background 60,
  group_forward_filter 20, Radio_SelectRow 48, MatchMuiKey 20, KeyHandlerAbove 0,
  Popobject_OpenWindow 60 (the tag list that was in the open hook), the line spacing in the
  stored font key instead of a compare in List's Setup. Smaller: List__MUIM_AskMinMax 48 -> 44,
  List__MUIM_Insert 84 -> 80, Radio__OM_SET 60 -> 52. Traps met: GCC's IPA-SRA drops an
  unused return value (CalcVertVisible.isra 76: using its result made it 80, always_inline
  made its callers 20-32 larger), a check added to a recursive method costs 4 bytes per level.
- **stackrun** (FS-UAE, lean's library and the final one in turn): MUI-Demo 5,196, Layout 2,268,
  Virtual 2,212, Pages 2,240, Slidorama 2,304 bytes on both: not deeper. One path is deeper by a
  helper: a Popobject's opening (Popobject_OpenWindow's 60 bytes under the open hook, which
  kept its 88); stackrun opens no popup.
- **MUI 3 programs pay nothing new**: no MUI 4/5 feature added; MUI 3 programs lose a MUI 4/5
  cost (MENUVERIFY).
- **Clean room**: MUI 3.8 only black box: its timing, its windows' IDCMP and window flags, the
  windows on the screen while its popup is open.

### Results of the final build

- `make check`: passes (after every commit too).
- **demopix** against MUI 3.8 (both sides fresh, Amiberry): 27 windows, 18 pixel-identical, 25
  comparable, every count as `stab2`'s final run (Layout 3,338 -> 3,335: its random buttons).
- **listclip** (extended: inserts while shown at the bottom, inside the view, a wide one, at the
  top; a scroll by a row and by a page; a close and reopen; each also after a full redraw):
  lean and this branch give the same 4,181 row checksums, and every incremental phase equals
  its full redraw. **radiopix set** (two sets after opening): MUI 3.8, lean and this branch the
  same pixels.
- **fullcheck** (A1200 OS 3.1): MUI-Demo with its eight sub-windows lost 608, every other demo
  200, AppWindow 264: lean's figures.
- **The 181 suite programs** on six instances (2026-11-12 10:47-11:21, Amiberry), program by
  program against `stab2`'s final run (lean): 175 the same status and windows. The six others
  run again alone on lean's library and this branch's: the same on
  both: TheBar demo8 "frozen" in this run under load, "ok" alone; CompactWin-Demo "exited" alone
  on both (lean's run: "frozen"); AmIRC and TheBar demo4 "ok" where lean's run had "frozen" (load,
  as `stab2` found); SimpleMail frozen at quit on both; HTMLtext-Demo 85x71 on both (the 85x256
  of this run is the flip `stab2` described: the demo measures its own text). Second-run
  "lost": NList-Demo -2,000 against lean's -1,736 (NList-Demo 1.0.2: -2,000 / -1,472), and in
  five start/quit loops (`--loops 5`) both libraries keep the same -8,680: no growth per run.
- **Memory** (`m.sh`, FS-UAE, above): first program 465,872, each further 204,512-204,576,
  library alone 272,352 bytes.

## Speed round 2: typing, Cycle, the row scroll, creation, and the first program (2026-11-12, gate 3)

Branch `speed2` (from `lean` at 1f1c4408, speed round 1 merged). What round 1 left: four
operations slower than MUI 3.8 in `opbench` and the first program 5.6 KB above MUI 3.8's. Same
tools and rules as round 1; all figures are **emulator figures** (FS-UAE 3.2.35,
a1200-31-mui38, cycle-exact: A1200, 68EC020, OS 3.1, 2 MB chip + 4 MB fast), not real hardware.

### What was slow, found by leaving parts out

The profiles of round 1 spread the time thinly; this round measured by building the library
with one part left out (`-DZEXP=n`, never committed) and timing it, which names the cost of a
part exactly:

| part left out (experiment) | operation | ms |
|---|---|---|
| the other handlers and control characters after the active object | string type | 9.15 -> 8.57 |
| MUIA_Window_InputEvent's set | string type | 9.15 -> 8.81 |
| (after the first fixes:) HandleRawkey's walk of the active object's parents | string type | 8.68 -> 7.77 |
| the page layout at a page switch | cycle set | 2.79 -> 2.43 |
| the redraw at a page switch | cycle set | 2.79 -> 1.16 |
| the ScrollRaster | list scroll line | 15.7 -> 8.9 |
| its fill of the uncovered rows (ScrollRasterBF) | list scroll line | 15.7 -> 15.1 |
| the scrollbar update | list scroll line | 15.7 -> 10.4 |
| the prop gadget's drawing inside it | list scroll line | 15.7 -> 12.4 |

### The fixes (before -> after, MUI 3.8's two instances)

| commit | operation | cause and fix | ms |
|---|---|---|---|
| 771c17c7 Window | string type, backspace | **a key went to the active object twice and to a parent group twice**: HandleRawkey walked the active object's parents starting with the active object again, then offered the key to every other handler, a parent included. `tests/native/keyoffers.c` (black box: active object A in a group G with a key handler, another object O with the higher priority, nobody eats): MUI 3.8 and MUI 5 both call A, O, G once each, for the press and the release ("AOG/AOG"); lean called A, A, G, O, G. The walk is gone: after the active object the other handlers in the list's order, as MUI does. Also: MUIA_Window_InputEvent's set calls Notify's OM_SET directly for the Window class itself (a subclass still gets the set); the event and the MUI key are made in a helper (HandleRawkey's frame 160 -> 128); ConvertKey keeps the answer for the same event (a key was converted 3-5 times); the active object's check walks its parents to the root before asking the whole tree (`ActiveInTree`); List's key handler returns at once for a key that is no MUI key and no wheel | type 9.33 -> 7.77 (7.88 / 7.59), backspace 9.07 -> 7.61 (7.79 / 7.51) |
| 6aab8d1d Group | cycle set | a page switch laid out every page of the group, although every layout of a page group lays out all its pages and a changed page is laid out by RecalcDisplay: `group_page_laid_out` skips the layout when the new page already has the box the layout would give it (only for the Group class itself without title or virtual area: Register selects its tab in its layout); an update-only group draw no longer collects its children for gaps it fills only when it paints its background | 2.79 -> 2.38 (2.44 / 2.44) |
| 4fdda9d1 List, Scrollbar | list scroll line, list active | the scrollbar sync of a new position sent four tags (units, entries, visible, position) through Scrollbar, Group, Area, Notify and Prop on every step; the position alone now (`List_SyncVertFirst`; the others are given with the layout and by their own notifications); Scrollbar passes MUIA_Prop_DeltaFactor straight to its Prop; ScrollRasterBF: the uncovered rows are painted right after anyway, so their fill was a blit for nothing | scroll line 15.7 -> 14.35 (14.63 / 14.64), list active 21.0 -> 19.3 (21.1) |

Taken back, both measured alone against their parent (c66f3183, then 7cca4b92 and ea375b7d):
sharing the common Text preparse strings ("\33c", "\33r", "\33l": an AllocVec of four
bytes per button and label, 13 of an application's 150 allocations) made window open+close 4-5%
slower (441 -> 457-461 ms), iconify 3%, creation 2-4%, for 120 bytes of the first program. Not understood: nothing reads the preparse pointer; perhaps
where the small free blocks end up in exec's free list, or the 68020's 256-byte instruction
cache meeting other code. And an image spec given as a built-in string ("6:17", Cycle's arrow)
as the table's string instead of a copy: an allocation less per such image, but its 236 bytes of
code put the first program at 460,400, above MUI 3.8's 460,296.

### Every operation: MUI 3.8, lean and this branch

ms per operation, median of 9 (2026-11-12 14:14-14:16 and lean 14:01-14:05, PC load 17-28; the
EClock counts emulated time), MUI 3.8 and speed2 on two instances at once, then swapped:

| operation (ms per operation) | MUI 3.8 | OpenMUI lean | OpenMUI speed2 | speed2 / MUI 3.8 |
|---|---:|---:|---:|---:|
| prefs+app (empty) | 93.7 / 90.2 | 48.2 / 47.7 | 48.3 | 0.52-0.54 |
| app+windows create | 239.0 / 235.5 | 260.1 / 253.9 | 253.5 | 1.06-1.08 |
| window open+close | 521.2 | 440.0 | 441.0 | 0.85 |
| full redraw | 150.6 | 150.0 | 149.8 | 0.99 |
| relayout | 207.1 | 195.5 | 194.3 | 0.94 |
| slider set | 4.04 | 2.91 | 2.91 | 0.72 |
| notify chain | 7.82 | 6.03 | 6.02 | 0.77 |
| cycle set | 2.44 | 2.79 | 2.38 | 0.98 |
| radio set | 15.6 | 9.74 | 9.73 | 0.63 |
| text set | 2.50 | 2.41 | 2.42 | 0.97 |
| list insert 1 | 10.3 | 9.24 / 9.10 | 8.50 | 0.82 |
| list insert 100 | 831.3 | 86.9 | 85.3 | 0.10 |
| list insert 1000 | 6654.7 | 477.0 | 472.9 | 0.07 |
| list active | 21.1 | 21.3 / 21.1 | 19.3 | 0.91 |
| list scroll line | 14.6 | 15.7 | 14.4 | 0.98 |
| list scroll page | 44.4 | 41.7 | 40.0 | 0.90 |
| list sort 1000 | 658.1 | 108.6 / 110.3 | 110.1 | 0.17 |
| button click | 23.1 / 22.4 | 21.1 | 21.1 / 21.5 | 0.92-0.95 |
| string type | 7.46 / 7.84 | 9.36 | 7.77 | 0.99-1.04 |
| string backspace | 7.39 / 7.68 | 9.14 | 7.60 | 0.99-1.03 |
| menu open+close | 13.2 / 13.4 | 13.2 | 13.2 | 0.98-1.00 |
| iconify | 87.2 / 83.7 | 80.2 | 79.9 / 78.9 | 0.91-0.95 |
| uniconify | 448.9 | 376.2 / 372.2 | 373.9 | 0.83-0.84 |
| register page | 53.7 | 54.5 | 52.8 / 53.4 | 0.99 |
| popup open+close | 120.0 | 120.0 | 120.0 | 1.00 |
| window resize | 230.1 | 220.1 | 220.2 | 0.96 |

**At least as fast as both MUI 3.8 instances: 23 of 26** (round 1: 19, lean before it: 12). Typing
and backspace are within MUI 3.8's own spread: its two instances gave 7.46 / 7.84 ms here and
7.59-7.90 in four other runs of the day, OpenMUI 7.77 on both (0.99-1.04). Slower: creating the
application with both windows, 1.06-1.08 (below). MUI 3.8's full redraw and register page were
140.9 / 49.5 ms on one instance in round 1; both instances gave 150.6 / 53.7 here.

### Application creation and object pools

`tests/native/alloccount.c` (black box: exec's AllocMem and FreeMem patched with SetFunction
while an application of 37 objects is made and disposed; `alloccount trace` lists each
allocation's size and caller): **MUI 3.8 53 allocations (9.3 KB), OpenMUI 150 (14.2 KB)**. MUI 3.8
pools its objects. Tried here: Notify taking rootclass's part of OM_NEW and OM_DISPOSE (the
_Object header and the instance from an exec pool, the class's object count kept), the
notification nodes and lists from the same pool: 150 -> 86 allocations, app+windows create 255 ->
244 ms (puddles 8 KB/2 KB; 4 KB/1 KB 245, 2 KB/512 bytes 248, 16 KB/4 KB 247). **Not in**: the
first program (MUI-Demo cold) grew by 3.1 KB (4 KB puddles) or 6.8 KB (8 KB), which the pooling
rule forbids (memory per program not worse); each further program shrank 1.9 KB with 8 KB puddles
and alternated 207.1 / 203.0 KB with 4 KB ones. Text's contents from the pool too was slower
(250.6 ms). The code is kept in the round's notes (`/tmp/speed2/notify.c.pool`, not in the
repository); with more library code moved out it could pay for its puddles.

opbench itself: the create operations left a dangling application pointer, so `opbench prof
"app+windows create" N` disposed it twice at the end and reset the machine (fixed, c66f3183;
the timings do not change).

### The first program: MUI 4/5-only and AROS-only code into Zmui45

| commit | moved into `Zmui45.mui` (or out of the library) | library code |
|---|---|---|
| fcb831d7 | MUIA_PointerType's drawn shapes (V20; `pointer45.c`): the library keeps the normal, busy and borrowed pointers and the freeing; `check_pointer.py` loads `Zune/Zmui45.mui` beside the library into its 68000 harness and also checks the normal pointer without the module | 241,848 -> 239,536 |
| b1f4cecf | Text's shortening and marking (MUIA_Text_Shorten, a List format's ELIDE, MUIA_Text_Marking; V20; `textmark45.c`: a one-line text that fits is still drawn by the library, so a fitting ELIDE cell never calls the module); MUI 5's RGB/alpha text pens (`rtgtext45.c`); MUI_MakeObject(MUIO_ImageButton), an AROS extension (`makeobj45.c`); ZuneProcessPixelArray into Dtpic.mui (its only user); the gradient to-string debugging functions (a stray MYDEBUG built them) | -> 235,488 |

With the speed fixes the final library's code is **236,160 bytes (lean 241,848, -5,688)**, data
396 (the key cache), BSS 2,940; the stripped file 252,624 (258,432). Zmui45.mui 7,828 -> 14,836
bytes; Dtpic.mui +236.
The MUI 5 probes that use the moved code pass on the final library as on lean (text, marking,
text_escape, pointer: 89 sets, list_format, image, string, menu; rtg and textinput need parts the
test machine lacks, on both).

Memory (MUI-Demo cold, OS 3.1 + 4 MB fast, `m.sh`, FS-UAE, the same session, bytes):

| | first program | each further | library alone |
|---|---:|---:|---:|
| MUI 3.8 | 460,296 | 210,632-210,696 / 218,824-218,888 (it alternates) | 238,520 |
| lean (speed round 1) | 465,872 | 204,512-204,576 | 272,352 |
| speed2 | **460,208** | 204,512-204,576 | 266,688 |

The first program is within MUI 3.8's figure now, by 88 bytes; each further program 6-14 KB
below it.

### The rules

- **Frames**: `-fstack-usage` of every function against lean: none larger (3,944 functions);
  smaller: HandleRawkey 160 -> 128, ZuneSetPointer 152 -> 36, zune_text_draw_shortened 32 -> 20,
  ConvertKey 32 -> 28, Dtpic's clone_bitmap 168 -> 152. New noinline helpers: WindowInputEvent
  76, ActiveInTree 16, MapKey 32, group_page_laid_out 32, List_SyncVertFirst 32, draw_fitting 28;
  in Zmui45 the moved functions keep lean's frames (line 28/24, arrow 84, box 64). Traps met:
  List_Function grew 48 -> 52 with the new case inline (moved into a helper); Notify__OM_SET grew
  88 -> 92 when the pool's free took two arguments where FreeVec took one; HandleRawkey grew 160 ->
  168 with a call taking the event's address (the event moved into the helper instead).
- **stackrun** (FS-UAE, lean's library and the final one in turn): MUI-Demo 5,196 -> 5,056 bytes,
  Layout 2,268, Virtual 2,212, Pages 2,240, Slidorama 2,304 on both: not deeper. Two paths are
  deeper by a helper and stackrun does not reach them: a MUI 4/5 program's drawn pointer shape
  (the module call under ZuneSetPointer, 36 + the stub + 128 against lean's 152) and an elided
  text drawn by the module (zune_text_draw_shortened 20 + the stub + 32, then text_shortened's
  228 as lean's).
- **MUI 3 programs pay nothing new**: the moved code is only reached through V20 attributes,
  MUI 5 escapes or AROS's MUIO_ImageButton; the LoadSeg trace of fullcheck (MUI-Demo with its
  eight sub-windows and the 18 other MUI 3.8 demos, `snooplog.sh`) shows no Zmui45.mui, only the
  class files they use (Balance, Boopsi, Dirlist, Floattext, Gauge, Knob, Levelmeter,
  Numericbutton, Pendisplay, Popasl, Poppen, Register, Scale, Scrollgroup, Volumelist). MUI 3
  programs gain the key order of MUI 3.8 (a key no longer offered twice).
- **Clean room**: MUI 3.8 and MUI 5 only black box: their timing, the order and count of their
  key handler calls (keyoffers), their allocation count (alloccount).

### Results of the final build (ea375b7d)

- `make check`: passes (after every commit too).
- **opbench**: the table above (MUI 3.8 and the final build on two instances, swapped).
- **demopix** against MUI 3.8 (both sides fresh, Amiberry): 27 windows, 25 comparable, every count
  as round 1's final run except ShowHide, 20 -> 0 differing pixels (pixel-identical to MUI 3.8
  now; the Group update draw); Layout's random buttons and InputHandler's animation are not
  comparable, as before.
- **pagepix** (Cycle, Register and a page group switched through their pages, before and after a
  resize: 20 checksums), **scrollpix** (a list scrolled by rows and pages, active entries: 17
  checksums) and **listclip** (4,181 row checksums): lean and this branch the same.
- **keyoffers**: MUI 3.8, MUI 5 and this branch "AOG/AOG" (lean "AAGOG/AAGOG").
- **MUI 5 probes** on the final library: text, marking, text_escape, pointer (89 sets),
  list_format, image, string, menu pass as on lean.
- **fullcheck** (A1200 OS 3.1): MUI-Demo with its eight sub-windows lost 608, every other demo
  200, AppWindow 264: as round 1.
- **The 181 suite programs** (four instances, Amiberry, 14:07-14:53, PC load 17-38; run on the build
  before the two take-backs, which differ only in Text's preparse copies and the image spec
  strings), program by program against round 1's final run: 178 the same status and windows.
  The three others alone on lean's library and the final one (rerun): the same on both (IBrowse
  2.5 and TheBar demo6 "frozen" in the full run under load, "ok" alone; TheBar demo8 "ok" where
  round 1's run had "frozen"). AnimMaker resets at its quit now and then on both: lean once in
  three runs, the builds of this branch two to four times in six (b5 never, b2 and b7 twice):
  its own or a latent bug that memory layout brings out, not this branch's (left open).
- **Memory** (`m.sh`, FS-UAE, above): first program 460,208, each further 204,512-204,576 bytes.

## AnimMaker's resets and the Register page pixel (2026-11-12, branch `animfix`)

Two things speed round 2 left open. Amiberry 8.5 headless unless marked; MUI 3.8 black box only;
AnimMaker (gfx/edit/BF_AnimMaker.lha, its source is in the archive) read for interoperability.

### The Register page pixel: fixed

`tests/native/pagepix.c` on lean: "register 3" (the Register group back on its first page) gave
another checksum than "open"; MUI 3.8 gives the opening's. A variant that keeps the opening's
pixels and lists the ones that differ (`/tmp/animfix/tools/pagediff.c`, not kept) found one:
the bottom-right corner of the line under the tabs, shadow at opening, shine afterwards. When a
tab stops being the active one, Register erases it from its left edge minus 2 for its width plus
5 and then draws the shine line under it to the erased width plus one pixel; for the last tab of
a row that pixel is the frame's shadow corner. The line now ends where the erase ends (the
active tab clears the row line up to that same pixel). pagepix: "register 3" and "pagegroup 3"
now equal "open" in both rounds, as on MUI 3.8; the other 17 checksums as lean's. demopix: every
OpenMUI shot byte-identical to speed round 2's except Layout (its random buttons); ShowHide 20
on MUI 3.8's side this run (lean's library gives 20 too, OpenMUI's shot is the same file as
speed round 2's: MUI 3.8's side varies, as noted in production.md). Frames: none changed
(`-fstack-usage`, 4,056 functions); no hot path (a page switch draws one line one pixel
shorter); Register.mui only, the library file unchanged. **The suite's mui3 group** (100
programs, four instances, 2026-11-12 16:20-17:05) against speed round 2's final run: 95 the
same status and windows; TheBar demo6 and IBrowse 2.5 "ok" where that run had "frozen" (load, as
it noted); TheBar demo4, MUIbase and Fiasco "frozen" under load, run again alone on lean's
library and this build: "ok" with speed round 2's windows on both.

### AnimMaker's resets: AnimMaker's own, on MUI 3.8 as often

**Rate.** `/tmp/animfix/tools/animloop.sh` (not kept: suite.sh's install, then per boot two
start/quit runs as suite.sh's first and second run, the trap recorder running, RAM:trapcap as the
reset marker): **lean's library 25 resets in 405 boots (6.2 %), MUI 3.8 9 in 140 (6.4 %)** on
Amiberry; FS-UAE lean 2 in 30, MUI 3.8 0 in 30 (too few to tell apart). With the missing ghost
images (`ButtonBankg.bsh` etc., which AnimMaker asks Toolbar.mcc for) copied in: 7 in 105, no
change. A reset comes **while the windows open or just after** (the memory map taken after the
first window was often already lost), mostly in the second run of a boot, sometimes in the
first; the suite saw it "at quit" because it notices the reboot only then.

**What the crashes are.** Different every time (trapcap): PC in data (illegal instruction, line
A, address error), an NList.mcc Group's layout hook gone (CallHookPkt into nothing), intuition's
NewObjectA given a class whose memory is free or reused: once OpenMUI's own Application class
(alive, in OpenMUI's list, its memory in a free chunk), once NListtree's per-object NodeImage
class (NListtree makes a TreeImage and a NodeImage class in each object's OM_NEW and deletes
them in its OM_DISPOSE). MUI 3.8's resets look the same (PC in zeroed memory with NList and
NListtree code on the stack, privilege violations during start-up).

**What was ruled out** (tools in /tmp/animfix/tools, not kept): no double free (memcheck with an
added check that a FreeMem's block overlaps no free chunk: no hit in 25 boots with 3 resets); no
FreeMem, FreeVec or FreeClass over a live class before the bad NewObjectA (a watcher patching
intuition MakeClass/FreeClass/NewObjectA and exec FreeMem/FreeVec); OpenMUI's library life cycle
normal in every reset (a debug build writing its opens, closes, expunges, class makes and frees,
external class opens, closes and identity drops, failed object creations and disposed children
into a ring in chip RAM: no flush, no expunge, no class freed, no failed creation before the
resets; the event sequence of a reset boot equals that of a clean one up to the crash); MUI's
own method traffic into AnimMaker's classes the same in kind and order on both libraries
(mccspy, as for Voyager); the dispose order (FrameBuffer before its NListtree, forward) the same
on both. So a write into memory that is not AnimMaker's (or its classes') any more, timing
dependent, on both libraries: not OpenMUI's, and OpenMUI does not make it more frequent.

**AnimMaker's own bugs found on the way** (read in its source and the ROM): FrameBuffer's
PrepareLayer takes its Layer_Info by value, so the object keeps NULL and its OM_DISPOSE calls
`DisposeLayerInfo(NULL)` twice per quit; OS 3.1's DisposeLayerInfo then decrements the byte at
address 0x5A and, when that goes negative (after about eleven calls: byte 0x0A on the A1200
Kickstart 3.1), frees the long at 0x62 and clears it, which wipes half of the level 1 interrupt
vector (a reset at the next level 1 interrupt; trapcap's moved VBR hides it). That needs about
six quits on one boot, so it is not this reset but would hit `--loops 5` runs. The TmpRas is
declared 150,000 bytes over a 19,200-byte AllocRaster buffer; Spline asks AllocMem for
0xFFFFFFB0 bytes on every draw of an empty layer; the two Layer_Infos and the 2 x 150 KB
bitmaps leak every run.

## Speed round 3: against MUI 5, the OS calls per operation, the GetAttr calls (2026-11-12, gate 3)

Branch `speed3` (from `lean` at a755b3c1). Three steps: OpenMUI timed against real MUI 5, a
black-box count of the operating-system calls each operation makes on MUI 3.8, MUI 5 and
OpenMUI, and the biggest wastes the counts showed fixed. All figures are **emulator figures**
(FS-UAE 3.2.35, cycle-exact; a1200-31-mui38: A1200, 68EC020, OS 3.1, MUI 3.8; a1200-32-mui5:
A1200, 68EC020, OS 3.2.1, 2 MB chip + 8 MB fast, MUI 5 21.227), not real hardware.

### New and changed tools

| Tool | What it does |
|---|---|
| `opbench vN` | opens muimaster.library version N (default 19); `v21` gives OpenMUI's MUI 5 identity |
| `opbench count` | after each operation a `calls` line: every OS call it made (tests/native/syscount.h) |
| `opbench time` | the same with the EClock time inside each top-level call (two ReadEClock per call: the operation's own time is then not comparable) |
| `opbench count who=NAME` | each top-level call of NAME with its return addresses into the library; `syscount-who.py OUT BUILD [OP]` names them from the link map (for RectFill also the pixels each caller fills) |
| "text shorten set" | a MUI 5 operation (only when opened as version 20 or higher): a Text with MUIA_Text_Shorten (V20) set 100 times |
| `opbench.sh` | `MACH=a1200-32-mui5` (OpenMUI in place of MUI 5: MUI:Libs moved aside, so no MUI 5 file is found), `ARGS=` opbench's options |
| `syscount-compare.py` | runs side by side: per operation the top-level calls per function (`-a` all calls, `-t` the time, `-s` one summary line) |
| `tests/native/disabledget.c` | does a window ask an event handler's object whether it is disabled? (below) |

**How the count works** (black box): about 130 functions of graphics, layers, intuition, exec,
utility, keymap and commodities are patched with SetFunction; each gets a 12-byte stub
(`move.l #index,-(sp); jmp sc_common`) made at run time. A call counts when counting is on (only
inside an operation's timed part) and comes from opbench's task. *Top level* means no other
counted function is running for the task: what the program and the library ask for themselves,
not what an OS function calls inside (AllocVec's AllocMem, intuition's gadget drawing). The
BOOPSI entries (NewObjectA, DisposeObject, SetAttrsA, GetAttr) and CallHookPkt only call back
into the classes (opbench's own `set()` is a SetAttrsA), so what runs inside them still counts
as top level. Signal, PutMsg, ReplyMsg and Cause are not patched (an interrupt may call them).
Traps met: the BOOPSI entries had to be "pass-through" (everything was inside opbench's
SetAttrsA); SetGadgetAttrsA must not be (intuition's prop gadget drawing then counted as the
library's); two runs with the same instance name on two machines collide (amiga-test keeps one
copy per name); with `who=RectFill` the OS 3.1 machine reset once while printing (not seen
without `who`).

### OpenMUI against MUI 5 (step 1)

ms per operation, median of 9, a1200-32-mui5 on both sides (OS 3.2.1): MUI 5 on its machine,
OpenMUI in place of MUI 5 opened as version 21 (its MUI 5 identity) and as 19 (MUI 3.8's), two
instances, then swapped (2026-11-12 22:00-22:15):

| operation | MUI 5 | OpenMUI as 21 | OpenMUI as 19 | as 21 / MUI 5 |
|---|---:|---:|---:|---:|
| prefs+app (empty) | 313.9 / 302.0 | 49.0 / 52.2 | 50.2 | 0.16-0.17 |
| app+windows create | 586.8 / 577.9 | 235.9 / 249.8 | 234.2 | 0.40-0.43 |
| window open+close | 1040.8 / 1026.6 | 481.0 / 482.1 | 480.2 | 0.46-0.47 |
| full redraw | 206.3 / 206.6 | 156.8 / 156.9 | 155.2 | 0.76 |
| relayout | 317.1 / 317.0 | 204.4 / 204.3 | 201.5 | 0.64 |
| slider set | 6.77 / 6.76 | 3.02 / 3.03 | 2.85 | 0.45 |
| notify chain | 12.8 | 6.26 / 6.25 | 5.92 | 0.49 |
| cycle set | 2.75 / 2.73 | 2.40 / 2.39 | 2.39 | 0.87 |
| radio set | 11.9 | 9.74 | 9.75 | 0.82 |
| text set | 2.25 | 1.68 | 1.68 | 0.75 |
| list insert 1 | 22.9 / 22.8 | 9.39 / 9.36 | 8.50 | 0.41 |
| list insert 100 | 2036.0 / 2036.5 | 87.3 / 87.0 | 85.2 | 0.04 |
| list insert 1000 | 20253 / 20270 | 477.0 / 477.7 | 475.5 | 0.02 |
| list active | 39.2 / 39.3 | 19.8 / 19.7 | 19.0 | 0.50 |
| list scroll line | 21.1 / 21.2 | 15.4 | 13.3 | 0.73 |
| list scroll page | 56.9 / 57.0 | 41.9 | 40.0 | 0.74 |
| list sort 1000 | 2307.5 / 2309.2 | 153.9 / 154.5 | 154.5 | 0.07 |
| button click | 21.2 | 17.7 / 17.8 | 17.6 | 0.83-0.84 |
| string type | 15.4 | 7.59 / 7.57 | 7.35 | 0.49 |
| string backspace | 14.8 | 7.46 / 7.47 | 7.25 | 0.50 |
| menu open+close | 26.3 | 20.0 | 13.8 | 0.76 |
| iconify | 200.7 / 206.1 | 95.2 / 101.4 | 95.0 | 0.46-0.51 |
| uniconify | 1236.4 / 1220.8 | 422.4 / 422.0 | 416.7 | 0.34-0.35 |
| register page | 88.5 / 88.7 | 51.8 / 51.7 | 50.7 | 0.58 |
| popup open+close | 540.3 / 530.6 | 120.1 / 120.0 | 119.9 | 0.22-0.23 |
| window resize | 290.1 / 290.2 | 230.1 | 170.0 | 0.79 |
| text shorten set (MUI 5 only) | 4.68 / 4.69 | 3.40 / 3.45 | - | 0.73-0.74 |

**OpenMUI is faster than MUI 5 in all 27 operations**, from 0.87 (a Cycle set) down to 0.02
(inserting 1,000 list entries). Before this branch (lean, the same session) the button click was
the only one slower (22.0 against 20.8 ms); round 3 made it 17.7. The MUI 5 identity costs
OpenMUI itself a little where MUI 5 does more: the menu (MENUVERIFY, which MUI 4/5's
Menustrip_WillOpen needs: 20.0 against 13.8 ms), a list row scroll and insert (MUI 5's list
geometry), a window resize (one frame more). Pixmap.mui (MUI 5's true-colour image class) has no
OpenMUI counterpart in the library build, so no operation of it is on both.

### What the counts show (step 2)

OS calls per operation at top level (`opbench count`, 3 samples; the library's own `count`
lines, kept outside the repository), summed over all patched functions:

| operation | MUI 3.8 | OpenMUI lean | OpenMUI speed3 | MUI 5 | speed3 as 21 |
|---|---:|---:|---:|---:|---:|
| app+windows create | 2,417 | 4,146 | 1,534 | 8,595 | 1,527 |
| window open+close | 2,364 | 2,356 | 1,904 | 6,271 | 2,209 |
| full redraw | 847 | 622 | 620 | 2,544 | 633 |
| slider set | 28.8 | 31.9 | 20.9 | 78.7 | 20.9 |
| cycle set | 15 | 29 | 7 | 78 | 7 |
| radio set | 29 | 146 | 28 | 329 | 28 |
| text set | 19 | 22 | 16 | 43 | 16 |
| list insert 1 | 79 | 221 | 87 | 520 | 95 |
| list scroll line | 81 | 154 | 91 | 322 | 112 |
| list active | 129 | 177 | 112 | 609 | 126 |
| button click | 112 | 162 | 78 | 238 | 78 |
| string type (a key) | 24 | 51 | 37 | 241 | 39 |
| iconify | 231 | 223 | 153 | 587 | 217 |
| register page | 322 | 371 | 247 | 935 | 254 |
| popup open+close | 575 | 615 | 432 | 1,855 | 454 |
| window resize | 586 | 653 | 388 | 1,123 | 398 |

What they showed, black box (MUI 3.8 and MUI 5 only counted from outside):

- **utility.library's NextTagItem**: MUI 3.8 never calls it; OpenMUI walked every OM_SET and
  OM_NEW's tags through it, 118 calls per radio set, 142 per list insert, 2,579 per
  application creation. MUI 5 calls it even more (1,493 per full redraw).
- **GetAttr for an object's own state**: MUI 3.8 makes one GetAttr per click, OpenMUI made 42
  (every input event asked each event handler's object for MUIA_Disabled), 271 per creation
  (MUI 3.8: 15), 48 per window close. A GetAttr goes through intuition and every class of the
  object: about 0.1 ms for a button or a slider on the 68020 (the click lost 3.3 ms with 32 of
  them).
- **A drawn row twice**: a list's row scroll drew two rows of text and installed the entry
  clip (2 InstallClipRegion, a region made and freed); MUI 3.8 draws one row and no clip.
- **MapRawKey**: 4 per key against MUI 3.8's 0 in its task (its string gadget is intuition's,
  drawn in input.device's task: MUI 3.8's typing work is inside the DoIO of the event, 7.6 ms
  against OpenMUI's 3.7 ms for two events).
- **An allocation per slider value**: AllocVec, CopyMem and FreeVec for the knob's text.
- **Pixels** (`_pixels`, the area of the top-level RectFill calls): OpenMUI fills 3x MUI 3.8's
  pixels at a window opening (244,554 against 81,174): it paints the whole window interior with
  the window background before the objects draw. MUI 3.8 paints it too, but through the layer's
  backfill hook inside OpenWindowTagList (BltPattern 344 and DoHookClipRects 330 calls inside
  it), so the work is the same; not changed. A resize clears the window on both (decided in an
  earlier round, `resizeclear.c`). A slider set fills 1,150 pixels against 494 (the whole box,
  then the knob over it), in fewer calls (4 RectFill against 8); not changed.
- **Not a waste**: MUI 3.8 draws more calls than OpenMUI in a full redraw (RectFill 268 against
  190, SetSoftStyle 130 against 6, TextFit 54 against 4); its list sort makes 161 calls against
  OpenMUI's 999 CallHookPkt (the compare hook per comparison), but OpenMUI sorts 6x faster.

**tests/native/disabledget.c** (black box): three objects with a MOUSEBUTTONS handler: N normal,
D disabled, L enabled whose OM_GET answers MUIA_Disabled with TRUE; a click over N. MUI 3.8
and MUI 5: `N=2/0 D=2/0 L=2/0` (every handler gets both events, no OM_GET of MUIA_Disabled
at all, a disabled object's handler too); OpenMUI lean: `N=2/2 D=0/2 L=0/2`. OpenMUI now reads
the Area's own state (`N=2/0 D=0/0 L=2/0`); that a disabled object's handler gets no events is
left as it was (OpenMUI's own classes may rely on it; "Left open").

### The fixes (step 3), before -> after (lean -> speed3, MUI 3.8 in brackets)

| commit | what | calls | ms |
|---|---|---|---|
| a541666a List | a row scroll drew the former bottom row again (and clipped for it) whenever the spare pixels below the rows were no multiple of the row height; MUI 3.8's whole rows are never cut off, so only a row that was cut off is drawn again | Text 2 -> 1, InstallClipRegion 2 -> 0 per step (the 2 left are intuition's prop) | list scroll line 14.4 -> 13.3 (14.6) |
| a541666a support | NextTagItem in the library's own code (`ZuneNextTagItem`, the vector's registers; class files keep utility's): code 152 bytes smaller, no a6 per call | NextTagItem 118 -> 0 per radio set, 2,579 -> 0 per creation | radio set 9.75 -> 9.60, list insert 1 8.55 -> 8.42, creation -2% |
| a541666a support | ConvertKey: a key release maps to no character (MapRawKey gives 0 for every up code: OS 3.1 and 3.2.1, measured), so no MapRawKey for it | MapRawKey 4 -> 2 per key | (in the next line) |
| a6cf75b2 Window | the event handlers' disabled check reads the Area's state, no GetAttr (MUI 3.8 and MUI 5 ask nothing, disabledget.c); the active object's check per key too | GetAttr 42 -> 4 per click, 3 -> 1 per key | button click 21.1 -> 17.8 (22.4), string type 7.77 -> 7.38 (7.82-7.97), backspace 7.60 -> 7.26 (7.73-7.87) |
| a6cf75b2 Group, Menuitem | Group's AddObject asked the group for MUIA_Disabled; a menu not yet in an application walked its ancestors for nothing; connect and disconnect asked for MUIA_Family_List | GetAttr 271 -> 60 per creation | app+windows create 257 -> 231-238 (236-241) |
| a6cf75b2 Area | a cleanup asks the window for the active object (a search of the whole tree when one is set) only when the window's field says it is this object | GetAttr 48 -> 0 per window close | iconify 80.0 -> 77-78 (85-91) |
| a6cf75b2 Slider | the knob's text reuses its buffer (`Slider_MakeText`, not inlined: MUIM_Draw's frame 80 -> 76); MUIA_Pressed is Area's flag | AllocVec, FreeVec, CopyMem 1 -> 0, GetAttr 3 -> 1 per set | slider set 2.91 -> 2.73 (4.04), notify chain 6.03 -> 5.66 (7.83) |
| b1ab3cb9 List, Slider | their event handlers read MUIA_List_Active and MUIA_Pressed from their own state | GetAttr 4 -> 0 per click | button click 18.1 -> 17.6 |

Tried and not taken: the Menuitem fill of a window's menu (Menuitem_FillNewMenu, about 280
GetAttr per window opening) read from the items directly; a Menuitem subclass may answer
differently, and the menu objects' classes are shallow (a GetAttr there is far cheaper than a
button's): left. The window-open clear: equal work to MUI 3.8's backfill (above).

### Every operation: MUI 3.8, lean and this branch (OS 3.1)

ms per operation, median of 9 (2026-11-12 21:28 lean, 22:00-22:15 the others; two instances,
then swapped):

| operation | MUI 3.8 | OpenMUI lean | OpenMUI speed3 | speed3 / MUI 3.8 |
|---|---:|---:|---:|---:|
| prefs+app (empty) | 98.8 / 93.6 | 48.9 | 48.9 / 50.0 | 0.50-0.53 |
| app+windows create | 241.0 / 236.4 | 253.0 | 233.8 / 238.3 | 0.97-1.01 |
| window open+close | 536.7 / 520.2 | 441.8 | 440.8 | 0.82-0.85 |
| full redraw | 150.8 / 150.7 | 149.9 | 150.1 / 150.0 | 1.00 |
| relayout | 207.3 / 207.1 | 194.3 | 194.4 / 194.5 | 0.94 |
| slider set | 4.04 | 2.91 | 2.73 | 0.67 |
| notify chain | 7.83 / 7.82 | 6.03 | 5.66 | 0.72 |
| cycle set | 2.44 / 2.43 | 2.38 | 2.36 | 0.97 |
| radio set | 15.6 | 9.74 | 9.61 / 9.60 | 0.62 |
| text set | 2.50 | 2.42 | 2.41 | 0.96 |
| list insert 1 | 10.3 | 8.56 | 8.38 / 8.52 | 0.81-0.83 |
| list insert 100 | 833.2 / 830.5 | 85.9 | 85.7 / 86.2 | 0.10 |
| list insert 1000 | 6661.5 / 6648.6 | 472.7 | 473.6 / 474.4 | 0.07 |
| list active | 21.2 / 21.1 | 19.5 | 19.1 / 19.5 | 0.90-0.92 |
| list scroll line | 14.6 | 14.4 | 13.3 | 0.91 |
| list scroll page | 44.5 / 44.4 | 40.1 | 40.1 / 40.5 | 0.90-0.91 |
| list sort 1000 | 658.1 / 659.4 | 110.5 | 110.7 / 110.6 | 0.17 |
| button click | 22.4 | 21.1 | 17.5 / 17.6 | 0.78 |
| string type | 7.82 / 7.97 | 7.77 | 7.38 / 7.37 | 0.92-0.94 |
| string backspace | 7.73 / 7.87 | 7.60 | 7.25 / 7.23 | 0.92-0.94 |
| menu open+close | 13.1 / 13.2 | 13.2 | 13.2 | 1.00 |
| iconify | 90.9 / 85.2 | 80.0 | 77.2 / 78.1 | 0.85-0.92 |
| uniconify | 456.5 / 452.2 | 373.4 | 372.4 | 0.82 |
| register page | 53.9 / 53.8 | 52.8 | 53.9 / 55.1 | 1.00-1.02 |
| popup open+close | 120.0 / 120.1 | 120.0 | 120.0 / 120.1 | 1.00 |
| window resize | 230.1 | 220.1 | 220.1 | 0.96 |

**At least as fast as MUI 3.8 in 24 of 26 operations** (round 2: 23 of 26, creation 1.06-1.08;
creation is 0.97-1.01 now). Not yet: the full redraw and the register page. In this table both
MUI 3.8 instances gave 150.8 and 53.8 ms, but in a later session (22:55, the four-library
comparison below) its instances gave 140.5 / 140.8 ms and 49.6 / 53.8 ms, as round 1 saw once
(140.9 / 49.5): MUI 3.8 has a faster mode on some boots, OpenMUI is always 150.0 and 52.8-55.1.
Against that mode OpenMUI is 1.06-1.07 (full redraw) and 1.08-1.09 (register page). Their OS
calls are lean's call for call apart from NextTagItem (and fewer than MUI 3.8's: 620 against
847 in a full redraw); most of their samples are OS time (Text, RectFill, the blitter wait,
`opprof.sh`), so the next step is finding what MUI 3.8's faster boots do differently (not found).
Faster by more than 5%: 17 of 26. Equal: menu, popup, text set, Cycle set.

### Four libraries on OS 3.1: MUI 3.8, OpenMUI speed3 and Zune68 main (2026-11-12 22:55)

The partner asked for one table with Zune68's unchanged main (upstream origin/main 3b9299d5,
GCC 16.2, 68000, the build of the 2026-11-05 perfbench in `~/.cache/zune68-other/b/main000`,
one library with every class built in). opbench (version 19), three instances, rotated, median
of 9, ms:

| operation | MUI 3.8 | OpenMUI speed3 | Zune68 main |
|---|---:|---:|---:|
| prefs+app (empty) | 93.8 / 89.9 | 48.4 | 15.4 / 15.6 |
| app+windows create | 236.0 / 233.8 | 233.3 / 227.9 | 286.5 / 286.2 |
| window open+close | 523.9 / 521.2 | 441.0 / 440.8 | 580.9 / 581.3 |
| full redraw | 140.5 / 140.8 | 150.0 / 149.6 | 147.6 / 147.5 |
| relayout | 197.9 / 197.5 | 194.4 / 194.0 | 294.7 / 294.6 |
| slider set | 4.10 / 4.09 | 2.73 | 149.8 / 149.7 |
| notify chain | 7.93 | 5.67 / 5.66 | 301.4 |
| cycle set | 2.44 | 2.36 | 4.49 |
| radio set | 15.6 / 15.5 | 9.61 | 19.7 |
| text set | 2.50 | 2.41 | 2.40 |
| list insert 1 | 10.3 | 8.50 / 8.45 | 34.2 |
| list insert 100 | 830.4 / 831.8 | 85.7 / 85.6 | 104.5 / 103.6 |
| list insert 1000 | 6662.0 / 6650.4 | 473.9 / 473.5 | 658.8 / 647.9 |
| list active | 21.2 / 21.1 | 19.4 / 19.3 | 22.3 |
| list scroll line | 14.6 | 13.3 | 17.0 |
| list scroll page | 44.4 | 40.7 / 40.0 | 41.8 / 41.7 |
| list sort 1000 | 659.0 / 658.4 | 110.6 / 110.4 | 113.1 / 113.8 |
| button click | 22.3 / 22.2 | 17.5 | 22.9 / 23.2 |
| string type | 7.73 / 7.90 | 7.38 | 10.8 |
| string backspace | 7.63 / 7.81 | 7.26 | 10.5 / 10.4 |
| menu open+close | 13.2 / 13.5 | 13.2 / 13.1 | 20.0 / 19.9 |
| iconify | 84.1 | 78.3 / 77.6 | 82.1 / 82.6 |
| uniconify | 440.8 / 447.4 | 372.4 / 371.8 | 990.7 / 992.1 |
| register page | 49.6 / 53.8 | 54.0 / 53.3 | 78.7 / 79.0 |
| popup open+close | 120.0 | 120.0 / 119.9 | timeout (its popup opens on another screen: the bug round 1 fixed) |
| window resize | 230.1 | 220.1 | 240.5 / 261.5 |

Zune68 main's slider set and notify chain are 37x MUI 3.8's (150 and 301 ms: every value change
costs it about 150 ms), its uniconify 2.2x; its empty application is the fastest (no class files
to load, every class is in its 429 KB library).

### Memory (MUI-Demo cold, OS 3.1, `m.sh`, FS-UAE, the same session, bytes)

| | first program | each further | library alone |
|---|---:|---:|---:|
| MUI 3.8 | 460,296 | 210,632-210,696 / 218,888 (it alternates) | 238,520 |
| lean (speed round 2) | 460,208 | 204,512 | 266,688 |
| speed3 | **459,992** | 204,512-204,576 | 266,472 |

On OS 3.2.1 (a1200-32-mui5, FS-UAE, 2 MB chip + 8 MB fast; OpenMUI in MUI 5's place, MUI:Libs
moved aside; `ENVARC:Zune/BehaveAs MUI5` for the version 21 identity, since MUI-Demo asks for
an old version), bytes:

| | first program | each further | library alone |
|---|---:|---:|---:|
| MUI 5 21.227 | 1,293,680-1,293,704 | 427,104-435,480 | 581,024 |
| OpenMUI speed3, MUI 3.8 identity | 455,336-455,360 | 209,072-209,112 | 270,680 |
| OpenMUI speed3, MUI 5 identity | 466,648 | 211,440-211,544 | 270,352 |

On disk: MUI 5's muimaster.library 565,488 bytes and 52 class files 1,541,524 (plus 23 .mcc
402,092 and 5 .mcp 110,296); MUI 3.8's 166,412 (+ muigfx 27,908, muilowlevel 4,172) and 29
class files 196,140; OpenMUI's 252,388 (stripped) and 52 class files 270,824; Zune68 main's one
library 429,472.

Library code 236,160 -> 235,944 bytes (-216: no UtilityBase load per tag walk outweighs the new
code); the margin under MUI 3.8's first program 88 -> 304 bytes. A slider instance is 2 bytes
larger (the buffer's size). Nothing moved into modules this round: the candidates in "Left
open" stay for when code must be paid for.

### The rules

- **Frames**: `-fstack-usage` of every library function against lean (1,944 functions): none
  larger. New: ZuneWindowActiveObject 0, Slider_MakeText 36 (under Slider__MUIM_Draw, which
  went 80 -> 76; the stringify path is 32 bytes deeper, stackrun does not reach a deeper peak);
  smaller (the tag walk needs no a6): HandleInputEvent 112 -> 108, Group__MUIM_AddObject 72 ->
  68, Cycle__OM_NEW 176 -> 172, Scrollbar__OM_SET 100 -> 96 and 14 more by 4 bytes.
  ZuneNextTagItem is assembly without a frame.
- **stackrun** (FS-UAE, lean and speed3 side by side): MUI-Demo 5,056 -> 5,048 bytes, Layout
  2,268, Virtual 2,212, Pages 2,240, Slidorama 2,304 on both.
- **MUI 3 programs pay nothing new**: no MUI 4/5 code added; every fix is on paths all programs
  take.
- **Clean room**: MUI 3.8 and MUI 5 only black box: their timing, their OS calls counted from
  outside with SetFunction, disabledget's handler calls and OM_GETs.

### Results of the final build (b1ab3cb9)

- `make check`: passes after every library commit (a541666a, a6cf75b2, b1ab3cb9, each commit's
  tree exported and checked).
- **opbench**: the tables above (MUI 3.8, MUI 5, lean, speed3, Zune68 main; FS-UAE cycle-exact).
- **Pixel tests** (FS-UAE, lean and speed3): pagepix (20 checksums), scrollpix (17), radiopix set
  (two sets) and listclip (4,181 row checksums): byte-identical output.
- **demopix** (Amiberry, both sides fresh): 27 windows, 18 pixel-identical to MUI 3.8; every
  OpenMUI shot byte-identical to lean's of the same session except Layout (its random buttons).
- **disabledget**: MUI 3.8 and MUI 5 `N=2/0 D=2/0 L=2/0`, lean `N=2/2 D=0/2 L=0/2`, speed3
  `N=2/0 D=0/0 L=2/0`.
- **fullcheck** (A1200 OS 3.1): MUI-Demo with its eight sub-windows lost 608, every other demo
  200, AppWindow 264: as rounds 1 and 2.
- **The suite** (all 184 programs: 100 MUI 3, 24 MUI 4/5, 60 class demos; Amiberry, three
  instances per library, lean's library and speed3's side by side, 2026-11-12 22:23-23:20):
  program by program the same status and windows on both (146 ok, 26 exited, 13 no window, 2
  frozen, 1 reset: the same programs); the memory in use with the windows open 216 bytes lower
  everywhere (the library's code).
- **Memory** (`m.sh`, FS-UAE): first program 459,992, each further 204,512-204,576 bytes.
- **Frames and stackrun**: above.

## OpenMUI's own drawers: LIBS:OpenMUI, ENV:OpenMUI, ENVARC:OpenMUI (2026-11-12/13, branch `rename1`)

Our partner: "LIBS:OpenMUI, because it's not Zune anymore". From `lean` at 22fdd9d4.

| commit | change |
|---|---|
| 2927978f | `LIBS:Zune` -> `LIBS:OpenMUI` (class files, modules, Pixmap.mui; search paths `OpenMUI/`, `Classes/OpenMUI/`, `MUI/`; images `LIBS:OpenMUI/Images`), `ENV(ARC):Zune` -> `ENV(ARC):OpenMUI` (every settings file), catalogs `System/Prefs/OpenMUI.catalog` and `System/Classes/OpenMUI/`, build folder `$(BUILD)/OpenMUI`, package `Libs/OpenMUI`; the library reads an earlier build's settings while there are none of its own; prefs imports them once; OpenMUISwitch 1.2 `MIGRATE`; installer 2.3; tests and scripts |
| f060f493 | The Aminet pair is `OpenMUI.lha` / `OpenMUI.readme` |
| 9f8611cd, then the docs commit | putlib.sh puts Pixmap.mui too; this section, the guides, readmes, changelog |

Kept on purpose: the library file name and version numbers, the record's `ZUNE68K-MANIFEST`
header, the C identifiers, the AROS source folders (`workbench/classes/zune`, `workbench/prefs/Zune`),
the SDK's `<zune/...>` headers, the credits, the `Z*.mui` module names; the old names still read as
fallbacks: `sys:prefs/Zune` (the settings menu item, when `SYS:Prefs/OpenMUI` is missing),
`ENV:SYS/def_Zune` (the second default icon), `ENV(ARC):Zune/<base>.cfg` (MUIM_Application_Load
when `ENV(ARC):MUI/<base>.cfg` is missing). A real MUI's `ENV:MUI`, `MUI:` and `LIBS:MUI` as before.

### An earlier installation

- **Installer** (an update of an OpenMUI or Zune68k lean installation only): after the earlier
  record has taken its files away, `OpenMUISwitch MIGRATE QUIET HOME=SYS:OpenMUI <LIBS>/Zune`
  moves `ENVARC:Zune` and `ENV:Zune` entry by entry into the OpenMUI drawers (a name already there
  is not replaced: the old file stays), and moves what is left in `LIBS:Zune` (the user's) to
  `Data/Backup` as `Z<n>-<name>`, appended to the record as `REPLACED`/`BACKUP` with no file of
  ours in its place. A file put back into a drawer that no longer exists gets the drawer made.
  `UNINSTALL SETTINGS` deletes both name pairs. A fresh install over a foreign `LIBS:Zune` leaves
  it alone.
- **Library** (no migration done, e.g. copied in by hand): `Lock("ENV:OpenMUI")`, else
  `Lock("ENV:Zune")`; `global.prefs` from ENV/ENVARC:OpenMUI, else ENV/ENVARC:Zune, and the
  program's own file from the drawer the global one came from; BehaveAs `OpenMUI/BehaveAs`, else
  `Zune/BehaveAs`; fontfamilies likewise. Never written. The settings files are now read by one
  helper, `cfg_read(obj, which, name)` (`"%s:%s/%s.prefs"`): the first version with four literal
  paths per place cost +232 bytes and 8 bytes of Configdata OM_NEW's frame; with the helper
  configdata.o is +96 bytes and OM_NEW's frame 316 -> 48, the helper's 260 (a 224-byte name
  buffer, so that both together, 312, stay within the 316 of before). Cost on the path with no
  settings at all: one failing Lock more per application.
- **OpenMUI prefs**: saves to the new drawers only; at start, a new drawer that is empty (or has
  no global.prefs while the old one has) gets every old file it lacks copied in; the old files stay.

### Tested

- `make check` after each commit; `-fstack-usage` of every function against `lean`: none larger
  (Configdata OM_NEW 316 -> 48; new: cfg_read 260; OpenMUISwitch's and the prefs program's new
  helpers out of their callers' frames).
- Size, stripped: library 252,388 -> 252,588 (+200), prefs 102,632 -> 103,600, OpenMUISwitch
  14,080 -> 15,472, Fontpanel.mui 11,960 -> 12,076.
- Memory (MUI-Demo cold, a1200-31-mui38 with OpenMUI in LIBS:, `m.sh`, FS-UAE, two runs each, lean
  and the branch side by side): first program **459,992 -> 460,176** (MUI 3.8 460,296), each
  further 204,576 -> 204,528-204,592, library alone 266,472 -> 266,640.
- Installer (FS-UAE, every drive state checksummed on the host):
  - a1200-31-mui38, InstallerNG 1.5, fresh: 262 files, class files in `LIBS:OpenMUI`, catalogs in
    `System/Classes/OpenMUI`, Slidorama loads `LIBS:OpenMUI/Levelmeter.mui` etc.; prefs Save ->
    `ENVARC:OpenMUI/global.prefs` + `BehaveAs`; Use real MUI (19.35), Use OpenMUI (21.227),
    Uninstall SETTINGS: drive identical to before.
  - the same machine, update: `lean`'s archive installed, its prefs saved (`ENVARC:zune`, lower
    case), a program's own file, a file and a drawer of "the user's" in `LIBS:Zune`, a conflicting
    `fontfamilies` in both drawers; then the new archive: settings byte-identical in
    `ENVARC:OpenMUI`, the conflicting file kept on both sides, `LIBS:Zune` gone, the two user
    entries `Z1-MyImages`, `Z2-Mine.txt` in the backup and the record; programs read
    `ENV:OpenMUI` only (snoop); Use real MUI put them back into `LIBS:Zune` (made again), Use
    OpenMUI took them away again, Uninstall SETTINGS: the drive as before plus only the user's
    `LIBS:Zune` files.
  - a1200-31 without MUI: fresh with Installer 43.3 (TheBarDemo, prefs), Uninstall: drive as
    before; `lean` + settings, then the new library copied in by hand: it reads `ENV:Zune` and
    `Zune/BehaveAs` (snoop), and the new prefs copies the settings into `ENV(ARC):OpenMUI` and
    shows them; then the update with InstallerNG running on `lean`'s OpenMUI: as on the MUI 3.8
    machine; Uninstall without SETTINGS keeps `ENVARC:OpenMUI`.
- fullcheck (Amiberry, `lean` and the branch side by side): identical windows, lost 608 / 200 /
  AppWindow 264 for both; class files from `LIBS:OpenMUI`, no Z*.mui module.
- demopix: 17 of 27 pixel-identical with MUI 3.8 (speed3: 18); every OpenMUI window
  pixel-identical to speed3's but Layout (random placement): the difference is InputHandler's
  counter on the MUI 3.8 side.
- The suite's mui3 group (90 programs, Amiberry, three parts at once) against `sp3-s6`: 86 the
  same; freeciv, ami2ha and amiatari2600 "frozen" under the load (load 18-20, other sessions'
  emulators too) and the same as `lean` and `sp3-s6` when run again (`lean` beside it);
  SimpleMail's own reset at quit as always. So 89 of 90 as before.
- Found on the way: `putlib.sh` did not put Pixmap.mui (made with the plugins), so OpenMUI prefs'
  page icons (Rawimage.mcc needs it) were missing on a machine set up by `putlib.sh` alone; it
  puts it now.

## Spot's UP-MCC: what its classes rely on, and bundled (2026-11-13, branch `upmcc`)

Spot (spotUP) released UP-MCC 1.0: eleven MUI 3.8 custom classes with a flat,
dark look, a preferences class and up-mcc.library (github.com/spotUP/selecta,
MIT). On OpenMUI its UP-Demo was grey with a black box behind every label and
much too tall; real MUI 5 drew one dark face. Its class sources were read;
MUI was measured black box with three probes (Amiberry, OS 3.1 + MUI 3.8,
OS 3.2.1 + MUI 5):

| probe | MUI 3.8 and MUI 5 | OpenMUI lean |
|---|---|---|
| `probe/bgfill.c` | a group with its own background and MUIA_FillArea FALSE paints the gaps between its children (only the box under a child that paints nothing is left) | painted only its frame ring |
| `probe/gforward.c` | a set() of Group_HorizSpacing/VertSpacing/Spacing/Horiz/Columns/Rows stays with the group | passed on to every child group |
| `probe/strbg.c` | MUI 3.8: String ignores its own MUIA_Background, but get(MUIA_Gadget_Gadget) gives the string gadget whose StringExtend background pens a program may change; MUI 5: keeps its own background, no gadget | neither |

| commit | change |
|---|---|
| 828cc579 Group | gaps painted whatever FillArea; spacing, Horiz, Columns, Rows not forwarded |
| bc811670 String | MUI 4/5 programs keep a String's own background; MUI 3.8 programs get the string gadget and its background pen |
| 241f514d Group, String | paid for: the forwarding filter as a sorted table (348 -> 156 bytes + 64), the gadget in the MUI 4/5 module |
| 48bf7637 Release | UP-MCC bundled (vendor/upmcc as released: classes, up-mcc.library, Inter, Dark/Light themes, licences, headers), installer 2.4 |

UP-Demo now matches real MUI 5 at 640x256 and 640x512 (256 colours) in
OpenMUI's MUI 5 identity: the dark face, the compact layout (each widget
within the window margin of MUI 5's place), the search field's face and
placeholder. As MUI 3.8 (Automatic: UP-Demo opens version 19) its window does
not open, as on real MUI 3.8: its smallest height (387 pixels at 640x256, 546
at 640x512) is more than the screen, and MUI 3.8 has no scrollable fallback.

Figures: library 274,640 -> 274,708 bytes; MUI-Demo cold first program
460,176 -> 460,240 (MUI 3.8 460,296), FS-UAE; no stack frame larger than
lean's (-fstack-usage per function), stackrun the same (Slidorama 2,320 ->
2,304); opbench all 26 within 1 % or faster; demopix as before (InputHandler's
difference is its timer text); the suite's 135 mui3/mcc programs and UP-Demo
behave as in sp3-s6 (the eight that froze first under load were fine alone).

**Left open:** MUI 5 puts a too large window's scrollbars into the window
border; OpenMUI's scroll wrap puts them inside (UP-Demo shows an inner
horizontal bar). The window's inner spacing in the MUI 5 identity stays
MUI 3.8's (4 against MUI 5's 8). UP-Balance: real MUI 5 shows its own 3D bar
over the class's flat line, OpenMUI the class's line.

## Rewrite: List (2026-11-13, branch `rw-list`)

The first class of the "rewrite for m68k" phase (roadmap): List, the largest class
(`classes/list.o` 24,716 bytes of code), with what only it uses (`listx.c`, the list module
`Zlist.mui`, `classes/list_private.h`). Its instance data stays private to `list.c`,
`listx.c` and `modules.c`; Listview, Dirlist, Volumelist, Poplist and third-party subclasses
only use attributes and methods, which are unchanged. Same rules as the rounds before.

| commit | what | effect |
|---|---|---|
| 87153834 | **Rows in one array**: `struct ListEntry` is 8 bytes (data, WORD height, UWORD flags) in one array, the title at index -1, instead of a pointer per row to an entry allocated from the list's pool (24 bytes + 4 per column; the per-column widths were measured but never read). **A format is one block** (the columns, the preparse and string arrays, the room for the column mapping) instead of three or four AllocVecs; `struct ColumnInfo` 64 -> 32 bytes. **Shared hooks**: the scrollbar notifications' and the layout hook are one `static const` hook each, entered directly (register arguments, no HookEntry), the data found from the object through List's class; the default compare hook (Stricmp, what a NULL hook does) gone. `MUI_ListData` 392 -> 324 bytes (MUI 3.8: 390). Sort, Move and Exchange move rows as two longwords; the heap sinks by swaps | no allocation per insert; a list without a construct hook holds no pool puddle: MUI-Demo first program -7.4 KB, each further -6.6 KB; insert 1000 473 -> 402 ms |
| 3e3b9bf2 | **The common cell**: a plain string (no preparse, escape, newline or tab) is measured with one TextLength() when the list's RastPort already has the list's font in the plain style (no ZText, no RastPort copy); drawn, it is measured on the RastPort it is drawn on, set up as zune_text_draw() sets it. MUIM_Draw picks its rows in one place, the four backgrounds are one function. AROS leftovers out | insert 1000 402 -> 263 ms, full redraw -1 %, list active and scroll page -2 % |
| 7227b555 | **The dispatcher as a table**: 44 methods by ID in ascending order (the compiler checks the order), halved to find one; bit 0 of a function's address marks the methods after which the entries are measured again; Compare, Display and Construct, sent by the thousand, tested first. OM_NEW sets only what is not 0 | dispatcher 918 -> 178 bytes + a 344-byte table; sort 1000 102 -> 94 ms, insert 1000 263 -> 248 |

**List's code 24,716 -> 23,876 bytes (-840)**; Zlist.mui 5,920 -> 5,880. Library code
(`size`) 236,172 -> 235,332 bytes; file (stripped) 252,656 -> 251,912.

**Memory** (MUI-Demo cold, OS 3.1, `m.sh`, FS-UAE, the same session, bytes):

| | first program | each further |
|---|---:|---:|
| MUI 3.8 | 460,296 | 210,632-218,888 |
| lean (85a64a82) | 460,240 | 204,528-204,592 |
| rw-list | **452,848** | **197,976-198,040** |

**opbench** (FS-UAE cycle-exact, ms, median of 9; lean three instances, rw-list two; MUI 3.8
from speed round 3):

| operation | MUI 3.8 | lean | rw-list | rw-list / lean |
|---|---:|---:|---:|---:|
| list insert 1 | 10.3 | 8.44-8.47 | 8.16-8.29 | 0.97-0.98 |
| list insert 100 | 830.5-833.2 | 85.2-85.9 | 60.9-62.4 | 0.71-0.73 |
| list insert 1000 | 6648.6-6661.5 | 472.8-473.2 | 247.6-248.8 | 0.52-0.53 |
| list active | 21.1-21.2 | 19.1-19.3 | 18.7-18.9 | 0.98-0.99 |
| list scroll line | 14.6 | 13.3 | 13.2-13.3 | 0.99-1.00 |
| list scroll page | 44.4-44.5 | 40.1-40.4 | 39.2-39.5 | 0.98-0.99 |
| list sort 1000 | 658.1-659.4 | 109.8-111.0 | 93.9-94.4 | 0.86 |
| full redraw | 140.5-150.8 | 149.6-149.8 | 148.2 | 0.99 |
| relayout | 207.1-207.3 | 193.7-194.0 | 192.5-192.7 | 0.99 |
| uniconify | 440.8-456.5 | 371.6-373.4 | 370.1-371.5 | 1.00 |

The other operations as lean's, within the spread of its instances (app+windows create
232.2-235.4 against 233.1-235.7, iconify 77.1-77.2 against 77.1-78.3, register page 52.1-53.5
against 52.8-54.4).

**Tried and not taken** (measured):

- A format parser without ReadArgs: proven equal to dos.library's ReadArgs for List's template
  on 40,117 columns, the same on OS 3.1 and OS 3.2.1 (`tests/lean/fmtargs.c`, which keeps the
  model: a newline or `;` ends a column, `P==x` is `x`, a value given twice fails, a switch may
  repeat, no `+`, 32 bits), but 476 bytes more code than the ReadArgs call; ReadArgs is not in
  any opbench operation.
- OM_GET as a table (196 bytes less): its frame went 20 -> 24-36 bytes in every form tried.
- The keys of MUIM_HandleEvent as tables: 28 bytes more than GCC's jump table.
- One function for MUIA_List_Active's special values in OM_NEW and OM_SET: OM_SET's frame +4
  (as `listslim` found); OM_NEW now needs only Top, Bottom and the clamp.

**Checked** (emulators): `make check` after every commit (tests/check_list_sort.py follows the
new layout: the rows in place, the allocation failure now the array's growth);
`-fstack-usage` of every function of list.c, listx.c (Zlist), listview.c, dirlist.c,
volumelist.c, poplist.c and modules.c against lean: none larger (CalcDimsOfEntry 164 -> 64
with the text engine's locals in a function of its own, ParseListFormat 272 -> 252, Clear,
Insert, Remove, OM_DISPOSE, SiftEntries smaller; two frames that grew on the way were fixed:
an `asm` barrier in Zlist's end_edit where GCC kept the instance offset in a register for an
8-bit displacement, and rows moved as longwords instead of 8-byte struct copies); stackrun
(FS-UAE, side by side, twice): MUI-Demo 5,048 -> 5,044, Layout 2,268, Virtual 2,212, Pages
2,240, Slidorama 2,304 on both (one first run of the branch gave Slidorama 2,328; it has no
list, and the second run gave 2,304 again: its own variation, as round `upx` saw); listclip: the same 4,181 row checksums as lean after every
step; demopix (Amiberry, both libraries fresh, the OpenMUI side): all 27 shots byte-identical to
lean's; the suite (all 182 programs of mui3, mcc and mui5 on OS 3.1, Amiberry, three
instances per library, lean's library and the branch's side by side): program by program the
same status and windows (147 ok, 21 exited, 9 no window, 2 frozen, 2 frozen at quit, 1 reset:
the same programs), except SpeedBar demo6 at 448 against 449 pixels in the lean run, 449 on both
when run again alone (its known flip); the memory in use with the windows open 840 bytes lower
everywhere (the code), more where a program's lists hold entries (MultiRen -18 KB, PopPH demo
-6.9 KB, xSysInfo -5.3 KB, AmFTP -4.3 KB).

## Rewrite: Window (2026-11-13, branch `rw-window`)

The second class of the "rewrite for m68k" phase (roadmap): Window (`classes/window.o` 24,548
bytes of code) with what only it uses. Its instance data stays private to `window.c`; the
white-box checks read its offsets from `tests/window_layout.py` now (one place). Same rules as
List's round.

| commit | what | effect |
|---|---|---|
| 23e8e719 | **No memory pool per window**: the cycle chain one block of object pointers (a removed object leaves NULL until the block is full, so a cleanup, which removes from the front, moves nothing), the gadget IDs one byte each (the lowest free first, as the sorted list gave them). The pool's 1 KB puddle was held by every window that had been opened. `MUIM_Window_SetCycleChain` builds its block at once | MUI-Demo first program -1.1 KB, each further -1.3 KB; code +188 |
| c36ed6b9 | **The dispatcher as a table** (37 methods, ascending, order checked by the compiler; the search a function of its own); OM_SET tested first. `zune_deep_call` takes the application from the object, so the dispatcher pushes four arguments, not five: its frame stays 28 | dispatcher 704 -> 86 + 72 + 296-byte table |
| 82d1c6eb | **MUIM_Window_Snapshot's editing of the saved settings** (ENV:/ENVARC:) into the title gadget module Zwintitle.mui | library -796 |
| 57d18444 | **WindowOpen and SetupRenderInfo out of OM_SET**: OM_SET's frame, under every set() on a window and an opening's whole drawing, 172 -> 64. The 16 custom frames in a loop (454 bytes unrolled); the background of the window's inside one function (four copies); one unwinding for a failed opening and the closing; RefreshWindow rewritten | -644 |
| 4550cd61 | **SetupRenderInfo rewritten**: the screen chosen in one pass, the five system images from a table, the derived pens a loop and a function of their own (frame 152 -> 76 + 140 while the pens are made), CalcWindowPosition's reference box in a loop | -324 |
| 4345e01c | **OM_GET** with one store, the native box and the zoomed box by offset (810 -> 644, frame 20 kept: an `asm` barrier as in List's round); **OM_NEW**'s forwarded tags one case | -244 |
| 31f4e8a2 | **OM_SET's plain attributes** through OM_NEW's Window_SetPlain (a start index keeps the creation-only flags out); **the requested size** one function per axis, the caller without deferred pops (frame 44 -> 28) | -356 |
| 84518a06 | **MENUPICK and MENUVERIFY out of HandleWindowEvent** (frame 100 -> 56, under a resize's relayout); **the pointer shape** (MUI 4/5) asked only for MUI 4/5 programs: a MUI 3 program's mouse moves no longer walk the tree for it; the context-menu test one walk with the help bubble's | -64 |
| da91f4ac | **MUI 5's case-sensitive menu shortcuts** found and triggered in Zmui45.mui; the library keeps the test | library -488 |
| b584c1ec | **IDCMP_MENUVERIFY** (only MUI 4/5 programs' windows ask for it) in Zmui45.mui; without the module the library answers the message | library -104 |

**Window's code 24,548 -> 21,436 bytes (-3,112, -12.7 %)**; library code (`size`) 235,332 ->
232,248, file (stripped) 251,912 -> 248,804; Zwintitle.mui 6,448 -> 7,780, Zmui45.mui 15,252 ->
16,156 (files). Instance data 494 -> 480 bytes (MUI 3.8: 698).

**Memory** (MUI-Demo cold, OS 3.1, `measure.sh` twice each, FS-UAE, the same session, bytes):

| | first program | each further |
|---|---:|---:|
| MUI 3.8 | 460,296 | 210,632-218,888 |
| lean (4e8ac5b8) | 452,848 | 198,040 |
| rw-window | **448,488** | **196,704-196,768** |

**opbench** (FS-UAE cycle-exact, ms, median of 9; four instances each over two rounds, the
libraries swapped between rounds; MUI 3.8 from speed round 1's table, its two instances where
they differed):

| operation | MUI 3.8 | lean | rw-window |
|---|---:|---:|---:|
| app+windows create | 235.2 / 239.4 | 234.2-241.7 | 232.2-241.5 |
| window open+close | 520.3 | 439.7-441.1 | 440.5-441.4 |
| full redraw | 150.7 / 140.5 | 148.1-148.5 | 148.2-148.5 |
| button click | 22.3 / 22.6 | 17.6 | 17.6-17.8 |
| string type / backspace | 7.75-7.90 / 7.66-7.79 | 7.38-7.40 / 7.26-7.27 | 7.36-7.37 / 7.22-7.26 |
| menu open+close | 13.2 | 13.2 | 13.2 |
| iconify / uniconify | 83.6 / 446.0 | 78.0-78.8 / 370.2-371.5 | 76.9-79.5 / 370.2-371.5 |
| window resize | 220.1 / 230.1 | 220.1 | 220.0-220.1 |
| popup open+close | 120.0 | 119.9-120.0 | 119.7-120.0 |

All other operations as lean's, within its spread. Button click and window open+close: the
branch's medians are 0.1-0.3 % above lean's with overlapping ranges (lean alone gave 17.5-18.2
and 439.7-441.1 over the round's runs); a build with the old context-menu walk gave the same.
With the MUI 5 identity (`v21`, MENUVERIFY through the module): menu open+close 20.0 as lean.

**Tried and not taken** (measured): the Sleep limits as four WORDs copied as two longwords
(-18 bytes, OM_SET's frame +4); the border scrollers as one loop over the two axes (-10 bytes,
DisplayWindow's frame +16); NEWSIZE's four notifications as one SetSuperAttrs (frame +16); a
help-ticker function (KillHelpBubble's frame +4); the table search inside the dispatcher (frame
28 -> 40), or a register-argument OM_SET helper (GCC called it, no tail jump: +16 on OM_SET's
path).

**Checked** (emulators): `make check` after every commit (the white-box checks follow the new
layout through `tests/window_layout.py`; check_dynamic_layout reads the chain block);
`-fstack-usage` of all 4,080 library and class-file functions against lean: none larger
(smaller: OM_SET 172 -> 64, HandleWindowEvent 100 -> 56, HandleInputEvent 108 -> 100,
WindowSelectDimensions 44 -> 28, CaseShortcut 100 -> 28, RefreshWindow 60 -> 36, WindowClose 48
-> 40); stackrun twice: MUI-Demo 5,044 as lean, Layout 2,268 -> 2,224, Virtual 2,212 -> 2,168,
Pages 2,240 -> 2,196, Slidorama 2,304 -> 2,260; demopix (Amiberry, the OpenMUI side): all 27
shots pixel-identical to lean's with the same window boxes (Layout places its buttons at random);
listclip (4,181 checksums), pagepix, radiopix, scrollpix identical; fullcheck: MUI-Demo with eight
sub-windows and the 18 demos, the same lost figures (608 / 200 / AppWindow 264), no alert, and
the LoadSeg trace shows no module (Z*.mui) loaded; new black-box tests, the same output on lean
and the branch: `tests/lean/cyclechain.c` (Tab order: Next/Prev from none and each object,
disabled, other page, reopened, out of the chain, the explicit order; the gadget IDs),
`tests/lean/winattrs.c` (every attribute OM_GET answers for two windows through closed, open,
moved and sized, asleep, retitled, iconified), `tests/lean/borderarrows.c`; tests/native
titleactions (snapshots through the module) and mui5_menu_input_probe (case-sensitive shortcuts
through the module) as lean.

The suite (the 141 programs of mui3, mcc and mui5 present, OS 3.1, Amiberry, three instances per
library, lean and the branch side by side): program by program the same status and the same
windows with the same sizes (106 ok, 20 exited, 9 no window, 4 frozen, 1 frozen at quit, 1 reset
at quit: the same programs), except three that froze once on one side (Abacus on lean, MUIMine
and the Urltext demo on the branch) and ran with the same windows on both when run again alone;
the memory in use with the windows open 4.1 KB lower in the median (the code, and one pool per
opened window), up to 8.6 KB (YAM 2.9 and 2.10, several windows).

## Prove it: drawing and memory (2026-11-13, branch `draw1`)

Our partner: what people want is a MUI 3/4/5-compatible library that is faster and lighter than
MUI, and he doubted we could still get major improvements over MUI 3.8 ("prove me wrong").
Promised: a measured round with targets against real MUI 3.8 (black box), reported honestly.
From `lean` at f39ccec7. All figures are **emulator figures** (FS-UAE 3.2.35 cycle-exact):
a1200-31-mui38 (A1200, 68EC020 14 MHz, OS 3.1, 4 MB fast) and a600-31 (A600, 68000 7 MHz,
OS 3.1, given 4 MB fast RAM: its 1 MB of chip RAM alone is too little for opbench's program
on MUI 3.8 and on OpenMUI).

### Targets and results

ms per operation, `opbench`, median of 9 (A1200) or 5 (A600); MUI 3.8 three instances, lean
two, draw1 four, over two rounds swapped:

| target | MUI 3.8 | lean | draw1 | draw1 / MUI 3.8 | target | reached |
|---|---:|---:|---:|---:|---:|---|
| window open+close | 520.4-535.7 | 440.1-441.1 | 420.1-421.7 | 0.79-0.81 | 0.75 | no |
| full redraw | 140.6-150.9 | 148.2-148.4 | 148.4-148.5 | 0.98-1.06 | 0.75 | no |
| relayout | 197.6-207.3 | 192.6-193.0 | 192.8-192.9 | 0.93-0.98 | 0.75 | no |
| window resize | 220.4-230.1 | 220.1 | 220.0-220.1 | 0.96-1.00 | 0.75 | no (OS floor 218.7) |
| register page | 53.6-53.8 | 53.4-54.5 | 45.4-45.6 | 0.85 | 0.75 | no |
| uniconify | 446.0-452.8 | 370.4-371.4 | 356.2-357.0 | 0.79-0.80 | 0.75 | no |
| (popup open+close) | 120.0 | 120.0 | 97.1-98.1 | 0.81 | - | - |

Memory (MUI-Demo cold, OS 3.1, `m.sh`, FS-UAE, same session, bytes):

| | first program | each further |
|---|---:|---:|
| MUI 3.8 | 460,296 | 210,632-218,888 |
| lean | 448,488 | 196,704-196,768 |
| draw1 | 450,848-450,896 | 196,728-196,776 |
| target | ≤ 400,000 | ≤ 185,000 |

Not reached; the first program is 2.4 KB **larger** (the code of the fixes below and of the
border-arrow fix; nothing was moved out this round). Library code (`size`) 232,248 -> 234,428.

The 68000 (a600-31 + 4 MB fast, two rounds each, ms):

| operation | MUI 3.8 | lean | draw1 | draw1 / MUI 3.8 |
|---|---:|---:|---:|---:|
| window open+close | 1762.5-1780.6 | 1536.1-1537.8 | 1473.2-1484.9 | 0.83-0.84 |
| full redraw | 469.8-476.1 | 511.3-512.5 | 505.3-506.7 | 1.06-1.08 |
| relayout | 696.4-704.2 | 698.3-700.2 | 693.3-693.7 | 0.98-1.00 |
| window resize | 609.0-620.4 | 589.4-590.3 | 590.3-591.8 | 0.95-0.97 |
| register page | 160.8 | 193.8-196.1 | 158.0-158.3 | 0.98 |
| uniconify | 1534.2-1542.4 | 1367.9-1370.6 | 1290.8-1303.4 | 0.84-0.85 |
| app+windows create | 929.1-937.6 | 957.8-959.0 | 935.0-962.2 | 1.00-1.04 |
| list insert 1 | 32.3-32.5 | 33.1-33.6 | 33.3-33.5 | 1.03 |
| list insert 1000 | 23,973-24,027 | 1022.5-1024.3 | 1014.5-1019.5 | 0.04 |
| button click | 91.4-92.2 | 72.5-72.9 | 72.7-72.9 | 0.79-0.80 |

On the 68000 OpenMUI is slower than MUI 3.8 in the full redraw (1.06-1.08), application
creation (1.00-1.04) and a single list insert (1.03); on the 68020 the full redraw is even.
Everything else as on the A1200 (`res/ob-a600-*` in the round's scratch).

### Where the time goes (what the counts and profiles show)

- **The OS part is large and fixed.** `t/floor.c` (the same windows without MUI): opening and
  closing opbench's window with its menu strip costs the OS 140-148 ms of the 420 (open 61-64,
  close 53-57, menus 12-13 + 12-13); a resize by ChangeWindowBox until IDCMP_NEWSIZE **218.7 ms
  with no MUI at all** (MUI 3.8 220-230, OpenMUI 220.1): intuition does the resize on its own
  schedule, the redraw runs inside that wait. 25 % below MUI 3.8 is below the OS's floor there.
- **A full redraw is CPU and blitter bound with the same OS work as MUI 3.8.** pcsample: 58-61 %
  of it in ROM, 15 % of all samples in graphics' WaitBlit loop (ROM 0x72c4) and 7 % in RectFill's
  per-plane setup; the library's own code 38-41 %. Per call (`tests/native/drawcost.c`, opbench's
  screen, 68020): Text of 9 characters ~500 us, a 1-pixel line by RectFill 173 us, by Move+Draw
  176 us (horizontal 100 px: 179 against 305), InstallClipRegion on+off 2.0-2.1 ms, InitRastPort
  68-95 us, WritePixel 75 us, a 600x400 RectFill 14.4 ms. OpenMUI's full redraw: 55 Text, 190
  RectFill, 59 Draw, 13 BltTemplate; MUI 3.8's: 54 Text, 268 RectFill, 9 blits. Painted twice
  (`tests/lean/scripts/overdraw.py`): 7.2 % of a full redraw's pixels (frames over their
  boxes); MUI 3.8 11.7 %. So the redraw is not wasteful in OS terms: 25 % would need the
  library's CPU part halved and less blitting than MUI 3.8 does.
- **A clip region costs ~2 ms** (two InstallClipRegion) and was used where nothing needed it:
  a Register tab title, a page switch's background, a List repaint whose rows all fit.
- **The window opening painted its background twice**: WindowBackground (117,740 pixels, the
  whole inside) and then every group's gaps and every inherited background again (overdraw
  52 % of the opening's pixels). MUI 3.8 paints the new window once in its layer backfill hook and
  fills 72,846 top-level pixels in 61 RectFill at an opening against 124,609 in 268 at a redraw
  (black box).
- **ScreenToFront waits for a vertical blank** (ScreenDepth calls WaitTOF; found by counting
  every intuition call, `opbench count` built with `-DSC_ALLINTUI`): OpenMUI called it at every
  window opening even when the screen was in front; MUI 3.8 calls it at an opening but not at an
  uniconify. That wait made opening times jump in 20-32 ms steps.
- **InitRastPort per text measured**: ~90 per window opening, 68-95 us each.
- **A Virtgroup scroll** (found with the border arrows, below): 2.87 s per 8-pixel step with
  80 buttons (MUI 3.8 71 ms): a region with one ClearRectRegion per child, and every child drawn.

### The fixes (before -> after, A1200; MUI 3.8 in brackets)

| commit | what | effect |
|---|---|---|
| d69cb491 Register | a tab title that fits its tab is drawn without a clip (a page switch redraws two tabs) | register page 53.6 -> 45.5 ms (53.7) together with the next |
| d69cb491 Group | a page switch's background painted as gap bands (group_fill_gaps), not under a region clip, when the background is position-free | (above) InstallClipRegion 6 -> 0 per switch |
| d69cb491 List | a full repaint whose rows all end inside the area installs no clip at once; a row or text that leaves it still asks for one | InstallClipRegion 2 -> 0 per redraw; no time change (the clip was installed while the blitter filled the list's background) |
| d69cb491 Window, Group, Area | the first draw after WindowBackground (opening, refresh, resize clear) leaves the group gaps and Area fills that would paint the window background again (`mri_BgFresh`, only for a position-free background) | opening RectFill 191 -> 173, pixels 244,554 -> 196,136 |
| d69cb491 Window | no ScreenToFront when the screen is in front already | WaitTOF 1 -> 0 per opening; window open+close 440 -> 420, uniconify 370 -> 357, popup 120 -> 97 (120) |
| d69cb491 text | text measuring copies a blank RastPort made once (`zune_blank_rp`) | InitRastPort 91 -> 2 per opening (no time change on opbench: it overlapped the previous close's blitter work) |
| 9a070c75 Scrollgroup | the window border arrows scroll (below) and a Virtgroup scroll step draws only what the step uncovers | step 2,872 -> 93 ms (71) |
| 7ff5fa44 Group, Area | the common draw as fast as lean's again (the band sweep inlined again, its heap part compiled out there; the fresh test a field read) | full redraw 148.6-149.1 -> 148.4-148.5 (lean 148.2-148.4) |

Tried and not taken: Menuitem_FillNewMenu asking its parent once per fill instead of once per
item (~100 of 400 GetAttr per opening): Menuitem_FillNewMenu's frame 68 -> 72 in every form
tried (it recurses); the band sweep out of line only (748 bytes smaller, full redraw +0.3 ms);
LAYERS_NOBACKFILL at opening: OpenMUI already opens with it by default ("redraw without clear"),
a measured 47 ms per opening against the layer's default backfill (`drawcost.c`).

### The window border arrows (added to the round by our partner)

Found in the Window rewrite: the border arrows of a Scrollgroup with
MUIA_Scrollgroup_UseWinBorder scrolled nothing (lean too). MUI 3.8, black box
(`tests/lean/borderarrows.c`, `borderhold.c`, `sgstep.c`):

- a click scrolls 8 pixels, the window border's arrows and the group's own (OpenMUI's own
  stepped 1), whatever the font (topaz 8 and courier 13 the same);
- held: 8 pixels at the press, nothing for about 300 ms, then 8 more each step (50 ms);
- the border props show the Virtgroup's position (demopix "Virtual": lean 432 pixels off MUI 3.8,
  draw1 36: the knobs).

Cause: in border mode the Scrollgroup hid its bars (MUIA_ShowMe FALSE), so their Prop never got
MUIM_Show, where it links itself to the window's border gadget (the gadget's UserData, which the
window's IDCMPUPDATE handling needs); after a close and reopen a Prop also kept the closed
window's gadget. Fixed (9a070c75): the bars stay shown (no place in the group; Group's draw
skips a MADF_BORDERGADGET child), the Prop links again at every Show, the bars' step is
MUIA_Prop_DeltaFactor 8, and a held border arrow steps at the press and then from a timer
(300 ms, then 50 ms: MUIM_Window_ArrowRepeat, a 20-byte node allocated for the hold only);
buttongclass's own repeats and its release message only say whether it is held
(IEQUALIFIER_REPEAT set while held, on OS 3.1 and 3.2.1). The scrolling it enables showed the
step time: 2.87 s; fixed in the same commit (a group with more than 32 children paints its gaps
as bands with heap arrays instead of a region of a ClearRectRegion per child; MUI_Redraw leaves
an object outside the installed clip region).

Results: borderarrows identical to MUI 3.8 (clicks, reopen); borderhold identical vertically,
horizontally the same pattern within the timing of the two step speeds; sgstep's clicks
identical; OpenMUI on OS 3.2.1 (a1200-32-mui5 with MUI 5 moved aside) gives OS 3.1's numbers.
MUI 5 itself: inconclusive (the probe finds seven small border gadgets in MUI 5's window and its
clicks at their centres scrolled nothing; the window did not come back after the reopen).
The suite's programs that contain MUIA_Scrollgroup_UseWinBorder (IBrowse 2.5 and 3.0,
CManager, Voyager, YAM 2.9, TinyMeterPrefs, AmigaMARK, the HTMLtext demo; Amiberry, lean's
library and draw1's side by side): the same status and windows on both, memory in use with the
windows open +1.6 KB (the code); Voyager reset (lean) / froze (draw1) at its second quit, its
known quit bug ("Compatibility round 3").

### Checked (emulators)

- `make check` after every library commit (d69cb491, 9a070c75, 7ff5fa44; the native-init check
  traps InitRastPort now, the library calls it once at start).
- `-fstack-usage` of all 4,096 library and class-file functions against lean: none larger; new:
  group_fill_gaps_ool 896 (the page switch and >32 children, reached as a tail call, so not on
  top of group_draw_frame_and_gaps' 1,152), group_page_gaps 276, register_title_clip 40,
  WindowArrow 36, Window__MUIM_ArrowRepeat 36. Frames that grew on the way and were brought back:
  RenderRegisterTabItem (the title's clip test a helper with four packed arguments), Radio's
  Setup (kept InitRastPort), Scrollgroup's OM_NEW (the step set after creation), MUI_Redraw
  (the clip test a helper), RefreshWindow and WindowOpen (the fresh flag a plain store).
- Pixels: pagepix (20), scrollpix (17), radiopix set, listclip (4,181 rows) byte-identical to
  lean; demopix (Amiberry): 26 of 27 shots pixel-identical to lean's, the 27th (Virtual) closer to
  MUI 3.8 (the border knobs, above); 17 of 27 identical to MUI 3.8 as lean (InputHandler's
  counter and Layout's random places as always).
- opbench all 27 against lean, four instances over two rounds: every operation within lean's
  spread or faster (full redraw 148.4-148.5 against 148.2-148.4, list active and row scroll
  within the spread of lean's own runs this session).
- stackrun: see "Left open" (the instances did not answer under the host's load this session).

## Rewrite: Group (2026-11-13, branch `rw-group`)

The third class of the "rewrite for m68k" phase (roadmap): Group (`classes/group.o` 22,820 bytes
of code) with what only it uses, against targets set by our partner after round `draw1` (on a
68000 OpenMUI's full redraw was 7 % slower than MUI 3.8's and application creation 0-4 %: the
library's own code must get much cheaper). Group's instance data stays private to `group.c`; the
white-box checks read its offsets from `tests/group_layout.py` now (one place). Same rules as
the rounds before. All figures are **emulator figures** (FS-UAE cycle-exact; demopix and the
suite on Amiberry).

### Targets and results

ms per operation, `opbench` (the same binary on every library), FS-UAE cycle-exact; A600 = a600-31
(68000 7 MHz, OS 3.1) with 4 MB fast RAM and MUI 3.8 copied on as in round draw1, A1200 =
a1200-31-mui38 (68EC020 14 MHz, OS 3.1). Medians of 5 (A600) or 9 (A1200) repetitions per
instance; ranges over instances and rounds. MUI 3.8 on the A600: 9 instances over six rounds
this session; on the A1200 round draw1's three instances (the same binary and machine).

| target | MUI 3.8 | lean (before) | rw-group (after) | after / MUI 3.8 | reached |
|---|---:|---:|---:|---:|---|
| A600 full redraw | 470.2-478.1 | 504.1-506.6 | 477.6-477.7 | 1.00-1.02 | **no**: within MUI 3.8's spread, not below its faster boots |
| A600 app+windows create | 916.8-941.2 | 935.4-960.1 | 897.0-946.3 (earlier builds of the round 895-920) | 0.95-1.01 | about: faster in 9 of 10 instances, one instance 946 |
| A1200 full redraw | 140.6-150.9 | 148.2-148.6 | 140.9-141.0 | 0.93-1.00 | yes |
| A1200 app+windows create | 235.2-239.4 | 232.4-244.6 | 218.7-219.8 | 0.91-0.93 | yes |
| memory: first program (MUI-Demo cold) | 460,296 | 450,848 | 444,592 | | yes (-6.3 KB) |
| memory: each further | 210,632-218,888 | 196,776-196,840 | 193,608-193,672 | | yes (-3.2 KB) |
| Group code (`classes/group.o`) | | 22,820 | 19,304 (-15.4 %) | | markedly smaller |
| Group instance data | 42 | 68 | 36 | | below MUI 3.8's |

The other operations against lean (A1200 two rounds of two instances each, A600 two instances
of the final build plus the round's earlier builds): relayout 193 -> 180 ms on the A1200 (MUI
3.8 198-207) and 691-695 -> 643-644 on the A600 (MUI 3.8 698-706: now 0.92); window open+close
420 -> 408 and 1482-1488 -> 1446-1448; uniconify 356.5 -> 343.5 and 1303 -> 1262; register page
45.4 -> 43.7 and 158.4 -> 151.0; cycle set 2.38 -> 2.21 and 9.4 -> 8.7; radio set 9.63 -> 9.40;
the rest within lean's spread. **Iconify on the A600** is bimodal on both libraries (it waits for display frames): lean's
medians 239.6-249.5 ms in five instances, the branch's builds' 227.7-236.2 in eight and
248.9-271.7 in five (fastest repetitions: lean 233.0-240.3, the branch 226.5-247.6; MUI 3.8
297-316). Whether the branch lands in the slow mode more often is not settled by these 13
instances: left open. The A1200's iconify is lean's (77.3-77.6 against 77.5-77.6).

### What was rewritten

| commit | what |
|---|---|
| 78112281 | **The whole class.** One minmax and one layout function for both directions: the axis is an index into the child's Area data (minimum, maximum, default, size, weight and disappear level of either axis from one pointer), where lean had a horizontal and a vertical copy of each; the two directions keep their measured differences (a horizontal group adds its children's default widths also of weight 0 and SameWidth raises the minimum it counts; a vertical one adds the minimum height of a weight-0 child and SameHeight sets the children's minimum heights). **The children walked by their nodes** (the successor read before the body, as NextObject() allows): no function call per child in every walk (lean called ZuneNextObject for each child of every walk: minmax, layout, draw, show, setup, dispose). **The dispatcher a sorted table** (62 methods, halved; the methods that only belong to the group itself point at DoSuperMethodA, anything else goes to the children, then Area). **Rarely used state in a block of its own** (`struct GroupExtra`: the title group of MUI 4's tabs, a grid's columns, rows and arrays, a virtual group's state), made when a group needs it. **OM_NEW** reads the frame from Area's data (lean made an OM_GET through every class of every new group) and adds its children itself (lean: CoerceMethod and then OM_ADDTAIL through every class of each child). **The gaps** of a group whose background is a pen all the way to the window's are RectFills of that pen, found once per draw (`zune_background_fill_pen`, area.c; lean made a MUIM_DrawBackground walk up the parents for every gap), the same rectangles. **Group_PassesBackground** is a flag test (`MADF2_PLAINGROUP`, set at OM_NEW), inlined where Area walks the parents. The helpers holding big buffers or a layout message (the gap fill, a hook's MINMAX and LAYOUT, asking the children for their sizes, the 1D sizes) are functions of their own, off the recursive frames |
| 33730c74 | **Instance data 36 bytes** (lean 68, MUI 3.8 42): the visible-child count counted in the layout instead of kept. An even number of longwords' worth keeps the data of Group's subclasses where it was: with 38 bytes List's fields moved half a longword and list insert 1000 was 2 % slower on the 68020 (a 68020 reads a longword that is not on a longword boundary in two bus cycles). The dispatcher tests the draw, OM_SET and OM_GET first |
| 8250ef48 | a virtual group's frame ring cleared in one loop |
| 237986ca | **the methods subclasses send most** (a List's row backgrounds, AskMinMax, the layouts, Show, Hide, HandleEvent) tested before the table: on a 68000 its search cost more than GCC's compare tree (list active +1.5 % on the A600 before) |
| a0a49cfb, c400994b | the band sweep tried as edge events with a bit mask per band (no faster: full redraw 142.1 against 141.8 ms on the 68020, 480-484 against 478-479 on the 68000, its variable shifts) and taken back; kept from it: a group without children (a List) paints its inner box at once, Group_PassesBackground always inlined, a virtual group's autoscroll a helper per axis |

**Not moved to modules:** virtual groups (every Scrollgroup), page groups (every Cycle and
Register) and Columns/Rows (ColGroup, in MUI-Demo and opbench's own window) are used by MUI 3
programs; in a module they would be loaded by nearly every program. What only MUI 4 uses (the
title group) costs a pointer in the extra block, nothing in the 36 bytes.

**Tried and not taken** (measured): the edge-event sweep above; 38-byte instance data (List
2 % slower on the 68020, above); a merged MUIM_FindUData/GetUData/SetUData/SetUDataOnce (frame
24 -> 40) and a merged ExitChange/ExitChange2 (frame 8 -> 16): kept as separate functions;
the virtual group's offsets kept in its block during OM_SET (a set from inside the set's own
notification would overwrite the outer one's: kept as locals).

### Sizes

| | lean (65eed3a2) | rw-group |
|---|---:|---:|
| Group's code (`classes/group.o`) | 22,820 | 19,304 |
| library code (`size`) | 234,428 | 231,344 |
| library file, stripped | 251,088 | 248,012 |
| Group instance data (MUI 3.8: 42) | 68 | 36 |
| MUI-Demo first program (MUI 3.8: 460,296) | 450,848 | 444,592 |
| MUI-Demo each further (MUI 3.8: 210,632-218,888) | 196,776-196,840 | 193,608-193,672 |

Group's biggest functions now: AskMinMax 2,226 bytes (the four minmax kinds inlined), Layout
1,332 (the three layouts), the gap fill 856, the clamp-and-share pass 816, OM_NEW 712, OM_SET
648, the method table 496, OM_GET 494, a virtual group's draw 456. Area's `zune_background_fill_pen` (+128) and
Window's `zune_window_background_fill_pen` are the gap fill's; Group_PassesBackground inlined into
Area's parent walks +124. The first program's 6.3 KB: about 3 KB of code and 3.2 KB of data (32
bytes less in each group, list, listview and scrollbar: about a hundred in MUI-Demo).

### Checked (emulators)

- `make check` after every library commit (the white-box checks check_clipping,
  check_custom_backfill, check_dynamic_layout, check_group_parent and check_virtual_scroll read
  Group's offsets from `tests/group_layout.py`; a virtual group's state sits in the extra block
  now and the update states are flags).
- `-fstack-usage` of every library and class-file function against lean: none larger (smaller:
  AskMinMax 180 -> 116, Layout 128 -> 88, Draw 96 -> 60, OM_SET 100 -> 80, the dispatcher 40 ->
  24, group_draw_frame_and_gaps 1,148 -> 312; the gap fill a function of its own, 744, reached
  from it: 1,056 together). Frames that grew on the way and were brought back: the merged
  UData methods and ExitChange (split again), InitChange and change_active_page (the data
  pointer as a pointer of its own, group_title always inlined), Layout1D_mui_redistrib (its
  share pass a function of its own), a virtual group's DrawBackground (the offsets moved in the
  message and back, no copy of it), HandleEvent (the autoscroll axis a helper).
- stackrun (FS-UAE, lean and the branch side by side, two runs each, the branch's at two of
  its builds): MUI-Demo 5,044 -> 4,992, Layout
  2,224, Virtual 2,168, Pages 2,196, Slidorama 2,260 on both.
- Pixels: demopix (Amiberry, both libraries' shots): 25 of 27 identical to lean's, the other two
  InputHandler's timer text and Layout's random places as always; against MUI 3.8 17-18 of 27 as
  lean. pagepix, radiopix, scrollpix and listclip (4,181 rows) identical to lean's.
- fullcheck (FS-UAE): MUI-Demo with its eight sub-windows and the other 18 MUI 3.8 demos opened and closed on lean
  and on the branch: the same windows and the same lost figures (608 / 200 / AppWindow 264), no
  alert.
- The suite: all 144 programs of the groups mui3, mcc (UP-Demo among them) and mui5 on OS
  3.1 (Amiberry, three instances per library, lean and the branch side by side, the
  border-scroller programs among them): 141 compared, 138 the same in status, windows and their
  sizes. The three others run again alone on both: mailtext-demo (frozen once on the branch)
  the same; SimpleMail's quit broken on both (lean reset, the branch froze: its known quit);
  **the HTMLtext demo's window** 85x71 on lean, 84x256 then 87x71 on the branch's builds,
  143x83 on real MUI 3.8: its own layout hook reads fields of the MINMAX message that are no
  input (a zeroed message gives 62x71), so its size follows what happens to be on the stack;
  left as lean leaves the message (not cleared). Memory in use with the windows open (first run from boot)
  lower or equal on 135 of the 136 programs with figures on both (the code and 32 bytes per
  group; AMPlifier +64 bytes, its second run equal): YAM 2.9 and 2.10 -28.7 KB, MultiRen
  -11.7 KB, AmigaGPT -10.6 KB; on the second run none higher.

## Rewrite: Area (2026-11-13, branch `rw-area`)

The fourth class of the "rewrite for m68k" phase (roadmap): Area (`classes/area.o` 17,072 bytes
of code), the base class of every visible object, with what only it uses. After the Group round
the 68000's full redraw was level with MUI 3.8 and what was left was mostly Area's (its draw, the
background and frame of every object). Area's instance data was already MUI 3.8's 108 bytes (the
public part up to offset 108 is MUI's `struct MUI_AreaData`; "114" in older notes is before
072a96c4); it stays. Same rules as the rounds before. All figures are **emulator figures**
(FS-UAE cycle-exact; demopix and the suite on Amiberry).

### Targets and results

ms per operation, `opbench` (the same binary on every library), FS-UAE cycle-exact; A600 = a600-31
(68000 7 MHz, OS 3.1) with 4 MB fast RAM and MUI 3.8 copied on, A1200 = a1200-31-mui38 (68EC020
14 MHz, OS 3.1). Medians of 5 (A600) or 9 (A1200) repetitions per instance; ranges over the
instances and rounds of this session (MUI 3.8 on the A600 four instances over three rounds; on
the A1200 round draw1's three instances, the same binary and machine).

| target | MUI 3.8 | lean (before) | rw-area (after) | after / MUI 3.8 | reached |
|---|---:|---:|---:|---:|---|
| A600 full redraw | 470.2-476.7 | 475.0-477.9 | 444.7-444.9 | 0.93-0.95 | **yes** (-7 % against lean) |
| A600 app+windows create | 928.8-945.4 | 893.8-930.5 | 915.8-923.3 | 0.97-0.99 | below MUI 3.8 in every instance, but within the instances' spread, as lean: **not clearly** |
| A600 relayout | 697.7-704.8 | 639.6-644.0 | 613.4-614.3 | 0.87-0.88 | (-4.5 %) |
| A1200 full redraw | 140.6-150.9 | 140.4-141.1 | 133.7 | 0.89-0.95 | **yes** (-5 %) |
| A1200 app+windows create | 235.2-239.4 | 216.4-227.7 | 225.0-225.4 | 0.94-0.96 | yes (as lean: Area is not where creation's time goes) |
| A1200 relayout | 197.6-207.3 | 180.2-180.6 | 173.4 | 0.84-0.88 | (-4 %) |
| memory: first program (MUI-Demo cold) | 460,296 | 444,560-444,608 | 443,048 | | yes (-1.5 KB: the code) |
| memory: each further | 210,632-218,888 | 193,560-193,672 | 193,512-193,576 | | yes (about even: MUI-Demo's input objects save 8 bytes each in their live blocks) |
| Area code (`classes/area.o`) | | 17,072 | 15,568 (-8.8 %) | | smaller; less than Group's -15 % (the common draw is new code) |
| Area instance data | 108 | 108 | 108 | | MUI 3.8's already; the live block of an input object 80 -> 72 |

The other operations against lean (the final build, two instances each on both machines): the
A1200's cycle set 2.21 -> 2.02, radio set 9.40 -> 8.52, button click 17.5 -> 16.6, window
open+close 408.7 -> 401.1, uniconify 345.4 -> 338.7, register page 43.8 -> 42.6, popup 96.8 ->
95.5; the A600's cycle set 8.72 -> 7.92, radio set 36.9 -> 33.0, button click 72.6 -> 62.7-69.8,
window open+close 1443 -> 1400, uniconify 1263 -> 1248, register page 151.3 -> 146.0, popup 349.9
-> 341.6-345.6; all others within lean's spread (iconify bimodal on the A600 as before).

**What did not move**: application creation is mostly memory allocation (exec's allocator is 28 %
of its profile on the 68020) and Notify's and the subclasses' work; Area's part (its OM_NEW and
dispatcher) is about 5 %. On the A600 it stays a little below MUI 3.8 in every instance measured
(0.96-0.99) but within the spread of the instances, as lean: "clearly below" is not reached.
`list insert 1` stays 1.02 of MUI 3.8 on the A600, as lean.

### What was rewritten

| commit | what |
|---|---|
| 08613cd1, a97db257, dda163c5 | **The common draw**: a built-in square frame of a box of at least 8x6 pixels, FillArea, no title, no custom backfill, no phantom or hidden frame, no virtual group (nearly every object): the background is one pen RectFill (the object's own pen, or the pen it inherits, found in one walk up the parents with rw-group's `zune_background_fill_pen`), then the frame's draw function with a static corner-hint image (`area_draw_plain`). Lean resolved the frame twice, went through a 148-byte-frame background function (rectangle arrays, the rounded frames' clip, a walk to fill and a second walk for the corner hint) and a 176-byte-frame frame function (a `dt_frame_image` cleared per draw). **The frame's top rows are no longer filled with the parent's background first**: for every framed child drawn with MADF_DRAWFRAME lean filled them (a full MUIM_DrawParentBackground dispatch, a walk and a blitter RectFill) and the frame painted over them; every built-in square frame paints all its top rows in such a box and its top-right bevel corner is MPEN_BACKGROUND either way, so the pixels are the same. FST_WIN_BEVEL takes the general path: its recessed state's inner corners lie on its outer line, which lean's corner hint leaves in the line's pen (`tests/lean/framethick.c` found the two pixels). Everything else (titles, custom, rounded, phantom and hidden frames, custom backfills, no FillArea, virtual groups, frame-only draws, small boxes) takes the general path as before |
| 2b9b04a3 | **Drag methods in the drag module, AROS's methods in Zmui45**: MUIM_DoDrag, CreateDragImage, DeleteDragImage, DragBegin and DragFinish (with the drop target's dashed outline) in `areadrag.c`, part of Zdragdrop.mui, which every drag loads anyway for its image and events; MUIM_DrawBackgroundBuffered, QueryFrameCharacteristics and CreateFrameClippingRegion, AROS Zune's own methods (MUIB_Area), which no MUI program sends, in Zmui45.mui. Its dispatcher let MUIM_DragBegin and MUIM_DragFinish fall through to MUIM_DragDrop's and MUIM_DragReport's answers (a drop target's outline not drawn): found in the final review, fixed in 794462e1 (after the round's measurements, which it does not touch: two case labels) |
| a3299ef9, 2d4e9784 | **Context menus in Zmenu, the drag start in Zdragdrop, shared attributes**: the right button's press, moves and release over an object with a context menu (`areamenu.c`) are part of the menu module, which the menu's window needs anyway; whether a move over a draggable object starts its drag (the settings' distance and qualifier) and the start are in the drag module, asked only for draggable objects. OM_NEW and OM_SET hand the attributes they take alike to one function (`area_set_plain`), reached only by its own tags (through `default:` every subclass attribute paid a second search: slider set, notify chain, list insert 1 were 1-3 % slower) |
| a11895e7 | **The frame sizes in one function** (`area_frame_sizes`: inner spacings, title room, box offsets; Setup resolved the frame three times) and **the live block 72 -> 64 bytes** (80 -> 72 with AllocVec's): the click position in WORDs, the open context menu in the extension only context-menu objects make |
| f36326a4 | **A rounded frame's background in the round frame module** (`arearound.c` in Zframes.mui, which draws those frames, types 5, 7, 8, A and B, anyway); OM_GET's flag attributes share one store |
| 81b17bb6 | **The frame lookup and the active outline off the dispatcher's frame** (`area_frame_gfx` for AskMinMax and Draw): a frame spec string's buffer was on the dispatcher's frame, which every method of every object pays at each nesting level: 84 -> 68 bytes |

**Not moved to modules**: bubble help (MUI 3 programs use it; it is in `bubbleengine.c` already),
the context menu's attribute and its two methods (tiny), MUIM_DragQueryExtended (sent to every
object under the pointer during a drag: a module call per object), custom backfills (IBrowse,
Newstring), titled frames (every GroupFrameT).

**Tried and not taken** (measured): the whole MUIM_Draw out of line (the dispatcher's frame 84 ->
80, but MUI-Demo's stackrun 32 bytes deeper: its frame under the general path's frame function);
the common draw fully inline (dispatcher frame 84 -> 112-140: the frame call's ten and the image
draw's eleven pushed arguments); `__area_finish_minmax` as one function per axis (140 bytes
smaller, frame 28 -> 36-48 in every form tried: two calls' deferred pops, or six saved
registers); a shared timer-start function (36 bytes larger: GCC did not inline it); a shortcut key
handled with a `goto` instead of a second HandleEvent (no smaller); register-argument draw
functions to make the general path a tail jump (GCC 16 does not sibcall them).

### Sizes

| | lean (0b58e8c3) | rw-area |
|---|---:|---:|
| Area's code (`classes/area.o`) | 17,072 | 15,568 (-8.8 %) |
| library code (`size`) | 231,312 | 229,896 |
| library file, stripped | 247,980 | 246,504 |
| Zmui45.mui / Zdragdrop.mui / Zmenu.mui / Zframes.mui (files) | 16,156 / 8,560 / 12,452 / 7,868 | 16,856 / 10,404 / 12,980 / 9,208 |
| Area instance data (MUI 3.8: 108) | 108 | 108 |
| live block of an object that takes input (with AllocVec's) | 80 | 72 |
| MUI-Demo first program (MUI 3.8: 460,296) | 444,560-444,608 | 443,048 |
| MUI-Demo each further (MUI 3.8: 210,632-218,888) | 193,560-193,672 | 193,512-193,576 |

Area's biggest functions now: the dispatcher 3,316 (Setup, Cleanup, AskMinMax, Draw's choice,
Show, Hide, HandleEvent and the small methods inlined), OM_SET 1,290, OM_NEW 1,084, OM_GET 1,066,
the general background 954 and frame 778, the common draw 610, the minmax finish 560 (lean's).

### Checked (emulators)

- `make check` after every library commit.
- `-fstack-usage` of every library and class-file function against lean: none larger. Smaller:
  the dispatcher 84 -> 68 (every method of every object, at each nesting level), the general
  background 148 -> 144, OM_NEW 36 -> 32. New: `area_draw_plain` 96 (the common draw's fill and
  frame, under the dispatcher where lean had the 148- and 176-byte background and frame
  functions), `area_frame_gfx` 44, `area_frame_sizes` 48 (lean's set_inner_sizes 44 and
  set_title_sizes 60), `area_active_outline` 44 (lean's _zune_focus_new 48), `area_set_plain` 28;
  in the modules `zmod_area_drag` 192, `zmod_area_round_background` 148, `zmod_area_aros45` 104,
  `zmod_area_menu` 56, `zmod_area_drag_motion` 48 (all reached only through `zune_modcall`).
- stackrun (FS-UAE, lean and the branch side by side, three rounds, plus the final build's frame
  experiments): MUI-Demo **4,992 -> 4,976** (lean 4,992 in five runs; the final build 4,976 in
  four), Layout 2,224, Pages 2,196, Slidorama 2,260 on both; Virtual 2,168 on both, except one of
  the final build's four runs at 2,204 (lean 2,168 in all five; its own timing, as Virtual and
  Slidorama varied in earlier rounds). On the way the branch was 32 bytes deeper (5,024) from the
  moment the drag and AROS methods left the dispatcher (bisected with stackrun over the round's
  commits; the context menu and drag modules alone, removed from the instance, changed nothing).
  The depth followed the dispatcher's frame, which every nested method crosses: 84 in lean, 92
  then 84 again on the way (5,024 both times, with the active outline inlined into it), 80 with
  the outline a function again (5,008), 68 with the frame lookup out of it too (4,976). Not
  explained to the byte; each step measured.
- Pixels: pagepix (20), radiopix (120 lines), scrollpix (17), listclip (4,181 rows) identical to
  lean after the first commit and for the final build; demopix (Amiberry, the OpenMUI side, lean
  and the final build): 26 of 27 shots pixel-identical, the 27th Layout's random places as
  always; `tests/lean/framethick.c` (all 21 frame types and states of MUI's frame list, thin and
  thick, spec strings) identical to lean (it found FST_WIN_BEVEL's two corner pixels, fixed in
  dda163c5).
- New black-box test `tests/lean/ctxdrag.c` (input.device events into the program's own MUI
  loop: a context menu opened on a button, a right click beside it, a short click on a draggable
  object, a drag onto a custom drop target): the same output on lean and the branch (the menu
  opens and closes, no trigger beside it, the click selects without a drag, the drop target gets
  DragQuery, DragBegin, DragDrop and DragFinish). Its own input events do not reach the menu's
  choice on either library (the item is highlighted at the release, no trigger arrives); its
  "manual" mode waits 30 s for the real mouse: with `wasabi mouse down --right`, moves onto
  "Check" and `up --right`, both libraries report the trigger and the item checked (the choice
  now runs in Zmenu.mui).
- fullcheck (FS-UAE): MUI-Demo with its eight sub-windows and the other 18 MUI 3.8 demos opened
  and closed on lean and on the final build: the same windows at the same places and sizes, the
  same lost figures (608 / 200 / AppWindow 264), no alert.
- Memory (MUI-Demo cold, OS 3.1, `m.sh`, FS-UAE, the same session): above.
- The suite: all 184 programs of the groups mui3, mcc (UP-Demo among them) and mui5 on OS 3.1
  (Amiberry, three instances per library, lean and the final build side by side; the border
  scroller programs among them): 178 the same in status, windows and their sizes. Run again
  alone on both: LumiTorrent (frozen once on lean), EvenMore (reset once on the branch) and
  DASModPlayer (frozen once on lean) the same; SpeedBar demo6 448 or 449 pixels wide on both
  (its known flip); **MenuImages (mui5)** gets no window on lean and its window on the branch,
  twice each. **NewsCoaster 1.61 resets the machine on the branch** at its first start, when its
  "New User" window's Okay is pressed (every run on the branch; lean, real MUI 3.8 and MUI 5
  three runs each, run it). Found to be NewsCoaster's own bug, which lean only survived: the hook
  that creates the user has a 41,548-byte stack frame (`move.l a5,-(sp); move.l sp,a5; add.l
  #-41548,sp`), and SAS/C addressed its locals beyond 32 KB with 16-bit displacements, so the two
  copies of the new user record's pointer meant for `-33068(a5)` and `-33064(a5)` go to
  `+32468(a5)` and `+32472(a5)` (instructions at its code hunk 1 offsets 0x130de and 0x13204): 32 KB
  above the hook's frame, past the top of NewsCoaster's stack, into whatever lies there. On the
  test machine that is muimaster.library's code: a build with a code checksum in the dispatchers
  shows **lean's code overwritten too**, at the same address and code offset 0x7C10 with the same
  record pointer, inside `zune_pen_spec_to_intern`, on a branch that run never takes; in this
  round's builds the code moved by a few bytes and offset 0x7C10 holds the instructions just
  before its `memset` call, run by the next MUI_ObtainPen: the CPU runs the pointer as code
  (illegal instruction, F-line or bus error by build). On MUI 3.8 and MUI 5 the same 8 bytes are
  written (the same instructions run); what lies there was not looked at, they run it. Not fixed in OpenMUI: where the write lands depends
  on the memory layout of each machine, not on anything a MUI implementation passes or returns
  (the experiments that seemed to "fix" it moved code, the stack swap had nothing to do with it);
  moving the hot code away from offset 0x7C10 would only hide it on this one test machine.
  Memory in use with the windows open (programs with figures on both): first run from boot about
  1.5 KB lower per program (the code), second run
  equal to within a few hundred bytes.
- After the DragBegin/DragFinish fix (794462e1, the final build): the mui3 group again (100
  programs, three instances, against lean's run above): 96 the same; NewsCoaster as above;
  MD2 ok once here, "exited" on both libraries when run alone (its flip); LumiTorrent and
  DASModPlayer as in lean's run above (lean froze once). opbench once more on the final build:
  A1200 full redraw 133.7 ms, relayout 173.1, creation 224.6; A600 full redraw 443.8, relayout
  611.2, creation 916.5, list insert 1 32.7 (MUI 3.8 32.5-32.8): as the round's figures above.

## Rewrite: Application (2026-11-14, branch `rw-app`)

The fifth class of the "rewrite for m68k" phase (roadmap): Application (`classes/application.o`
16,120 bytes of code) and what creating an application and its objects costs. After the Area
round creation on the 68000 stayed 0.97-0.99 of MUI 3.8, within the instances' spread: its time
was exec's allocator and the classes above Area, it was thought. Same rules as the rounds
before. All figures are **emulator figures** (FS-UAE cycle-exact; demopix and the suite on
Amiberry).

### Targets and results

ms per operation, `opbench` (the same binary on every library), FS-UAE cycle-exact; A600 = a600-31
(68000 7 MHz, OS 3.1) with 4 MB fast RAM and MUI 3.8 copied on, A1200 = a1200-31-mui38 (68EC020
14 MHz, OS 3.1). Medians of 5 (A600) or 9 (A1200) repetitions per instance; ranges over the
instances of this session (lean 13 on the A1200 and 7 on the A600, the final build 4 and 2;
MUI 3.8 two on the A1200, one on the A600; MUI 3.8 of the Area round: A600 929-945, A1200
235-239). Creation varies 3-7 % between instances of one library (lean 215-230 ms on the
A1200); side by side in one round: A1200 lean 219.1 and 232.7, rw-app 183.5 and 185.8; A600 lean
900.0, the build before the last commit 761.6.

| target | MUI 3.8 | lean (before) | rw-app (after) | after / MUI 3.8 | reached |
|---|---:|---:|---:|---:|---|
| A600 app+windows create | 947.8 (928.8-945.4) | 900.0-930.1 | 758.4 | 0.80-0.82 | **yes** (-16-18 %) |
| A1200 app+windows create | 235.5-236.3 | 215.2-232.7 | 183.5-189.4 | 0.78-0.80 | **yes** (-15-19 %) |
| A600 prefs+app (empty) | 369.6 | 215.5-222.4 | 66.0-66.9 | 0.18 | **yes** (-70 %) |
| A1200 prefs+app (empty) | 92.3-93.1 | 53.5-62.3 | 15.9-16.2 | 0.17 | **yes** (-71 %) |
| A1200 prefs+app with a full `ENV:OpenMUI/global.prefs` | | 321.4-328.0 | 57.4 | | (-82 %) |
| A600 the same | | 1,371.9 | 237.4 | | (-83 %) |
| memory: first program (MUI-Demo cold) | 460,296 | 443,040 | 439,760 | | **yes** (-3.3 KB) |
| memory: each further | 210,632-218,888 | 193,512-193,576 | 193,584 | | **yes** (8 bytes more: the hash pointer) |
| Application code (`classes/application.o`) | | 16,120 | 11,484 (-29 %) | | smaller; the rest in Zapp.mui (3,824) |
| Application instance data | | 370 | 370 | | (the window positions were on demand already) |

Every operation (A1200 left, A600 right; the same instances):

| operation | A1200 MUI 3.8 | A1200 lean | A1200 rw-app | A600 MUI 3.8 | A600 lean | A600 rw-app |
|---|---:|---:|---:|---:|---:|---:|
| prefs+app (empty) | 92.3-93.1 | 53.5-62.3 | 15.9-16.2 | 369.6 | 215.5-222.4 | 66.0-66.9 |
| app+windows create | 235.5-236.3 | 215.2-232.7 | 183.5-189.4 | 947.8 | 900.0-930.1 | 758.4 |
| window open+close | 520.3-522.7 | 399.8-402.1 | 399.5-401.9 | 1779.4 | 1400.2-1406.8 | 1401.6-1402.3 |
| full redraw | 140.4-150.7 | 133.4-133.8 | 133.7-133.8 | 472.2 | 443.2-445.8 | 444.6-444.8 |
| relayout | 197.5-207.2 | 173.0-173.3 | 173.1-173.4 | 701.4 | 611.3-613.9 | 613.3-613.5 |
| slider set | 4.04-4.09 | 2.73 | 2.73-2.74 | 15.8 | 10.1-10.2 | 10.2 |
| notify chain | 7.82-7.93 | 5.65-5.67 | 5.66-5.67 | 30.6 | 21.0-21.2 | 21.0 |
| cycle set | 2.44 | 2.02 | 2.01-2.02 | 9.44 | 7.87-7.92 | 7.91 |
| radio set | 15.6 | 8.49-8.52 | 8.50-8.51 | 60.7 | 32.9-33.0 | 32.9 |
| text set | 2.50-2.51 | 2.39-2.40 | 2.39 | 9.72 | 9.38-9.52 | 9.42-9.45 |
| list insert 1 | 10.3 | 8.10-8.28 | 8.09-8.23 | 32.5 | 32.7-33.4 | 33.0-33.1 |
| list insert 100 | 829.5-832.8 | 60.3-62.3 | 61.0-62.4 | 2759.6 | 226.5-231.6 | 230.8-232.1 |
| list insert 1000 | 6652.4-6661.6 | 247.7-248.9 | 248.2-249.3 | 24026.6 | 1008.4-1019.7 | 1013.5-1014.5 |
| list active | 21.1 | 18.7-19.1 | 18.7-18.9 | 65.1 | 61.0-62.7 | 61.3-61.9 |
| list scroll line | 14.6 | 13.2-13.3 | 13.2-13.3 | 40.0 | 37.0-37.7 | 37.4-37.5 |
| list scroll page | 44.4-44.5 | 39.2-39.7 | 39.3-39.6 | 154.0 | 134.8-136.9 | 135.9-136.3 |
| list sort 1000 | 658.5-658.8 | 93.6-95.7 | 94.7-94.9 | 2503.8 | 380.2-386.3 | 383.8-386.3 |
| button click | 22.3-22.4 | 16.6 | 16.6-16.8 | 91.5 | 62.7-69.0 | 66.0-68.9 |
| string type | 7.49-7.55 | 7.34-7.37 | 7.33-7.37 | 30.7 | 29.1-29.5 | 29.2 |
| string backspace | 7.45-7.47 | 7.17-7.25 | 7.23-7.25 | 30.4 | 28.6-29.1 | 28.7-28.9 |
| menu open+close | 13.2 | 13.1-13.5 | 13.1-13.2 | 50.7 | 45.9-50.7 | 46.3-47.6 |
| iconify | 87.0-89.0 | 75.5-78.6 | 77.5-78.7 | 323.7 | 240.5-269.4 | 247.7-269.1 |
| uniconify | 449.9-451.3 | 337.0-339.0 | 337.2-339.7 | 1556.4 | 1232.8-1248.1 | 1247.8 |
| register page | 53.7-53.8 | 42.5-42.6 | 42.5-42.6 | 164.1 | 145.7-146.6 | 145.8-145.9 |
| popup open+close | 120.0 | 95.0-96.4 | 95.3-96.0 | 416.0 | 340.3-347.5 | 341.2-346.8 |
| window resize | 230.1 | 220.0-220.4 | 220.1-220.5 | 630.6 | 540.1-590.1 | 528.5-531.8 |

Everything but creation is lean's within the spread of the instances, or a single instance's
median up to 0.6 % above lean's highest (A1200 list insert 100 62.4 against 62.3, list insert
1000 249.3 against 248.9, uniconify 339.7 against 339.0, button click 16.8 against 16.6; their
fastest repetitions as lean's; the same operations in the round's earlier builds were within
lean's spread). The A600's iconify is bimodal on both libraries (frame
waits, as in the rounds before); its window resize varies with the boot. One A1200 instance
(`rwapp-0`) gave figures of a machine not cycle-exact (create 10 ms), and twice before a run
without the library or without the window: its copy was reused for another machine; left out.

### Where creation's time went

Found with `opbench prof` (pcsample on the 68020) and `opbench count` (the OS calls):

- **A settings file written at every quit**: with window positions remembered on exit (the
  default) an application read and wrote `ENV:OpenMUI/<base>.prefs` at OM_DISPOSE even without
  a position to keep, and the file it had created made the next start look in ENV:OpenMUI:
  five Opens and a write per start and quit (4de4ca2c: create 216 -> 174 ms, prefs+app 56 -> 15
  ms on the 68020). It shows only from the second start on.
- **Settings read as lists**: Dataspace (which Configdata is) kept its records in a list; adding
  one walked the list for its id, finding one walked it again: a full global.prefs is about 200
  records, O(n²) twice, about 300 ms per application on the 68020 and 1.1 s on the 68000
  (Node_Next alone 35 % of the profile). And each application parsed its 24 saved key bindings
  (ParseIX, ~0.3 ms each).
- **exec's allocator** looked like 30 % of creating opbench's application in the profile (ROM's
  Allocate and Deallocate; ~276 exec allocations against MUI 3.8's 58 plus 186 AllocPooled), but
  pooling the objects bought little (below): the profile's ROM bucket was the allocator walking
  the free list partly for the settings file's I/O and records.

### What was rewritten

| commit | what |
|---|---|
| 4de4ca2c | **No settings file written at quit when no window position was ever stored or read** (the file is no longer created empty: it would hold nothing the next start reads) |
| 26c01d23 | **Dataspace by hash**: the records keep their order in the list (WriteIFF writes them so) and are found through 32 hash chains; ReadIFF adds them directly under the semaphore it holds when the object is a Dataspace or the library's Configdata (no program's subclass could have its own Add). **Key bindings parsed once** for every application |
| e683deb3 | **A settings file's records in one block** (one allocation instead of ~200); a replaced or removed record of the block is only unlinked. `tests/lean/dsorder.c` (public API: ReadIFF, Add, Remove, Find, WriteIFF, Clear over a full global.prefs): the same output and the same written file on lean, rw-app and MUI 3.8 |
| 0bcfe438 | **Application's rarely used parts in a module, Zapp.mui** (`appx.c`, `classes/zapp.c`, the instance data in `classes/application_private.h`); one module function takes all its methods (one stub). Without the module they fail as on low memory (an ARexx command answers RETURN_FAIL). What it holds in the end: below |
| b98a1423 | **Whole functions rewritten**: OM_NEW, OM_SET and OM_GET share one table of the plain attributes (field, I/S/G, BOOL or BYTE), the rest are helpers of their own; the input loop in parts (the signal mask one function for NewInput and the old Input, the timers, the other ports out of line); OM_DISPOSE drains its ports with one helper; PushMethod's and ReturnID's nodes sized blocks without AllocVec's header |
| 18ea3ede | **The dispatcher a sorted table** (32 methods, order checked by the compiler) searched in assembly that keeps a0-a2, so the dispatcher keeps its arguments in registers (frame 28 -> 24 under every method); NewInput, InputBuffered and Input tested first and run through one deep_call |
| 3f98009a | **A cached key binding found by its place**: one strcmp per binding (was one per cached binding); 48 entries, defaults and saved |
| a4f42159 | **Zapp.mui's own copies of rexxsyslib's and commodities' bases brought up to date**: a module copies the library bases when it is loaded (classfile.h); rexxsyslib is opened by the library at the first ARexx message, so a module loaded before (by the iconify hotkey) had a NULL RexxSysBase and the first ARexx command with a result (INFO) crashed the machine. Found by the hotkey test below |
| 8e39fdd1 | **A block record's data ends in zeros** (a damaged file's string without its terminator, or a 3-byte ULONG, ran into the next record's node: prefsfuzz seed 51) |
| eb39aef1, 91afd6e4 | **What programs use back in the library**: LoadSeg traces showed WbMan (a MUI 3.8 demo), YAM, IBrowse, AmIRC, MultiRen and Archiver loading the module at start: every menu item that changes sends UpdateMenus, old programs use Get/SetMenuCheck/State, most programs restore their windows' state with MUIM_Application_Load (and Save at quit), some set settings with SetConfigItem (which closes and reopens the windows like SetConfigdata), YAM and IBrowse give MUI 4's MUIA_Application_UsedClasses on MUI 3 too, Popasl sends UnpushMethod when disposed with its requester's process. With these in the library none of them loads Zapp.mui |
| 6c2e491f | **Execute/Run (MUI 4) in the library again**: the suite showed twelve of the MUI 5 SDK's demos 5 KB higher at their first start; they run their loop with Execute (82 bytes) |
| a68c456d, 8ef40aac | **The object pool, tried and taken out**: Notify made and freed rootclass's part of every object itself from an exec pool shared by all programs (4 KB puddles), with the notification nodes. Measured at the end, the rest of the round the same: creation 3.6 % faster on the 68020 (174.6 against 179.9 ms side by side), 1.3 % on the 68000; for 2.9 KB more in the first program, 0.8 KB per further MUI-Demo on average (196.4 / 192.3 KB in turn) and 1-23 KB in real programs' memory in the suite (YAM 2.10 +22.9 KB: the holes that created and disposed objects leave in puddles); button click 0.2-0.5 % slower in some instances. Objects come from rootclass again; the notification nodes and lists and the application's queue nodes are sized blocks (`zune_mem_alloc`: AllocMem/FreeMem with register arguments, so no caller's frame grows). Dataspace's hash chains are made with its first record and given back by Clear: an empty Configdata costs a pointer, not 128 bytes |

**In the module (Zapp.mui, 6,932 bytes; 3,824 of code)**: ARexx commands (MUI's built-ins,
the program's table and hook, the help file), Workbench's icon and Tools menu item while
iconified, Exchange's commands and the iconify hotkey, AppMessages (icons dropped on the AppIcon
or an AppWindow), ShowHelp, AboutMUI, OpenConfigWindow and the version string of AROS's version
attributes: what a program reaches only through the user (or ARexx).

**Not moved**: the window positions (every program with window IDs), PushMethod, ReturnID,
UnpushMethod, input handlers, Load/Save, SetConfigItem/SetConfigdata and the reopening, the old
menu methods and UpdateMenus, UsedClasses, Execute/Run (above), the broker's creation (every program has one,
as on MUI 3.8), the settings file's notification, MUI's private application list (LVO -264,
small).

**Tried and not taken** (measured): the object pool (above); 2 KB puddles for it (each further
program a constant 195.9 KB, creation 1 % slower than 4 KB ones); the input loop's checks inline
again (button click unchanged, +200 bytes); the method search in C (frame 28 -> 32: its call
clobbers a0/a1) or inlined (40); the input methods as table entries through wrapper functions
(16 bytes deeper under NewInput).

### Sizes

| | lean (43cfa4f3) | rw-app |
|---|---:|---:|
| Application's code (`classes/application.o`) | 16,120 | 11,484 |
| Zapp.mui (module file; code) | | 6,932 (3,824) |
| Dataspace / Configdata / Notify / support (code) | 1,772 / 6,700 / 3,432 / 1,340 | 2,496 / 6,928 / 3,348 / 1,380 |
| library code (`size`) | 229,884 | 226,268 |
| library file, stripped | 246,492 | 242,664 |
| library alone in memory (`libonly.sh`) | 260,520 | 257,232 |
| MUI-Demo first program (MUI 3.8: 460,296) | 443,040 | 439,760 |
| MUI-Demo each further (MUI 3.8: 210,632-218,888) | 193,512-193,576 | 193,584 |

### Checked (emulators)

The final build (6c2e491f and its docs) unless a step names an earlier one.

- `make check` after every library commit (the white-box checks follow the changes: the sized
  blocks trapped by name, `tests/check_class_lifetime.py`; the module's class kept out of the
  leak counts, `check_application_services.py`, as every module stays until expunge).
- `-fstack-usage` of every library and class-file function against lean: none larger. Smaller:
  application_input 120 -> 72 (the event loop's frame), OM_NEW 88 -> 76, OM_SET 76 -> 48, OM_GET
  20 -> 12, MUIM_Input 28 -> 12, OM_DISPOSE 56 -> 52, the dispatcher 28 -> 24 (under every
  Application method), Dataspace's ReadIFF 48 -> 36 and Remove 28 -> 12, Notify's OM_DISPOSE 40
  -> 32. Frames that grew on the way and were brought back: Notify's OM_SET (the node's free a
  register-argument helper), Configdata's SetKey (the cache's lookup and insertion functions of
  their own), ReadIFF (the records a helper), OM_GET (a register-argument helper), the dispatcher
  (the search in assembly), Dataspace's Clear and OM_DISPOSE (the hash dropped by a helper), the
  old menu methods (a helper with lean's frame).
- stackrun (FS-UAE, lean and the branch side by side, twice each): MUI-Demo **4,976 -> 4,924**,
  Layout 2,224, Virtual 2,168, Pages 2,196, Slidorama 2,260 on both.
- fullcheck (FS-UAE): MUI-Demo with its eight sub-windows and the other 18 demos, the same
  windows at the same places and sizes and the same lost figures as lean (608 / 200 /
  AppWindow 264), no alert; with a LoadSeg trace (`snooplog.sh`): the same 15 class files as
  lean, **no module (Z\*.mui)**.
- Pixels: pagepix (20), radiopix (120 lines; it writes `radiopix.txt` where it runs), scrollpix
  (17), listclip (4,181 rows) identical to lean; demopix (Amiberry, both libraries' shots): 26 of
  27 pixel-identical to lean's, the 27th Layout's random places as always (a build of the round
  before its last commits: 27 of 27), 18 of 27 identical to MUI 3.8 as lean.
- `tests/lean/dsorder.c`: the same output and file on lean, the branch and MUI 3.8.
- **Hotkey and ARexx** (`cxtest.sh` in the round's scratch: MUI-Demo with a global.prefs whose
  iconification hotkey is Ctrl-Alt-Z; the hotkey (commodities -> the broker -> the module ->
  iconify, the AppIcon), the hotkey again (back), ARexx HIDE, SHOW, INFO TITLE, QUIT): the same
  on lean and the final build. It found a4f42159 (INFO crashed the machine).
- rexxfuzz (400 commands into MUI-Demo): the same 419 lines on lean and the final build (every
  command's answer and status, 18 hidden after a HIDE, memory -1,448 at the end on both).
- prefsfuzz (seeds 0-60): all 61 ok on both (lean, the final build, and the builds with the pool); the same windows except seed 51 (lean 310x412, the
  branch 289x392, the undamaged size: above, 8e39fdd1); the branch keeps 8-176 bytes after some
  seeds where lean kept none (the key cache's copies of the damaged files' new key texts, freed
  at expunge; 48 entries at most).
- failsweep (out of memory at the Nth resource call made from library code during MUI-Demo's
  start, every N; build 8ef40aac, whose code on this path is the final one's): 1,839 N's, **no
  reset, no freeze**: 1,000 ok, 791 refused cleanly (no window, ended), 46 without a window
  and 2 with one not ending by themselves (MUI-Demo waits with its window not opened; ended by
  ARexx QUIT or killed). Lean over N 1,150-1,952 (its count is 1,952): 516 ok, 238 refused,
  46 and 3 of those two kinds: the same outcomes. (The build with the object pool: 1,880 N's,
  the same kinds.)
- The suite: Amiberry, lean and the final build (mui5) or the build before its last commit (mui3,
  mcc). mui5: 24 of 24 behave the same. mui3: 87 of 100 the same at the first try, mcc 57 of 58;
  the 14 that differed (programs known to freeze or time out now and then: thebar-demo2,
  simplemail, newscoaster, md2, amster, amimodradio, ali, rsgui, jmri, haracz, albin, ilona,
  pvtree, timetext-demo) were run again on lean and the final build: 13 the same, amster froze
  on lean and ran on the final build. Memory: first run from boot about 3.3 KB lower for every
  program; second run within 8 bytes of lean for most; 22 lower; the 8 that were higher at
  first (makecd, amifritzi, nfsgui, amfinger, nlist-demo, archiver, amigaampprefs,
  nlist102-demo) run again: makecd 0, five +8, amigaampprefs +72, nlist-demo +208, nlist102-demo +272
  (probably the key binding cache keeping copies of new texts: bounded, freed at expunge; not
  traced). YAM, AmIRC and IBrowse behave the same.


## Rewrite: String (2026-11-17, branch `rw-string`)

The sixth class of the "rewrite for m68k" phase (roadmap): String (`classes/string.c`, 15,896
bytes of code) and what a typed key costs. Same rules as the rounds before. All figures are
**emulator figures** (FS-UAE cycle-exact; demopix and the suite on Amiberry).

### Targets and results

ms per key, `opbench` (the same binary on every library), FS-UAE cycle-exact; A600 = a600-31
(68000 7 MHz, OS 3.1) with 4 MB fast RAM and MUI 3.8 copied on, A1200 = a1200-31-mui38 (68EC020
14 MHz, OS 3.1). Medians of 5 (A600) or 9 (A1200) repetitions per instance; ranges over this
session's instances (lean 4 on the A1200 and 5 on the A600, the branch's last three builds 6 and
8, two of each on the final one; MUI 3.8 one and two) and, for MUI 3.8, the Application round's.

| target | MUI 3.8 | lean (before) | rw-string (after) | after / MUI 3.8 | reached |
|---|---:|---:|---:|---:|---|
| A1200 string type | 7.49-7.88 | 7.33-7.38 | 6.66-6.68 | 0.85-0.89 | **yes** (-9 % against lean) |
| A1200 string backspace | 7.45-7.82 | 7.19-7.24 | 6.55-6.61 | 0.84-0.89 | **yes** (-9 %) |
| A600 string type | 30.7-31.45 | 29.13-29.31 | 26.17-26.39 | 0.83-0.86 | **yes** (-10 %) |
| A600 string backspace | 30.4-31.22 | 28.58-28.93 | 25.79-26.16 | 0.83-0.86 | **yes** (-10 %) |
| String code in the library (`classes/string.o`) | | 15,896 (+120 data) | 13,916 | | **-13 %**; the rare parts in Zstring.mui (1,860 code), MUI 4/5's in Zmui45.mui (+984) |
| String instance data | 88 | 308 | 96 | | MUI 3.8's size nearly |
| memory: first program (MUI-Demo cold) | 460,296 | 439,760 | 436,936-436,984 | | **yes** (-2.8 KB) |
| memory: each further | 210,632-218,888 | 193,520-193,584 | 193,376 | | **yes** (-0.1-0.2 KB) |

"Markedly smaller", honestly: the String a MUI 3 program loads is 13 % smaller (2.0 KB); all of
String's code in all three files together is 5 % larger than lean's one file (16,760 against
16,016: the clipboard and menu code in the module and the MUI 4/5 module's own copy of the marked
range code), but a MUI 3 program that does not copy, paste or open the default menu never loads
the module. The other 25 operations: lean's within the spread of the instances (below).

MUI 4/5 programs (`opbench v21` on a1200-32-mui5, OS 3.2.1, OpenMUI in MUI 5's place, three
instances each; the branch's builds c11b7907 and 086eeebb): string type 7.44-7.50 against lean 7.53-7.58, backspace 7.40-7.41 against
7.45-7.46; every other operation within lean's spread. They gain only 1 %: they keep the
Textinput notification and the key release offered to every handler (MUI 4/5 behaviour).

### Where a typed key's time goes

Leave-out builds and `opbench prof` (pcsample, A1200, lean 7.33 ms per key): without the
String's redraw 5.77 ms, without its notification too 5.63. So the String's own drawing was
~1.6 ms, its notification ~0.15 ms, and **~5.6 ms is not the String's**: input.device and
Intuition (two DoIO per key, press and release), the application loop, and the window's key
dispatch (HandleRawkey, KeyToObject, MatchMuiKey, InvokeEventHandler ~1.3 ms together).
`opbench count time`: MUI 3.8 does its editing inside the input.device DoIO (7.5 ms of counted
time against OpenMUI's 3.7): its String is an Intuition gadget, edited in the input task.

Black box (`tests/native/keyoffers.c string`): with a String active MUI 3.8 calls **no**
MUIM_HandleEvent for a typed key, press or release (A=0/0 G=0/0 O=0/0). Lean offered the release
to every other key handler of the window (List, Numeric, Cycle, ...: A=1/1 G=0/1 O=0/1), the
biggest single cost OpenMUI had and MUI 3.8 has not. The branch, for a program that gets MUI
3.8, eats the release of a key the String took (A=1/1 G=0/0 O=0/0): -9 % on the 68020 alone.
Without a String active the order is unchanged (A=1/1 G=1/1 O=1/1 order=AOG/AOG on all three).

### What was rewritten

| commit | what |
|---|---|
| 96f66a5f | **Instance data 308 -> 96 bytes** (MUI 3.8: 88, `MUI_GetClass("String.mui")->cl_InstSize`): what only some Strings need (MUI 4/5's Textinput values and marks, a secret's stars, the placeholder, BetterString's focus objects, the edit menu, MUI 3.8's gadget) in an extension made when first set; the five settings pens (5 x 28-byte MUI_PenSpec_intern) as bytes and a bit each; the states as flags. **The clipboard** (copy, cut, paste, Text's copy), **the default context menu** and **BetterString's Insert** in a new module, Zstring.mui (clipboard.c gone from the library). MUI 4/5's own Textinput attributes in Zmui45.mui, their String names by a table. **Draw**: no MaxDispPos TextFit when nothing is scrolled out, the cursor's place from the pen Text() left (no second TextLength); UpdateDisp, click and drag out of line. **A MUI 3.8 program's key**: no MUIA_Textinput_Contents notification, the release of a key the String took not offered to other objects. `tests/lean/strkeys.c pix` (pixel checksums of 73 editing steps), `keyoffers string` |
| b763dddd | OM_NEW and OM_SET take the shared attributes in one function (184 bytes less) |
| c11b7907 | The shared attribute table tells flags from fields by a mark, not by size: flags below 256 (AdvanceOnCR, LonelyEditHook, NoInput, StayActive) were written into the instance as field offsets (strkeys found it: no application); `check_string_selection` now makes its String with two of them |
| 086eeebb | The default context menu's NewMenu template static (Zstring.mui's method frame 204 -> 84; lean's String_ContextBuild had 200) |
| 75b08553 | **Textinput attributes with no function do not load Zmui45.mui**: Popplaceholder.mcc (a MUI 3 class) gives its String MUIA_Textinput_DefaultPopup at OM_NEW, and every such String made the extension and loaded the MUI 4/5 module (the suite's LoadSeg trace of popph-demo; lean loaded nothing). OM_NEW and OM_SET pass the module only the 18 attributes it takes (a bit each) |

**Tried and not taken**: a 5-argument module call in OM_GET/String_Edit (frames 4-12 bytes larger
than lean's; a 3-argument noinline wrapper packing op and flag gave lean's frames back).

### Sizes

| | lean (3b4eee2c) | rw-string |
|---|---:|---:|
| String's code (`classes/string.o`) | 15,896 (+120 data) | 13,916 |
| Zstring.mui (stripped file; code) | | 3,304 (1,860) |
| Zmui45.mui (stripped file; code) | 14,888 (12,520) | 15,872 (13,504) |
| library code (`size`) | 226,268 | 223,820 |
| library file, stripped | 242,664 | 239,888 |
| library alone in memory (`libonly`) | 257,232 | 254,640 |
| MUI-Demo first program (MUI 3.8: 460,296) | 439,760 | 436,936-436,984 |
| MUI-Demo each further (MUI 3.8: 210,632-218,888) | 193,520-193,584 | 193,376 |

### Checked (emulators)

The final build (75b08553) unless a step names an earlier one.

- `make check` after every library commit.
- `-fstack-usage` of every library and class-file function against lean: none larger. Smaller:
  HandleEvent 144 -> 104, OM_SET 104 -> 76, Setup 52 -> 32, OM_GET 44 -> 32, Cleanup 52 -> 40,
  Draw 104 -> 100, Export 28 -> 24, Buffer_KillMarked 40 -> 36,
  Buffer_AddChar 20 -> 16. The largest new ones: string_pens_setup 92, string_set_integer 72,
  zmod_string_method 84 (was 204 with the menu template on the stack, above lean's
  String_ContextBuild 200: made static).
- stackrun (FS-UAE, side by side): MUI-Demo 4,924, Layout 2,224, Virtual 2,168, Pages 2,196,
  Slidorama 2,260 on both (lean three runs, the final build two; runs where a demo ended early
  and measured less, Pages 440, Virtual 1,620, Layout 468, came on both; lean's Layout once 2,244).
- fullcheck (FS-UAE): the same as lean (`full-rws-final` = `full-rws-base`); LoadSeg trace: the
  same 15 class files, **no module (Z\*.mui)**.
- Pixels: pagepix, radiopix, scrollpix, listclip identical to lean; demopix (Amiberry, both
  libraries' shots): 25 of 27 pixel-identical to lean's, the other two InputHandler's
  timer-cycled text and Layout's random places, as always; every window at the same place and size; `strkeys pix` (73 steps' text, cursor, notifications and pixel checksums) and string45
  (MUI 5's Integer64) identical to lean.
- `keyoffers` and `keyoffers string`: above. A String's default context menu (`ctxstr`, built twice,
  the items' titles and states): the same on lean and the final build.
- The suite (Amiberry), lean and the final build side by side: mui5 24 of 24 the same, mui3 96
  of 100, mcc 56 of 58 at the first try; the ones that differed (texteditor-demo and lumiftp
  froze on the branch, ro, kompensator and wheel-demo on lean: programs known to freeze now and
  then; htmltext-demo's untitled window, "Left open") run again side by side: the same. Memory:
  the first run from boot lower for nearly every program (0.5 MB over 134), the second run lower
  for 45 and the same for 88, animmaker 16 bytes more. A LoadSeg trace of every program (the
  build before the last two commits): **no program loads Zstring.mui** (YAM, AmIRC, IBrowse,
  SimpleMail, HotkeyString's test (a BetterString subclass), UP-Demo among them); Zmui45.mui only by popph-demo, a MUI 3
  program: fixed by 75b08553 (traced again: no module). YAM, AmIRC, IBrowse, SimpleMail, UP-Demo
  (its fields pixel-identical in the suite's screenshots) and HotkeyStringTest behave the same.
  The BetterString archive has no demo program: its users here are YAM, SimpleMail and
  HotkeyString.


## Rewrite: text engine, images and frames (2026-11-17, branch `rw-draw`)

Rounds 7 and 8 of the "rewrite for m68k" phase (roadmap), done together: the text engine
(`textengine.c`, 8,180 bytes of code: parsing MUI's format codes, measuring, drawing) and the
image and frame drawing (`imspec_vector.c` 8,184 + 916 bss, the built-in images; `imspec.c`
4,588 + 900 bss, image specs; `frame.c` 6,796, the frames). Same rules as the rounds before.
All figures are **emulator figures** (FS-UAE cycle-exact; demopix, the pixel tests and the
suite on Amiberry).

### Targets and results

ms per operation, `opbench` (the same binary on every library), FS-UAE cycle-exact; A600 = a600-31
(68000 7 MHz, OS 3.1) with 4 MB fast RAM and MUI 3.8 copied on, A1200 = a1200-31-mui38 (68EC020
14 MHz, OS 3.1). Medians of 5 (A600) or 9 (A1200) repetitions per instance; ranges over three
instances of lean and three of the final build (fff0167b) in this session; MUI 3.8 the
Application round's (two A1200 instances, one A600).

| target | MUI 3.8 | lean (before) | rw-draw (after) | after / MUI 3.8 | reached |
|---|---:|---:|---:|---:|---|
| A1200 full redraw | 140.4-150.7 | 133.6-133.7 | 132.9 | 0.88-0.95 | **yes** (-0.5 %) |
| A1200 text set | 2.50-2.51 | 2.390-2.393 | 2.393-2.402 | 0.95-0.96 | **no**: 0.1-0.4 % slower (placement, below) |
| A1200 window open+close | 520.3-522.7 | 398.7-402.6 | 397.6-398.6 | 0.76 | **yes** |
| A1200 register page | 53.7-53.8 | 42.5-42.6 | 42.5 | 0.79 | **yes** (as lean) |
| A1200 cycle set | 2.44 | 2.02 | 2.01-2.02 | 0.82-0.83 | **yes** (as lean) |
| A1200 radio set | 15.6 | 8.50-8.51 | 8.26-8.27 | 0.53 | **yes** (-2.8 %) |
| A600 full redraw | 472.2 | 442.5-446.0 | 441.9-442.4 | 0.94 | **yes** (-0.4 %) |
| A600 text set | 9.72 | 9.42-9.46 | 9.42-9.45 | 0.97 | **yes** (as lean) |
| A600 window open+close | 1,779.4 | 1,401.9-1,419.0 | 1,384.4-1,396.4 | 0.78 | **yes** (-1 %) |
| A600 register page | 164.1 | 145.3-146.2 | 145.0-145.7 | 0.88-0.89 | **yes** (as lean) |
| A600 cycle set | 9.44 | 7.87-7.96 | 7.86-7.94 | 0.83-0.84 | **yes** (as lean) |
| A600 radio set | 60.7 | 32.9-33.0 | 32.4 | 0.53 | **yes** (-1.5 %) |
| code of the four files | | 27,748 (+1,816 bss) | 20,860 (+388 bss) | | **-25 %**; -17 % counting what moved into modules |
| memory: first program (MUI-Demo cold) | 460,296 | 436,936-436,984 | 428,344-428,368 | | **yes** (-8.6 KB) |
| memory: each further | 210,632-218,888 | 193,376 | 193,312-193,376 | | **yes** |

The other 20 operations: within lean's spread of the instances or below it on both machines,
single instances up to 1.0 % above lean's highest (A1200 button click 16.91 against 16.74, menu
13.37 against 13.30, list sort 94.98 against 94.56, list insert 1000 249.5 against 249.0,
prefs+app 16.07 against 16.03; A600 prefs+app 66.54 against 66.33); the A600's iconify, menu and window
resize are bimodal or vary with the boot on both libraries, as in the rounds before. Faster:
relayout -0.4 % (A1200) and -0.4 % (A600), window open+close and uniconify on the A600 -1 %.

**Text set on the A1200 is 0.1-0.4 % slower than lean** (medians 2,393.4-2,401.9 us against
2,390.3-2,393.1, three instances each). Its path through the engine (zune_text_set_plain, the
plain draw) is lean's instruction for instruction (compared), and the figure moved with code
placement alone: bf117878 2,395-2,398; the same build with lean's textengine.c 2,389.2; with
set_plain moved back to lean's place in the file 2,393.7; with the images back in the library
(everything after them moved) 2,391-2,398 and 2,393-2,402: the 68020's 256-byte instruction
cache. On the 68000 (no cache) text set is lean's or faster (9.42-9.45 against 9.42-9.46). Not
chased further: aligning functions to one build's layout would move with the next change.

### Where the time goes

A full redraw on the 68020 (`opbench prof`, pcsample, lean): ROM 58-61 % (graphics' WaitBlit loop
alone 19 %), the library's text engine about 3 %, the frames about 1 %: this round could not
move it much, and did not need to (MUI 3.8 0.88-0.95 before and after). Radio set: lean's
`mx_draw` and its template blits were 8.3 % of the samples (four template searches and four
mode switches per image); radio set is now 2.8 % faster on the 68020 and 1.5 % on the 68000. Text set: the
engine is a set_plain (one TextLength) and one Text; the rest is Text's own set, the background
under the text and the OS.

### What was rewritten

| commit | what |
|---|---|
| ce0bbe81 | **Frames** (frame.c 6,796 -> 3,528): a frame's draw function takes its own table entry, the frame image and the box (7 arguments; lean passed a "global" box too, 10, which only the custom frames' tiles read); the pens are in the entry, so the bevel and rectangle entries point at the shape functions and the 22 pen-pair wrappers are gone; a shape made of others hands them the opposite state's entry or a pens-only one. A table entry is 16 bytes (24) and the 16 custom types share one: no table ever held a custom frame image, so those frames draw nothing, as on lean. Area's dead custom-frame branches and its DrawBackground's frame lookup gone; the spec string functions without snprintf; the rounded frames' clip region and MUIM_QueryFrameCharacteristics only in the two modules that use them (`frameclip.c`); the round frame module's functions take the state from the entry too. `tests/lean/framepix.c` |
| 4570b462 | **Built-in images** (imspec_vector.c 8,184 + 916 bss -> 3,240 + 388; 6,796 with every image back, fff0167b): one blitter-template engine: an image function computes a shape id (kind and number: an arrow's size and direction, a glyph, a radio letter and state) and jumps to `vt_draw(mri, id, left, top, width, height)` (the image functions' own arguments, so a `bra`), which builds the bits once in chip memory, centres and clips them in the box; rows are whole longs, so arrows wider than 32 pixels have a template too (lean drew them span by span); without a template (32 kept, no chip memory) the same bits are painted run by run. The radio button's fallback rectangles (400 bytes bss) and every per-image fallback gone. The images 1:10 to 1:23 in Zframes.mui (`imspec_rare.c`), taken when such an image is set up: back in the library (1367e539, fff0167b). `tests/lean/imgpix.c` |
| 327c110f | **Text engine** (textengine.c 8,180 -> 6,052): lists built and freed without exec calls (no NewList; destroy frees the nodes without a RemTail each); one parser for the bracketed codes (`\33I`, `\33O`, `\33A`, `\33p`, `\33P`), a table for the letters that set or clear a style or effect bit; the bold/italic extent measured by one helper (written out three times); the shortcut underline by one; the truncation test inline. The drawing of a chunk with MUI 4/5's colours or effects (`\33P[RRGGBB]`, `\33p[]`, `\33B`, `\33V`, `\33t`, `\33s`, `\33g`) in Zmui45.mui (`texteffect45.c`, moved unchanged); a chunk whose only "effect" is `\33h` or a selected state draws on the plain path (lean's effect path gave the same pixels) |
| bf117878 | **Image specs** (imspec.c 4,588 + 900 bss -> 4,484): the 18 shared specs (patterns and the four MUI pens most objects get as their background) were whole 50-byte specs in bss written at every lookup; now constants with only the fields their type reads (232 bytes); one allocation helper; the configured images resolved once in setup (IST_CONFIG specs were never made: gone); a picture that did not load is drawn with the shared background pen, not a 50-byte spec on the stack |
| 1b66bdb3 | zune_text_set_plain back at lean's place in the file (text set on the A1200, above) |
| 1367e539 | **The drive images back in the library** (1:10 to 1:16: Drawer, HardDisk, Disk, Chip, Volume, Network, Assign; Network and Assign still Drawer's code): fullcheck's LoadSeg trace showed MUI-Demo (its Volumelist) and the Virtual demo loading Zframes.mui for them, so every program with a volume list would have loaded the 10 KB module for 2.3 KB of drawing |
| fff0167b | **The tape buttons back in the library too** (1:17 to 1:23): the suite's LoadSeg trace of bf117878 showed AmFTP, AmIRC, AmiTradeCenter, CManager, SimpleMail, WookieChat, YAM 2.5 and the NListtree and Textinput demos loading Zframes.mui for them (NListtree's tree shows them), RO, Voyager and ViewCSV for the drive images. No built-in image is rare: all are in the library again, `imspec_rare.c` is gone, Zframes.mui is lean's but for its own copy of the clip region (imspec_vector.o 6,796) |

**Tried and not taken**: the drive and tape button images (1:10 to 1:23, 3.5 KB) in the round
frame module: Volumelist and NListtree show them, and LoadSeg traces of MUI-Demo, the Virtual demo
and twelve real MUI 3 programs (YAM, SimpleMail, AmIRC, ...) showed them loading the module (above).
The round frames' drawing with the pens passed as arguments from 7-argument
wrappers (each wrapper's frame 4 -> 36-40: a wrapper is a `bra` only while it has at least its
callee's arguments; the shape functions now take the entry); the frame shapes calling each other
with the callee's address in a register (GCC's function CSE: one more saved register, 4-8 bytes
of frame; `optimize("no-function-cse")` on the callers, also on Area_Draw_handle_background).

### Sizes

| | lean (4fbc6aed) | rw-draw (fff0167b) |
|---|---:|---:|
| textengine.o | 8,180 | 6,052 |
| imspec.o | 4,588 (+900 bss) | 4,484 |
| imspec_vector.o | 8,184 (+916 bss) | 6,796 (+388 bss) |
| frame.o | 6,796 | 3,528 |
| classes/area.o | 15,556 | 15,296 |
| library code (`size`) | 223,820 | 216,648 |
| library bss | 3,364 | 1,936 |
| library file, stripped | 239,888 | 232,224 |
| library alone in memory (`libonly`) | 254,664 | 246,048 |
| Zframes.mui (file; code) | 9,208 (7,068) | 9,320 (7,188): + its clip region copy, - the round frames' wrappers |
| Zmui45.mui (file; code) | 17,840 (14,900) | 20,028 (16,996): + the text effects, + its clip region copy |
| MUI-Demo first program (MUI 3.8: 460,296) | 436,936-436,984 | 428,344-428,368 |
| MUI-Demo each further (MUI 3.8: 210,632-218,888) | 193,376 | 193,312-193,376 |

### Checked (emulators)

The final build (fff0167b) unless a step names an earlier one; 1b66bdb3, 1367e539 and fff0167b
only moved a function and the images, so the suite of bf117878 stands for them where named.

- `make check` after every commit (each commit exported and built on its own).
- `-fstack-usage` of every function of the changed files (the library's, Zframes', Zmui45's)
  against lean: none larger under the same name; Area_Draw_handle_background 144 as lean (148
  until no-function-cse), get_bounds 184, zune_imspec_draw 108. Smaller: Area_Draw_handle_frame
  176 -> 164, area_draw_background 88 -> 72, zune_text_draw 152 -> 100, imspec_draw 160 -> 108,
  zune_imspec_setup 68 -> 36, mx_draw 116 -> 36, glyph_draw 108 -> (vt_draw 84), Gfx_DrawFrame 88
  -> 76, Slider's Draw 76 -> 64, Framedisplay's Draw 128 -> 116, zune_list_create_drag_image 208
  -> 196, zune_area_drag 192 -> 180. Replaced functions, deepest chain against lean's: a bevel
  frame 100 (lean 108: wrapper 4 + button_draw 84 + line 20), a thick border 160 (164), a thin
  border 116 (128), an arrow 84 (lean 88 + 44), a radio image 120 (160).
- stackrun (FS-UAE, side by side): MUI-Demo 4,924, Layout 2,224, Virtual 2,168, Pages 2,196,
  Slidorama 2,260 on both.
- fullcheck (FS-UAE): the same as lean (19 demos and MUI-Demo's 8 windows, windows and memory
  lost); LoadSeg trace: the same 15 class files, **no module (Z\*.mui)** (bf117878 loaded
  Zframes.mui in MUI-Demo and Virtual for the drive images: 1367e539).
- Pixels, lean against the final build: demopix (Amiberry): 25 of 27 shots pixel-identical, the
  other two InputHandler's timer-cycled text and Layout's random places, as always (an
  earlier build of the branch had all 27 identical); `framepix thick` and `framepix thin` (every frame type
  0 to b and a custom one, raised and recessed, at seven sizes over two backgrounds, toggled
  and titled ones, and each type redrawn into 35 boxes of 1x1 to 8x6 pixels, where the size
  checks decide: 1,293 checksums each) identical; `imgpix` (every image 1:0 to 1:23, normal
  and selected, at three sizes, over a pattern, and the arrows at 72x40 and 40x72) identical,
  and on MUI 3.8 (black box) all 172 checksums the same as OpenMUI's;
  radiopix (and `set`), pagepix, scrollpix, listclip, `strkeys pix` identical.
- The suite (Amiberry), lean and the final build side by side (the final build's own MCCs
  installed: a first run with a snapshot lacking `Libs/MUI` made six MUI 5 demos exit at once,
  the suite's other MCC set, not the library): mui3 89 of 100 the same at the first try, mui5
  and mcc 79 of 82. The differing ones run again side by side: the same (MUI 5's Animals and
  Title froze in lean's first run; Calendar Demo2's window shows the date, 235 or 251 wide on
  two days, 251 on both side by side; AmiNetChess prints "amarquee.library V50+ could not be
  opened" and keeps running without a window on both, the suite saw it "exited" once and "no
  window" once; apdf, JMRI, Albin, AnimMaker, MonkeyClock, VoodooX and Ilona froze, reset or
  lost memory in lean's run only; SimpleMail freezes or resets at quit on both, 3doc exits on
  both) except **NewsCoaster 1.61, which resets at quit on the final build** (twice; lean twice
  not): its own stray write 32 KB above its stack (Area round, "Left open") lands in
  muimaster.library's code, now at another place. LoadSeg traces of every program: no MUI 3
  program loads a module lean does not (bf117878 had YAM, SimpleMail, AmIRC and nine others
  loading Zframes.mui for the drive and tape images: fff0167b); one MUI 5 demo (ElidedText)
  loads Zmui45.mui now, for MUI 5's text effects.


## Compatibility round 5: MUI 3.8's spare-pixel rule, the layout hook's message, Tab order, MUI 5's window look, custom frames, the crossed RectFill (2026-11-18, branch `compat5`)

Branch `compat5` (from `lean` at a1449484). The six differences from real MUI that the rounds before left
open, each measured black-box against MUI 3.8 (a1200-31-mui38) and, for MUI 5 programs, real MUI 5
(a1200-32-mui5), Amiberry headless; speed and stack in FS-UAE cycle-exact. All figures are emulator figures.

**1. The group spare-pixel rule (done as a fit; not all of MUI 3.8's).** `tests/lean/probe/gdist.c` lays
out groups of 2-6 children with given (or random) minimum, maximum and weight, rows, columns, spacing and
ColGroups, and prints the sizes; `gdist.py` holds the rule and checks a file of results. MUI 3.8 measured
on 1,346 chosen cases (`gdist-cases.txt`, `gdist-cases-mui38.txt`) and 1,399 random ones (seeds 7, 11-13,
`gdist-random-mui38.txt`), besides hdist.c's 1,288 rows. About 40,000 algorithm variants were scored
against them; the best, now in Group (`LayDistribute`, for rows, columns and a grid's rows and columns):

1. every child gets `floor(length * weight / all weights)` on its own;
2. until nothing moves: all clamped to their limits, and each child that can still move towards the
   remainder gets `trunc(remainder * weight / all weights)`;
3. the rest a pixel at a time round the children that can move, **weight 0 too**: an extra pixel from the
   last child back, a missing one from the first.

| measured layouts as MUI 3.8 | lean | compat5 |
|---|---:|---:|
| chosen cases (1,346) | 1,030 | 1,220 |
| random cases (1,399) | 856 | 1,133 |
| hdist/vdist rows (1,288) | 1,052 | 1,140 |

The C code gives the rule's sizes for every case (all 1,346 and 800 random ones run on the final build).
What MUI 3.8 does that the rule does not: a **first** child clamped at its **maximum** gives up a pixel
when the others' share is odd (40 -> 39 beside 153/153), and after clamps an extra pixel sometimes goes to
the first child (a min-100 first child: 101/42/42). AROS's two-pass code for grids (which could leave a
row outside its limits) is gone; groups without weight and SameWidth/SameHeight keep it.

Windows (first window of each program, the suite's mui3 group, against MUI 3.8's screenshot): 23 of 100
changed from lean; nearer MUI 3.8 in 13 (LayView 5,932 -> 760 differing pixels, NList-Demo 3,806 -> 316,
AmigaAMP-Prefs 462 -> 80, JMRI, U64Ctl, WookieChat, YAM 2.9, AmFTP, AnimMaker, CManager, ViewCSV,
MonkeyClock; AmiDrop's window 556x227 as MUI 3.8, lean 452x83 first), farther in 6 (**YAM 2.5's message
list 1 pixel shorter, 3,442 -> 18,708**, NFS-GUI 3,004 -> 3,944, IBrowse 2.5 880 -> 1,400, MultiRen,
RO, TheBar demo 9 by 46-224); window sizes as MUI 3.8 74 of 83 (lean 73). Pixel-identical first windows
31 of 81 on both. demopix: 18 of 27 shots identical to MUI 3.8 as lean; three changed: Balancing 1,085 ->
990 and Slidorama 6,921 -> 6,521 differing pixels from MUI 3.8 (nearer), **Subtask 450 -> 692** (its
Start button row a pixel off the other way). NFS-GUI's list and TinyMeterPrefs' default height stay as
lean.

**2. The HTMLtext demo (fixed: 142x83, MUI 3.8 143x83).** `tests/lean/probe/layoutmsg.c` dumps the
MUI_LayoutMsg a layout hook gets: at MUILM_MINMAX MUI 3.8 hands lm_MinMax **already filled: 20x20 minimum
and default, MUI_MAXMAX maximum**, whatever the children (plain group, framed group, Virtgroup); lm_Layout
is stack garbage there on both. The HTMLtext MCC fills only part of it, so its window followed OpenMUI's
uninitialised stack (85-87x71, 87x256). Group's layout hook call fills it as MUI 3.8 does.

**3. MUI 5's look for MUI 4/5 programs (done for the two measured).** `tests/lean/probe/m5look.c` on real
MUI 5: a window's inner spacing is **8 on every side** (100x50 contents: 124x79; MUI 3.8 and OpenMUI
116x69). A MUI 4/5 program now gets 8 where the settings keep MUI 3.8's default 4/4/3/3 (the suite's MUI
5 demos 8 wider and 10 higher; a MUI 3 program's window as before). MUI 5's scrollable wrap of a window
larger than the screen has its scrollbars **in the window's right and bottom border** (its Pointers demo):
OpenMUI's wrap now uses the border (unless the program uses the border's scrollers itself), the images the
border scrollers need made by the title gadget module. Pointers: 640x244 at 0,6 (MUI 5 640x256 at 0,0).
A plain probe window too large for the screen opened clipped and without scrollbars on MUI 5: what makes
MUI 5 wrap is not all known.

**4. Custom frames from the settings (drawn).** The settings' custom frames (FST_CUSTOM1-16, a
frame.config with up/default and down/default pictures) are an OpenMUI/Zune setting; MUI 3.8 has none,
so there is nothing of MUI 3.8's to match. They loaded and drew nothing (on lean too). The picture module
now allocates each with its two frame table entries (up, down) that tile the picture and carry the
frame.config's inner spacing; frame.c hands those out. `tests/lean/probe/cframe.c` with
`cframe-theme`: 70x40 boxes with 5 pixels of spacing, both pictures drawn (OS 3.1 and 3.2.1).

**5. Tab order (fixed, as MUI 3.8).** `tests/lean/cyclechain.c` (extended: the CycleChain attributes
after SetCycleChain, a hidden or disabled object set active, the active object hidden by a page switch):
MUI 3.8 skips a hidden page's objects and disabled ones, wraps at the ends, goes to the **first** object
from none for Next and Prev, leaves none active for a hidden or disabled object set active, and its
`MUIM_Window_SetCycleChain` only sets MUIA_CycleChain on the listed objects and clears it on the window's
others: the order stays the **tree order**, not the list's (MUI-Demo calls it). Real MUI 5 (the test
built with `___stkinit`: MUI 5 stops a program with a 16 KB stack at a requester) does all of that but
goes to the **last** object for Prev from none; MUI 4/5 programs get that. `cyclechain 19` is now MUI
3.8's output and `cyclechain 20` MUI 5's, line for line, except the gadget IDs and a Listview's own
MUIA_CycleChain reading.

**6. A weight-0 Rectangle beside a Space (fixed).** framepix's first form froze the machine at the
window's opening on lean too, not in the layout: a 0-pixel-wide group drew its parent's pattern
background with RectFill's corners crossed, which OS 3.1 turns into writes outside the rastport. The
pattern and colour paths of the image spec drawing now skip an empty box; the old framepix (and
`tests/lean/probe/w0frames.c`) run on OpenMUI and on MUI 3.8 (which does not parse frame strings in
MUIA_Frame: its boxes there are 6x6 larger, not comparable).

| commit | change |
|---|---|
| 49fd4ac4 Window | Tab order as MUI 3.8; SetCycleChain as MUI 3.8; probe.sh PROBE_CFLAGS/ARGS/PUT |
| fa8fbb88 Backgrounds | nothing drawn into an empty box |
| 5fe8e07e Group | MUI 3.8's spare-pixel rule for rows, columns and grids; gdist.c/.py and MUI 3.8's results |
| 5ea18ac5 Group | the layout hook's MINMAX message prefilled as MUI 3.8 |
| 1ba689e9 Window | MUI 5's window spacing and border scrollbars for MUI 4/5 programs |
| de986b3c Frames | custom frames drawn |
| 908d4120, 5f13b3c0, 680f2736, d6679a3d, e67914a8, b4d56b9e, 419bc5c2 | frames, speed, size and stack back to lean's (below) |
| c51e0109 Window | Prev from none to the last object for MUI 4/5 programs (MUI 5) |

### Checked (emulators)

The final build 419bc5c2 for stackrun, memory and opbench's A1200 run; b4d56b9e for fullcheck, demopix
and the suite's final mui3 run (the two commits after it change MUI 4/5 programs only: Prev from none,
the wrap's images); the pixel tests on 5f13b3c0 and 680f2736 (the later commits change no drawing).


- `make check` after every commit.
- `-fstack-usage` of every function of the changed files against lean: none larger (group_sizes_1d 72 ->
  56, zune_imspec_draw 108 -> 96, SetCycleChain 60 -> 48); the new ones 8-68 bytes. stackrun (FS-UAE):
  MUI-Demo 4,924, Layout 2,224, Virtual 2,168, Pages 2,196, Slidorama 2,260, as lean (a helper between
  SetupRenderInfo and the image class had made Virtual 48 deeper: d6679a3d).
- opbench, all 27, two instances each (A1200 = a1200-31-mui38 68020; A600 = a600-31 + 4 MB fast):
  every operation within lean's spread; relayout 172.4-172.7 against 172.2-172.3 ms (the first version
  of the rule was 4-6 % slower on relayout and register page: a call per child, a division per child and
  pass; LayNext/LayPrev inline and one DIVU.W fixed it), register page 42.6 against 42.4-42.5; the list
  operations differ by up to 1 % between instances on both (no list code changed). A600 relayout 606.3-608.0
  against 606.6-608.3.
- Memory (m.sh, FS-UAE): first program 428,152 bytes (lean 428,368), each further 193,120 (lean
  193,312-193,376); MUI-Demo's first window 1.96-1.98 s (lean 1.96-1.98; SetCycleChain's tree walk asking
  every object for its children had made it 2.00-2.02). Library 254,124 bytes (lean 254,148); the title
  gadget module (MUI 5's wrap only) 7,780 -> 7,904, the picture module +264.
- fullcheck (FS-UAE, b4d56b9e): the same as lean (19 demos and MUI-Demo's 8 windows: windows and memory
  lost).
- Pixels, lean against the final build: framepix thick and thin, imgpix, radiopix and `set`, pagepix,
  scrollpix, listclip, `strkeys pix` identical; demopix (Amiberry): Balancing, Slidorama and Subtask changed as
  item 1 says, the other 24 identical (Layout's random places aside); 18 of 27 identical to MUI 3.8, as
  lean.
- The suite (Amiberry), side by side with lean (mui3 with the rule's first build 5ea18ac5, mcc and mui5
  with de986b3c; the final build's mui3 run below): mui3 98 of 100 the same (Ali reset on lean, froze on
  the branch, ok on MUI 3.8; AmiDrop's first window 556x227 as MUI 3.8, lean showed a 452x83 one first);
  mcc 56 of 58 (GIFAnim's demo 424 -> 408 wide; the HTMLtext demo 87x256 -> 142x83, item 2); mui5: every
  MUI 5 demo 8 wider and 10 higher (item 3), nearer real MUI 5's window in 13 of 15 (MUI 5's own buttons
  are taller still: Aboutbox 200x39 -> 208x49, MUI 5 208x53; Class4 288x65 -> 296x75, MUI 5 296x85);
  DizzyTorrent 386 -> 394 wide (MUI 5 372); LumiZip froze and the TabGroup demo opened no window once
  each (both ok run again on the final build, LumiZip's known quit crash aside). The final build's mui3 run (b4d56b9e): 98 of 100 as lean in status and
  window sizes (Ali exited, AmiDrop as above); first windows against MUI 3.8's screenshot nearer in 11,
  farther in 6 as item 1 lists (MonkeyClock's and XSysInfo's live displays aside), pixel-identical 31 of
  81 as lean.
- LoadSeg: no MUI 3 program loads a module lean does not load (SetCycleChain was moved into the title
  gadget module first and made MUI-Demo load it: e67914a8 put it back).


## Speed round against Zune68 Beta 5 (2026-11-23)

After the measurement of 2026-11-23 (`measurements.md`) OpenMUI 1.0 was faster than Zune68 Beta 5 in all
but these: an empty application's start (A1200 16.0 against 14.6 ms, A600 66.2 against 60.7, OS 3.2.1
with MUI 5 identity 0.87), menu open+close on the A600 (46.3 against 40.0), text shorten set (OS 3.2.1,
0.95) and text set (level). Goal of this round: faster than Zune68 in every measured operation and no
more memory. Emulator figures (FS-UAE cycle-exact; demopix and the suite on Amiberry).

### Targets and results

ms per operation, `opbench` (the binary of 2026-11-19), medians of 9, two instances each, all libraries
in one session (`measurements.md`, "Measurement of 2026-11-23 (2)").

| target | MUI 3.8 / MUI 5 | Zune68 Beta 5 | OpenMUI 1.0 | after | reached |
|---|---:|---:|---:|---:|---|
| A1200 prefs+app (empty) | 90.9-91.5 | 14.4-14.6 | 15.9-16.2 | 9.7-9.9 | **yes** (Zune68 1.48 of it) |
| A600 prefs+app (empty) | 352-359 | 61-63 | 66.0-66.3 | 37.3-38.1 | **yes** (1.64) |
| OS 3.2.1 prefs+app (empty) | 300-301 | 14.9-15.3 | 18.2-18.7 | 11.0-11.3 | **yes** (1.36) |
| A600 menu open+close | 45.4-48.1 | 40.1 | 46.1-46.4 | 45.5-46.5 | no: see below; the menus themselves 46.6 against Zune68's 120.0 |
| OS 3.2.1 text shorten set | 4.68-4.69 | 3.21-3.22 | 3.43-3.45 | 3.12 | **yes** (1.03) |
| A1200 text set | 2.50 | 2.39-2.40 | 2.39 | 2.37 | yes, by 1 % (A600 1 %, OS 3.2.1 2 %) |
| memory: first program | 460,296 | 672,304 | 427,984 | 427,984 | **yes** (the same) |
| memory: each further | 210,632-218,888 | 267,872-267,936 | 193,056-193,120 | 191,856-191,920 | **yes** (-1,200) |

Within 10 % of Zune68 before and after (A1200): button click 1.08 -> 1.09, iconify 1.08 -> 1.09, list
scroll page 1.10 -> 1.09 (not worked on; the same within the instances' spread).

### Where the time went

- **The empty application** (`opbench prof`, pcsample on the 68020): half of its 16 ms was Configdata's
  OM_NEW building the settings from an empty dataspace: about 200 lookups (cfg_find, Dataspace_Find,
  ds_find), 15 frame specs parsed and 24 key bindings (the key cache already spared their ParseIX). The
  OS calls (`opbench count`) were Zune68's to within one or two (9 AllocMem, 4 AllocVec, 2 DoIO); a
  quarter of the samples was the task preempted while ram-handler answered the two Locks of
  `ENV:OpenMUI` and `ENV:Zune` (Zune68 opens the same files). **Cut**: the first application that reads
  no settings file keeps its finished ZunePrefsNew for the library (`cfg_shared`, freed at expunge), the
  next ones point to it; MUIM_Configdata_SetString (the only writer, MUIM_Application_SetConfigItem)
  gives an application its own copy first and points the GlobalInfo at it. The prefs moved from the
  instance data into an allocation of their own (the same 1,208 bytes for the first program, none for
  the others). The default tables went to 16-bit fields (`spec_cfg` 12 -> 8 bytes, `def_ulval` 12 -> 8),
  which paid for the new code: the library 232,084 bytes stripped (1.0 232,036), 56 bytes less in memory.
- **Text set**: 41 % of the profile was the test program's own `sprintf` (locale.library's RawDoFmt,
  through CallHookPkt per character: the 9 CallHookPkt per set are those), the same on every library;
  OS calls equal to Zune68's. **Cut**: Text's update drew its background through MUIM_DrawBackground's
  dispatch (Text -> Area); zune_draw_background calls Area's own when no class could intercept it.
- **Text shorten set**: the OS calls equal to Zune68's, time inside them equal except AllocVec/FreeVec
  (the memory list differs). **Cut**: text_shortened (Zmui45.mui) copied the RastPort and allocated the
  elided chunks at every drawing; a one-chunk text in the object's own font and style (not centre
  elision) measures with the object's RastPort (TextFit and TextLength only read it; SetSoftStyle with
  the same style changes nothing) and keeps its two chunks in the copy's room on the stack (frame 228 ->
  224).
- **Menu open+close on the A600**: the program's task makes the same calls on both (GetMsg, DoIO);
  the time is Intuition's. Zune68 asks for IDCMP_MENUVERIFY in every window; Intuition then waits for
  the program's answer and takes it at its next input tick, and with the button already up shows no
  menu; the operation ends before that tick: one tick on the A1200 (20.0 ms), two on the A600 (40.0).
  An OpenMUI build that asked for MENUVERIFY in MUI 3 programs too measured exactly that (19.9 and 39.8
  ms). Not kept: MUI 3.8 does not ask for it, and the menu is not faster. Measured until the menus have
  been shown and closed (`menu shown+close`, `menu select`, new in opbench), Zune68 takes 120 ms (six
  ticks) on both machines against OpenMUI's 13.2 (A1200) and 46.6 (A600).

### Tried and not kept

- MENUVERIFY for every program (above).
- Detecting "nothing but defaults" by watching every lookup in cfg_find: cfg_find's frame 20 -> 24; a
  flag set by the settings load instead.
- `def_ulval`'s id as a word: MUIM_GetConfigItem's frame 24 -> 28 (a zero extension per compare); the
  id stays a long.

### Checked (emulators)

The final build (4911e404; the commits after it change opbench and documents only) against release 1.0
(`lean`, ec53ca8d), side by side in the same session.

- `make check` after every commit.
- `-fstack-usage` of every function of the changed files (configdata.c, configset.c, text.c and
  Zmui45's textmark45.c) against lean: none larger under the same name; smaller: Configdata's OM_NEW 48
  -> 44, OM_DISPOSE 32 -> 16, Configdata_SetString 52 -> 48, Text's Draw 68 -> 64, text_shortened 228 ->
  224. New: cfg_load 40, cfg_build 40, cfg_free 20, cfg_own 12, Configdata_StoreField 8 (inlined in two
  places before). The path through a settings file is one call deeper (OM_NEW 44 + cfg_load 40 +
  cfg_read 260 against 48 + 260). stackrun (FS-UAE): MUI-Demo 4,924, Layout 2,224, Virtual 2,168, Pages
  2,196, Slidorama 2,260 (lean in the same session: the same, Pages 2,212).
- opbench, all 27, two instances each, A1200 and A600, against MUI 3.8 (`measurements.md`, section (2))
  and, during the round, against lean (two instances): no operation slower than lean beyond the
  instances' spread; creation 0.90-0.98 of lean's (the shared defaults), the A600's list insert 1 at
  1.02 of MUI 3.8 as lean (32.9-33.0 against lean's 32.7-33.3).
- Memory (`measure.sh`, FS-UAE): first program 427,984 bytes (lean 427,984), each further 191,856-191,920
  (lean 193,056-193,120), the library alone 245,864 (245,920); with MUI 5 identity on OS 3.2.1 434,672,
  200,504-200,544, 249,792 (lean 434,672, 201,704-201,744, 249,800).
- fullcheck's demos (FS-UAE): MUI-Demo with its 8 sub-windows and the other 18 demos, windows and memory
  lost: the same as lean, line for line.
- Pixels, lean against the final build (FS-UAE): `framepix thick` and `framepix thin` (1,350 lines each;
  framepix writes `ENV:OpenMUI/FPix.1.prefs`, so the path with a settings file ran too), `imgpix`,
  `radiopix` and `radiopix set`, `pagepix`, `scrollpix`, `listclip`, `strkeys pix` identical; demopix
  (Amiberry): 26 of 27 shots identical, InputHandler's timer-cycled text the other, as always.
- The suite (Amiberry), lean and the final build side by side: mui3 99 of 100 the same, mcc and mui5 81
  of 82. Calendar Demo2 froze once on the final build; run again on both: the same window, ok on both
  (the flaky demo of earlier rounds). AmiDrop: lean opens a 452x83 "AmiDrop" window first and its main
  window 556x216, the final build only the main window at 556x227, as MUI 3.8 (as an earlier round noted); twice
  on each build. Not traced.

## Round `opt1`: settings shared between programs, smaller objects, List's inserts, the mouse's moves, the spare-pixel rule (2026-11-23)

Branch `opt1`, from `lean` after the speed round against Zune68 (above). Goal: more speed, less memory
and more compatibility than release 1.0 against MUI 3.8, MUI 5 and Zune68 Beta 5, compatibility first.
Emulator figures (FS-UAE cycle-exact; demopix and the suite on Amiberry); MUI only as a black box.

### Targets and results

ms per operation, `opbench`, medians of 9, two instances each, every library in one session
(`measurements.md`, "Measurement of 2026-11-23 (3)").

| target | MUI 3.8 | Zune68 Beta 5 | before | after | reached |
|---|---:|---:|---:|---:|---|
| A1200 application start, a full `global.prefs` | | | 59.3 | 25.2 | **yes** (-58 %); the file's load is gone, five DOS packets are left |
| A600 the same | | | 238.9 | 92.1 | **yes** (-61 %) |
| A600 list insert 1 | 32.4-32.5 | 126-127 | 32.7-33.3 (1.02) | 28.8-29.2 (0.89) | **yes** |
| A1200 list insert 1 | 10.3 | 34.4-34.8 | 8.1-8.2 | 7.3-7.4 (0.71) | yes |
| A1200 menu select | 45.4-46.6 | 120-121 | 47.1-47.9 (1.03) | 46.0-46.2 (1.00) | **yes** (level) |
| A600 menu select | 155.6-155.7 | 243-254 | 158.4-159.1 (1.02) | 154.8-156.8 (1.00) | **yes** (level) |
| A1200 button click (Zune68 1.09 of OpenMUI) | 22.5-22.9 | 18.0 | 16.5 | 16.1 (Zune68 1.12) | a little |
| A1200 iconify (Zune68 1.09) | 83.9-84.3 | 84.8-85.8 | 77.4-77.5 | 75.9-76.6 (Zune68 1.12) | a little |
| A1200 list scroll page (Zune68 1.09) | 44.4 | 43.0-43.1 | 39.0-39.2 | 39.4-39.6 (Zune68 1.09) | no |
| memory: first program (MUI-Demo cold) | 460,296 | 672,304 | 427,984 | 427,288 | **yes** (-696 with 2.6 KB more code) |
| memory: each further | 210,632-218,888 | 267,936 | 191,856-191,920 | 188,544-188,608 | **yes** (-3,312) |
| memory with MUI 5 identity, OS 3.2.1: first / each further | 1,293,680 / 427,168-435,480 (MUI 5) | 667,728 / 272,448-272,552 | 434,672 / 200,440-200,544 | 433,928-433,952 / 197,144-197,184 | **yes** |
| the spare-pixel rule: MUI 3.8's measured layouts reproduced | | | 3,117 of 3,543 | 3,213 of 3,543 | partly (below) |

OpenMUI is now at or below MUI 3.8's time in all 26 operations on the A1200 and the A600 (menu
open+close 0.99 on both), below MUI 5's in all 27 on OS 3.2.1, and Zune68 Beta 5 takes 1.01 to 4.73
times OpenMUI's time everywhere but the A600's menu open+close (0.87: it stops before Zune68's menu is
shown) and OS 3.2.1's (level).

### What was done

| commit | what |
|---|---|
| f4805b11 | **`ENV:OpenMUI/global.prefs` read and parsed once for every application.** The library keeps the file's records (a Dataspace object) and the settings built from them (`cfg_global`), with the file's date, size and key; an application asks for those three (Lock, Examine, UnLock) and, if they are the same, takes the shared ones: no Open, no IFF parse, no 160 records, no 200 lookups. Its own file (`<base>.prefs`) is read into its own dataspace, which is looked at first (`cfg_get`); with nothing but window positions in it the parsed settings are shared too, else it builds its own over the shared records. Never written: the Dataspace methods that change, clear or write an application's records (Add, Remove, Clear, ReadIFF, WriteIFF) first give it copies of the shared records (`cfg_records`), and MUIM_Configdata_SetString copies the settings as it did for the shared defaults (`cfg_own`). A changed, deleted or new file is noticed by the next application made (an application keeps the settings it was made with, as before); the library's copy goes at expunge. Without a settings file nothing changes: the drawer is looked at first as before, and the shared copy is asked for only when the library has one. The first reader takes the stamp from the open file (its ReadIFF goes through the application's Configdata), so it pays one packet more than before. Not shared: a Configdata without an application (the settings program's), the earlier edition's `ENV:Zune` and a file only in ENVARC. `tests/native/cfgshare.c` (14 checks: two applications on one file, a changed file, SetConfigItem on one of them, an own file with window positions only and with a setting, a deleted file) |
| 73d0fa78 | **List's own notification attributes are not passed on to the group's children.** `MUIA_List_InsertPosition` (every insert), `MUIA_List_Visible`, `MUIA_Listview_ClickColumn`, `MUIA_List_TitleClick` and `MUIA_Listview_SelectChange` were set through Group's OM_SET, which hands every attribute to the entry area, the scrollbars and their arrows (three dispatchers each; `MUIA_List_Entries` and the like were kept from that already). pcsample on the A600: a quarter of an insert's time was Area's, Notify's and Group's OM_SET and ZuneNextTagItem. The OS calls of an insert were fewer than MUI 3.8's already (no ClipBlit, no RefreshGList) |
| 5d46d5f8 | **Smaller objects** (below) |
| 40cf7110, af486ccf | **The mouse's moves are reported to a window only while an event handler asks for them or a drag lasts.** Every window asked for IDCMP_MOUSEMOVE with WFLG_REPORTMOUSE all the time: the program was woken for every move of the mouse over its window and walked the object tree for a context menu each time. MUI 3.8 and MUI 5 do not ask for the class at idle (`tests/native/idcmpprobe.c`: not with a context menu, bubble help, a draggable object, a menu strip or MUIA_Window_NeedsMouseObject; MUI 3.8 adds it once a bubble has been shown). What the window did on a move (the help bubble removed and its delay started again, WFLG_RMBTRAP over an object with a context menu, MUI 4/5's pointer shapes) it now does at the first tick after one. The first version took the class out of the IDCMP mask; a press and a release then each cost a ModifyIDCMP (button click +3 %), so the mask stays as it was and WFLG_REPORTMOUSE (what Intuition's ReportMouse() sets) is switched |
| eed8b621 | **The moves are reported while the pointer is over an object with a context menu**, so that the trap goes with the move that leaves the object and not a tick later. The suite found it: Haracz did not quit by its menu in 5 of 7 runs (the build before: 0 of 7). The suite picks the menu a few milliseconds after moving the pointer off a String, which has a menu of its own in OpenMUI (also in a MUI 3 program), and found the right button still trapped. With the change 6 of 6 runs quit. Reaching such an object is still seen at the next tick |
| 9fa29e69 | **A pressed button's handler events changed in place** (`zune_window_handler_events`): a press and a release each removed and added the object's event handler (two dispatches, a list search, two walks of every handler for the IDCMP mask); the list is in the order of priority and address, so the place is the same. **No GetMsg on an empty port** in the input method (a look at the port's list first): 3.6 GetMsg per menu select against 15.6 (MUI 3.8: 7.8) |
| 1271a546 | **The spare-pixel rule** (below) |

### Smaller objects

`memtally` on MUI-Demo's second copy: 382 objects are 72,008 of the program's 119,050 bytes (72 Texts,
72 Images, 58 Groups, 45 Rectangles, 20 Props, 13 Scrollbars, 9 Windows), 262 notification blocks 7,936.
`tests/native/instsizes.c` prints every class's instance size from the installed library
(`MUI_GetClass(name)->cl_InstSize`): MUI 3.8's Text has 16 bytes of its own, Image 16, Rectangle 6,
Prop 56, Gauge 26, Group 42 (OpenMUI 36), Window 590 (480), List 390 (324), Area 108 (108). An object
is its classes' data plus a 12-byte header in a block of exec's 8-byte steps, so only a size that
crosses a step counts:

| class | own data before | after | MUI 3.8 | block | how |
|---|---:|---:|---:|---|---|
| Text | 38 | 34 | 16 | 192 -> 184 | MUI 5's Textdata object in the block that marking has (made with the first of the two: a MUI 3 program has neither) |
| Image | 28 | 20 | 16 | 176 -> 168 | the state and the arrow's number as bytes; the prop image (custom scrollbar arrows) looked up when drawn |
| Rectangle | 12 | 4 | 6 | 160 -> 152 | the bar title and its parsed text one block made with a title; the type in the pointer's two low bits |
| Prop | 124 | 116 | 56 | 272 -> 264 | three ints as bytes |
| Gauge | 284 | 32 | 26 | 432 -> 184 | the info text's 256-byte buffer made with the first info text |
| a notification list's head | 18 | 16 | | 24 -> 16 | the "disposed while notifying" mark is the cleared head pointer |

Window's data stays 480 bytes (the last pointer place for the tick's test needs four; two BOOLs became
flag bits). Left: Prop's custom-scrollbar fields (a hook and seven pointers, 48 bytes of every Prop),
Group (36: eight bytes to the next step), the menu classes (40 against MUI 3.8's 6-14: MUI 4/5's images),
Numeric (98 against 60), Cycle (98 against 20), Balance (96 against 8), Register (60 against 4).

### The spare-pixel rule

Compatibility round 5's rule left "a first child clamped at its maximum gives up a pixel" open
(19/58/58 of 135 with a first child's maximum of 20, where the rule gave 20/57/58). Read from
`gdist-cases-mui38.txt` as series over the group's width: with a first child of maximum 20 and three
free ones, MUI 3.8 gives 20/32/32/32 at 116, 19/31/32/32 at 114 and 19/32/32/32 at 115: whenever fewer
pixels are left after the weighted passes than children can still grow, **every one of them gets a
pixel, and the pixels given too much are taken back from the first child on**. That step is now in
`LayDistribute` before the one-pixel passes (which only take back then). Against MUI 3.8's measured
layouts (`gdist.py`): chosen cases 1,220 -> 1,278 of 1,346, random 1,133 -> 1,152 of 1,399, hdist
374 -> 384 and 376 -> 385 of 392, the 14 default-size lines as before; 96 lines more, none fewer.
`gdist.c` on the build: 1,346 of 1,346 and 398 of 398 lines as `gdist.py`'s rule.

Still not MUI 3.8's whole rule (330 of 3,543 lines differ). What the data shows and no tried rule
gives: with a child other than the first clamped, the odd pixel goes to the **first** free child
(58/20/57 of 135 with a middle child's maximum of 20, 43/42/100 of 185 with a last child's minimum of
100), while two free children alone get it at the **last** (42/43 of 85); a first child clamped at its
**minimum** takes the odd pixel (101/42/42 of 185). The same step for a negative remainder (all
shrink, give back) with the give-back from the first child on fits 71 more random lines and 84 fewer
chosen ones; from the last child back it changes nothing in the sums. A search over 336 more rule
variants (start: floor, running, rounded; shares: truncated, floor, ceiling, away from zero, half up,
half away; divisor: all or the movable weights; one after the other or each for itself; both orders
of the one-pixel passes) found none above the rule of round 5.

### Tried and not kept

- IDCMP_MOUSEMOVE out of the window's IDCMP mask at idle (MUI's exact flags): a ModifyIDCMP at every
  press and release, button click +3 % on both CPUs (above).
- Text's "contents changed" and "copy" bytes as flag bits: Text's dispatcher frame 76 -> 80 (the
  Textdata pointer moved instead).
- The settings' stamp through a fourth argument of `prefs_read`, or through its `clear` argument:
  its frame 32 -> 36 in every form tried (one more data register); the stamp is taken in the
  object's ReadIFF instead.
- Prop's RefreshGList after SetGadgetAttrs left out: the call is MUI 3.8's, not OpenMUI's (the
  first count had the two machines' outputs the wrong way round); no change.
- Gauge's Setup with the data's fields at small offsets used an index register more (frame 388 ->
  392): the data pointer is kept in a register of its own (`asm` barrier).

### Checked (emulators)

The final build (eed8b621) against the build before (`lean`, 54caeac2), side by side in the same
session. The speed, memory, pixel and suite runs were made twice: once for 1271a546, and again for
eed8b621 after the suite had found Haracz (the figures here are the second run's).

- `make check` after every commit.
- `-fstack-usage` of every function of the changed files (configdata.c, dataspace.c, list.c, text.c,
  notify.c, prop.c, image.c, rectangle.c, window.c, area.c, application.c, group.c, muimaster_lib.c
  and Gauge.mui's gauge.c) against lean: none larger under the same name. Smaller: CalcVertVisible
  76 -> 68, Rectangle's Setup 28 -> 24 and OM_GET 8 -> 4, Gauge's OM_NEW 40 -> 36, Window's
  DragObject 24 -> 0 (its body in the new Window_DragBegin, 36), area_events 24 -> 0. New: cfg_attach
  64, cfg_get 28, cfg_records 28, cfg_release 16, cfg_stamp 288 (a FileInfoBlock; a leaf beside the
  path that had cfg_read's 260), zune_dataspace_underlay 52, List_Tell 48, Gauge_Format 24,
  Rectangle_SetTitle 12 and five of 8 or less. stackrun (FS-UAE): MUI-Demo 4,924, Layout
  2,224, Virtual 2,168, Pages 2,196, Slidorama 2,260 on both builds.
- opbench, all 26 (27 on OS 3.2.1), two instances each of MUI 3.8 (MUI 5), the build before, the
  final build and Zune68 Beta 5 on the A1200, the A600 and OS 3.2.1, and the menu operations
  (`measurements.md`, section (3)): on the A600 no operation above the build before's range. On the
  A1200 list sort 1000, list active and list scroll page lie 1 to 2 % above the build before's two
  instances in the final run (95.4-96.0 against 93.4-94.3, 18.8-19.1 against 18.5-18.8, 39.4-39.6
  against 39.0-39.2); five more instances of those operations alone gave the opposite order for list
  active (18.5-18.7 against 19.0) and 95.0-97.2 against 95.1 for the sort, with one percent between two
  instances of the same build: the library's place in memory and in the 68020's instruction cache.
  The empty application has two modes half a millisecond apart on that CPU (9.4 and 9.9 ms; 10.9 and
  11.7 on OS 3.2.1), each build showing both.
- Memory (`measure.sh`, FS-UAE): the table above.
- fullcheck's demos (FS-UAE): MUI-Demo with its 8 sub-windows and the other 18 demos: the same
  windows; memory lost 608 bytes for MUI-Demo, 200 for 17 demos, 264 for AppWindow on the final build in
  both runs and on lean in the first (in the second lean's Virtual had 152 and its EnvBrowser 176).
- Pixels, lean against the final build (FS-UAE): `framepix thick` and `thin` (1,293 lines each),
  `imgpix` (173), `radiopix` and `radiopix set` (60 and 120 lines), `pagepix`, `scrollpix`, `listclip` (4,181), `strkeys pix`, the new
  `proppix` (57 steps: scrollbars after inserts, removals, sets of entries, visible and first,
  disabled) identical; demopix (Amiberry): 26 of 27 shots identical, the other Layout's random places, as always; against
  MUI 3.8 every other shot's differing pixels as before.
- Behaviour probes, lean against the final build: `ctxdrag` (context menu, a click that must not
  drag, a drag onto a drop target) the same 11 lines; `cfgshare` the same 15 lines on both (lean
  reads the file each time); `idcmpprobe hold` (the pointer onto an object with a context menu, a
  string, an object with bubble help, off again): the same steps on lean, the final build and MUI 3.8 (WFLG_RMBTRAP on over the context menu's object, the bubble shown after the delay, gone at a
  move, shown again), OpenMUI's string alone also sets the trap (its own menu, as before).
- The suite (Amiberry), lean and the final build side by side: mui3 98 of 100 the same (AnimMaker:
  lean reset at its second quit and showed its Tool Box, the final build did not; its resets are its
  own, earlier rounds), mcc 55 of 58, mui5 23 of 24. The mcc differences are "frozen" results from the
  minutes when ten more emulators ran on the host (lean's hotkeystr-demo, the final build's
  mimeeditor-demo and speedbar-demo2; both of the latter ran alone afterwards without fault, as did
  mui5-laygroup and mui5-title, frozen in a first mui5 run of those minutes, three times each). mui5:
  the MenuImages demo opened no window on the final build; started alone 0 to 8 s after a boot it
  does that in 2 of 9 starts on lean and 2 of 9 on the final build (Left open). In the first run of
  the suite (commit 1271a546) Haracz did not quit by its menu on the final build: the commit after it.

## Trim round 1: Zune's leftovers cut (2026-11-25, branch `trim1`)

Branch `trim1`, from `lean` 47730569. Goal: cut code inherited from Zune (AROS, other platforms) that no
MUI 3/4/5 program can reach on AmigaOS 3, without changing behaviour; not slower anywhere, memory and
stack frames no larger. In the order asked: Configdata, the menu classes, Cycle, Text,
Prop/Slider/Numeric/Scrollbar, Notify, Image/Rectangle/Dataspace/Family. Emulator figures (FS-UAE
cycle-exact; MUI only as a black box).

### What was cut, and why it could not be reached

| commit | what |
|---|---|
| a41d5bb5 | **Configdata: the public screen code** (PSI descriptions loaded from `ENV:OpenMUI/PublicScreens.iff`, their lookup, Window's "open the settings' public screen through muiscreen.library", a DOS notification on that file). `MUIScreenBase` was opened only by the AROS init (`muimaster_init-aros.c`); the native library declared it and never opened it, so all of it tested a NULL base. The notification was not dead but useless: every application made a port share, an input handler and a StartNotify (a packet) at its first wait, to reload a list that could not be loaded. Gone with its instance fields: Configdata's data 172 -> 20 bytes, code 8,304 -> 7,372. A settings public screen that is not open is not opened, as before on AmigaOS 3 |
| ab74434a | **Prop: Zune's custom scrollbar knob** (a display hook, two image containers, two bitmaps, a RastPort: 48 bytes of every Prop). Set only under `#ifdef __AROS__` (the hook was AROS's private `WDM_DRAW_BORDERPROPKNOB`); on AmigaOS 3 they stayed NULL, yet Dispose, Setup and Draw tested and cleared them. The custom background's sizes in Setup (reachable) stay. Prop's data 116 -> 62 bytes (MUI 3.8: 56), code 3,908 -> 3,484 |
| a854d6b9, 579b95d3 | **Rectangle's Draw rewritten** (the bars and bar titles: 1,716 bytes of `_mleft(obj)` and line pairs): the bar's two lines one function, the 3D and plain title one path with the 3D offsets as 0/1, the title and the bars tail-called (`noipa`: the frames are not added). Rectangle 2,940 -> 2,288. New `tests/lean/rectpix.c` (plain, HBar, VBar, two titled HBars and a titled VBar at 24 sizes, drawn and redrawn alone; four title colours, thick and thin frames: 1,740 checksums) |
| 8a1b30ac | **Cycle**: four fields never read or written (`entries_width`, `entries_height`, `cycle_width`, `cycle_height`): Cycle's data 98 -> 82 |
| 604c8b98 | **Window: an AppWindow is removed when its window closes** (a bug, found by counting each field's uses: `wd_AppWindow` was written and never read). Zune's code called AddAppWindowA at every open and never RemoveAppWindow: workbench.library kept the closed window in its list and its node was lost (fullcheck's AppWindow demo: 264 bytes per run) |
| 8b32cdda, 164b3637 | **AskMinMax reads the MinMax pointer once** after the super call (List, Text, Prop; Register, Panel in their class files). With `-fno-strict-aliasing` every store reloaded `msg->MinMaxInfo`. Where the local cost a saved register (Image, Rectangle, Slider, String, Balance, Gauge, Scale: their frames 4-12 bytes larger) it is undone |

Nothing was moved into a module: what was left reachable is MUI 3.8 behaviour that programs use at once
(below, "Looked at and kept").

### Sizes

| | lean (47730569) | trim1 (164b3637) |
|---|---:|---:|
| classes/configdata.o | 8,304 (+972 bss) | 7,372 (+972 bss) |
| classes/prop.o | 3,908 | 3,484 |
| classes/rectangle.o | 2,940 | 2,288 |
| classes/text.o | 4,444 | 4,420 |
| classes/list.o | 23,944 | 23,896 |
| classes/window.o | 21,892 | 21,848 (+ RemoveAppWindow) |
| classes/application.o | 11,548 | 11,448 |
| library code (`size`) | 218,804 | 216,580 (-2,224) |
| library file, stripped | 234,512 | 232,100 |
| class files (OpenMUI/*.mui) | 364,680 | 364,668 |
| instance data: Prop / Cycle / Configdata | 116 / 98 / 172 | 62 / 82 / 20 (MUI 3.8: 56 / 20 / -) |
| MUI-Demo first program (MUI 3.8: 460,296) | 426,984-427,032 | 423,536 (-3,496) |
| MUI-Demo each further (MUI 3.8: 210,632-218,824) | 188,544-188,608 | 187,272-187,336 (-1,272) |

The same memory figures on the 68030 machine (below): lean 427,032 / 188,544-188,608, trim1 423,536 /
187,336, MUI 3.8 460,248-460,296 / 210,632-218,824, Zune68 Beta 5 672,304 / 267,872.

### Speed

`opbench` (the binary of 2026-11-19), medians of 9, every library in one session, cycle-exact FS-UAE
(warp mode: the EClock counts emulated time). Machines: **A1200** a1200-31-mui38 (68EC020 14 MHz, OS 3.1,
4 MB fast); **A1200/030** the same booted with `--cpu 030 --config uae_z3mem_size=16` (a 68030 at
50 MHz with a 68882, instruction and data caches on, 16 MB Zorro III + 4 MB fast: as close to a 50 MHz
030 card as FS-UAE goes); **A600** a600-31 (68000 7 MHz, OS 3.1, 4 MB fast); **OS 3.2.1** a1200-32-mui5
(`opbench v21`: OpenMUI's MUI 5 identity; against MUI 5 21.227). Two instances of each library (four of
lean and trim1 where marked), `measurements.md` "Measurement of 2026-11-25" has every operation.

| operation | A1200 trim1/lean | A1200 trim1/MUI 3.8 | A1200/030 trim1/lean | 030 trim1/MUI 3.8 | 030 Zune68/trim1 | A600 trim1/lean | A600 trim1/MUI 3.8 | OS 3.2.1 trim1/lean | trim1/MUI 5 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| prefs+app (empty) | 0.96 | 0.10 | 0.96 | 0.08 | 1.54 | 0.93 | 0.10 | 0.97 | 0.04 |
| app+windows create | 1.00 | 0.75 | 0.98 | 0.64 | 1.49 | 1.00 | 0.76 | 1.00 | 0.33 |
| window open+close | 1.00 | 0.76 | 1.00 | 0.72 | 1.49 | 1.00 | 0.79 | 1.00 | 0.44 |
| full redraw | 1.00 | 0.88 | 1.00 | 0.91 | 1.16 | 1.00 | 0.93 | 1.00 | 0.67 |
| relayout | 1.00 | 0.83 | 1.00 | 0.85 | 1.79 | 1.00 | 0.87 | 1.00 | 0.57 |
| text set | 1.00 | 0.95 | 1.00 | 0.95 | 1.01 | 1.00 | 0.96 | 1.00 | 0.72 |
| cycle set | 1.00 | 0.83 | 1.00 | 0.84 | 2.33 | 1.00 | 0.84 | 1.00 | 0.75 |
| list insert 1 | 1.00 | 0.70 | 1.00 | 0.71 | 4.83 | 1.00 | 0.89 | 1.00 | 0.32 |
| list scroll page | 1.00 | 0.88 | 1.00 | 0.87 | 1.11 | 1.00 | 0.88 | 1.00 | 0.70 |
| button click | 1.00 | 0.71 | 1.00 | 0.72 | 1.13 | 1.01 | 0.71 | 1.00 | 0.76 |
| string type | 0.99 | 0.84 | 0.99 | 0.84 | 1.62 | 0.99 | 0.82 | 1.00 | 0.49 |
| menu open+close | 1.00 | 0.98 | 0.99 | 0.99 | 1.46 | 1.00 | 1.02 | 1.00 | 0.77 |
| iconify | 0.99 | 0.91 | 1.00 | 0.81 | 1.09 | 1.00 | 0.76 | 1.00 | 0.49 |
| register page | 1.00 | 0.79 | 1.00 | 0.80 | 1.41 | 1.00 | 0.89 | 1.00 | 0.51 |
| popup open+close | 1.00 | 0.79 | 1.00 | 0.82 | 1.42 | 1.00 | 0.84 | 1.00 | 0.19 |
| window resize | 1.00 | 0.86 | 1.00 | 0.96 | 1.64 | 1.00 | 0.78 | 1.00 | 0.59 |

The other ten operations: trim1/lean 0.98-1.01 on every machine. Means of four instances of lean and of
trim1 (two of MUI 3.8, MUI 5 and Zune68): **trim1 is at or below lean's time in every operation on all
four machines** but the A600's button click (1.01; bimodal on both builds), and single instances lie
up to 1.2 % above lean's highest (A1200 list insert 1, 030 list scroll page, OS 3.2.1 window
open+close; the library's place in memory, as in `opt1`). The empty application starts 2-8 % faster
(no public screen list, a smaller Configdata). trim1 is below MUI 3.8's time in all 26 operations on
the A1200 and the 030, on the A600 in all but menu open+close (1.02: bimodal, 46.1-50.6 ms against
MUI 3.8's 46.5-46.7; lean 45.4-50.0), and below MUI 5's in all 27 on OS 3.2.1. **On the 030** (new):
OpenMUI 0.08-0.99 of MUI 3.8 (menu open+close 0.99, window resize 0.96, text set 0.95), Zune68 Beta 5
1.01-4.83 times OpenMUI's time. Every operation and machine:
`measurements.md`, "Measurement of 2026-11-25".

### Looked at and kept

- **Cycle's popup** (MakePopupWin, its drawing and the menu-mode keys, about 2.4 KB): MUI 3.8's popup
  menu on every press of a cycle with two or more entries; in a module it would load at the first press in
  any MUI 3 program. The four unused fields are gone.
- **The menu classes**: every attribute is MUI's (MUI 3's and MUI 4/5's images, CopyStrings, the
  Menuitem copy); the NewMenu build asks each child by `get()` so that subclasses are honoured.
- **Configdata's tables** are MUI 3.8's defaults; the setters are already in Zprefs.mui. **Text,
  Notify, Dataspace, Family, Slider, Numeric**: no unreachable path found (Text's Import/Export bodies
  were `#if 0` already); Numeric's 50-byte format buffer and Cycle's 82 bytes against MUI 3.8's 20 stay.
- **Image's prop images** (the Zune skins' scrollbar arrows): reachable through a `5:` image spec of a
  skin drawer (datatypescache's `MODE_PROP`).

### Tried and not kept

- Scrollbar's two arrow buttons made by one function (-112 bytes): the function's tag list put 104 bytes
  under OM_NEW's 72 (lean's OM_NEW alone 140): the chain to the Image's creation 36 bytes deeper.
- The MinMax pointer in Image, Rectangle, Slider, String, Balance, Gauge, Scale: a saved register more.
- The MinMax pointer read before the super call (the first version of 8b32cdda): **Area's AskMinMax
  points the message at the object's own MinMax**, so the subclasses' sizes went to the caller's buffer:
  opbench's windows opened 344x12 instead of 344x76 and its list operations looked two to five times
  faster. `make check` passed; the window sizes opbench prints gave it away (164b3637).

### Checked (emulators)

The final build (164b3637) against lean (47730569), side by side in the same session.

- `make check` after every commit.
- `-fstack-usage` of every function against lean: none larger under the same name. Smaller:
  Rectangle's Draw 84 -> 24 (its title 84, its bars 52, the bar lines 36: below the title's text
  drawing, lean's deepest path through Draw), Prop's Draw 80 -> 32 and OM_DISPOSE 36 -> 20, cfg_free
  20 -> 8, Configdata's dispatcher 56 -> 52 and Load 20 -> 12, application_input 72 -> 68,
  Application_ReloadConfigdata 28 -> 20. stackrun (FS-UAE): MUI-Demo 4,920 (lean 4,924), Layout 2,224,
  Virtual 2,168, Pages 2,196, Slidorama 2,260 on both.
- Speed and memory: above, and `measurements.md`.
- fullcheck (FS-UAE): the same windows for MUI-Demo with its 8 sub-windows and the 18 demos; memory lost
  as lean's but for the AppWindow demo, **264 -> 200** bytes (the others' 200, and 152/200 for Class1,
  Class3 and Menus, vary between runs on both builds).
- Pixels, lean against the final build (FS-UAE): `framepix thick` and `thin` (1,293 lines each),
  `imgpix` (173), `radiopix` and `radiopix set` (60 and 120), `pagepix`, `scrollpix`, `proppix` (57),
  `listclip` (4,181), `strkeys pix` (78) and the new `rectpix` (six runs, 1,740 lines) identical;
  demopix (Amiberry): **all 27 shots pixel-identical**.
- The suite (Amiberry), lean and the final build side by side: mui3 100 of 100, mcc and mui5 82 of 82
  with the same status and windows, but AmiDrop (mui3): lean showed "could not open its TCP port" and
  the final build its QR code. Started alone, lean shows the QR code too (the same 556x227 window): the
  two emulators' TCP stacks share the host's ports, and the one started second loses AmiDrop's port.
  Memory lost per program (the suite's second run): 64 bytes less on the final build for RO, BeeBase,
  AmigaAMP's prefs, Albin, U64Ctl, MUIbase, MultiRen, NListtree's demo, ViewCSV and iGame (the
  AppWindow's node), 80-160 less for EvenMore, NewsRog and WookieChat, 64 and 128 more for AnimMaker
  and Amplifier (both vary between runs), the other 167 as lean.

## Mushin fixes (2026-11-26, branch `mushfix`)

Branch `mushfix`, from `lean` 940aa31f. The fixes the amigazen project's Mushin (github.com/amigazen/mushin,
an AROS Zune descendant under the AROS Public License, as OpenMUI) made that OpenMUI might lack
([measurements](measurements.md), section 2026-11-26), each read in Mushin's history, looked for in
OpenMUI, probed black-box on MUI 3.8 (a1200-31-mui38), MUI 5 (a1200-32-mui5) and OpenMUI in Amiberry,
and taken only where MUI behaves as Mushin. Taken code is OpenMUI's own, credited in the commits,
[ACKNOWLEDGEMENTS](../../ACKNOWLEDGEMENTS) and [LEGAL](../../LEGAL). Emulator figures.

| # | Mushin's fix | verdict | evidence |
|---|---|---|---|
| 1 | Group InitChange/ExitChange nest count | **taken** (1f9be926) | `tests/native/groupnest.c`: InitChange twice, add a child, ExitChange once: MUI 3.8 width 0 (no layout), OpenMUI 64; after the second exit 64 on both. Count in the top byte of the group's flags (no larger instance) |
| 2 | Family unlink of a one-sided link | **not reproducible** | the one-sided link came from Mushin's own unlink in `MUI_DisposeObject`/Family dispose; OpenMUI disposes as MUI (`DisposeObject`, removal only through OM_REMMEMBER); read |
| 3 | Window width and height chosen apart; a chrome-only saved winpos | **taken** (14e17988), first half | `tests/native/winreqsize.c`: only `MUIA_Window_Height` 150 set between opens: MUI 3.8 72x150, MUI 5 80x150, OpenMUI 72x42 (minimum), now 72x150. A cleared width still chooses both (as before). The winpos half is a Voyager heuristic (a height at the minimum becomes the default): not MUI's, not taken |
| 4 | RemEventHandler of a node never added | **MUI differs** | a zeroed node removed: MUI 3.8, MUI 5 and OpenMUI all reset the machine (a plain Remove writes to 0/4); MUI has no guard, none added |
| 5 | MUI_RemoveClipRegion pops the clip stack | **taken** (bbc1ad10) | `tests/native/clipstack.c`: a region the program installed between two pushes, or before the first, is not put back on MUI 3.8 and MUI 5 (the region under it on the stack, or none); OpenMUI put the handle back. `check_clipping.py` now expects MUI's stack |
| 6 | Window render info before MUIM_Window_Setup | **already correct** | a Window subclass reads `MUIA_Window_Screen` in its MUIM_Window_Setup, before and after the super call: non-NULL on all three (probe); OpenMUI sets up the render info first (`window.c`) |
| 7 | A List drag keeps mouse moves | **not reproducible, open** | a list drag from injected input (`IND_WRITEEVENT`, and `tests/lean/mdrag.c` from another process) starts on none of MUI 3.8, MUI 5, OpenMUI (the press selects, no drag image), so there is no MUI reference; `lean`'s DragnDrop drag did not start with mdrag either (above). OpenMUI's List, like Mushin's before the fix, eats the press. Needs a drag by hand on MUI 3.8 |
| 8 | ReAction prefs overlay (`ENV:sys/reaction.prefs`) | **evaluated, not adopted** | a feature: 451 lines that put OS 3.2's ReAction frames, bevels, fonts and pattern over every program's MUI settings. MUI 3.8 has nothing like it; on by default it would change every program's pixels. Fits only as an opt-in setting (off) with a module loaded at settings load when on; a MUI 3 program then pays one flag test. For the partner to decide |
| 9 | amipg, envelope-demo, ticklish, up-demo ran on Mushin only | **MUI differs** | all four fail on real MUI 3.8 too (suite, this session: up-demo and amipg exit, envelope-demo and ticklish no window). Mushin's windows were all 256 high at y 0 on a 256-line screen: Mushin opens a window taller than the screen squeezed; MUI 3.8 (and OpenMUI) does not open it (Envelope-Demo then waits forever, its source shows it does not check the open). Ticklish is flaky on OpenMUI (a Hollywood window, once ok) |

Size: library +76 bytes (254,232 against 254,156 unstripped): the nest count 36, the clip stack 16, the
window 8, alignment. Stack: `-fstack-usage` of group.c, window.c and mui_removeclipregion.c against
`lean`: no function larger (WindowSelectDimensions first grew 28 -> 32; rewritten: the "already set" test
moved into SelectDimension; ZuneRemoveClipRegion 28 -> 24).

### Checked (emulators)

Final build (bbc1ad10) against `lean` (940aa31f), side by side, this session:
- `make check` after every commit (green); `tests/native/groupnest.c`, `winreqsize.c`, `clipstack.c` on
  the final build give MUI 3.8's answers.
- **demopix** (Amiberry): the 27 shots pixel-identical to `lean`'s (17 of them identical to MUI 3.8, as
  before). **fullcheck**: the same windows, sizes and losses as `lean` (MUI-Demo with 8 sub-windows 608
  bytes, each other demo 200). **stackrun** (two rounds each, the deepest of the two): MUI-Demo 4,920 as
  `lean`, Layout 2,224 as `lean`, Virtual 2,168 as `lean`, Pages 1,988 (`lean` 2,196), Slidorama 752
  (`lean` 2,260): never deeper (single runs vary a lot: Pages 436-2,196 on the same build).
- **Memory** (FS-UAE cycle-exact A1200/030, MUI-Demo cold, two rounds): first program 423,608 against
  423,536 (+72, the library's code), further ones 187,272-187,336 on both: the same.
- **opbench** (FS-UAE cycle-exact, medians of 9): A1200 020 and 030 two rounds each (instances swapped),
  A600 one: every operation within the spread of the two rounds except `list sort 1000` on the 68020,
  +0.7 % in both rounds (94.2/94.4 against 94.9/95.2 ms; the ranges overlap); on the 68000 its minimum is
  the same to 0.001 % (378.855 against 378.856 ms), so the same work runs and the 68020 figure is the code
  moving 76 bytes (cache), not the fixes; A600 everything 0.95-1.01.
- **Suite** (Amiberry, OS 3.1, groups mui3, mcc and mui5, `--no-leak`, 185 rows, final and `lean` at the
  same time): the same status for every program but AnimMaker (reset at quit on the final build). Ran again
  alone: it resets at quit on the final build 5 times in 16 and on `lean` 2 in 13 (a build without the
  clip-stack commit 0 in 6, frozen once; MUI 3.8 0 in 3), so a flaky quit of its own on both, not traced to
  a commit; left open. Screenshots: 169 of 182 pixel-identical; the 13 others are clocks, a GIF animation,
  text that differs between runs of `lean` too (AmiDrop, AmTelnet, CManager, RO) and the button under the
  pointer in the SpeedBar/BWin demos and Voyager's busy image (which also differ between two `lean` runs).
- **differences.md** unchanged: all three changes move OpenMUI to MUI's behaviour, none was listed there.

## Left open

- **Round `compat6` (2026-12-06)**: **MUIM_Mccprefs_RegisterGadget's context menus** (Reset to
  defaults / Last saved / Restore on an .mcp's gadgets) were built in the settings program (a subclass
  of each .mcp class catches the method, so the library is not involved) and taken back: NListviews.mcp,
  TextEditor.mcp and BetterString.mcp register only when their MUIMasterBase says version 20 or later,
  and they open the library in their library init, which runs in ramlib's process: it gets the default
  identity (19) whatever the settings program's "Behave as" is, so nothing registered (Amiberry,
  NListviews.mcp 19.89, the program as MUI 5). Making it work needs the identity of a library opened from
  an init to follow the task that opened that library. Two more ways that failed: **Mccprefs as a class
  file** (an .mcp makes its class on Mccprefs while it is being opened: loading a class file there waited
  forever) and Mccprefs keeping the list in the library (+100 bytes for the settings program alone).
  **The settings program's page list with MUI 5 behaviour** cannot scroll its last row into view (the
  window wrapped in MUI 5's scrollbars; an .mcp page there is reached with the cursor keys only); as
  before this round.
- **Round `compat7` (2026-12-06)**: done: public screens (muiscreen.library, PSI, the settings'
  screen opened, «Frontmost»), Title's MUI 5 tabs, the catalogs, and three of the pixel items
  (TinyMeterPrefs, NFS-GUI, the HTMLtext demo's size). Left: **the spare-pixel rule** (as below);
  the HTMLtext demo's **string active at the start** on MUI 3.8 (not looked at); PSI is English only
  and its pages are laid out its own way; Title's tabs use the normal font where MUI 5's Title demo
  shows a smaller one, and the demo's throbber (a Pixmap.mui object) has a grey box behind it on
  OpenMUI; the settings' public screen closes by AutoClose, not MUI 3.8's MUIS_ClosePubScreen at an
  application's end (reference/differences.md, "Public screens": 168 bytes of library otherwise);
  library 256,352 -> 256,404 bytes over the round (Group -28, public screens +52, List +12, Window
  +16).

- **Round `trim1` (2026-11-25)**: **A settings public screen** (the settings' `MUICFG_PublicScreen`)
  that is not open is still not opened: MUI 3.8 opens one described in its PSI file; OpenMUI never
  could on AmigaOS 3 (muiscreen.library was never opened) and the dead AROS code is gone, so it would be
  new work (a module), not a restore. **Cycle's popup** (2.4 KB) and the **menu classes' MUI 4/5 image
  fields** stay in the library (above, "Looked at and kept"). **Image's prop images** (Zune skins'
  scrollbar arrows through a `5:` spec) are Zune's, not MUI's; reachable, so kept; a candidate for a
  module if skins are ever looked at. **Numeric** 98 bytes against MUI 3.8's 60 (a 50-byte format
  buffer). The 030 figures are FS-UAE's 68030 at 50 MHz, not a real card's.
- **UP-MCC's settings page (2026-11-24)** is not shown: UP-MCC.mcp 1.0 is version 1 and, like MUI
  3.8 and MUI 5, the preferences list a settings class from version 11 on. Its page waits forever on
  every MUI (libnix `malloc` on a semaphore pointer the library never set up, from `fopen` in
  ConfigToGadgets); the fix is UP-MCC's (reported to its author). It appears once a fixed UP-MCC.mcp
  of version 11 or later is installed.
- **Round `opt1` (2026-11-23)**: **An application's start with a settings file** still makes five DOS
  packets (Lock, Examine and UnLock of `ENV:OpenMUI/global.prefs`, two Opens that fail for the
  program's own file in ENV: and ENVARC:), about 15 of its 25 ms on the 68020. A notification owned by
  the library would save the first three, but a library has no task: EndNotify (a packet and a Wait)
  can run neither at expunge (inside any task's AllocMem) nor usefully at the last Close (programs run
  one after the other would then share nothing); a list of the names known to be missing in the two
  drawers would save the other two and needs the same notification. A settings file found only in
  ENVARC: or in the earlier edition's `ENV:Zune` is read by every application as before. **Reaching an object with a context
  menu** is seen at the first tick after the move (leaving it at once): a right click within a tenth of
  a second after the pointer came onto a String in a window with menus opens the window's menus, not
  the String's. **Against Zune68 Beta 5** the narrow ones stay narrow: list scroll page 1.09 (A600
  1.12), button click 1.12 (1.11), iconify 1.12 (1.14) (OS 3.2.1: 1.04, 1.12, 1.05); text set 1.01.
  **On the 68EC020** two instances of one build differ by one percent in the list operations and by
  half a millisecond in an empty application's start (where the library's code lies); a difference of
  that size between two builds needs more than two instances. **Objects**: (Prop's 48 bytes of custom-scrollbar fields: gone in
  round `trim1`) Group is eight bytes above the next block step, the menu classes carry MUI 4/5's image
  fields (40 bytes against MUI 3.8's 6-14), Numeric 98 against 60, Cycle 98 (82 since `trim1`) against 20, Balance 96
  against 8, Register 60 against 4; a notification with three parameters is a 40-byte block for 36
  bytes. **The spare-pixel rule** is nearer but not MUI 3.8's whole rule (3,213 of 3,543 measured
  layouts): with a child other than the first at its limit MUI 3.8 gives the odd pixel to the first
  free child, with none at a limit to the last, and a first child at its minimum takes it; the same
  "all, then take back" step for a negative remainder fits more random layouts and fewer chosen ones
  (above). **MUI 5's MenuImages demo** sometimes opens no window when started in the first seconds
  after a boot (the program runs on, 363,144 bytes more in use than with its window): 2 of 9 starts
  on the build before and 2 of 9 on the final build (0 to 8 s after the boot, Amiberry), not traced.
  **Not done in this round**: when MUI 5 wraps a too-large window in scrollbars (no black-box
  measurement made), what MUI 3.8 keeps in Area's bytes 80-87 and 94-95 (the same), the 200-270 bytes
  two NList demos keep after quitting (not traced). **OpenMUI's String sets WFLG_RMBTRAP** under the
  pointer in a MUI 3 program too (its own edit menu; MUI 3.8 does not: `idcmpprobe hold`), so a right
  click over a string does not open the window's menus there.

- **Speed round against Zune68 (2026-11-23)**: OpenMUI is faster than Zune68 Beta 5 in every
  operation of opbench on the A1200 and on OS 3.2.1 except menu open+close there (level, both ask for
  MENUVERIFY), and in 25 of 26 on the A600; the A600's menu open+close (Zune68 0.87 of OpenMUI) stops
  before Zune68's menu is shown (above). Menu select (1.01-1.05 of MUI 3.8's then) and a settings file's
  load and parse per application (~40 ms on the 68020 then) were taken up in round `opt1` (above:
  menu select level with MUI 3.8, the file parsed once and shared by a date check). Text set is 1-2 % faster than Zune68's; most of that operation is the test's own
  sprintf and graphics.library.

- **Compatibility round 5 (2026-11-18, `compat5`)**: the spare-pixel rule is a fit, not MUI 3.8's whole
  rule (1,220 of 1,346 chosen, 1,133 of 1,399 random layouts then; 1,278 and 1,152 since round `opt1`,
  which added the first child's given-up pixel): a first child clamped at its maximum gives
  up a pixel on MUI 3.8, an extra pixel after clamps sometimes goes to the first child; six suite windows
  moved a little away from MUI 3.8 (YAM 2.5's message list a pixel shorter, NFS-GUI, IBrowse 2.5,
  MultiRen, RO, TheBar demo 9) and demopix's Subtask, while 13 came nearer; NFS-GUI's list pixel and
  TinyMeterPrefs' default height are not this rule's. MUI 5's scroll wrap: what makes MUI 5 wrap (a plain
  probe window opened clipped, without scrollbars) is not known; Pointers 640x244 against 640x256. The
  HTMLtext demo is 1 pixel narrower than on MUI 3.8 and its string is not active at the start (MUI 3.8's
  is; lean's neither). MUI 3.8 does not parse frame spec strings in MUIA_Frame; OpenMUI does for every
  program (MUI 4/5 behaviour). An object that joins the cycle chain while its window is open goes to the
  chain's end (lean's; MUI 3.8 not probed for that alone).

- **Rewrite for m68k (2026-11-17, after `rw-draw`): the planned phase is done.** The text
  engine, the images and the frames: their code -25 % (-17 % counting what moved into modules),
  first program -8.6 KB, radio set 1.5-2.8 % faster, every other operation as lean, every pixel
  as lean. **Text set on the A1200 is 0.1-0.4 % slower** than lean in all three instances: code
  placement in the 68020's instruction cache (its engine path is lean's instruction for
  instruction; the same build with lean's textengine.c measured lean's figure; on the 68000 it is
  lean's or faster). Making it faster for real means Text's own set, the background under the
  text or the OS calls, not the engine (one TextLength and one Text). **No built-in image is
  rare**: the drive and tape button images, moved into a module, were loaded by MUI-Demo,
  Virtual and twelve real programs (Volumelist, NListtree): all back in the library. **The custom frames** (the settings' FST_CUSTOM1 to 16, pictures loaded per window)
  draw nothing, on lean too: no frame table ever held their frame image
  (zune_frame_prepare_for_drawing hands the draw functions an image without pictures); drawing
  them needs the window's `mri_Tail->FrameImage` passed down, and the picture module's tiles.
  **A Rectangle with MUIA_HorizWeight or MUIA_VertWeight 0 beside a Space** in a group
  (framepix's first form: `HGroup(VGroup(object, VSpace(0)), HSpace(0))`) got a box reaching
  across the screen (frame lines drawn outside the window) and the test hung reading it, on lean
  and the branch alike: not compared with MUI 3.8 yet, not traced (Group's layout). The full
  redraw is ROM-bound (graphics' WaitBlit loop alone 19 % of a 68020 profile, the text engine
  about 3 %, the frames about 1 %). The cycle image keeps its 13 Move/Draw (it is not redrawn on a
  cycle set). **NewsCoaster 1.61 resets at quit** on the final build (its own stray write into
  the library's code, the Area round's finding, landing at a new place); lean runs it.

- **Rewrite for m68k (2026-11-17, after `rw-string`)**: String done (instance data 308 -> 96
  bytes, its library code -13 %, the clipboard, default menu and BetterString's Insert in
  Zstring.mui): typing and backspace 0.83-0.89 of MUI 3.8 on both CPUs (lean 0.92-0.99), first
  program -2.8 KB. **Most of a typed key's time is not the String's** (~5.6 of 7.3 ms on the
  68020: input.device and Intuition's two DoIO per key, the application loop, the window's key
  dispatch ~1.3 ms): MUI 3.8 edits inside the input task (its String is an Intuition gadget); the
  window's key path (HandleRawkey, KeyToObject, MatchMuiKey) is the next place to look. **MUI 4/5
  programs** gain only 1 % (they keep the Textinput notification and the release offered to every
  handler, MUI 4/5 behaviour; not measured against real MUI 5's black box for the release). All
  of String's code in its three files is 5 % larger than lean's one file (the module's own copy of
  the marked-range code); a MUI 3 program that does not copy, paste or open the default menu loads
  only the library's part. htmltext-demo's untitled window varies in size from run to run on both
  libraries (71 or 256 high; once 84 wide on the branch, 87 in the other seven runs): the demo's
  own timing, not traced. Next: the text engine (roadmap).

- **Rewrite for m68k (2026-11-14, after `rw-app`)**: Application done (code -29 %, what a program
  reaches only through the user or ARexx in Zapp.mui; LoadSeg traces of real programs decided
  what stays) and creation's real costs found (a settings file written at every quit, settings
  read as lists): creation 0.78-0.82 of MUI 3.8 on both CPUs (it was 0.97-0.99 on the A600), an
  empty application 0.17-0.18, memory as lean. **The object pool** was tried and taken out
  (3.6 % on the 68020 for 1-23 KB per program). **The rest of a settings load** (~40 ms on the
  68020 with a full global.prefs: the file opened and parsed, two failing Opens for the
  application's own file, ~200 records) could be parsed once for every application: the MUIC
  chunk kept in the library and checked by a DOS notification the library owns; and each
  application keeps a 1,208-byte ZunePrefsNew of its own (a shared copy-on-write one would save
  that per program). A damaged settings file (prefsfuzz seed 51: every record two bytes short)
  gives another window size than lean: lean read the byte after a 3-byte ULONG from uninitialised
  pool memory, the branch reads the zero after the record. Next: String (roadmap).

- **Rewrite for m68k (2026-11-13, after `rw-area`)**: Area done (code -8.8 %, the dispatcher's
  frame 84 -> 68, first program -1.5 KB). The A600's full redraw is now 0.93-0.95 of MUI 3.8 and
  the A1200's 0.89-0.95. **Creation on the A600** stays 0.97-0.99 of MUI 3.8, within the spread of
  the instances as lean: its time is exec's allocator (28 % of the 68020 profile) and the classes
  above Area, not Area (about 5 %): the object pool / allocation count of "Prove it" and the
  Application round. A600 `list insert 1` 1.02 of MUI 3.8 as lean (List's). Area's code is
  smaller by less than Group's was: the common draw is new code (610 bytes) that the general path
  could not lose, and the hot methods stay inlined; what is left large is OM_SET/OM_NEW/OM_GET
  (3.4 KB together: switches GCC already makes compact; tables cost frames in every round) and
  the general draw for titled and special frames (2.1 KB). `tests/lean/ctxdrag.c`'s own events
  do not reach a context menu's choice (its manual mode with wasabi's mouse does). **NewsCoaster
  1.61 resets at its first start on the branch**: its own stray write 32 KB above its stack (a
  SAS/C displacement truncation) lands in muimaster.library's code on the test machine, on lean
  too; it now hits an instruction that runs ("Checked" above). Not OpenMUI's to fix. Not moved: bubble help, MUIM_DragQueryExtended, custom
  backfills, titled frames (MUI 3 programs use them all). Next: Application (roadmap).

- **Rewrite for m68k (2026-11-13, after `rw-group`)**: Group done (code -15.4 %, instance data
  68 -> 36 bytes, first program -6.3 KB, each further -3.2 KB; full redraw -5 % on the A1200 and
  -5.7 % on the A600). **The A600 full redraw** is now within MUI 3.8's spread (477.6-477.7
  against 470.2-478.1 ms, lean 504-507) but not below its faster boots: what the 68000 still
  spends more than MUI 3.8 is mostly Area's (its dispatcher, the background and frame of every
  object; on the 68020 profile after the round Group's own code is about 5 % of a redraw's
  samples, Area's dispatcher and drawing about 9 %): the Area round. **Creation on the A600**
  0.95-1.01 of MUI 3.8, one instance of ten above its range (946 against 917-941). **Iconify on
  the A600** is bimodal (frame waits) on both libraries; whether the branch's builds land in the
  slow mode more often than lean (5 of 13 instances against 0 of 5) is not settled. **The group
  spare-pixel rule** was not taken up this round (Compatibility round 4's probe and figures stay
  for it). Not moved to modules: virtual, page and grid groups (MUI 3 programs use all three).

- **Prove it: drawing and memory (2026-11-13, after `draw1`)**: the 25 % targets against MUI 3.8
  were not reached: window open+close 0.79-0.81, uniconify 0.79-0.80, register page 0.85, popup
  0.81, relayout 0.93-0.98, full redraw 0.98-1.06, resize 0.96-1.00 (A1200, emulator). The
  resize is the OS's own 218.7 ms (`t/floor.c` in the round's scratch: no MUI at all), the open+close
  carries 140-148 ms of OS work. A full redraw makes the same OS calls as MUI 3.8 and paints
  less twice than it (7.2 % against 11.7 %); 15 % of its time is the CPU waiting for the
  blitter, 38-41 % the library's code: what is left is the library's CPU per draw (the background
  machinery, Area's dispatch, frames, the text engine), the Group rewrite of the m68k phase.
  On the 68000 (a600-31 + 4 MB fast) the full redraw is 1.06-1.08 of MUI 3.8, application
  creation 1.00-1.04, a list insert 1.03. Memory: first program 450,872 bytes (lean 448,488,
  MUI 3.8 460,296), each further 196.7 KB; the ≤ 400 KB / ≤ 185 KB targets need the object
  pool and per-object sizes (Area 114 against MUI 3.8's 108 bytes; 159 allocations per
  application against MUI 3.8's 31 plus pools), not done this round. Tried and not taken:
  Menuitem_FillNewMenu's parent asked once (frame +4). Not run this round: stackrun (the
  FS-UAE and Amiberry instances did not answer under the host's load; the frame comparison of
  every function is the round's check), fullcheck. MUI 5's border arrows not measured (the
  probe does not find its arrows).

- **Rewrite for m68k (2026-11-13, after `rw-window`)**: Window done (code -12.7 %, memory per
  MUI-Demo -1.3 KB and ~1 KB per further opened window, OM_SET's frame 172 -> 64). Its biggest
  functions now: DisplayWindow 1,776 (the OpenWindowTags tag list is its 184-byte frame; the
  border scrollers kept their two copies: a loop cost frame), OM_SET 1,308, HandleWindowEvent
  990, HandleRawkey 806 (its 128-byte frame holds the copied message every key handler runs
  under), SetupRenderInfo 744, OM_GET 644. **Found on the way**: the window border's arrow
  buttons do not scroll a Scrollgroup with MUIA_Scrollgroup_UseWinBorder (lean too; MUI 3.8
  scrolls 8 pixels a click, tests/lean/borderarrows.c); MUI 3.8's Tab order skips the hidden page's
  object and treats MUIM_Window_SetCycleChain differently (tests/lean/cyclechain.c), OpenMUI keeps
  lean's. Next: Group (roadmap).

- **Rewrite for m68k (2026-11-13, after `rw-list`)**: List done (code -840 bytes, memory per
  MUI-Demo -7 KB, list insert 1000 -48 %, sort -14 %); its biggest functions (OM_SET 1,944,
  Draw 1,926, HandleEvent 1,882, OM_NEW 1,254 bytes) are still the AROS-derived C at -Os:
  GCC's switches are already compact and every table tried cost frame bytes; a smaller List
  needs those rewritten as a whole, not trimmed. ReadArgs-free formats: ready in
  `tests/lean/fmtargs.c` if code can be paid for. Next: Window (roadmap).

- **Stability (2026-11-12, after `stab2`)**: Popup's demo reset once at one N of a fault sweep
  with the trap recorder off (AllocMem inside intuition, called through Notify's OM_NEW), not
  again in 16 N's with it on; three sweep resets with no failn record (HomeBank twice, AmIRC);
  Popasl's NULL-contents check (the stack rule); NListtree-Demo, MultiRen and MysticView-Demo to
  sweep again with failreal.sh's reboot on a program that will not end; ViewCSV's 3 KB a run
  (on MUI 3.8 too); the soak's slow growth (memtally); the prefs fuzz over more seeds; the suite
  subset on the A600; the RTG run through the suite tool on a quiet PC (FS-UAE's 68030 was too
  slow under load). Round 1's "children kept when intuition's own NewObjectA fails" was failn's
  artefact (round 2, "MASK=dfff").
- **Speed (2026-11-12, after `speed3`)**: 24 of 26 opbench operations at least as fast as MUI
  3.8 and all 27 faster than MUI 5 (emulator). Not yet: the full redraw and the register page,
  equal on most of MUI 3.8's boots but 1.06-1.09 against the boots where MUI 3.8 gives 140.5
  and 49.6 ms (OpenMUI always 150 and 53-55): what those boots do differently is not found.
  Equal and OS-bound: menu, popup, text set, Cycle set. Left from the counts: a window's menu is built with about 280 GetAttr per opening
  (Menuitem_FillNewMenu; reading the items directly would skip a subclass's getter); creation
  still makes 159 AllocMem against MUI 3.8's 31 plus pools (the object pool of round 2 costs the
  first program 3-7 KB; the margin is now 304 bytes); a slider set fills its whole box and then
  the knob (1,150 pixels against MUI 3.8's 494, in half the calls). **A disabled object's event
  handler**: MUI 3.8 and MUI 5 call it (tests/native/disabledget.c, the disabled object D gets
  both events), OpenMUI skips it; matching MUI needs OpenMUI's own classes to check their
  disabled state themselves first (not done: a behaviour change for all of them). Real hardware
  not measured.
- **First program (2026-11-12, after `speed3`)**: 459,992 against MUI 3.8's 460,296 bytes: a
  margin of 304 bytes (speed2: 88), so code added to the library's common paths still needs room
  made first. Next candidates (survey of 2026-11-12, not moved): Menuitem_Copy
  (MUIA_Menuitem_Menuitem, V20, 388 bytes), Area's AROS-private methods (545, nothing sends
  them), the AROS custom-scrollbar parts of Image and Prop (about 600, reached only through a
  Zune prefs setting), String's context menu into Zmenu (618, which a right click loads
  anyway).
- **AnimMaker's resets (2026-11-12, `animfix`)**: decided as not OpenMUI's (same rate on MUI
  3.8, "AnimMaker's resets" above); the corrupting write in AnimMaker or its classes is not
  named. Its own bugs found on the way (DisposeLayerInfo(NULL) twice a quit, which clears the
  level 1 interrupt vector after about six quits on one boot; a TmpRas declared 150,000 bytes
  over a 19,200-byte buffer) matter for long `--loops` runs of it.
- **Library code**: file 257,660 bytes (2026-11-11, `core`: dead code and -fipa-pta, and the
  measurements of what the compiler and the link can still give, "Toward the core" above;
  LTO measured properly on 2026-11-11, "LTO, done right": its bytes are the methods inlined
  into their dispatchers, which the stack rule forbids, so it stays off and `make check` runs
  on it now; String's direct key path done 2026-11-11, `strkey`: file 256,424, "String's keys
  edit directly" above; Area and Application done 2026-11-11, `areaapp`: file 256,316, "Area
  and Application" above: their dispatchers pick the method, Application's Load/Save, OM_NEW
  and OM_DISPOSE frames 1,080/336/328 -> 344/88/56, Area's 132 -> 84; bytes about even, since
  Area's methods are many and small and the hot ones must stay inlined for speed). Next in
  order: Text and the text engine (9 KB), Notify, Family by the same method, expecting frames
  rather than bytes where the methods are many and small;
  259,096 after `slim2`, 263,208 after List, 267,400 after `smaller2`) against MUI 3.8's 166 KB;
  what is left and the next wins in order: "Toward the core" above.
  Before: 246 KB (file 262 KB, `smaller`), 261 KB (file 279 KB).
  Compiler options do not close it (measured: `-fomit-frame-pointer` -2.7 KB, other `-f`
  switches within 0.3 KB, alignment none, `LTO=1` with bebbo's GCC 6.5
  -3.6 KB and it cannot link the class files: no `nm` plugin, fat LTO
  objects make the linker write nothing). With GCC 16.2, `LTO=1` gives 14 KB but more
  stack use and no `make check` ("A smaller library"). What is left is Zune's own
  code: List 30 KB, Window 29 KB, String 21 KB, Group 20 KB, Area 16 KB,
  Application 15 KB, frames 11 KB, text engine 9 KB. The rarely used
  non-class parts are modules now (above); what is still movable sits
  inside the big classes, on their private data (see "Not moved").
- **First window** 1.72-1.76 s against MUI 3.8's 1.48 s. Loading is not
  the difference: the library opens in 57 ms cold (MUI 3.8: 209 ms with
  muigfx/muilowlevel), a small application and its window take the same
  time as on MUI 3.8; a second MUI-Demo with everything loaded takes 1.47
  s against 1.11 s. Where the rest goes in MUI-Demo is not found yet.
- **Per program**: MUI-Demo's each further 204.5 KB (bytes/1000) against
  MUI 3.8's 210.7-218.8 since phase 4 and its follow-up ("Memory per
  program", "Real programs' memory" above). Real programs' second-run
  figure is 10-80 KB above MUI 3.8's mostly because MUI 3.8 keeps its pool
  puddles after a quit and reuses them; in the first run from boot their
  data is about MUI 3.8's (RO +7 KB, AmigaAMP-Prefs +22 KB, AmFTP -54 KB)
  and their code larger. The first program is 476 against 460 KB: the
  library's code. (Before phase 4: 243 KB against
  211-219; smart refresh backing store 17 KB as MUI 3.8, notifications,
  list pools of 1 KB puddles, Text contents.)

- **Compatibility (2026-11-12, after `compat4`)**: the group spare-pixel rule (a column case and
  hdist's rows differ from MUI 3.8's; the direction is not the rule: "Compatibility round 4"); the
  HTMLtext demo (its own hook measures its text at MINMAX on OpenMUI, not yet on MUI 3.8); Voyager's
  content List answering its position method with zero (the set that fires its notification is
  Voyager's own); Busy's MUI 5 look (grey with blue blocks); Popscreen's WindowHook (MUI 3.8 sets
  one, what it does unseen); AmigaGPT keeps MUI 3.8's geometry (it asks for version 19).
- **Compatibility (2026-11-12, after `compat3`)**: Voyager 3.5.3 still resets the machine after a
  quit by its close gadget; the write is its own blit, still running when its own FreeBitMap frees
  its double-buffer bitmap (Amiberry's immediate blits: no reset), and that bitmap is made only on
  OpenMUI (its page's Draw takes Voyager's buffered path there, decided by Voyager's own layout
  state; MUI 3.8's method traffic into Voyager's classes is the same in kind and order). Decided
  as Voyager's bug; the lead for the last difference: MUI 3.8 sets MUIA_Virtgroup_Top on the page
  through set() between Show and Draw ("Compatibility round 3" above, mccspy). Left from the look
  at sizes: Busy's block colours, NFS-GUI's list 1 pixel, TinyMeterPrefs' default height, NewsRog,
  the Lumi programs, u64mui, HexEdit, TableGroup, HTMLtext, GIFAnim, TearOff, SpeedBar demo6 within
  pixels, the HTMLview demo still running after quit. Popscreen sets no WindowHook (MUI 3.8 does);
  Application's iconify-at-startup set still goes through a subclass's OM_SET (unmeasured). Fixed
  in rounds 2 and 3: NFS-GUI's window, the TipOfDay title and its list scroller (a List on its own
  has none), the root object's frame, the OM_NEW sets, Coloradjust (plain labels, the popup under
  the gradient slider), Busy's size and frame, Rectangle bar titles 12x1 larger; AmiTradeCenter's
  Server Manager is the program's with reqtools.library present (MUI 3.8 too).
- Tested in emulators only (Amiberry headless since 2026-11-11, FS-UAE before and still
  selectable), not on real hardware; RTG only as uaegfx with Picasso96 3.6.3 in FS-UAE (rtgfix):
  headless Amiberry has no RTG modes. InstallerNG cannot be tested on Amiberry (it freezes it).

## Area data at MUI 3.8's offsets 80-107 (2026-11-18)

Branch `areaoff`. Applications and classes read area data through MUI's private macros (as
`_vtop` at 72, round 3e86cff7). `tests/native/areainner.c` dumps bytes 80-107 of a Text with
`MUIA_InnerLeft/Top/Right/Bottom` 3/5/7/9 and `MUIA_ControlChar` 'q' and of a framed group with a
title; on MUI 3.8 the inner values are at 88-91 and the control char at 96 (the dump also shows
unexplained bytes at 80-87, 94, 95, 97-99, left alone). Now the same on OpenMUI (emulator,
`RESULT inner 03 05 07 09 ctrl 71`). Layout (size stays 108): 80 mad_FrameTitle, 84 mad_Live,
88-91 InnerLeft..Bottom, 92 mad_Frame, 96 ControlChar, 97-99 TitleHeightAdd/Below/Above, 100
mad_Rare, 104 ehnPriority, 105 InputMode, 106 DisableCount. Static asserts in `area.h`, ABI
checks in `compatcheck.c`; `check_area_live.py` follows. Still open: what MUI keeps at 80-87.


**Reverted after review (2026-11-23):** 40cf7110, af486ccf and eed8b621 (mouse moves reported only on demand, with WFLG_REPORTMOUSE no longer always set) were reverted before merging: MUI always sets WFLG_REPORTMOUSE, programs can read it, and the change had a side effect (a right click shortly after the pointer entered a String opened the window's menus). Compatibility first: menu select stays at 1.02-1.03 of MUI 3.8's time.
