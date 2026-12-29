"""Every name the documents give a plugin's author exists: `python3 tools/check_guide.py ../esphome-cyd-display`.

Somebody who follows the guide to the letter must get a plugin that builds. This reads the names of the plugin API in the
Markdown (`ui::fit`, `theme::MUTED`, `Font::DIGITS`, `Hue::BLUE`, ...) and looks each up in the headers of the Tessera given.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def body(text, start):
    """The enum that starts at `start`, without its comments."""
    at = re.search(start + r'\b[^{;]*\{', text)
    if not at:
        raise SystemExit(f'no `{start}` in the headers: is this a Tessera?')
    return re.sub(r'//[^\n]*', '', text[at.end():text.index('};', at.end())])


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    headers = Path(sys.argv[1]) / 'components/smart_display'
    api = (headers / 'plugin_api.h').read_text()
    theme = (headers / 'theme.h').read_text()
    known = {'theme': set(re.findall(r'\b[A-Z][A-Z0-9_]+\b', body(theme, 'enum Role')))}
    for name in re.findall(r'enum class (\w+)', api):
        known[name] = set(re.findall(r'\b[A-Z][A-Z0-9_]*\b', body(api, f'enum class {name}')))
    functions = set(re.findall(r'\b([a-z_]\w*)\(', api))
    wrong = []
    for path in sorted([*ROOT.glob('*.md'), *ROOT.glob('docs/*.md'), *ROOT.glob('design/**/*.md')]):
        for number, line in enumerate(path.read_text().splitlines(), 1):
            for kind, name in re.findall(r'\b(\w+)::([A-Z][A-Z0-9_]*)\b(?!\.\.\.)', line):
                if kind in known and name not in known[kind]:
                    wrong.append(f'{path.relative_to(ROOT)}:{number}: {kind}::{name}')
            for name in re.findall(r'\bui::([a-z_]+)\(', line):
                if name not in functions:
                    wrong.append(f'{path.relative_to(ROOT)}:{number}: ui::{name}()')
    print('\n'.join(wrong) or f'the documents name nothing that is not there ({sum(map(len, known.values()))} names known)')
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main())
