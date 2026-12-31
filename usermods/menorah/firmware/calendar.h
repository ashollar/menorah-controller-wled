#pragma once
// Input: the date. In this mode the menorah knows by itself which night of Chanukah it is, and lights it at the time the owner set.

/*
 * The dates come from docs/chanukah-dates.csv, 2026 to 2125. (The clock chips stop at 2099.) Friday and Saturday have their own time: Friday is before Shabbos, Saturday is after it.
 * Before Chanukah it is night 0. After the eighth night everything stays on for a month, then it is night 0 again.
 * It needs the time (clock.h) and the time zone. The phone brings both. The zone is the one of December, so it is right on Chanukah even if the phone was last here in the summer.
 */
constexpr int STAYS = 30; // days

static int32_t localMinutes() { return clockNow() / 60 + shared.zone; } // since 1970, on the wall clock where the menorah is
static bool knowsDate() { return clockNow() && shared.zone != NO_ZONE; }
static int lightingTime(int32_t day) { const int week = (day + 4) % 7; return shared.lightAt[week == 5 ? 1 : week == 6 ? 2 : 0]; } // 0 = Sunday

static int nightByDate(int32_t minutes) { // 0-8
  const int32_t day = minutes / 1440;
  int32_t first = 0;
  for (uint16_t evening : FIRST_CANDLE) if (evening <= day) first = evening;
  if (!first || day - first > 7 + STAYS) return 0;
  return min(8, (int)(day - first) + (minutes % 1440 >= lightingTime(day)));
}

// The next time it lights a candle, and which one. 0 = never, the list ends
static int32_t nextLighting(int32_t minutes, int& night) {
  for (uint16_t evening : FIRST_CANDLE) {
    if (evening + 7 < minutes / 1440) continue;
    for (night = 1; night <= 8; night++) {
      const int32_t day = evening + night - 1, at = day * 1440 + lightingTime(day);
      if (at > minutes) return at;
    }
  }
  return night = 0;
}

static void runCalendar() {
  static int last = -1; // the night it asked for
  static uint32_t at = 0;
  if (shared.nightMode != BY_DATE || !knowsDate()) { last = -1; return; }
  if (last >= 0 && millis() - at < 500) return;
  at = millis();
  const int night = nightByDate(localMinutes());
  if (night == last) return;
  leave(last >= 0 && night > last ? CANDLE_TIME : DATE_SAYS);
  last = night;
}
