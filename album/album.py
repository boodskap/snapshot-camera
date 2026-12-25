#!/usr/bin/env python3
"""The snapshot camera's album: keeps the pictures on a computer in your home, behind your password.

    python3 album.py password          choose the password (there is none until you do)
    python3 album.py add front-door    let a camera in, and print its key
    python3 album.py run               receive pictures and show the album

It needs Python 3.9 or newer and nothing else. It answers only computers in the home network.
How a camera and the album prove who they are is explained in firmware/camera_eye/album_link.h.
"""
import argparse
import getpass
import hashlib
import hmac
import html
import ipaddress
import json
import os
import re
import secrets
import shutil
import sys
import threading
import time
from http.cookies import SimpleCookie, CookieError
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

NAME = re.compile(r"[a-z0-9-]{1,24}")
NUMBER = re.compile(r"[0-9a-f]{32}")
PROOF = re.compile(r"[0-9a-f]{64}")
PHOTO = re.compile(r"([a-z0-9-]{1,24})/(\d{8}-\d{6}-[0-9a-f]{8})\.jpg")

LARGEST_PHOTO = 3_000_000
SPARE_DISK = 500_000_000  # stop keeping pictures when less than this is free
SHORTEST_PASSWORD = 10
NUMBER_LASTS_S = 60
SESSION_LASTS_S = 7 * 24 * 3600
ON_ONE_PAGE = 24


