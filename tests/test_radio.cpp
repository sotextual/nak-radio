// Runs the real sketch on a computer with a pretend knob, card and amplifier.
#include "fakes/Arduino.h"
double fakeMs = 0;
int fakeKnob = 0;
bool fakeHeart = false, fakeLight = false;
std::string fakeCard, serialLog;
std::vector<int16_t> heard;
uint32_t heardRate = 0;
#include "../story_radio/story_radio.ino"
FakeSerial Serial;
SPIClass SPI;
FakeSD SD;

int checks = 0;
#define CHECK(x) do { checks++; if (!(x)) { printf("FAILED line %d: %s\n%s", __LINE__, #x, serialLog.c_str()); exit(1); } } while (0)

void put(std::string& s, uint32_t v, int n) { while (n--) { s += char(v); v >>= 8; } }

// A WAV whose samples all equal `level`, so we can tell recordings apart.
std::string wav(int level, int ms, int rate = 16000, int ch = 1, int bits = 16, bool extra = false) {
  std::string data, s = "RIFF", junk = extra ? std::string("LIST\3\0\0\0abc\0", 12) : "";
  for (int i = 0; i < rate / 1000 * ms * ch; i++) put(data, uint16_t(i % ch ? -level : level), 2);
  put(s, 36 + junk.size() + data.size(), 4);
  s += "WAVEfmt ";
  put(s, 16, 4); put(s, 1, 2); put(s, ch, 2); put(s, rate, 4);
  put(s, rate * ch * bits / 8, 4); put(s, ch * bits / 8, 2); put(s, bits, 2);
  s += junk + "data";
  put(s, data.size(), 4);
  return s + data;
}
void save(const std::string& name, const std::string& s) {
  FILE* f = fopen((fakeCard + "/" + name).c_str(), "wb");
  fwrite(s.data(), 1, s.size(), f);
  fclose(f);
}
void run(uint32_t ms) { const uint32_t end = millis() + ms; while (millis() < end) loop(); }
long countHeard(int v) { return std::count(heard.begin(), heard.end(), int16_t(v)); }
std::string readCard(const std::string& name) {
  std::string s;
  if (FILE* f = fopen((fakeCard + "/" + name).c_str(), "rb")) {
    for (int c; (c = fgetc(f)) != EOF;) s += char(c);
    fclose(f);
  }
  return s;
}
void pressHeart() { fakeHeart = true; run(100); fakeHeart = false; run(100); }
int count(const std::string& what) {
  int n = 0;
  for (size_t p = 0; (p = serialLog.find(what, p)) != std::string::npos; p++) n++;
  return n;
}

