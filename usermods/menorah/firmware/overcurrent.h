#pragma once
// Part of deciding: the hardware cut the strips' power, because they took too much. What now?

/*
 * The power meter does the cutting by itself: over tripAt its ALERT pin goes low and stays that way (latched), and the hardware turns the MOSFET off. That needs no firmware, so it is quick.
 * Here is what comes after it:
 * 1. The current is gone although the lights are on. First the MOSFET's own pin goes low, then the meter is asked whether it was its alert. Asking also clears it, that is how the chip works,
 *    so the other way around the power would be back at once.
 * 2. It was: an overcurrent trip. Wait tripWait ms, then the power goes on again, once.
 * 3. It trips again within tripLooks ms: a hard short. The power stays off until the menorah is restarted, by the button on the page or with the plug.
 * 4. It doesn't: the lights go on. A branch that is gone in the first seconds after that has a tripped fuse of its own: damaged, not removed. branch_watch.h finds that one.
 * More than it should right after the MOSFET goes on (power_checks.h) counts as a trip too.
 * From the trip until the end of step 3 nobody judges the current or the voltage (shared.powerSettles).
 * It tells nobody: branch_watch.h sees powerSettles and says that something is wrong, and current_calibration.h starts over after it, or ends when it is a hard short.
 * The limit lives in the chip. It is read back every ARM_CHECK ms and written again if it is gone, see armMeter(). power_meter.h does the same for the chip's setup.
 * NOT TRIED with real hardware. The chip compares its average of 4 readings, so it takes 9 to 18 ms to trip.
 */
static Tune tripAt = {1000, 40000, 16000};   // mA
static Tune tripWait = {100, 60000, 2000};   // ms
static Tune tripLooks = {200, 10000, 1000};  // ms
constexpr uint32_t FRESH_BREAK = 15000;      // ms after a trip in which a branch that is gone counts as damaged
constexpr uint32_t ARM_CHECK = 5000;         // ms: how often the limit in the chip is read back

enum TripState : uint8_t { POWER_OK, TRIPPED, RETRIED, SHORTED };
struct Trip {
  TripState state = POWER_OK;
  uint32_t at = 0;            // since when it is in this state
  uint32_t ignoreUntil = 0;   // the current was gone, but it wasn't the alert
};
static Trip trip;

static void armMeter() { // tells the chip its limit, and again when that changes or the chip lost it
  static uint8_t found = 0;
  static int16_t armed = 0;
  static uint32_t checkedAt = 0, readAt = 0;
  if (!meterLive) return;
  if (millis() - checkedAt < 1000) return;
  checkedAt = millis();
  const MeterTotal all = meterTotal();
  int32_t limit = min((int32_t)32767, (int32_t)((int64_t)tripAt * max(1, (int)shared.shunt) / 25));
  if (all.sum < 0) limit = -limit; // the wires go in the other way around
  if (armed && millis() - readAt >= ARM_CHECK) { // still there? Reading the limit doesn't touch the alert. A chip that started over has 0 there, and then nothing would cut a short
    readAt = millis();
    uint16_t has = 0;
    if (meterGet(7, has) && (int16_t)has != armed) { armed = 0; leaveNote(NOTE_POWER, "the power meter had lost its 16 A limit: written again"); }
  }
  if (meter.found == found && limit == armed) return;
  const uint8_t level[] = {7, (uint8_t)(limit >> 8), (uint8_t)limit}, mask[] = {6, (uint8_t)(limit < 0 ? 0x40 : 0x80), 0x01}; // over the limit (or under a negative one), and stay
  if (chipSend(meter.at, level, 3) && chipSend(meter.at, mask, 3)) { found = meter.found; armed = limit; }
}

