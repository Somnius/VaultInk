#include <gtest/gtest.h>

#include "activities/reader/HoldPageTurn.h"

namespace {
HoldPageTurn::Buttons nextDown() { return {false, true, false, true, 0}; }
HoldPageTurn::Buttons nextHeld(const uint32_t ms) { return {false, false, false, true, ms}; }
HoldPageTurn::Buttons prevHeld(const uint32_t ms) { return {false, false, true, false, ms}; }

// Turns between the press at 1000 and `ms` later, asked every 10 ms.
int turnsIn(const uint32_t ms, const uint32_t interval) {
  HoldPageTurn hold;
  int turns = hold.update(nextDown(), 1000, interval, false);
  for (uint32_t t = 10; t <= ms; t += 10) turns += hold.update(nextHeld(t), 1000 + t, interval, false);
  return turns;
}
}  // namespace

TEST(HoldPageTurn, ThePressItselfAndAShortHoldRepeatNothing) {
  EXPECT_EQ(turnsIn(0, 100), 0);
  EXPECT_EQ(turnsIn(490, 100), 0);
}

TEST(HoldPageTurn, RepeatsAtTheInterval) {
  EXPECT_EQ(turnsIn(1000, 100), 6);   // 500, 600 ... 1000
  EXPECT_EQ(turnsIn(2000, 500), 4);   // 500, 1000, 1500, 2000
  EXPECT_EQ(turnsIn(3000, 1000), 3);  // 1000, 2000, 3000
}

TEST(HoldPageTurn, GoesBackWithThePreviousButton) {
  HoldPageTurn hold;
  hold.update({true, false, true, false, 0}, 1000, 200, false);
  EXPECT_EQ(hold.update(prevHeld(600), 1600, 200, false), -1);
}

TEST(HoldPageTurn, StopsWhenLetGoAndStaysStopped) {
  HoldPageTurn hold;
  hold.update(nextDown(), 1000, 100, false);
  EXPECT_EQ(hold.update(nextHeld(600), 1600, 100, false), 1);
  EXPECT_EQ(hold.update({}, 1700, 100, false), 0);
  EXPECT_EQ(hold.update(nextHeld(900), 1900, 100, false), 0);
}

TEST(HoldPageTurn, ABusyScreenDropsTheTurnInsteadOfQueueingIt) {
  HoldPageTurn hold;
  hold.update(nextDown(), 1000, 100, false);
  for (uint32_t t = 500; t < 1500; t += 10) EXPECT_EQ(hold.update(nextHeld(t), 1000 + t, 100, true), 0);
  EXPECT_EQ(hold.update(nextHeld(1500), 2500, 100, false), 1);
  EXPECT_EQ(hold.update(nextHeld(1510), 2510, 100, false), 0);
}

TEST(HoldPageTurn, AButtonHeldBeforeTheBookOpenedDoesNothing) {
  HoldPageTurn hold;
  EXPECT_EQ(hold.update(nextHeld(5000), 6000, 100, false), 0);
}

TEST(HoldPageTurn, AnotherPressUnderAMenuIsNotTheSameHold) {
  HoldPageTurn hold;
  hold.update(nextDown(), 1000, 100, false);
  // Not asked for 4 s (a menu was open); the button now down has been down for 700 ms only.
  EXPECT_EQ(hold.update(nextHeld(700), 5000, 100, false), 0);
  EXPECT_EQ(hold.update(nextHeld(1700), 6000, 100, false), 0);
}

TEST(HoldPageTurn, ALongChapterBuildDoesNotEndTheHold) {
  HoldPageTurn hold;
  hold.update(nextDown(), 1000, 100, false);
  EXPECT_EQ(hold.update(nextHeld(4000), 5000, 100, false), 1);
}

TEST(HoldPageTurn, BothButtonsTurnNothing) {
  HoldPageTurn hold;
  hold.update({true, true, true, true, 0}, 1000, 100, false);
  EXPECT_EQ(hold.update({false, false, true, true, 900}, 1900, 100, false), 0);
}

TEST(HoldPageTurn, StopEndsTheRun) {
  HoldPageTurn hold;
  hold.update(nextDown(), 1000, 100, false);
  hold.stop();
  EXPECT_EQ(hold.update(nextHeld(900), 1900, 100, false), 0);
}

TEST(HoldPageTurn, RunningOnlyWhilePagesRepeatAndEndsByItself) {
  HoldPageTurn hold;
  hold.update(nextDown(), 100000, 100, false);
  EXPECT_FALSE(HoldPageTurn::running(100000));
  ASSERT_EQ(hold.update(nextHeld(600), 100600, 100, false), 1);
  EXPECT_TRUE(HoldPageTurn::running(102000));
  EXPECT_FALSE(HoldPageTurn::running(102600));
}

TEST(HoldPageTurn, SurvivesTheMillisWrap) {
  HoldPageTurn hold;
  hold.update(nextDown(), 0xFFFFFF00u, 100, false);
  EXPECT_EQ(hold.update(nextHeld(600), 0xFFFFFF00u + 600, 100, false), 1);
}

TEST(HoldPageTurn, TheScreenshotComboEndsTheRun) {
  HoldPageTurn hold;
  hold.update(nextDown(), 1000, 100, false);
  HoldPageTurn::cancelAll();
  EXPECT_EQ(hold.update(nextHeld(2500), 3500, 100, false), 0);
  hold.update(nextDown(), 5000, 100, false);  // a new press works again
  EXPECT_EQ(hold.update(nextHeld(600), 5600, 100, false), 1);
}
