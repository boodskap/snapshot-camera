"""Checks the album: who may put pictures in, and who may see them. Runs on a computer: tests/run.sh"""
import hashlib
import hmac
import http.client
import os
import re
import secrets
import socket
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path
from urllib.parse import urlencode

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "album"))
import album as program  # noqa: E402

JPEG = b"\xff\xd8\xff\xe0" + b"picture" * 1000 + b"\xff\xd9"
PASSWORD = "a long enough one"


def sign(key, text):
    return hmac.new(bytes.fromhex(key), text.encode(), hashlib.sha256).hexdigest()


class AlbumTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.album = program.Album(Path(self.temp.name) / "album")
        self.album.set_password(PASSWORD)
        self.key = secrets.token_hex(16)
        self.album.settings["cameras"] = {"front-door": self.key, "gate": secrets.token_hex(16)}
        self.album.save()
        self.album.photos.mkdir()
        self.server = program.make_server(self.album, "127.0.0.1", 0)
        threading.Thread(target=self.server.serve_forever, kwargs={"poll_interval": 0.02}, daemon=True).start()
        self.addCleanup(self.server.server_close)
        self.addCleanup(self.server.shutdown)

    def ask(self, method, path, body=None, **headers):
        link = http.client.HTTPConnection("127.0.0.1", self.server.server_address[1], timeout=5)
        link.request(method, path, body, {k.replace("_", "-"): v for k, v in headers.items()})
        reply = link.getresponse()
        data = reply.read()
        link.close()
        return reply.status, reply.headers, data

    def hello(self, name="front-door", key=None):
        mine = secrets.token_hex(16)
        status, _, data = self.ask("GET", f"/camera/hello?name={name}&number={mine}")
        if status != 200:
            return None
        number, proof = data.decode().split(" ")
        self.assertEqual(proof, sign(key or self.key, f"album\n{name}\n{mine}\n{number}"))
        return number

    def send(self, number, photo=JPEG, name="front-door", key=None, signed=None, **headers):
        proof = sign(key or self.key, f"photo\n{name}\n{number}\n{hashlib.sha256(signed or photo).hexdigest()}")
        return self.ask("POST", f"/camera/photo?name={name}&number={number}&proof={proof}", photo, **headers)[0]

    def log_in(self, password=PASSWORD):
        return self.ask("POST", "/login", urlencode({"password": password}))

    def cookie(self):
        status, headers, _ = self.log_in()
        self.assertEqual(status, 303)
        return headers["Set-Cookie"].split(";")[0]

    def test_a_picture_arrives_and_is_seen_only_after_login(self):
        self.assertEqual(self.send(self.hello()), 200)
        (camera, name), = self.album.list()
        where = f"/photo/{camera}/{name}.jpg"
        for path in ("/", where, "/anything"):
            status, headers, data = self.ask("GET", path)
            self.assertEqual((status, headers["Location"], data), (303, "/login", b""))
        cookie = self.cookie()
        self.assertEqual(self.ask("GET", where, Cookie=cookie)[2], JPEG)
        self.assertIn(where.encode(), self.ask("GET", "/", Cookie=cookie)[2])
        if os.name == "posix":
            self.assertEqual(self.album.path(f"{camera}/{name}.jpg").stat().st_mode & 0o077, 0)
            self.assertEqual(self.album.settings_file.stat().st_mode & 0o077, 0)

    def test_strangers_cannot_send(self):
        self.assertIsNone(self.hello("nobody"))
        self.assertEqual(self.send(self.hello(), key=secrets.token_hex(16)), 403)  # wrong key
        self.assertEqual(self.send(secrets.token_hex(16)), 403)                    # a number we never gave
        self.assertEqual(self.send("", name=""), 403)
        self.assertEqual(self.send(self.hello(), signed=JPEG + b"x"), 403)         # a changed picture
        self.assertEqual(self.send(self.hello(), name="gate"), 403)                # another camera's number
        self.assertEqual(self.album.list(), [])

    def test_no_repeats_and_no_late_ones(self):
        number = self.hello()
        self.assertEqual(self.send(number), 200)
        self.assertEqual(self.send(number), 403)
        number = self.hello()
        self.album.numbers[number] = ("front-door", time.monotonic() - 1)
        self.assertEqual(self.send(number), 403)
        self.assertEqual(len(self.album.list()), 1)

    def test_only_pictures_and_not_too_large(self):
        self.assertEqual(self.send(self.hello(), photo=b"<script>alert(1)</script>"), 403)
        self.assertEqual(self.send(self.hello(), photo=JPEG[:-2]), 403)
        self.assertEqual(self.send(self.hello(), photo=JPEG + b"\0" * 30), 200)
        self.assertEqual(self.send(self.hello(), Content_Length=str(program.LARGEST_PHOTO + 1)), 413)

    def test_a_picture_that_breaks_off_is_not_kept(self):
        number = self.hello()
        proof = sign(self.key, f"photo\nfront-door\n{number}\n{hashlib.sha256(JPEG).hexdigest()}")
        with socket.create_connection(self.server.server_address) as s:
            s.sendall(f"POST /camera/photo?name=front-door&number={number}&proof={proof} HTTP/1.1\r\nHost: x\r\nContent-Length: {len(JPEG)}\r\n\r\n".encode() + JPEG[:500])
        time.sleep(0.2)
        self.assertEqual(self.album.list(), [])

    def test_a_full_disk(self):
        spare, program.SPARE_DISK = program.SPARE_DISK, 1 << 60
        self.addCleanup(setattr, program, "SPARE_DISK", spare)
        self.assertEqual(self.send(self.hello()), 403)

    def test_nothing_outside_the_album(self):
        cookie = self.cookie()
        for path in ("/photo/../settings.json", "/photo/..%2fsettings.json", "/photo//etc/passwd", "/photo/front-door/../../settings.json",
                     "/settings.json", "/photo/front-door/20260101-000000-00000000.jpg%0a"):
            self.assertEqual(self.ask("GET", path, Cookie=cookie)[0], 404, path)
        self.ask("POST", "/delete", urlencode({"photo": "../settings.json"}), Cookie=cookie)
        self.assertTrue(self.album.settings_file.exists())

    def test_password(self):
        self.assertEqual(self.log_in("")[0], 403)
        for _ in range(4):
            self.assertEqual(self.log_in("wrong")[0], 403)
        self.assertEqual(self.log_in()[0], 429)  # closed now, for the right one too
        self.album.wrong.clear()
        self.assertEqual(self.log_in()[0], 303)
        text = self.album.settings_file.read_text()
        self.assertNotIn(PASSWORD, text)

    def test_sessions_end(self):
        _, headers, _ = self.log_in()
        self.assertIn("HttpOnly", headers["Set-Cookie"])
        self.assertIn("SameSite=Strict", headers["Set-Cookie"])
        cookie = headers["Set-Cookie"].split(";")[0]
        self.assertEqual(self.ask("GET", "/", Cookie=cookie)[0], 200)
        self.assertEqual(self.ask("GET", "/", Cookie="album=made-up")[0], 303)
        self.ask("POST", "/logout", "", Cookie=cookie)
        self.assertEqual(self.ask("GET", "/", Cookie=cookie)[0], 303)

    def test_delete(self):
        self.send(self.hello())
        (camera, name), = self.album.list()
        form = urlencode({"photo": f"{camera}/{name}.jpg"})
        self.assertEqual(self.ask("POST", "/delete", form)[1]["Location"], "/login")
        self.assertEqual(len(self.album.list()), 1)
        self.ask("POST", "/delete", form, Cookie=self.cookie())
        self.assertEqual(self.album.list(), [])

    def test_old_pictures_go(self):
        self.send(self.hello())
        self.send(self.hello())
        (camera, name), _ = self.album.list()
        old = time.time() - 15 * 24 * 3600
        os.utime(self.album.photos / camera / f"{name}.jpg", (old, old))
        self.album.forget_old()
        self.assertEqual(len(self.album.list()), 1)

    def test_only_the_home_network(self):
        for address, home in (("192.168.1.7", True), ("10.0.0.2", True), ("172.20.1.1", True), ("127.0.0.1", True), ("fe80::1", True), ("fd00::5", True),
                              ("::ffff:192.168.1.7", True), ("::ffff:8.8.8.8", False), ("8.8.8.8", False), ("172.32.0.1", False), ("2400:cb00::1", False)):
            self.assertEqual(program.in_the_home(address), home, address)
        self.assertEqual(self.ask("GET", "/login", X_Forwarded_For="8.8.8.8")[0], 403)

    def test_page_cannot_run_scripts(self):
        _, headers, data = self.ask("GET", "/login")
        self.assertIn("default-src 'none'", headers["Content-Security-Policy"])
        self.assertIsNone(re.search(rb"<script", data))


if __name__ == "__main__":
    unittest.main()
