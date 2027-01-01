#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

CLEAN=0
PATCHES_ONLY=0
for arg in "$@"; do
    case "$arg" in
        --patches-only) PATCHES_ONLY=1 ;;
        --clean) CLEAN=1 ;;
        -h|--help) sed -n '1,35p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $arg" >&2; exit 2 ;;
    esac
done

die() { echo "ERROR: $*" >&2; exit 1; }
for tool in cmake ninja git python3; do
    command -v "$tool" >/dev/null || die "missing tool: $tool"
done

if [[ "$PATCHES_ONLY" == 1 ]]; then
    git submodule update --init --depth 1 lib/N64ModernRuntime lib/rt64 lib/RecompFrontend lib/dr_libs
    git -C lib/N64ModernRuntime submodule update --init --depth 1 N64Recomp thirdparty/miniz
    git -C lib/rt64 submodule update --init --depth 1 src/contrib/hlslpp src/contrib/plume src/contrib/stb src/contrib/xxHash
else
    ROM="${ROM_FILENAME:-World Driver Championship (USA).z64}"
    [[ -f "$ROM" ]] || die "missing ROM: $ROM (supply your own USA dump)"
    if [[ "$CLEAN" == 1 && -f build/build.ninja ]]; then cmake --build build --target clean; fi
    echo "[submodules]"
    git submodule update --init --recursive
fi
echo "[dependency patches]"
# patches/series.txt is the only list of patches and their order. The helper
# restores the paths each series owns to the pinned submodule state before
# applying it, so repeated builds stay idempotent even where a later patch
# rewrites the context an earlier patch matched.
patch_platform=linux
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) patch_platform=windows ;;
esac
if [[ "${WDC_APPLY_WINDOWS_PATCHES:-0}" == 1 ]]; then patch_platform=windows; fi
python3 -B "$ROOT/scripts/patch_series.py" --platform "$patch_platform"
if [[ "$PATCHES_ONLY" == 1 ]]; then exit 0; fi
echo "[configure: first pass]"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DWDC_HEADLESS=OFF -DWDC_ENABLE_FRONTEND=ON
echo "[host tools]"
cmake --build build --target N64RecompCLI RSPRecomp -j 8
echo "[symbol/config generation]"
python3 -B scripts/gen_syms_toml.py

N64="build/lib/N64ModernRuntime/librecomp/N64Recomp/N64Recomp"
RSP="build/lib/N64ModernRuntime/librecomp/N64Recomp/RSPRecomp"
[[ -x "$N64" ]] || die "N64Recomp was not built at $N64"
[[ -x "$RSP" ]] || die "RSPRecomp was not built at $RSP"
echo "[recompile CPU]"
# N64Recomp does not remove files from an earlier run that produced more of them.
rm -f RecompiledFuncs/funcs_*.c
"$N64" worlddriverchampionship.us.toml
if ! grep -q TODO aspMain.us.toml; then
    echo "[recompile RSP]"
    "$RSP" aspMain.us.toml
else
    echo "WARNING: aspMain.us.toml is still a placeholder; skipping RSPRecomp." >&2
fi

echo "[configure: second pass]"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DWDC_HEADLESS=OFF -DWDC_ENABLE_FRONTEND=ON
echo "[build port]"
cmake --build build --target worlddriverchampionship_modern -j 8
echo "Build complete: build/worlddriverchampionship_modern"
