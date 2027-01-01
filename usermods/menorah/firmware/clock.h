#pragma once
// What time it is. The phone sets it each time the homepage connects, and the internet when the menorah is on Wi-Fi. The clock chip keeps it while the plug is out.

/*
 * Times are seconds since 1970, the same everywhere in the world. 0 = not known yet. The chip holds the same time, so no summer time in it either.
 * shared.zone makes local time of it, only calendar.h needs that.
 * The chip sits on the two wires in chips.h. Two families are known, each by its address: DS3231 and DS1307 (0x68),
 * and PCF8563 (0x51). Aharon's is a DS3231. NOT TRIED with a real one yet.
 * A chip that doesn't know the time gets a made-up one right away (Aharon, Dec 31), so that it runs: a new chip and an empty battery look the same otherwise. If it has lost that at the next start,
 * the battery is empty. Any date before 2026 is that made-up one, nothing goes by it: clockNow() stays 0 until the page or the internet brings the real time.
 * Without a chip the time is gone after a power loss, and comes back when a phone opens the homepage.
 * The one exception: a chip on its made-up date still counts seconds through a power loss. steadyNow() lets the 24-hour timer use that as a stopwatch, so it keeps its place
 * after a restart before any phone came (Aharon, Jan 1). The first real time jumps the clock from 2001 to now, and the timer's saved next night is saved again in real time then.
 */
enum ClockChip : uint8_t { NO_CHIP, CHIP_LOST_TIME, CHIP_OK, CHIP_NO_DATE }; // lost its time = the battery is empty. No date = it runs, but nobody told it the real time yet
constexpr uint32_t MADE_UP = 978307200; // January 1, 2001
static ClockChip clockChip = NO_CHIP;
static uint8_t chipAt = 0;            // its address, 0 = none
constexpr uint8_t DS3231 = 0x68, PCF8563 = 0x51;
constexpr uint32_t REAL_FROM = 1767225600; // January 1, 2026: a time before that is the chip's made-up one
static uint32_t madeUpTime = 0, madeUpAt = 0; // the chip's made-up time at this many ms. 0 = it has none, or it has the real time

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
static int fromBcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t toBcd(int v) { return v / 10 << 4 | v % 10; }

static uint32_t readChip() { // 0 = no chip, or it doesn't know
  if (!chipAt) return 0;
  uint8_t b[7], status = 0;
  const bool ds = chipAt == DS3231;
  if (!chipGet(chipAt, ds ? 0 : 2, b, 7) || (ds && !chipGet(chipAt, 0x0F, &status, 1))) return 0;
  if ((b[0] | status) & 0x80) { clockChip = CHIP_LOST_TIME; return 0; } // it stood still since it was set
  const int hour = fromBcd(b[2] & 0x3F), day = fromBcd(b[ds ? 4 : 3] & 0x3F), month = fromBcd(b[5] & 0x1F), year = 2000 + fromBcd(b[6]);
  const bool sane = month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour <= 23;
  if (year >= 2001 && year < 2026) { // it runs, on the made-up date. Only the 24-hour timer uses that, as a stopwatch
    clockChip = CHIP_NO_DATE;
    if (sane) { madeUpTime = dayOf(year, month, day) * 86400UL + hour * 3600UL + fromBcd(b[1] & 0x7F) * 60 + fromBcd(b[0] & 0x7F); madeUpAt = millis(); }
    return 0;
  }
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
    if (chipSend(chipAt, all, 8) && chipGet(chipAt, 0x0F, &status[1], 1)) { status[1] &= 0x7F; chipSend(chipAt, status, 2); } // it knows the time again
  } else {
    const uint8_t all[] = {2, s, min, h, toBcd(d), week, toBcd(m), toBcd(y - 2000)};
    chipSend(chipAt, all, 8);
  }
}

// ---- the time
static uint32_t clockTime = 0, clockAt = 0; // it was this time at this many ms

static uint32_t fakeTime = 0, fakeAt = 0;  // the sensor test: a made-up time, only for clockNow(). The chip keeps the real one
static void knowTime(uint32_t time) { clockTime = time; clockAt = millis(); clockLive = time || fakeTime; }
static uint32_t realNow() { return clockTime ? clockTime + (millis() - clockAt) / 1000 : 0; }
static uint32_t clockNow() { return fakeTime ? fakeTime + (millis() - fakeAt) / 1000 : realNow(); }

// For the 24-hour timer only: the real time if it is known, or else the chip's made-up one, which also goes on through a power loss. 0 = neither.
// A time before REAL_FROM is a made-up one: it can only be compared with another made-up one from the same chip
static uint32_t steadyNow() {
  if (clockLive) return clockNow();
  return clockChip == CHIP_NO_DATE && madeUpTime ? madeUpTime + (millis() - madeUpAt) / 1000 : 0;
}

