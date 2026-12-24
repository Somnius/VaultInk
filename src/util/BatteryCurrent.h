#pragma once

// Battery current in mA, negative while the battery drains, on boards whose fuel gauge measures it (BQ27220: the X3).
// The CW2017/CW2015 gauges have no current register.
namespace batterycurrent {

bool available();

// BQ27220 Current() (0x0C): instant, updated every second, reads 0 within its Deadband (5 mA by default).
// False when it can't be read.
bool read(int& milliamps);

// The same, read at most every 3 seconds: one page draws its status bar more than once, and the number has to be the
// same each time. Call it under the render lock.
bool cached(int& milliamps);

}  // namespace batterycurrent
