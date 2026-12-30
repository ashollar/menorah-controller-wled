#pragma once
// Patterns that fill the whole menorah. In every effect: A = main color, B = background, t = time, z = intensity 0-1

// 31. Arrowheads in A climb over a background of B. Always fully lit. Intensity adds rows.
static void mode_arrows(void) {
  const float t = frac(fxTime() * 0.55), rows = 1.6f + fxIntensity() * 2.4f;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float w = frac((p.y + fabsf(p.x) * WIDE) * rows - t);
    return colorMix(B, A, min(w, 0.5f - w) / 0.03f + 0.5f);
  });
}
static const char _data_ARROWS[] PROGMEM = "Arrows up@!,!;!,!;;1;sx=128,ix=128";

// 40. Six-pointed stars grow out from the center, A on B.
static void mode_star(void) {
  const float t = frac(fxTime() * 0.35), rows = 4 + fxIntensity() * 7;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float x = fabsf(p.x * WIDE) * 0.866f, y = p.y - 0.62f;
    const float w = frac(min(max(-y, y * 0.5f + x), max(y, x - y * 0.5f)) * rows - t);
    return colorMix(B, A, min(w, 0.5f - w) / 0.04f + 0.5f);
  });
}
static const char _data_STAR[] PROGMEM = "Magen David@!,!;!,!;;1;sx=128,ix=128";

// 62. Beams of A turn around the heart of the menorah over B. Intensity adds rays.
static void mode_spinrays(void) {
  const int n = 2 + (int)(fxIntensity() * 6 + 0.5f);
  const float r = turn(fxTime() * 0.7 * n);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float x = p.x * WIDE, y = p.y - 0.6f, c = 0.5f + 0.5f * cosf(atan2f(y, x) * n - r);
    return colorMix(B, A, max(smooth(1 - hypotf(y, x) / 0.05f), c * c * c));
  });
}
static const char _data_SPINRAYS[] PROGMEM = "Spinning rays@!,!;!,!;;1;sx=128,ix=128";

// 97. The theme's colors climb from the base through every arm.
static void mode_colors_up(void) {
  const float t = frac(fxTime() * 0.15), k = 0.4f + fxIntensity();
  paint([&](const Pixel& p) { return themeColor(p.q * k - t); });
}
static const char _data_COLORS_UP[] PROGMEM = "Colors up@!,!;!,!;;1;sx=128,ix=128";

// 102. Circles of the theme's colors grow from the heart of the menorah.
static void mode_colors_rings(void) {
  const float t = frac(fxTime() * 0.18), k = 1 + fxIntensity() * 3;
  paint([&](const Pixel& p) { return themeColor(hypotf(p.x * WIDE, p.y - 0.6f) * k - t); });
}
static const char _data_COLORS_RINGS[] PROGMEM = "Colors in rings@!,!;!,!;;1;sx=128,ix=128";
