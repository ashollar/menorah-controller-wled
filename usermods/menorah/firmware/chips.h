#pragma once
// The two wires (I2C) that the small chips share: the clock (clock.h), the UV sensor (sensor.h) and the power meter (power_meter.h).

/*
 * Each chip answers to its own address, so they can all sit on the same two pins: shared.pins[PIN_CLOCK] = data (SDA), the next one = clock (SCL).
 * What Aharon uses, Dec 31: DS3231 at 0x68 (with its memory chip at 0x57, not used), LTR390 at 0x53, INA226 at 0x40. They run on 3.3 V.
 * They are looked for when the menorah starts, and when the pins change. If none answers, the two pins are free again.
 */
constexpr uint32_t LOOK_AGAIN = 60000; // ms. For a chip that stopped answering
static bool chipsOpen = false;
static bool findClock(), findUv(), findMeter();

// Does it work right now? One for each, and only the module that owns it sets it. Everything that needs the meter, the time or the light asks this and nothing else, and does without when it is false.
// The power checks are only a second layer: losing the meter must never stop the menorah from working (Aharon, Dec 31).
static std::atomic<bool> meterLive{false}; // power_meter.h: it answers, and brings new readings
static bool clockLive = false;             // clock.h: the real time is known, from the chip, a phone or the internet. The chip itself is clockChip
static bool uvLive = false;                // sensor.h: the UV sensor answers

// The power meter is read by a task of its own, so only one at a time may use the wires. Nobody holds them for longer than one question, about half a millisecond
#ifdef ESP_PLATFORM
static SemaphoreHandle_t chipMutex = nullptr; // findChips() makes it, before there is that task
struct ChipTurn {
  ChipTurn() { if (chipMutex) xSemaphoreTakeRecursive(chipMutex, portMAX_DELAY); }
  ~ChipTurn() { if (chipMutex) xSemaphoreGiveRecursive(chipMutex); }
};
#else
struct ChipTurn { ChipTurn() {} };
#endif

// For the log: questions to a chip that got no answer, since the start. Looking whether a chip is there doesn't count. 0 = the power meter, 1 = the clock, 2 = the UV sensor
static std::atomic<uint32_t> chipFails[3];
static void chipFailed(uint8_t address) { chipFails[address == 0x53 ? 2 : address == 0x68 || address == 0x51 ? 1 : 0]++; }
static bool chipSend(uint8_t address, const uint8_t* bytes, int n) {
  const ChipTurn turn;
  Wire.beginTransmission(address);
  for (int i = 0; i < n; i++) Wire.write(bytes[i]);
  const bool ok = Wire.endTransmission() == 0;
  if (!ok && n) chipFailed(address);
  return ok;
}
static bool chipSet(uint8_t address, uint8_t reg, uint8_t value) { const uint8_t both[] = {reg, value}; return chipSend(address, both, 2); }
static bool chipGet(uint8_t address, uint8_t reg, uint8_t* to, int n) {
  const ChipTurn turn;
  if (!chipSend(address, &reg, 1)) return false;
  if (Wire.requestFrom((int)address, n) != n) { chipFailed(address); return false; }
  for (int i = 0; i < n; i++) to[i] = Wire.read();
  return true;
}

static void findChips() {
  static int8_t sda = -1, scl = -1; // ours now
  static int8_t triedSda = -1, triedScl = -1;
  const int8_t a = shared.pins[PIN_CLOCK], b = shared.pins[PIN_CLOCK + 1];
  if (!nextLookAgain() && a == triedSda && b == triedScl) return;
  triedSda = a; triedScl = b;
#ifdef ESP_PLATFORM
  if (!chipMutex) chipMutex = xSemaphoreCreateRecursiveMutex();
#endif
  const ChipTurn turn;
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
