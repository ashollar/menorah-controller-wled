#pragma once
// Input: the 24-hour timer. Every 24 hours, counting from when it was turned on, it asks for the next night. The first time it also waits for the delay.

static uint32_t timerLength() { return (24 + shared.delay) * 3600000UL; } // ms
static uint32_t timerLeft() { const uint32_t gone = millis() - shared.timerSince; return gone < timerLength() ? timerLength() - gone : 0; }

static void runTimer() {
  if (shared.nightMode != EVERY_24H) return;
  // After a power loss it goes on where it was, and catches up on nights that went by, as soon as a time is known: the clock chip's, also its made-up one, or the phone's.
  // Without either it counts from the start again
  const uint32_t now = steadyNow();
  if (shared.nextNightAt && shared.nextNightAt < REAL_FROM && clockChip != CHIP_NO_DATE) { leaveLog("timer", "the next night was saved in the clock chip's made-up time, but the chip lost its count or is gone: 24 hours from now"); shared.nextNightAt = 0; } // saved in made-up time, but the chip lost its count or is gone
  if (shared.nextNightAt && now && (shared.nextNightAt < REAL_FROM) != (now < REAL_FROM)) { leaveLog("timer", "the next night was saved in %s time, and the clock has %s time now: what went by in between isn't known, 24 hours from now", shared.nextNightAt < REAL_FROM ? "made-up" : "real", now < REAL_FROM ? "made-up" : "real"); shared.nextNightAt = 0; } // saved in made-up time and now it is real, or the other way: what went by in between is not known
  if (shared.nextNightAt && now) {
    const int32_t left = shared.nextNightAt - now; // seconds
    if (left <= 0) { leaveLog("timer", "a night went by while the power was out: the next night now (%ld seconds late)", (long)-left); shared.nextNightAt += 86400; leave(NIGHT_PASSED); return; } // one night at a time
    leaveLog("timer", "goes on where it was: the next night in %ld:%02ld:%02ld, counted in %s time", (long)(left / 3600), (long)(left / 60 % 60), (long)(left % 60), now < REAL_FROM ? "the clock chip's made-up" : "real");
    shared.timerSince = millis() - (timerLength() - min((uint32_t)left * 1000, timerLength()));
    shared.nextNightAt = 0;
  }
  if (!timerLeft()) { shared.nextNightAt = 0; leave(NIGHT_PASSED); }
}
