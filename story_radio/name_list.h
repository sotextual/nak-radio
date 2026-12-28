// A list of recording names kept in a text file on the card, one per line, so
// the radio still knows them after it is unplugged.
#pragma once
#include <SD.h>
#include <set>
#include <string>

class NameList {
 public:
  explicit NameList(const char* path) : path_(path) {}

  void load() {
    names_.clear();
    if (!SD.exists(path_)) return;
    File file = SD.open(path_);
    if (!file) return;
    std::string name;
    uint8_t c;
    while (file.read(&c, 1) == 1) {
      if (c == '\n') {
        if (!name.empty()) names_.insert(name);
        name.clear();
      } else if (c != '\r') {
        name += char(c);
      }
    }
    file.close();
    // A last line without its line break was cut off by unplugging, so skip it.
  }

  bool has(const std::string& name) const { return names_.count(name) > 0; }

  // Returns false if the name was already there. A name that can't be written
  // to the card still counts until the radio is unplugged.
  bool add(const std::string& name) {
    if (!names_.insert(name).second) return false;
    File file = SD.open(path_, FILE_APPEND);
    if (file) {
      file.print((name + "\n").c_str());
      file.close();
    } else {
      Serial.printf("Could not save to %s\n", path_);
    }
    return true;
  }

 private:
  const char* path_;
  std::set<std::string> names_;
};
