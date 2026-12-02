#!/usr/bin/env python3
"""Inventory and stage native optional components without touching source files."""
import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CLASSES = ROOT / 'workbench/classes/zune'
PLUGINS = {
    'betterstring/mcc': 'BetterString.mcc',
    'betterstring/mcc/hotkeystring': 'HotkeyString.mcc',
    'betterstring/mcp': 'BetterString.mcp',
    'nlist/nbitmap_mcc': 'NBitmap.mcc',
    'nlist/nbalance_mcc': 'NBalance.mcc',
    'nlist/nlist_mcc': 'NList.mcc',
    'nlist/nlistview_mcc': 'NListview.mcc',
    'nlist/nfloattext_mcc': 'NFloattext.mcc',
    'nlist/nlisttree_mcc': 'NListtree.mcc',
    'nlist/nlisttree_mcp': 'NListtree.mcp',
    'nlist/nlistviews_mcp': 'NListviews.mcp',
    'texteditor/mcc': 'TextEditor.mcc',
    'texteditor/mcp': 'TextEditor.mcp',
    'thebar/mcc': 'TheBar.mcc',
    'thebar/mcc-virtual': 'TheBarVirt.mcc',
    'thebar/mcc/button': 'TheButton.mcc',
    'thebar/mcp': 'TheBar.mcp',
    'thebar/toolbar_mcc': 'Toolbar.mcc',
}
IMAGE_CLASSES = ('Rawimage.mcc', 'Pixmap.mui', 'Listtree.mcc', 'Listtree.mcp', 'Busy.mcc', 'Busy.mcp',
                 'Calltips.mcc', 'Textinput.mcc', 'Textinputscroll.mcc', 'Aboutbox.mcc', 'AboutWindow.mcc', 'Calendar.mcc',
                 'Clock.mcc', 'Flexgroup.mcc', 'Graph.mcc', 'Hyperlink.mcc', 'IconImage.mcc',
                 'Lamp.mcc', 'LoginWindow.mcc', 'PrefsEditor.mcc', 'PrefsWindow.mcc',
                 'QRCode.mcc', 'SystemPrefsWindow.mcc')
CLASS_FILES = (*PLUGINS.values(), *IMAGE_CLASSES)
# Spot's UP-MCC 1.0 (MIT; github.com/spotUP/selecta), shipped as released:
# vendor/upmcc (ORIGIN). Staged by sdk() into UP-MCC/ of the build; the
# package puts the classes into Libs/MUI with the others, up-mcc.library
# into Libs, the Inter font into Fonts and the themes into Themes/UP-MCC
# (release.py package_path); the installer gives each the same care as the
# bundled classes (dist/Install).
UPMCC = ROOT / 'vendor/upmcc'
UPMCC_CLASSES = ('UP-Aboutbox.mcc','UP-Application.mcc','UP-Balance.mcc','UP-Bitmap.mcc','UP-Bodychunk.mcc','UP-Busy.mcc','UP-Button.mcc','UP-Checkmark.mcc','UP-Coloradjust.mcc','UP-Colorfield.mcc','UP-Crawling.mcc','UP-Cycle.mcc','UP-Dirlist.mcc','UP-Dtpic.mcc','UP-Field.mcc','UP-Flexgroup.mcc','UP-Floattext.mcc','UP-Frameadjust.mcc','UP-Framedisplay.mcc','UP-Graph.mcc','UP-HotkeyString.mcc','UP-Hyperlink.mcc','UP-Iconimage.mcc','UP-Image.mcc','UP-Imageadjust.mcc','UP-Imagedisplay.mcc','UP-Knob.mcc','UP-Lamp.mcc','UP-Levelmeter.mcc','UP-List.mcc','UP-Listtree.mcc','UP-MCC.mcp','UP-Menu.mcc','UP-Menustrip.mcc','UP-NBalance.mcc','UP-NBitmap.mcc','UP-NFloattext.mcc','UP-NList.mcc','UP-NListtree.mcc','UP-NListview.mcc','UP-Numericbutton.mcc','UP-Palette.mcc','UP-Panel.mcc','UP-Penadjust.mcc','UP-Pendisplay.mcc','UP-Pixmap.mcc','UP-Popasl.mcc','UP-Popframe.mcc','UP-Popimage.mcc','UP-Poplist.mcc','UP-Popobject.mcc','UP-Poppen.mcc','UP-Popscreen.mcc','UP-Popstring.mcc','UP-Progress.mcc','UP-Qrcode.mcc','UP-Radio.mcc','UP-Rawimage.mcc','UP-Rectangle.mcc','UP-Register.mcc','UP-Scale.mcc','UP-Scrmodelist.mcc','UP-Scrollbutton.mcc','UP-Scroller.mcc','UP-Scrollgroup.mcc','UP-Slider.mcc','UP-Tabs.mcc','UP-Text.mcc','UP-Textarea.mcc','UP-Thebar.mcc','UP-Title.mcc','UP-Virtgroup.mcc','UP-Volumelist.mcc','UP-Window.mcc')
UPMCC_FILES = (*('UP-MCC/Libs/mui/' + n for n in UPMCC_CLASSES),
               'UP-MCC/Libs/up-mcc.library', 'UP-MCC/Fonts/Inter-Regular.ttf',
               'UP-MCC/Themes/Dark.theme', 'UP-MCC/Themes/Light.theme')
