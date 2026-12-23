#pragma once

#include <string>

struct FakeFavourites {
  void updatePath(const std::string&, const std::string&) {}
};
inline FakeFavourites FAVOURITES;
