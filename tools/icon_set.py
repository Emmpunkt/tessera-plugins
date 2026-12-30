#!/usr/bin/env python3
"""design/icon-set.md: every icon a plugin can draw, by name and code, from Tessera's own list.

    python3 tools/icon_set.py ../esphome-cyd-display     # Tessera's repository beside this one
"""
import ast
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def constants(path):
    """The lists of screen_manager/app/tile_icons.py, read without running it."""
    out = {}
    for node in ast.parse(path.read_text(encoding='utf-8')).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], 'id', '') in ('GROUPS', 'FIXED', 'HA_DEFAULTS'):
            out[node.targets[0].id] = ast.literal_eval(node.value)
    return out


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    found = constants(Path(sys.argv[1]) / 'screen_manager/app/tile_icons.py')
    groups = [(name, [(icon[0], icon[1]) for icon in icons]) for name, icons in found['GROUPS']]
    groups += [('States, keys and the weather', found['FIXED']), ("Home Assistant's own for a kind of entity", found['HA_DEFAULTS'])]
    lines = ['# The icon set', '', 'Every icon on every Tessera screen, made by `tools/icon_set.py` from Tessera\'s list. In C++: `ui::icon(0xF050F)`; in the',
             'manifest: the name. How to use them: [icons.md](icons.md).', '']
    seen = set()
    for name, icons in groups:
        own = [(icon, code) for icon, code in (tuple(i)[:2] for i in icons) if icon not in seen and not seen.add(icon)]
        lines += [f'**{name}**: ' + ', '.join(f'{icon} `0x{code}`' for icon, code in own), '']
    (ROOT / 'design/icon-set.md').write_text('\n'.join(lines), encoding='utf-8')
    print(f'design/icon-set.md: {len(seen)} icons')


if __name__ == '__main__':
    main()
