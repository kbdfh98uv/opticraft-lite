#!/usr/bin/env python3
"""Restore the exact dependency revisions from a clean local upstream checkout.
No downloads, checkout changes or overwrites of existing dependencies.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from low_spec_preflight import DEPENDENCIES

UPSTREAM_COMMIT = '5692302d45474beafa0c0ed5428a8ef570c96508'
ROOT = Path(__file__).resolve().parents[1]
NAMES = tuple(n for n in DEPENDENCIES if n != 'glad')


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args])


def entries(repo, *paths):
    cmd = ['ls-tree', '-r', '-z', 'HEAD']
    if paths:
        cmd += ['--', *paths]
    for item in git(repo, *cmd).split(b'\0'):
        if not item:
            continue
        meta, name = item.split(b'\t', 1)
        mode, kind, sha = meta.decode('ascii').split()
        yield mode, kind, sha, os.fsdecode(name)


def verify_checkout(repo, expected):
    actual = git(repo, 'rev-parse', 'HEAD').decode().strip()
    if actual != expected:
        raise ValueError(f'{repo}: expected {expected}, found {actual}')
    # In particular, don't copy files locally modified by an unknown patch.
    if git(repo, 'status', '--porcelain', '--untracked-files=no', '--ignore-submodules=all').strip():
        raise ValueError(f'{repo}: tracked files have local changes')


def export_tree(repo, expected, dest):
    verify_checkout(repo, expected)
    dest.mkdir(parents=True, exist_ok=True)
    for mode, kind, sha, name in entries(repo):
        src, out = repo / name, dest / name
        if not out.resolve().is_relative_to(dest.resolve()):
            raise ValueError(f'Unsafe path: {name}')
        if kind == 'commit' and mode == '160000':
            if not (src / '.git').exists():
                raise ValueError(f'Uninitialized nested submodule: {src}')
            export_tree(src, sha, out)
        elif kind == 'blob':
            out.parent.mkdir(parents=True, exist_ok=True)
            if mode == '120000':
                # Materialize a tracked file link on Windows too. Never read
                # an external path; fail explicitly for directory links.
                target = git(repo, 'cat-file', 'blob', sha).decode().strip()
                src = (src.parent / target).resolve()
                if not src.is_relative_to(repo.resolve()) or not src.is_file():
                    raise ValueError(f'Unsupported link: {name} -> {target}')
                rel = src.relative_to(repo.resolve()).as_posix()
                if not git(repo, 'ls-files', '--error-unmatch', '--', rel).strip():
                    raise ValueError(f'Untracked link target: {rel}')
            shutil.copy2(src, out)
        else:
            raise ValueError(f'Unexpected Git tree entry: {name} ({kind})')


def restore(upstream, root, expected=UPSTREAM_COMMIT, names=NAMES, requirements=DEPENDENCIES):
    upstream, root = upstream.resolve(), root.resolve()
    verify_checkout(upstream, expected)
    if upstream == root:
        raise ValueError('Use a separate original checkout.')
    external = root / 'external'
    external.mkdir(exist_ok=True)
    links = {name: sha for mode, kind, sha, name in entries(upstream, 'external')
             if mode == '160000' and kind == 'commit'}
    revisions = {}
    for name in names:
        src = upstream / 'external' / name
        dest = external / name
        if dest.exists() and (not dest.is_dir() or any(dest.iterdir())):
            raise ValueError(f'Refusing to overwrite non-empty dependency: {dest}')
        if not (src / '.git').exists() or f'external/{name}' not in links:
            raise ValueError(f'Missing original submodule: {src}')
        revisions[name] = links[f'external/{name}']
    with tempfile.TemporaryDirectory(prefix='.restore-', dir=external) as tmp:
        staging = Path(tmp)
        for name, sha in revisions.items():
            export_tree(upstream / 'external' / name, sha, staging / name)
            for file in requirements[name]:
                if not (staging / name / file).is_file():
                    raise ValueError(f'Missing required file: {name}/{file}')
        # Commit only after validating every submodule. Empty destinations
        # can be removed safely. A later invocation never overwrites content.
        for name in revisions:
            dest = external / name
            if dest.exists():
                dest.rmdir()
            (staging / name).rename(dest)
    manifest = {'upstream_commit': expected, 'submodules': revisions,
                'note': 'Tracked files exported from verified local checkout; no Windows build certification.'}
    (root / 'LOW_SPEC_DEPENDENCIES.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
    return manifest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('upstream', type=Path, help='Original repository checkout at '+UPSTREAM_COMMIT)
    args = parser.parse_args()
    try:
        print(json.dumps(restore(args.upstream, ROOT), indent=2))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'ERROR: {error}\n')


if __name__ == '__main__':
    main()
