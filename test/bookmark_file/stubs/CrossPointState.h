#pragma once

#include <string>

struct FakeState {
  std::string openEpubPath;
  bool saveToFile() { return true; }
};
inline FakeState APP_STATE;
