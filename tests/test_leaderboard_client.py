"""The leaderboard client (wdc_leaderboard_tests) with a server on this computer."""
import http.server
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import threading
import unittest
from urllib.parse import parse_qs, urlsplit

ROOT = Path(__file__).resolve().parents[1]


def find_program():
    named = os.environ.get("WDC_LEADERBOARD_TESTS")
    places = [Path(named)] if named else [ROOT / "build" / ("wdc_leaderboard_tests" + (".exe" if os.name == "nt" else ""))]
    return next((place for place in places if place.is_file()), None)


class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self):
        super().__init__(("127.0.0.1", 0), Handler)
        self.template = b""
        self.uploads, self.queries, self.agents, self.away = [], [], set(), 1
        self.closing = threading.Event()


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def answer(self, status, body=b"", headers=()):
        self.send_response(status)
        for name, value in headers:
            self.send_header(name, value)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def misbehave(self, how):
        if how == "slow":
            self.server.closing.wait(20)
        elif how == "error":
            self.answer(500)
        elif how == "refuse":
            self.answer(403)
        elif how == "junk":
            self.answer(200, b"<html>hello</html>")
        elif how == "long":
            self.answer(200, b" " * 300_000)
        elif how == "moved":
            self.answer(302, headers=[("Location", "/good/v1/ghosts")])
        elif how == "cut":
            self.connection.close()
        else:
            return False
        return True

    def do_GET(self):
        self.server.agents.add(self.headers.get("User-Agent"))
        url = urlsplit(self.path)
        _, how, *rest = url.path.split("/")
        if self.misbehave(how):
            return
        ghost = self.server.template
        if rest == ["v1", "ghosts"]:
            self.server.queries.append(parse_qs(url.query))
            entries = [dict(id=f"g{i}", rank=i + 1, player="RIVAL", car=14, total_ms=90_000 + i, best_lap_ms=45_000 + (how == "lap"), authentic=True) for i in range(150)]
            self.answer(200, json.dumps({"entries": entries}).encode())
        elif rest == ["v1", "ghosts", "g0"]:
            self.answer(200, self.server.aided if how == "aided" else ghost)
        elif rest == ["v1", "ghosts", "g1"]:
            self.answer(200, ghost[:100] + b"?" + ghost[101:])
        elif rest == ["v1", "ghosts", "g2"]:
            self.answer(200, ghost)  # another time than the list's
        else:
            self.answer(404)

    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"]))
        how = self.path.split("/")[1]
        if self.misbehave(how):
            return
        if how == "away" and self.server.away:
            self.server.away -= 1
            self.answer(503)
            return
        self.server.uploads.append(body)
        self.answer(201, b'{"id":"new","rank":1}')


class LeaderboardClient(unittest.TestCase):
    def test_client(self):
        program = find_program()
        if not program:
            self.skipTest("wdc_leaderboard_tests is not built")
        # Nothing here may look for a proxy.
        env = {key: value for key, value in os.environ.items() if not key.lower().endswith("_proxy")}
        with tempfile.TemporaryDirectory() as folder, Server() as server:
            threading.Thread(target=server.serve_forever, daemon=True).start()
            subprocess.run([program, "--template", str(Path(folder) / "template")], env=env, check=True, timeout=30)
            server.template = (Path(folder) / "template").read_bytes()
            server.aided = (Path(folder) / "template-aided").read_bytes()
            try:
                result = subprocess.run([program, f"http://127.0.0.1:{server.server_port}", str(Path(folder) / "data")],
                                        env=env, capture_output=True, text=True, timeout=110)
            finally:
                server.closing.set()
                server.shutdown()
            if result.returncode == 77:
                self.skipTest("libcurl is not installed")
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            saved = json.loads((Path(folder) / "data/leaderboard.json").read_text())
        self.assertEqual(saved["waiting"], [])
        self.assertEqual(server.queries[0], {"course": ["1"], "layout": ["1"], "reversed": ["0"], "mirrored": ["0"], "laps": ["2"], "view": ["top"]})
        # The authentic ghost, once, although the server was away at first.
        self.assertEqual(len(server.uploads), 1)
        self.assertEqual(server.uploads[0][:8], b"WDCGHOST")
        self.assertRegex(server.uploads[0], rb'"total_ms":100000')
        self.assertEqual({re.sub(r"/.*", "", agent) for agent in server.agents}, {"wdc-recompiled"})


if __name__ == "__main__":
    unittest.main()
