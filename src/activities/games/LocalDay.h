#pragma once

#include <Habits.h>

#include <cstdint>
#include <ctime>

// The day number (habits::Day) of a UTC epoch in the clock's time zone, so a day ends at local midnight.
inline habits::Day localDay(const int64_t epoch) {
  const time_t t = static_cast<time_t>(epoch);
  struct tm local{};
  localtime_r(&t, &local);
  return habits::dayFromDate(local.tm_year + 1900, static_cast<uint8_t>(local.tm_mon + 1),
                             static_cast<uint8_t>(local.tm_mday));
}
