#pragma once

#include <HalStorage.h>

#include <string>

struct ClippingStore {
  static bool deleteForFilePath(const std::string&, const std::string&) { return true; }
  static bool moveBook(const std::string& from, const std::string& to) {
    return Storage.rename(from.c_str(), to.c_str());
  }
};
