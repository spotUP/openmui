# Changelog

Changes to OpenMUI, newest first. Betas are numbered `X.YbN`. All figures come
from cycle-exact emulation (FS-UAE; Amiberry for compatibility runs), not from a
real Amiga, unless an entry says so. A1200 = 68EC020 14 MHz, A600 = 68000 7 MHz, OS 3.1, 4 MB fast RAM.

OpenMUI is not MUI and is not affiliated with MUI's authors.

## 1.2b9 (not finished, test build)

### Faster

- Typing in a text of several lines (Textinput.mcc): a key draws only the rows
  it changes and no longer reads the whole text several times. In the middle of
  2,100 characters a letter takes 18 ms instead of 50 (the original 29.5: 16
  ms), 40 letters that scroll their line 860 ms instead of 1,940 (1,080)
  (A1200, `tests/lean/probe/tikeys.c`).

### Changed

- UP-MCC 5.3.0 by Spot (5.1.6 before), an installer option: pictures with a
  transparent colour are drawn whole at 256 colours on AGA; windows and panels
  have a 1-pixel edge at 16 to 256 colours and at 15 bits or more; the accent
  colour shows on screens of 8 colours or fewer; a square frame paints only its
  border; a window with a list no longer closes and reopens in a loop on a
  256-line screen; the line under a list's header lies below the letters.

### Fixed

- UP-MCC runs on a 68000 and 68010. It was 68020 code, but the installer put it
  on any Amiga, so a program opening a UP- class crashed there (reported by
  creep). The archive now has a 68000 and a 68020 build and the installer picks
  the one for the processor.
- Settings program: the window no longer shrinks, for good, when a page of fixed
  height is shown (UP-MCC, Busy, Listtree).
- Textinput: the upper part of a last line that does not fit is shown, as in
  the original, and the cursor on a wide letter at the right edge leaves
  nothing behind (`tests/lean/probe/tipart.c`: 1,200 rounds of random editing
  against a full redraw).
- Lists: the drop mark of a sortable list goes when the drag ends outside it
  (it stayed on the screen), no longer wipes the top line of the rows it passed,
  and is drawn with the drag image out of the way
  (`tests/lean/probe/listdrop.c`; MUI 3.8 leaves nothing either).
- Lists: an entry inserted above the active one draws the rows once, with the
  cursor in its new place; it was drawn in the wrong row first.
- A window that grows because its contents changed is drawn whole. The part it
  grew by could stay empty: in the settings program the row with Save, Use and
  Cancel, after a click that changed page twice. Such a window also kept its
  "needs refresh" mark, with which lists do not use their fast scrolling
  (`tests/lean/probe/twosize.c`; MUI 3.8 draws it all).

## 1.2b8 (2026-12-25, test build)

### Added

- Textinput.mcc and Textinputscroll.mcc do what the original's do for a text of
  several lines: it scrolls, with scrollbars beside it, grows as needed, wraps
  while one types and can be edited in the editor of `ENV:EDITOR`. A field is as
  wide as the original's (AmiGG's status window was too narrow to read). Sizes
  and behaviour measured against the original 29.5
  (`tests/lean/probe/tisize.c`, `tibeh.c`, `tikeys.c`).

### Fixed

- Text fields show their cursor on a screen of four colours: white on blue, as
  in MUI 3.8. It had the background's grey.
- The cursor appears when a text field gets the keyboard by Tab or from the
  program, and goes when it loses it; it came with the first key.
- `MUIA_Textinput_Multiline` and `MUIA_Textinput_NoInput` work when a text field
  is made with them; both were ignored since 1.0, so a read-only field could be
  edited.

## 1.2b7 (2026-12-24, test build)

### Added

- The latest NList classes (0.128) and TextEditor (15.56) and BetterString
  (11.36), merged with OpenMUI's own fixes: striped rows in NList (Settings,
  NListviews, Miscellaneous; the second colour is on the Colors page), a
  horizontal scrollbar, and placeholder text in
  TextEditor, NList's and NListtree's context menus in the user's language, and
  five more languages for the settings pages. They take 17 to 60 KB less memory
  than the official builds of the same versions in their three demos and draw
  the same pixels.

### Fixed

- NBitmap: pictures with a mask on interleaved screens.
- NList: a click below the last row no longer selects it.

## 1.2b6 (2026-12-24, test build)

### Faster

- Rounded buttons with an RGB background on truecolour screens are filled
  directly, without a clip region, as they are on other screens since 1.1.
- Objects in a scrolling group are laid out without asking the group for its
  position twice each.

### Fixed

- After new settings a program starts from their fonts and spacing again. One
  that had needed smaller fonts or scrollbars to fit the screen kept them until
  it was started again (`tests/lean/probe/rewrap.c`).
- A window follows a changed screen mode setting without a restart.
- Settings program: starting it while it is already running lost about 40 KB of
  memory each time.
- Settings program: text fields hold 255 characters instead of 79 (a longer
  path in a settings file was cut by Save).
- A picture (Dtpic) replaced by a smaller one while it is shown no longer
  shows garbage beside it.
- String's Insert with nothing to insert leaves the cursor where it is;
  Floattext with SkipChars and justified text keeps within its line buffer;
  Dirlist does not end a quiet the program started.
- A public screen that could not be closed keeps its close gadget, and its
  background picture loads with 16 KB of stack.
- A window made without contents frees its menus; a program that cannot be
  iconified does not load its default icon again and again.
- The installer's switch program reads records of up to 1,200 files and does
  nothing with a larger one, which it read in part.

## 1.2b5 (2026-12-24, test build)

### Faster

- Objects and notifications come from one memory pool of the library. On an
  emulated A1200 whose free memory is in 1,000 pieces, as after a long time
  running, an application with windows is made in 368 ms instead of 809 (MUI
  3.8: 536); on a freshly started one in 168 instead of 173. It costs 5 KB for
  the first program and 0.7 KB for each further MUI-Demo.
- Logos and other pictures of a program's own (Bodychunk, Bitmap): a window with
  a 316 x 100 logo of 32 colours opens on an A1200 in 692 ms instead of 1,892,
  as in MUI 3.8 (692). `tests/lean/probe/logospeed.c`.
- Clock draws itself 14 to 16 times as fast, without the maths libraries: 106 ms
  instead of 1.7 seconds on a 68000, where it draws once a second.

### Added

- `MUIA_Window_NeedsMouseObject` and `MUIA_Window_MouseObject`: the object under
  the pointer (AmIRC, AmiNetChess, AnimMaker, RO and Voyager use them). A window
  that does not ask for it does no work for it.
- `MUIA_Window_Menu` with a NewMenu, MUI 3's way to give a window its own menu
  (Annotate 3), for programs that get MUI 3.8.
- `MUIA_Application_IconifyTitle` (AmFTP, AmIRC, WookieChat): the name under the
  icon of an iconified program.
- The inner spacings can be set after the object is made, MUI 5 programs can
  set `MUIA_FrameTitle`, and Prop answers `MUIA_Prop_Horiz`,
  `MUIA_Prop_DeltaFactor` and `MUIA_Gadget_Gadget`.

### Fixed

- Built-in objects answer `MUIA_Version` and `MUIA_Revision` with the MUI the
  program gets (19.35 for a MUI 3.8 program; it was 21.227 for all).
- IconImage is back: AboutWindow shows the program's icon with it (an empty
  space in 1.2b4).
- Settings program: when ENVARC: is full or write-protected, Save says so and
  the old settings file stays; it was cut to nothing without a word.
- NList 20.139, NListview 19.94, NListtree 18.46, TextEditor 15.46 and
  BetterString 11.34: new version numbers, so that the installer puts 1.2b4's
  fixes in them over the same classes without those.

## 1.2b4 (2026-12-24, test build)

A review of the whole project (code, MUI 3/4/5 compatibility against real MUI
3.8 and MUI 5, leaks and crashes under test, speed and memory), and what it
found. The library is about 400 bytes larger than 1.2b3.

### Faster

- With pictures from MUI in the settings (`3:` and `4:` images) on an A1200:
  window open and close 584 -> 411 ms, uniconify 534 -> 345 ms, a program's
  first window 1,590 -> 850 ms. The pictures (24 at most) stay in memory until
  the last MUI program ends, and are found with one look at the disk each.
- A window's menus are made from their objects directly instead of with 438
  attribute calls. Default look on an A1200: window open and close 404 -> 375
  ms, uniconify 342 -> 311 ms.
- A button click allocates no memory any more. On a machine that has run for a
  while (memory in many pieces) that search made each click slower.
- A click in a list that allows several selected rows redraws the rows that
  changed, not the whole list.
- Balance needs no maths library: it works without
  mathieeedoubbas.library, and programs with one start without loading it.
- PNG pictures on planar screens are prepared without divisions per pixel.
- TextEditor makes its spelling window when it is first used, not for every
  object at every window opening. A Listtree takes 1 KB of memory at first, not
  16. The text of an Aboutbox is no longer built in quadratic time.

### Fixed: crashes and hangs

- MUI 4/5 programs: a notification to `MUIV_Notify_ParentParent` or
  `ParentParentParent`, and the fonts Gauge, Menu, Tab, Bubble and Huge.
- Opening a popup (`MUIM_Popstring_Open`) of a closed window or an iconified
  program hung it.
