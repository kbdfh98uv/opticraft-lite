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

    def export_entries(self):
        """Map exported names/ordinals to forwarder strings or None."""
        rva, size = self.directory(0)
        if not rva or size < 40:
            return {}
        _, _, _, _, _, base, nfunc, nname, funcs, names, ords = self.read('<IIHHIIIIIII',rva)
        if nfunc > 1000000 or nname > 1000000:
            raise ValueError(f'{self.path}: excessive export count')
        active = {}
        for i in range(nfunc):
            address, = self.read('<I',funcs+4*i)
            if address:
                forward = None
                if rva <= address < rva + size:
                    forward = self.string(address)
                    if len(forward)+1 > rva+size-address:
                        raise ValueError(f'{self.path}: forwarder extends outside export directory')
                active[i] = forward
        result = {f'#{base+i}': forward for i,forward in active.items()}
        for i in range(nname):
            nrva, = self.read('<I',names+4*i)
            ordinal, = self.read('<H',ords+2*i)
            if ordinal >= nfunc:
                raise ValueError(f'{self.path}: invalid export ordinal')
            if ordinal in active:
                result[self.string(nrva)] = active[ordinal]
        return result

    def exports(self):
        return set(self.export_entries())


def dll_index(directory):
    directory = Path(directory)
    if not directory.is_dir():
        raise ValueError(f'{directory}: reference DLL directory does not exist')
    files = {}
    for path in directory.iterdir():
        if path.is_file() and path.suffix.lower()=='.dll':
            key = path.name.lower()
            # Windows filenames are case-insensitive; ambiguous reference
            # snapshots on a case-sensitive host are not usable evidence.
            if key in files:
                raise ValueError(f'{directory}: duplicate DLL name {key}')
            files[key] = path
    return files


def audit_closure(root, reference, bundle=None):
    """Inspect eager and conditional imports, recursively, without executing DLLs.

    The reference directory takes precedence when a name is also supplied in
    the optional package directory. This is a deterministic audit rule, not a
    simulation of Windows' complete loader/search-path policy.
    """
    files = dll_index(reference)
    if bundle is not None:
        files = {**dll_index(bundle), **files}
    cache = {}
    exports = {}
    queue = [(root.path, False)]
    visited = set()
    missing = {False: [], True: []}
    edges = set()
    max_images = 512

    def image(path):
        if path not in cache:
            if len(cache) >= max_images:
                raise ValueError('dependency graph exceeds 512 images')
            cache[path] = root if path == root.path else PE(path)
        return cache[path]

    def issue(path, dll, symbol, conditional, reason, forwarders=()):
        missing[conditional].append({'from':str(path), 'dll':dll, 'symbol':symbol,
                                     'reason':reason, 'forwarders':list(forwarders)})

    def enqueue(path, dll, conditional):
        candidate = files.get(dll)
        if candidate is None:
            return None
        e = (str(path),str(candidate),conditional)
        if e not in edges:
            edges.add(e)
            queue.append((candidate,conditional))
        return candidate

    def check_symbol(path, dll, symbol, conditional):
        origin = path
        chain = []
        seen = set()
        while True:
            if (dll,symbol) in seen or len(chain) >= 64:
                issue(origin,dll,symbol,conditional,'forwarder cycle or depth limit',chain)
                return
            seen.add((dll,symbol))
            candidate = enqueue(path,dll,conditional)
            if candidate is None:
                issue(origin,dll,symbol,conditional,'DLL not found',chain);return
            if candidate not in exports:
                try:
                    exports[candidate] = image(candidate).export_entries()
                except (OSError, ValueError, UnicodeError, struct.error) as exc:
                    # An absent or unusable direct dependency is a failure;
                    # a bad delay dependency is recorded as conditional.
                    issue(origin,dll,symbol,conditional,f'unreadable PE: {exc}',chain);return
            table = exports[candidate]
            if symbol not in table:
                issue(origin,dll,symbol,conditional,'export not found',chain);return
            target = table[symbol]
            if target is None:
                return
            chain.append(f'{dll}!{symbol} -> {target}')
            mod, dot, next_symbol = target.rpartition('.')
            if not dot or not mod or not next_symbol or any(c in mod for c in '/\\:'):
                issue(origin,dll,symbol,conditional,'invalid export forwarder',chain);return
            if next_symbol.startswith('#') and (not next_symbol[1:].isdigit() or int(next_symbol[1:])>65535):
                issue(origin,dll,symbol,conditional,'invalid forwarded ordinal',chain);return
            path = candidate
            dll = mod.lower() if mod.lower().endswith('.dll') else mod.lower()+'.dll'
            symbol = next_symbol

    cursor = 0
    while cursor < len(queue):
        path, conditional = queue[cursor]
        cursor += 1
        node = (path,conditional)
        if node in visited:
            continue
        visited.add(node)
        try:
            pe = image(path)
            tables = [(pe.imports(),conditional), (pe.imports(delayed=True),True)]
        except (OSError, ValueError, UnicodeError, struct.error) as exc:
            issue(path,path.name,None,conditional,f'unreadable PE imports: {exc}')
            continue
        for entries, mode in tables:
            for entry in entries:
                dll = entry['dll']
                # Empty thunk tables still name a module.
                if not entry['symbols']:
                    if enqueue(path,dll,mode) is None:
                        issue(path,dll,None,mode,'DLL not found')
                for symbol in dict.fromkeys(entry['symbols']):
                    check_symbol(path,dll,symbol,mode)

    return {'status': 'REQUIRED_DEPENDENCIES_MISSING' if missing[False] else
                      'CONDITIONAL_DEPENDENCIES_MISSING' if missing[True] else
                      'DEPENDENCY_EXPORTS_FOUND_NOT_RUNTIME_TESTED',
            'required_failures':missing[False], 'conditional_failures':missing[True],
            'images':[{'path':str(path),'conditional':cond}
                      for path,cond in sorted(visited,key=lambda x:(str(x[0]),x[1]))],
            'edges':[{'from':a,'to':b,'conditional':c} for a,b,c in sorted(edges)],
            'runtime_certified':False}


