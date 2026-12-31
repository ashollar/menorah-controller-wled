#pragma once
// Saving power. Eco: the lights go on at sunset and off after 5 hours. Needs the sunset sensor.

constexpr uint32_t ECO_TIME = 5 * 3600000UL;

static void runSaving() {
  static bool was = false, evening = false; // evening = less than 5 hours since it got dark
  static uint32_t darkAt = 0;
  if (shared.dark && !was) { evening = true; darkAt = millis(); if (shared.saving == ECO) leave(TURN_ON); }
  if (!shared.dark) evening = false;
  if (evening && millis() - darkAt >= ECO_TIME) { evening = false; if (shared.saving == ECO) leave(TURN_OFF); }
  was = shared.dark;
}
