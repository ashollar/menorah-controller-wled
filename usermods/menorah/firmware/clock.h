#pragma once
// What time it is. The phone sets it each time the homepage opens. The clock chip keeps it while the plug is out.

/*
 * Times are seconds since 1970, the same everywhere in the world, so no time zones. 0 = not known yet.
 * NOT DONE: the clock chip. It isn't chosen or connected, so readChip() and writeChip() do nothing. Pins: shared.pins[PIN_CLOCK] and the next one.
 * Until then the time is gone after a power loss, and comes back when a phone opens the homepage.
 */
enum ClockChip : uint8_t { NO_CHIP, CHIP_LOST_TIME, CHIP_OK }; // lost its time = the battery is empty
static ClockChip clockChip = NO_CHIP;
static uint32_t readChip() { return 0; }
static void writeChip(uint32_t) {}

static uint32_t clockTime = 0, clockAt = 0; // it was this time at this many ms

static uint32_t clockNow() { return clockTime ? clockTime + (millis() - clockAt) / 1000 : 0; }

static void setClock(uint32_t time) {
  clockTime = time;
  clockAt = millis();
  if (time) writeChip(time);
}

static void startClock() { clockTime = readChip(); clockAt = millis(); }

static void runClock() {
  const uint32_t phone = phoneTime.exchange(0);
  if (phone > 1700000000) { // later than 2023, so it is a real time
    if (!clockTime && shared.nightMode == EVERY_24H) shared.saveAt = millis() + 5000; // from now on the next night can be saved with its time
    setClock(phone);
  }
  // millis() starts over after 49 days, so don't count from too long ago
  const uint32_t hours = (millis() - clockAt) / 3600000;
  if (!clockTime || !hours) return;
  clockTime += hours * 3600;
  clockAt += hours * 3600000;
}
