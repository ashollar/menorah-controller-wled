#pragma once
// The whole menorah together. In every effect: A = main color, B = background, t = time, z = intensity 0-1

// 9. Color A everywhere, not moving.
static void mode_solid(void) {
  fxTime();
  const uint32_t A = colorA();
  paint([&](const Pixel&) { return A; });
}
static const char _data_SOLID[] PROGMEM = "Solid color@;!;;1";

// 11. A slow, gentle pulse between warm yellow and white. Never goes dark. Fixed colors.
static void mode_golden(void) {
  const float t = turn(fxTime()), depth = 0.2f + 0.5f * fxIntensity();
  paint([&](const Pixel& p) {
    const float w = 0.5f - 0.5f * cosf(t - p.q * 1.1f), k = smooth(w);
    return rgb(255, 160 + 75 * k, 20 + 180 * k, 1 - depth * (1 - w));
  });
}
static const char _data_GOLDEN[] PROGMEM = "Golden glow@!,!;;;1;sx=128,ix=128";

// 109. The whole menorah is one color, always fading into the next one of the theme. 3 seconds a color. No intensity.
static void mode_colors_fading(void) {
  const double n = fxTime() / 3;
  const uint32_t c = rainbow ? wheel(n / 6) : colorMix(themeStep(n), themeStep(n + 1), smooth(frac(n)));
  paint([&](const Pixel&) { return c; });
}
static const char _data_COLORS_FADING[] PROGMEM = "Colors fading@!;!,!;;1;sx=128";

// 110. The whole menorah is one solid color, then the next one of the theme, all at once. 2 seconds a color. No intensity.
static void mode_colors_steps(void) {
  const double n = fxTime() / 2;
  const uint32_t c = rainbow ? wheel(fmod(floor(n), 6) / 6) : themeStep(n);
  paint([&](const Pixel&) { return c; });
}
static const char _data_COLORS_STEPS[] PROGMEM = "Colors one by one@!;!,!;;1;sx=128";
