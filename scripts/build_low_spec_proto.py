#!/usr/bin/env python3
"""Pack only the protocol tables already supplied in the original source ZIP."""
from pathlib import Path
import shutil
import struct
import sys
import tempfile
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from build_assets_gui import build_pak


def main():
    src = ROOT / 'resources/proto'
    tables = sorted(src.glob('*.ocproto'))
    if len(tables) != 27:
        raise ValueError(f'Expected the original 27 tables, found {len(tables)}')
    with tempfile.TemporaryDirectory() as tmp:
        staging = Path(tmp) / 'proto'
        staging.mkdir()
        for f in tables:
            with f.open('rb') as stream:
                magic, = struct.unpack('<I', stream.read(4))
            if magic != 0x5250434F:
                raise ValueError(f'Invalid table: {f}')
            shutil.copyfile(f, staging / f.name)
        output = src / 'proto.pak'
        n, size = build_pak(tmp, str(output), 16)
        print(f'{n} tables, {size} bytes: {output}')

if __name__ == '__main__':
    main()
