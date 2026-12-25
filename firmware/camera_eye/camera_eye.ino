// Snapshot camera, the half that takes the picture: Seeed XIAO ESP32S3 Sense.
// The other board gives it power only when something has moved. It then takes one picture, sends it
// to the album on the home network, tells the other board how that went, and has no power again.
// It keeps no picture, has no web page of its own, and never records sound.
//
// In the Arduino IDE choose: board "XIAO_ESP32S3", PSRAM "OPI PSRAM", USB Mode "Hardware CDC and JTAG".
// Set it up over USB: open the Serial Monitor and type help.
#include <Arduino.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_camera.h>
#include <esp_random.h>
#include <esp_sleep.h>
#include <mbedtls/md.h>

#include "album_link.h"
#include "config.h"

#if !ARDUINO_USB_MODE || !ARDUINO_USB_CDC_ON_BOOT
#error "Choose USB Mode: Hardware CDC and JTAG, and USB CDC On Boot: Enabled"
#endif
#ifndef BOARD_HAS_PSRAM
#error "Choose PSRAM: OPI PSRAM"
#endif

constexpr uint8_t PIN_ANSWER = D1;                               // to the other board
constexpr uint32_t ANSWER_SENT_MS = 200, ANSWER_NOT_SENT_MS = 600;  // see camera_switch.h

// These two stand above the first function, because the Arduino IDE declares all functions there.
struct Picture {
  uint8_t* data = nullptr;
  size_t size = 0;
};
enum class Sent { kYes, kNoAlbum, kWrongAlbum, kRefused };

void albumlink::sha256(const uint8_t* data, size_t size, uint8_t out[kHashSize]) {
  mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), data, size, out);
}
void albumlink::hmacSha256(const uint8_t key[kKeySize], const std::string& text, uint8_t out[kHashSize]) {
  // Made from two hashes, as RFC 2104 says: from version 4 on, the ESP32 package has no ready function.
  constexpr size_t kBlock = 64;
  static_assert(kKeySize <= kBlock, "a longer key has to be hashed first");
  std::string inner(kBlock, 0x36), outer(kBlock, 0x5c);
  for (size_t i = 0; i < kKeySize; i++) {
    inner[i] ^= key[i];
    outer[i] ^= key[i];
  }
  inner += text;
  uint8_t half[kHashSize];
  sha256(reinterpret_cast<const uint8_t*>(inner.data()), inner.size(), half);
  outer.append(reinterpret_cast<const char*>(half), sizeof(half));
  sha256(reinterpret_cast<const uint8_t*>(outer.data()), outer.size(), out);
}

// ---------- Settings, kept on the board ----------

struct Settings {
  std::string wifi, password, album, name;
  uint8_t key[albumlink::kKeySize];
  bool hasKey, turned, mirrored;
  // The access point of last time, to be quicker
  uint8_t bssid[6];
  uint8_t channel;
};
Settings settings;
Preferences store;

std::string readText(const char* name) { return std::string(store.getString(name, "").c_str()); }

void loadSettings() {
  store.begin("camera", true);
  settings.wifi = readText("wifi");
  settings.password = readText("password");
  settings.album = readText("album");
  settings.name = readText("name");
  settings.hasKey = store.getBytes("key", settings.key, sizeof(settings.key)) == sizeof(settings.key);
  settings.turned = store.getBool("turned", false);
  settings.mirrored = store.getBool("mirrored", false);
  settings.channel = store.getBytes("bssid", settings.bssid, sizeof(settings.bssid)) == sizeof(settings.bssid) ? store.getUChar("channel", 0) : 0;
  store.end();
}

// What is still missing, or nullptr. Without all of it no picture is taken.
const char* missing() {
  uint8_t ip[4];
  uint16_t port;
  if (settings.wifi.empty()) return "wifi";
  if (settings.password.size() < 8) return "password";
  if (!albumlink::homeAddress(settings.album, ip, port)) return "album";
  if (!albumlink::goodName(settings.name)) return "name";
  if (!settings.hasKey) return "key";
  return nullptr;
}

