#pragma once
// Input: the sunset sensor. It only says when it gets dark and when it gets light. apply.h moves the night, saving.h turns lights on and off.

/*
 * NOT DONE: the threshold. It comes from Aharon's logger. Until then shared.sunLevel is 0, which means no sensor, and nothing here runs.
 * That matters: a pin with nothing on it gives random numbers, and those would look like sunsets.
 * It counts as dark or light only after it stayed that way for 10 minutes, so a shadow or a cloud does nothing. Also a guess, to check with the logger.
 */
constexpr uint32_t SURE_AFTER = 10 * 60000UL;

static void runSensor() {
  static uint32_t readAt = 0, since = 0;
  static float level = -1;      // smoothed. -1 = nothing read yet
  static bool known = false, darkNow = false;
  if (!shared.sunLevel || shared.pins[PIN_SENSOR] < 0) { level = -1; known = false; return; }
  if (millis() - readAt < 1000) return;
  readAt = millis();
  const float now = analogReadMilliVolts(shared.pins[PIN_SENSOR]);
  if (level < 0) { level = now; since = millis(); darkNow = level < shared.sunLevel; }
  level += (now - level) * 0.1f;
  const bool dark = level < shared.sunLevel * (darkNow ? 1.2f : 1.0f); // a little more light to become day than to stay day
  if (dark != darkNow) { darkNow = dark; since = millis(); }
  if (millis() - since < SURE_AFTER) return;
  if (!known) { known = true; if (darkNow != shared.dark) leave(darkNow ? STARTS_DARK : SUNRISE); } // just plugged in: that is no sunset
  else if (darkNow != shared.dark) leave(darkNow ? SUNSET : SUNRISE);
}