- Without memory: a window that scrolls because it does not fit the screen, a
  Scrollgroup, a grid's sizes, the file and font panels, a Boopsi gadget.
- Esc in a window that its program disposes on `MUIA_Window_CloseRequest`; a
  signal input handler that removes itself; a button that closes its window when
  pressed.
- Listtree: an entry whose text has "O[" in it ("VIDEO[1]").
- Settings program: an image of a kind dropped on a popup for another kind; a
  damaged theme file hung it at every start.
- Aboutbox on OS 3.1 (it called functions of OS 3.5's icon.library); NListview
  disposed right after it was filled; Busy with a size or number of 0; very
  narrow Register tabs; a font name of 200 or more characters in a damaged
  settings file; a picture file without planes.

### Fixed: installer and settings

- An update no longer stops, for good, when another program has replaced a
  file OpenMUI installed. Such a file is left alone, and the older file it once
  replaced is kept as `SYS:OpenMUI/Data/Backup/Kept-...`.
- The installer asks what to install before it removes the earlier version:
  Abort there changes nothing.
- "Use real MUI" is offered again after an update when the real library was in
  the first LIBS: drawer. Settings of Zune68 itself are left where they are.
- Cancel after Test kept only 15 characters of the list of programs with a MUI
  version of their own.
- `BehaveAs` written by hand as `3.8`, `4` or `5` is understood by the
  settings program too. Revert forgets an opened file. A program's own settings
  are not overwritten when there was no memory to read them.
- Windows stay where they are when the settings change (they went back to where
  they were when the program last quit).

### Compatibility

- MUI 3 programs: a String without `MUIA_String_MaxLen` holds 126 characters,
  as in MUI 3.8 (79 before).
- MUI 4/5 programs: `MUIA_Textinput_AcceptChars`, `RejectChars`,
  `AttachedList`, `AdvanceOnCR` and `RemainActive` work on a String.
  A program keeps the MUI version it asked for when memory runs short.
- List: `MUIA_List_AdjustHeight` gives MUI 3.8's height (it was four rows too
  much); `MUIA_List_Active` of an empty new list makes the first entry active;
  the columns are measured again after `MUIM_List_Clear`, and the rows in view
  when a window with a display hook opens again.
- Radio does not notify a value that is out of range or already set. Popstring
  toggles by default. `MUIA_Rectangle_HBar`/`VBar` FALSE makes no bar.
- Going back to a window does not activate an object that was left before.
- `MUIA_Background`, `MUIA_Application_DoubleStart`, `MUIA_Group_Horiz` and
  three List attributes answer as in MUI; `MUIM_Application_Save` returns TRUE.
- Dtpic loads a new name written into the same buffer; Bitmap takes a new
  bitmap while it shows a remapped one; Lamp has MUI 5's sizes.
- A picture that a program names with its device is looked for again each time;
  only the settings' missing pictures are remembered.
- The SDK has MUI 4/5's names of List's attributes and of Mccprefs' methods.

### Removed

- LoginWindow, PrefsEditor, SystemPrefsWindow and Graph (and, in this build
  only, IconImage): classes of AROS that no MUI program uses (46 KB).

## 1.2b3 (2026-12-24, test build)

### Fixed

- Installer: no page runs behind the buttons any more. The last pages (what was
  installed, and the details) counted lines, not the rows they wrap to; now
  every list is divided into pages by its rows. The page after installing says
  first what to do next; the counts follow with the details, one row for each
  class.

## 1.2b1 (2026-12-24, test build)

### Faster

- Rounded frames, and with them the Up Rough themes, are drawn up to four times
  as fast, with the same pixels: a plain background is filled directly instead
  of through a clip region, and the corners no longer draw pixels twice. With
  Up Rough Dark on an A1200: full redraw 646 -> 153 ms, button click 69 -> 21 ms,
  window open and close 1,086 -> 456 ms (default look: 134, 16 and 403 ms).
- A font of the settings that is not installed is looked for on disk once per
  window, not once for every font setting that names it (the Up Rough themes
  name Inter in seven).
- A window with a filled list opens faster the first time: the rows' widths
  were measured on a drawing area made anew for each row, now on one for all.
  With 200 rows on an A1200: 520 -> 460 ms (MUI 3.8: 542). Later opens are as
  before.
- Big list inserts: a row that cannot be the widest is no longer measured
  (fixed-width fonts), and each text is read with one compare per character.
  1,000 rows on an A1200: 250 -> 210 ms (MUI 3.8: 6,647).
- Pictures the settings name that are not there (settings imported from an
  uninstalled MUI name `default_OS3/...`) are looked for once, not in up to
  eight places again for every image of every window opened. New ones are found
  once a program starts or the settings change. With such settings on an A1200:
  window open and close 1,006 -> 482 ms, popup 290 -> 145 ms. In
  `Zpicture.mui` (384 bytes larger); programs without pictures do not load it.
- MUI's picture files for arrows, check marks and the like (`3:` and `4:`
  images, for example `default_OS3/ArrowUp_framed.mf0`) are read by OpenMUI
  itself instead of through datatypes, which took a tenth of a second or more
  for each, at every window opening. With imported settings that use nine of
  them on an A1200: window open and close 2,747 -> 587 ms, uniconify 2,649 ->
  527 ms; on a real A1200 with Emu68: 414 -> 163 and 388 -> 140 ms.
  `Zpicture.mui` is 2.3 KB larger; programs without pictures do not
  load it.
- On a real A1200 with Emu68 (OS 3.2, Up Rough Dark): button click 4.6 -> 3.6
  ms, window open and close 161 -> 144 ms, full redraw 75 -> 66 ms.

### Pictures as MUI draws them

- The colour numbers in those picture files mean MUI's pens (shine, shadow,
  text, fill...), as in MUI 3.8 and 5: arrows and check marks now follow your
  pen settings. OpenMUI drew the file's own colours, on a 4-colour screen as a
  checkerboard, and on OS 3.1 without transparency. All 234 such files that
  come with MUI 5 now give MUI 3.8's pixels when its pens are the same.

### Windows larger than the screen

- A window of a MUI 3 program that does not fit the screen even with the
  smallest fonts and spacing now opens with scrollbars in its border, with the
  fonts of the settings, as MUI 4/5 programs' windows do. Before, like in MUI
  3.8, it did not open, and many programs then quit: Ultimate64 Control and
  NFS-GUI did with Up Rough Dark on a 640x256 screen, AmiPG with the default look. A window that does fit in
  one of the smaller stages opens as before.

## 1.1 (2026-12-23)

1.1b6 with the fixes of a last review, UP-MCC 5.1.6, and one archive again.
For everything new since 1.0, read 1.1b1 to 1.1b6 below.

### One archive, with options

- OpenMUI comes as one archive again: OpenMUI Extras (UP-MCC and the Up
  Rough themes, its own archive since 03.12.2026) is in its Extras drawer,
  and the one installer offers it. One question after the look at the
  system: bundled MUI classes (without them only Rawimage.mcc, which the
  preferences program uses), translations, UP-MCC classes, Up Rough themes;
  all chosen unless ticked off (Novice takes them all). UP-MCC and the themes keep their own
  record, SYS:OpenMUI/Extras/Data, as OpenMUI Extras did: "Use real MUI"
  leaves them in place (UP-MCC works with a real MUI), and Uninstall
  (OpenMUISwitch 1.5) now removes them with OpenMUI. An installed OpenMUI
  Extras is removed first, like an earlier OpenMUI. Tested on FS-UAE: OS
  3.2 + MUI 5 with Installer 47.19 (all options; without UP-MCC; an update
  over 1.1 and OpenMUI Extras of 2026-12-22) and OS 3.1 + MUI 3.8 with
  Installer 43.3; "Use real MUI", a reboot and UP-MCC's classes made on
  MUI 3.8; Uninstall leaves the system as before, file for file.

### Fixed

- OpenMUISwitch took MUI 5's own muimaster.library for OpenMUI's (its
  symbols `_OpenMUILibrary` and `_OpenMUICatalog` have the name in them):
  on a system with MUI 5, "Use real MUI" said there was no real MUI. It now
  looks for "OpenMUI" as a word of its own.
- Uninstall from a Shell said "Kept SYS:OpenMUI: other files are in it."
  just before it removed that drawer (its record says SYS:, the drawer it
  runs from Workbench:); drawers are now compared by their full names.

- Numeric, Slider: a set that gives a Value and then a Min or Max that
  moves it again (`MUIA_Numeric_Value, 50, MUIA_Numeric_Max, 40`) now
  notifies the moved value too: 50, then 40; it notified only 50, while
  `get` said 40. MUI 3.8 sends both, 40 first (emulated, OS 3.1).
- muiscreen.library: `MUIS_ClosePubScreen` with a name longer than its
  screens' names can be (31 characters) returns FALSE. It closed the
  screen whose name was the same in its first 31 characters.
- The Test, Revert, Save, Use and Cancel buttons of the PrefsWindow class
  and the Ok button of Aboutbox are in the Tab chain again (they lost it
  when the buttons of `MUI_MakeObject` stopped being in it, as on MUI 3.8).
- The archive's `Source.tar.gz` builds: it has `VERSION`, `README.md`,
  `CHANGELOG.md` and `docs/` now, which the build reads.
