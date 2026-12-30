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
  const uint32_t c = colorMix(themeStep(n), themeStep(n + 1), frac(n));
  paint([&](const Pixel&) { return c; });
}
static const char _data_COLORS_FADING[] PROGMEM = "Colors fading@!;!,!;;1;sx=128";

// 110. The whole menorah is one solid color, then the next one of the theme, all at once. 2 seconds a color. No intensity.
static void mode_colors_steps(void) {
  const uint32_t c = themeStep(fxTime() / 2);
  paint([&](const Pixel&) { return c; });
}
static const char _data_COLORS_STEPS[] PROGMEM = "Colors one by one@!;!,!;;1;sx=128";

// 10. Slow fade in and out, in color A. No intensity.
static void mode_breathe(void) {
  const float w = 0.5f - 0.5f * cosf(turn(fxTime() * 1.5));
  const uint32_t c = dim(colorA(), 0.1f + 0.9f * w * sqrtf(w));
  paint([&](const Pixel&) { return c; });
}
static const char _data_BREATHE[] PROGMEM = "Breathe@!;!,!;;1;sx=128";

// 14. A on one side, B on the other, the stem half and half. No speed, no intensity.
static void mode_sides(void) {
  fxTime(); // the colors of a blended theme still move
  const uint32_t A = colorA(), B = colorB(), half = colorMix(A, B, 0.5f);
  paint([&](const Pixel& p) { return p.arm == 4 ? half : p.x < 0 ? A : B; });
}
static const char _data_SIDES[] PROGMEM = "Left and right@;!,!;;1";

// 15. Soft clouds in every color of the theme drift across. Always blended.
static void mode_aurora(void) {
  const double t = fxTime();
  const float k = 1.5f + fxIntensity() * 3, slow = frac(t * 0.03);
  const float t1 = turn(t * 0.6), t2 = turn(t * 0.3), t3 = turn(t * 0.4), t4 = turn(t * 0.5);
  paint([&](const Pixel& p) {
    const float n = 0.5f + 0.5f * sinf(p.x * k + t1 + sinf(p.y * 4 - t2)) * cosf(p.y * 3 - t3);
    return dim(themeColor(n + slow, true), 0.4f + 0.6f * (0.5f + 0.5f * sinf(p.x * 2 - t4 + p.y * 5)));
  });
}
static const char _data_AURORA[] PROGMEM = "Aurora@!,!;!,!;;1;sx=128,ix=128";

static const Rgb NORTH[5] = {{0,190,90}, {0,170,170}, {10,50,190}, {100,10,190}, {0,60,120}};
// 95. Curtains of green, teal and violet sway across the arms. Fixed colors.
static void mode_north(void) {
  const double t = fxTime();
  const float k = 3 + fxIntensity() * 5, slow = frac(t * 0.04), t1 = turn(t * 0.35), t2 = turn(t * 0.5), t3 = turn(t * 0.7);
  paint([&](const Pixel& p) {
    const float w = p.x * 1.6f + 0.5f * sinf(p.y * 4 - t1) + 0.3f * sinf(p.x * 3 + t2), b = 0.5f + 0.5f * sinf(w * k + t3);
    return dim(around(NORTH, 5, w * 0.22f + slow + p.y * 0.25f), 0.35f + 0.65f * b * sqrtf(b));
  });
}
static const char _data_NORTH[] PROGMEM = "Northern lights@!,!;;;1;sx=128,ix=128";

// 132. Steady color A with soft white sparkles on top. Intensity adds more.
static void mode_glitter(void) {
  const double t = fxTime();
  const float many = 0.08f + 0.5f * fxIntensity();
  const uint32_t A = dim(colorA(), 0.6f);
  paintEach([&](const Pixel&, unsigned i) {
    const double e = t * (0.45f + randomAt(i, 1) * 0.6f) + randomAt(i, 2) * 9; // each LED has its own rhythm
    const int n = (int)floor(e);
    if (randomAt(i, n) >= many) return A;
    return colorMix(A, RGBW32(255, 255, 255, 0), squared(squared(sinf((float)PI * frac(e)))));
  });
}
static const char _data_GLITTER[] PROGMEM = "Glitter@!,!;!,!;;1;sx=128,ix=128";
