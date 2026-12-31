#!/usr/bin/env python3
"""Write community-boards.json: the boards other people made and keep up (boards/<id>.yaml, docs/BOARDS.md), for the
Boards page of the Tessera app.

    python3 tools/build_boards.py plan --tessera DIR [--out plan.json] [--entries boards/<id>.yaml ...]
    python3 tools/build_boards.py fetch --plan plan.json --id ID --out DIR
    python3 tools/build_boards.py publish --plan plan.json --results results.json --tessera DIR

`plan` reads every entry at its maker's newest release (or its `ref`), checks it with Tessera's own rules
(tools/own_board.py listing, in the Tessera checkout DIR) and says which have to be built: a release never built, or one
not built yet by this Tessera. With --entries (a pull request) it plans only those, and one that does not pass stops it.
`fetch` puts one planned board at its commit in a folder. The build itself is .github/workflows/boards.yml: ESPHome
compiles the board with Tessera on it, in a job that can write nothing and has no secret. `publish` takes how each build
ended ({id: "success" or "failure"}) and writes the list.

**The list names only releases that were built.** A new release that does not read or does not build leaves the one before
it in the list. A listed release the newest Tessera does not build stays too, with `waits`: the app then offers a screen on
that board no update, so it goes on as it is until its maker has a release that builds. What failed is tried again a day
later, or at once when the maker publishes a release.

An id belongs to the repository and folder that published it first (`claims`), as for a plugin; boards.yaml lists a move.
The app reads the file from raw.githubusercontent.com and runs nothing of it.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
import urllib.error
from datetime import datetime, timedelta, timezone
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
LIST, RULES = ROOT / 'community-boards.json', ROOT / 'boards.yaml'
sys.path.insert(0, str(ROOT / 'tools'))
from build_index import claim_problem, latest_release, repo_id  # noqa: E402
from check import check_entry, normal_path, normal_repo, place  # noqa: E402

ID = re.compile(r'[a-z][a-z0-9-]{1,23}')
AGAIN = timedelta(days=1)


def now():
    return datetime.now(timezone.utc)


def stamp():
    return now().strftime('%Y-%m-%dT%H:%M:%SZ')


def read_list():
    return json.loads(LIST.read_text(encoding='utf-8')) if LIST.is_file() else {}


def read_rules():
    """boards.yaml: (`blocked`, `transfers`). A release nobody may build, and an id that moved to another place."""
    rules = yaml.safe_load(RULES.read_text(encoding='utf-8')) or {}
    blocked, moves = rules.get('blocked') or [], rules.get('transfers') or []
    for item in blocked:
        if not isinstance(item, dict) or set(item) - {'board', 'sha', 'reason'} or not ID.fullmatch(str(item.get('board'))) \
                or not str(item.get('reason') or '').strip() or not re.fullmatch(r'[0-9a-f]{40}', str(item.get('sha') or 'a' * 40)):
            raise SystemExit('boards.yaml: a blocked board is {board, reason}, with the commit as sha for one release')
    for move in moves:
        if not isinstance(move, dict) or set(move) != {'board', 'from', 'to', 'reason'}:
            raise SystemExit('boards.yaml: a move is {board, from, to, reason}')
    return blocked, [{'plugin': move['board'], 'from': place(move['from']), 'to': place(move['to'])} for move in moves]


def version_of(tessera):
    """The version of the Tessera app in a checkout."""
    return str(yaml.safe_load((Path(tessera) / 'screen_manager/config.yaml').read_text(encoding='utf-8'))['version'])


def clean():
    """The environment for what reads a maker's files: no token in it."""
    return {name: os.environ[name] for name in ('PATH', 'HOME', 'LANG', 'TMPDIR') if name in os.environ}


def clone(repo, ref, into):
    """A repository at a tag, a branch or a commit."""
    for args in (['init', '--quiet', str(into)], ['-C', str(into), 'fetch', '--quiet', '--depth', '1', repo, ref],
                 ['-C', str(into), '-c', 'advice.detachedHead=false', 'checkout', '--quiet', 'FETCH_HEAD']):
        subprocess.run(['git', *args], check=True, capture_output=True, text=True, timeout=120,
                       env={**clean(), 'GIT_TERMINAL_PROMPT': '0'})


def folder_in(checkout, path):
    folder = Path(checkout) / path
    if folder.resolve() != Path(checkout).resolve() / normal_path(path):
        raise ValueError('its path goes through a symbolic link or out of the repository')
    return folder


