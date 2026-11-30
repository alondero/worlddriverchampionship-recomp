import tomllib
import unittest
from pathlib import Path


class HudIntroHooksTest(unittest.TestCase):
    def test_race_intro_is_bracketed_before_results(self):
        config = tomllib.loads(Path("rom-symbols.toml").read_text(encoding="utf-8"))
        hooks = config["hooks"]

        def has_hook(func, before_vram, callee):
            return any(
                hook.get("func") == func
                and hook.get("before_vram") == before_vram
                and callee in hook.get("text", "")
                for hook in hooks
            )

        # func_80044FC8 is the championship race-information drawer and the
        # race render boundary calls func_80046D40 immediately after it.
        self.assertTrue(has_hook("func_80044FC8", 0x80044FC8, "wdc_race_intro_begin"))
        self.assertTrue(has_hook("func_80044FC8", 0x8004501C, "wdc_race_intro_normal_text"))
        self.assertTrue(has_hook("func_80046D40", 0x80046D40, "wdc_race_intro_end"))


if __name__ == "__main__":
    unittest.main()
