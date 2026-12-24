#include <gtest/gtest.h>

#include "TiltGesture.h"

using namespace tiltgesture;

TEST(TiltGesture, TiltUsesTheAxisOfTheOrientationAndIgnoresTwist) {
  EXPECT_FLOAT_EQ(turnRate(300, 10, 900, PORTRAIT, TILT).rate, 300);
  EXPECT_FLOAT_EQ(turnRate(300, 10, 900, INVERTED, TILT).rate, -300);
  EXPECT_FLOAT_EQ(turnRate(10, 300, 900, LANDSCAPE_CW, TILT).rate, -300);
  EXPECT_FLOAT_EQ(turnRate(10, 300, 900, LANDSCAPE_CCW, TILT).rate, 300);
}

TEST(TiltGesture, TwistIsTheSameInEveryOrientationAndIgnoresTilt) {
  for (uint8_t orientation = 0; orientation < 4; ++orientation) {
    EXPECT_FLOAT_EQ(turnRate(900, 900, 200, orientation, TWIST).rate, 200);
    EXPECT_FLOAT_EQ(turnRate(900, 900, -200, orientation, TWIST).rate, -200);
  }
}

TEST(TiltGesture, WithBothTheFasterMotionCounts) {
  EXPECT_FLOAT_EQ(turnRate(300, 0, -100, PORTRAIT, TILT_AND_TWIST).rate, 300);
  EXPECT_FLOAT_EQ(turnRate(100, 0, -300, PORTRAIT, TILT_AND_TWIST).rate, -300);
}

TEST(TiltGesture, UnknownStoredValuesFallBackToTilt) { EXPECT_FLOAT_EQ(turnRate(300, 10, 900, 9, 9).rate, 300); }

TEST(TiltGesture, TurningBackAfterATwistIsNotAPageTurn) {
  EXPECT_TRUE(isTwistReturn(true, false, true, true, 700));
  EXPECT_TRUE(isTwistReturn(true, true, true, false, 700));
  EXPECT_FALSE(isTwistReturn(true, true, true, true, 700));               // the same way again
  EXPECT_FALSE(isTwistReturn(true, false, true, true, TWIST_RETURN_MS));  // later: meant
  EXPECT_FALSE(isTwistReturn(false, false, true, true, 700));             // a tilt after a twist is meant
  EXPECT_FALSE(isTwistReturn(true, false, false, true, 700));             // nothing was twisted before
}

TEST(TiltGesture, SaysWhichMotionCounted) {
  EXPECT_TRUE(turnRate(0, 0, 200, PORTRAIT, TWIST).twist);
  EXPECT_FALSE(turnRate(300, 0, 900, PORTRAIT, TILT).twist);
  EXPECT_TRUE(turnRate(100, 0, 300, PORTRAIT, TILT_AND_TWIST).twist);
  EXPECT_FALSE(turnRate(300, 0, 100, PORTRAIT, TILT_AND_TWIST).twist);
}
