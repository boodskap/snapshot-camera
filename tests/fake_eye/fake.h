#pragma once
#include "Arduino.h"
#include <openssl/evp.h>
#include <openssl/hmac.h>

// ---------- Storage ----------
extern std::map<std::string, std::string> flash;
struct Preferences {
  void begin(const char*, bool) {}
  void end() {}
  bool clear() { flash.clear(); return true; }
  void remove(const char* k) { flash.erase(k); }
  String getString(const char* k, const char*) { return String(flash[k].c_str()); }
  size_t putString(const char* k, const char* v) { flash[k] = v; return strlen(v); }
  size_t getBytes(const char* k, void* out, size_t n) { const std::string& v = flash[k]; if (v.size() != n) return 0; memcpy(out, v.data(), n); return n; }
  size_t putBytes(const char* k, const void* v, size_t n) { flash[k] = std::string(static_cast<const char*>(v), n); return n; }
  bool getBool(const char* k, bool) { return flash[k] == "1"; }
  size_t putBool(const char* k, bool v) { flash[k] = v ? "1" : "0"; return 1; }
  uint8_t getUChar(const char* k, uint8_t) { return atoi(flash[k].c_str()); }
  size_t putUChar(const char* k, uint8_t v) { flash[k] = std::to_string(v); return 1; }
};

// ---------- Wi-Fi ----------
enum { WIFI_STA, WIFI_OFF, WL_CONNECTED, WL_DISCONNECTED, WIFI_AUTH_OPEN, WIFI_AUTH_WPA2_PSK };
struct FakeWifi {
  int weakest = WIFI_AUTH_OPEN, right = 0;
  bool there = true;
  uint8_t channelNow = 6, id[6] = {1, 2, 3, 4, 5, 6};
  void persistent(bool) {}
  void mode(int m) { if (m == WIFI_OFF) right = 0; }
  void setMinSecurity(int least) { weakest = least; }
  void begin(const char* name, const char* password, int channel = 0, const uint8_t* = nullptr) {
    right = there && !strcmp(name, "My Home") && !strcmp(password, "wifi secret") && (!channel || channel == channelNow) ? 1 : 0;
  }
  void disconnect() { right = 0; }
  int status() { return right && weakest == WIFI_AUTH_WPA2_PSK ? WL_CONNECTED : WL_DISCONNECTED; }
  const uint8_t* BSSID() { return id; }
  int channel() { return channelNow; }
};
extern FakeWifi WiFi;

// ---------- Web requests, for real ----------
enum { HTTPC_DISABLE_FOLLOW_REDIRECTS };
extern std::vector<std::string> askedFor;
struct HTTPClient {
  std::string host, path, body;
  int port = 0, size = -1;
  void setConnectTimeout(int) {}
  void setTimeout(int) {}
  void setFollowRedirects(int) {}
  void setReuse(bool) {}
  void addHeader(const char*, const char*) {}
  void end() {}
  int getSize() { return size; }
  String getString() { return String(body.c_str()); }
  bool begin(String h, uint16_t p, String at) { host = h.c_str(), port = p, path = at.c_str(); return true; }
  int GET() { return request("GET", nullptr, 0); }
  int POST(uint8_t* data, size_t n) { return request("POST", data, n); }
  int request(const char* method, const uint8_t* data, size_t n) {
    askedFor.push_back(host + " " + method + " " + path.substr(0, path.find('?')));
    // Every home address is this computer
    const int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in to = {};
    to.sin_family = AF_INET, to.sin_port = htons(port), to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(s, reinterpret_cast<sockaddr*>(&to), sizeof(to))) return close(s), -1;
    std::string out = std::string(method) + " " + path + " HTTP/1.1\r\nHost: " + host + "\r\nConnection: close\r\nContent-Length: " + std::to_string(n) + "\r\n\r\n";
    if (n) out.append(reinterpret_cast<const char*>(data), n);
    for (size_t at = 0; at < out.size();) {
      const ssize_t w = send(s, out.data() + at, out.size() - at, MSG_NOSIGNAL);
      if (w <= 0) break;
      at += w;
    }
    std::string in;
    char part[4096];
    for (ssize_t r; (r = recv(s, part, sizeof(part), 0)) > 0;) in.append(part, r);
    close(s);
    const size_t gap = in.find("\r\n\r\n");
    if (gap == std::string::npos) return -1;
    body = in.substr(gap + 4);
    size = static_cast<int>(body.size());
    return atoi(in.c_str() + 9);
  }
};

// ---------- Camera ----------
typedef int esp_err_t;
enum { ESP_OK, LEDC_CHANNEL_0, LEDC_TIMER_0, PIXFORMAT_JPEG, FRAMESIZE_UXGA, CAMERA_FB_IN_PSRAM, CAMERA_GRAB_LATEST, OV3660_PID = 0x3660 };
struct camera_config_t {
  int ledc_channel, ledc_timer, pin_pwdn, pin_reset, pin_xclk, pin_sccb_sda, pin_sccb_scl, pin_d7, pin_d6, pin_d5, pin_d4, pin_d3, pin_d2, pin_d1, pin_d0,
      pin_vsync, pin_href, pin_pclk, xclk_freq_hz, pixel_format, frame_size, jpeg_quality, fb_count, fb_location, grab_mode;
};
struct camera_fb_t { uint8_t* buf; size_t len; };
struct sensor_t {
  struct { int PID; } id;
  int vflip, hmirror;
  static void set_vflip(sensor_t* s, int v) { s->vflip = v; }
  static void set_hmirror(sensor_t* s, int v) { s->hmirror = v; }
};
extern sensor_t fakeSensor;
extern int pictures;
extern bool cameraThere, cameraOn;
extern std::string fakePicture;
inline esp_err_t esp_camera_init(const camera_config_t*) { cameraOn = cameraThere; return cameraThere ? ESP_OK : -1; }
inline void esp_camera_deinit() { cameraOn = false; }
inline sensor_t* esp_camera_sensor_get() { return &fakeSensor; }
inline camera_fb_t* esp_camera_fb_get() {
  static camera_fb_t frame;
  pictures++;
  delay(100);
  frame.buf = reinterpret_cast<uint8_t*>(&fakePicture[0]), frame.len = fakePicture.size();
  return &frame;
}
inline void esp_camera_fb_return(camera_fb_t*) {}

// ---------- The rest ----------
inline void esp_fill_random(void* out, size_t n) { FILE* f = fopen("/dev/urandom", "rb"); if (!f || fread(out, 1, n, f) != n) abort(); fclose(f); }
extern bool asleep;
inline void esp_deep_sleep_start() { asleep = true; }
typedef EVP_MD mbedtls_md_info_t;
enum { MBEDTLS_MD_SHA256 };
inline const mbedtls_md_info_t* mbedtls_md_info_from_type(int) { return EVP_sha256(); }
inline int mbedtls_md(const mbedtls_md_info_t* md, const unsigned char* in, size_t n, unsigned char* out) { return !EVP_Digest(in, n, out, nullptr, md, nullptr); }
inline int mbedtls_md_hmac(const mbedtls_md_info_t* md, const unsigned char* key, size_t k, const unsigned char* in, size_t n, unsigned char* out) { return !HMAC(md, key, k, in, n, out, nullptr); }
