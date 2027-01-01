#pragma once
// The last step before the lights: dim the branches, then draw the bulbs on top at full

static bool counted = false; // Count the nights finished its first round: all of tonight's bulbs are on

// What the lights show for the box for a moment, on top of everything. true = nothing else has to be drawn
static bool drawForBox() {
  const unsigned n = strip.getLengthTotal();
  const bool lit = millis() % 1000 < 500;
  if (shared.flash.running()) { // counts back from the end, so it is always 5 whole flashes
    const uint32_t c = (shared.flash.end - millis()) % 1000 >= 500 ? RGBW32(255, 255, 255, 0) : BLACK;
    for (unsigned i = 0; i < n; i++) strip.setPixelColor(i, c);
    return true;
  }
  if (!shared.askDelay.running()) return false;
  // the delay: the shamash and as many bulbs as the number, flashing once a second. A test strip shows it on its first LEDs
  for (unsigned i = 0; i < n; i++) {
    const int k = bench() ? (i < 9 ? (int)i : -1) : pixels[i].bulb ? NIGHT_OF_ARM[pixels[i].arm] : -1;
    if (k >= 0) strip.setPixelColor(i, lit && k <= shared.delay ? RGBW32(255, 255, 255, 0) : BLACK);
  }
  return true;
}

static void drawBulbs() {
  const unsigned n = strip.getLengthTotal();
  const bool test = bench();
  const uint8_t level = shared.level;
  if (level < 5) {
    // WLED corrects colors for the eye after this, so undo that here: 20% is then really 20% of the light
    const float k = level == 0 ? 0 : gammaCorrectCol ? powf(level / 5.0f, 1 / gammaCorrectVal) : level / 5.0f;
    const uint32_t f = (uint32_t)(k * 256);
    for (unsigned i = 0; i < n; i++) {
      const uint32_t c = strip.getPixelColorNoMap(i);
      if (c) strip.setPixelColor(i, RGBW32((R(c) * f) >> 8, (G(c) * f) >> 8, (B(c) * f) >> 8, (W(c) * f) >> 8));
    }
  }
  if (drawForBox()) return;
  if (test) {
    if (shared.showNight.running()) for (unsigned i = 0; i < 9 && i < n; i++) strip.setPixelColor(i, i < shared.night ? RGBW32(255, 255, 255, 0) : BLACK);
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
    strip.setPixelColor(i, (shared.bulbs && shared.night > 0 && k <= shared.night && !waits) ? RGBW32(255, 255, 255, 0) : BLACK);
  }
}
