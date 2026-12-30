#pragma once
// Patterns: a formula over the whole menorah, in the colors of the theme. Nothing in them has a place or a path of its own.
// In every effect: A = main color, B = background, t = time, z = intensity 0-1

// ---- Stripes, circles and arrows: any number of colors ----

// 111-130. Stripes, circles and arrows, in every color of the theme. Always fully lit. One formula makes all 20:
// a shape (how far along the pattern each LED is, in menorah heights), a way to move (1 or -1), and clean or smooth edges.
// Intensity makes 1.5 to 12 stripes over the full height, so a stripe is the same size in every theme.
typedef float (*Along)(const Pixel& p);
static float byHeight(const Pixel& p)   { return p.y; }
static float bySide(const Pixel& p)     { return p.x * WIDE; }
static float fromStem(const Pixel& p)   { return fabsf(p.x) * WIDE * 1.5f; }
static float fromMiddle(const Pixel& p) { return fabsf(p.y - 0.62f) * 1.5f; }
static float fromHeart(const Pixel& p)  { return hypotf(p.x * WIDE, p.y - 0.6f) * 1.5f; }
static float pointUp(const Pixel& p)    { return p.y + fabsf(p.x) * WIDE; }
static float pointDown(const Pixel& p)  { return p.y - fabsf(p.x) * WIDE; }

static void pat(Along at, int way, bool soft) {
  const double t = fxTime();
  const int n = shared.themeSize;
  uint32_t color[6];
  for (int i = 0; i < n; i++) color[i] = themeStep(i);
  const float many = 1.5f * powf(8, fxIntensity()), moved = way * (float)fmod(t * 0.5 * sqrtf(many / 4.24f), n);
  paint([&](const Pixel& p) {
    const float k = at(p) * many - moved, f = k - floorf(k);
    const int i = (((int)floorf(k)) % n + n) % n;
    return colorMix(color[i], color[(i + 1) % n], soft ? f : smooth((f - 0.94f) / 0.06f));
  });
}

// 111. Stripes up
static void mode_sup(void) { pat(byHeight, 1, false); }
static const char _data_SUP[] PROGMEM = "Stripes up@!,!;!,!;;1;sx=128,ix=128";

// 112. Stripes up, smooth
static void mode_supb(void) { pat(byHeight, 1, true); }
static const char _data_SUPB[] PROGMEM = "Stripes up, smooth@!,!;!,!;;1;sx=128,ix=128";

// 113. Stripes down
static void mode_sdn(void) { pat(byHeight, -1, false); }
static const char _data_SDN[] PROGMEM = "Stripes down@!,!;!,!;;1;sx=128,ix=128";

// 114. Stripes down, smooth
static void mode_sdnb(void) { pat(byHeight, -1, true); }
static const char _data_SDNB[] PROGMEM = "Stripes down, smooth@!,!;!,!;;1;sx=128,ix=128";

// 115. Stripes right
static void mode_srt(void) { pat(bySide, 1, false); }
static const char _data_SRT[] PROGMEM = "Stripes right@!,!;!,!;;1;sx=128,ix=128";

// 116. Stripes right, smooth
static void mode_srtb(void) { pat(bySide, 1, true); }
static const char _data_SRTB[] PROGMEM = "Stripes right, smooth@!,!;!,!;;1;sx=128,ix=128";

// 117. Stripes left
static void mode_slt(void) { pat(bySide, -1, false); }
static const char _data_SLT[] PROGMEM = "Stripes left@!,!;!,!;;1;sx=128,ix=128";

// 118. Stripes left, smooth
static void mode_sltb(void) { pat(bySide, -1, true); }
static const char _data_SLTB[] PROGMEM = "Stripes left, smooth@!,!;!,!;;1;sx=128,ix=128";

// 119. Stripes out to the sides
static void mode_sout(void) { pat(fromStem, 1, false); }
static const char _data_SOUT[] PROGMEM = "Stripes out to the sides@!,!;!,!;;1;sx=128,ix=128";

// 120. Stripes out to the sides, smooth
static void mode_soutb(void) { pat(fromStem, 1, true); }
static const char _data_SOUTB[] PROGMEM = "Stripes out to the sides, smooth@!,!;!,!;;1;sx=128,ix=128";

