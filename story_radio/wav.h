// Reads the header of a WAV file. A WAV is a list of labelled chunks: "fmt "
// describes the audio and "data" holds the samples. Other chunks may sit
// between them, so we walk the list instead of assuming a 44-byte header.
#pragma once
#include <stdint.h>
#include <string.h>

struct WavInfo {
  uint32_t sampleRate = 0;
  uint16_t channels = 0;
  uint32_t dataStart = 0;
  uint32_t dataSize = 0;
};

inline uint16_t le16(const uint8_t* p) { return p[0] | (p[1] << 8); }
inline uint32_t le32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) |
         (uint32_t(p[3]) << 24);
}

// FileT needs read(uint8_t*, size_t), seek(uint32_t) and size(), like SD's File.
// Returns nullptr when the file is playable, otherwise the reason it is not.
template <typename FileT>
const char* readWavHeader(FileT& file, WavInfo& info) {
  uint8_t b[16];
  const uint32_t fileSize = file.size();
  if (!file.seek(0) || file.read(b, 12) != 12) return "file is too short";
  if (memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) return "not a WAV file";

  bool haveFormat = false;
  uint32_t pos = 12;
  while (fileSize >= 8 && pos <= fileSize - 8) {
    if (!file.seek(pos) || file.read(b, 8) != 8) return "could not read a chunk";
    const uint32_t size = le32(b + 4);
    const uint32_t body = pos + 8;
    const uint32_t left = fileSize - body;

    if (!memcmp(b, "fmt ", 4)) {
      if (size < 16 || file.read(b, 16) != 16) return "bad format chunk";
      info.channels = le16(b + 2);
      info.sampleRate = le32(b + 4);
      if (le16(b) != 1 || le16(b + 14) != 16) return "needs 16-bit PCM";
      if (info.channels < 1 || info.channels > 2) return "needs 1 or 2 channels";
      if (info.sampleRate < 8000 || info.sampleRate > 48000) return "needs 8-48 kHz";
      haveFormat = true;
    } else if (!memcmp(b, "data", 4)) {
      if (!haveFormat) return "no format before the audio";
      info.dataStart = body;
      info.dataSize = size < left ? size : left;
      info.dataSize -= info.dataSize % (info.channels * 2);
      return info.dataSize ? nullptr : "no audio inside";
    }
    if (size > left) break;
    pos = body + size + (size & 1);  // chunks are padded to an even length
  }
  return "no audio found";
}
