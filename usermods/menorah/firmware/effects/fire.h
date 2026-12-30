#pragma once
// Fire. In every effect: A = main color, B = background, t = time, z = intensity 0-1

// Smooth noise for fire. Whole numbers only, so it's fast enough to run for every LED.
static inline float noiseAt(int32_t x, int32_t y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}
static float noise(float x, int32_t xBase, float y) {
  const float fx = floorf(x), fy = floorf(y), u = smooth(x - fx), v = smooth(y - fy);
  const int32_t i = (int32_t)fx + xBase, j = (int32_t)fy;
  const float a = noiseAt(i, j) * (1 - u) + noiseAt(i + 1, j) * u, b = noiseAt(i, j + 1) * (1 - u) + noiseAt(i + 1, j + 1) * u;
  return a * (1 - v) + b * v;
}
static uint32_t fireColor(float h) { // 0 = black, then red, orange, yellow, 1 = almost white
  static const uint8_t F[6][3] = {{0,0,0}, {110,6,0}, {235,38,0}, {255,120,0}, {255,190,40}, {255,235,170}};
  h = clamp1(h) * 5;
  const int i = min(4, (int)h);
  const float k = h - i;
  return rgb(F[i][0] + (F[i + 1][0] - F[i][0]) * k, F[i][1] + (F[i + 1][1] - F[i][1]) * k, F[i][2] + (F[i + 1][2] - F[i][2]) * k);
}

// 71. One big fire: roaring at the base, thinning into tongues up the arms. Fixed colors.
static void mode_bonfire(void) {
  const double t = fxTime();
  const float z = fxIntensity(), s1 = frac(t * 2.4), s2 = frac(t * 4.6);
  const int32_t b1 = -(int32_t)floor(t * 2.4), b2 = -(int32_t)floor(t * 4.6);
  paint([&](const Pixel& p) {
    const float f = 0.65f * noise(p.q * 9 - s1, b1, p.x * 4) + 0.35f * noise(p.q * 22 - s2, b2, p.x * 9 + 7);
    return fireColor((1.15f - p.q * (1.25f - z * 0.7f)) * (0.35f + 0.95f * f));
  });
}
static const char _data_BONFIRE[] PROGMEM = "Bonfire@!,!;;;1;sx=128,ix=128";