// 121. Stripes out up and down
static void mode_sud(void) { pat(fromMiddle, 1, false); }
static const char _data_SUD[] PROGMEM = "Stripes out up and down@!,!;!,!;;1;sx=128,ix=128";

// 122. Stripes out up and down, smooth
static void mode_sudb(void) { pat(fromMiddle, 1, true); }
static const char _data_SUDB[] PROGMEM = "Stripes out up and down, smooth@!,!;!,!;;1;sx=128,ix=128";

// 123. Circles out
static void mode_cout(void) { pat(fromHeart, 1, false); }
static const char _data_COUT[] PROGMEM = "Circles out@!,!;!,!;;1;sx=128,ix=128";

// 124. Circles out, smooth
static void mode_coutb(void) { pat(fromHeart, 1, true); }
static const char _data_COUTB[] PROGMEM = "Circles out, smooth@!,!;!,!;;1;sx=128,ix=128";

// 125. Circles in
static void mode_cin(void) { pat(fromHeart, -1, false); }
static const char _data_CIN[] PROGMEM = "Circles in@!,!;!,!;;1;sx=128,ix=128";

// 126. Circles in, smooth
static void mode_cinb(void) { pat(fromHeart, -1, true); }
static const char _data_CINB[] PROGMEM = "Circles in, smooth@!,!;!,!;;1;sx=128,ix=128";

// 127. Arrows up
static void mode_aup(void) { pat(pointUp, 1, false); }
static const char _data_AUP[] PROGMEM = "Arrows up@!,!;!,!;;1;sx=128,ix=128";

// 128. Arrows up, smooth
static void mode_aupb(void) { pat(pointUp, 1, true); }
static const char _data_AUPB[] PROGMEM = "Arrows up, smooth@!,!;!,!;;1;sx=128,ix=128";

// 129. Arrows down
static void mode_adn(void) { pat(pointDown, -1, false); }
static const char _data_ADN[] PROGMEM = "Arrows down@!,!;!,!;;1;sx=128,ix=128";

// 130. Arrows down, smooth
static void mode_adnb(void) { pat(pointDown, -1, true); }
static const char _data_ADNB[] PROGMEM = "Arrows down, smooth@!,!;!,!;;1;sx=128,ix=128";

// ---- Other patterns in every color of the theme ----

// The effects below use the theme's colors as a loop, see themeColor(). angleAt() is the angle around a point, 0-1 once around
static float angleAt(const Pixel& p, float height) { return atan2f(p.y - height, p.x * WIDE) / (float)TWO_PI; }
static float diamonds(const Pixel& p) { return (fabsf(p.x) * WIDE + fabsf(p.y - 0.62f)) * 1.5f; }

// 41. Nested diamonds grow outward in every color of the theme.
static void mode_diamond(void) {
  pat(diamonds, 1, false);
}
static const char _data_DIAMOND[] PROGMEM = "Diamonds@!,!;!,!;;1;sx=128,ix=128";

// 65. Each turning ray has its own color of the theme. Intensity adds rays.
static void mode_rrays(void) {
  const double t = fxTime();
  const int n = 3 + (int)(fxIntensity() * 5 + 0.5f);
  const float r = frac(t * 0.6 / TWO_PI), slow = frac(t * 0.03);
  paint([&](const Pixel& p) {
    const float a = (angleAt(p, 0.6f) - r) * n, d = hypotf(p.y - 0.6f, p.x * WIDE);
    const float ray = max(smooth(1 - d / 0.05f), powf(0.5f + 0.5f * cosf(a * (float)TWO_PI), 1.6f));
    return dim(themeColor(floorf(a + 0.5f) / n + slow), 0.16f + 0.84f * ray);
  });
}
static const char _data_RRAYS[] PROGMEM = "Palette rays@!,!;!,!;;1;sx=128,ix=128";

// 92. The colors curl into a slow spiral. Intensity winds it tighter.
static void mode_jswirl(void) {
  const float t = frac(fxTime() * 0.07), k = 0.5f + fxIntensity() * 2;
  paint([&](const Pixel& p) { return themeColor(angleAt(p, 0.62f) - hypotf(p.x * WIDE, p.y - 0.62f) * k - t); });
}
static const char _data_JSWIRL[] PROGMEM = "Colors in a spiral@!,!;!,!;;1;sx=128,ix=128";