def look(tessera, folder):
    """What Tessera's own check makes of a board (tools/own_board.py listing); ValueError with what is wrong."""
    found = subprocess.run([sys.executable, str(Path(tessera) / 'tools/own_board.py'), 'listing', str(folder)],
                           capture_output=True, text=True, timeout=120, env=clean())
    if found.returncode:
        raise ValueError((found.stderr.strip().splitlines() or ['it does not read'])[-1])
    return json.loads(found.stdout)


def read_entry(path):
    """boards/<id>.yaml, with the rules of a plugin's entry and a board's id."""
    if not ID.fullmatch(Path(path).stem):
        raise SystemExit(f'{Path(path).name}: the file is named after the board\'s id, small letters, digits and dashes')
    entry = check_entry(path, named=False)
    if 'topics' in entry:
        raise SystemExit(f'{Path(path).name}: a board has no topics')
    return entry


def board(path, tessera):
    """An entry at the release it stands for now, as the list has it but for `built`."""
    entry = read_entry(path)
    repo, folder = normal_repo(entry['repo']), normal_path(entry.get('path'))
    owner, name = repo.split('/')[-2:]
    number = repo_id(repo)
    tag = entry.get('ref') or latest_release(owner, name)
    with tempfile.TemporaryDirectory() as tmp:
        clone(repo, f'refs/tags/{tag}' if not entry.get('ref') else tag, tmp)
        sha, date = subprocess.run(['git', '-C', tmp, 'log', '-1', '--format=%H %cs'], check=True, capture_output=True,
                                   text=True).stdout.split()
        found = look(tessera, folder_in(tmp, folder))
    shape, own = found['shape'], found['shape']['own']
    if own['id'] != Path(path).stem:
        raise ValueError(f'its tessera-board.yaml says id {own["id"]}')
    side = shape['orientations']['landscape']
    return {'id': own['id'], 'repo': repo, 'repo_id': number, 'path': folder, 'maintainer': str(entry['maintainer']),
            'photo': found['photo'], 'release': {'version': own['version'], 'sha': sha, 'date': date, 'tag': tag},
            'about': {'name': shape['catalog']['name'], 'model': shape['catalog']['model'],
                      **{key: own[key] for key in ('works', 'does_not_work', 'not_tested')}},
            'chip': shape['chip'], 'touch': shape['catalog']['touch'] or '',
            'glass': {**{key: side[key] for key in ('width', 'height', 'columns', 'rows')}, 'inch': shape['catalog']['inch']},
            'changelog': found['changelog']}


def due(found, before, tries, version):
    """Whether a release has to be built now."""
    sha = found['release']['sha']
    if before and before['release']['sha'] == sha and before['built']['tessera'] == version:
        return False
    tried = tries.get(found['id'])
    return not (tried and tried['sha'] == sha and tried['tessera'] == version
                and now() - datetime.fromisoformat(tried['at'].replace('Z', '+00:00')) < AGAIN)


def plan(tessera, only=None):
    """{'tessera', 'boards': {id: entry}, 'build': [ids], 'problems': {id: why}} as it stands now."""
    old = read_list()
    _, moves = read_rules()
    version = version_of(tessera)
    listed, claims, tries = {b['id']: b for b in old.get('boards') or []}, old.get('claims') or {}, old.get('tries') or {}
    out = {'tessera': version, 'boards': {}, 'build': [], 'problems': {}, 'gone': []}
    for path in [Path(p) for p in only] if only else sorted((ROOT / 'boards').glob('*.yaml')):
        ident = path.stem
        try:
            found = board(path, tessera)
            if problem := claim_problem(found, claims, moves):
                raise ValueError(problem.replace('transfers.yaml', 'boards.yaml'))
        except (SystemExit, subprocess.SubprocessError, OSError, ValueError, KeyError) as error:
            if isinstance(error, urllib.error.HTTPError) and error.code == 404:
                out['gone'].append(ident)
                error = 'its repository is not there, or it has no release'
            out['problems'][ident] = str(error)
            print(f'{ident}: {error}', file=sys.stderr)
            continue
        out['boards'][ident] = found
        if only or due(found, listed.get(ident), tries, version):
            out['build'].append(ident)
    return out


