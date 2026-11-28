# SPDX-License-Identifier: LGPL-2.1-or-later

import json
import socketserver
import subprocess
import sys
import tempfile
import threading
import unittest
from pathlib import Path


CLIENT = sys.argv.pop(1)
UNMERGE = "io.systemd.sysext.Unmerge"
REFRESH = "io.systemd.sysext.Refresh"
ENTER = [(UNMERGE, {"class": "sysext"}), (UNMERGE, {"class": "confext"})]
LEAVE = [(REFRESH, {"class": "confext"}), (REFRESH, {"class": "sysext"})]


class Peer(socketserver.StreamRequestHandler):
    def handle(self):
        message = bytearray()
        while byte := self.rfile.read(1):
            if byte != b"\0":
                message.extend(byte)
                continue
            request = json.loads(message)
            message.clear()
            call = request["method"], request["parameters"]
            self.server.calls.append(call)
            reply = {"parameters": {}}
            if call in self.server.failures:
                reply["error"] = "org.varlink.service.PermissionDenied"
            self.wfile.write(json.dumps(reply).encode() + b"\0")


class ExtensionGuardTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.runtime_dir = Path(directory.name)
        socket_dir = self.runtime_dir / "systemd"
        socket_dir.mkdir()
        self.server = socketserver.UnixStreamServer(str(socket_dir / "io.systemd.sysext"), Peer)
        self.server.calls = []
        self.server.failures = []
        thread = threading.Thread(target=self.server.serve_forever)
        thread.start()
        self.addCleanup(self.server.server_close)
        self.addCleanup(thread.join)
        self.addCleanup(self.server.shutdown)

    def test_last_user_refreshes(self):
        with subprocess.Popen([CLIENT, self.runtime_dir], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as first:
            self.assertEqual(first.stdout.readline(), b"ready\n")
            with subprocess.Popen([CLIENT, self.runtime_dir], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as second:
                self.assertEqual(second.stdout.readline(), b"ready\n")
                first.communicate(timeout=5)
                self.assertEqual(first.returncode, 0)
                self.assertEqual(self.server.calls, ENTER)
                second.communicate(timeout=5)
                self.assertEqual(second.returncode, 0)
        self.assertEqual(self.server.calls, ENTER + LEAVE)

    def test_failed_unmerge_rolls_back_both_classes(self):
        self.server.failures = [ENTER[1], LEAVE[0]]
        result = subprocess.run([CLIENT, self.runtime_dir], input=b"", capture_output=True, timeout=5)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(result.stdout, b"")
        self.assertIn(b"Unmerge(confext)", result.stderr)
        self.assertIn(b"Refresh(confext)", result.stderr)
        self.assertIn(b"org.varlink.service.PermissionDenied", result.stderr)
        self.assertEqual(self.server.calls, ENTER + LEAVE)

    def test_refresh_error_does_not_skip_other_class(self):
        self.server.failures = [LEAVE[0]]
        result = subprocess.run([CLIENT, self.runtime_dir], input=b"", capture_output=True, check=True, timeout=5)
        self.assertIn(b"Refresh(confext)", result.stderr)
        self.assertEqual(self.server.calls, ENTER + LEAVE)


if __name__ == "__main__":
    unittest.main()
