// Story radio, version 1: the knob picks a moment, such as bedtime, and the
// speaker plays a parent's messages for it. The light means there is a message
// the child has not heard, and the heart button says "I heard this one".
// Board: ESP32-S3 (N16R8). Needs the "esp32" board package, version 3.0 or newer.

#include <ESP_I2S.h>
#include <SD.h>
#include <SPI.h>
#include <algorithm>
#include <map>

#include "button.h"
#include "dial.h"
#include "name_list.h"
#include "stations.h"
#include "wav.h"

// Wiring. GPIO35-37 are taken by this board's extra memory, so avoid them.
constexpr int PIN_KNOB = 4;
constexpr int PIN_HEART = 5;  // button to GND
constexpr int PIN_LIGHT = 6;  // LED through a 220-330 ohm resistor to GND
constexpr int PIN_SD_CS = 10;
constexpr int PIN_SD_MOSI = 11;
constexpr int PIN_SD_SCK = 12;
constexpr int PIN_SD_MISO = 13;
constexpr int PIN_AMP_BCLK = 15;
constexpr int PIN_AMP_LRC = 16;
constexpr int PIN_AMP_DIN = 17;

constexpr int VOLUME_PERCENT = 40;
constexpr int STATIC_LEVEL = 1200;  // loudness of the hiss, out of 32767
constexpr uint32_t STATIC_MS = 400;
constexpr uint32_t IDLE_RATE = 22050;
constexpr uint32_t THANKS_MS = 1000;  // the light blinks this long after a heart
constexpr uint32_t BLINK_MS = 250;
constexpr uint32_t BOOKMARK_AFTER_S = 10;  // shorter listens start over
constexpr uint32_t REWIND_S = 3;           // step back a little when resuming
constexpr size_t FRAMES = 256;  // audio handled per loop, about 6-30 ms

I2SClass amp;
Dial dial;
Button heart;
NameList heardList("/heard.txt");
NameList heartList("/hearts.txt");  // for sending to the parent once the radio has Wi-Fi
std::vector<Station> stations;

int tuned = -1;
size_t nextFile = 0;
File story;
std::string storyName;  // the message playing now, or else the last one
uint32_t bytesLeft = 0;
uint32_t storySize = 0;
std::map<std::string, uint32_t> bookmarks;  // bytes already played, until unplugged
uint16_t channels = 1;
uint32_t currentRate = 0;
uint32_t staticUntil = 0;
uint32_t thanksSince = 0;
bool thanking = false;
bool somethingNew = false;

int16_t input[FRAMES * 2];
int16_t output[FRAMES * 2];  // always left + right pairs

bool setRate(uint32_t rate) {
  if (rate == currentRate) return true;
  if (currentRate) amp.end();
  currentRate = 0;
  amp.setPins(PIN_AMP_BCLK, PIN_AMP_LRC, PIN_AMP_DIN);
  if (!amp.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("The amplifier output did not start.");
    return false;
  }
  currentRate = rate;
  return true;
}

// Long stories get interrupted, so remember the place when one is cut short.
void stopStory() {
  if (bytesLeft) {
    const uint32_t played = storySize - bytesLeft;
    const uint32_t bytesPerSecond = currentRate * channels * sizeof(int16_t);
    if (played >= BOOKMARK_AFTER_S * bytesPerSecond) bookmarks[storyName] = played - REWIND_S * bytesPerSecond;
  }
  if (story) story.close();
  bytesLeft = 0;
}

void findNew() {
  somethingNew = false;
  for (const Station& s : stations)
    for (const std::string& name : s.files) somethingNew |= !heardList.has(name);
}

void updateHeart(uint32_t now) {
  // The button joins its pin to GND, so LOW means pressed.
  if (heart.pressed(digitalRead(PIN_HEART) == LOW, now) && !storyName.empty() && heartList.add(storyName)) {
    Serial.printf("Heart for %s\n", storyName.c_str());
    thanking = true;
    thanksSince = now;
  }
  if (now - thanksSince >= THANKS_MS) thanking = false;
  const bool blink = (now - thanksSince) / BLINK_MS % 2 == 0;
  digitalWrite(PIN_LIGHT, (thanking ? blink : somethingNew) ? HIGH : LOW);
}

