import tomllib
import unittest
from pathlib import Path


class HudIntroHooksTest(unittest.TestCase):
    def test_scene_a_race_intro_is_bracketed(self):
        config = tomllib.loads(Path("rom-symbols.toml").read_text(encoding="utf-8"))
        hooks = config["hooks"]

        def has_hook(func, before_vram, callee):
            return any(
                hook.get("func") == func
                and hook.get("before_vram") == before_vram
                and callee in hook.get("text", "")
                for hook in hooks
            )

        # Scene 0xA inside func_80046D40 is the championship race-information
        # branch. Its cup/track and best-time text is bounded by 0x80046F6C
        # and the branch exit at 0x800470CC; the coordinate flag store is at
        # 0x80046F80.
        self.assertTrue(has_hook("func_80046D40", 0x80046F6C, "wdc_race_intro_begin"))
        self.assertTrue(has_hook("func_80046D40", 0x80046F80, "wdc_race_intro_normal_text"))
        self.assertTrue(has_hook("func_80046D40", 0x800470CC, "wdc_race_intro_end"))


if __name__ == "__main__":
    unittest.main()
