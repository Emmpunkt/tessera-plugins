#!/usr/bin/env python3
"""Does the plugin's C++ compile? In seconds, without a bench: python3 tools/syntax.py plugins/<id>

The bench builds and runs a whole screen, which takes minutes. This asks the compiler only to read every .cpp of the
plugin, with the commands of the last bench on this computer, so run tools/preview.py once first. It says nothing about
how a tile looks, nor about the compiler of a real screen: the bench and a build on a board do."""
import argparse
import json
import os
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
OWN = ('smart_display/plugin_host.cpp', 'smart_display/plugin_host.cpp.cc')


def command(work):
    """The compiler's call for one of the core's files in the newest build under `work`, without that file, and its folder."""
    found = sorted(work.glob('.esphome/build/*/.pioenvs/*/compile_commands.json'), key=lambda p: p.stat().st_mtime)
    for path in reversed(found):
        for entry in json.loads(path.read_text()):
            if not entry['file'].endswith(OWN): continue
            call, skip = [], False
            for word in entry.get('arguments') or shlex.split(entry['command']):
                if skip: skip = False
                elif word in ('-o', '-MF', '-MT', '-MQ', '-include-pch'): skip = True
                elif word not in ('-c', '-MD', '-MMD') and not word.endswith(OWN): call.append(word)
            return call, entry['directory']
    sys.exit(f'no build under {work}: run tools/preview.py on the plugin once')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('plugin', type=Path, help="the plugin's folder")
    parser.add_argument('--work', type=Path, help="the bench's --work, when it had one")
    args = parser.parse_args()
    work = (args.work or Path(os.environ.get('TESSERA_BENCH_WORK') or HERE / '.cache' / 'bench-build')).resolve()
    files = sorted(args.plugin.resolve().glob('components/**/*.cpp'))
    if not files: sys.exit(f'no C++ under {args.plugin}/components')
    call, folder = command(work)

    def read(file):
        run = subprocess.run([*call, '-fsyntax-only', '-Wno-deprecated-declarations', '-Wno-macro-redefined', str(file)],
                             cwd=folder, capture_output=True, text=True)
        return file, run.returncode, run.stderr

    with ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as pool: results = list(pool.map(read, files))
    for file, code, said in results:
        print(f'{file.name}: {"does not compile" if code else "ok"}')
        if said.strip(): print(said.strip()[:4000])
    return int(any(code for _, code, _ in results))


if __name__ == '__main__':
    sys.exit(main())
