#include "FileDates.h"

#ifndef SIMULATOR
#include <FS.h>  // before SdFat.h, as in HalStorage.cpp
#include <SdFat.h>
#include <TrustedTime.h>
#endif

namespace filedates {

#ifndef SIMULATOR
namespace {
// Called by SdFat, under the storage lock, whenever a file is made or its changes are written.
void now(uint16_t* date, uint16_t* time) {
  const auto epoch = static_cast<time_t>(trustedtime::trustedNow());
  struct tm local = {};
  if (epoch > 0) localtime_r(&epoch, &local);
  if (epoch > 0 && pack(local, *date, *time)) return;
  // SdFat's own date for a file without a clock, which every file had before: new ones don't sort below those.
  *date = FS_DEFAULT_DATE;
  *time = FS_DEFAULT_TIME;
}
}  // namespace

void begin() { FsDateTime::setCallback(now); }
#else
void begin() {}  // the computer's own file system dates its files
#endif

}  // namespace filedates
