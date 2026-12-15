#!/usr/bin/env python3
"""Report missing build/runtime inputs without downloading or modifying anything."""
import argparse
import json
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEPENDENCIES = {
    'zlib': ('CMakeLists.txt', 'contrib/minizip/unzip.c', 'contrib/minizip/ioapi.c'),
    'SDL3': ('CMakeLists.txt',), 'glfw': ('CMakeLists.txt',),
    'openal-soft': ('CMakeLists.txt',), 'mbedtls': ('CMakeLists.txt', 'include/mbedtls/ssl.h'),
    'stb': ('stb_image.h',), 'glad': ('CMakeLists.txt', 'include/glad/glad.h'),
}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler', default='g++', help='Native MinGW32 compiler executable')
    parser.add_argument('--runtime-dir', type=pathlib.Path, default=ROOT / 'bin/gcc32-legacy-release')
    parser.add_argument('--require-runtime', action='store_true', help='Also require the game, launcher and assets.pak')
    args = parser.parse_args()
    missing = [f'external/{name}/{file}' for name, files in DEPENDENCIES.items() for file in files if not (ROOT / 'external' / name / file).is_file()]
    tools = {name: shutil.which(name) for name in ('cmake', 'ninja', args.compiler)}
    machine = None
    if tools[args.compiler]:
        result = subprocess.run([tools[args.compiler], '-dumpmachine'], capture_output=True, text=True, check=False)
        if result.returncode == 0:
            machine = result.stdout.strip()
    # The Windows preset uses the native MinGW32 executable, not Linux or MSYS GCC.
    compiler_ok = machine is not None and machine.startswith(('i686-', 'i586-', 'i386-')) and 'mingw' in machine
    missing_runtime = [name for name in ('OptiCraft.exe', 'OptiCraftLauncher.exe', 'assets.pak', 'proto.pak') if not (args.runtime_dir / name).is_file()]
    ready = not missing and all(tools.values()) and compiler_ok
    print(json.dumps({'missing_build_files': missing, 'tools': tools, 'compiler_target': machine,
                      'windows_x86_compiler_ok': compiler_ok, 'build_inputs_present': ready,
                      'missing_runtime_files': missing_runtime, 'runtime_dir': str(args.runtime_dir),
                      'note': 'Presence checks only; not a compilation, a provenance check or a runtime certification.'}, indent=2))
    return 0 if ready and (not args.require_runtime or not missing_runtime) else 1

if __name__ == '__main__':
    sys.exit(main())