# Themes for the preferences program's Theme cycle (workbench/prefs/Zune/
# themes.h): Up Rough Dark and Light, OpenMUI settings files made from
# UP-MCC's Dark.theme and Light.theme by Spot's theme2prefs.py (github.com/
# spotUP/makerelease). Staged by sdk() into Themes/OpenMUI; the installer
# puts them into ENVARC:OpenMUI/Themes (dist/Install).
THEME_FILES = ('Themes/OpenMUI/Up Rough Dark.prefs', 'Themes/OpenMUI/Up Rough Light.prefs')
EXAMPLES = ['HelloZune', 'HGroup', 'VGroup', 'VHGroup', 'VHGroup2', 'HVGroup', 'Notify', 'TheBarDemo']


# Package paths stay ASCII; Amiga Installer maps these to native OS3 names.
LANGUAGES = {'german': 'deutsch', 'french': 'français', 'spanish': 'español',
             'italian': 'italiano', 'danish': 'dansk', 'dutch': 'nederlands',
             'norwegian': 'norsk', 'swedish': 'svenska', 'polish': 'polski',
             'finnish': 'suomi', 'hungarian': 'magyar', 'turkish': 'türkçe'}


def catalog_jobs(build):
    prefs = ROOT / 'workbench/prefs/Zune/catalogs'
    for source in sorted(prefs.glob('*.ct')):
        language = {v: k for k, v in LANGUAGES.items()}.get(source.stem, source.stem)
        yield (build / 'Locale/Catalogs' / language / 'System/Prefs/OpenMUI.catalog',
               [prefs / 'zune.cd', source], ['VERSION', '1', 'REVISION', '0'])
    for path, stem, destination in [
        ('workbench/libs/muimaster/catalogs', 'muimaster', 'System/Libs/muimaster.catalog'),
        ('workbench/classes/zune/prefswindow/catalogs', 'prefswindow', 'System/Classes/OpenMUI/PrefsWindow.catalog'),
        ('workbench/classes/zune/aboutwindow/catalogs', 'aboutwindow', 'System/Classes/OpenMUI/AboutWindow.catalog'),
        ('workbench/classes/zune/systemprefswindow/catalogs', 'systemprefswindow', 'System/Classes/OpenMUI/SystemPrefsWindow.catalog'),
    ]:
        catalog_dir = ROOT / path
        for source in sorted(catalog_dir.glob('*.ct')):
            yield (build / 'Locale/Catalogs' / source.stem / destination,
                   [catalog_dir / (stem + '.cd'), source], [])
    switch = ROOT / 'workbench/tools/openmuiswitch/catalogs'
    for source in sorted(switch.glob('*.ct')):
        yield (build / 'Locale/Catalogs' / source.stem / 'System/Tools/OpenMUISwitch.catalog',
               [switch / 'openmuiswitch.cd', source], [])
    # FlexCat uses the Amiga language name from each PO file for catalog lookup.
    for component, name in PLUGINS.items():
        if name.endswith('.mcp'):
            for source in sorted((CLASSES / component / 'locale').glob('*.po')):
                language = source.stem
                # PO basenames already follow the classes' catalog convention.
                target = name.replace('.mcp', '_mcp.catalog')
                yield (build / 'Locale/Catalogs' / language / target,
                       [source], ['POFILE'])