// Opens the next playable recording for this moment, if any are left.
void startNextStory() {
  stopStory();
  Station& station = stations[tuned];
  while (nextFile < station.files.size()) {
    const std::string name = station.files[nextFile];
    const std::string path = "/" + name;
    story = SD.open(path.c_str());
    WavInfo info;
    const char* problem = story ? readWavHeader(story, info) : "could not open it";
    const auto mark = bookmarks.find(name);
    const uint32_t skip = mark != bookmarks.end() && mark->second < info.dataSize ? mark->second : 0;
    if (!problem && !story.seek(info.dataStart + skip)) problem = "could not reach the audio";
    if (!problem && setRate(info.sampleRate)) {
      channels = info.channels;
      storySize = info.dataSize;
      bytesLeft = info.dataSize - skip;
      bookmarks.erase(name);
      storyName = name;
      nextFile++;
      Serial.printf(skip ? "Resuming %s\n" : "Playing %s\n", path.c_str());
      return;
    }
    Serial.printf("Skipped %s: %s\n", path.c_str(), problem ? problem : "audio output failed");
    if (story) story.close();
    if (!problem) {
      nextFile++;
      continue;
    }
    // Forget a bad file, or the light would stay on for a message nobody can hear.
    station.files.erase(station.files.begin() + nextFile);
    findNew();
  }
}

// Fills output with the story. Returns the number of frames written.
size_t fillStory() {
  const size_t frameBytes = channels * sizeof(int16_t);
  size_t want = FRAMES * frameBytes;
  if (want > bytesLeft) want = bytesLeft;
  const size_t got = story.read(reinterpret_cast<uint8_t*>(input), want);
  const size_t frames = got / frameBytes;
  bytesLeft = got == want ? bytesLeft - got : 0;  // a short read means a card error
  for (size_t i = 0; i < frames; i++) {
    const int left = input[i * channels];
    const int right = input[i * channels + channels - 1];  // same as left for mono
    output[i * 2] = left * VOLUME_PERCENT / 100;
    output[i * 2 + 1] = right * VOLUME_PERCENT / 100;
  }
  return frames;
}

size_t fillStatic() {
  for (size_t i = 0; i < FRAMES; i++) {
    output[i * 2] = output[i * 2 + 1] = random(-STATIC_LEVEL, STATIC_LEVEL + 1);
  }
  return FRAMES;
}

size_t fillSilence() {
  memset(output, 0, sizeof(output));
  return FRAMES;
}

std::vector<std::string> listCard() {
  std::vector<std::string> names;
  File root = SD.open("/");
  while (root) {
    File entry = root.openNextFile();
    if (!entry) break;
    if (!entry.isDirectory()) names.push_back(entry.name());
    entry.close();
  }
  return names;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_HEART, INPUT_PULLUP);
  pinMode(PIN_LIGHT, OUTPUT);
  delay(1000);
  setRate(IDLE_RATE);

  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  while (!SD.begin(PIN_SD_CS, SPI)) {
    Serial.println("Can't find a microSD card. Check the wiring and the card.");
    delay(2000);
  }

  stations = buildStations(listCard());
  Serial.println("Messages found:");
  for (const Station& s : stations) Serial.printf("  %s: %u\n", s.moment, unsigned(s.files.size()));
  heardList.load();
  heartList.load();
  findNew();
}

void loop() {
  if (!currentRate && !setRate(IDLE_RATE)) {
    delay(1000);
    return;
  }

  const uint32_t now = millis();
  updateHeart(now);
  const int station = dial.update(analogRead(PIN_KNOB), int(stations.size()), now);

  if (station != tuned) {
    tuned = station;
    nextFile = 0;
    stopStory();
    staticUntil = now + STATIC_MS;
    // New messages first, or a child would sit through every old story to reach one.
    std::vector<std::string>& files = stations[tuned].files;
    std::sort(files.begin(), files.end());
    std::stable_partition(files.begin(), files.end(), [](const std::string& f) { return !heardList.has(f); });
    Serial.printf("Tuned to %s\n", stations[tuned].moment);
  }

  const bool hiss = dial.moving() || int32_t(staticUntil - now) > 0;
  if (!hiss && !bytesLeft && tuned >= 0) startNextStory();

  // write() waits until the amplifier has room, which sets the loop's pace.
  // Silence is sent too, so the speaker never repeats old sound.
  const bool playing = !hiss && bytesLeft;
  size_t frames = hiss ? fillStatic() : playing ? fillStory() : fillSilence();
  amp.write(reinterpret_cast<uint8_t*>(output), frames * 2 * sizeof(int16_t));

  if (playing && !bytesLeft && heardList.add(storyName)) findNew();  // it played to the end
}