// ---------- Camera ----------

// The wiring between the two halves of the Sense board, as in Espressif's camera_pins.h
bool startCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_pwdn = c.pin_reset = -1;
  c.pin_xclk = 10;
  c.pin_sccb_sda = 40;
  c.pin_sccb_scl = 39;
  c.pin_d7 = 48, c.pin_d6 = 11, c.pin_d5 = 12, c.pin_d4 = 14, c.pin_d3 = 16, c.pin_d2 = 18, c.pin_d1 = 17, c.pin_d0 = 15;
  c.pin_vsync = 38;
  c.pin_href = 47;
  c.pin_pclk = 13;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = PICTURE_SIZE;
  c.jpeg_quality = PICTURE_QUALITY;
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return false;
  // Seeed's own example turns the picture of this sensor over
  const bool upsideDown = s->id.PID == OV3660_PID;
  s->set_vflip(s, upsideDown != settings.turned);
  s->set_hmirror(s, settings.turned != settings.mirrored);
  return true;
}

// Takes one picture and switches the camera off again. The picture stays in memory only.
bool takePicture(Picture& picture) {
  if (!startCamera()) return false;
  for (int i = 0; i < PICTURES_TO_SKIP; i++) {
    camera_fb_t* early = esp_camera_fb_get();
    if (early) esp_camera_fb_return(early);
  }
  camera_fb_t* frame = esp_camera_fb_get();
  if (frame) {
    picture.data = static_cast<uint8_t*>(ps_malloc(frame->len));
    if (picture.data) {
      memcpy(picture.data, frame->buf, frame->len);
      picture.size = frame->len;
    }
    esp_camera_fb_return(frame);
  }
  esp_camera_deinit();
  return picture.data != nullptr;
}

// ---------- Home network ----------

void startWifi(bool quick) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  // Never join an open network that only has the same name
  WiFi.setMinSecurity(WIFI_AUTH_WPA2_PSK);
  if (quick && settings.channel) WiFi.begin(settings.wifi.c_str(), settings.password.c_str(), settings.channel, settings.bssid);
  else WiFi.begin(settings.wifi.c_str(), settings.password.c_str());
}

bool waitForWifi(uint32_t startedAt) {
  bool quick = settings.channel != 0;
  while (WiFi.status() != WL_CONNECTED) {
    const uint32_t waited = millis() - startedAt;
    if (waited >= WIFI_WAIT_MS) return false;
    if (quick && waited >= WIFI_QUICK_MS) {
      // Perhaps the router has moved to another channel
      quick = false;
      WiFi.disconnect();
      startWifi(false);
    }
    delay(20);
  }
  const uint8_t* bssid = WiFi.BSSID();
  if (bssid && (settings.channel != WiFi.channel() || memcmp(bssid, settings.bssid, sizeof(settings.bssid)))) {
    memcpy(settings.bssid, bssid, sizeof(settings.bssid));
    settings.channel = WiFi.channel();
    store.begin("camera", false);
    store.putBytes("bssid", settings.bssid, sizeof(settings.bssid));
    store.putUChar("channel", settings.channel);
    store.end();
  }
  return true;
}