int main() {
  CHECK(momentFromName("morning.wav") == 0);
  CHECK(momentFromName("Miss You 2.WAV") == 2);
  CHECK(momentFromName("bedtime goodnight.wav") == 6);
  CHECK(momentFromName("songbird.wav") == -1);
  CHECK(momentFromName("beach.wav") == -1);
  CHECK(momentFromName("._bedtime.wav") == -1);  // hidden files that Macs leave on cards
  CHECK(momentFromName("bedtime.mp3") == -1);
  CHECK(momentFromName(".wav") == -1);

  { // A knob resting on a border must not flicker.
    Dial d;
    d.update(2047, 2, 0);
    int changes = 0, last = d.update(2047, 2, 0);
    for (int t = 1; t < 20000; t++) {
      int s = d.update(2048 + rand() % 81 - 40, 2, t);
      changes += s != last;
      last = s;
    }
    CHECK(changes == 0);
    CHECK(Dial().update(4095, 5, 0) == 4);
    CHECK(Dial().update(0, 0, 0) == -1);
  }

  { // A bouncing contact counts as one press, and holding it adds no more.
    Button b;
    int presses = 0;
    for (int t = 0; t < 1000; t++) presses += b.pressed(t < 10 ? t % 2 : t < 500, t);
    CHECK(presses == 1);
    CHECK(!b.pressed(true, 2000) && b.pressed(true, 2040));
  }

  char dir[] = "/tmp/radioXXXXXX";
  fakeCard = mkdtemp(dir);
  save("proud a.wav", wav(10000, 500, 16000, 1, 16, true));  // extra chunk before the audio
  save("proud b.wav", wav(12000, 500, 44100, 2));            // stereo, another rate
  save("morning.wav", wav(8000, 3000));
  save("homework bad.wav", "this is not audio at all");
  save("homework eight.wav", wav(1, 100, 16000, 1, 8));
  save("homework good.wav", wav(6000, 500));
  save("story.wav", wav(4000, 500).substr(0, 5044));         // cut-off copy
  save("surprise.wav", wav(2000, 500));
  save("notes.txt", "x");

  setup();
  CHECK(stations.size() == 8);
  CHECK(count("  homework: 3\n") == 1);
  CHECK(count("  bedtime: 0\n") == 1);  // empty moments keep their place

  const auto turnTo = [](int moment) { fakeKnob = moment * 512 + 256; };

  turnTo(0);
  run(200);
  pressHeart();  // nothing has played yet, so there is nothing to thank for
  CHECK(readCard("hearts.txt").empty());
  CHECK(fakeLight);  // new messages are waiting
  run(1100);
  CHECK(count("Playing /morning.wav") == 1);
  CHECK(countHeard(3200) > 0);  // 8000 at 40% volume

  // Turning the knob mid-message switches moments and plays both messages in order.
  heard.clear();
  turnTo(3);
  run(3000);
  CHECK(count("Tuned to proud") == 1);
  CHECK(count("Tuned to homework") == 0);  // swept past, so never announced
  CHECK(serialLog.find("/proud a.wav") < serialLog.find("/proud b.wav"));
  CHECK(countHeard(4000) == 16000 / 2 * 2);          // every sample, both sides
  CHECK(countHeard(4800) == 44100 / 1000 * 500);     // left side of the stereo file
  CHECK(countHeard(-4800) == 44100 / 1000 * 500);    // right side
  CHECK(heardRate == 44100);

  heard.clear();
  run(1000);  // finished: silence, no replay
  CHECK(countHeard(0) == long(heard.size()));
  CHECK(count("Playing /proud") == 2);

  turnTo(1);
  run(3000);
  CHECK(count("Skipped /homework bad.wav: not a WAV file") == 1);
  CHECK(count("Skipped /homework eight.wav: needs 16-bit PCM") == 1);
  CHECK(count("Playing /homework good.wav") == 1);

  heard.clear();
  turnTo(4);
  run(3000);
  CHECK(countHeard(1600) == 2500 * 2);

  // An empty moment plays a short hiss, then stays silent.
  const int played = count("Playing ");
  turnTo(6);
  run(2000);
  CHECK(count("Tuned to bedtime") == 1);
  CHECK(count("Playing ") == played);
  heard.clear();
  run(500);
  CHECK(countHeard(0) == long(heard.size()));

  turnTo(7);
  run(3000);
  CHECK(count("Playing /surprise.wav") == 1);

  // Only messages that played to the end count as heard.
  CHECK(readCard("heard.txt").find("morning.wav") == std::string::npos);
  CHECK(readCard("heard.txt").find("proud a.wav\nproud b.wav\nhomework good.wav\n") == 0);
  CHECK(fakeLight);

  // The heart is saved once for each message, and the light blinks as a thank-you.
  fakeHeart = true;
  bool wentOff = false;
  for (int i = 0; i < 40; i++) { run(20); wentOff |= !fakeLight; }
  fakeHeart = false;
  CHECK(wentOff);
  run(1500);
  CHECK(fakeLight);
  pressHeart();
  CHECK(readCard("hearts.txt") == "surprise.wav\n");

  // After unplugging, the radio remembers. The light goes off once all is heard.
  for (const char* bad : {"homework bad.wav", "homework eight.wav"}) std::filesystem::remove(fakeCard + "/" + bad);
  setup();
  tuned = -1;
  run(100);
  CHECK(fakeLight);  // morning is still unheard
  turnTo(0);
  run(5000);
  CHECK(!fakeLight);
  setup();
  run(100);
  CHECK(!fakeLight);
  save("bedtime new.wav", wav(3000, 200));
  setup();
  run(100);
  CHECK(fakeLight);

  // New messages play before old ones, even when their names sort later.
  serialLog.clear();
  save("proud z.wav", wav(9000, 300));
  setup();
  tuned = -1;
  turnTo(3);
  run(4000);
  CHECK(serialLog.find("Playing /proud z.wav") < serialLog.find("Playing /proud a.wav"));

  // A long story that is cut short carries on 3 seconds before that place.
  save("story z long.wav", wav(7000, 30000));
  setup();
  turnTo(4);
  while (!count("Playing /story z long.wav")) run(20);
  run(15000);
  turnTo(5);
  run(1000);
  heard.clear();
  turnTo(4);
  run(25000);
  CHECK(count("Resuming /story z long.wav") == 1);
  const double seconds = countHeard(2800) / 2 / 16000.0;
  CHECK(seconds > 17 && seconds < 19);
  CHECK(readCard("heard.txt").find("story z long.wav") != std::string::npos);
  const int again = count("Playing /story z long.wav");
  turnTo(5);
  run(1000);
  turnTo(4);
  run(3000);
  CHECK(count("Playing /story z long.wav") == again + 1);  // finished, so it starts over

  std::filesystem::remove_all(fakeCard);
  printf("%d checks passed\n", checks);
}
