#pragma once
// The power meter: volts and amps of whatever runs through its board. It only measures. current_calibration.h and current_monitor.h use what it says.

/*
 * INA226. It measures the tiny voltage over a resistor on its board, so it has to know that resistor: shared.shunt, in tenths of a milliohm.
 * On the 20 A board it should say R002 = 2 milliohm = 20. NOT TRIED with a real one yet.
 * It is read by a small task of its own, on the other core, every readEvery ms. So neither the lights nor the loop ever wait for it.
 * The chip averages 4 readings of 1.1 ms by itself, and measures the volts in between: a new number every 9 ms.
 * Nobody waits for a reading. Whoever wants the current over some time takes meterTotal() before and after, and milliAmpsBetween() says the average.
 * A dip in its 3.3 V can start the chip over: it still measures, but with its own defaults, and it forgot the limit of overcurrent.h. So its setup is read every SETUP_EVERY ms,
 * and when that isn't ours it is written again and counts as found again (meter.found), which tells overcurrent.h to write the limit again too.
 */
constexpr uint8_t MOST_FAILS = 5;
constexpr uint32_t SETUP_EVERY = 3000;          // ms
constexpr uint16_t METER_SETUP = 0x4327;        // the average of 4, 1.1 ms each, current and volts, all the time
static Tune readEvery = {5, 200, 10}; // ms
struct PowerMeter {
  volatile uint8_t at = 0;                      // its address, 0 = none. Only for talking to it: whether it works is meterLive in chips.h
  volatile uint8_t found = 0;                   // counts how often it was found: it forgot its limit then
  volatile int32_t milliVolts = -1, milliAmps = 0, most = 0; // for people: the average of the last second, and the most since it was plugged in
  volatile int32_t peak = 0;                    // the most since takePeak(), for current_calibration.h: a spike of a short right before a fuse trips
};
static PowerMeter meter;

struct MeterTotal { int64_t sum = 0, volts = 0; uint32_t n = 0; }; // all readings so far, in the chip's own steps
static MeterTotal meterAll;                      // only inside meterLock
static portMUX_TYPE meterLock = portMUX_INITIALIZER_UNLOCKED;

static MeterTotal meterTotal() {
  portENTER_CRITICAL(&meterLock);
  const MeterTotal t = meterAll;
  portEXIT_CRITICAL(&meterLock);
  return t;
}
static float milliAmpsBetween(const MeterTotal& a, const MeterTotal& b) { // -1 = there was no reading in between
  if (a.n == b.n) return -1;
  return fabsf((float)((double)(b.sum - a.sum) / (uint32_t)(b.n - a.n))) * 25 / max(1, (int)shared.shunt); // steps of 2.5 uV. No minus: the wires may go in either way around
}

static float milliVoltsBetween(const MeterTotal& a, const MeterTotal& b) { return a.n == b.n ? -1 : (float)((double)(b.volts - a.volts) / (uint32_t)(b.n - a.n)) * 1.25f; }

// ---- the black box: the last BOX_READINGS readings, always, about 5 seconds. When something goes wrong with the power, keepBlackBox() keeps them, with BOX_AFTER more after it,
// and logbook.h writes them down. One at a time: while one is kept and not written yet, a new one is left out. 2 KB each, the recording and the copy
constexpr int BOX_READINGS = 512, BOX_AFTER = 50;
struct BoxReading { uint16_t volts; int16_t shunt; };   // the chip's own steps, as in MeterTotal
struct BlackBox { BoxReading r[BOX_READINGS]; uint16_t next = 0; uint32_t n = 0; }; // next = where the next one goes, n = all so far
static BlackBox recording;                               // only inside meterLock
static BlackBox keptBox;                                 // the copy, for the log. Only read while keptReady
static const char* keptWhy = "";
static uint32_t keptEvent = 0, keepAt = 0, keptAskedAt = 0; // keptEvent = recording.n when it happened. keepAt = copy once n is there, 0 = nothing asked
static std::atomic<bool> keptReady{false};
static void record(uint16_t volts, int16_t shunt) { // inside meterLock
  recording.r[recording.next] = {volts, shunt};
  recording.next = (recording.next + 1) % BOX_READINGS;
  recording.n++;
}
static void keepBlackBox(const char* why) { // from the loop
  if (keepAt || keptReady || !meterLive) return;
  portENTER_CRITICAL(&meterLock);
  keptEvent = recording.n;
  portEXIT_CRITICAL(&meterLock);
  keptWhy = why;
  keptAskedAt = max(1UL, (unsigned long)millis());
  keepAt = keptEvent + BOX_AFTER;
}
static void runBlackBox() { // from the loop
  if (!keepAt) return;
  const bool late = millis() - keptAskedAt > 2000; // the meter went quiet: what there is
  portENTER_CRITICAL(&meterLock);
  const bool there = recording.n >= keepAt || late;
  if (there) keptBox = recording;
  portEXIT_CRITICAL(&meterLock);
  if (!there) return;
  keepAt = 0;
  keptReady = true;
}
static void blackBoxWritten() { keptReady = false; } // logbook.h has it

static bool meterGet(uint8_t reg, uint16_t& value) { // big end first
  uint8_t b[2];
  if (!chipGet(meter.at, reg, b, 2)) return false;
  value = b[0] << 8 | b[1];
  return true;
}

static bool findMeter() {
  const ChipTurn turn;
  meter.at = 0;
  meter.milliVolts = -1;
  meterLive = false;
  if (!chipsOpen) return false;
  for (uint8_t address = 0x40; address < 0x50; address++) {
    uint16_t maker;
    meter.at = address;
    if (chipSend(address, nullptr, 0) && meterGet(0xFE, maker) && maker == 0x5449) { // "TI"
      const uint8_t setup[] = {0, METER_SETUP >> 8, METER_SETUP & 0xFF};
      if (chipSend(address, setup, 3)) { meter.found = meter.found + 1; return meterLive = true; }
    }
  }
  meter.at = 0;
  return false;
}