static float litBefore = -1; // mA, the last reading before the current went away, for the log
static int currentIsGone() { // 1 = the strips are on, but nothing goes through. 0 = all well, -1 = not known yet
  static MeterTotal before;
  static uint32_t at = 0;
  static int gone = -1;
  const bool on = strip.getBrightness() && stripsOn() && !shared.powerCut;
  const MeterTotal now = meterTotal();
  if (!on) { before = now; gone = -1; return -1; }
  if (millis() - at < 10 || now.n - before.n < 3) return gone;
  at = millis();
  const float mA = milliAmpsBetween(before, now);
  before = now;
  static float level = 0; // what it was when it went away. It has to rise from there to count as back: the more branches are known to be gone, the less idleNow() is
  if (gone == 1 && mA < level * 1.3f + 15) return 1;
  gone = mA < (currentsFit() ? idleNow() * 0.6f : boxTakes + 50.0f);
  if (gone) level = mA; else litBefore = mA;
  return gone;
}

static bool tripped() { // cuts the power, then asks the chip. Not an alert: gives it back
  cutPower();
  uint16_t flags = 0;
  bool read = false;
  for (int i = 0; i < 3 && !read; i++) read = meterGet(6, flags);
  if (read && flags & 0x10) {
    leaveFault("overcurrent", "E103 OVERCURRENT: the current was gone while lit, and it was the meter's alert (flags %04x). So the hardware cut it, over %d mA. Before that %ld mA, the picture should take %ld. Power back in %d ms, once",
             flags, (int)tripAt, lroundf(litBefore), lroundf(lastReading.predicted), (int)tripWait);
    return true;
  }
  if (read) leaveFault("overcurrent", "the current was gone while lit, but it wasn't the meter's alert (flags %04x): power given back, and not cut for this again for 60 seconds. Everything unplugged?", flags);
  else leaveFault("overcurrent", "the current was gone while lit, and THE POWER METER DIDN'T ANSWER whether it was its alert: power given back, not cut for this again for 60 seconds");
  restorePower();
  trip.ignoreUntil = max(1UL, (unsigned long)millis() + 60000); // all branches are unplugged, maybe. Don't cut the power over and over for that
  return false;
}

static bool tooMuch() { // at the start already, see power_checks.h. Too little for the alert, so it is cut here
  if (!nextTooMuch()) return false;
  cutPower();
  return true;
}

static void goTo(TripState state) { trip.state = state; trip.at = millis(); }

static void runOvercurrent() {
  if (!meterLive && trip.state == POWER_OK) return;
  armMeter();
  const uint32_t t = millis() - trip.at;
  if (trip.ignoreUntil && (int32_t)(millis() - trip.ignoreUntil) >= 0) trip.ignoreUntil = 0;
  switch (trip.state) {
    case POWER_OK: {
      const int gone = currentIsGone();
      if (gone == 0) { trip.ignoreUntil = 0; leaveFlag(NO_CURRENT, false); }
      if (!tooMuch()) {
        if (gone != 1 || trip.ignoreUntil) return;
        if (!tripped()) { leaveFlag(NO_CURRENT, true); return; } // nothing goes through, and it wasn't the alert
      }
      shared.powerSettles = true;
      keepBlackBox("the power was cut");
      goTo(TRIPPED);
      return;
    }
    case TRIPPED:
      if (t < (uint32_t)tripWait) return;
      restorePower();
      leaveStep("overcurrent", "power back after %lu ms. If it trips again within %d ms, it is a hard short", (unsigned long)t, (int)tripLooks);
      goTo(RETRIED);
      return;
    case RETRIED:
      if (tooMuch() || (!trip.ignoreUntil && currentIsGone() == 1 && tripped())) { leaveFault("overcurrent", "E102 HARD SHORT: it tripped again %lu ms after the power came back. The strips stay without power until a restart", (unsigned long)t); keepBlackBox("E102 hard short"); goTo(SHORTED); leaveFlag(HARD_SHORT, true); return; }
      if (t < (uint32_t)tripLooks) return;
      leaveStep("overcurrent", "the power stays on: it was one trip. A branch that is gone in the next %lu seconds has a tripped fuse of its own", (unsigned long)(FRESH_BREAK / 1000));
      shared.powerSettles = false;
      shared.freshTrip.start(FRESH_BREAK);
      goTo(POWER_OK);
      return;
    case SHORTED: return;
  }
}
