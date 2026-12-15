import struct
import tempfile
import unittest
from pathlib import Path
from audit_retro_pe import PE, audit

def image():
    data=bytearray(2048); data[:2]=b'MZ';struct.pack_into('<I',data,60,128)
    data[128:132]=b'PE\0\0';struct.pack_into('<HHIIIHH',data,132,0x14c,1,0,0,0,224,0)
    opt=152;struct.pack_into('<H',data,opt,0x10b)
    struct.pack_into('<I',data,opt+28,0x400000)
    struct.pack_into('<HH',data,opt+40,5,1);struct.pack_into('<HH',data,opt+48,5,1)
    struct.pack_into('<I',data,opt+60,512);struct.pack_into('<I',data,opt+92,16)
    struct.pack_into('<4I',data,opt+224+8,1536,0x1000,1536,512)
    return data

def locate(rva): return rva-0x1000+512

def game():
    b=image()
    struct.pack_into('<II',b,152+104,0x1000,40)
    struct.pack_into('<5I',b,locate(0x1000),0x1060,0,0,0x1050,0x1070)
    b[locate(0x1050):locate(0x1050)+13]=b'KERNEL32.dll\0'
    struct.pack_into('<3I',b,locate(0x1060),0x1080,0x80000002,0)
    b[locate(0x1080)+2:locate(0x1080)+2+13]=b'GetTickCount\0'
    struct.pack_into('<II',b,152+96+13*8,0x1100,64)
    struct.pack_into('<8I',b,locate(0x1100),1,0x1140,0,0x1160,0x1150,0,0,0)
    b[locate(0x1140):locate(0x1140)+11]=b'USER32.dll\0'
    struct.pack_into('<2I',b,locate(0x1150),0x1170,0)
    b[locate(0x1170)+2:locate(0x1170)+2+12]=b'MessageBoxA\0'
    return b

def dll(name, second=True):
    b=image(); struct.pack_into('<II',b,152+96,0x1000,120)
    struct.pack_into('<IIHHIIIIIII',b,locate(0x1000),0,0,0,0,0,1,2,1,0x1050,0x1060,0x1070)
    struct.pack_into('<2I',b,locate(0x1050),0x1200,0x1204 if second else 0)
    struct.pack_into('<I',b,locate(0x1060),0x1080);struct.pack_into('<H',b,locate(0x1070),0)
    name=name.encode()+b'\0';b[locate(0x1080):locate(0x1080)+len(name)]=name
    return b

def forward_dll(name,target):
    b=dll(name)
    raw=target.encode()+b'\0'
    assert len(raw)<70
    struct.pack_into('<I',b,locate(0x1050),0x1090)
    # enlarge export directory to cover the forwarder string
    struct.pack_into('<II',b,152+96,0x1000,0x110)
    b[locate(0x1090):locate(0x1090)+len(raw)]=raw
    return b

def with_import(b, module, symbol, delayed=False):
    name=module.encode()+b'\0'
    symbol=symbol.encode()+b'\0'
    if delayed:
        struct.pack_into('<II',b,152+96+13*8,0x1300,64)
        struct.pack_into('<8I',b,locate(0x1300),1,0x1350,0,0x13a0,0x1370,0,0,0)
    else:
        struct.pack_into('<II',b,152+104,0x1300,40)
        struct.pack_into('<5I',b,locate(0x1300),0x1370,0,0,0x1350,0x13a0)
    b[locate(0x1350):locate(0x1350)+len(name)]=name
    struct.pack_into('<2I',b,locate(0x1370),0x1390,0)
    b[locate(0x1390)+2:locate(0x1390)+2+len(symbol)]=symbol
    return b


