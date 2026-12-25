#include <gtest/gtest.h>

#include "util/FileDates.h"

namespace {
struct tm at(int y, int mo, int d, int h, int mi, int s) {
  struct tm t = {};
  t.tm_year = y - 1900;
  t.tm_mon = mo - 1;
  t.tm_mday = d;
  t.tm_hour = h;
  t.tm_min = mi;
  t.tm_sec = s;
  return t;
}
}  // namespace

TEST(FileDates, PacksEveryField) {
  uint16_t date = 0, time = 0;
  ASSERT_TRUE(filedates::pack(at(2026, 12, 25, 23, 58, 41), date, time));
  EXPECT_EQ((date >> 9) + 1980, 2026);
  EXPECT_EQ((date >> 5) & 15, 12);
  EXPECT_EQ(date & 31, 25);
  EXPECT_EQ(time >> 11, 23);
  EXPECT_EQ((time >> 5) & 63, 58);
  EXPECT_EQ((time & 31) * 2, 40);
}

TEST(FileDates, LaterIsAlwaysLarger) {
  uint16_t d1 = 0, t1 = 0, d2 = 0, t2 = 0;
  ASSERT_TRUE(filedates::pack(at(2026, 12, 31, 23, 59, 59), d1, t1));
  ASSERT_TRUE(filedates::pack(at(2027, 1, 1, 0, 0, 0), d2, t2));
  EXPECT_LT((uint32_t{d1} << 16) | t1, (uint32_t{d2} << 16) | t2);
}

TEST(FileDates, ALeapSecondStaysInTheMinute) {
  uint16_t date = 0, time = 0;
  ASSERT_TRUE(filedates::pack(at(2026, 6, 30, 23, 59, 60), date, time));
  EXPECT_EQ((time & 31) * 2, 58);
}

TEST(FileDates, YearsTheFormatCannotHoldAreRefused) {
  uint16_t date = 0, time = 0;
  EXPECT_FALSE(filedates::pack(at(1970, 1, 1, 0, 0, 0), date, time));
  EXPECT_FALSE(filedates::pack(at(2108, 1, 1, 0, 0, 0), date, time));
}