// 101. Slanted bands cross the whole menorah.
static void mode_rdiag(void) {
  const float t = frac(fxTime() * 0.15), k = 0.4f + fxIntensity();
  paint([&](const Pixel& p) { return themeColor((p.x * 0.5f + p.y) * k - t); });
}
static const char _data_RDIAG[] PROGMEM = "Colors on a diagonal@!,!;!,!;;1;sx=128,ix=128";

// 103. The theme turns around the center. Intensity repeats the colors.
static void mode_rpin(void) {
  const float t = frac(fxTime() * 0.12);
  const int k = 1 + (int)(fxIntensity() * 2.99f);
  paint([&](const Pixel& p) { return themeColor(angleAt(p, 0.6f) * k - t); });
}
static const char _data_RPIN[] PROGMEM = "Colors in a pinwheel@!,!;!,!;;1;sx=128,ix=128";

// 104. Each arm is one color, stepping across. No intensity.
static void mode_rarms(void) {
  const float t = frac(fxTime() * 0.1);
  paint([&](const Pixel& p) { return themeColor(p.arm / 9.0f - t); });
}
static const char _data_RARMS[] PROGMEM = "Colors arm by arm@!;!,!;;1;sx=128";

// 105. Each matching pair of arms shares a color, moving outward.
static void mode_rnest(void) {
  const float t = frac(fxTime() * 0.12), k = 0.08f + fxIntensity() * 0.24f;
  paint([&](const Pixel& p) { return themeColor(abs(p.arm - 4) * k - t); });
}
static const char _data_RNEST[] PROGMEM = "Colors in nested Vs@!,!;!,!;;1;sx=128,ix=128";

// 107. Colors run up one arm and down the next.
static void mode_rzig(void) {
  const float t = frac(fxTime() * 0.15), k = 0.3f + fxIntensity();
  paint([&](const Pixel& p) { return themeColor(p.u * k + ((p.arm & 1) ? t : -t)); });
}
static const char _data_RZIG[] PROGMEM = "Colors up and down@!,!;!,!;;1;sx=128,ix=128";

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

// ---- In A and B only ----

// 9. Color A everywhere, not moving.
static void mode_solid(void) {
  fxTime();
  const uint32_t A = colorA();
  paint([&](const Pixel&) { return A; });
}
static const char _data_SOLID[] PROGMEM = "Solid color@;!;;1";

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

// 44. The menorah is split in two colors and the dividing line turns. No intensity.
static void mode_flip(void) {
  const float r = turn(fxTime() * 0.8), cs = cosf(r), sn = sinf(r);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(A, B, edge((p.y - 0.62f) * cs - p.x * WIDE * sn, 0.02f)); });
}
static const char _data_FLIP[] PROGMEM = "Turning halves@!;!,!;;1;sx=128";

// 45. Mirrored patterns fold and turn around the center.
static void mode_kaleido(void) {
  const double t = fxTime();
  const float z = fxIntensity(), t1 = frac(t * 0.08), t2 = turn(t * 1.8), t3 = turn(t * 0.7);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float a = fabsf(frac(angleAt(p, 0.62f) * 6 + t1) - 0.5f) * 2, d = hypotf(p.x * WIDE, p.y - 0.62f);
    return colorMix(B, A, (sinf(d * (16 + z * 18) - t2 + a * 3) + cosf(a * 5 + t3)) * 1.6f + 0.5f);
  });
}
static const char _data_KALEIDO[] PROGMEM = "Kaleidoscope@!,!;!,!;;1;sx=128,ix=128";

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

// 77. A bonfire that burns from B at the base to A at the edges.
static void mode_cfire(void) {
  const Flames flames(fxTime());
  const float k = 1.2f - fxIntensity() * 0.7f;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float h = clamp1((1.15f - p.q * k) * (0.3f + flames(p)));
    return dim(colorMix(A, B, smooth(h * 1.5f - 0.55f)), smooth(h * 2));
  });
}
static const char _data_CFIRE[] PROGMEM = "Fire in your colors@!,!;!,!;;1;sx=128,ix=128";