static void readMeter() { // once. Returns how it went only through "meter"
  static uint32_t lookedAt = 0, secondAt = 0;
  static uint8_t fails = 0;
  static MeterTotal before;
  static bool faked = false;
  const Fake fake = fakeNow(); // the sensor test: made-up volts or amps. Without a meter the other one is 12 V or 0 A
  if (fake.on && (fake.milliVolts >= 0 || fake.milliAmps >= 0)) {
    uint16_t shunt = 0, volts = 12000 * 4 / 5;
    if (meter.at) { meterGet(1, shunt); meterGet(2, volts); }
    if (fake.milliVolts >= 0) volts = fake.milliVolts * 4 / 5;
    if (fake.milliAmps >= 0) shunt = (uint16_t)min(32767L, (long)fake.milliAmps * max(1, (int)shared.shunt) / 25);
    meterLive = true;
    portENTER_CRITICAL(&meterLock);
    meterAll.sum += (int16_t)shunt;
    meterAll.volts += volts;
    meterAll.n++;
    record(volts, (int16_t)shunt);
    const MeterTotal now = meterAll;
    portEXIT_CRITICAL(&meterLock);
    meter.peak = max((int32_t)meter.peak, (int32_t)((int16_t)shunt * 25 / max(1, (int)shared.shunt)));
    if (millis() - secondAt >= 1000 || meter.milliVolts < 0) { secondAt = millis(); meter.milliVolts = volts * 5 / 4; const float a = milliAmpsBetween(before, now); if (a >= 0) meter.milliAmps = (int32_t)a; before = now; }
    fails = 0;
    faked = true;
    return;
  }
  if (faked) { faked = false; meter.milliVolts = -1; meter.milliAmps = 0; if (!meter.at) meterLive = false; } // the real one again, from its next reading
  if (!chipsOpen) return;
  if (!meter.at) { if (millis() - lookedAt >= LOOK_AGAIN) { lookedAt = millis(); fails = 0; findMeter(); } return; }
  uint16_t shunt = 0, volts = 0;
  const bool ok = meterGet(1, shunt) && meterGet(2, volts);
  const bool second = millis() - secondAt >= 1000 || meter.milliVolts < 0;
  if (!ok) { if (++fails >= MOST_FAILS) { fails = 0; lookedAt = millis(); meter.at = 0; meter.milliVolts = -1; meterLive = false; } return; }
  fails = 0;
  meterLive = true;
  portENTER_CRITICAL(&meterLock);
  meterAll.sum += (int16_t)shunt;
  meterAll.volts += volts;
  meterAll.n++;
  record(volts, (int16_t)shunt);
  const MeterTotal now = meterAll;
  portEXIT_CRITICAL(&meterLock);
  const int32_t nowMa = abs((int16_t)shunt) * 25 / max(1, (int)shared.shunt);
  meter.most = max((int32_t)meter.most, nowMa);
  meter.peak = max((int32_t)meter.peak, nowMa);
  if (!second) return;
  secondAt = millis();
  meter.milliVolts = volts * 5 / 4; // steps of 1.25 mV
  const float average = milliAmpsBetween(before, now);
  if (average >= 0) meter.milliAmps = (int32_t)average;
  before = now;
}

static int32_t takePeak() { const int32_t p = meter.peak; meter.peak = 0; return p; } // mA, and it starts over

static bool meterWasReset() { // from the loop: did it start over by itself? Then it gets its setup again. Reading this doesn't touch the alert, reading register 6 would let go of it
  static uint32_t at = 0;
  if (!meter.at || !meterLive || millis() - at < SETUP_EVERY) return false;
  at = millis();
  uint16_t setup = 0;
  if (!meterGet(0, setup) || setup == METER_SETUP) return false;
  const uint8_t bytes[] = {0, METER_SETUP >> 8, METER_SETUP & 0xFF};
  if (!chipSend(meter.at, bytes, 3)) return false;
  meter.found = meter.found + 1;
  leaveNote(NOTE_POWER, "the power meter had started over by itself: its setup and the 16 A limit are written again");
  return true;
}

static void meterStillLive() { // it answers, but is there anything new? The next good reading makes it live again
  static uint32_t heard = 0, heardAt = 0;
  const uint32_t n = meterTotal().n;
  if (n != heard || !meterLive || shared.updating) { heard = n; heardAt = millis(); }
  else if (millis() - heardAt > 1000) meterLive = false;
}

#ifdef ESP_PLATFORM
static void meterTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    if (!shared.updating) readMeter();
    const TickType_t every = max((TickType_t)1, (TickType_t)pdMS_TO_TICKS((int)readEvery));
    if (meter.at) { vTaskDelayUntil(&last, every); } // the braces are needed, it is a macro
    else { vTaskDelay(pdMS_TO_TICKS(500)); last = xTaskGetTickCount(); }
  }
}
static void runMeter() { // from the loop: starts the task, once there are chips
  meterStillLive();
  meterWasReset();
  static bool runs = false;
  if (!runs && chipsOpen) runs = xTaskCreatePinnedToCore(meterTask, "meter", 4096, nullptr, 2, nullptr, 0) == pdPASS;
}
#else // the tests have no tasks
static void runMeter() {
  meterStillLive();
  meterWasReset();
  static uint32_t at = 0;
  if (millis() - at < (uint32_t)(int)readEvery) return;
  at = millis();
  readMeter();
}
#endif
