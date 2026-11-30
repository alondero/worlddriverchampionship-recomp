import csv
from pathlib import Path
import sys
import tempfile
import unittest


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "render_split_prototype"))
from benchmark_player import compare_pairs, pixmap_summary, present_summary, save


class BenchmarkPlayerTest(unittest.TestCase):
    def test_api_and_display_use_their_own_timestamps(self):
        with tempfile.TemporaryDirectory() as directory:
            capture = Path(directory) / "present.csv"
            with capture.open("w", newline="", encoding="ascii") as stream:
                writer = csv.writer(stream)
                writer.writerow(("ProcessID", "PresentRuntime", "TimeInQPC", "MsUntilDisplayed",
                                 "MsGPUTime", "MsGPUBusy", "MsGPUWait", "SwapChainAddress", "PresentMode"))
                writer.writerows([
                    (1, "DXGI", 98, 4, 1, 1, 0, "0x1", "Composed: Flip"),
                    (1, "DXGI", 110, 3, 2, 1, 1, "0x1", "Composed: Flip"),
                    (2, "DXGI", 120, 4, 9, 9, 0, "0x2", "Composed: Flip"),
                    (1, "DXGI", 123, "NA", 3, 1, 2, "0x1", "Composed: Flip"),
                    (1, "DXGI", 139, 2, 4, 2, 2, "0x1", "Composed: Flip"),
                    (1, "DXGI", 140, 2, 8, 4, 4, "0x1", "Composed: Flip"),
                ])
            result = present_summary(capture, dict(pid=1, begin_qpc=100, end_qpc=140, qpc_hz=1000))
        self.assertEqual(result["api_presents"], 3)
        self.assertEqual(result["displayed_frames"], 2)
        self.assertEqual(result["display_p95_ms"], 11)
        self.assertEqual(result["etw_gpu_p99_ms"], 4)

    def test_pixmap_completions_share_the_monotonic_window(self):
        with tempfile.TemporaryDirectory() as directory:
            capture = Path(directory) / "xpresent.json"
            save(capture, {"completed_us": [98, 100, 130, 140]})
            result = pixmap_summary(capture, dict(clock="monotonic", begin=100000, end=140000,
                                                 clock_hz=10**9, api_presents=4))
        self.assertEqual(result["pixmap_completions"], 2)
        self.assertEqual(result["display_p95_ms"], .030)
        self.assertEqual(result["api_presents"], 4)

    def test_gate_requires_both_improvements_and_caps_gpu_regression(self):
        control = dict(bank_cpu_ms_per_group=3, display_p95_ms=20, device_gpu_p99_ms=2)
        faster = dict(bank_cpu_ms_per_group=1, display_p95_ms=17, device_gpu_p99_ms=2.02)
        self.assertTrue(compare_pairs([(control, faster)] * 8)["timing_gate_passed"])
        self.assertFalse(compare_pairs([(control, faster), (control, control)] * 4)["timing_gate_passed"])
        self.assertFalse(compare_pairs([(control, dict(faster, device_gpu_p99_ms=2.08))] * 8)["timing_gate_passed"])
