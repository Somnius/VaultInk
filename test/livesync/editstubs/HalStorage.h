#pragma once
// An in-memory SD card that, like FAT and exFAT, treats names that differ only in case as one file.
#include <LiveSyncProfiles.h>

#include <algorithm>
#include <cstring>
#include <map>
#include <string>

namespace card {
inline std::map<std::string, std::string> files;
inline std::string unreadable;    // reading this file fails
inline std::string failRenameTo;  // a rename to this path fails
inline std::map<std::string, std::string>::iterator find(const std::string& path) {
  return std::find_if(files.begin(), files.end(),
                      [&](const auto& f) { return livesync::cardKey(f.first) == livesync::cardKey(path); });
}
inline void reset() {
  files.clear();
  unreadable.clear();
  failRenameTo.clear();
}
}  // namespace card

class HalFile {
 public:
  std::string* bytes = nullptr;
  explicit operator bool() const { return bytes != nullptr; }
  bool isDirectory() const { return false; }
  size_t fileSize() const { return bytes->size(); }
  size_t write(const uint8_t* data, size_t len) { return bytes->append(reinterpret_cast<const char*>(data), len), len; }
  bool close() { return bytes = nullptr, true; }
};

struct HalStorage {
  bool exists(const char* path) { return card::find(path) != card::files.end(); }
  bool remove(const char* path) {
    const auto it = card::find(path);
    if (it == card::files.end()) return false;
    card::files.erase(it);
    return true;
  }
  bool rename(const char* from, const char* to) {
    if (!exists(from) || exists(to) || card::failRenameTo == to) return false;
    const std::string text = card::find(from)->second;
    remove(from);
    card::files[to] = text;
    return true;
  }
  bool replaceFile(const char* tmp, const char* path) { return (!exists(path) || remove(path)) && rename(tmp, path); }
  bool removeDir(const char*) { return true; }
  bool ensureDirectoryExists(const char*) { return true; }
  bool openFileForRead(const char*, const std::string& path, HalFile& file) {
    if (!exists(path.c_str()) || card::unreadable == path) return false;
    file.bytes = &card::find(path)->second;
    return true;
  }
  bool openFileForWrite(const char*, const std::string& path, HalFile& file) {
    if (exists(path.c_str())) remove(path.c_str());
    file.bytes = &card::files[path];
    return true;
  }
  bool readFileToString(const char* module, const std::string& path, size_t cap, std::string& out) {
    HalFile file;
    out.clear();
    if (!openFileForRead(module, path, file) || file.bytes->empty() || file.bytes->size() > cap) return false;
    out = *file.bytes;
    return true;
  }
};
inline HalStorage Storage;
