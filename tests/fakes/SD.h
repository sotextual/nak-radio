#pragma once
#include "SPI.h"
class File {
 public:
  File() {}
  explicit File(const std::string& path) {
    namespace fs = std::filesystem;
    if (!fs::exists(path)) return;
    ok_ = true;
    name_ = fs::path(path).filename().string();
    if (fs::is_directory(path)) {
      dir_ = true;
      for (auto& e : fs::directory_iterator(path)) entries_.push_back(e.path().string());
    } else {
      f_.reset(fopen(path.c_str(), "rb"), fclose);
      size_ = fs::file_size(path);
    }
  }
  File(const std::string& path, const char* mode) : ok_(true), f_(fopen(path.c_str(), mode), fclose) {}
  void print(const char* s) { fputs(s, f_.get()); }
  explicit operator bool() const { return ok_; }
  size_t read(uint8_t* b, size_t n) { return fread(b, 1, n, f_.get()); }
  bool seek(uint32_t p) { return p <= size_ && !fseek(f_.get(), p, SEEK_SET); }
  size_t size() const { return size_; }
  const char* name() const { return name_.c_str(); }
  bool isDirectory() const { return dir_; }
  File openNextFile() { return next_ < entries_.size() ? File(entries_[next_++]) : File(); }
  void close() { ok_ = false; f_.reset(); }
 private:
  bool ok_ = false, dir_ = false;
  std::string name_;
  std::shared_ptr<FILE> f_;
  size_t size_ = 0, next_ = 0;
  std::vector<std::string> entries_;
};
constexpr const char* FILE_APPEND = "a";
struct FakeSD {
  bool exists(const char* p) { return std::filesystem::exists(fakeCard + p); }
  File open(const char* p, const char* mode) { return File(fakeCard + p, mode); }
  bool begin(int, SPIClass&) { return true; }
  File open(const char* p) { return File(fakeCard + p); }
};
extern FakeSD SD;
