#pragma once
// Water. In every effect: t = time, z = intensity 0-1. The colors are fixed

static const Rgb SEA[6] = {{0,4,40}, {0,30,130}, {0,95,200}, {0,190,210}, {150,240,240}, {255,255,255}};
static uint32_t seaColor(float k) { return along(SEA, 6, k); } // 0 = deep blue, 1 = white foam

// 58. Bubbles of all sizes float up through blue water. Intensity adds bubbles.
static void mode_bubbles(void) {
  const double t = fxTime();
  const int n = min(12, (int)ceilf(5 + fxIntensity() * 7));
  struct { float x, y, r; } bubble[12];
  for (int i = 0; i < n; i++) {
    const double e = t * (0.1f + 0.07f * hashOf(i + 8)) + hashOf(i), k = floor(e);
    bubble[i].r = 0.045f + 0.07f * hashOf(i * 3 + k);
    bubble[i].x = (hashOf(i * 7 + k * 3) * 2 - 1) * 0.36f + 0.03f * sinf(turn(t * 1.4 + i));
    bubble[i].y = -0.12f + frac(e) * 1.3f;
  }
  paint([&](const Pixel& p) {
    float v = 0;
    for (int i = 0; i < n; i++) {
      const float dx = p.x * WIDE - bubble[i].x, dy = p.y - bubble[i].y, r = bubble[i].r;
      if (fabsf(dx) > r + 0.1f || fabsf(dy) > r + 0.1f) continue;
      const float d = hypotf(dx, dy);
      v = max(v, max(bell(d - r, 0.013f), max(d < r ? 0.3f : 0.0f, bell(hypotf(dx + r * 0.4f, dy - r * 0.4f), 0.02f)))); // the skin, the inside, a glint
    }
    return seaColor(0.2f + 0.1f * p.y + v * 0.75f);
  });
}
static const char _data_BUBBLES[] PROGMEM = "Bubbles@!,!;;;1;sx=128,ix=128";

// 79. A wall of water sweeps across, breaks into foam, then washes back. Intensity makes it taller.
static void mode_crash(void) {
  const double t = fxTime();
  const float c = frac(t * 0.13), z = fxIntensity(), k = (c - 0.45f) / 0.55f;
  const bool coming = c < 0.45f;
  const float front = coming ? -1.4f + 3 * powf(c / 0.45f, 1.5f) : 1.6f - 3 * smooth(k), lean = coming ? 0.5f : -0.3f;
  const Stream water(-t * 3), foam(t * 1.5);
  const float wet = frac(t);
  const int32_t wetBase = (int32_t)floor(t);
  paint([&](const Pixel& p) {
    const float d = front - p.x - (p.y - 0.6f) * lean;
    if (coming) {
      if (d < 0) return seaColor(0.05f);
      return seaColor(0.32f + 0.12f * water(p.x * 9, p.y * 14) + 0.75f * expf(-d * 5) * clamp1((0.75f + z * 0.4f - p.y) * 3 + 0.3f));
    }
    if (d < 0) return seaColor(0.05f + 0.1f * (1 - k) * noise(p.x * 12, 0, p.y * 20 + wet, wetBase));
    return seaColor(0.3f + 0.35f * (1 - k) * foam(p.x * 11, p.y * 17) + 0.15f * expf(-d * 8));
  });
}
static const char _data_CRASH[] PROGMEM = "Crashing wave@!,!;;;1;sx=128,ix=128";

// 80. Water pours from every tip, joins in the stem and foams at the base. Intensity adds water.
static void mode_falls(void) {
  const double t = fxTime();
  const Stream wide(t * 2.3), fine(t * 4.6);
  const float k = 0.4f + fxIntensity() * 0.45f, splash = frac(t * 3);
  const int32_t splashBase = (int32_t)floor(t * 3);
  paint([&](const Pixel& p) {
    const float n = 0.6f * wide(p.q * 9, p.arm == 4 ? 0 : p.x * 2) + 0.4f * fine(p.q * 26, p.x * 6);
    const float foam = 0.55f * expf(-p.q * 14) * (0.6f + 0.4f * noise(p.q * 30, 0, splash, splashBase));
    return seaColor(0.14f + n * k + foam + 0.22f * expf(-(1 - p.u) * 14));
  });
}
static const char _data_FALLS[] PROGMEM = "Waterfall@!,!;;;1;sx=128,ix=128";

// 81. Jets shoot up the stem and out the arms, then fall back as droplets. Intensity makes longer jets and more drops.
static void mode_fountain(void) {
  const double t = fxTime();
  const float z = fxIntensity(), jet = frac(t * 0.55), fall = frac(t * 0.4);
  float own[9];
  for (int a = 0; a < 9; a++) own[a] = hashOf(a * 7 + 3);
  paint([&](const Pixel& p) {
    const float w = frac(p.q * 1.6f - jet), up = powf(w, 5 - z * 2.5f) * smooth((1 - w) * 14);
    const float drop = p.arm == 4 ? 0 : max(0.0f, 1 - frac(p.u * (1.5f + z * 2) + fall + own[p.arm]) * 8);
    return seaColor(0.1f + 0.62f * up + 0.4f * drop);
  });
}
static const char _data_FOUNTAIN[] PROGMEM = "Fountain@!,!;;;1;sx=128,ix=128";

// 82. Drops land all over and send rings across the arms. Intensity adds drops.
static void mode_drops(void) {
  const double t = fxTime();
  const int n = 3 + (int)(fxIntensity() * 5 + 0.5f);
  struct { float x, y, r, big, small; } drop[8];
  for (int i = 0; i < n; i++) {
    const double e = t * 0.32 + (double)i / n, k = floor(e);
    const float g = frac(e);
    drop[i] = {hashOf(k * 13 + i * 7) * 2 - 1, 0.35f + 0.55f * hashOf(k * 17 + i * 3), g * 0.55f, powf(1 - g, 1.3f), 0.35f * squared(1 - g)};
  }
  const float wave = turn(t);
  paint([&](const Pixel& p) {
    float v = 0;
    for (int i = 0; i < n; i++) {
      const float d = hypotf((p.x - drop[i].x) * WIDE, p.y - drop[i].y);
      v += bell(d - drop[i].r, 0.028f) * drop[i].big + bell(d - drop[i].r * 0.6f, 0.022f) * drop[i].small;
    }
    return seaColor(0.13f + 0.05f * sinf(p.y * 12 + p.x * 5 - wave) + v * 0.8f);
  });
}
static const char _data_DROPS[] PROGMEM = "Raindrops@!,!;;;1;sx=128,ix=128";

// 83. Sunlight shimmers through deep water. Intensity makes wider patches of light.
static void mode_deep(void) {
  const double t = fxTime();
  const float k = 7 - fxIntensity() * 4, t1 = turn(t * 0.7), t2 = turn(t * 0.4), t3 = turn(t * 0.55), t4 = turn(t * 0.5);
  paint([&](const Pixel& p) {
    const float x = p.x * 4, y = p.y * 9, a = sinf(x + t1 + sinf(y * 0.8f + t2) * 1.4f), b = sinf(y - t3 + sinf(x * 0.9f - t4) * 1.6f);
    return seaColor(0.14f + p.y * 0.24f + powf(max(0.0f, 1 - fabsf(a + b) / 2), k) * 0.5f);
  });
}
static const char _data_DEEP[] PROGMEM = "Underwater@!,!;;;1;sx=128,ix=128";
