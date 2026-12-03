# Workflow contract and release gotchas

## WDC's current workflow is a manual release build

`.github/workflows/build-release.yml` is named **Build and release**. It
requires a semver tag input, builds Windows x64 and Linux x64 players, runs the
test suites, removes private ROM inputs, and uploads versioned archives:

- `worlddriverchampionship-recomp-<tag>-windows-x64.zip`
- `worlddriverchampionship-recomp-<tag>-linux-x64.tar.gz`

Publishing runs also create the GitHub release. `publish: false` dry runs only
build and upload Actions artifacts. A green run is not by itself evidence of a
published release; check the release job and the published assets. Use the
workflow filename in CLI calls; display names in sibling projects do not match
this repository.

Both packages place `recomplauncher.json` beside the executable. The Windows
zip carries its runtime DLLs; the Linux tarball preserves the executable bit.
Android is scaffold-only. Derive any future asset list and toolchain claims
from the reviewed workflow.
