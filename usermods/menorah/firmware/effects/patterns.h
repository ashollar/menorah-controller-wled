#pragma once
// Patterns that fill the whole menorah. In every effect: A = main color, B = background, t = time, z = intensity 0-1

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