def catalog_paths(build):
    return [out.relative_to(build).as_posix() for out, _, _ in catalog_jobs(build)]


def catalogs(build, flexcat):
    for output, inputs, options in catalog_jobs(build):
        if (output.exists() and output.stat().st_mtime >=
                max(p.stat().st_mtime for p in inputs + [Path(__file__)])):
            continue
        output.parent.mkdir(parents=True, exist_ok=True)
        if options == ['POFILE']:
            command = [flexcat, 'POFILE', str(inputs[0])]
        else:
            command = [flexcat, *map(str, inputs), *options]
        with tempfile.TemporaryDirectory(dir=output.parent) as temporary:
            candidate = Path(temporary) / output.name
            result = subprocess.run([*command, 'CATALOG', str(candidate)])
            # RETURN_WARN denotes missing translations, which use English.
            if result.returncode not in (0, 5) or not candidate.is_file():
                result.check_returncode()
                raise ValueError(f'{output}: catalog was not produced')
            data = candidate.read_bytes()
            if (data[:4] != b'FORM' or data[8:12] != b'CTLG' or
                    int.from_bytes(data[4:8], 'big') + 8 != len(data)):
                raise ValueError(f'{output}: invalid catalog')
            candidate.replace(output)


def copy(source, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or source.read_bytes() != target.read_bytes():
        shutil.copyfile(source, target)


DOCUMENTS = [('docs/user-guide.md', 'UserGuide.txt'),
             ('docs/developer-guide.md', 'DeveloperGuide.txt'),
             ('CHANGELOG.md', 'Changelog.txt')]


def docs(build):
    """OpenMUI's guides, reference and changelog as plain text (Latin-1,
    76 columns) in Docs/OpenMUI, readable on an Amiga."""
    sys.path.insert(0, str(ROOT / 'tools'))
    from md2txt import convert_file
    for source, name in DOCUMENTS:
        convert_file(ROOT / source, build / 'Docs/OpenMUI' / name)
    for source in sorted((ROOT / 'docs/reference').glob('*.md')):
        convert_file(source, build / 'Docs/OpenMUI/Reference' / (source.stem + '.txt'))


def sdk(build):
    copy(ROOT / 'dist/OpenMUI-Prefs.info', build / 'Prefs/OpenMUI.info')
    master = ROOT / 'workbench/libs/muimaster'
    for directory in ['clib', 'proto', 'pragmas', 'fd', 'libraries', 'inline']:
        for source in (master / 'include' / directory).glob('*'):
            if source.is_file():
                copy(source, build / 'SDK/include' / directory / source.name)
    for source in (build / 'include').rglob('*.h'):
        copy(source, build / 'SDK/include' / source.relative_to(build / 'include'))
    # Other class projects carry older dependency headers. Ship each
    # class's own public definition instead of whichever copy sorts last.
    owners = {'BetterString_mcc.h': 'betterstring',
              'HotkeyString_mcc.h': 'betterstring', 'NBitmap_mcc.h': 'nlist'}
    for family in ['betterstring', 'nlist', 'texteditor']:
        for source in (CLASSES / family / 'include/mui').glob('*.h'):
            if owners.get(source.name, family) == family:
                copy(source, build / 'SDK/include/mui' / source.name)
    for name in ['TheBar_mcc.h', 'TheBar_mcp.h', 'Toolbar_mcc.h']:
        copy(CLASSES / 'thebar/include/mui' / name, build / 'SDK/include/mui' / name)
    copy(CLASSES / 'rawimage/Rawimage_mcc.h', build / 'SDK/include/mui/Rawimage_mcc.h')
    copy(CLASSES / 'listtree/Listtree_mcc.h', build / 'SDK/include/mui/Listtree_mcc.h')
    copy(CLASSES / 'busy/Busy_mcc.h', build / 'SDK/include/mui/Busy_mcc.h')
    for path in ('calltips/Calltips_mcc.h', 'aboutbox/Aboutbox_mcc.h', 'lamp/Lamp_mcc.h',
                 'hyperlink/Hyperlink_mcc.h'):
        copy(CLASSES / path, build / 'SDK/include/mui' / Path(path).name)
    for name in ('aboutwindow', 'calendar', 'clock', 'flexgroup', 'graph', 'iconimage',
                 'loginwindow', 'prefseditor', 'prefswindow', 'qrcode',
                 'systemprefswindow'):
        copy(CLASSES / name / (name + '.h'), build / 'SDK/include/zune' / (name + '.h'))
    copy(CLASSES / 'rawimage/MCC_Rawimage.doc', build / 'Docs/Rawimage/MCC_Rawimage.doc')
    for name in ('MCC_QRCode.doc', 'LICENSE.Nayuki.txt'):
        copy(CLASSES / 'qrcode' / name, build / 'Docs/QRCode' / name)
    copy(ROOT / 'vendor/bzip2/LICENSE', build / 'Docs/bzip2/LICENSE')
    copy(ROOT / 'vendor/bzip2/ORIGIN', build / 'Docs/bzip2/ORIGIN')
    for family in ['betterstring', 'nlist', 'texteditor', 'thebar']:
        for name in ['COPYING', 'AUTHORS', 'ChangeLog']:
            source = CLASSES / family / name
            if source.exists():
                copy(source, build / 'Docs' / family / name)
        for dirname in ['docs', 'doc']:
            for source in (CLASSES / family / dirname).glob('*'):
                if source.is_file():
                    copy(source, build / 'Docs' / family / source.name)
    copy(ROOT / 'tools/thebar/Native', build / 'Docs/thebar/Native')
    for name in THEME_FILES:
        copy(ROOT / 'dist/Themes' / Path(name).name, build / name)
    upmcc(build)
    docs(build)
    copy(ROOT / 'tests/native/thebar_demo.c', build / 'SDK/examples/TheBarDemo.c')
    for source in (master / 'tutorial/examples').glob('*'):
        if source.suffix in ('.c', '.h'):
            copy(source, build / 'SDK/examples' / source.name)


def upmcc(build):
    """UP-MCC's files (UPMCC_FILES), its documents and licences in Docs/UP-MCC,
    its headers in SDK/include"""
    for name in UPMCC_FILES:
        copy(UPMCC / name[len('UP-MCC/'):], build / name)
    for source in (UPMCC / 'Docs').glob('*'):
        copy(source, build / 'Docs/UP-MCC' / source.name)
    for name in ('README', 'ORIGIN'):
        copy(UPMCC / name, build / 'Docs/UP-MCC' / name)
    for source in (UPMCC / 'Include').rglob('*.h'):
        copy(source, build / 'SDK/include' / source.relative_to(UPMCC / 'Include'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['list', 'catalogs', 'sdk'])
    parser.add_argument('--build', type=Path)
    parser.add_argument('--flexcat', default='flexcat')
    args = parser.parse_args()
    if args.action == 'list':
        print(' '.join(PLUGINS))
    elif args.action == 'catalogs':
        catalogs(args.build, args.flexcat)
    else:
        sdk(args.build)
