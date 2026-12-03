"""Static release/launcher integration checks for RecompLauncher metadata."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


class LauncherManifestChecks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads((ROOT / "recomplauncher.json").read_text(encoding="utf-8"))
        cls.workflow = (ROOT / ".github/workflows/build-release.yml").read_text(encoding="utf-8")

    def test_manifest_identity_input_and_launch_contract(self):
        manifest = self.manifest
        self.assertEqual(1, manifest["format"])
        self.assertEqual("alondero/worlddriverchampionship-recomp", manifest["repo"])
        self.assertEqual(["worlddriverchampionship_modern.exe", "worlddriverchampionship_modern"],
                         manifest["start"]["program"])
        self.assertEqual(["--rom", "{input:game}", "--data", "{data}", "--no-update-check"],
                         manifest["start"]["args"])

        game = manifest["inputs"][0]
        self.assertEqual("game", game["id"])
        self.assertIn("NWOE", game["check"]["ids"])
        self.assertEqual({"name": "USA", "size": 16777216, "crc32": "5e4acbfa"}, game["dumps"][0])
        self.assertEqual(["z64", "n64", "v64"], game["formats"][0]["extensions"])

    def test_manifest_keeps_user_data_in_launcher_data_directory(self):
        manifest = self.manifest
        self.assertEqual("{data}/graphics.json", manifest["config"][0]["file"][0]["path"])
        self.assertEqual("{data}/saves", manifest["folders"]["saves"][0]["path"])
        self.assertEqual("{data}/logs", manifest["folders"]["logs"][0]["path"])
        self.assertEqual("{data}/cache", manifest["folders"]["cache"][0]["path"])
        self.assertIn("{data}/saves", manifest["saves"])
        self.assertNotIn("recompdata", json.dumps(manifest))

    def test_release_archives_carry_the_manifest_at_their_roots(self):
        self.assertIn("cp recomplauncher.json dist/", self.workflow)
        self.assertIn("'recomplauncher.json'", self.workflow)
        self.assertIn("worlddriverchampionship-recomp-${{ inputs.tag }}-windows-x64.zip", self.workflow)
        self.assertIn("worlddriverchampionship-recomp-${{ inputs.tag }}-linux-x64.tar.gz", self.workflow)
        self.assertIn("chmod +x dist/worlddriverchampionship_modern", self.workflow)
        self.assertIn("## Changes", self.workflow)
        self.assertIn("CRC32 5e4acbfa", self.workflow)


if __name__ == "__main__":
    unittest.main()
