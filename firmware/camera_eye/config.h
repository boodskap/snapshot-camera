// What is built into the camera board's program. Your Wi-Fi, album and key are not in here: they
// are typed in once over USB and kept on the board.
#pragma once
#include <stdint.h>

// Picture size. FRAMESIZE_UXGA is 1600 x 1200, about 150 to 300 kB. FRAMESIZE_SVGA (800 x 600) is
// sent faster. Every camera that Seeed has fitted to this board can do both.
#define PICTURE_SIZE FRAMESIZE_UXGA
constexpr int PICTURE_QUALITY = 12;  // 10 is better and larger, 20 smaller

// The first pictures after power-up are too dark or too bright, until the camera has adjusted.
constexpr int PICTURES_TO_SKIP = 5;

constexpr uint32_t WIFI_WAIT_MS = 9000;   // the other board cuts the power after 25 s in all
constexpr uint32_t WIFI_QUICK_MS = 4000;  // time for the access point of last time, before looking for any
constexpr uint32_t ALBUM_WAIT_MS = 3000;  // for each connection and each answer
constexpr uint32_t LAST_TRY_AT_MS = 11000;  // one try can take four times ALBUM_WAIT_MS
