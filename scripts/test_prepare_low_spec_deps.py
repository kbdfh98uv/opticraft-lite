#!/usr/bin/env python3
"""Exercise the download/checkout workflow using a temporary local remote."""
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
from prepare_low_spec_deps import prepare
from test_restore_low_spec_deps import init, git, commit

class PrepareTests(unittest.TestCase):
    def test_fetch_exact_revision_and_idempotence(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); dep=root/'dep'; upstream=root/'upstream'; target=root/'target'
            init(dep); (dep/'CMakeLists.txt').write_text('old revision\n'); old=commit(dep)
            init(upstream); git(upstream,'-c','protocol.file.allow=always','submodule','add',str(dep),'external/fixture'); sha=commit(upstream)
            (dep/'CMakeLists.txt').write_text('new revision\n'); commit(dep)
            git(upstream/'external/fixture','pull'); commit(upstream)
            target.mkdir()
            with patch.dict(os.environ, {'GIT_ALLOW_PROTOCOL':'file'}):
                result=prepare(target,str(upstream),sha,('fixture',),{'fixture':('CMakeLists.txt',)})
                self.assertEqual(result['status'],'RESTORED')
                self.assertEqual(result['submodules']['fixture'],old)
                self.assertEqual((target/'external/fixture/CMakeLists.txt').read_text(),'old revision\n')
                self.assertEqual(prepare(target,str(upstream),sha,('fixture',),{'fixture':('CMakeLists.txt',)})['status'],'PRESENT')
                (target/'external/fixture/CMakeLists.txt').unlink()
                (target/'external/fixture/keep.txt').write_text('do not delete')
                with self.assertRaises(ValueError):
                    prepare(target,str(upstream),sha,('fixture',),{'fixture':('CMakeLists.txt',)})
                self.assertEqual((target/'external/fixture/keep.txt').read_text(),'do not delete')

if __name__=='__main__':unittest.main()
