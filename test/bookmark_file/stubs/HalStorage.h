#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "WString.h"

// A card in memory. Names that differ only in case are one file, as on FAT.
struct NoCase {
  bool operator()(const std::string& a, const std::string& b) const {
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) {
      return std::tolower(x) < std::tolower(y);
    });
  }
};

struct FakeNode {
  bool directory = false;
  std::string bytes;
};

using FakeCard = std::map<std::string, FakeNode, NoCase>;

class HalFile {
 public:
  FakeCard* card = nullptr;
  std::string path;
  size_t pos = 0;

  explicit operator bool() const { return card != nullptr; }
  bool isDirectory() const { return card && card->at(path).directory; }
  void close() { card = nullptr; }
  size_t fileSize() const { return card->at(path).bytes.size(); }
  bool seekSet(const size_t offset) {
    pos = offset;
    return offset <= fileSize();
  }
  int read(void* out, size_t size) {
    size = std::min(size, fileSize() - pos);
    std::memcpy(out, card->at(path).bytes.data() + pos, size);
    pos += size;
    return static_cast<int>(size);
  }
  HalFile openNextFile() {
    const std::string prefix = path == "/" ? path : path + "/";
    size_t index = 0;
    for (const auto& [name, node] : *card) {
      if (name.size() <= prefix.size() || name.compare(0, prefix.size(), prefix) != 0) continue;
      if (name.find('/', prefix.size()) != std::string::npos || index++ < pos) continue;
      ++pos;
      return {card, name, 0};
    }
    return {};
  }
  size_t getName(char* out, const size_t size) const {
    const std::string name = path.substr(path.find_last_of('/') + 1);
    std::snprintf(out, size, "%s", name.c_str());
    return name.size();
  }
};

class HalStorage {
 public:
  FakeCard card;

  static HalStorage& getInstance() {
    static HalStorage storage;
    return storage;
  }
  bool exists(const char* path) const { return card.count(path) != 0; }
  bool mkdir(const char* path) {
    card[path].directory = true;
    return true;
  }
  HalFile open(const char* path) { return exists(path) ? HalFile{&card, card.find(path)->first, 0} : HalFile{}; }
  bool openFileForRead(const char*, const std::string& path, HalFile& file) {
    file = open(path.c_str());
    return static_cast<bool>(file);
  }
  bool remove(const char* path) { return card.erase(path) != 0; }
  bool removeDir(const char* path) { return remove(path); }
  bool rename(const char* from, const char* to) {
    if (!exists(from) || exists(to)) return false;
    const std::string prefix = std::string(from) + "/";
    FakeCard next;
    for (const auto& [name, node] : card) {
      const bool itself = !NoCase{}(name, from) && !NoCase{}(from, name);
      const bool inside = name.compare(0, prefix.size(), prefix) == 0;
      next[itself || inside ? to + name.substr(std::strlen(from)) : name] = node;
    }
    card = std::move(next);
    return true;
  }
  // The device reads at most 50000 bytes, and stops growing the String when the heap has no larger block.
  String readFile(const char* path) {
    if (!exists(path)) return "";
    const std::string& bytes = card.at(path).bytes;
    return bytes.substr(0, std::min<size_t>({bytes.size(), 50000, String::maxBlock})).c_str();
  }
  bool writeFile(const char* path, const String& content) {
    card[path].bytes = content.c_str();
    return true;
  }
};

#define Storage HalStorage::getInstance()
