# Building from source

The tested host is Windows x64 with MinGW-w64 GCC 15.2, native CMake, Ninja,
Python 3.11+ (tomllib), Git, and a Direct3D 12 GPU. The SDL and shader compiler
DLLs come from the pinned RT64 dependencies. Internet access is needed for
initial recursive submodules and DirectX-Headers.

Place your own big-endian 16 MiB USA dump at the repository root as
`World Driver Championship (USA).z64`. The generator checks SHA-256:
`e8e3734c5d2453c3a4bc940862545e2b84bdd65299e432548276fd71bccdfd97`.
Other revisions and byte orders are rejected.

The dump is copyrighted game data and is never tracked, so every checkout that
builds needs its own copy at the repository root. The Buildmesh harness copies
that copy into the worktrees it provisions or adopts, on a best-effort basis,
from a machine-local `.worktreeinclude` manifest listing the filename. Plain
`git worktree add`, checkouts Buildmesh does not provision or adopt, and fresh
clones do not use that mechanism.

## Windows

```powershell
./build.ps1
./play.ps1
```

The build script prefers the native Python CMake installation and MinGW.
Override discovery with `WDC_PYTHON_SCRIPTS` and `WDC_MINGW_BIN` if necessary.
Close the running player before rebuilding. `-Clean` cleans build products
through CMake without resetting source files. `-RomPath` imports an alternate
local ROM path without overwriting a different existing dump.

Output: `build/worlddriverchampionship_modern.exe`, with SDL2, DXC,
FreeType, and MinGW runtime DLLs beside it, plus the overlay's `assets` directory.
`play.ps1` runs from the repository root
and accepts an optional `-RomPath`. If the player cannot find a ROM, a desktop
launch offers a picker and saves the verified copy for future launches.

## Build stages

1. Initialise recursive pinned submodules without resetting local changes.
2. Apply the [dependency patches](patches/README.md) listed in
   `patches/series.txt` through `scripts/patch_series.py --platform`: each
   series restores the paths it owns to the pinned submodule state, then
   applies its patches in order, so repeated builds are idempotent. A patch
   that does not fit the pinned tree fails the build.
3. Configure and build N64Recomp/RSPRecomp host tools.
4. Validate the ROM and generate symbols/configuration from measured inputs.
5. Clear earlier translated CPU code, then translate CPU code and BOSS RSP code.
6. Reconfigure for newly generated sources and build the player.
7. Copy required Windows DLLs next to the executable.

Generated files are ignored: `RecompiledFuncs/`, `src/aspMain.cpp`, and
the CPU symbol/configuration TOMLs. Edit `rom-symbols.toml`,
`scripts/gen_syms_toml.py`, or `aspMain.us.toml`, never generated C/C++.

The script carries two Windows compatibility patches, four BOSS/runtime
patches, a Controller Pak device-kind patch, five frontend/input patches,
and raw RDP screen-clipping, scissor-scaling, edge-reconstruction and opaque
subpixel-coverage patches.
The developer save-state tool also needs patch 0019 for native thread-context
validation and repair; both build scripts apply it automatically.
Both build scripts apply patch 0021 so the runtime can protect recovered native
entries from mod replacement.
Runtime patches 0031 and 0022 supply the owned message destination and
independent swap presentation used to draw races at the display's rate.
RT64 patch 0023 lets its renderer request a presentation for an unchanged VI.
Runtime patches 0024 and 0025 keep message queues in live RAM and carry the
submitting RAM pointer in each queued graphics task. Patch 0026 lets a game
thread wait for its submitted graphics work.
RT64 patch 0027 submits interior triangle batches from their decoded arrays.
RT64 patch 0030 batches palette-index collection and contiguous palette hash updates.
RT64 patch 0032 handles the additive framebuffer blend used by car reflections.
RT64 patch 0034 exposes device timestamps and successful presents to optional observers.
RT64 patch 0035 gives tiles without a texture a blank one, and Plume patch 0036 keeps Vulkan scissor offsets non-negative.
RT64 patch 0037 avoids an llvmpipe crash when LOD selects different textures.
Runtime patches 0028 and 0029 accelerate aligned RSP DMA, vector transfers, and vector element selection.
Pinned dependency edits are exported under `patches/`; dirty
submodules after applying those patches are expected.

## Checks

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
python -m unittest discover tests
python scripts/check_docs.py
python -B scripts/check_repo.py
python -B scripts/check_guest_names.py
git diff --check
```

On Linux or Git Bash, `bash build.sh --patches-only` initializes the test dependencies and applies the complete platform patch series without a ROM.

For the ROM-free C++ checks used by pull-request CI, see
[host-test setup](docs/testing.md#rom-free-host-tests).

A separate `-DWDC_HEADLESS=ON` build provides a 15-second CPU/RSP diagnostic.
The desktop scripts explicitly enable `WDC_ENABLE_FRONTEND`; direct CMake
builds can set it to `OFF` to retain the fixed keyboard-only player with graphics shortcuts. Headless
builds omit the frontend automatically.
It deliberately exits with code 2 at its time limit: this is not a gameplay
pass. Setting `WDC_DIAGNOSTIC=1` applies the same time limit to the player.
This build also makes `wdc_verify_ghost`, which [checks the times of ghost files](docs/reference/leaderboard.md#verification).

Online times on Linux need libcurl when the game runs, not for the build.

## Other platforms

`build.sh` follows the same translation pipeline with SDL2/Vulkan and requires
the default ROM filename at the repository root. The release workflow builds
this Linux x64 player and runs its CTest suite on every release build, so the
Linux compilation and test path is exercised by CI. Release packages are
portable: `recomplauncher.json` sits beside the executable, Linux uses a
`.tar.gz` with the executable bit preserved, Windows uses a `.zip`, and neither
archive carries a populated settings file, save, cache, log, or ROM. No Linux
gameplay, audio or controller validation has been recorded, so Linux remains
untested in-game. Android remains scaffold-only; do not treat the Linux build
as Android validation.
