#!/usr/bin/env python3
"""Local package gate: x86 PE executables and structurally valid asset packs.
No download and no runtime-certification claim. Never includes user data.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile
ROOT = Path(__file__).resolve().parents[1]


def verify_pe(path):
    # Parse the standard import directory instead of accepting a stub MZ/PE header.
    data = path.read_bytes()
    def u16(o): return struct.unpack_from('<H', data, o)[0]
    def u32(o): return struct.unpack_from('<I', data, o)[0]
    try:
        if len(data)<64 or data[:2]!=b'MZ': raise ValueError('missing DOS header')
        pe=u32(60); opt=pe+24
        if pe<64 or data[pe:pe+4]!=b'PE\0\0' or u16(pe+4)!=0x14c or u16(opt)!=0x10b:
            raise ValueError('not Windows x86 PE32')
        count=u16(pe+6); opt_size=u16(pe+20); sections=opt+opt_size
        if not 1<=count<=96 or opt_size<112 or sections+count*40>len(data) or u32(opt+92)<2:
            raise ValueError('invalid PE section or directory header')
        entry=u32(opt+16); imports_rva=u32(opt+104); imports_size=u32(opt+108)
        regions=[]
        for i in range(count):
            off=sections+i*40
            virtual_size,va,size,raw=struct.unpack_from('<4I',data,off+8)
            if size and raw+size>len(data): raise ValueError('truncated section')
            regions.append((va,raw,size,virtual_size))
        def locate(rva,n):
            for va,raw,size,_ in regions:
                if va<=rva and rva-va+n<=size: return raw+rva-va
            raise ValueError('RVA outside file-backed sections')
        locate(entry,1)
        if not imports_rva or imports_size<20 or imports_size>1024*1024:
            raise ValueError('invalid import directory')
        names=[]
        for offset in range(0,imports_size-19,20):
            pos=locate(imports_rva+offset,20)
            record=struct.unpack_from('<5I',data,pos)
            if not any(record): break
            nameoff=locate(record[3],1)
            stop=data.find(b'\0',nameoff,min(nameoff+260,len(data)))
            if stop<0: raise ValueError('unterminated DLL name')
            name=data[nameoff:stop].decode('ascii').lower()
            if not name.endswith('.dll') or any(c not in 'abcdefghijklmnopqrstuvwxyz0123456789_.-' for c in name):
                raise ValueError('invalid DLL name')
            locate(record[3],len(name)+1)
            names.append(name)
        else: raise ValueError('unterminated import directory')
        if not names: raise ValueError('empty import directory')
        # This build intentionally uses static third-party libraries. The ZIP
        # contains no runtime DLLs, so reject common accidental shared links.
        third_party=('libgcc','libstdc++','libwinpthread','libssp','libatomic','libgomp','libz','zlib','sdl','libopenal','openal','glfw','libglfw','mbedtls','mbedcrypto','mbedx509','libmbed')
        unexpected=[name for name in names if name.startswith(third_party)]
        if unexpected: raise ValueError(f'unpackaged runtime DLL imports: {unexpected}')
        return sorted(set(names))
    except (struct.error,UnicodeError,ValueError) as e:
        raise ValueError(f'{path}: {e}') from e


def verify_pak(path, required=()):
    length = path.stat().st_size
    with path.open('rb') as f:
        h = f.read(32)
        if len(h) != 32:
            raise ValueError(f'{path}: short header')
        magic, ver, count, table, names, nbytes, align, _ = struct.unpack('>4s7I', h)
        if magic != b'MCPK' or ver != 1 or not 0 < count <= 100000 or not 0 < nbytes <= 16*1024*1024 or not (32 <= table <= table+16*count <= names <= names+nbytes <= length):
            raise ValueError(f'{path}: invalid archive header')
        f.seek(table); records = f.read(count*16)
        f.seek(names); strings = f.read(nbytes)
        keys = set()
        last_hash = -1
        for digest, noff, offset, size in struct.iter_unpack('>4I', records):
            end = strings.find(b'\0', noff)
            if end <= noff or offset < names+nbytes or offset+size > length or digest < last_hash:
                raise ValueError(f'{path}: invalid record')
            name = strings[noff:end].lower()
            calc = 0x811c9dc5
            for b in name:
                calc = ((calc ^ b)*0x01000193)&0xffffffff
            if calc != digest or name in keys:
                raise ValueError(f'{path}: invalid or duplicate key')
            keys.add(name);last_hash=digest
        if set(required)-keys:
            raise ValueError(f'{path}: mandatory resources absent: {set(required)-keys}')
    return count


def sha256(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1024*1024),b''):
            h.update(block)
    return h.hexdigest()


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--bin',type=Path,default=ROOT/'bin/gcc32-legacy-release')
    p.add_argument('--output',type=Path,default=ROOT/'dist/OptiCraft-LowSpec-local.zip')
    p.add_argument('--executables-only', action='store_true', help='Package verified x86 PE images and protocol data without proprietary game assets.')
    args=p.parse_args()
    try:
        paths=[args.bin/n for n in ('OptiCraft.exe','OptiCraftLauncher.exe','proto.pak')]
        imports={f.name:verify_pe(f) for f in paths[:2]}
        if verify_pak(paths[2],(b'proto/bedrock.ocproto',b'proto/java_393.ocproto'))!=27:raise ValueError('Expected 27 protocol tables')
        if not args.executables_only:
            assets=args.bin/'assets.pak'
            verify_pak(assets,(b'assets/terrain.png',b'assets/gui/items.png',b'assets/font/default.png',b'assets/gui/gui.png',b'assets/gui/icons.png',b'assets/mob/char.png',b'assets/particles.png'))
            paths.append(assets)
            extra=args.bin/'newfeatures.pak'
            if extra.exists():verify_pak(extra);paths.append(extra)
        if args.output.resolve() in [f.resolve() for f in paths]:raise ValueError('Output overlaps input')
        args.output.parent.mkdir(parents=True,exist_ok=True)
        manifest={'version':'0.8.0-dev','status':'BUILD_ONLY_ASSETS_REQUIRED' if args.executables_only else 'FILE_CHECKS_ONLY_NOT_RUNTIME_CERTIFIED','files':{f.name:sha256(f) for f in paths},'standard_pe_imports':imports}
        with zipfile.ZipFile(args.output,'w',compression=zipfile.ZIP_DEFLATED) as z:
            for f in paths:z.write(f,f.name)
            for name in ('LICENSE','README_LOW_SPEC.md','LOW_SPEC_0.8.0.md','LOW_SPEC_0.7.0.md','LOW_SPEC_DEPENDENCIES.json','scripts/report_low_spec_perf.py','VERIFY-D3D9.bat'):
                if (ROOT/name).is_file():z.write(ROOT/name,name)
            z.writestr('BUILD_MANIFEST.json',json.dumps(manifest,indent=2))
        print(f'Local package created: {args.output} (runtime NOT certified; do not redistribute proprietary assets).')
    except (OSError,ValueError) as e:p.exit(1,f'ERROR: {e}\n')

if __name__=='__main__':main()
