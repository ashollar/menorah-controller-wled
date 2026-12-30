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

// 111-130. Stripes, circles and arrows, in every color of the theme. Always fully lit. One formula makes all 20:
// a shape (how far along the pattern each LED is, in menorah heights), a way to move (1 or -1), and clean or smooth edges.
// Intensity makes 1.5 to 12 stripes over the full height, so a stripe is the same size in every theme.
typedef float (*Shape)(const Pixel& p);
static float byHeight(const Pixel& p)   { return p.y; }
static float bySide(const Pixel& p)     { return p.x * WIDE; }
static float fromStem(const Pixel& p)   { return fabsf(p.x) * WIDE * 1.5f; }
static float fromMiddle(const Pixel& p) { return fabsf(p.y - 0.62f) * 1.5f; }
static float fromHeart(const Pixel& p)  { return hypotf(p.x * WIDE, p.y - 0.6f) * 1.5f; }
static float pointUp(const Pixel& p)    { return p.y + fabsf(p.x) * WIDE; }
static float pointDown(const Pixel& p)  { return p.y - fabsf(p.x) * WIDE; }

static void pat(Shape at, int way, bool soft) {
  const double t = fxTime();
  const int n = rainbow ? 6 : themeSize;
  uint32_t color[6];
  for (int i = 0; i < n; i++) color[i] = rainbow ? wheel(i / 6.0) : themeStep(i);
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
