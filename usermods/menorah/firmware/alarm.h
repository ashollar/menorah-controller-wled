#pragma once
// The vandal alarm: a branch is taken off while the menorah is lit, so the others flash black and yellow stripes.

/*
 * On or off in Settings, off on a new menorah. Only for a branch that branch_watch.h tested and found gone (shared.branches.taken): not one that was missing from the start, and not a damaged one.
 * The stripes trade places every second (Aharon, Dec 31). That is far under 3 flashes a second, the limit for people who can't take flashing.
 * It stops after 2 minutes, when the branch is back, or when someone turns the lights off. Another branch that goes starts the 2 minutes again.
 * It draws before the current is predicted, so branch_watch.h goes on as always.
 */
constexpr uint32_t ALARM_LASTS = 120000; // ms
constexpr float STRIPE = 0.08f;          // of the height
static const char* alarmNote = nullptr;  // for the log

static void runAlarm() {
  static uint16_t known = 0;
  const uint16_t taken = shared.branches.taken;
  const bool more = taken & ~known;
  known = taken;
  if (more && shared.alarmOn && bri && !toolOn() && !calibrating()) { shared.alarm.start(ALARM_LASTS); alarmNote = "ALARM, a branch was taken off"; strip.trigger(); return; }
  if (!shared.alarm.on) return;
  const char* why = !shared.alarm.running() ? "alarm over, 2 minutes went by" : !taken ? "alarm over, the branch is back" : !bri ? "alarm over, the lights were turned off" : !shared.alarmOn ? "alarm over, it was turned off" : nullptr;
  if (why) { shared.alarm.on = false; alarmNote = why; }
}

static bool drawAlarm() {
  if (!shared.alarm.running() || strip.getLengthTotal() != pixels.size()) return false;
  const int swap = (shared.alarm.end - millis()) / 1000 & 1;
  for (unsigned i = 0; i < pixels.size(); i++) strip.setPixelColor(i, ((int)(pixels[i].y / STRIPE) + swap) & 1 ? RGBW32(255, 180, 0, 0) : BLACK);
  return true;
}
