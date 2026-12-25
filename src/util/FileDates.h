#pragma once

#include <cstdint>
#include <ctime>

// The date and time of the files the reader writes on the SD card (kos25k #41).
namespace filedates {

// The two 16-bit numbers FAT and exFAT keep (local time, 2-second steps). False outside 1980-2107.
inline bool pack(const struct tm& t, uint16_t& date, uint16_t& time) {
  const int year = t.tm_year + 1900;
  if (year < 1980 || year > 2107) return false;
  date = static_cast<uint16_t>(((year - 1980) << 9) | ((t.tm_mon + 1) << 5) | t.tm_mday);
  time = static_cast<uint16_t>((t.tm_hour << 11) | (t.tm_min << 5) | ((t.tm_sec > 59 ? 59 : t.tm_sec) / 2));
  return true;
}

// Gives the SD library the clock. Before the clock is known (a board without a clock chip that has never been online)
// files get SdFat's own date, 1 January of the year of the build, as every file did before.
void begin();

}  // namespace filedates
