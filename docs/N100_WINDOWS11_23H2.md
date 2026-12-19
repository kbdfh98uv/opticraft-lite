# OptiCraft Lite — Intel N100 / Windows 11 23H2

Dedicated experimental branch `n100-win11-23h2-d3d9`; do not merge into main without benchmarking.

## Fixed target
- Windows 11 23H2 x64
- Intel N100 (4 cores / 4 threads), integrated Intel UHD 24 EU
- 4 GiB shared system RAM, 64 GB eMMC
- Direct3D 9 only at launch; no OpenGL fallback
- Reuse existing x86 Legacy build until a native x64 D3D9 build is actually validated

## Launch
Build using existing `BUILD-LOW-SPEC.bat` and provide legitimate local assets. Run `N100-WIN11-23H2.bat` from repository root.

Launcher sets `OPTICRAFT_D3D9_PROFILE=3` (480x272 internal rendering cap), turns off unvalidated greedy meshing and native GUI, and forces `--d3d9 --require-d3d9`. It does not delete the OpenGL source or eliminate OpenGL dependencies from the build. That requires a separate, tested CMake/source change.

## Performance validation checklist
1. Confirm Windows 11 23H2, graphics driver and D3D9 device initialization.
2. Record baseline idle RAM and available eMMC storage.
3. Measure 1% lows, median FPS, RSS and VRAM estimates in the same Survival world for 10 minutes.
4. Compare D3D9 profiles 2 and 3, cold and warm starts, chunk generation and stable exploration.
5. Verify no world corruption, saves, network compatibility, and clean shutdown.
6. Only enable greedy meshing or native GUI after A/B testing.

No build, gameplay or FPS claim is certified by this branch's initial configuration.
