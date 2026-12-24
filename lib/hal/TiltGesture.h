#pragma once

#include <cmath>
#include <cstdint>

// Which motion turns pages, and how a gyro sample becomes one signed "turn speed" (deg/s, positive = next page).
// No Arduino here, so the host tests can build it.
namespace tiltgesture {

// Persisted as CrossPointSettings::tiltGesture.
enum Motion : uint8_t { TILT = 0, TWIST = 1, TILT_AND_TWIST = 2 };

// Same values as CrossPointOrientation in HalTiltSensor.h.
enum Orientation : uint8_t { PORTRAIT = 0, LANDSCAPE_CW = 1, INVERTED = 2, LANDSCAPE_CCW = 3 };

// Left/right tilt. On the X3 PCB: X axis in portrait, Y axis in landscape.
inline float tiltRate(const float gx, const float gy, const uint8_t orientation) {
  switch (orientation) {
    case INVERTED:
      return -gx;
    case LANDSCAPE_CW:
      return -gy;
    case LANDSCAPE_CCW:
      return gy;
    default:
      return gx;
  }
}

// The speed that counts for the chosen motion. A twist (turning the reader like a steering wheel, kos25k #46) is
// around the axis through the screen, so it is the same in every orientation. The tilt mapping above puts X and Y so
// that Z points into the screen (X x Y, right-handed), which makes a clockwise twist, seen by the reader, positive.
// With both motions on, the faster one counts, so one movement never turns two pages.
struct Turn {
  float rate;  // deg/s, positive = next page
  bool twist;  // the twist counted, not the tilt
};

inline Turn turnRate(const float gx, const float gy, const float gz, const uint8_t orientation, const uint8_t motion) {
  const float tilt = tiltRate(gx, gy, orientation);
  if (motion == TWIST || (motion == TILT_AND_TWIST && std::fabs(gz) > std::fabs(tilt))) return {gz, true};
  return {tilt, false};
}

// A twist is followed by turning the reader back to level, and a slow return is still fast enough to count after the
// normal cooldown. So a twist the other way soon after a twist that turned a page is taken as that return. A tilt never
// is.
constexpr unsigned long TWIST_RETURN_MS = 1500;

inline bool isTwistReturn(const bool twist, const bool forward, const bool lastTwist, const bool lastForward,
                          const unsigned long sinceLastMs) {
  return twist && lastTwist && forward != lastForward && sinceLastMs < TWIST_RETURN_MS;
}

}  // namespace tiltgesture
