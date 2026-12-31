#pragma once
// What time it is. The phone sets it each time the homepage opens. The clock chip keeps it while the plug is out.

/*
 * Times are seconds since 1970, the same everywhere in the world. 0 = not known yet. The chip holds the same time, so no summer time in it either.
 * shared.zone makes local time of it, only calendar.h needs that.
 * The chip is looked for when the menorah starts, and when its pins change. Two families are known, each by its address: DS3231 and DS1307 (0x68),
 * and PCF8563 (0x51). NOT TRIED with a real chip yet. Pins: shared.pins[PIN_CLOCK] = SDA, the next one = SCL.
 * Without a chip the time is gone after a power loss, and comes back when a phone opens the homepage.
 */
enum ClockChip : uint8_t { NO_CHIP, CHIP_LOST_TIME, CHIP_OK }; // lost its time = the battery is empty
static ClockChip clockChip = NO_CHIP;
static uint8_t chipAt = 0;            // its address, 0 = none
constexpr uint8_t DS3231 = 0x68, PCF8563 = 0x51;

// ---- dates. Days are counted from January 1, 1970
static int32_t dayOf(int y, int m, int d) {
  y -= m <= 2;
  const int era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
static void dateOf(int32_t day, int& y, int& m, int& d) {
  day += 719468;
  const int era = day / 146097, doe = day - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  y = yoe + era * 400 + (m <= 2);
}

// ---- the chip
static bool chipSend(uint8_t address, const uint8_t* bytes, int n) {
  Wire.beginTransmission(address);
  for (int i = 0; i < n; i++) Wire.write(bytes[i]);
  return Wire.endTransmission() == 0;
}
static bool chipGet(uint8_t reg, uint8_t* to, int n) {
  if (!chipSend(chipAt, &reg, 1) || Wire.requestFrom((int)chipAt, n) != n) return false;
  for (int i = 0; i < n; i++) to[i] = Wire.read();
  return true;
}
static int fromBcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t toBcd(int v) { return v / 10 << 4 | v % 10; }

static uint32_t readChip() { // 0 = no chip, or it doesn't know
  if (!chipAt) return 0;
  uint8_t b[7], status = 0;
  const bool ds = chipAt == DS3231;
  if (!chipGet(ds ? 0 : 2, b, 7) || (ds && !chipGet(0x0F, &status, 1))) return 0;
  if ((b[0] | status) & 0x80) { clockChip = CHIP_LOST_TIME; return 0; } // it stood still since it was set
  const int hour = fromBcd(b[2] & 0x3F), day = fromBcd(b[ds ? 4 : 3] & 0x3F), month = fromBcd(b[5] & 0x1F), year = 2000 + fromBcd(b[6]);
  if (year < 2026 || month < 1 || month > 12 || day < 1 || day > 31 || hour > 23) { clockChip = CHIP_LOST_TIME; return 0; }
  clockChip = CHIP_OK;
  return dayOf(year, month, day) * 86400UL + hour * 3600UL + fromBcd(b[1] & 0x7F) * 60 + fromBcd(b[0] & 0x7F);
}

static void writeChip(uint32_t time) {
  if (!chipAt) return;
  int y, m, d;
  dateOf(time / 86400, y, m, d);
  if (y > 2099) return; // it has two digits for the year
  const uint8_t s = toBcd(time % 60), min = toBcd(time / 60 % 60), h = toBcd(time / 3600 % 24), week = (time / 86400 + 4) % 7;
  if (chipAt == DS3231) {
    const uint8_t all[] = {0, s, min, h, (uint8_t)(week + 1), toBcd(d), toBcd(m), toBcd(y - 2000)};
    uint8_t status[2] = {0x0F, 0};
    if (chipSend(chipAt, all, 8) && chipGet(0x0F, &status[1], 1)) { status[1] &= 0x7F; chipSend(chipAt, status, 2); } // it knows the time again
  } else {
    const uint8_t all[] = {2, s, min, h, toBcd(d), week, toBcd(m), toBcd(y - 2000)};
    chipSend(chipAt, all, 8);
  }
}

static void findChip() {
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
  chipAt = 0;
  clockChip = NO_CHIP;
  if (a < 0 || b < 0 || a == b || i2c_sda >= 0) return; // the last one: WLED itself uses the only connection of this kind
  if (!PinManager::allocatePin(a, true, PinOwner::UM_Unspecified)) return;
  if (!PinManager::allocatePin(b, true, PinOwner::UM_Unspecified)) { PinManager::deallocatePin(a, PinOwner::UM_Unspecified); return; }
  sda = a; scl = b;
  Wire.begin(a, b);
  Wire.setTimeOut(20); // ms. With nothing connected it should give up quickly
  for (uint8_t address : {DS3231, PCF8563}) if (!chipAt && chipSend(address, nullptr, 0)) chipAt = address;
  if (chipAt) clockChip = CHIP_LOST_TIME; // until it says a time
  else letGo();
}

// ---- the time
static uint32_t clockTime = 0, clockAt = 0; // it was this time at this many ms

static uint32_t clockNow() { return clockTime ? clockTime + (millis() - clockAt) / 1000 : 0; }

static void setClock(uint32_t time) {
  clockTime = time;
  clockAt = millis();
  if (time) writeChip(time);
}

static void startClock() { findChip(); clockTime = readChip(); clockAt = millis(); }

static void runClock() {
  findChip();
  const int zone = phoneZone.exchange(NO_ZONE);
  if (zone != NO_ZONE && zone != shared.zone) { shared.zone = zone; shared.saveAt = millis() + 5000; }
  const uint32_t phone = phoneTime.exchange(0);
  if (phone > 1700000000) { // later than 2023, so it is a real time
    if (!clockTime && shared.nightMode == EVERY_24H) shared.saveAt = millis() + 5000; // from now on the next night can be saved with its time
    setClock(phone);
  }
  // millis() starts over after 49 days, so don't count from too long ago
  const uint32_t hours = (millis() - clockAt) / 3600000;
  if (!clockTime || !hours) return;
  clockTime += hours * 3600;
  clockAt += hours * 3600000;
  if (clockChip == CHIP_OK) if (const uint32_t exact = readChip()) { clockTime = exact; clockAt = millis(); } // it runs better than the board does
}
