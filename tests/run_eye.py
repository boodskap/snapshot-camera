"""Starts the real album, runs the camera board's sketch against it, and looks at what arrived."""
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "album"))
import album as program  # noqa: E402

with tempfile.TemporaryDirectory() as folder:
    album = program.Album(folder)
    key = "00112233445566778899aabbccddeeff"
    album.settings["cameras"]["front-door"] = key
    album.photos.mkdir()
    server = program.make_server(album, "127.0.0.1", 0)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    result = subprocess.run([sys.argv[1], str(server.server_address[1]), key], check=False).returncode
    server.shutdown()
    arrived = album.list()
    if len(arrived) != 7 or any(len(album.path(f"{c}/{n}.jpg").read_bytes()) != 150005 for c, n in arrived):
        print(f"FAILED: {len(arrived)} pictures arrived, or not whole")
        result = 1
sys.exit(result)
