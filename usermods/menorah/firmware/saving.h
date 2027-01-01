#pragma once
// Input: power save. The day has parts, each with its own lights: on or off, how bright, bulbs or not. When a new part begins, it asks for what that one says.

/*
 * Two kinds of schedule, shared.schedule:
 * Day / night   Day, Night (so many hours after nightfall), Late night (until it is day). When it is night comes from "When the night moves on":
 *               at sunset or by hand = the UV sensor, every 24 hours = the timer, each round begins at nightfall, by date = the time the candles are lit.
 *               Only the sensor knows when the night ends. The other two take nightLength hours.
 * Clock times   up to 6, each lasts until the next one. Needs the clock.
 * It asks once, when a part begins or when someone changes the part that is on now. So whatever a person does in between stays until the next part.
 * While it can't know (no sensor, no clock), it asks for nothing.
 * Lights off = WLED off, so power_switch.h cuts the strips' power and they take nothing.
 */
static Tune nightLength = {6, 20, 15}; // hours

// Minutes since it became night. -1 = it is day, -2 = not known
struct Evening { bool was = false, first = true; uint32_t darkAt = 0, before = 0; }; // before = minutes it was dark already when the plug went in
static Evening evening;
static int sinceNightfall() {
  Evening& e = evening;
  if (sunKnown && shared.dark && !e.was) {
    e.darkAt = millis();
    const uint32_t gone = clockNow() - shared.nightfallAt;
    e.before = e.first && shared.nightfallAt && clockLive && gone < 16 * 3600 ? gone / 60 : 0;
  }
  if (sunKnown) { e.was = shared.dark; e.first = false; }
  int since;
  if (shared.nightMode == EVERY_24H) since = (1440 - timerLeft() / 60000 % 1440) % 1440;
  else if (shared.nightMode == BY_DATE) {
    if (!knowsDate()) return -2;
    const int32_t now = localMinutes(), day = now / 1440;
    since = now - (day * 1440 + lightingTime(day));
    if (since < 0) since = now - ((day - 1) * 1440 + lightingTime(day - 1));
  }
  else return !sunKnown ? -2 : !shared.dark ? -1 : (int)(e.before + (millis() - e.darkAt) / 60000);
  return since < nightLength * 60 ? since : -1;
}

static volatile int sinceNow = -2; // for the page

static int untilNightfall() { // minutes, for the page. -1 = nobody can know, like with the sensor
  if (shared.nightMode == EVERY_24H) return timerLeft() / 60000 % 1440;
  if (shared.nightMode != BY_DATE || !knowsDate()) return -1;
  const int32_t now = localMinutes(), day = now / 1440, left = day * 1440 + lightingTime(day) - now;
  return left > 0 ? left : (day + 1) * 1440 + lightingTime(day + 1) - now;
}

static int rowOfNow() { // DAY_PARTS and more = one of the clock times, -1 = not known
  const Schedule& s = shared.schedule;
  const int since = sinceNow = sinceNightfall(); // always, it has to see the sunset
  if (!s.timed) return since == -2 ? -1 : since < 0 ? ROW_DAY : since < s.nightHours * 60 ? ROW_NIGHT : ROW_LATE;
  if (!knowsDate() || !s.times) return -1;
  const int now = localMinutes() % 1440;
  int row = s.times - 1; // before the first one it is still the last one, from yesterday
  for (int i = 0; i < s.times; i++) if (s.time[i].at <= now) row = i;
  return DAY_PARTS + row;
}
static const SaveRow& rowOf(int row) { return row < DAY_PARTS ? shared.schedule.part[row] : shared.schedule.time[row - DAY_PARTS]; }

static int rowNow = -1;   // the one it asked for last, -1 = none
static SaveRow rowAsked;
static void askRowAgain() { rowNow = -1; }                             // power save was just turned on
static bool rowKeepsOff() { return rowNow >= 0 && !rowAsked.on; }      // the lights are off because of it

static void runSaving() {
  static uint32_t at = 0;
  if (millis() - at < 200) return;
  at = millis();
  const int row = rowOfNow();
  if (shared.saving != ECO) { rowNow = -1; return; }
  if (row < 0) return;
  const SaveRow& r = rowOf(row);
  if (row == rowNow && r.on == rowAsked.on && r.level == rowAsked.level && r.bulbs == rowAsked.bulbs) return;
  rowNow = row;
  leaveRow(rowAsked = r);
}
