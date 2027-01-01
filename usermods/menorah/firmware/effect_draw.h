#pragma once
// What the effect that is on takes, on average. Collected while it plays, for how long a battery lasts (Power save on the Settings page).

/*
 * The average of what current_monitor.h says the strips should take, over exactly one cycle, frame by frame. Without the bulbs and without idle, those are added on the page.
 * It is kept as if the branches were at 100%, so it fits every brightness.
 * Every effect says in page/effects.json how long its cycle is. Random ones have none: there it is done when the average moved less than 2% in the last second, or after 30 seconds.
 * After that it goes on for as long as the effect plays, and gets better: more whole cycles, or a longer time.
 * Another color, intensity or night starts it over, and until it is done the average from before stays. Speed doesn't matter, a cycle is counted in the effect's own time.
 * The last average of each effect is saved, at most every 10 minutes, so it is there after a power loss, and by day while the lights are off.
 */
constexpr uint32_t LONGEST_CYCLE = 180000, LONGEST_RANDOM = 30000, LEAST_RANDOM = 3000; // ms
constexpr const char* DRAWS_FILE = "/menorah-draws.bin";
struct Draws { uint32_t layout; uint16_t mA[MAX_NUMBER + 1]; }; // 0 = not known
static Draws draws = {};
static bool drawReady = false;       // the one of the effect that is on is from how it looks now

static float cycleOf(uint8_t number) { // in effect seconds, 0 = random
  if (colorsMove()) return 0; // the colors blend at their own pace
  const float c = startOf(number).cycle;
  if (c == ITS_STRIPES) return shared.themeSize / (0.5f * sqrtf(1.5f * powf(8, fxIntensity()) / 4.24f)); // see pat() in effects/patterns.h
  return c == ITS_ROUND ? roundOf(number) : c;
}

static uint32_t lookNow(uint8_t number) { // another number when the picture is another one
  const Segment& seg = strip.getMainSegment();
  uint32_t h = number * 256 + seg.intensity;
  h = h * 31 + shared.themeSize * 2 + shared.themeSmooth;
  for (int i = 0; i < shared.themeSize; i++) h = h * 16777619 ^ (i < 2 ? seg.colors[i] & 0xFFFFFF : shared.moreColors[i - 2]);
  return (h * 31 + shared.night) * 31 + currents.layout;
}

static void collectDraw() { // after monitorFrame(), with what that worked out
  static uint32_t look = 0, frame = 0, at = 0, begun = 0, step = 0;
  static double sum = 0, time = 0, went = 0, best = 0; // best = ms in the average that is kept
  static uint32_t cycles = 0;
  static float second[8];             // the average in the last second, 8 times
  static uint32_t secondAt = 0;
  static int seconds = 0;
  static uint8_t level = 0;
  const Segment& seg = strip.getMainSegment();
  const uint8_t number = toNumber(seg.mode);
  const uint32_t now = millis(), is = lookNow(number);
  if (is != look) { look = is; drawReady = false; begun = 0; }
  if (shared.alarm.on) { begun = 0; return; } // that is not the effect
  const bool goesOn = framesSeen && framesSeen == frame + 1 && now - at < 200;
  const uint32_t ms = now - at;
  const double passed = (seg.step - step) / 16000.0;
  frame = framesSeen;
  at = now;
  step = seg.step;
  if (shared.level != level) { level = shared.level; begun = 0; } // the frame before it was still at the old one
  if (!framesSeen || !shared.level || shared.askDelay.running() || shared.flash.running() || number > MAX_NUMBER) { begun = 0; return; } // framesSeen = 0: no table, no meter, or the lights are off
  if (!begun || !goesOn || passed < 0) { begun = max(1UL, (unsigned long)now); sum = time = went = 0; cycles = seconds = 0; secondAt = now; return; }
  const Predicted& p = framesBack[(framesSeen - 2) & 3]; // the frame that was lit until now
  float mA = p.total - p.probe;
  for (int k = 0; k < SECTIONS; k++) mA -= p.bulb[k];
  mA *= 5.0f / shared.level;
  const float cycle = cycleOf(number);
  auto keep = [&](double all, double ms) { // a longer time is a better average
    if (drawReady && ms < best) return;
    draws.mA[number] = min(65535.0, max(1.0, all / ms));
    best = ms;
    drawReady = true;
  };
  if (cycle > 0 && passed > 0 && went + passed >= cycle * (cycles + 1)) { // the frame at the end only counts for the part that is still in this cycle
    const double in = ms * (cycle * (cycles + 1) - went) / passed;
    keep(sum + mA * in, time + in);
    cycles++;
  }
  sum += mA * ms;
  time += ms;
  went += passed;
  if (time <= 0) return;
  if (!drawReady && now - begun >= (cycle > 0 ? LONGEST_CYCLE : LONGEST_RANDOM)) return keep(sum, time);
  if (cycle > 0 || now - secondAt < 125) return;
  secondAt = now;
  const float average = sum / time, before = second[seconds & 7];
  second[seconds++ & 7] = average;
  if (drawReady || (seconds > 8 && now - begun >= LEAST_RANDOM && fabsf(average - before) <= 0.02f * max(average, 1.0f))) keep(sum, time);
}

static void keepDraws() { // from the loop: reads them once, and saves them when they changed
  static uint32_t savedAt = 0;
  static bool loaded = false;
  static Draws saved;
  if (!currentsFit()) return;
  if (!loaded) {
    loaded = true;
    File file = WLED_FS.exists(DRAWS_FILE) ? WLED_FS.open(DRAWS_FILE, "r") : File();
    if (file) { if (file.read((uint8_t*)&draws, sizeof(draws)) != sizeof(draws)) draws = {}; file.close(); }
    saved = draws;
  }
  if (draws.layout != currents.layout) { draws = {}; draws.layout = currents.layout; drawReady = false; } // another menorah
  if (savedAt && millis() - savedAt < 600000) return;
  bool other = saved.layout != draws.layout;
  for (int i = 0; i <= MAX_NUMBER; i++) other |= abs(saved.mA[i] - draws.mA[i]) > draws.mA[i] / 33; // 3%
  if (!other) return;
  savedAt = max(1UL, (unsigned long)millis());
  saved = draws;
  if (File file = WLED_FS.open(DRAWS_FILE, "w")) { file.write((const uint8_t*)&saved, sizeof(saved)); file.close(); }
}

static long bulbsTake() { // tonight's bulbs, mA
  float mA = 0;
  for (int k = 0; k < SECTIONS; k++) if (lineFor(k) >= 0 && shared.night && NIGHT_OF_ARM[k == 9 ? 4 : k] <= shared.night) mA += currents.bulb[k];
  return lroundf(mA);
}
