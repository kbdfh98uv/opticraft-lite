# LowSpec 0.4.0 — compact atlases and direct dynamic streaming

Built from the supplied 0.3.0 source archive. Keeps the launcher, mandatory Direct3D 9 option, four profiles, lossless chunk nibble storage, and existing multiplayer/account code.

## Texture memory and robustness

- PS2 and PSP profiles (environment profile 2 or 3, as passed by the launcher) now request managed A4R4G4B4 for non-high-precision terrain and item atlases only. A failed CreateTexture automatically retries A8R8G8B8. The two other profiles and all non-atlas/high-precision textures retain the original 32-bit format.
- Both whole mip uploads and sub-image updates use the actual texture format from GetLevelDesc. Conversion rounds each RGBA channel to four bits; alpha endpoints 0 and 255 are preserved, intermediate alpha/color values are quantized (maximum channel error 8). This is an optional visual trade-off, not lossless compression. 256x256 atlas payload: 256 KiB vs 128 KiB; driver copies and other resources are additional. Driver format support and actual residency are not certified.
- Uploads validate mip dimensions and sub-image bounds; mip allocation is bounded by the dimensions. Replacing a texture invalidates and refreshes both texture stage bindings, and a failed SetTexture is no longer marked successful in the state cache.
- PC Legacy now uses the existing PS2/PSP decoded-pixel hand-off cache: only the item atlas is retained, and a second reader consumes the entry rather than copying it. Font/colormap/dial pixel vectors are not persistently cached by this map. Actual process RAM has not been measured.

## Dynamic mesh rendering

The production renderDrawInterleaved path now describes the mesh, applies the draw state, then converts vertex data directly into the locked D3D9 dynamic ring. It does not allocate/fill/copy a static prepared CPU vector. The 0.2.0 NOOVERWRITE/DISCARD policy and 0.3.0 retained-buffer conversion are retained. No FVF or geometry changes. A 10,000-vertex basic mesh avoids one 320,000-byte intermediate payload and one copy; the actual savings depend on workload and driver. The prior prepared API remains for reference tests.

## Validation and build readiness

- 7/7 standalone portable tests passed in Release and 7/7 with ASan + UBSan in Debug. New actual texture-backend tests use a mock D3D9 device and cover quantization of all 256 channel values, pitch padding, subrect/mip updates, bad bounds, fallback, high precision, dual-stage rebinding and failed SetTexture retry. Mock mesh tests add 256 direct dynamic comparisons byte for byte across 128 combinations of primitive and vertex layout and ring reservations; prior retained and ring tests pass. Mock device does not implement real D3D rendering.
- RenderEngine.cpp passed Linux g++ syntax-only checks for PC Legacy and standard PC. Previously compiled standalone account and 1.8.9 protocol tests reran successfully; those are not live network tests.
- Added `.github/workflows/low-spec-tests.yml` for portable CI (not run remotely here). `python scripts/low_spec_preflight.py` reports required build inputs and, optionally with `--require-runtime`, missing EXEs and assets. It is a presence check, not a build. The full CMake configure was attempted again and failed due to six missing dependency trees and system OpenGL development files. The environment has native Linux GCC only; git download attempts cannot resolve the external host. No Windows build or driver testing was possible.

## Open work

Greedy meshing with repeat-correct atlas sampling and independent 3D/UI render resolution remain unimplemented; the PS2 greedy implementation depends on console-specific texture handling and cannot simply be enabled for D3D9. Further CPU/GPU optimization should be profiled. Restore matching upstream submodule revisions, build the Windows x86 executables, generate legally obtained assets with the existing generator, test save/load, LAN and authenticated online, and measure memory/FPS on target hardware. The original Legacy local simulation compromises still apply. This release is a source snapshot, not a certified playable release.