def write_private(path, text):
    """Writes a file that only this user can read, and puts it in place in one step."""
    fresh = path.with_name(path.name + ".new")
    fresh.unlink(missing_ok=True)
    with os.fdopen(os.open(fresh, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w") as file:
        file.write(text)
    os.replace(fresh, path)


def slow_hash(password, salt):
    return hashlib.scrypt(password.encode(), salt=salt, n=2**14, r=8, p=1, dklen=32)


def proof(key, text):
    return hmac.new(key, text.encode(), hashlib.sha256).hexdigest()


class Album:
    def __init__(self, folder):
        self.folder = Path(folder).expanduser()
        self.photos = self.folder / "photos"
        self.settings_file = self.folder / "settings.json"
        self.lock = threading.Lock()
        self.numbers = {}   # number given to a camera -> (camera, until when)
        self.sessions = {}  # hash of a cookie -> until when
        self.wrong = {}     # address -> (wrong passwords in a row, closed until)
        self.settings = {"password": None, "cameras": {}, "keep_days": 14}
        if self.settings_file.exists():
            self.settings.update(json.loads(self.settings_file.read_text()))

    def save(self):
        self.folder.mkdir(parents=True, exist_ok=True)
        os.chmod(self.folder, 0o700)
        write_private(self.settings_file, json.dumps(self.settings, indent=1))

    # ---------- Password and sessions ----------

    def set_password(self, password):
        salt = secrets.token_bytes(16)
        self.settings["password"] = {"salt": salt.hex(), "hash": slow_hash(password, salt).hex()}
        self.save()

    def log_in(self, address, password):
        """Returns a cookie, or how many seconds to wait, or None for a wrong password."""
        now = time.monotonic()
        with self.lock:
            count, closed_until = self.wrong.get(address, (0, 0))
            if now < closed_until:
                return int(closed_until - now) + 1
            # Counted before the slow check, so that many tries at once don't slip through
            count += 1
            self.wrong[address] = (count, now + min(30 * 2 ** (count - 5), 3600) if count >= 5 else 0)
        kept = self.settings["password"]
        if not hmac.compare_digest(slow_hash(password, bytes.fromhex(kept["salt"])), bytes.fromhex(kept["hash"])):
            return None
        cookie = secrets.token_urlsafe(32)
        with self.lock:
            self.wrong.pop(address, None)
            self.sessions = {k: v for k, v in self.sessions.items() if v > now}
            self.sessions[hashlib.sha256(cookie.encode()).hexdigest()] = now + SESSION_LASTS_S
        return cookie

    def knows(self, cookie):
        until = self.sessions.get(hashlib.sha256(cookie.encode()).hexdigest(), 0)
        return time.monotonic() < until

    def log_out(self, cookie):
        with self.lock:
            self.sessions.pop(hashlib.sha256(cookie.encode()).hexdigest(), None)

    # ---------- Cameras ----------

    def key_of(self, camera):
        key = self.settings["cameras"].get(camera)
        return bytes.fromhex(key) if key else None

    def hello(self, camera, number):
        """Answers a camera's hello with a number of our own and a proof, or None."""
        key = self.key_of(camera)
        if not key or not NUMBER.fullmatch(number):
            return None
        ours = secrets.token_hex(16)
        now = time.monotonic()
        with self.lock:
            self.numbers = {k: v for k, v in self.numbers.items() if v[1] > now}
            if len(self.numbers) >= 200:
                return None
            self.numbers[ours] = (camera, now + NUMBER_LASTS_S)
        return ours + " " + proof(key, f"album\n{camera}\n{number}\n{ours}")

    def expects(self, camera, number):
        with self.lock:
            given = self.numbers.get(number)
        return bool(given) and given[0] == camera and given[1] > time.monotonic()

    def receive(self, camera, number, sign, photo):
        """Keeps a picture if it really comes from that camera. Returns whether it did."""
        key = self.key_of(camera)
        if not key or not self.expects(camera, number):
            return False
        right = proof(key, f"photo\n{camera}\n{number}\n{hashlib.sha256(photo).hexdigest()}")
        if not hmac.compare_digest(right, sign):
            return False
        with self.lock:
            if self.numbers.pop(number, None) is None:
                return False  # each number is good for one picture
        # A camera sometimes pads its pictures with zeros at the end
        if not photo.startswith(b"\xff\xd8\xff") or not photo.rstrip(b"\0").endswith(b"\xff\xd9"):
            return False
        folder = self.photos / camera
        folder.mkdir(parents=True, exist_ok=True)
        if shutil.disk_usage(folder).free < SPARE_DISK:
            print("The disk is nearly full, so the picture was not kept.", file=sys.stderr)
            return False
        name = time.strftime("%Y%m%d-%H%M%S-") + secrets.token_hex(4)
        fresh = folder / (name + ".new")
        with os.fdopen(os.open(fresh, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "wb") as file:
            file.write(photo)
        os.replace(fresh, folder / (name + ".jpg"))
        return True

    # ---------- Pictures ----------

    def list(self):
        """All pictures, newest first, as (camera, name)."""
        found = [(p.parent.name, p.stem) for p in self.photos.glob("*/*.jpg") if PHOTO.fullmatch(f"{p.parent.name}/{p.name}")]
        return sorted(found, key=lambda one: one[1], reverse=True)

    def path(self, wanted):
        """The file of a picture that the browser asks for, or None. Nothing outside the album."""
        if not PHOTO.fullmatch(wanted):
            return None
        path = self.photos / wanted
        return path if path.is_file() and not path.is_symlink() else None

    def forget_old(self):
        days = self.settings["keep_days"]
        if days <= 0:
            return
        oldest = time.time() - days * 24 * 3600
        for path in self.photos.glob("*/*"):
            if path.suffix in (".jpg", ".new") and path.is_file() and path.stat().st_mtime < oldest:
                path.unlink(missing_ok=True)


STYLE = """
:root{color-scheme:light dark}
body{font:16px/1.5 system-ui,sans-serif;max-width:1100px;margin:0 auto;padding:16px}
header{display:flex;flex-wrap:wrap;gap:12px;align-items:center;justify-content:space-between}
h1{font-size:1.4rem;margin:.3em 0}
.photos{display:grid;grid-template-columns:repeat(auto-fill,minmax(260px,1fr));gap:16px;padding:0;list-style:none}
.photos img{width:100%;aspect-ratio:4/3;object-fit:cover;border-radius:8px;background:#8883}
.line{display:flex;justify-content:space-between;align-items:center;gap:8px}
button,input{font:inherit;padding:8px 12px;border-radius:8px;border:1px solid #888}
nav{display:flex;gap:16px}
.login{max-width:340px;margin:12vh auto}
.login input,.login button{width:100%;box-sizing:border-box;margin-top:8px}
"""


def page(title, body):
    return ("<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'>"
            f"<title>{html.escape(title)}</title><style>{STYLE}</style><body>{body}</html>").encode()


def in_the_home(address):
    ip = ipaddress.ip_address(address)
    ip = getattr(ip, "ipv4_mapped", None) or ip
    return ip.is_loopback or ip.is_link_local or (ip.is_private and not ip.is_unspecified)


class Handler(BaseHTTPRequestHandler):
    server_version = "Album"
    sys_version = ""
    timeout = 15
    album = None

    def log_message(self, *_):
        pass  # no list of who looked at what

    # ---------- Answers ----------

    def answer(self, status, body=b"", kind="text/plain; charset=utf-8", **headers):
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("Content-Security-Policy",
                         "default-src 'none'; img-src 'self'; style-src 'unsafe-inline'; form-action 'self'; "
                         "frame-ancestors 'none'; base-uri 'none'")
        for name, value in headers.items():
            self.send_header(name.replace("_", "-"), value)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def go_to(self, where, **headers):
        self.answer(303, Location=where, **headers)

    def refuse(self, status, text):
        self.close_connection = True
        self.answer(status, text.encode(), Connection="close")

    # ---------- Who is asking ----------

    def allowed(self):
        # A request that came through a proxy or a tunnel may be from anywhere
        if in_the_home(self.client_address[0]) and not self.headers.get("X-Forwarded-For") and not self.headers.get("Forwarded"):
            return True
        self.refuse(403, "Only from the home network.")
        return False

    def cookie(self):
        try:
            found = SimpleCookie(self.headers.get("Cookie", "")).get("album")
        except CookieError:
            return ""
        return found.value if found else ""

    def body(self, largest):
        try:
            size = int(self.headers.get("Content-Length", ""))
        except ValueError:
            size = -1
        if not 0 <= size <= largest:
            self.refuse(413, "Too large.")
            return None
        data = self.rfile.read(size)
        return data if len(data) == size else None

    def asked(self):
        parts = urlsplit(self.path)
        fields = {k: v[0] for k, v in parse_qs(parts.query, max_num_fields=8).items()}
        return parts.path, fields

    # ---------- Requests ----------

    def do_GET(self):
        if not self.allowed():
            return
        try:
            path, fields = self.asked()
        except ValueError:
            return self.refuse(400, "Not understood.")
        if path == "/camera/hello":
            reply = self.album.hello(fields.get("name", ""), fields.get("number", ""))
            return self.answer(200, reply.encode()) if reply else self.refuse(403, "Unknown camera.")
        if path == "/login":
            return self.show_login()
        if not self.album.knows(self.cookie()):
            return self.go_to("/login")
        if path == "/":
            return self.show_album(fields)
        if path.startswith("/photo/"):
            file = self.album.path(path[len("/photo/"):])
            if file:
                return self.answer(200, file.read_bytes(), "image/jpeg")
        self.refuse(404, "Not here.")

    do_HEAD = do_GET

    def do_POST(self):
        if not self.allowed():
            return
        try:
            path, fields = self.asked()
        except ValueError:
            return self.refuse(400, "Not understood.")
        if path == "/camera/photo":
            return self.take_photo(fields)
        form = self.body(2000)
        if form is None:
            return
        try:
            form = {k: v[0] for k, v in parse_qs(form.decode(), keep_blank_values=True, max_num_fields=8).items()}
        except ValueError:
            return self.refuse(400, "Not understood.")
        if path == "/login":
            return self.log_in(form)
        # The cookie is SameSite=Strict, so another website cannot press these buttons
        cookie = self.cookie()
        if not self.album.knows(cookie):
            return self.go_to("/login")
        if path == "/logout":
            self.album.log_out(cookie)
            return self.go_to("/login")
        if path == "/delete":
            file = self.album.path(form.get("photo", ""))
            if file:
                file.unlink(missing_ok=True)
            return self.go_to("/")
        self.refuse(404, "Not here.")

    def take_photo(self, fields):
        name, number, sign = (fields.get(k, "") for k in ("name", "number", "proof"))
        # Strangers are turned away before their data is read
        if not PROOF.fullmatch(sign) or not self.album.expects(name, number):
            return self.refuse(403, "Unknown camera.")
        photo = self.body(LARGEST_PHOTO)
        if photo is None:
            return
        if not self.album.receive(name, number, sign, photo):
            return self.refuse(403, "Not kept.")
        self.answer(200, b"kept")

    # ---------- Pages ----------

    def show_login(self, note="", status=200):
        note = f"<p role=alert>{html.escape(note)}</p>" if note else ""
        self.answer(status, page("Album", f"<form class=login method=post action=/login><h1>Album</h1>{note}"
                                 "<label>Password<input type=password name=password autocomplete=current-password autofocus required></label>"
                                 "<button>Open</button></form>"), "text/html; charset=utf-8")

    def log_in(self, form):
        result = self.album.log_in(self.client_address[0], form.get("password", "")[:200])
        if result is None:
            return self.show_login("That is not the password.", 403)
        if isinstance(result, int):
            return self.show_login(f"Too many wrong tries. Wait {result} seconds.", 429)
        self.go_to("/", Set_Cookie=f"album={result}; HttpOnly; SameSite=Strict; Path=/; Max-Age={SESSION_LASTS_S}")

    def show_album(self, fields):
        self.album.forget_old()
        every = self.album.list()
        try:
            start = max(0, int(fields.get("from", "0")))
        except ValueError:
            start = 0
        items = []
        for camera, name in every[start:start + ON_ONE_PAGE]:
            when = f"{name[6:8]}.{name[4:6]}.{name[:4]} {name[9:11]}:{name[11:13]}:{name[13:15]}"
            where = f"{camera}/{name}.jpg"
            items.append(f"<li><a href='/photo/{where}'><img loading=lazy src='/photo/{where}' alt='{camera}, {when}'></a>"
                         f"<div class=line><span>{camera}<br>{when}</span><form method=post action=/delete>"
                         f"<input type=hidden name=photo value='{where}'><button>Delete</button></form></div>")
        turn = ""
        if start:
            turn += f"<a href='/?from={max(0, start - ON_ONE_PAGE)}'>Newer</a>"
        if start + ON_ONE_PAGE < len(every):
            turn += f"<a href='/?from={start + ON_ONE_PAGE}'>Older</a>"
        days = self.album.settings["keep_days"]
        kept = f"Pictures are deleted after {days} days." if days > 0 else "Pictures are kept until you delete them."
        shown = f"<ul class=photos>{''.join(items)}</ul><nav>{turn}</nav>" if items else "<p>No pictures yet.</p>"
        self.answer(200, page("Album", "<header><h1>Album</h1><form method=post action=/logout><button>Log out</button></form></header>"
                              f"<p>{len(every)} pictures. {kept}</p>{shown}"), "text/html; charset=utf-8")


def choose_password(album):
    first = getpass.getpass("New password: ")
    if len(first) < SHORTEST_PASSWORD:
        sys.exit(f"Please use at least {SHORTEST_PASSWORD} characters, and not your Wi-Fi password.")
    if getpass.getpass("Again: ") != first:
        sys.exit("These two were not the same. Nothing was changed.")
    album.set_password(first)
    print("Password set. Start the album again if it is running.")


def make_server(album, address, port):
    handler = type("AlbumHandler", (Handler,), {"album": album})
    server = ThreadingHTTPServer((address, port), handler)
    server.daemon_threads = True
    return server


def main():
    parser = argparse.ArgumentParser(description="The snapshot camera's album")
    parser.add_argument("--folder", default="~/snapshot-album", help="where the pictures and settings are kept")
    todo = parser.add_subparsers(dest="todo", required=True)
    todo.add_parser("password", help="choose the password")
    todo.add_parser("add", help="let a camera in, and print its key").add_argument("name")
    todo.add_parser("remove", help="no longer accept a camera").add_argument("name")
    todo.add_parser("keep", help="days until pictures are deleted, 0 for never").add_argument("days", type=int)
    run = todo.add_parser("run", help="receive pictures and show the album")
    run.add_argument("--port", type=int, default=8080)
    run.add_argument("--address", default="0.0.0.0", help="listen on this address of the computer only")
    wanted = parser.parse_args()
    album = Album(wanted.folder)

    if wanted.todo == "password":
        choose_password(album)
    elif wanted.todo == "add":
        if not NAME.fullmatch(wanted.name):
            sys.exit("A name has up to 24 small letters, digits and dashes, such as front-door.")
        key = secrets.token_hex(16)
        replaced = wanted.name in album.settings["cameras"]
        album.settings["cameras"][wanted.name] = key
        album.save()
        print(f"Type this into the camera:\n\n  name {wanted.name}\n  key {key}\n")
        if replaced:
            print("The camera that had this name before can no longer send.")
        print("Do not show the key to anybody. Start the album again if it is running.")
    elif wanted.todo == "remove":
        if album.settings["cameras"].pop(wanted.name, None) is None:
            sys.exit("There is no camera with that name.")
        album.save()
        print("Removed. Its pictures stay. Start the album again if it is running.")
    elif wanted.todo == "keep":
        album.settings["keep_days"] = max(0, wanted.days)
        album.save()
        print("Done. Start the album again if it is running.")
    else:
        if not album.settings["password"]:
            sys.exit("Choose a password first: python3 album.py password")
        if not album.settings["cameras"]:
            print("No camera yet. Let one in with: python3 album.py add front-door")
        album.photos.mkdir(parents=True, exist_ok=True)
        os.chmod(album.folder, 0o700)

        def tidy():
            while True:
                album.forget_old()
                time.sleep(3600)

        threading.Thread(target=tidy, daemon=True).start()
        server = make_server(album, wanted.address, wanted.port)
        print(f"The album runs on port {wanted.port}. In a browser at home, open http://THIS-COMPUTER:{wanted.port}/")
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
