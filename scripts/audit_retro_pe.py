#!/usr/bin/env python3
"""Read-only PE32 loader inventory and optional export check against a real x86 Windows reference."""
import argparse
import json
from pathlib import Path
import struct
import sys

class PE:
    def __init__(self, path):
        self.path = Path(path)
        self.data = self.path.read_bytes()
        if len(self.data) < 64 or self.data[:2] != b'MZ':
            raise ValueError(f'{path}: not an MZ image')
        pe, = self.unpack('<I', 60)
        if pe < 64 or self.data[pe:pe+4] != b'PE\0\0':
            raise ValueError(f'{path}: not a PE image (Win16 NE is not supported by this audit)')
        machine, count, _, _, _, size, _ = self.unpack('<HHIIIHH', pe+4)
        opt = pe+24
        if machine != 0x14c or self.unpack('<H', opt)[0] != 0x10b:
            raise ValueError(f'{path}: expected x86 PE32')
        if not 1 <= count <= 96 or size < 96 or opt+size+40*count > len(self.data):
            raise ValueError(f'{path}: invalid section/optional header')
        self.os_version = self.unpack('<HH', opt+40)
        self.subsystem_version = self.unpack('<HH', opt+48)
        self.image_base = self.unpack('<I', opt+28)[0]
        self.headers = self.unpack('<I', opt+60)[0]
        dirs = min(self.unpack('<I', opt+92)[0], (size-96)//8)
        self.directories = [self.unpack('<II', opt+96+8*i) for i in range(dirs)]
        self.sections = []
        for i in range(count):
            off = opt+size+i*40
            virtual_size, va, raw_size, raw = self.unpack('<IIII', off+8)
            if raw+raw_size > len(self.data):
                raise ValueError(f'{path}: truncated section')
            self.sections.append((va, raw_size, raw))

    def unpack(self, fmt, off):
        if off < 0 or off+struct.calcsize(fmt)>len(self.data):
            raise ValueError(f'{self.path}: truncated structure')
        return struct.unpack_from(fmt, self.data, off)

    def locate(self, rva, n):
        if rva < 0 or n < 0:
            raise ValueError(f'{self.path}: invalid RVA')
        if rva+n <= min(self.headers, len(self.data)):
            return rva
        for va, size, raw in self.sections:
            if va <= rva and rva-va+n <= size:
                return raw+rva-va
        raise ValueError(f'{self.path}: non-file-backed RVA {rva:#x}')

    def read(self, fmt, rva):
        return self.unpack(fmt, self.locate(rva, struct.calcsize(fmt)))

    def string(self, rva):
        first = self.locate(rva, 1)
        end = self.data.find(b'\0', first, min(first+4096, len(self.data)))
        if end < 0:
            raise ValueError(f'{self.path}: unterminated string')
        self.locate(rva, end-first+1)
        return self.data[first:end].decode('ascii')

    def directory(self, index):
        return self.directories[index] if index < len(self.directories) else (0,0)

    def imports(self, delayed=False):
        rva, size = self.directory(13 if delayed else 1)
        if not rva and not size:
            return []
        stride = 32 if delayed else 20
        if not rva or size < stride or size > 1024*1024:
            raise ValueError(f'{self.path}: invalid import directory')
        out = []
        for off in range(0, size-stride+1, stride):
            record = self.read('<8I' if delayed else '<5I', rva+off)
            if not any(record):
                return out
            if delayed:
                attrs, name, _, iat, table, *_ = record
                if attrs not in (0,1):
                    raise ValueError(f'{self.path}: unsupported delay import attributes')
                cvt = lambda val: val if attrs else val-self.image_base
                name, table = cvt(name), cvt(table or iat)
            else:
                table, _, _, name, iat = record
                table = table or iat
            dll = self.string(name).lower()
            if not dll.endswith('.dll') or '/' in dll or '\\' in dll:
                raise ValueError(f'{self.path}: invalid imported DLL {dll!r}')
            functions = []
            for i in range(65536):
                thunk, = self.read('<I', table+i*4)
                if not thunk:
                    break
                if thunk & 0x80000000:
                    functions.append(f'#{thunk&0xffff}')
                else:
                    if delayed and not attrs:
                        thunk -= self.image_base
                    self.locate(thunk,2)
                    functions.append(self.string(thunk+2))
            else:
                raise ValueError(f'{self.path}: unterminated thunk table')
            out.append({'dll':dll,'symbols':functions})
        raise ValueError(f'{self.path}: unterminated import directory')

    def exports(self):
        rva, size = self.directory(0)
        if not rva or size < 40:
            return set()
        _, _, _, _, _, base, nfunc, nname, funcs, names, ords = self.read('<IIHHIIIIIII',rva)
        if nfunc > 1000000 or nname > 1000000:
            raise ValueError(f'{self.path}: excessive export count')
        active = set(i for i in range(nfunc) if self.read('<I',funcs+4*i)[0])
        result = {f'#{base+i}' for i in active}
        for i in range(nname):
            nrva, = self.read('<I',names+4*i)
            ordinal, = self.read('<H',ords+2*i)
            if ordinal >= nfunc:
                raise ValueError(f'{self.path}: invalid export ordinal')
            if ordinal in active:
                result.add(self.string(nrva))
        # Forwarded functions count as exports; execution on the reference OS
        # is still mandatory (forwarder targets are not resolved here).
        return result


def audit(path, reference=None):
    pe = PE(path)
    imports = pe.imports()
    delayed = pe.imports(delayed=True)
    report = {'image': str(path), 'machine':'x86 PE32',
              'os_header_version': pe.os_version, 'subsystem_header_version': pe.subsystem_version,
              'imports': imports, 'delay_imports': delayed,
              'reference': str(reference) if reference is not None else None,
              'missing_direct':[], 'missing_delayed':[],
              'status':'INVENTORY_ONLY', 'runtime_certified':False}
    if reference is not None:
        directory = Path(reference)
        if not directory.is_dir():
            raise ValueError(f'{reference}: reference DLL directory does not exist')
        files = {p.name.lower(): p for p in directory.iterdir() if p.is_file() and p.suffix.lower()=='.dll'}
        cache = {}
        for category, entries in [('missing_direct',imports),('missing_delayed',delayed)]:
            for entry in entries:
                dll = entry['dll']
                if dll not in files:
                    report[category].append({'dll':dll,'reason':'DLL not found in reference'})
                    continue
                if dll not in cache:
                    cache[dll] = PE(files[dll]).exports()
                missing = sorted(set(entry['symbols'])-cache[dll])
                if missing:
                    report[category].append({'dll':dll,'missing_symbols':missing})
        report['status'] = ('DIRECT_IMPORTS_MISSING' if report['missing_direct'] else
                            'DELAY_IMPORTS_MISSING' if report['missing_delayed'] else
                            'REFERENCE_EXPORTS_FOUND_NOT_RUNTIME_TESTED')
    return report


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('image', type=Path, nargs='+')
    ap.add_argument('--reference-dlls', type=Path,
                    help='Directory of legitimate x86 DLLs from the target OS; read locally, never uploaded.')
    args = ap.parse_args()
    try:
        reports = [audit(image,args.reference_dlls) for image in args.image]
    except (OSError, ValueError, UnicodeError, struct.error) as exc:
        ap.exit(1,f'ERROR: {exc}\n')
    print(json.dumps(reports,indent=2))
    # Delayed imports are reported, not automatic loader failures. They can
    # still fail when a code path reaches them.
    return 1 if any(r['missing_direct'] for r in reports) else 0

if __name__ == '__main__':
    sys.exit(main())
