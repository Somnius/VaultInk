#include "util/BatteryCurrent.h"

#ifndef SIMULATOR
#include <Arduino.h>
#include <BoardConfig.h>
#include <HalGPIO.h>
#include <HalPowerManager.h>
#include <Wire.h>
#endif

namespace batterycurrent {

#ifdef SIMULATOR
// No I2C gauge in the simulator.
bool available() { return false; }
bool read(int&) { return false; }
bool cached(int&) { return false; }
#else

bool available() {
  const auto& gauge = BoardConfig::ACTIVE.batteryGauge;
  return gauge.gaugeAddr != 0 && gauge.gaugeType == BoardConfig::GaugeType::Bq27220;
}

bool read(int& milliamps) {
  if (!available()) return false;
  powerManager.getBatteryPercentage();  // sets up the gauge's I2C bus on the first call
  const auto& gauge = BoardConfig::ACTIVE.batteryGauge;
#if SOC_I2C_NUM > 1
  TwoWire& wire = gauge.i2cBus == 1 ? Wire1 : Wire;
#else
  TwoWire& wire = Wire;  // one I2C bus on this chip (ESP32-C3)
#endif
  wire.beginTransmission(gauge.gaugeAddr);
  wire.write(static_cast<uint8_t>(BQ27220_CUR_REG));
  if (wire.endTransmission(false) != 0) return false;
  if (wire.requestFrom(gauge.gaugeAddr, static_cast<uint8_t>(2), static_cast<uint8_t>(true)) < 2) return false;
  const int lo = wire.read();
  const int hi = wire.read();
  milliamps = static_cast<int16_t>(static_cast<uint16_t>(lo | (hi << 8)));
  return true;
}

bool cached(int& milliamps) {
  static constexpr unsigned long CACHE_MS = 3000;
  static unsigned long lastRead = 0;
  static bool readOnce = false;
  static bool valid = false;
  static int value = 0;
  const unsigned long now = millis();
  if (!readOnce || now - lastRead >= CACHE_MS) {
    readOnce = true;
    lastRead = now;
    valid = read(value);
  }
  if (valid) milliamps = value;
  return valid;
}
#endif

}  // namespace batterycurrent
