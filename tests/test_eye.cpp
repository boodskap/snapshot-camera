// Runs the camera board's own sketch against the real album program. The camera, the Wi-Fi and
// the storage are pretend, the messages are not. Runs on a computer: tests/run.sh
#include <cstdio>

#include "camera_eye.ino"

uint32_t fakeMs = 0, highMs = 0;
int answerPin = 0, pictures = 0;
bool asleep = false, cameraThere = true, cameraOn = false, plugged = false;
std::map<std::string, std::string> flash;
std::vector<std::string> askedFor;
std::string fakePicture = std::string("\xff\xd8\xff", 3) + std::string(150000, 'p') + "\xff\xd9", typed, printed;
sensor_t fakeSensor = {{0x2642}, 0, 0};
FakeWifi WiFi;
HWCDC Serial;
bool HWCDC::isPlugged() { return plugged && !typed.empty(); }
int HWCDC::available() { return static_cast<int>(typed.size()); }
char HWCDC::read() { const char c = typed[0]; typed.erase(0, 1); return c; }
void HWCDC::print(const char* text) { printed += text; }
void HWCDC::println(const char* text) { printed += std::string(text) + "\n"; }

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n%s\n", __LINE__, #x, printed.c_str()); failures++; } } while (0)

static void start() {
  fakeMs = 0, highMs = 0, asleep = false, printed.clear(), askedFor.clear(), pictures = 0;
  settings = Settings();
  setup();
  CHECK(asleep && !cameraOn && answerPin == LOW);
}
// Gives the board power from the battery, and returns how long its answer was.
static uint32_t wake() { plugged = false; start(); return highMs; }
static void type(const std::string& lines) { plugged = true; typed = lines; start(); }

int main(int, char** args) {
  const std::string port = args[1], key = args[2];

  // Not set up: no picture is even taken
  CHECK(wake() == ANSWER_NOT_SENT_MS && pictures == 0);
  // In a computer it takes none by itself either
  type("show\n");
  CHECK(pictures == 0 && highMs == 0);

  // Mistakes are refused
  type("password short\nalbum 8.8.8.8\nalbum example.com\nalbum 192.168.1.20:0\nname Front Door\nkey 1234\nphoto\n");
  CHECK(printed.find("OK") == std::string::npos && pictures == 0);

  type("wifi My Home\r\npassword wifi secret\r\nalbum 192.168.1.20:" + port + "\r\nname front-door\r\nkey " + key + "\r\nshow\r\n");
  CHECK(printed.find("Not done") == std::string::npos);
  CHECK(printed.find("wifi secret") == std::string::npos && printed.find(key) == std::string::npos);

  // One picture, and it arrives
  CHECK(wake() == ANSWER_SENT_MS && printed.find("The album has it") != std::string::npos);
  CHECK(askedFor.size() == 2 && askedFor[0] == "192.168.1.20 GET /camera/hello" && askedFor[1] == "192.168.1.20 POST /camera/photo");
  // The second time it knows the channel. A router that has changed it is still found
  CHECK(flash["channel"] == "6");
  WiFi.channelNow = 11;
  CHECK(wake() == ANSWER_SENT_MS && flash["channel"] == "11");
  // From the set-up too
  type("photo\n");
  CHECK(printed.find("OK") != std::string::npos);

  // Wrong key: the album is not trusted, so no picture leaves
  type("key 00000000000000000000000000000000\n");
  CHECK(wake() == ANSWER_NOT_SENT_MS);
  for (const std::string& one : askedFor) CHECK(one.find("POST") == std::string::npos);
  type("key " + key + "\n");

  // No Wi-Fi, no camera: an answer all the same, in time
  WiFi.there = false;
  CHECK(wake() == ANSWER_NOT_SENT_MS && fakeMs < 20000);
  WiFi.there = true;
  cameraThere = false;
  CHECK(wake() == ANSWER_NOT_SENT_MS && askedFor.empty());
  cameraThere = true;

  // Which way up
  const int turns[2][2] = {{0, 0}, {1, 1}};
  for (int i = 0; i < 2; i++) {
    type(std::string("turned ") + (i ? "1" : "0") + "\n");
    fakeSensor.id.PID = 0x2642;
    wake();
    CHECK(fakeSensor.vflip == turns[i][0] && fakeSensor.hmirror == turns[i][1]);
    fakeSensor.id.PID = OV3660_PID;
    wake();
    CHECK(fakeSensor.vflip == !turns[i][0] && fakeSensor.hmirror == turns[i][1]);
  }

  type("forget\n");
  CHECK(flash["wifi"].empty() && flash["key"].empty());
  CHECK(wake() == ANSWER_NOT_SENT_MS && pictures == 0);

  // Addresses
  uint8_t ip[4];
  uint16_t p;
  for (const char* good : {"192.168.0.1", "10.1.2.3:80", "172.16.0.9", "172.31.255.1:65535"}) CHECK(albumlink::homeAddress(good, ip, p));
  for (const char* bad : {"", "192.168.0", "192.168.0.256", "172.32.0.1", "172.15.0.1", "127.0.0.1", "11.0.0.1", "192.168.0.1:70000", "192.168.0.1 x", "192.168.0.1:", "192.168.0.1:80x"})
    CHECK(!albumlink::homeAddress(bad, ip, p));

  std::printf(failures ? "%d checks failed\n" : "All checks of the camera board passed\n", failures);
  return failures != 0;
}
