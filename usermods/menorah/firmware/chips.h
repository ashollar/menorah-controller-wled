#pragma once
// The two wires (I2C) that the small chips share: the clock (clock.h), the UV sensor (sensor.h) and the power meter (power_meter.h).

/*
 * Each chip answers to its own address, so they can all sit on the same two pins: shared.pins[PIN_CLOCK] = data (SDA), the next one = clock (SCL).
 * What Aharon uses, Dec 31: DS3231 at 0x68 (with its memory chip at 0x57, not used), LTR390 at 0x53, INA226 at 0x40. They run on 3.3 V.
 * They are looked for when the menorah starts, and when the pins change. If none answers, the two pins are free again.
 */
static bool chipsOpen = false;
static bool findClock(), findUv(), findMeter();

static bool chipSend(uint8_t address, const uint8_t* bytes, int n) {
  Wire.beginTransmission(address);
  for (int i = 0; i < n; i++) Wire.write(bytes[i]);
  return Wire.endTransmission() == 0;
}
static bool chipSet(uint8_t address, uint8_t reg, uint8_t value) { const uint8_t both[] = {reg, value}; return chipSend(address, both, 2); }
static bool chipGet(uint8_t address, uint8_t reg, uint8_t* to, int n) {
  if (!chipSend(address, &reg, 1) || Wire.requestFrom((int)address, n) != n) return false;
  for (int i = 0; i < n; i++) to[i] = Wire.read();
  return true;
}

static void findChips() {
  static int8_t sda = -1, scl = -1; // ours now
  static int8_t triedSda = -1, triedScl = -1;
  const int8_t a = shared.pins[PIN_CLOCK], b = shared.pins[PIN_CLOCK + 1];
  if (a == triedSda && b == triedScl) return;
  triedSda = a; triedScl = b;
  auto letGo = [&]() {
    if (sda < 0) return;
    Wire.end();
    PinManager::deallocatePin(sda, PinOwner::UM_Unspecified);
    PinManager::deallocatePin(scl, PinOwner::UM_Unspecified);
    sda = scl = -1;
  };
  letGo();
  chipsOpen = a >= 0 && b >= 0 && a != b && i2c_sda < 0; // the last one: WLED itself uses the only connection of this kind
  if (chipsOpen && !PinManager::allocatePin(a, true, PinOwner::UM_Unspecified)) chipsOpen = false;
  if (chipsOpen && !PinManager::allocatePin(b, true, PinOwner::UM_Unspecified)) { PinManager::deallocatePin(a, PinOwner::UM_Unspecified); chipsOpen = false; }
  if (chipsOpen) {
    sda = a; scl = b;
    Wire.begin(a, b);
    Wire.setTimeOut(20); // ms. With nothing connected it should give up quickly
  }
  const bool any = findClock() | findUv() | findMeter(); // | and not ||: every one has to look
  if (!any) { letGo(); chipsOpen = false; }
}
