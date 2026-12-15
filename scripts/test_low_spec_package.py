from pathlib import Path
import struct
import tempfile
from package_low_spec import verify_pe

def fixture(dll):
    b=bytearray(1024); b[:2]=b'MZ'; struct.pack_into('<I',b,60,128); b[128:132]=b'PE\0\0'
    struct.pack_into('<HH',b,132,0x14c,1);struct.pack_into('<H',b,148,224)
    opt=152;struct.pack_into('<H',b,opt,0x10b);struct.pack_into('<I',b,opt+16,0x1000);struct.pack_into('<I',b,opt+92,16);struct.pack_into('<II',b,opt+104,0x1020,40)
    struct.pack_into('<4I',b,opt+224+8,512,0x1000,512,512)
    struct.pack_into('<5I',b,544,0x1080,0,0,0x1060,0x1090)
    b[608:608+len(dll)]=dll;return b
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/'fixture.exe';p.write_bytes(fixture(b'KERNEL32.dll'));assert verify_pe(p)==['kernel32.dll']
    for b in [b'MZ',fixture(b'libwinpthread-1.dll'),fixture(b'KERNEL32.dll')[:700]]:
        p.write_bytes(b)
        try: verify_pe(p)
        except ValueError: pass
        else: raise AssertionError('invalid or unpackaged DLL fixture accepted')
print('PE import parsing and package rejection: PASS (synthetic fixtures, not executables)')