static void setClock(uint32_t time, const char* from) { // from = who brought it, for the log
  const uint32_t before = realNow();
  const long off = before ? (long)((int64_t)time - before) : 0;
  if (!before || off > 2 || off < -2 || detailed()) leaveLog("clock", before ? "the time from %s, %ld seconds off" : "the time from %s, it didn't know it before", from, off);
  knowTime(time);
  if (!time) return;
  writeChip(time);
  madeUpTime = 0;
  if (clockChip == CHIP_NO_DATE || clockChip == CHIP_LOST_TIME) readChip(); // it has the real time now: CHIP_OK, so it is asked every hour again
}

static bool findClock() {
  chipAt = 0;
  clockChip = NO_CHIP;
  if (chipsOpen) for (uint8_t address : {DS3231, PCF8563}) if (!chipAt && chipSend(address, nullptr, 0)) chipAt = address;
  if (!chipAt) return false;
  clockChip = CHIP_LOST_TIME; // until it says a time
  const uint32_t time = readChip();
  if (time) knowTime(time);
  else if (clockTime || clockChip == CHIP_LOST_TIME) writeChip(clockTime ? realNow() : MADE_UP); // clockTime: a phone was here already
  if (clockChip == CHIP_LOST_TIME && !shared.clockWasSet) { clockChip = CHIP_NO_DATE; if (!clockTime) { madeUpTime = MADE_UP; madeUpAt = millis(); } } // it never ran before
  if (!shared.clockWasSet) { shared.clockWasSet = true; saveSoon(); }
  return true;
}

// WLED asks a time server on the internet by itself, twice a day, when ntpEnabled is on and there is Wi-Fi with internet. It counts in the same seconds
static uint32_t internetAt = 0; // ms. When the internet last said the time, 0 = never
static void takeInternetTime() {
  static unsigned long seen = NTP_NEVER;
  if (ntpLastSyncTime == seen) return;
  seen = ntpLastSyncTime;
  if (millis() - seen > 5000 || toki.getTimeSource() != TOKI_TS_NTP) return; // WLED moves that number too when the server can't be found
  const uint32_t time = toki.second();
  if (time < 1700000000) return;
  if (!clockTime && shared.nightMode == EVERY_24H) saveSoon();
  setClock(time, "the internet");
  internetAt = max(1UL, (unsigned long)millis());
}

static void watchChip() { // it can lose its wires, and get them back
  static uint32_t at = 0;
  static uint8_t fails = 0;
  if (!chipsOpen || millis() - at < LOOK_AGAIN) return;
  at = millis();
  if (clockChip == NO_CHIP) { fails = 0; findClock(); return; }
  if (chipSend(chipAt, nullptr, 0)) fails = 0;
  else if (++fails >= 2) { chipAt = 0; clockChip = NO_CHIP; } // the time goes on without it
}

static void runClock() {
  const Fake fake = fakeNow();
  const uint32_t wanted = fake.on ? fake.time : 0;
  static uint32_t had = 0;
  if (wanted != had) { had = wanted; fakeTime = wanted; fakeAt = millis(); }
  clockLive = clockTime || fakeTime;
  watchChip();
  takeInternetTime();
  const int zone = nextZone();
  if (zone != NO_ZONE && zone != shared.zone) { shared.zone = zone; saveSoon(); }
  const uint32_t phone = nextTime();
  if (internetAt && millis() - internetAt > 86400000) internetAt = 0;
  if (phone > 1700000000 && !internetAt) { // later than 2023, so it is a real time. The internet is right more often than a phone, so for a day after it the phone only brings the time zone
    if (!clockTime && shared.nightMode == EVERY_24H) saveSoon(); // from now on the next night can be saved with its time
    setClock(phone, "a phone");
  }
  // millis() starts over after 49 days, so don't count from too long ago
  const uint32_t madeHours = (millis() - madeUpAt) / 3600000;
  if (madeUpTime && madeHours) {
    madeUpTime += madeHours * 3600;
    madeUpAt += madeHours * 3600000;
    if (clockChip == CHIP_NO_DATE) readChip(); // the chip runs better than the board does
  }
  const uint32_t hours = (millis() - clockAt) / 3600000;
  if (!clockTime || !hours) return;
  clockTime += hours * 3600;
  clockAt += hours * 3600000;
  if (clockChip == CHIP_OK) if (const uint32_t exact = readChip()) { // it runs better than the board does
    const long off = (long)((int64_t)exact - realNow());
    if (off > 2 || off < -2 || detailed()) leaveLog("clock", "the clock chip moved the board's clock by %ld seconds (once an hour)", off);
    knowTime(exact);
  }
}
