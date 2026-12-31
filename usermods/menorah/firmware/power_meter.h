#pragma once
// The power meter: volts and amps of whatever runs through its board. Only shows them, on the Advanced page. Nothing acts on them yet.

/*
 * INA226. It measures the tiny voltage over a resistor on its board, so it has to know that resistor: shared.shunt, in tenths of a milliohm.
 * On the 20 A board it should say R002 = 2 milliohm = 20. NOT TRIED with a real one yet.
 */
constexpr uint8_t MOST_FAILS = 5;
constexpr uint32_t LOOK_AGAIN = 60000; // ms. For a chip that stopped answering
struct PowerMeter {
  uint8_t at = 0;                      // its address, 0 = none
  int32_t milliVolts = -1, milliAmps = 0, most = 0; // most = since it was plugged in
};
static PowerMeter meter;

static bool meterGet(uint8_t reg, uint16_t& value) { // big end first
  uint8_t b[2];
  if (!chipGet(meter.at, reg, b, 2)) return false;
  value = b[0] << 8 | b[1];
  return true;
}

static bool findMeter() {
  meter.at = 0;
  meter.milliVolts = -1;
  if (!chipsOpen) return false;
  for (uint8_t address = 0x40; address < 0x50; address++) {
    uint16_t maker;
    meter.at = address;
    if (chipSend(address, nullptr, 0) && meterGet(0xFE, maker) && maker == 0x5449) { // "TI"
      const uint8_t setup[] = {0, 0x47, 0x27}; // average of 64 readings, about 7 a second, all the time
      if (chipSend(address, setup, 3)) return true;
    }
  }
  meter.at = 0;
  return false;
}

static void runMeter() {
  static uint32_t readAt = 0;
  static uint8_t fails = 0;
  if (!chipsOpen || millis() - readAt < (meter.at ? 1000 : LOOK_AGAIN)) return;
  readAt = millis();
  if (!meter.at) { fails = 0; findMeter(); return; }
  uint16_t shunt, volts;
  if (!meterGet(1, shunt) || !meterGet(2, volts)) { if (++fails >= MOST_FAILS) { meter.at = 0; meter.milliVolts = -1; } return; }
  fails = 0;
  meter.milliVolts = volts * 5 / 4;                                     // steps of 1.25 mV
  meter.milliAmps = abs((int16_t)shunt) * 25 / max(1, (int)shared.shunt); // steps of 2.5 uV. No minus: the wires may go in either way around
  meter.most = max(meter.most, meter.milliAmps);
}
