#!/bin/sh
# Checks that need no hardware. Needs g++, Python 3.9 and OpenSSL's headers (libssl-dev).
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
mkdir "$out/node" "$out/eye"
# The always-on board's sketch, with stand-ins for the board and for sensor_node.h
cp firmware/snapshot_camera/snapshot_camera.ino firmware/snapshot_camera/*.h tests/test_sketch.cpp "$out/node"
cp tests/fake_node/*.h "$out/node"
g++ -std=c++11 -Wall -Wextra -I"$out/node" "$out/node/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
# The camera board's sketch against the real album
cp firmware/camera_eye/* tests/fake_eye/* tests/test_eye.cpp "$out/eye"
for name in HTTPClient Preferences WiFi esp_camera esp_random esp_sleep; do echo '#include "fake.h"' > "$out/eye/$name.h"; done
mkdir "$out/eye/mbedtls" && echo '#include "../fake.h"' > "$out/eye/mbedtls/md.h"
g++ -std=c++17 -Wall -Wextra -I"$out/eye" "$out/eye/test_eye.cpp" -lcrypto -o "$out/eye_test"
export PYTHONDONTWRITEBYTECODE=1
python3 tests/run_eye.py "$out/eye_test"
python3 tests/test_album.py
