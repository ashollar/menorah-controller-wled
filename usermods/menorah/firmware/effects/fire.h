#pragma once
// Fire. In every effect: A = main color, B = background, t = time, z = intensity 0-1

static uint32_t fireColor(float h) { // 0 = black, then red, orange, yellow, 1 = almost white
  static const uint8_t F[6][3] = {{0,0,0}, {110,6,0}, {235,38,0}, {255,120,0}, {255,190,40}, {255,235,170}};
  h = clamp1(h) * 5;
  const int i = min(4, (int)h);
  const float k = h - i;
  return rgb(F[i][0] + (F[i + 1][0] - F[i][0]) * k, F[i][1] + (F[i + 1][1] - F[i][1]) * k, F[i][2] + (F[i + 1][2] - F[i][2]) * k);
}

// Noise that streams along: where = position, plus time times speed. Keeps the whole and the broken part of time apart
struct Stream {
  float part;
  int32_t whole;
  explicit Stream(double v) : part(frac(v)), whole((int32_t)floor(v)) {}
  float operator()(float x, float y) const { return noise(x + part, whole, y); }
};
struct Flames { // a wide fire and a fine one on top, rising from the foot
  Stream wide, fine;
  explicit Flames(double t) : wide(-t * 2.4), fine(-t * 4.6) {}
  float operator()(const Pixel& p) const { return 0.65f * wide(p.q * 9, p.x * 4) + 0.35f * fine(p.q * 22, p.x * 9 + 7); }
};

// 71. One big fire: roaring at the base, thinning into tongues up the arms. Fixed colors.
static void mode_bonfire(void) {
  const Flames flames(fxTime());
  const float k = 1.25f - fxIntensity() * 0.7f;
  paint([&](const Pixel& p) { return fireColor((1.15f - p.q * k) * (0.35f + 0.95f * flames(p))); });
}
static const char _data_BONFIRE[] PROGMEM = "Bonfire@!,!;;;1;sx=128,ix=128";

// 70. Pressure builds in the stem, erupts out every arm, then lava cools and slides back. Fixed colors, no intensity.
static void mode_volcano(void) {
  const double t = fxTime();
  const float c = frac(t * 0.1), build = c < 0.42f ? smooth(c / 0.42f) : c < 0.62f ? 1 : 1 - smooth((c - 0.62f) / 0.2f);
  const Stream slow(-t * 0.8), burst(-t * 5), sliding(t * 1.6);
  const float front = 0.4f + (c - 0.42f) / 0.22f * 1.5f, cool = 1 - (c - 0.64f) / 0.36f, left = c >= 0.64f ? powf(max(0.0f, cool), 1.2f) : 0;
  paint([&](const Pixel& p) {
    float h = smooth((0.14f + 0.32f * build - p.q) * 9) * (0.42f + 0.3f * build + 0.25f * slow(p.q * 8, p.x * 4) * (0.5f + build));
    h = max(h, 0.1f + 0.16f * smooth(noise(p.q * 14, 0, p.x * 7) * 2.4f - 1.3f)); // the rock
    if (c >= 0.42f && c < 0.64f) {
      const float d = front - p.q;
      if (d > 0) h = d < 0.08f ? 1 : max(h, 1 - d * 0.35f - 0.3f * burst(p.q * 12, p.x * 6));
    }
    if (left > 0) h = max(h, left * (0.35f + 0.6f * sliding(p.q * 10, p.x * 6)));
    return fireColor(h);
  });
}
static const char _data_VOLCANO[] PROGMEM = "Volcano@!;;;1;sx=128";

// 72. Flames start at each joint and lick up toward the tip. Fixed colors.
static void mode_armfire(void) {
  const double t = fxTime();
  const Stream wide(-t * 2.6), fine(-t * 5);
  const float k = 1.05f - fxIntensity() * 0.6f;
  paint([&](const Pixel& p) {
    const float q = p.arm == 4 ? p.q : p.u, n = 0.65f * wide(q * 6, p.arm * 5.3f) + 0.35f * fine(q * 15, p.arm * 3.1f);
    return fireColor((1.1f - q * k) * (0.35f + 0.95f * n));
  });
}
static const char _data_ARMFIRE[] PROGMEM = "Every arm burning@!,!;;;1;sx=128,ix=128";

// 73. Molten lava oozes down from the tips, with dark crust breaking apart. Fixed colors.
static void mode_lava(void) {
  const double t = fxTime();
  const Stream wide(t * 0.45), fine(t * 0.6);
  const float z = fxIntensity() * 0.3f - 0.5f;
  paint([&](const Pixel& p) {
    return fireColor(0.16f + smooth((wide(p.y * 7, p.x * 5) * 0.75f + fine(p.y * 19, p.x * 11 + 3) * 0.35f + z) * 2.6f) * 0.72f);
  });
}
static const char _data_LAVA[] PROGMEM = "Lava flow@!,!;;;1;sx=128,ix=128";

// 74. Glowing coals at the base send sparks up through the branches. Fixed colors. Intensity adds sparks.
static void mode_embers(void) {
  const double t = fxTime();
  const int n = min(15, (int)ceilf(5 + fxIntensity() * 10));
  struct { float at, bright; int arm; } spark[15];
  for (int i = 0; i < n; i++) {
    const double e = t * (0.16f + 0.1f * hashOf(i + 2)) + hashOf(i);
    spark[i].at = frac(e) * 1.1f;
    spark[i].bright = 1 - spark[i].at * 0.45f;
    spark[i].arm = min(8, (int)(hashOf(i * 31 + floor(e)) * 9));
  }
  const float glow = frac(t * 1.1), longest = armStart[0] + armLen[0];
  const int32_t glowBase = (int32_t)floor(t * 1.1);
  paint([&](const Pixel& p) {
    const float coal = smooth((0.3f - p.q) * 5);
    float h = 0.05f;
    if (coal > 0) h += coal * (0.4f + 0.35f * noise(p.q * 16, 0, glow + p.x, glowBase));
    for (int i = 0; i < n; i++) {
      if (p.arm != spark[i].arm && (p.arm != 4 || p.q >= armStart[spark[i].arm] / longest)) continue;
      const float d = spark[i].at - p.q;
      if (d > -0.008f && d < 0.06f) h = max(h, (1 - max(0.0f, d) / 0.06f) * spark[i].bright);
    }
    return fireColor(h);
  });
}
static const char _data_EMBERS[] PROGMEM = "Embers@!,!;;;1;sx=128,ix=128";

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
