"""patches/series.txt is the only list of dependency patches and their order."""
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from patch_series import PLATFORMS, SeriesError, load_manifest, series_for  # noqa: E402


class RepositoryManifestTest(unittest.TestCase):
    def test_manifest_lists_every_patch_file_once(self) -> None:
        listed = [entry.patch.name for entry in load_manifest(ROOT)]
        on_disk = sorted(path.name for path in (ROOT / "patches").glob("*.patch"))
        self.assertEqual(sorted(listed), on_disk)

    def test_every_series_directory_is_a_submodule_path(self) -> None:
        gitmodules = (ROOT / ".gitmodules").read_text(encoding="utf-8")
        nested = {"lib/N64ModernRuntime/N64Recomp", "lib/rt64/src/contrib/plume"}
        for platform in PLATFORMS:
            for directory in series_for(platform, ROOT):
                if directory not in nested:
                    self.assertIn(f"path = {directory}\n", gitmodules)

    def test_windows_compatibility_patches_apply_only_on_windows(self) -> None:
        linux = series_for("linux", ROOT)
        windows = series_for("windows", ROOT)
        linux_names = {patch.name for patches in linux.values() for patch in patches}
        self.assertNotIn("0004-plume-d3d12-mingw-com-abi-struct-return.patch", linux_names)
        self.assertNotIn("0005-rt64-mingw-gcc-compat.patch", linux_names)
        self.assertNotIn("lib/rt64/src/contrib/plume", linux)
        self.assertEqual(windows["lib/rt64"][0].name, "0005-rt64-mingw-gcc-compat.patch")

    def test_edge_reconstruction_follows_the_clipping_it_rewrites(self) -> None:
        # Patch 0016 replaces the clipping call that patch 0014 adds.
        for platform in PLATFORMS:
            names = [patch.name for patch in series_for(platform, ROOT)["lib/rt64"]]
            self.assertLess(names.index("0014-rt64-rdp-screen-clipping.patch"),
                            names.index("0016-rt64-rdp-edge-trapezoids.patch"))


class ManifestParsingTest(unittest.TestCase):
    def setUp(self) -> None:
        self._temp = tempfile.TemporaryDirectory()
        self.root = Path(self._temp.name)
        (self.root / "patches").mkdir()

    def tearDown(self) -> None:
        self._temp.cleanup()

    def write(self, manifest: str, *patches: str) -> None:
        (self.root / "patches" / "series.txt").write_text(manifest, encoding="utf-8")
        for name in patches:
            (self.root / "patches" / name).write_text("", encoding="utf-8")

    def assert_rejected(self, message: str) -> None:
        with self.assertRaises(SeriesError) as raised:
            load_manifest(self.root)
        self.assertIn(message, str(raised.exception))

    def test_platform_filter_keeps_series_order(self) -> None:
        self.write(
            "# comment\n[lib/a]\n0002-b.patch\n0001-a.patch   windows  # trailing\n\n"
            "[lib/b]\n0003-c.patch linux\n",
            "0001-a.patch", "0002-b.patch", "0003-c.patch")
        self.assertEqual(
            {key: [p.name for p in value] for key, value in series_for("windows", self.root).items()},
            {"lib/a": ["0002-b.patch", "0001-a.patch"]})
        self.assertEqual(
            {key: [p.name for p in value] for key, value in series_for("linux", self.root).items()},
            {"lib/a": ["0002-b.patch"], "lib/b": ["0003-c.patch"]})

    def test_unlisted_patch_file_is_rejected(self) -> None:
        self.write("[lib/a]\n0001-a.patch\n", "0001-a.patch", "0002-b.patch")
        self.assert_rejected("unlisted=['0002-b.patch']")

    def test_missing_patch_file_is_rejected(self) -> None:
        self.write("[lib/a]\n0001-a.patch\n0002-b.patch\n", "0001-a.patch")
        self.assert_rejected("missing=['0002-b.patch']")

    def test_duplicate_patch_is_rejected(self) -> None:
        self.write("[lib/a]\n0001-a.patch\n[lib/b]\n0001-a.patch\n", "0001-a.patch")
        self.assert_rejected("duplicates=['0001-a.patch']")

    def test_repeated_directory_is_rejected(self) -> None:
        # A second series for the same directory would restore away the first.
        self.write("[lib/a]\n0001-a.patch\n[lib/b]\n0002-b.patch\n[lib/a]\n0003-c.patch\n",
                   "0001-a.patch", "0002-b.patch", "0003-c.patch")
        self.assert_rejected("series.txt:5: [lib/a] already has a series")

    def test_unknown_platform_is_rejected(self) -> None:
        self.write("[lib/a]\n0001-a.patch macos\n", "0001-a.patch")
        self.assert_rejected("series.txt:2: unknown platform macos")

    def test_patch_before_directory_is_rejected(self) -> None:
        self.write("0001-a.patch\n[lib/a]\n", "0001-a.patch")
        self.assert_rejected("series.txt:1: patch listed before any [directory]")

    def test_malformed_directory_header_is_rejected(self) -> None:
        self.write("[lib/a\n0001-a.patch\n", "0001-a.patch")
        self.assert_rejected("series.txt:1: malformed directory header")

    def test_unknown_platform_request_is_rejected(self) -> None:
        self.write("[lib/a]\n0001-a.patch\n", "0001-a.patch")
        with self.assertRaises(SeriesError):
            series_for("android", self.root)


if __name__ == "__main__":
    unittest.main()
