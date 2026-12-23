#pragma once
#include <HalStorage.h>
// The highlights of a note, filed by its path as on the device.
struct ClippingStore {
  static std::string fileOf(const std::string& path) {
    return "/clips/" + std::to_string(std::hash<std::string>{}(path));
  }
  static bool moveBook(const std::string& from, const std::string& to) {
    if (Storage.exists(to.c_str()) || Storage.exists(fileOf(to).c_str())) return false;
    if (!Storage.rename(from.c_str(), to.c_str())) return false;
    if (Storage.exists(fileOf(from).c_str())) Storage.rename(fileOf(from).c_str(), fileOf(to).c_str());
    return true;
  }
};
