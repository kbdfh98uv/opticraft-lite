# LowSpec 0.2.0 — Direct3D 9 streaming and memory

All 0.1.0 launcher/game changes are preserved. The user-selected profile now also sets the native D3D9 buffer/cache budgets through OPTICRAFT_D3D9_PROFILE (0–3). No network or login code changed.

| Profile | Initial dynamic VB | Maximum merged geometry cache (logical payload) | Maximum merged batch | Cache entries |
|---|---:|---:|---:|---:|
| Balanced | 512 KiB | 12 MiB | 3 MiB | 12 |
| Old PC | 256 KiB | 6 MiB | 2 MiB | 8 |
| PS2 | 128 KiB | 3 MiB | 1 MiB | 6 |
| PSP extreme | 128 KiB | 1 MiB | 512 KiB | 4 |

The dynamic VB grows when a single draw requires more capacity. The merged cache limits account for vertex payloads, not all D3D allocations, driver copies or the game RSS. PSP extreme lowers the logical cache ceiling by 11 MiB (91.7%); it can increase draw calls on some scenes. The profile does not disable multiplayer or change wire protocols.

- The actual D3D9 mesh path now appends into a stride-aligned ring with NOOVERWRITE and uses DISCARD on wrap, on first use, or when the old driver rejects NOOVERWRITE. The starting vertex is applied to indexed and nonindexed draws; no stream-offset capability needed. Upload byte count is unchanged; fewer DISCARD locks is the intended benefit. Default-pool VB is explicitly unbound before releasing it and its cursor is reset.
- Shared quad indices are sized and draw calls split according to MaxPrimitiveCount and MaxVertexIndex, instead of assuming all hardware accepts 32,766 primitives per batch. Nonquad primitive splitting is unchanged.
- Merged terrain cache evicts before allocating, and discards entries referencing a rebuilt display list. Existing order of drawing and fallback to individual meshes are preserved.
- Added conversion overflow checks. No shader requirement, texture compression, resolution scaler or world-generation changes were introduced in 0.2.0.

## Tests
Run `cmake -S tools/low-spec-launcher -B build/low-spec-tests`, `cmake --build build/low-spec-tests`, then `ctest --test-dir build/low-spec-tests --output-on-failure`.
Portable tests: 4/4 PASS on Linux. 40,000 allocation simulations (mixed strides). The actual PcD3D9Mesh.cpp was compiled and executed against a test-only D3D9 device double: quad cap splitting, upload contents, offset and stride changes, NOOVERWRITE rejection, release/recreation. The double is not a real Windows SDK or driver. The display-list integration and Windows launcher were reviewed but not compiled against the Windows SDK. Existing account and protocol test executables rerun: pass; no new live network certification.

## Build limitations
Follow README_LOW_SPEC.md for the original dependency and resource generation instructions. The uploaded source archive lacks external submodule content; no MinGW/Windows SDK available in this environment. No game EXE, actual D3D9 hardware execution, driver compatibility, online authentication/session, FPS or RAM measurements are certified. These are source-level changes, not a finished playable release. Use a test copy of worlds. For manual launch in PowerShell: `$env:OPTICRAFT_D3D9_PROFILE='3'; .\OptiCraft.exe --d3d9 --require-d3d9 --window-size 480x272` (launcher additionally applies game options).
