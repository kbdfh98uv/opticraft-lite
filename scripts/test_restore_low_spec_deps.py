#!/usr/bin/env python3
"""Offline tests using synthetic Git repos (no network)."""
import pathlib
import subprocess
import tempfile
import unittest
from restore_low_spec_deps import restore


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args], stderr=subprocess.DEVNULL).decode().strip()


def init(repo):
    repo.mkdir()
    git(repo, 'init')
    git(repo, 'config', 'user.name', 'LowSpec Test')
    git(repo, 'config', 'user.email', 'test@example.invalid')


def commit(repo):
    git(repo, 'add', '.')
    git(repo, 'commit', '-m', 'fixture')
    return git(repo, 'rev-parse', 'HEAD')


class RestoreTests(unittest.TestCase):
    def test_exact_export_and_rejections(self):
        with tempfile.TemporaryDirectory() as temp:
            base = pathlib.Path(temp)
            dep, upstream, target = [base/n for n in ('dep', 'upstream', 'target')]
            init(dep)
            (dep/'CMakeLists.txt').write_text('# exact revision\n')
            dep_sha = commit(dep)
            init(upstream)
            git(upstream, '-c', 'protocol.file.allow=always', 'submodule', 'add', str(dep), 'external/fixture')
            sha = commit(upstream)
            target.mkdir()
            args = (upstream, target, sha, ('fixture',), {'fixture': ('CMakeLists.txt',)})
            with self.assertRaises(ValueError):
                restore(upstream, target, '0'*40, ('fixture',), {'fixture': ('CMakeLists.txt',)})
            sub = upstream/'external/fixture'
            (sub/'CMakeLists.txt').write_text('# dirty\n')
            with self.assertRaises(ValueError):
                restore(*args)
            git(sub, 'checkout', '--', 'CMakeLists.txt')
            (sub/'untracked.tmp').write_text('not part of source')
            manifest = restore(*args)
            self.assertEqual(manifest['submodules']['fixture'], dep_sha)
            self.assertEqual((target/'external/fixture/CMakeLists.txt').read_text(), '# exact revision\n')
            self.assertFalse((target/'external/fixture/untracked.tmp').exists())
            self.assertFalse((target/'external/fixture/.git').exists())
            with self.assertRaises(ValueError):
                restore(*args)


if __name__ == '__main__':
    unittest.main()