def publish(planned, results, old, entries, blocked):
    """(the new list, what a maker has to hear: [(id, title, text)]). `entries`: the ids of boards/."""
    version, at = planned['tessera'], stamp()
    listed, tries = {b['id']: b for b in old.get('boards') or []}, dict(old.get('tries') or {})
    boards, news = [], []
    for ident in entries:
        before, found = listed.get(ident), planned['boards'].get(ident)
        ended = results.get(ident) if ident in planned['build'] else None
        if found is None:
            if before and ident not in planned['gone']:
                boards.append(before)   # not read this time: what was built stands
            continue
        release = found['release']
        if ended == 'success':
            boards.append({**found, 'built': {'tessera': version, 'at': at}, **since(before, release, version)})
            tries.pop(ident, None)
            continue
        same = bool(before) and before['release']['sha'] == release['sha']
        if ended == 'failure':
            told_before = tries.get(ident) or {}
            if [told_before.get(key) for key in ('sha', 'tessera', 'ended')] != [release['sha'], version, 'failure']:
                news.append((ident, f'Board {ident}: {release["version"]} does not build with Tessera {version}',
                             told(found, version, before, same)))
            if same:
                before = {**before, 'waits': {'tessera': version}}
        if ended:   # a build that was stopped says nothing of the board, but it is not started every hour either
            tries[ident] = {'sha': release['sha'], 'tessera': version, 'at': at, 'ended': ended}
        if same:
            # What the maker says of it is in the release, so only where it stands can have changed.
            boards.append({**before, 'maintainer': found['maintainer'], 'repo': found['repo'], 'repo_id': found['repo_id']})
        elif before:
            boards.append(before)
    claims = {**(old.get('claims') or {}), **{b['id']: {key: b[key] for key in ('repo', 'repo_id', 'path')} for b in boards}}
    return {'format': 1, 'tessera': version, 'blocked': blocked, 'boards': boards, 'claims': dict(sorted(claims.items())),
            'tries': {ident: tries[ident] for ident in sorted(tries) if ident in entries}}, news


def since(before, release, version):
    """{'since': {'tessera'}}: from that Tessera on only this release is known to build, so a screen on an older one takes the
    board and the new Tessera together (the app: community_boards.CommunityBoards.held)."""
    if before and before['release']['sha'] != release['sha'] and before['built']['tessera'] != version:
        return {'since': {'tessera': version}}
    return {'since': before['since']} if before and before.get('since') else {}


def told(found, version, before, same):
    release = found['release']
    if same:
        means = 'People who have this board keep the firmware they have; the app offers them no update until a release of yours builds.'
    elif before:
        means = f'The Boards page keeps {before["release"]["version"]}, the release before it.'
    else:
        means = 'It is not on the Boards page yet.'
    return (f'@{found["maintainer"]}, release {release["version"]} of `{found["id"]}` ({found["repo"]}) does not build with Tessera '
            f'{version}. {means}\n\nThe log is in the run linked below, under "build {found["id"]}". The board helper of the Tessera app '
            '(Plugins > Boards > Your screen isn\'t here?) builds it on your own computer: `tools/own_board.py try`. Publish a new '
            'release when it is mended; it is picked up within the hour. The same release is tried again every day.')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('what', choices=('plan', 'fetch', 'publish'))
    parser.add_argument('--tessera')
    parser.add_argument('--plan', default='plan.json')
    parser.add_argument('--results')
    parser.add_argument('--news', help='publish: where to write what the makers have to hear, as JSON')
    parser.add_argument('--id')
    parser.add_argument('--out')
    parser.add_argument('--entries', nargs='+')
    args = parser.parse_args()
    if args.what == 'plan':
        found = plan(args.tessera, args.entries)
        Path(args.out or 'plan.json').write_text(json.dumps(found), encoding='utf-8')
        print(f'{len(found["boards"])} boards read, to build: {", ".join(found["build"]) or "none"}')
        if args.entries and found['problems']:
            raise SystemExit(f'not listed: {", ".join(found["problems"])} (the reasons are above)')
        return
    planned = json.loads(Path(args.plan).read_text(encoding='utf-8'))
    if args.what == 'fetch':
        found = planned['boards'][args.id]
        with tempfile.TemporaryDirectory() as tmp:
            clone(found['repo'], found['release']['sha'], tmp)
            Path(args.out).mkdir(parents=True)
            for file in folder_in(tmp, found['path']).iterdir():
                if file.is_file() and not file.is_symlink():
                    (Path(args.out) / file.name).write_bytes(file.read_bytes())
        return
    old = read_list()
    results = json.loads(Path(args.results).read_text(encoding='utf-8')) if args.results else {}
    listed, news = publish(planned, results, old, [path.stem for path in sorted((ROOT / 'boards').glob('*.yaml'))], read_rules()[0])
    if args.news:
        Path(args.news).write_text(json.dumps(news), encoding='utf-8')
    if {key: value for key, value in old.items() if key != 'generated'} == listed:
        print('community-boards.json unchanged')
        return
    LIST.write_text(json.dumps({'format': 1, 'generated': stamp(), **listed}, indent=1, ensure_ascii=False) + '\n', encoding='utf-8')
    print(f'community-boards.json: {len(listed["boards"])} boards')


if __name__ == '__main__':
    main()
