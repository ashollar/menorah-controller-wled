#pragma once
// Input: the 24-hour timer. Every 24 hours, counting from when it was turned on, it asks for the next night. The first time it also waits for the delay.

static uint32_t timerLength() { return (24 + shared.delay) * 3600000UL; } // ms
static uint32_t timerLeft() { const uint32_t gone = millis() - shared.timerSince; return gone < timerLength() ? timerLength() - gone : 0; }

static void runTimer() {
  if (shared.nightMode != EVERY_24H) return;
  // After a power loss it goes on where it was, and catches up on nights that went by, as soon as a time is known: the clock chip's, also its made-up one, or the phone's.
  // Without either it counts from the start again
  const uint32_t now = steadyNow();
  if (shared.nextNightAt && shared.nextNightAt < REAL_FROM && clockChip != CHIP_NO_DATE) shared.nextNightAt = 0; // saved in made-up time, but the chip lost its count or is gone
  if (shared.nextNightAt && now && (shared.nextNightAt < REAL_FROM) != (now < REAL_FROM)) shared.nextNightAt = 0; // saved in made-up time and now it is real, or the other way: what went by in between is not known
  if (shared.nextNightAt && now) {
    const int32_t left = shared.nextNightAt - now; // seconds
    if (left <= 0) { shared.nextNightAt += 86400; leave(NIGHT_PASSED); return; } // one night at a time
    shared.timerSince = millis() - (timerLength() - min((uint32_t)left * 1000, timerLength()));
    shared.nextNightAt = 0;
  }
  if (!timerLeft()) { shared.nextNightAt = 0; leave(NIGHT_PASSED); }
}
