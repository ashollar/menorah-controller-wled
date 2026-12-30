#pragma once
// Made for a menorah. In every effect: A = main color, B = background, t = time, z = intensity 0-1

// 18. A pulse in A climbs the stem and splits at every branch, over a background of B.
static void mode_rise(void) {
  const float pulse = frac(fxTime() * 0.32) * 1.5f, length = 0.04f + fxIntensity() * 0.7f;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float d = pulse - p.q;
    return colorMix(B, A, (d >= 0 && d < length) ? squared(1 - d / length) : 0);
  });
}
static const char _data_RISE[] PROGMEM = "Rise to the flames@!,!;!,!;;1;sx=128,ix=128";

// 19. The stem fills, then one arm per night, stopping at tonight's number. The rest stay in B. No intensity.
static void mode_count(void) {
  const int nights = night ? night : 8;
  const float c = (float)fmod(fxTime() * 0.7, nights + 5), out = 1 - smooth((c - nights - 4.3f) / 0.7f);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const int k = NIGHT_OF_ARM[p.arm]; // 0 = stem
    const float filled = k == 0 ? smooth(c) * 1.2f : k <= nights ? clamp1(c - k) * 1.2f : 0;
    return colorMix(B, A, p.u < filled ? out : 0);
  });
}
static const char _data_COUNT[] PROGMEM = "Count the nights@!;!,!;;1;sx=128";
