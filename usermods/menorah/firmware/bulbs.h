#pragma once
// The last step before the lights: dim the branches, then draw the bulbs on top at full

static bool counted = false; // Count the nights finished its first round: all of tonight's bulbs are on

static void drawBulbs() {
  const unsigned n = strip.getLengthTotal();
  const bool test = bench();
  if (shared.level < 5) {
    // WLED corrects colors for the eye after this, so undo that here: 20% is then really 20% of the light
    const float k = shared.level == 0 ? 0 : gammaCorrectCol ? powf(shared.level / 5.0f, 1 / gammaCorrectVal) : shared.level / 5.0f;
    const uint32_t f = (uint32_t)(k * 256);
    for (unsigned i = 0; i < n; i++) {
      const uint32_t c = strip.getPixelColorNoMap(i);
      if (c) strip.setPixelColor(i, RGBW32((R(c) * f) >> 8, (G(c) * f) >> 8, (B(c) * f) >> 8, (W(c) * f) >> 8));
    }
  }
  if (test) {
    if ((int32_t)(shared.showNightUntil - millis()) > 0) for (unsigned i = 0; i < 9 && i < n; i++) strip.setPixelColor(i, i < shared.night ? RGBW32(255, 255, 255, 0) : BLACK);
    return;
  }
  const Segment& seg = strip.getMainSegment();
  const float counting = seg.step / 16000.0f; // seconds of effect time
  if (seg.mode != 19) counted = false;
  else if (counting >= ((shared.night ? shared.night : 8) + 5) / 0.7f) counted = true;
  for (unsigned i = 0; i < n; i++) {
    if (!pixels[i].bulb) continue;
    const int k = NIGHT_OF_ARM[pixels[i].arm];
    const bool waits = seg.mode == 19 && !counted && counting < countBulbAt(k);
    strip.setPixelColor(i, (shared.night > 0 && k <= shared.night && !waits) ? RGBW32(255, 255, 255, 0) : BLACK);
  }
}
