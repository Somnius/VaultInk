#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// The part of Arduino's String the code under test and ArduinoJson use. As on the device, concat() fails and leaves
// the text as it was when the block would be larger than the heap has (maxBlock).
class String {
 public:
  static inline size_t maxBlock = SIZE_MAX;

  String() = default;
  String(const char* s) : value_(s ? s : "") {}
  String& operator=(const char* s) {
    value_ = s ? s : "";
    return *this;
  }
  bool concat(const char* s) {
    const std::string more = s ? s : "";
    if (value_.size() + more.size() > maxBlock) return false;
    value_ += more;
    return true;
  }
  const char* c_str() const { return value_.c_str(); }
  size_t length() const { return value_.length(); }
  bool isEmpty() const { return value_.empty(); }

 private:
  std::string value_;
};

class StringSumHelper : public String {};
