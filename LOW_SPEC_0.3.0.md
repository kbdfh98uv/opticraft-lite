# LowSpec 0.3.0 — lossless terrain storage and direct D3D9 upload

Built on the supplied 0.2.0 source archive. All four launcher profiles, mandatory D3D9 option, graphics budgets and network/authentication source are retained. The new terrain memory path is active on all PC Legacy profiles, including both PS2/PSP-inspired settings.

## Terrain memory

- The 2048-byte packed nibble planes (metadata, block light, sky light and optional Add plane) can represent uniform zero or 15 without private allocation on PC Legacy. A different write materializes the private bytes. Other sizes and nonlegacy builds retain allocated representation.
- The ordinary Anvil import constructor and incoming 1.2.5 chunk packet planes recognize these uniform arrays. Nonuniform incoming updates reuse existing allocations when possible. Legacy-format bulk chunk import compacts after all writes. Clearing skylight can release the plane again. Uniform planes that arise only through individual writes are not automatically rescanned; explicit compaction occurs at bulk import boundaries.
- Const serialization returns immutable shared zero/full byte vectors or existing data; no lazy mutation during const reads. Save/wire formats, nibble order and optional Add semantics remain unchanged. The packed arrays still serialize to exactly 2048 bytes each. No block IDs, lighting values or simulation policies are intentionally changed by this patch.
- Three uniform planes avoid 6144 bytes of private vector backing allocation per section; 1000 such sections avoid 6,144,000 bytes (5.859 MiB) of plane payload. There are still per-object fields, shared buffers, block ID arrays, and nonuniform planes. This is not a whole-game RAM measurement. A real scene may save considerably less.

## Direct3D 9

- Retained mesh creation writes converted vertices directly into the locked managed vertex buffer instead of building a persistent CPU staging vector and copying it again. Dynamic draws still use the streaming ring from 0.2.0. The FVF, vertex attributes and indices remain unchanged. Unneeded normal conversion is skipped. No extra shader requirements.
- For a retained mesh of 10,000 vertices with a 32-byte stride, this eliminates one 320,000-byte CPU staging payload and one full staging-to-buffer copy; managed-pool/driver copies still exist. No measured FPS claim.

## Validation

`cmake -S tools/low-spec-launcher -B build/low-spec-tests -DCMAKE_BUILD_TYPE=Release`
`cmake --build build/low-spec-tests --parallel`
`ctest --test-dir build/low-spec-tests --output-on-failure`

- 6/6 CTest tests passed on Linux (including existing ring and profile tests).
- Nibble differential tests: 100,000 random writes per mode, repeated complete packed roundtrips, Beta layout, uniform and mixed planes, independent copies, and 3000 uniform planes. Legacy private plane capacity 0 versus standard 6,144,000 bytes.
- Actual D3D9 mesh C++ compiled against the existing mock device: 128 combinations of primitive/attribute layout, first vertex and short positions, line-loop closure, fallback normals, plus prior streaming and reset checks.
- AddressSanitizer and UndefinedBehaviorSanitizer passed for both the legacy nibble and mock mesh tests.
- Five changed game translation units passed g++ syntax-only compilation in both legacy and standard desktop modes (10 checks). Existing account and protocol test executables were rerun and passed; these are not live network tests.

## Limitations

The Windows SDK/MinGW and required external submodule sources and generated resources remain absent. No complete game/launcher executable, real D3D9 driver, world save/load integration test, live online session, or FPS/RSS measurement was produced. Greedy meshing, 16-bit textures and independent 3D/UI scaling are still pending. Use a backup of any existing world for eventual integration testing.
