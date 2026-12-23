#pragma once
#include <string>
struct FakeRecents {
  void updatePath(const std::string&, const std::string&, const std::string&, const std::string&) {}
};
inline FakeRecents RECENT_BOOKS;
