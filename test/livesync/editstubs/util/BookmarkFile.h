#pragma once
#include <HalStorage.h>
// A note's bookmarks, filed by its path without the ending as on the device.
struct BookmarkFile {
  static std::string fileOf(const std::string& path) { return "/marks" + path.substr(0, path.find_last_of('.')); }
  static bool moveFor(const std::string& from, const std::string& to, bool& moved, bool = false) {
    if (!Storage.exists(fileOf(from).c_str())) return true;
    return moved = Storage.replaceFile(fileOf(from).c_str(), fileOf(to).c_str());
  }
};