Sent sendPicture(const Picture& picture) {
  uint8_t ip[4];
  uint16_t port;
  if (!albumlink::homeAddress(settings.album, ip, port)) return Sent::kNoAlbum;
  const String host = IPAddress(ip[0], ip[1], ip[2], ip[3]).toString();

  uint8_t random[albumlink::kNonceSize];
  esp_fill_random(random, sizeof(random));  // Wi-Fi is on, so this is true randomness
  const std::string mine = albumlink::hex(random, sizeof(random));

  HTTPClient http;
  http.setConnectTimeout(ALBUM_WAIT_MS);
  http.setTimeout(ALBUM_WAIT_MS);
  // An answer that sends us somewhere else is not followed
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  http.setReuse(false);
  if (!http.begin(host, port, String(("/camera/hello?name=" + settings.name + "&number=" + mine).c_str()))) return Sent::kNoAlbum;
  int code = http.GET();
  if (code <= 0) return http.end(), Sent::kNoAlbum;
  // A longer answer is not from the album: do not even read it
  const bool fits = code == 200 && http.getSize() == static_cast<int>(albumlink::kNonceHex + 1 + albumlink::kProofHex);
  const std::string answer = fits ? std::string(http.getString().c_str()) : std::string();
  http.end();
  std::string theirs;
  if (!albumlink::albumIsOurs(settings.key, settings.name, mine, answer, theirs)) return Sent::kWrongAlbum;

  const std::string sign = albumlink::photoProof(settings.key, settings.name, theirs, picture.data, picture.size);
  if (!http.begin(host, port, String(("/camera/photo?name=" + settings.name + "&number=" + theirs + "&proof=" + sign).c_str()))) return Sent::kNoAlbum;
  http.addHeader("Content-Type", "image/jpeg");
  code = http.POST(picture.data, picture.size);
  http.end();
  if (code <= 0) return Sent::kNoAlbum;
  return code == 200 ? Sent::kYes : Sent::kRefused;
}

// ---------- One picture ----------

// Everything the camera is there for. Says on Serial how it went.
bool takeAndSend() {
  const uint32_t start = millis();
  startWifi(true);
  Picture picture;
  if (!takePicture(picture)) {
    Serial.println("The camera did not give a picture. Is its ribbon pushed in?");
    return false;
  }
  Serial.printf("Picture of %u bytes after %lu ms\n", static_cast<unsigned>(picture.size), static_cast<unsigned long>(millis() - start));
  bool sent = false;
  if (!waitForWifi(start)) {
    Serial.println("No Wi-Fi. Check its name and password, and that it is a 2.4 GHz network with WPA2 or WPA3.");
  } else {
    for (int attempt = 0; attempt < 2 && !sent && millis() - start < LAST_TRY_AT_MS; attempt++) {
      switch (sendPicture(picture)) {
        case Sent::kYes: sent = true; Serial.println("The album has it."); break;
        case Sent::kNoAlbum: Serial.println("The album does not answer. Is it running, and is its address right?"); break;
        case Sent::kWrongAlbum: Serial.println("That is not your album, or the name or the key is wrong. Nothing was sent."); break;
        case Sent::kRefused: Serial.println("The album refused the picture. Is its disk full?"); break;
      }
    }
  }
  free(picture.data);
  Serial.printf("Done after %lu ms\n", static_cast<unsigned long>(millis() - start));
  return sent;
}

void answer(bool sent) {
  digitalWrite(PIN_ANSWER, HIGH);
  delay(sent ? ANSWER_SENT_MS : ANSWER_NOT_SENT_MS);
  digitalWrite(PIN_ANSWER, LOW);
}

// ---------- Set-up over USB ----------

void show() {
  Serial.printf("wifi      %s\n", settings.wifi.empty() ? "not set" : settings.wifi.c_str());
  Serial.printf("password  %s\n", settings.password.empty() ? "not set" : "set");
  Serial.printf("album     %s\n", settings.album.empty() ? "not set" : settings.album.c_str());
  Serial.printf("name      %s\n", settings.name.empty() ? "not set" : settings.name.c_str());
  Serial.printf("key       %s\n", settings.hasKey ? "set" : "not set");
  Serial.printf("turned    %d\n", settings.turned);
  Serial.printf("mirrored  %d\n", settings.mirrored);
  if (missing()) Serial.printf("No pictures yet: \"%s\" is missing.\n", missing());
}