def audit(path, reference=None, recursive=False, bundle=None):
    pe = PE(path)
    imports = pe.imports()
    delayed = pe.imports(delayed=True)
    report = {'image': str(path), 'machine':'x86 PE32',
              'os_header_version': pe.os_version, 'subsystem_header_version': pe.subsystem_version,
              'imports': imports, 'delay_imports': delayed,
              'reference': str(reference) if reference is not None else None,
              'missing_direct':[], 'missing_delayed':[],
              'status':'INVENTORY_ONLY', 'runtime_certified':False}
    if (recursive or bundle is not None) and reference is None:
        raise ValueError('recursive/package audit requires a reference DLL directory')
    if reference is not None:
        files = dll_index(reference)
        if bundle is not None:
            files = {**dll_index(bundle), **files}
        cache = {}
        for category, entries in [('missing_direct',imports),('missing_delayed',delayed)]:
            for entry in entries:
                dll = entry['dll']
                if dll not in files:
                    report[category].append({'dll':dll,'reason':'DLL not found in reference'})
                    continue
                if dll not in cache:
                    try:
                        cache[dll] = PE(files[dll]).exports()
                    except (OSError, ValueError, UnicodeError, struct.error) as exc:
                        if not recursive:
                            raise
                        report[category].append({'dll':dll,'reason':f'unreadable PE: {exc}'})
                        continue
                missing = sorted(set(entry['symbols'])-cache[dll])
                if missing:
                    report[category].append({'dll':dll,'missing_symbols':missing})
        report['status'] = ('DIRECT_IMPORTS_MISSING' if report['missing_direct'] else
                            'DELAY_IMPORTS_MISSING' if report['missing_delayed'] else
                            'REFERENCE_EXPORTS_FOUND_NOT_RUNTIME_TESTED')
        if recursive:
            report['closure'] = audit_closure(pe, reference, bundle)
    return report


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('image', type=Path, nargs='+')
    ap.add_argument('--reference-dlls', type=Path,
                    help='Directory of legitimate x86 DLLs from the target OS; read locally, never uploaded.')
    ap.add_argument('--recursive', action='store_true',
                    help='Inspect dependencies and forwarded exports recursively.')
    ap.add_argument('--package-dlls', type=Path,
                    help='Explicit optional directory of application DLLs (requires --recursive).')
    args = ap.parse_args()
    if args.recursive and args.reference_dlls is None:
        ap.error('--recursive requires --reference-dlls')
    if args.package_dlls is not None and not args.recursive:
        ap.error('--package-dlls requires --recursive')
    try:
        reports = [audit(image,args.reference_dlls,args.recursive,args.package_dlls) for image in args.image]
    except (OSError, ValueError, UnicodeError, struct.error) as exc:
        ap.exit(1,f'ERROR: {exc}\n')
    print(json.dumps(reports,indent=2))
    # Delayed imports are reported, not automatic loader failures. They can
    # still fail when a code path reaches them.
    return 1 if any(r['missing_direct'] or r.get('closure',{}).get('required_failures') for r in reports) else 0

if __name__ == '__main__':
    sys.exit(main())