- The installer's icon says OpenMUI (it named its log `Install-Zune68.log`),
  and the installer says 22 languages, the number of catalogs it has.
- The readmes: the Up Rough themes are installed over older copies (kept
  in the backup), not only where there is none, and removing OpenMUI's
  settings removes them too; OpenMUISwitch goes to SYS:OpenMUI/Data.

### Changed

- Extras: the eleven UP-MCC classes, UP-MCC.mcp and up-mcc.library are
  from the UP-MCC 5.1.6 release. UP-Field hides the password in secret
  mode; 1.0 showed it. UP-Text without MUIA_Text_SetMax is no longer 0
  pixels wide when its text is set before the window opens (spotUP).
  UP-MCC.mcp is version 11 now, so its "UP-MCC" page shows in OpenMUI's
  settings (and real MUI's); the 1.0 page hung, this one opens. Its
  Cancel undoes the changes, and a theme change recolours open windows
  fully. Headings are no longer drawn stretched or narrow. The wheel
  scrolls an UP-List away from its active row. On MUI 5 a window with an
  UP-Field that is not active gets Esc and Tab again. Icons follow the
  size of the font, text on blue buttons is white, centred TrueType text
  is in the middle, and a disabled UP-Text is dimmed. A checked UP-Button
  with the Toggle role shows its checkmark or its caption. An active
  UP-List or UP-Field has no white line around it, and UP-Balance no
  frame. On MUI 5, disabled classes show only their own grey look (tested
  on OpenMUI and on MUI 5.0-20210831, emulated). UP-Slider can show tick
  marks, for example chapters on a seek bar (tested on the host only).

## 1.1b6 (2026-12-18, test build)

### Smaller

The library is 229,540 bytes stripped (1.1b5: 236,844). Each part moved out is loaded the first
time a program uses it; a program that never does pays nothing for it.

- Radio and Aboutmui are class files (`Radio.mui`, `Aboutmui.mui`):
  -2,880 bytes. A program with radio buttons loads Radio.mui (4.5 KB) at
  its first one.
- Cycle's popup is a module (`Zcycle.mui`), loaded the first time a popup
  opens: -3,068 bytes. A Cycle object is 224 bytes instead of 272: the
  popup's state is a block made while it is open, and the click is a
  plain notify instead of a hook in every object. Popups are drawn
  exactly as before (stock, rounded, rounded with MUI 4 art).
- Bubble help is a module (`Zbubble.mui`), loaded with the first bubble:
  -1,048 bytes.
- The window border scrollers (`MUIA_Window_UseRightBorderScroller`,
  `MUIA_Window_UseBottomBorderScroller`, MUI 5's scrollable too-large
  window) are made by the title gadget module (`Zwintitle.mui`): -796
  bytes. They look and scroll exactly as before.
- The settings' number defaults take 72 bytes less.
- The key binding cache (960 bytes) and the image template table (384)
  are made by the first program that needs them, not carried in the
  library: the library in memory with no program running is 1.2 KB
  smaller (it stays in memory after the last program quits until memory
  is short).
- Group's own data is 28 bytes instead of 36, in every group, list,
  listview and scrollbar: a layout hook is kept in the group's extra block
  (made only for the few groups that have one), and the weight sum is
  counted in the layout's own walk over the children.
- Memory on the emulated A1200 with everything in 1.1b6 so far (MUI-Demo,
  `tests/lean/scripts/m.sh`): the library loaded with no program 242,296
  bytes (1.1b5: 250,504; MUI 3.8: 238,520), the first MUI-Demo 423,256
  (428,672; MUI 3.8: 460,808), each further copy 186,080 (187,584; MUI
  3.8: 210-218 KB).

Per object (the 1.1b5 audit's memory items 58-60, 62 and 64): an
object's block is its data + 12 bytes rounded up to 8, and each cut below
crosses a step. MUI-Demo takes 1,056 bytes less per copy (186,528, was
187,584; the first 427,856, was 428,896). The library is 20 bytes larger
(237,088 stripped), Zwintitle.mui 76 bytes. No stack frame on a hot path
grows (`-fstack-usage`); MUI's demos give the same pixels.

- Numeric's Stringify buffer is 32 bytes, the size MUI 3.8's has (measured:
  there a 33rd character overwrites the field after it). A result is cut
  at 31 characters (was 48) and is still the object's own until the next
  Stringify on it. Numeric 98 -> 80 bytes, -16 per Numeric, Knob,
  Levelmeter and Numericbutton.
- Slider's knob geometry is kept in WORDs (screen coordinates): 76 -> 60,
  with Numeric's -40 per Slider (328 -> 288 bytes).
- Prop works its minimum, default and maximum sizes out from its direction
  (and the bitmap background's thickness) instead of keeping six of them;
  its gadget ID is a UWORD. 72 -> 60 bytes, -16 per Prop, so per List,
  Listview and Scrollbar. Its AskMinMax frame 24 -> 20 bytes.
- String keeps its double and triple click count in its flags and the
  number of visible characters in a UWORD: 96 -> 92, -8 per String.
- Text keeps MUIA_Text_Copy, its redraw request and whether its text is
  plain in flag bits instead of two bytes and a pointer: 34 -> 28, -8 per
  Text. Its setters share one redraw call (OM_SET's frame 76 -> 68).
- A window's render info no longer carries a RastPort for the back buffer
  (`MUICFG_Window_Buffered`; Zwintitle.mui allocates it with the buffer)
  nor the 16 custom frame slots (allocated when a custom frame loads):
  the part made at a window's first opening is 104 bytes, was 260, -152
  per window ever opened.

Looked at and left in the library, with the reason: the drive and tape
images (YAM, SimpleMail, AmIRC, MUI-Demo and others show them: in a
module nearly every program loaded it, measured 2026-11-17), virtual
groups (every Scrollgroup), the settings writer (every program writes its
window positions when it quits).

### Fixed

The freezes and crashes the 1.1b5 audit found (`docs/lean/audit-2026-12-18.md`,
items 1-9). Together the library is 224 bytes larger (237,068 stripped) and
Zpng.mui 64 bytes. `tests/native/auditfix.c` checks items 1, 2 and 6-8 on
a live window: on Amiberry all 13 checks fail with 1.1b5 and pass here.

- An empty object (an empty `Label("")`, a weight-0 Rectangle, a Text
  holding "") under a pen or colour background, or one that is disabled,
  no longer asks OS 3.1 to fill a rectangle of width 0, which can freeze
  the machine.
- Notifications with `MUIV_TriggerValue` get the resulting value when the
  keyboard or a program moves by a step: the row for List_Active after
  Down or Page Down (was -5 or -7), the entry for Cycle_Active Next/Prev,
  the page for Group_ActivePage Next/Prev/First/Last, the object for
  Window_ActiveObject Next/Prev. A notify on a fixed row now fires from
  the keyboard too.
- The hover look of one program's buttons can no longer be taken over and
  redrawn by another program's task (a shared list was searched by window
  and matched any record without an object).
- muiscreen.library: a public screen name over 31 characters no longer
  overruns the caller's stack in MUIS_OpenPubScreen/MUIS_ClosePubScreen,
  and a damaged PublicScreens file's names end inside their fields.
- A help bubble is deleted when its object leaves the window (a GUI
  rebuilt while a bubble shows); the next mouse move used freed memory.
- `MUI_Request()`: a button in another window whose ReturnID was 1, 2, ...
  answered the requester without it being shown. The requester now uses
  ReturnIDs of its own, and other ReturnIDs arriving while it is open
  (Quit among them) are queued again for the program instead of lost.
  The application is still not put to sleep meanwhile; whether MUI 3.8
  does is untested.
- Popstring answers `get()` for Button, Toggle, OpenHook and CloseHook,
  Popasl for Type, StartHook and StopHook. The caller's storage was left
  unwritten (Popobject already answered).
- A window reopened after the program disposed its last active object no
  longer reads the freed object.
- Zpng.mui: a PNG theme picture shared by several programs is remapped by
  one program at a time, and its copies for other background pens are no
  longer freed while another program may draw from them; a picture on
  more than four different background pens draws the last copy made.

The same audit's lower-severity items (10-33), each settled against MUI 3.8
on a1200-31-mui38 where it is a question of behaviour. The library grows
276 bytes (237,344 stripped); Zpropknob.mui and Zdragdrop.mui 36 bytes
each, Zapp.mui, Popasl.mui and Imageadjust.mui are smaller.
`tests/native/auditfix2.c` checks 10, 12, 13, 28, 29, 31, 32 and 33: 1.1b5
fails 18 of its 22 checks, this version none, MUI 3.8 only the two that
read #13's menu item back (it keeps the raw label and splits it when it
builds the menu). No frame on a common path grows (`-fstack-usage`); a
menu pick's own grows 16 bytes.

- Menus: when several items are picked at once (shift or a second mouse
  button while dragging), every one of them is handled, as MUI 3.8 does;
  only the first was.
- The Help key on a menu item sets `MUIA_Application_MenuHelp` to its
  user data, as on MUI 3.8 (the windows open with menu help); it was
  never set and `get()` failed. `get()` on `MUIA_Window_MenuAction`
  answers 0, as MUI 3.8 does, instead of leaving the storage unwritten.
- `MUIO_MenustripNM` with `MUIO_MenustripNM_CommandKeyCheck`: an item
  "O\0Open" gets the shortcut O and the title "Open" (it got "Open" as its
  shortcut). As on MUI 3.8, only an item without its own `nm_CommKey`.
- A Min or Max that moves a Numeric's value (Slider, Knob, ...) now
  notifies the new value, as MUI 3.8 does, even after an nnset; the
  program's notification never heard of it.
- `MUIM_Prop_Increase` on a scroller showing more than it holds no longer
  notifies a negative First (the value kept was 0).
- `MUIM_Dataspace_Merge` adds the other dataspace's items and returns
  their number; it did nothing.
- `MUI_MakeObject()`'s buttons and cycle gadgets are no longer in the Tab
  cycle chain by themselves: on MUI 3.8 (and 5) no `MUIO_` object is, and
  a program adds the ones it wants with `MUIA_CycleChain`. `MUI_Request()`'s
  buttons stay in it, as on MUI 3.8, and so do the buttons of OpenMUI's
  own settings, PSI and image editor.
- `MUIM_Application_InputBuffered` calls every signal input handler, its
  signal there or not, as MUI 3.8 does; since 1.1b5 it called only those
  whose signal had arrived, unless no signal at all was pending.
- `MUIA_Popasl_Active` is no longer notified when the requester closes:
  MUI 3.8 notifies it neither way (a lone FALSE could wake a sleep someone
  else started).
- The settings' public screen is used when it is open even without the
  application module (Zapp.mui); the module only opens it from its
  description. The "Frontmost" screen is read before the public screen
  list is locked, not inside that lock.
- A theme's custom scrollbar knob ignores clicks while it is hidden (a
  Listview on another Register page) or disabled, and its background
  pattern lines up with the area around it instead of being shifted and
  drawn twice.
- A ghosted drag image on a screen with wider bitmap rows (an AGA screen
  that is not interleaved, RTG up to 8 bits) is masked with rows of its own
  width: it was striped and the mask read past its end.
- Zpng.mui: a PNG claiming a bit depth of 0 is refused instead of read one
  byte past its buffer.
- Prefs: the theme list in saved settings is read no further than its
  record, so a damaged settings file cannot make the editor read past it.
- PSI: an edit window's OK and Cancel act on the screen it shows after a
  screen above it in the list was deleted (they acted on another entry or
  none, and the window could not be closed).

### Faster

The speed items of the 1.1b5 audit (34-37 and 39-41; 38 is Group's, 42
and 43 were left, see the audit). The library is 132 bytes smaller
(236,936 stripped); no stack frame grew; the 27 demo windows are pixel for
pixel as before.

- Scrolling a list with the cursor row in view no longer draws that row
  again when its highlight is a plain pen (the default cursor): the scroll
  has already moved it. A line step with the cursor in view takes 14.6 ms
  instead of 16.5 on the A1200, 40.8 instead of 48.1 on the A600, as fast
  as without a cursor. A patterned highlight (the default for selected
  rows), a MUI 4 cursor picture or a drop mark still draw the row again.
- A list's scroll step makes no 32-bit multiplications or divisions
  (library calls on the 68000) and fills its background without the
  method dispatch through three classes when no subclass could take it.
- A Text that changes its contents sets the draw mode once less, a thick
  frame sets the pen three times less (6 SetAPen less per full redraw of
  opbench's window), and ending Quiet on a list reads its scroller values
  without two OM_GETs. Each is within the noise of opbench alone.
- A menu pick reads the application and the item's UserData from the
  objects instead of two GetAttr; MUI 3.8 makes no GetAttr there either
  (`tests/native/syscount.h`), so a subclass that answers UserData itself
  is read the same way as there.

## 1.1b5 (2026-12-18)

The first public release since 1.0: 1.1b4 was tagged but never published,
so its changes (below) reach users with this one. New here: most of a
MorphOS MUI 4 theme's look (font colours, frame tints, background
modifiers, register, list cursor, menu and cycle popup art), PNG theme
pictures without png.datatype, readable pens on a dark screen and the Up
Rough Lowres themes. Each of these lives in a module that a program with
MUI 3 settings never loads. The library file is 236,844 bytes stripped
(1.1b4: 234,348).

### Added

- Up Rough Dark Lowres and Up Rough Light Lowres: the Up Rough themes in
  topaz 8 with tighter spacing, for native AGA and ECS screens (spotUP, #16).
- Settings items for MUI 4's modifiers (font colours, frame tints,
  background brightness): the preferences program keeps them when it
  converts a MorphOS theme instead of dropping them. Only the font colours
  are drawn so far (next item).
  The library notes, per program, whether its settings have any; MUI 3
  settings files cost one lookup per item when the settings are built. The
  library is 180 bytes larger (spotUP, #21).
- The Custom scrollbar type draws the theme's knob image and frame. The code
  is in Zpropknob.mui; programs without it pay nothing, and the library is
  292 bytes larger (spotUP, #23).
- MUI 4 font colours: a theme the settings program converted from MUI 4
  draws the text of the six font presets that have a colour (Normal, List,
  Tiny, Fixed, Title, Big) in that colour (Text, Cycle, List and the other
  classes that draw text through the library's text engine, and the
  Numericbutton's value); the Button font's colour is not drawn yet. The
  pens are obtained once per window. The code is in a module of its own
  (`Zmui4draw.mui`), loaded only by a program whose settings have such a
  colour; without it text keeps the normal colour. Programs with MUI 3
  settings pay one flag test per text drawn and no stack; the library is
  256 bytes larger (spotUP, #24).
- PNG theme pictures (frames, backgrounds, MUI 4 skin pictures) are decoded
  by OpenMUI itself, with their real transparency, and remapped and dithered
  onto the pens of palette screens; soft edges are blended onto the colour
  under them. They show without png.datatype too (the file's signature is
  read when no datatype knows it). The code is in `Zpicture.mui` and the new
  `Zpng.mui`, loaded only for a PNG picture; programs without one pay one
  flag test per image shown. The library is 20 bytes larger (spotUP, #13).
- Readable default pens on a dark screen palette: when the screen's
  Background is darker than 0x3a in every gun, the default pens that borrow
  the screen's colours are lifted (window background, button face, Shine,
  Shadow, keeping the hue) and selected list text takes FILLTEXTPEN. The
  code is in `Zdarkpens.mui`, loaded only on such a screen; other screens
  are drawn exactly as before. The library is 512 bytes larger (spotUP, #25).
- MUI 4 frame tints and background modifiers: a converted MUI 4 theme
  draws each of the twelve frames that has a tint in that colour, at its
  opacity over the window background (opacity 0 hides the frame), fills a
  colour background that has a brightness that many percent brighter than
  the window background, and centres a background picture marked centred
  instead of tiling it. The code is in `Zmui4draw.mui`, next to the font
  colours. Programs with MUI 3 settings pay one flag test per frame and
  background drawn and no stack; the library is 288 bytes larger
  (spotUP, #26).
- MUI 4 register and list cursor pictures: a converted MUI 4 theme draws
  its picture for the register page, for each register tab (the active
  tab in the picture's second state) and round the list's active row. The
  code is in `Zmui4draw.mui`. Programs with MUI 3 settings pay one flag
  test per tab, page and cursor drawn and no stack; the library is 200
  bytes larger (spotUP, #27).
- MUI 4 menu art: a program that carries MUI 4 settings draws its
  menus with the theme's menu background, its highlighted-entry
  picture and its picture frame. Zmui4draw.mui draws them, loaded only
  for such a program; every other menu is drawn as before; the
  library is 40 bytes larger (spotUP, #28).
- MUI 4 menu art on the cycle popup: a program that carries MUI 4
  settings draws its cycle popup with the theme's menu background,
  picture frame and highlighted-entry background, through
  Zmui4draw.mui; the highlighted entry's text is drawn in the screen's
  FILLTEXTPEN, as a highlighted menu item is. Programs with MUI 3
  settings pay one flag test per popup opened, one pointer test per
  popup and entry drawn, 4 bytes per Cycle object and no stack; the
  library is 452 bytes larger (spotUP, #29).

### Changed

- Up Rough themes: readable group titles, visible field edges, framed
  groups, register and pages in the paper colour (Dark no longer shows empty
  outlines), button faces a visible step apart, roomier groups (spotUP, #16).
- The Extras installer replaces the bundled themes on an update (the older
  copy goes to Data/Backup, Uninstall puts it back) and installs the themes
  as first released in `ENVARC:OpenMUI/Themes/Old` (spotUP, #17).
- Preferences: an updated theme reaches settings saved with an older version
  of it. Save remembers which values it laid under (setting 0x518), so they
  are replaced, not kept as if you had set them; older settings are matched
  against the first-release themes in Themes/Old (spotUP, #18).
- Preferences: the category icons follow a dark theme instead of showing as
  light blocks (spotUP, #19).
- Extras: UP-Cycle, UP-List, UP-Scroller and up-mcc.library are up-mcc 4.0:
  cycles keep the UP look with the stock `MUIA_Cycle_Entries` and
  `MUIA_Cycle_Active`, and the UP look is no longer forced after a Stock save
  (spotUP, #20).
- Picture frames of PNG themes look different on palette screens: their
  transparent pixels are now left out (png.datatype 44.6 reports none, so
  they were drawn solid). MorphOS themes such as FlatPapillon give smaller
  windows (spotUP, #13).

### Fixed

- RGB backgrounds on true-colour screens are filled in their exact colour.
  With no free pens left they came out in the nearest shared pen's colour
  (`#123456` as `#31354d`); MUI 3.8 draws them exact. Palette screens are
  unchanged. The library is 156 bytes larger (spotUP, #22).
- A cycle popup or numericbutton popup with a rounded frame no longer
  shows a 1 pixel ring of the screen below inside its border: the
  background, or a MUI 4 theme's menu art, now goes under the whole frame
  as Area draws it, and the corners outside the arc stay as before
  (spotUP, #30). The fill is in the round frame module (Zframes.mui);
  popups with other frames draw as before. The library is 84 bytes
  larger.

## 1.1b4 (2026-12-08, tagged, not published)

Public screens (muiscreen.library and PSI), themes, MUI 5's Title tabs and
`MUIA_FrameDynamic`, the middle-button drag, OpenMUI Extras in an archive of
its own, the second round of the audit's fixes and three window sizes now
as on MUI 3.8. The library file is 234,348 bytes stripped (1.1b3: 233,372).

### Added

- Public screens: OpenMUI's own `muiscreen.library` (Libs/, for AmigaOS 3,
  MUI 3.8's function table and file format) and PSI, the public screen
  inspector the settings' *Call Inspector* starts (SYS:Prefs/PSI): a list
  of screen descriptions to make, copy, edit, open, close and jump to, and
  MUI's PSI's command line (`PSI NAME OPEN|CLOSE`). A public screen named in
  the settings that is not open is now opened from its description, as on
  MUI 3.8, and closes again when its last window leaves; *«Frontmost»* is
  the frontmost public screen. Programs that do not use it pay nothing: the
  code is in the application module, loaded only when the settings name a
  screen; the library is 52 bytes larger. The installer keeps a real MUI's
  own `muiscreen.library`.
- MUI 5's Title class: white inactive tabs and the frame round the pages
  (Title.mui only).
- Translations of the settings program's 21 newer texts in its 18 other
  languages (written by Claude, not by native speakers: corrections are
  welcome).

- A background for buttons under the pointer (Buttons page, *Background
  under the pointer*, off by default; setting 0x517; spotUP's idea). The
  code is in Zwintitle.mui, loaded only when it is set; off, programs pay
  one test per mouse move and the library is 132 bytes larger. List rows
  do not get it: that would cost every list's drawing.
- The keyboard focus outline follows rounded (type B) frames' corners
  (spotUP's idea). The drawing is in the round frame module, asked only
  once a rounded frame was drawn; the library is 80 bytes larger.

- Themes (System page; spotUP's idea): a settings file in
  `ENVARC:OpenMUI/Themes`, OpenMUI's own or a MorphOS MUI 4 one, laid under
  your own global settings when you Save, Use or Test. MorphOS MUI 4 values
  are converted then: gradients, frames without their tint, fonts without
  their colour; what OpenMUI cannot draw is left out. All of it is in the
  preferences program: the library is unchanged, and programs pay nothing.
- MorphOS themes' picture frames (`:02264:FlatPapillon/Button.png`, MUI 4/5's
  frames cut from a picture of three squares): the preferences program makes
  each picture one of the 16 custom frames (from the 16th down), looked for
  in `LIBS:OpenMUI/Images/frames/`; the picture module draws them as MorphOS
  3.21 does (compared in QEMU with test pictures): cropped to what is not
  transparent, as thick as the frame reaches in along each side's middle,
  with their opacity (`VIS=`), the object's background under the whole
  frame and clipped to its inside (the third square). Graphics card screens
  only. The library is unchanged; the picture module is 1500 bytes larger,
  the frame module 330.
- Two themes, Up Rough Dark and Up Rough Light (spotUP's, from UP-MCC's
  Dark and Light themes, PR #9), in OpenMUI Extras: its installer puts them
  into `ENVARC:OpenMUI/Themes` where you have no file of that name, so they
  show in the Theme cycle. None is chosen. They name the Inter font; without
  an `Inter.font` the screen font is used.

- MUI 5's `MUIA_FrameDynamic`: an object shows its frame only while the
  pointer is over it (toolbar buttons). The hover is in the title gadget
  module with the hover background; a window has it looked for only when
  an object of it has the attribute. The library is 92 bytes larger.
- The middle-button drag and the drag look of the Navigation page are
  honoured: with *Middle button* on (MUI 3.8's default is off), the middle
  button, with the qualifier if one is set, starts a drag of a draggable
  object at once and its release drops; a drag image is drawn ghosted
  (every other pixel) over a box that takes the drop, outside one, always
  or never, as set (default: over a box). The code is in the drag and drop
  module; the library is not larger for it.

### Changed

- A running program follows the global settings when they change (*Use*
  or *Save* in the settings program, a theme picked), as it already did for
  its own settings; its own settings still lie over them (spotUP, #11).
- In a program that gets MUI 3.8, a String no longer keeps the right
  button from a window's menus: MUI 3.8's String has no menu of its own.
  OpenMUI's edit menu (Cut, Copy, Paste) opens where the window has no
  menus, and in programs that get MUI 4 or 5 as before.
- **OpenMUI Extras**: Spot's UP-MCC (its classes, `up-mcc.library`, the
  Inter font and its themes, 1.3 MB installed, 42% of OpenMUI's install)
  and the themes moved out of OpenMUI into an archive of their own,
  `OpenMUI-Extras-<version>-<date>-amigaos3-m68k.lha`, with its own
  installer (`dist/Install-Extras`, sharing `dist/Install`'s procedures).
  It keeps its own record in `SYS:OpenMUI/Extras/Data`: OpenMUI's updates,
  *Use real MUI* and *Uninstall* leave it alone, and running its installer
  again removes it. OpenMUI's installer (2.8) no longer installs them; an
  update from 1.0 takes UP-MCC away with the earlier installation and says
  that OpenMUI Extras brings it back. The theme support itself stays in the
  preferences program. The release builds both archives and the Aminet
  workflow uploads OpenMUI Extras as its own pair.

### Fixed

- A program whose settings changed while a window with a popup (Popobject,
  Poppen, Popimage, Popframe) was open could crash the machine: closing
  that window disposed the popup's window, which the close loop was about
  to step to (spotUP, #12).
- A frame setting the library cannot read (a MUI 4 picture frame in
  imported settings) gave buttons, lists and strings no frame at all; they
  get the default frame (spotUP, #10).
- The SDK's `muiscreen.library` headers (fd, sfd, protos, pragmas) listed
  the functions in AROS's order, not MUI's: a program built with them
  called the wrong functions on MUI 3.8's library. The settings program's
  public screen list was one.
- A group's default size counts a child of weight 0 at its default, as MUI
  3.8 does, in vertical groups and grids too (TinyMeterPrefs opens at MUI
  3.8's height, 553x500).
- A framed list's title is a frame title (the frame line through it,
  centred over the entries), as on MUI 3.8, not a row above the frame
  (NFS-GUI's event log).
- A window with a right border scroller is a pixel wider than its contents
  and borders, as on MUI 3.8, and a Scrollgroup in the window border that
  does not scroll horizontally keeps its contents' minimum width (the
  HTMLtext demo opens at MUI 3.8's size).

- A gradient window background (`MUII_WindowBack`) is drawn as a gradient
  across the window's inside, as MUI 5 draws it; it was the start colour
  only. A gradient drawn beside the object it was made for no longer shows
  bands of wrong colours (MorphOS's Ghost theme, whose colours fall from top
  to bottom). The library is 8 bytes smaller; the gradient module 100 larger.
- MorphOS themes' gradients run the way MorphOS draws them: the digit after
  `7:` is the direction (0 left to right, 1 top to bottom), the trailing `H`
  or `V` changes nothing; gradients with 32-bit colours (MorphOS's own
  themes) are no longer left out.

- Windows can be drawn off screen first and shown in one go (Windows page,
  *Buffered*, experimental, off by default; setting id 0x515, OpenMUI's
  own; spotUP's idea). No flicker in lists, gauges and groups, for a bitmap
  of the screen's size per open window (chip RAM on a native screen: 40 KB
  on a 640x256x2 Workbench). It also covers the list flicker #4's per-row
  fill was for. The code that makes the buffer is in Zwintitle.mui and
  loaded only when the setting is on; off, the library is 408 bytes larger
  (233,780 stripped), no stack frame grows and opbench is unchanged. With
  it on, the MUI demos, NList, NListtree, TextEditor, TheBar, UP-Demo and
  YAM 2.5/2.9 look the same as with it off (Amiberry).

- The rest of the 2026-11-27 code audit's bugs (second round, Amiberry
  checks with `tests/lean/audit2probe.c` against the earlier library):
  a `RowGroup(1)` given a second child put it below the first; a page
  group's `MUIA_Group_ActivePage` given before its children was reset to
  0; Numeric's Increase and Decrease wrapped at the LONG limits (Page Down
  near the top gave Min); `MUIM_List_Compare` sent to a Listview answered
  0; a window closed while asleep opened again awake to the eye but deaf;
  Paste into a String ignored Accept, Reject and Integer; a Slider whose
  range grew kept its narrow knob; a list row did not get lower again with
  a smaller font; an application disposed from inside its own input loop
  wrote into freed memory and lost 8 KB; a Workbench message for a window
  already disposed went to freed memory; iconifying with no way back (no
  icon, no menu item, no commodity) made the program invisible; frame
  pictures on a palette screen showed the file's pen numbers;
  `MUIM_Menustrip_Popup` polled 50 times a second while open. Several
  smaller ones and dead code with them (details in
  docs/lean/audit-2026-11-27.md). A MUI pen on the Special page goes back
  to the screen's pen from its context menu. The library is 84 bytes
  smaller; MUI's demos give the same pixels and memory figures as before.

## 1.1b3 (2026-12-01)

spotUP's pull requests #2-#4, taken where they keep OpenMUI as fast, small
and compatible as it was; the parts of #4 that would not are left out (see
below). Checked on Amiberry: the MUI demo windows (all but Layout, which
places its buttons at random) and an update probe (gauges, a text and a
list changed, then fully redrawn) pixel-identical to 1.1b2. The library file
is 233,372 bytes stripped (1.1b2: 232,844).

1.1 was set on 2026-11-28 (1.1b1, 1.1b2 and the SDK fix below) but not
released: bugs found after it went into these betas instead, and the
release will be 1.1 when they are done. UP-MCC stays at Spot's 1.0 release
(its page stays hidden in the preferences until a UP-MCC.mcp of version 11
is released).

### Added

- The rounded frame (type B) can have its own outline colour: settings id
  0x514, a pen spec, OpenMUI's own (spotUP). Unset, the outline stays half
  shadow, which on the stock four-colour Workbench is the background grey,
  so the outline could not be seen there. Set only in the settings file for
  now; the preferences have no gadget for it yet. Zframes.mui must come
  with this library (the installer installs both).

### Changed

- A gauge whose value changes repaints only the span its bar grew or
  shrank by, not its background and whole bar: a running gauge no longer
  flickers (spotUP). Gauges with an info text redraw as before.
- A text whose contents change is drawn over its background pen without
  being wiped first: a changing status line no longer flickers (spotUP).
  Plain texts that fit, over a one-pen background; others as before.

### Fixed

- SDK: `struct MUIP_Pendisplay_SetRGB` names its fields `red`, `green` and
  `blue`, as MUI's own SDK does (Zune said `r`, `g`, `b`), so source written
  for MUI compiles against OpenMUI's `mui.h`. Same layout; the library is
  unchanged.
- Balance: in outline mode (no live relayout) the separator is redrawn
  while dragging; it called a method ID of 1 instead (spotUP).
- The class files are named right when built with BSD/macOS tools (awk
  instead of GNU sed's `\U`; spotUP).

### Not taken from #4

- Drawing each list row's background just before the row, instead of the
  whole area first: list scroll page 39.5 -> 47.2 ms, list insert 100
  61.5 -> 69.1 ms, full redraw +7% (opbench, cycle-exact A1200).
- The window back buffer (setting 0x515): a screen-size bitmap per open
  window (40 KB of chip RAM on 640x256x2, 320 KB on 640x512x8), a blit
  after every redraw, 960 bytes and larger stack frames in every Prop,
  Boopsi and Area draw even when off, and classes that draw outside
  MUIM_Draw would not show with it on.

## 1.1b2 (2026-11-28)

The fixes from a full code audit (2026-11-27, `docs/lean/audit-2026-11-27.md`),
one commit each; most checked on Amiberry against 1.1b1 and MUI 3.8 / MUI 5.
The library file is 232,844 bytes stripped (1.1b1: 232,180).

### Added

- The MUI pens (shine, half shine, background, half shadow, shadow, text,
  fill, mark) can be set in the settings, Special page (spotUP). Unset, each
  is the screen's pen as before; set, a dark theme on a plain Workbench
  screen no longer draws black text. OpenMUI's own setting ids 0x50c-0x513;
  MUI 3.8 has none there.

### Changed

- Installer: a class of the same version left by an earlier OpenMUI or Zune68
  is now updated (the old file goes to the backup). Before, it was kept as
  the user's own, so older builds stayed. Same-version classes from anyone
  else are still kept. OpenMUISwitch 1.4.
- A list no longer measures all its rows again after every key or mouse
  event in its window: a relayout of a 200-row list measures the 13 shown
  rows, as MUI 3.8 (was all 213 after one event).
- Slider and Numericbutton measure their widest value once instead of every
  value of their range: a window with a Numericbutton of a wide range
  (up to -2e9..2e9) now opens (1.1b1 never opened it). Their minimum widths
  are MUI 3.8's.
- Setting `MUIA_Menuitem_Checked` to the state it already has rebuilds no
  menus (2,000 sets: under one tick, were 18).
- The class cache has 64 slots and a hash that tells List/Listview,
  Menu/Menuitem/Menustrip and the Scroll classes apart.
- Context menus: mouse moves are listened to only while a menu is open, and
  the object tree is searched for one only where there are some.
- Rounded frames build their clip and fill in spans, not a pixel at a time.
- Dtpic makes state copies only of true-colour pictures: a shown 320x200x5
  picture takes 80,000 bytes of chip RAM, was 160,000.
- Pixmap's pen map is 512 bytes smaller per object; Keyadjust's and
  Fontpanel's dispatchers use 1 KB and 250 bytes less stack on every method.
- Textdata opens codesets.library only when a conversion first needs it.

### Fixed

- Crashes and memory corruption: an underlined letter last in a label (or
  before a line break) read past the text; Bodychunk overran its buffer on a
  masked 8-plane picture; Radio without entries disposed its own class;
  MUI_Request with more than 32 labels overran its array, and on failure
  removed a window it never added (writing into address 4); Popobject kept
  contents a failed popup window had already disposed; the prefs program
  used the calling program's object after it had quit; Area removed an event
  handler twice after a Setup/Cleanup round; Volumelist asked the volumes
  for their sizes with the DOS list locked; Window left an IDCMPUPDATE
  message unreplied on some paths; Dtpic could blit a NULL bitmap; Pendisplay
  called GetRGB32 without a render info; Imagedisplay freed its spec before
  copying the new one; a frame number past the table read outside it;
  window position records were copied past their end; MUIM_List_Redraw with
  a row that is not there read outside the list.
- Memory leaks: the settings' own screen was never closed when the program
  quit; replaced settings objects; Popobject's popup window stayed in the
  application; OpenMUISwitch's allocations; Popscreen kept borrowed public
  screen names; a window closed during a drag kept the drag.
- Out of memory: List, Register, Rectangle and Text fail cleanly, Cycle's
  last text and a failed popup are handled, the Pop* windows survive a second
  close.
- As MUI 3.8 / MUI 5: Gauge divides Current once, when it is set; Radio
  without entries returns NULL; MUI_Request makes one button per label; List
  Select and Exchange while quiet show when the list stops being quiet, and
  sorted inserts redraw; page groups hide every shown child and keep the
  active number when an earlier page goes; the old Input loop calls signal
  input handlers every time; Exchange's Hide, Show and Remove work; a checked
  menu item is left out of its own MutualExclude; the version string is
  built from `MUIA_Application_Version_Number` when given; the ARexx port is
  removed before the queued messages are answered.
- Drawing: rounded frames with a border wider than half the frame, or a
  radius of half the height; a list scroll cleared one pixel line too many;
  the drop mark below the last row; a source-alpha drag image is copied to
  ARGB only on RTG; gradients on a palette screen take one pen.
- Prefs: Cancel after Test puts the settings file back as it was; Open and
  Import keep the settings that have no gadget; an .mcp page's icon is
  disposed before its library is closed.
- Dirlist reads a new directory quietly and a failed read is not Valid;
  Popasl opens ASL at size 8 for a font without a size; a bad line in
  Fontpanel's families file no longer ends the list.
- Uninstall (OpenMUISwitch) leaves a file that has changed since OpenMUI
  installed it, including the bundled third-party classes.

## 1.1b1 (2026-11-26)

The library file is 232,180 bytes stripped (1.0: 232,036): the shared
settings, the faster inserts and clicks and the smaller objects added 2,724
bytes of code, the removed Zune code took 2,412 back and the rest of this
release 168 more.

### Added

- `opbench` (tests/native): `menu shown+close` and `menu select`, which wait
  until Intuition has shown and closed the menus. `menu open+close` stops when
  the program's loop has nothing more to do, which for a toolkit that asks for
  IDCMP_MENUVERIFY is before its menu is shown.

### Changed

- One central release version: the file `VERSION`. The library, the
  preferences program, OpenMUISwitch, the installer, the readmes and the
  archive name take it from there; `make check` fails on a hard-coded one.
- UP-MCC 1.0 (spotUP) stays bundled, as released. UP-MCC.mcp is version 1,
  so its page stays hidden in the preferences. Installer 2.5.
- Code inherited from Zune that could not run on AmigaOS 3 is gone: the
  public screen list of muiscreen.library (which the library never opened)
  with the file notification every program started for it, and the custom
  scrollbar knob of AROS. Rectangle's bars are drawn by smaller code. The
  library is 2,412 bytes smaller for it; every Prop object 54 bytes, every Cycle 16 and
  every program's settings object 152; MUI-Demo needs 3.5 KB less for its
  first copy and 1.3 KB less for each further one. Same pixels, same speed
  (emulated A600, A1200 with a 68020 and with a 68030, OS 3.2.1).
- The settings file `ENV:OpenMUI/global.prefs` is read and parsed once for
  all programs. The library keeps the parsed settings while the file's date,
  size and key stay the same; each program checks those (three DOS calls)
  instead of loading the file. A program's own file (`<base>.prefs`) is still
  read by that program and laid over the shared settings. With a full
  settings file (160 settings) an application's start takes 25 ms instead of
  59 on an emulated A1200 and 92 instead of 239 on an A600. A changed or
  deleted file is used by the next program that starts, as before. Programs
  without a settings file are not affected.
- Inserting a row into a visible list is faster: 7.3 ms instead of 8.2 on the
  A1200 (MUI 3.8: 10.3), 29 ms instead of 33 on the A600 (MUI 3.8: 32). The
  list's own notification attributes (`MUIA_List_InsertPosition` and four
  others) are no longer handed to its scrollbars and their arrows.
- A button click takes 16.1 ms instead of 16.5 on the A1200 (MUI 3.8: 22.7)
  and 67 instead of 69 on the A600: the pressed object's event handler is
  changed in place instead of removed and added.
- Less memory per program: Text objects are 8 bytes smaller, Image objects 8,
  Rectangle objects 8, Prop objects 8, a Gauge without an info text 248, and
  every object with a notification 8. MUI-Demo needs 427.3 KB as the first
  program (was 428.0) and 188.6 KB as each further one (was 191.9); with MUI
  5 behaviour on OS 3.2.1 433.9 and 197.2 KB (were 434.7 and 200.5).
- Groups: when fewer pixels are left over than children can still grow,
  each of them gets one and the excess is taken from the first child on, as
  MUI 3.8 does (a first child at its maximum of 20 in a 135 pixel row:
  19/58/58, was 20/57/58). Of 3,543 layouts measured on MUI 3.8, 3,213 are
  now the same (were 3,117); none that was the same differs now.

- An application that reads no settings file (no `ENV:OpenMUI/global.prefs`
  and no file of its own) no longer builds the default settings: the first
  one builds them and keeps them for every later one (until the library is
  expunged). Starting an empty application takes 9.7-9.9 ms instead of 16.0
  on an emulated A1200 (Zune68 Beta 5: 14.4-14.6) and 37-38 instead of 66 on
  an A600 (Zune68: 61-63); with MUI 5 behaviour on OS 3.2.1 11.0-11.3 instead
  of 18.2-18.7 (Zune68: 14.9-15.3). Each further program needs 1,200 bytes
  less (191.9 KB with MUI-Demo); the first program the same (428.0 KB).
- A Text's new contents draw their background without going through the
  object's dispatcher when no class of it could change the background: text
  set 2.37 ms instead of 2.39 (A1200), 9.31-9.33 instead of 9.40-9.43 (A600),
  1.63 instead of 1.66 (OS 3.2.1, MUI 5 behaviour).
- MUI 5's shortened text (`MUIA_Text_Shorten`, in `Zmui45.mui`) measures with
  the object's own RastPort and keeps its elided pieces on the stack for a
  one-piece text in the object's font: 3.12 ms per set instead of 3.43-3.45
  (Zune68: 3.21-3.22).
- The default-settings tables use 16-bit fields: 0.4 KB less code.

- Measurements of 2026-11-23 against Zune68 Beta 5 and MUI 3.8 redone with
  this build (README, statistics page, `docs/lean/measurements.md`).
- The size of the class files in `LIBS:OpenMUI`: 289,948 bytes stripped for
  release 1.0 (the developer guide was right; the measurements of 2026-11-23
  said 359,108), 290,056 now.

### Fixed

- Group: nested `MUIM_Group_InitChange` calls are counted, as in MUI 3.8:
  only the `ExitChange` that matches the first lays the group out again. An
  inner `ExitChange` laid out halfway through the outer change. (Found by
  the amigazen project's Mushin.)
- Window: setting only `MUIA_Window_Height` on a window that had been open
  reopened it at its minimum height; it now gets the requested height, as
  in MUI 3.8 and MUI 5. (Found by Mushin.)
- `MUI_RemoveClipRegion` (and `MUI_RemoveClipping`) installs the MUI region
  pushed before the removed one, or none, as MUI 3.8 and MUI 5 do; a region
  the program had installed itself came back instead. (Mushin's fix.)
- A window that is an AppWindow (`MUIA_Window_AppWindow`) is removed from
  Workbench's list when it closes. It never was: Workbench kept the closed
  window, and 64 bytes were lost each time.
- External images are also looked for in `LIBS:Zune/Images` (earlier
  installs) and, after it, `MUI:Images`; the External lists of the
  preferences show all three drawers merged (the first drawer wins a name).
  After an update over a hand-copied older build the lists were empty. The
  installer and `OpenMUISwitch MIGRATE` (1.3) copy `LIBS:Zune/Images` to
  `LIBS:OpenMUI/Images` when that does not exist, with or without an
  earlier installer record; the copy is not recorded, so Uninstall leaves
  it. OpenMUI ships no image sets.

- The preferences program no longer stops answering when UP-MCC's page is
  chosen. Like MUI 3.8 and MUI 5 it lists a settings class (`.mcp`) only
  from version 11 on (measured on both: 10 hidden, 11 shown); UP-MCC.mcp 1.0
  is version 1, so its page is not listed, as with MUI. That page waits
  forever on every MUI (checked on MUI 5 with a copy patched to version 11):
  it reads its theme with libnix's `fopen`, whose
  `malloc` locks a semaphore the class library never set up. OpenMUI's own
  Busy.mcp and Listtree.mcp are now version 11.1 so that they stay listed.

## 1.0 (2026-11-19)

The first release.

### Added

- Programmer reference (`docs/reference/`): the `muimaster.library` functions
  with vector offsets, every built-in class with attributes and methods
  (generated from the sources by `tools/gen_reference.py`), writing custom and
  external classes, differences from MUI 3.8 and MUI 5. Example class
  `CustomClass.c` in `SDK/examples`.
- The release archive contains the user guide, developer guide, programmer
  reference and changelog as plain text in `Docs/OpenMUI`.
- Class file `LIBS:OpenMUI/Zstring.mui` (clipboard, default Cut/Copy/Paste menu,
  BetterString's Insert) and `LIBS:OpenMUI/Zapp.mui` (ARexx commands, iconified
  icon, Exchange commands, dropped icons, help, About and settings windows),
  loaded on first use. MUI 4/5 text colours and effects (`\33P[RRGGBB]`,
  outline, shadow, ghost) are in `Zmui45.mui`.

### Changed

- **Rewrites for 68k machines** (programs see the same attributes, methods and
  pixels):

  | Class | Effect |
  |---|---|
  | Window | no pool of its own (1 KB less per opened window); code 3.1 KB (12.7 %) smaller; first MUI-Demo 448,488 bytes |
  | List | rows in one compact array (8 bytes per row); inserting 1,000 rows 248 ms (MUI 3.8: 6,650 ms); sort of 1,000 rows 94 ms (MUI 3.8: 658 ms); about 7 KB less memory per MUI-Demo |
  | Area | background and frame in one step in the common case; A1200 full redraw 134 ms (MUI 3.8: 141-151); A600 445 ms (MUI 3.8: 470-477); library code 1.4 KB smaller |
  | Group | one layout routine for both directions; 36 bytes per group instead of 68 (MUI 3.8: 42); A1200 relayout 4-5 % faster |
  | Application | A1200 application with windows 183-189 ms (MUI 3.8: 236), A600 758 ms (MUI 3.8: 929-948); empty application 16 ms (MUI 3.8: 92); a full settings file loads in 57 ms instead of 321 ms (A600: 237 ms instead of 1.37 s); code 29 % smaller |
  | String | 96 bytes per gadget instead of 308 (MUI 3.8: 88); A1200 typed key 6.7 ms (MUI 3.8: 7.5-7.9), A600 26.3 ms (30.7-31.5) |
  | Text engine, images, frames | library 7.5 KB smaller; radio set 2-3 % faster; A1200 radio set 8.3 ms (MUI 3.8: 15.6) |

- Memory, MUI-Demo cold start (MUI 3.8 in brackets): first program 428.2 KB
  (460.3 KB), each further program 193.1 KB (210.6-218.9 KB). Library file
  232,200 bytes stripped.
- Measured 2026-11-19 (FS-UAE, cycle-exact; build of that day): all 26 operations at or below MUI 3.8's
  time on an A1200 (0.04 to 0.99) and 24 of 26 on an A600 (two level); all 27 below MUI 5's (0.01 to 0.82).
- Window opening, page switches and popups draw less: no repeated background
  paint, no clip regions where nothing can spill over, no wait for the next
  display frame when opening on the front screen. A1200 window open+close
  398 ms (MUI 3.8: 520-523), register page 42.5 ms (53.7), popup 95 ms (120).
- Area data keeps the inner spacing and control char at MUI 3.8's offsets
  (`MUIA_InnerLeft/Top/Right/Bottom` at 88-91, control char at 96); the
  structure stays 108 bytes.
- Groups share spare pixels as MUI 3.8 does: 1,220 of 1,346 chosen layouts and
  1,133 of 1,399 random layouts match pixel for pixel (before: about 70 %).
- MUI 4/5 programs get MUI 5's window look: 8 pixels inside every window edge;
  a window larger than the screen has its scrollbars in the border. MUI 3
  programs are unchanged.

### Fixed

- A window froze the machine when an object 0 pixels wide or high sat in a group
  with a pattern background. Nothing is drawn into an empty box now.
- Tab order: objects on hidden pages and disabled objects are skipped, the order
  wraps, Tab with no active object starts at the first.
  `MUIM_Window_SetCycleChain` follows MUI 3.8.
- The HTMLtext demo's window opens at MUI 3.8's size (142x83 against 143x83).
- Custom frames from the settings (theme frame pictures) are drawn.
- Window border scroll arrows (`MUIA_Scrollgroup_UseWinBorder`) scrolled
  nothing. They scroll 8 pixels per click and repeat when held; the border
  knobs show the position. A Scrollgroup's own arrows step 8 pixels (were 1).
- Scrolling a large virtual group: 8 pixels of a group of 80 buttons took 2.9 s
  on a 68020 (MUI 3.8: 71 ms), now 93 ms.
- A settings file whose strings lack terminators no longer makes the library read
  past a setting.

## 0.1b2 (2026-11-13, private beta)

Includes everything in 0.1b1.

### Added

- Spot's UP-MCC 1.0, byte-identical to its release (github.com/spotUP/selecta;
  MIT, Lucide icons ISC, Inter SIL OFL 1.1): UP-Button, UP-Text, UP-Panel,
  UP-Tabs, UP-Balance, UP-Slider, UP-Progress, UP-Cycle, UP-Field, UP-Scroller,
  UP-List, UP-MCC.mcp, `up-mcc.library`, the Inter font, Dark and Light themes.
  Installed only where no same or newer copy exists. Installer 2.4.
- `OpenMUISwitch.catalog` (Swedish included); the program grew 968 bytes.
- Translatable "MUI version" group in the preferences (8 new catalog ids,
  Swedish included).
- Release check that the five catalogs of OpenMUI's own texts each have a
  Swedish catalog in the package.

### Changed

- Own drawers renamed: `LIBS:OpenMUI` (was `LIBS:Zune`), `ENVARC:OpenMUI` and
  `ENV:OpenMUI` (were `ENVARC:Zune`, `ENV:Zune`), `LIBS:OpenMUI/Images`,
  catalogs `System/Prefs/OpenMUI.catalog` and `System/Classes/OpenMUI/`.
  The archive's `Libs/Zune` is `Libs/OpenMUI`. A real MUI's `ENV:MUI`, `MUI:`
  and `LIBS:MUI` are untouched.
- Updating a test build moves its settings (installer 2.3, OpenMUISwitch 1.2
  `MIGRATE`): a file already present is not replaced; the build's files leave
  `LIBS:Zune`; other files there go to the backup. `UNINSTALL SETTINGS` removes
  both settings drawers. Settings still in `ENV:Zune` are read, never written,
  until OpenMUI has its own.
- The five catalogs of OpenMUI's own texts are in the repository (source and
  commit in each `UPSTREAM.txt`; AROS Public License) instead of submodules.
  TheBar remains a submodule.
- Swedish: Color is Färg, Mark is Markering, Top/Bottom are
  Överkant/Nederkant, tape image labels reworded.
- The Aminet pair is `OpenMUI.lha` and `OpenMUI.readme`.
- Speed: faster than MUI 5 in all 27 operations measured (OS 3.2.1) and as fast
  as MUI 3.8 in 24 of 26 (was 23). The library no longer asks the OS for tag
  lists and objects' own state on hot paths, a one-row list scroll draws one
  row, key releases are not converted, a slider reuses its text buffer.
  Creating a program's windows is at MUI 3.8's speed.
- Memory: first MUI-Demo program 460,176 bytes (MUI 3.8: 460,296); library
  grew 200 bytes for the settings migration.

### Fixed

- A group paints the space between its items with its background also when
  `MUIA_FillArea` is FALSE, as MUI 3.8 and MUI 5 do.
- Setting a group's spacing, direction, columns or rows no longer reaches the
  groups inside it, as on MUI 3.8 and MUI 5.
- A String's own background: programs that get MUI 4/5 keep `MUIA_Background`;
  programs that get MUI 3.8 can recolour the field through its gadget. The MUI
  3.8 part loads on use; the three fixes cost 68 bytes of library.

## 0.1b1 (2026-11-12, tester builds, not published)

First OpenMUI builds: the lean edition of Zune68 (work from 2026-11-04),
renamed from "Zune68k lean" on 2026-11-11.

### Added

- Per-program MUI identity: the library reports MUI 5 (21.227) and hands each
  program a base for MUI 3.8 (19.35), MUI 4 (20.6000) or MUI 5. Preferences,
  System page: "Behave as" Automatic / MUI 3.8 / MUI 4 / MUI 5 and a per-program
  list (`BehaveAs`).
- Installer that leaves a real MUI alone, records every installed file, keeps
  every replaced file, installs a bundled class only when no same or newer
  copy exists, and installs into the first `LIBS:` drawer. `SYS:OpenMUI` has
  *Use real MUI*, *Use OpenMUI* and *Uninstall* (`OpenMUISwitch`, also from a
  Shell). A "Zune68k lean" installation is removed first.
- About 45 classes and library parts as files loaded on first use (`<Name>.mui`
  classes, `Z<name>.mui` modules).
- MUI 4/5 support behind the identity or in class files: Hyperlink, compressed
  images in Pixmap and Rawimage, scrollable contents for a window larger than the
  screen, elided texts, `MUIM_FindObject`, `MUIA_FrameVisible`,
  `MUIA_FrameDynamic`, List sort marks, Title register tabs, drawn pointer
  shapes.
- Settings: import of MUI 3.8's settings (read only); settings pages for
  Listtree and Busy; the ARexx switch, drag, iconification, popup speed and
  active-object colour settings are honoured.
- External BOOPSI image classes (`3:<name>.image`), a faster External prefs page.
- Test tools: the real-program suite (132 programs and 60 class demos against
  real MUI 3.8 and MUI 5), pixel comparison of the demos, `failn` fault
  injection, soak and start/quit loops, 68000 and RTG runs, fuzzers for settings
  files, ARexx and the string parsers, `opbench`, `memtally`.
- Production gates ([docs/production.md](docs/production.md)), user guide,
  developer guide.

### Changed

- Library file 429 KB (Zune68) to about 256 KB, with about 45 class and module
  files beside it. The big classes were split so their dispatchers pick the
  method; MUI 4/5-only and AROS-only code moved to the `Zmui45` module.
- Memory (MUI-Demo): first program 460,208 bytes (MUI 3.8: 460,296), each
  further program 204.5 KB (210.6-218.9 KB).
- Speed (`opbench`, 26 operations): 23 at least as fast as MUI 3.8.
- Many details of MUI 3.8's behaviour: window sizes and gadgets, group spare
  pixels, frames, fonts, popups, Coloradjust, Busy, Register, List scrollers,
  the root object's frame, how `OM_NEW` sets attributes.
- One library: `zunemaster.library` is no longer built or installed; the
  installer removes an old one. Preferences beside a running program take
  244 KB less.
- Names: `SYS:Prefs/OpenMUI`, `SYS:OpenMUI`, `OpenMUISwitch`,
  `OpenMUI-0.1b1-DATE-amigaos3-m68k.lha`. The library keeps the name
  `muimaster.library` and MUI's version numbers.

### Fixed

- Compatibility round 1: BWin's window did not open (Window `OM_NEW` set its tags
  through the subclass); NFS-GUI ended before its window (Register spacing).
- Round 2: TipOfDay's title (Window `OM_GET` stored 0 for an unknown attribute);
  `OM_NEW` audit.
- Round 3: frames, Coloradjust, List without its own scroller, Busy size and
  frame, root object frame, Rectangle bar titles.
- Round 4: a program's identity was lost after another program used a class
  library; MUI 5 bar titles, fonts, List scroller and Busy size for MUI 4/5
  programs; the iconify-at-startup setting.
- Stability rounds 1 and 2 (failing the Nth resource call, soak, 705
  start/quit cycles over 181 programs and demos, stock 68000 and RTG runs,
  fuzzers): a failed object creation left children behind (Group, Family,
  Window, Application and others); a double dispose in Popstring and Listview
  parts; a flush after a class file could not be loaded; the library stayed
  unexpungeable after OS 3.1's `MakeClass` failed; Popasl without asl.library;
  a shared class open did not set `SysBase`; a popup now opens on its parent
  window's screen.
- Code audit of the library: six findings fixed (Configdata, PanelTitle, Gauge,
  List size, Boopsi get, Popasl parts); no `-Wall` warnings.
- `MUI_CreateCustomClass`: the supername wins over supermcc.
- Register page pixel (the line under an erased tab).
- Preferences no longer opens a real MUI's classes; opens in 6 s instead of 84 s
  in the emulator.

### Known problems

See [Known differences](docs/developer-guide.md#known-differences-from-mui).
Voyager 3.5.3 can reset the machine after a quit through its close gadget (its
own blit; reproducible only on OpenMUI).