class Tests(unittest.TestCase):
    def test_inventory_and_reference(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);exe=root/'game.exe';exe.write_bytes(game())
            r=audit(exe)
            self.assertEqual(r['status'],'INVENTORY_ONLY')
            self.assertEqual(r['subsystem_header_version'],(5,1))
            self.assertEqual(r['imports'][0]['symbols'],['GetTickCount','#2'])
            self.assertEqual(r['delay_imports'][0]['symbols'],['MessageBoxA'])
            ref=root/'system32';ref.mkdir()
            (ref/'Kernel32.DLL').write_bytes(dll('GetTickCount',False))
            r=audit(exe,ref);self.assertEqual(r['missing_direct'][0]['missing_symbols'],['#2'])
            self.assertEqual(r['missing_delayed'][0]['dll'],'user32.dll')
            (ref/'Kernel32.DLL').write_bytes(dll('GetTickCount'))
            self.assertEqual(audit(exe,ref)['status'],'DELAY_IMPORTS_MISSING')
            (ref/'USER32.dll').write_bytes(dll('MessageBoxA'))
            r=audit(exe,ref);self.assertEqual(r['status'],'REFERENCE_EXPORTS_FOUND_NOT_RUNTIME_TESTED')
            self.assertFalse(r['runtime_certified'])
    def test_recursive_missing_transitive_and_forwarder(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);exe=root/'game.exe';exe.write_bytes(game())
            ref=root/'system';ref.mkdir()
            (ref/'kernel32.dll').write_bytes(forward_dll('GetTickCount','CORE.#2'))
            (ref/'user32.dll').write_bytes(with_import(dll('MessageBoxA'),'late.dll','Late'))
            # Root imports exist but the forwarder reaches a missing DLL.
            r=audit(exe,ref,True)
            self.assertFalse(r['missing_direct'])
            c=r['closure']
            self.assertEqual(c['status'],'REQUIRED_DEPENDENCIES_MISSING')
            self.assertEqual(c['required_failures'][0]['dll'],'core.dll')
            self.assertTrue(c['required_failures'][0]['forwarders'])
            self.assertEqual(c['conditional_failures'][0]['dll'],'late.dll')
            # Now core exists, but its own eager dependency is missing.
            (ref/'core.dll').write_bytes(with_import(dll('Core'),'helper.dll','Help'))
            c=audit(exe,ref,True)['closure']
            self.assertEqual(c['required_failures'][0]['dll'],'helper.dll')
            # Supply the application DLL separately.
            pkg=root/'package';pkg.mkdir()
            (pkg/'helper.dll').write_bytes(dll('Help'))
            c=audit(exe,ref,True,pkg)['closure']
            self.assertEqual(c['status'],'CONDITIONAL_DEPENDENCIES_MISSING')
            (ref/'late.dll').write_bytes(dll('Late'))
            c=audit(exe,ref,True,pkg)['closure']
            self.assertEqual(c['status'],'DEPENDENCY_EXPORTS_FOUND_NOT_RUNTIME_TESTED')
            self.assertFalse(c['runtime_certified'])

    def test_forward_cycle_and_mandatory_delay_traversal(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);exe=root/'game.exe';exe.write_bytes(game())
            ref=root/'system';ref.mkdir()
            (ref/'kernel32.dll').write_bytes(forward_dll('GetTickCount','CORE.Tick'))
            (ref/'core.dll').write_bytes(forward_dll('Tick','KERNEL32.GetTickCount'))
            (ref/'user32.dll').write_bytes(dll('MessageBoxA'))
            c=audit(exe,ref,True)['closure']
            self.assertIn('cycle',c['required_failures'][0]['reason'])
            # An eager import cycle itself is legal; only a broken forward
            # chain is a failure. Delay imports of eager DLLs are conditional.
            (ref/'kernel32.dll').write_bytes(with_import(dll('GetTickCount'),'core.dll','Tick'))
            (ref/'core.dll').write_bytes(with_import(dll('Tick'),'kernel32.dll','GetTickCount'))
            c=audit(exe,ref,True)['closure']
            self.assertFalse(c['required_failures'])
            (ref/'core.dll').write_bytes(with_import(dll('Tick'),'late.dll','Late',True))
            c=audit(exe,ref,True)['closure']
            self.assertFalse(c['required_failures'])
            self.assertEqual(c['conditional_failures'][0]['dll'],'late.dll')

    def test_invalid_conditional_pe_does_not_hide_required_results(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);exe=root/'game.exe';exe.write_bytes(game())
            ref=root/'system';ref.mkdir()
            (ref/'kernel32.dll').write_bytes(dll('GetTickCount'))
            (ref/'user32.dll').write_bytes(b'not a PE')
            c=audit(exe,ref,True)['closure']
            self.assertFalse(c['required_failures'])
            self.assertTrue(c['conditional_failures'])

    def test_reject_bad_images(self):
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/'bad.exe'
            for data in (b'MZ',game()[:800],image()[:500]):
                p.write_bytes(data)
                with self.assertRaises(ValueError): PE(p)
            data=game();struct.pack_into('<I',data,locate(0x1000),0xffffffff)
            p.write_bytes(data)
            with self.assertRaises(ValueError): audit(p)
    def test_reject_wrong_arch(self):
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/'bad.exe';b=image();struct.pack_into('<H',b,132,0x8664);p.write_bytes(b)
            with self.assertRaises(ValueError):PE(p)

if __name__=='__main__':unittest.main()
