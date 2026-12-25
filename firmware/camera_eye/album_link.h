// How the camera and the album at home prove to each other who they are. Both know the camera's
// key, and neither ever sends it. The same is in album/album.py.
//
//   1. The camera asks: hello, with a random number of its own.
//   2. The album answers with a random number, and with a proof made from both numbers and the key.
//      Only the owner's album can make it, so the camera sends its picture nowhere else.
//   3. The camera sends the picture, with a proof made from the album's number, the picture and the
//      key. So nobody else can put a picture into the album, change one, or send one twice.
//
// The picture itself is not encrypted beyond what the Wi-Fi does.
// No Arduino code here, so it can be tested on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>

namespace albumlink {

constexpr size_t kKeySize = 16, kNonceSize = 16, kHashSize = 32;
constexpr size_t kNonceHex = kNonceSize * 2, kProofHex = kHashSize * 2;

// The program gives these two.
void sha256(const uint8_t* data, size_t size, uint8_t out[kHashSize]);
void hmacSha256(const uint8_t key[kKeySize], const std::string& text, uint8_t out[kHashSize]);

inline std::string hex(const uint8_t* data, size_t size) {
  std::string out;
  for (size_t i = 0; i < size; i++) {
    char two[3];
    snprintf(two, sizeof(two), "%02x", data[i]);
    out += two;
  }
  return out;
}

// Reads exactly size bytes written as hexadecimal, and nothing else.
inline bool unhex(const std::string& text, uint8_t* out, size_t size) {
  if (text.size() != size * 2) return false;
  for (size_t i = 0; i < text.size(); i++) {
    const char c = text[i];
    int digit;
    if (c >= '0' && c <= '9') digit = c - '0';
    else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
    else return false;
    out[i / 2] = static_cast<uint8_t>(i % 2 ? out[i / 2] | digit : digit << 4);
  }
  return true;
}

inline std::string proof(const uint8_t key[kKeySize], const std::string& text) {
  uint8_t out[kHashSize];
  hmacSha256(key, text, out);
  return hex(out, sizeof(out));
}

inline std::string albumProof(const uint8_t key[kKeySize], const std::string& name, const std::string& mine, const std::string& theirs) {
  return proof(key, "album\n" + name + "\n" + mine + "\n" + theirs);
}

inline std::string photoProof(const uint8_t key[kKeySize], const std::string& name, const std::string& theirs, const uint8_t* photo, size_t size) {
  uint8_t hash[kHashSize];
  sha256(photo, size, hash);
  return proof(key, "photo\n" + name + "\n" + theirs + "\n" + hex(hash, sizeof(hash)));
}

inline bool same(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  uint8_t difference = 0;
  for (size_t i = 0; i < a.size(); i++) difference |= static_cast<uint8_t>(a[i] ^ b[i]);
  return difference == 0;
}

// Checks the album's answer to hello, "NUMBER PROOF", and takes the number out of it.
inline bool albumIsOurs(const uint8_t key[kKeySize], const std::string& name, const std::string& mine, const std::string& answer, std::string& theirs) {
  if (answer.size() != kNonceHex + 1 + kProofHex || answer[kNonceHex] != ' ') return false;
  const std::string number = answer.substr(0, kNonceHex);
  uint8_t bytes[kNonceSize];
  if (!unhex(number, bytes, sizeof(bytes))) return false;
  if (!same(answer.substr(kNonceHex + 1), albumProof(key, name, mine, number))) return false;
  theirs = number;
  return true;
}

// A camera's name: 1 to 24 small letters, digits and dashes.
inline bool goodName(const std::string& name) {
  if (name.empty() || name.size() > 24) return false;
  for (const char c : name) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  return true;
}

// Reads "192.168.1.20" or "192.168.1.20:8080". Only addresses that exist inside a home network are
// taken, so a picture cannot be sent out to the internet by a typing mistake.
inline bool homeAddress(const std::string& text, uint8_t ip[4], uint16_t& port) {
  unsigned a, b, c, d, p = 8080;
  char rest;
  const int found = sscanf(text.c_str(), "%3u.%3u.%3u.%3u:%5u%c", &a, &b, &c, &d, &p, &rest);
  if (found == 4) {
    char exact[16];
    snprintf(exact, sizeof(exact), "%u.%u.%u.%u", a, b, c, d);
    if (text != exact) return false;
  } else if (found != 5) {
    return false;
  }
  if (a > 255 || b > 255 || c > 255 || d > 255 || p < 1 || p > 65535) return false;
  if (!(a == 10 || (a == 172 && b >= 16 && b <= 31) || (a == 192 && b == 168))) return false;
  ip[0] = a, ip[1] = b, ip[2] = c, ip[3] = d;
  port = p;
  return true;
}

}  // namespace albumlink
