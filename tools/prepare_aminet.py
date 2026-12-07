#!/usr/bin/env python3
"""Prepare the Aminet pair, OpenMUI.lha and OpenMUI.readme (decided
2026-11-12: one fixed name on Aminet for every release), from a dated
release, without uploading; and OpenMUI-Extras.lha and .readme when the
release has OpenMUI Extras (its own archive since 2026-12-03)."""
import argparse
import re
import shutil
from pathlib import Path

AMINET_NAME = 'OpenMUI'
EXTRAS_NAME = 'OpenMUI-Extras'


def check_readme(readme, version):
    text = readme.read_text(encoding='ascii')
    fields = dict(re.findall(r'^([A-Za-z-]+):\s*([^\n]*)$',
                             text.split('\n\n', 1)[0], re.MULTILINE))
    readme_version = re.fullmatch(r'([0-9]{4}\.[0-9]{2}\.[0-9]{2})(?: - .+)?',
                                  fields.get('Version', ''))
    if not readme_version or readme_version.group(1) != version:
        raise ValueError('release tag and Aminet readme version differ')
    if fields.get('Type') != 'util/libs':
        raise ValueError('expected Aminet category util/libs')


def prepare(release_dir, output_dir, tag):
    if not re.fullmatch(r'v[0-9]{4}\.[0-9]{2}\.[0-9]{2}', tag):
        raise ValueError('expected a release date tag such as v2026.10.12')
    version = tag[1:]
    archive = release_dir / f'Zune68-{version}-amigaos3-m68k.lha'
    editions = sorted(p for p in [*release_dir.glob(f'Zune68k-*-{version}-amigaos3-m68k.lha'),
                                  *release_dir.glob(f'OpenMUI-*-{version}-amigaos3-m68k.lha')]
                      if not p.name.startswith(('OpenMUI-Extras-', 'Zune68k-Extras-')))
    extras = sorted(release_dir.glob(f'*-Extras-*{version}-amigaos3-m68k.lha'))
    if not archive.is_file() and len(editions) == 1:
        archive = editions[0]   # an edition: OpenMUI-0.1b1-DATE-...
    readme = archive.with_suffix('.readme')
    check_readme(readme, version)
    if not archive.is_file() or not archive.stat().st_size:
        raise ValueError(f'missing or empty release archive: {archive}')
    if len(extras) > 1:
        raise ValueError('more than one OpenMUI Extras archive')
    for extra in extras:
        check_readme(extra.with_suffix('.readme'), version)
        if not extra.stat().st_size:
            raise ValueError(f'empty release archive: {extra}')
    output_dir.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(archive, output_dir / (AMINET_NAME + '.lha'))
    shutil.copyfile(readme, output_dir / (AMINET_NAME + '.readme'))
    for extra in extras:
        shutil.copyfile(extra, output_dir / (EXTRAS_NAME + '.lha'))
        shutil.copyfile(extra.with_suffix('.readme'), output_dir / (EXTRAS_NAME + '.readme'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--release-dir', type=Path,
                        default=Path('build/muimaster/release'))
    parser.add_argument('--output-dir', type=Path, default=Path('build/aminet'))
    parser.add_argument('--tag', required=True)
    args = parser.parse_args()
    try:
        prepare(args.release_dir, args.output_dir, args.tag)
    except (OSError, ValueError) as error:
        parser.exit(1, f'prepare_aminet: {error}\n')


if __name__ == '__main__':
    main()
