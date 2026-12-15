#!/usr/bin/env python3
"""Fetch the verified upstream revision and restore its exact submodules.
No assets are downloaded. No existing dependency is overwritten.
"""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile
from restore_low_spec_deps import restore, ROOT, UPSTREAM_COMMIT, NAMES
from low_spec_preflight import DEPENDENCIES

UPSTREAM_URL = 'https://github.com/erluza/OptiCraftHeritage.git'


def run(cwd, *args):
    subprocess.run(['git', '-C', str(cwd), *args], check=True)


def prepare(root=ROOT, url=UPSTREAM_URL, revision=UPSTREAM_COMMIT, names=NAMES, requirements=DEPENDENCIES):
    root = Path(root).resolve()
    missing = [(name, file) for name in names for file in requirements[name]
               if not (root/'external'/name/file).is_file()]
    if not missing:
        return {'status': 'PRESENT', 'note': 'Existing dependency files left untouched; use preflight and the build for verification.'}
    for name in names:
        dest = root/'external'/name
        if dest.exists() and (not dest.is_dir() or any(dest.iterdir())):
            raise ValueError(f'Partial dependency installation at {dest}; move it aside or complete it before automatic restoration.')
    with tempfile.TemporaryDirectory(prefix='oc-upstream-') as temp:
        repo = Path(temp)
        run(repo, 'init', '--quiet')
        run(repo, 'config', 'core.longpaths', 'true')
        run(repo, 'remote', 'add', 'origin', url)
        run(repo, 'fetch', '--depth=1', 'origin', revision)
        run(repo, 'checkout', '--quiet', '--detach', revision)
        run(repo, 'submodule', 'update', '--init', '--recursive', '--', *(f'external/{n}' for n in names))
        result = restore(repo, root, expected=revision, names=names, requirements=requirements)
        result['status'] = 'RESTORED'
        result['upstream_url'] = url
        (root/'LOW_SPEC_DEPENDENCIES.json').write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
        return result


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--checkout', type=Path, help='Use a pre-existing clean checkout instead of the network.')
    args = p.parse_args()
    try:
        result = restore(args.checkout, ROOT) if args.checkout else prepare()
        print(json.dumps(result, indent=2))
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        p.exit(1, f'ERROR: {e}\nNo partial package was declared ready.\n')

if __name__ == '__main__':
    main()