void help() {
  Serial.println("wifi NAME            your home Wi-Fi, 2.4 GHz");
  Serial.println("password TEXT        its password");
  Serial.println("album 192.168.1.20   the computer with the album, inside your home network");
  Serial.println("name front-door      this camera's name, as you gave it to the album");
  Serial.println("key 32 DIGITS        this camera's key, which the album printed");
  Serial.println("turned 1             turn the picture by half a turn, 0 for back");
  Serial.println("mirrored 1           swap left and right, 0 for back");
  Serial.println("photo                take a picture now and send it");
  Serial.println("show                 the settings, without the password and the key");
  Serial.println("forget               wipe all of it, before you give the camera away");
}

bool saveText(const char* name, const std::string& value) {
  store.begin("camera", false);
  const bool good = store.putString(name, value.c_str()) == value.size();
  store.end();
  return good;
}
bool saveYesNo(const char* name, const std::string& value) {
  if (value != "0" && value != "1") return false;
  store.begin("camera", false);
  const bool good = store.putBool(name, value == "1") == 1;
  store.end();
  return good;
}

// Does one line of set-up. Returns false if the line makes no sense.
bool obey(const std::string& line) {
  const size_t space = line.find(' ');
  const std::string word = line.substr(0, space), value = space == std::string::npos ? "" : line.substr(space + 1);
  uint8_t ip[4], key[albumlink::kKeySize];
  uint16_t port;
  if (word == "show") return show(), true;
  if (word == "help") return help(), true;
  if (word == "photo") {
    if (missing()) return show(), false;
    return takeAndSend();
  }
  if (word == "forget") {
    store.begin("camera", false);
    const bool good = store.clear();
    store.end();
    loadSettings();
    return good;
  }
  bool good = false;
  if (word == "wifi") {
    good = !value.empty() && value.size() <= 32 && saveText("wifi", value);
    store.begin("camera", false);
    store.remove("bssid");
    store.end();
  } else if (word == "password") {
    if (value.size() < 8 || value.size() > 63) Serial.println("A Wi-Fi password has 8 to 63 characters. Open networks are not used.");
    else good = saveText("password", value);
  } else if (word == "album") {
    if (!albumlink::homeAddress(value, ip, port)) Serial.println("Only an address inside a home network, such as 192.168.1.20 or 192.168.1.20:8080.");
    else good = saveText("album", value);
  } else if (word == "name") {
    if (!albumlink::goodName(value)) Serial.println("Up to 24 small letters, digits and dashes.");
    else good = saveText("name", value);
  } else if (word == "key") {
    if (albumlink::unhex(value, key, sizeof(key))) {
      store.begin("camera", false);
      good = store.putBytes("key", key, sizeof(key)) == sizeof(key);
      store.end();
    }
  } else if (word == "turned" || word == "mirrored") {
    good = saveYesNo(word.c_str(), value);
  }
  loadSettings();
  return good;
}

// Stays here for as long as the USB cable is in a computer.
void setUpOverUsb() {
  std::string line;
  bool greeted = false;
  while (HWCDC::isPlugged()) {
    if (!Serial) greeted = false;
    if (Serial && !greeted) {
      greeted = true;
      Serial.println("\nSnapshot camera. Type help and press Enter.");
      show();
    }
    if (!Serial.available()) {
      delay(10);
      continue;
    }
    const char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.size() < 100) line += c;
      continue;
    }
    if (line.empty()) continue;
    Serial.println(obey(line) ? "OK" : "Not done. Type help.");
    line.clear();
  }
}

// ---------- The camera's short life ----------

void setup() {
  digitalWrite(PIN_ANSWER, LOW);
  pinMode(PIN_ANSWER, OUTPUT);
  Serial.begin(115200);
  loadSettings();
  delay(50);  // time to notice a computer
  if (HWCDC::isPlugged()) {
    setUpOverUsb();
  } else {
    answer(!missing() && takeAndSend());
  }
  // Nothing more until the power comes back. Asleep it takes no picture, but the light stays on
  // for as long as the board has power.
  WiFi.mode(WIFI_OFF);
  esp_deep_sleep_start();
}

void loop() {}
