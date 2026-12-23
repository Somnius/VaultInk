#pragma once

#include <string>

struct FakeRecentBooks {
  void updatePath(const std::string&, const std::string&, const std::string&, const std::string&) {}
};
inline FakeRecentBooks RECENT_BOOKS;
