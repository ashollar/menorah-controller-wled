#pragma once
// Saving power. Eco: the lights go on at sunset and off after 5 hours. Dimmer: 20% less at night. Needs the sunset sensor.

constexpr uint32_t ECO_TIME = 5 * 3600000UL;

static void runSaving() {
  static bool was = false, evening = false; // evening = less than 5 hours since it got dark
  static uint32_t darkAt = 0;
  if (shared.dark && !was) { evening = true; darkAt = millis(); if (shared.saving == ECO) leave(TURN_ON); }
  if (!shared.dark) evening = false;
  if (evening && millis() - darkAt >= ECO_TIME) { evening = false; if (shared.saving == ECO) leave(TURN_OFF); }
  was = shared.dark;
}

// The brightness of the branches right now, 0-5. What the owner set stays as it is. Never all the way off: the branches are lit every night
static uint8_t levelNow() { return shared.saving == DIMMER_AT_NIGHT && shared.dark && shared.level > 1 ? shared.level - 1 : shared.level; }
