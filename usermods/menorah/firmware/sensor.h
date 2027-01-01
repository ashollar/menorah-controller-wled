#pragma once
// Input: the sunset sensor. It only says when it gets dark and when it gets light. apply.h moves the night, saving.h turns lights on and off.

/*
 * LTR390, a chip that measures UV and normal light, on the two wires in chips.h. Sunset goes by the UV: street lights and the menorah itself give almost none,
 * so they can't look like day. The normal light is only shown on the Advanced page, to compare. NOT TRIED with a real one yet.
 * shared.sunLevel is the threshold: below this much UV it is night. 0 = not set, and then nothing happens at sunset. It is set on the Advanced page.
 * Both numbers are the chip's own counts. In UV, 2300 of them are one point of the UV index.
 * It counts as dark or light only after it stayed that way for 10 minutes, so a shadow or a cloud does nothing. A guess, to check outside.
 */
constexpr uint32_t SURE_AFTER = 10 * 60000UL;
constexpr uint8_t LTR390 = 0x53;
static bool sunKnown = false; // it is sure whether it is day or night
static int32_t uvNow = -1, lightNow = -1; // -1 = not measured. lightNow is in lux

static bool measure(bool uv) { // it does one of the two at a time. UV: as sensitive as it goes, 0.4 seconds long. Light: made for daylight, 0.1 seconds
  return chipSet(LTR390, 4, uv ? 0x04 : 0x22) && chipSet(LTR390, 5, uv ? 4 : 1) && chipSet(LTR390, 0, uv ? 0x0A : 0x02);
}

static bool findUv() {
  uint8_t id = 0;
  uvNow = lightNow = -1;
  return uvLive = chipsOpen && chipGet(LTR390, 6, &id, 1) && id >> 4 == 0xB && measure(true);
}

static void readUv() {
  static uint32_t at = 0;
  static bool uv = true; // what it is measuring
  static uint8_t fails = 0;
  static bool faked = false;
  const Fake fake = fakeNow(); // the sensor test: a made-up UV
  if (fake.on && fake.uv >= 0) { faked = true; uvNow = fake.uv; lightNow = -1; uvLive = true; return; }
  if (faked) { faked = false; uvLive = false; uvNow = lightNow = -1; at = millis() - LOOK_AGAIN; } // look for the real one again
  if (!chipsOpen) return;
  const uint32_t t = millis() - at;
  if (!uvLive) { if (t >= LOOK_AGAIN) { at = millis(); uv = true; fails = 0; findUv(); } return; }
  if (t < (uv ? 1200 : 500)) return; // long enough for a whole new one after the change
  at = millis();
  uint8_t status = 0, b[3];
  if (chipGet(LTR390, 7, &status, 1) && status & 8 && chipGet(LTR390, uv ? 0x10 : 0x0D, b, 3)) {
    const int32_t count = (b[2] & 15) << 16 | b[1] << 8 | b[0];
    if (uv) uvNow = count; else lightNow = count / 5; // 0.6 * count / 3
    uv = !uv;
    if (measure(uv)) { fails = 0; return; }
  }
  if (++fails >= MOST_FAILS) { uvLive = false; uvNow = lightNow = -1; }
}

static void runSensor() {
  static uint32_t readAt = 0, since = 0;
  static float level = -1;      // smoothed. -1 = nothing read yet
  static bool darkNow = false;
  readUv();
  if (!uvLive || !shared.sunLevel || uvNow < 0) { level = -1; sunKnown = false; return; }
  if (millis() - readAt < 1000) return;
  readAt = millis();
  const float now = uvNow;
  if (level < 0) { level = now; since = millis(); darkNow = level < shared.sunLevel; }
  level += (now - level) * 0.1f;
  const bool dark = level < shared.sunLevel * (darkNow ? 1.2f : 1.0f); // a little more light to become day than to stay day
  if (dark != darkNow) { darkNow = dark; since = millis(); }
  static uint32_t toldAt = 0;
  if (detailed() && millis() - toldAt >= 60000) { toldAt = millis(); leaveLog("sensor", "UV %ld, smoothed %ld, %ld lux. Night is below %ld (%ld to become day). %s for %lu s", (long)uvNow, lroundf(level), (long)lightNow, (long)shared.sunLevel, lroundf(shared.sunLevel * 1.2f), darkNow ? "dark" : "light", (unsigned long)((millis() - since) / 1000)); }
  if (millis() - since < SURE_AFTER) return;
  if (darkNow != shared.dark) leaveLog("sensor", "%s: UV %ld, smoothed %ld, for 10 minutes. Night is below %ld, day above %ld%s", darkNow ? "DARK" : "LIGHT", (long)uvNow, lroundf(level), (long)shared.sunLevel, lroundf(shared.sunLevel * 1.2f), sunKnown ? "" : ", just plugged in: no sunset");
  if (!sunKnown) { if (darkNow == shared.dark) sunKnown = true; else leave(darkNow ? STARTS_DARK : SUNRISE); } // just plugged in: that is no sunset. Known once apply.h has it, so nobody takes it for day in between
  else if (darkNow != shared.dark) leave(darkNow ? SUNSET : SUNRISE);
}
