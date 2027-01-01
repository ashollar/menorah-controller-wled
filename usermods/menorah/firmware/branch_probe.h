#pragma once
// A quick test of one branch or one bulb, when branch_watch.h asks for it: is it still there? It goes dark for two frames, and the current should drop by what it took.

/*
 * If it is dark already, or nearly, it flashes instead, just bright enough to measure. Its bulb is left alone.
 * This part only changes the picture, right before current_monitor.h looks at it, and says by how much. branch_watch.h compares that with the readings.
 * A branch that is gone shows nothing of it. One that is still there blinks for 50 ms.
 */
static Tune probeFrames = {1, 10, 2}; // frames
constexpr float PROBE_LEAST = 150;    // mA: a test should change at least this much, or it can't be told from the noise

static void drawProbe() {
  static int8_t section = -1;
  static int left = 0;
  static uint32_t color = BLACK;
  static bool bulb = false;
  leaveProbeChange(0);
  const int8_t asked = nextProbe();
  if (!canPredict()) { section = -1; return; }
  if (asked >= 0 && lineFor(asked % BULB_OF) >= 0) {
    section = asked % BULB_OF;
    bulb = asked >= BULB_OF;
    left = probeFrames;
    color = BLACK;
    const float now = takesNow(section) - (bulbOf(shared.model, lineFor(section), shared.adjust) ? currents.bulb[section] : 0);
    if (!bulb && now < PROBE_LEAST) { // too little to see it go: more light instead
      const float* c = currents.branch[section];
      const float level = min(1.0f, (max(0.0f, now) + PROBE_LEAST) / max(1.0f, c[0] + c[1] + c[2]));
      const int v = lroundf(255 * (gammaCorrectCol ? powf(level, 1 / gammaCorrectVal) : level)); // WLED corrects it for the eye after this
      color = RGBW32(v, v, v, 0);
    }
  }
  if (section < 0) return;
  if (!left--) { section = -1; return; }
  const int line = lineFor(section);
  const float before = takesNow(section);
  const unsigned first = lineFirst[line] + bulbOf(shared.model, line, shared.adjust), end = first + countOf(shared.model, line, shared.adjust);
  if (bulb) strip.setPixelColor(lineFirst[line], BLACK);
  else for (unsigned i = first; i < end; i++) strip.setPixelColor(i, color);
  leaveProbeChange(takesNow(section) - before);
}
