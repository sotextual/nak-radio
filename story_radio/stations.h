// Groups recordings by moment. A recording's name starts with its moment:
// "bedtime.wav" or "bedtime goodnight from mom.wav".
#pragma once
#include <algorithm>
#include <ctype.h>
#include <string>
#include <vector>

// The dial's positions, from left to right. tools/prepare_recordings.py and the
// on-screen radio use the same names, so change all three together.
constexpr const char* kMoments[] = {"morning", "homework", "miss you", "proud",
                                    "story",   "song",     "bedtime",  "surprise"};
constexpr int kMomentCount = sizeof(kMoments) / sizeof(kMoments[0]);

struct Station {
  const char* moment;
  std::vector<std::string> files;
};

// Returns the dial position for a .wav file's name, or -1 if it names no moment.
inline int momentFromName(std::string name) {
  for (char& c : name) c = tolower((unsigned char)c);
  if (name.size() < 4 || name.compare(name.size() - 4, 4, ".wav") != 0) return -1;
  for (int i = 0; i < kMomentCount; i++) {
    const std::string moment = kMoments[i];
    // The next character must not be a letter, so "songbird.wav" is not "song".
    if (name.compare(0, moment.size(), moment) == 0 &&
        !isalpha((unsigned char)name[moment.size()])) {
      return i;
    }
  }
  return -1;
}

// Always returns every moment, even empty ones, so each keeps its place on the dial.
inline std::vector<Station> buildStations(std::vector<std::string> names) {
  std::sort(names.begin(), names.end());
  std::vector<Station> stations;
  for (const char* moment : kMoments) stations.push_back({moment, {}});
  for (const std::string& name : names) {
    const int i = momentFromName(name);
    if (i >= 0) stations[i].files.push_back(name);
  }
  return stations;
}
