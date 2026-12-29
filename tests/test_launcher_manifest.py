"""Static release/launcher integration checks for RecompLauncher metadata."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
USA_SIZE = 16_777_216
USA_CRC32 = "5e4acbfa"
USA_SHA256 = "e8e3734c5d2453c3a4bc940862545e2b84bdd65299e432548276fd71bccdfd97"


class LauncherManifestChecks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads((ROOT / "recomplauncher.json").read_text(encoding="utf-8"))
        cls.workflow = (ROOT / ".github/workflows/build-release.yml").read_text(encoding="utf-8")
        cls.readme = (ROOT / "README.md").read_text(encoding="utf-8")
        cls.main = (ROOT / "src/main.cpp").read_text(encoding="utf-8")

    def test_manifest_identity_input_and_launch_contract(self):
        manifest = self.manifest
        self.assertEqual(1, manifest["format"])
        self.assertNotIn("game", manifest)
        self.assertEqual("alondero/worlddriverchampionship-recomp", manifest["repo"])
        self.assertEqual(["worlddriverchampionship_modern.exe", "worlddriverchampionship_modern"],
                         manifest["start"]["program"])
        # The launcher flags every build must accept, matching the parser
        # aliases documented for players.
        self.assertEqual(["--game", "{input:game}", "--data", "{data}", "--play",
                          "--no-update-check"],
                         manifest["start"]["args"])
        # The player has no launcher window of its own, so Play goes straight to the game.
        self.assertEqual("game", manifest["start"]["opens"])
        self.assertNotIn("--rom", manifest["start"]["args"])
        self.assertNotIn("--data-dir", manifest["start"]["args"])

        game = manifest["inputs"][0]
        self.assertEqual("game", game["id"])
        self.assertEqual("game", game["role"])
        self.assertIn("NWOE", game["check"]["ids"])
        self.assertEqual({"name": "USA", "size": USA_SIZE, "crc32": USA_CRC32}, game["dumps"][0])
        self.assertEqual(["z64", "n64", "v64"], game["formats"][0]["extensions"])

    def test_manifest_system_mods_and_settings_contract(self):
        manifest = self.manifest
        self.assertEqual("10", manifest["system"]["windows"]["version"])
        self.assertEqual({"d3d12": "12.0"}, manifest["system"]["windows"]["graphics"])
        self.assertEqual("2.39", manifest["system"]["linux"]["glibc"])
        self.assertEqual({"vulkan": "1.1"}, manifest["system"]["linux"]["graphics"])
        # The player reads .nrm code mods from the data directory it is given. A
        # "data" name would send them to a folder in the user's profile instead.
        self.assertEqual({"loader": "nrm"}, manifest["mods"])
        self.assertEqual([{"path": "{data}/mods"}], manifest["folders"]["mods"])
        self.assertIn("mods", [action.get("open") for action in manifest["actions"]])
        for setting in manifest["settings"]:
            self.assertEqual(setting.get("in", "main"), "main")
            self.assertIn("choices", setting)
            self.assertIn("defaults", setting)

    def test_race_frame_rate_overrides_an_older_players_native_60(self):
        # A graphics.json from an older player can hold native_60fps: true, which the
        # player reads as 60 fps. The launcher edits that file, so each choice turns it off.
        setting = next(s for s in self.manifest["settings"] if s["id"] == "race_frame_rate")
        for values in [choice["set"] for choice in setting["choices"]] + [setting["defaults"]]:
            self.assertEqual("false", values["native_60fps"])
        new = self.manifest["config"][0]["new"]
        self.assertEqual(("-1", "-1"), (setting["defaults"]["rate"], new["rate"]))

    def test_manifest_keeps_user_data_in_launcher_data_directory(self):
        manifest = self.manifest
        self.assertEqual("{data}/graphics.json", manifest["config"][0]["file"][0]["path"])
        self.assertEqual("{data}/saves", manifest["folders"]["saves"][0]["path"])
        self.assertEqual("{data}/logs", manifest["folders"]["logs"][0]["path"])
        self.assertEqual("{data}/cache", manifest["folders"]["cache"][0]["path"])
        self.assertIn("{data}/saves", manifest["saves"])
        self.assertIn("{data}/wdc_savestate.wstate", manifest["saves"])
        self.assertNotIn("recompdata", json.dumps(manifest["saves"]))

    def test_default_savestate_slot_lives_in_the_resolved_data_directory(self):
        self.assertIn("resolve_launch_data_directory", self.main)
        self.assertIn('wdc::state::configure(config_path / "wdc_savestate.wstate")', self.main)

    def test_release_archives_carry_the_manifest_at_their_roots(self):
        self.assertIn("cp recomplauncher.json dist/", self.workflow)
        self.assertIn("'recomplauncher.json'", self.workflow)
        self.assertIn("worlddriverchampionship-recomp-${{ inputs.tag }}-windows-x64.zip", self.workflow)
        self.assertIn("worlddriverchampionship-recomp-${{ inputs.tag }}-linux-x64.tar.gz", self.workflow)
        self.assertIn("chmod +x dist/worlddriverchampionship_modern", self.workflow)
        self.assertIn("## Changes", self.workflow)
        self.assertIn("CRC32 5e4acbfa", self.workflow)
        self.assertNotIn(".msi", self.workflow.lower())
        self.assertNotIn("graphics.json", self.workflow.split("build-windows:", 1)[1])

    def test_release_tag_matches_cmake_version_and_linux_is_pinned(self):
        self.assertIn(r"project\(worlddriverchampionship_modern VERSION", self.workflow)
        self.assertIn("must match CMake project version", self.workflow)
        linux = self.workflow.split("build-linux:", 1)[1].split("build-windows:", 1)[0]
        self.assertIn("runs-on: ubuntu-24.04", linux)
        self.assertIn("tar", linux)
        self.assertNotIn("lamborghini-recomp-linux-x64.zip", linux)

    def test_release_notes_cover_platforms_required_copy_and_changelog(self):
        release = self.workflow.split("  release:", 1)[1]
        self.assertIn("changelog:", self.workflow)
        self.assertIn("RELEASE_CHANGELOG", release)
        self.assertIn("--notes-file release-notes.md", release)
        for text in ["Supported platforms", "Windows x64", "Linux x64",
                     "Required copy", USA_CRC32, USA_SHA256]:
            self.assertIn(text, release)

    def test_readme_supported_copy_is_near_the_top(self):
        before_first_playable = self.readme.split("## First playable", 1)[0]
        for text in ["Supported game copy", str(USA_SIZE), USA_CRC32, USA_SHA256,
                     ".z64", ".n64", ".v64"]:
            # The table groups the size with thousands separators.
            self.assertIn(text.replace(str(USA_SIZE), "16,777,216"), before_first_playable)

    def test_readme_launcher_cli_integration_is_documented(self):
        for text in ["## Launcher and command-line integration",
                     "worlddriverchampionship_modern.exe", "./worlddriverchampionship_modern",
                     "--game", "--rom", "--data", "--data-dir", "--play",
                     "--no-update-check", "RECOMPLAUNCHER_DATA", "portable.txt",
                     "build/user-data", "recompdata"]:
            self.assertIn(text, self.readme)

    def test_readme_feature_and_status_summary_is_explicit(self):
        for text in ["Frame rate:", "Widescreen:", "HD textures:", "Mods:",
                     "Local multiplayer:", "Online play:", "Steam Deck:",
                     "Completeness:", "AI-assisted"]:
            self.assertIn(text, self.readme)


if __name__ == "__main__":
    unittest.main()
