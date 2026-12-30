#pragma once
// Sky and nature. In every effect: t = time, z = intensity 0-1. The colors are fixed

// 52. The trunk grows, branches bud and blossom, then autumn colors fall away. Fixed colors. Intensity adds blossoms.
static void mode_tree(void) {
  const double t = fxTime();
  const float c = frac(t * 0.045), blossoms = 0.3f + fxIntensity() * 0.3f, breeze = turn(t * 2), end = 1 - smooth((c - 0.94f) / 0.06f);
  const float grown = smooth(c / 0.22f) * 1.05f, leaves = clamp1((c - 0.2f) / 0.18f) * 1.05f, turned = clamp1((c - 0.58f) / 0.16f) * 1.1f, fallen = clamp1((c - 0.76f) / 0.15f) * 1.1f;
  const float bloom = smooth((c - 0.36f) / 0.06f) * (1 - smooth((c - 0.5f) / 0.08f));
  const bool falling = c > 0.76f && c < 0.97f;
  constexpr int LEAVES = 26; // they fall straight down through the air, lighting each arm only where they cross it
  struct { float x, y, r, bright; } leaf[LEAVES];
  if (falling) for (int i = 0; i < LEAVES; i++) {
    const float z = hashOf(i * 3 + 9);
    const double e = t * 0.2 * (0.6f + 0.8f * z) + hashOf(i * 7 + 9);
    leaf[i] = {(hashOf(i * 11 + floor(e) * 5 + 9) - 0.5f) * 0.84f + 0.045f * sinf(turn(t * (0.7f + z) + i * 2)), 1.08f - frac(e) * 1.16f, 0.022f * (0.6f + 0.8f * z), 0.55f + 0.45f * z};
  }
  const uint32_t bark = RGBW32(105, 42, 8, 0), pink = RGBW32(255, 90, 150, 0), orange = RGBW32(255, 75, 0, 0), red = RGBW32(235, 25, 5, 0);
  paintEach([&](const Pixel& p, unsigned i) {
    if (p.q > grown) return RGBW32(2, 3, 8, 0);
    uint32_t o = dim(bark, 0.5f + 0.35f * noise(p.q * 20, 0, p.x * 9));
    const float r = randomAt(i, 1), r2 = randomAt(i, 2);
    const float green = (p.arm == 4 ? smooth((p.u - 0.62f) * 8) : smooth((p.u - 0.12f) * 6)) * edge(leaves - r, 0.08f);
    if (green <= 0) return o;
    uint32_t g = colorMix(RGBW32(10, 150, 15, 0), RGBW32(90, 200, 20, 0), r);
    if (r2 < blossoms) g = colorMix(g, pink, bloom);
    g = colorMix(g, r < 0.5f ? orange : red, edge(turned - r2, 0.1f));
    o = colorMix(o, dim(g, 0.8f + 0.2f * sinf(breeze + p.x * 4 + p.y * 6)), green * (1 - edge(fallen - randomAt(i, 55), 0.08f)));
    if (falling) {
      float v = 0;
      for (const auto& l : leaf) {
        const float dx = fabsf(p.x * WIDE - l.x), dy = p.y - l.y;
        if (dx > l.r * 2.5f || dy < -l.r * 2.5f || dy > l.r * 5) continue;
        v = max(v, bell(dx, l.r) * bell(dy, dy < 0 ? l.r : l.r * 2) * l.bright);
      }
      o = colorAdd(o, dim(RGBW32(255, 80, 0, 0), v));
    }
    return dim(o, end);
  });
}
static const char _data_TREE[] PROGMEM = "Growing tree@!,!;;;1;sx=128,ix=128";

// 56. Spiral arms of blue and violet turn around a golden core. Fixed colors. Intensity makes wider arms.
static void mode_galaxy(void) {
  const double t = fxTime();
  const float k = 3 - fxIntensity() * 2, spin = turn(t * 0.8);
  paintEach([&](const Pixel& p, unsigned i) {
    const float x = p.x * WIDE, y = p.y - 0.62f, d = hypotf(x, y), v = powf(0.5f + 0.5f * cosf(2 * atan2f(y, x) - 7 * logf(d + 0.06f) + spin), k);
    uint32_t o = dim(colorMix(RGBW32(190, 60, 255, 0), RGBW32(20, 70, 255, 0), d * 2.4f), 0.08f + v * 0.85f * expf(-d * 0.9f));
    o = colorAdd(o, dim(RGBW32(255, 190, 90, 0), expf(-d * 13)));
    if (randomAt(i, 2) >= 0.07f) return o;
    const float r = randomAt(i, 1), star = 0.5f + 0.5f * sinf(turn(t * (1 + r * 2) + r * 50));
    return colorAdd(o, dim(RGBW32(255, 255, 255, 0), star * star * star * 0.9f));
  });
}
static const char _data_GALAXY[] PROGMEM = "Galaxy@!,!;;;1;sx=128,ix=128";

// 59. Streaks cross the whole menorah at one angle, over a night sky. Fixed colors. Intensity adds meteors.
static void mode_meteors(void) {
  const double t = fxTime();
  const int n = min(9, (int)ceilf(4 + fxIntensity() * 5));
  struct { float x, y; } meteor[9];
  for (int i = 0; i < n; i++) {
    const double e = t * (0.3f + 0.2f * hashOf(i + 2)) + hashOf(i * 3);
    meteor[i] = {(hashOf(floor(e) * 7 + i * 5) - 0.5f) * 0.95f, 0.75f - frac(e) * 2.1f};
  }
  const float cs = cosf(0.62f), sn = sinf(0.62f);
  const uint32_t white = RGBW32(255, 255, 255, 0), sky = RGBW32(3, 5, 34, 0);
  paintEach([&](const Pixel& p, unsigned i) {
    const float a = p.x * WIDE, b = p.y - 0.62f, x = a * cs + b * sn, y = b * cs - a * sn;
    uint32_t o = sky;
    if (randomAt(i, 2) < 0.06f) {
      const float r = randomAt(i, 1), star = 0.5f + 0.5f * sinf(turn(t * (1 + r) + r * 30));
      o = colorAdd(o, dim(RGBW32(200, 215, 255, 0), star * star * star * 0.5f));
    }
    for (int m = 0; m < n; m++) {
      const float d = y - meteor[m].y, w = bell(x - meteor[m].x, 0.022f);
      if (d > -0.02f && w > 0) o = colorAdd(o, dim(colorMix(white, RGBW32(70, 130, 255, 0), d * 3), w * expf(-max(0.0f, d) * 5)));
    }
    return o;
  });
}
static const char _data_METEORS[] PROGMEM = "Meteor shower@!,!;;;1;sx=128,ix=128";

// Fireworks. Three shells can be in the air at once, one every 2.9 seconds. Distances are in inches along the real arms.
// Kinds: 0 = ball with a core in another color, 1 = gold willow, 2 = silver crackle, 3 = changes color
struct Star { float at, tail, bright; uint32_t color; };        // where it is on its arm. bright 0 = not there
struct Shell {
  bool  flying, burst;
  int   kind;
  float time, top;                                              // seconds since the launch, how far up the stem it bursts (0-1)
  float since[10];                                              // seconds since the burst reached each arm. 9 = down the stem
  uint32_t flash;
  Star  star[10][9];
};
static Shell shells[3];                                         // too big for the stack
constexpr float RISING = 1.15f;                                 // seconds

static void launch(Shell& s, int n, float time, int stars) {
  static const Rgb BRIGHT[7] = {{255,20,30}, {30,90,255}, {20,255,70}, {170,40,255}, {255,60,150}, {0,220,255}, {255,130,10}};
  auto pick = [&](float k) { const Rgb& c = BRIGHT[(int)k % 7]; return RGBW32(c.r, c.g, c.b, 0); };
  s.flying = time >= 0 && time <= 5.2f;
  s.burst = s.flying && time >= RISING;
  s.time = time;
  if (!s.flying) return;
  s.kind = n & 3;
  s.top = 0.66f + 0.2f * hashOf(n + 40);
  if (!s.burst) return;
  const float h = hashOf(n * 3 + 1);
  const uint32_t A = pick(h * 7), B = pick(h * 7 + 2 + hashOf(n + 9) * 3), hot = RGBW32(255, 250, 235, 0), ember = RGBW32(255, 80, 10, 0);
  s.flash = colorMix(RGBW32(255, 245, 225, 0), A, 0.35f);
  const bool willow = s.kind == 1;
  const float drag = willow ? 2.1f : 3.1f;
  for (int g = 0; g < 10; g++) {
    const bool down = g == 9;
    const float q = s.since[g] = time - RISING - (g == 4 || down ? 0 : fabsf(armStart[g] / armLen[4] - s.top) * 0.16f);
    if (q < 0) continue;
    const float x = expf(-drag * q), drop = (willow ? 6.5f : 3.2f) * q * q * (down ? -1 : 1);
    for (int j = 0; j < stars; j++) {
      Star& star = s.star[g][j];
      const float r1 = randomAt(n * 90 + g * 9 + j, 3), r2 = randomAt(n * 90 + g * 9 + j, 4);
      const bool core = j < stars * 0.35f;
      const float reach = (core ? 12 + 14 * r1 : 34 + 34 * r1) * (down ? 0.6f : 1), age = q / ((willow ? 2.3f : 1.35f) + r2 * 1.1f);
      star.at = reach * (1 - x) - drop;
      star.bright = 0;
      if (age > 1 || star.at < -3) continue;
      star.tail = 1.5f + reach * drag * x * (willow ? 0.4f : 0.15f) + (willow ? 9 * min(1.0f, q) : 0);
      star.bright = (1 - age * age * age) * (age > 0.55f ? 0.62f + 0.38f * sinf(q * 13 + r1 * 40) : 1); // a gentle shimmer while dying
      const uint32_t c = willow ? RGBW32(255, 150, 40, 0) : s.kind == 2 ? RGBW32(210, 225, 255, 0) : core ? B : s.kind == 3 ? colorMix(A, B, smooth((q - 0.65f) * 4)) : A;
      star.color = colorMix(colorMix(hot, c, smooth(q * 6)), ember, smooth((age - 0.72f) * 3) * 0.75f);
    }
  }
}

static uint32_t shellAt(const Shell& s, const Pixel& p, float r, float r2, int stars, float z) {
  if (!s.flying) return BLACK;
  if (!s.burst) { // the shell climbs the stem, with sparks behind it
    if (p.arm != 4) return BLACK;
    const float k = s.time / RISING, d = (s.top * (1 - squared(1 - k)) - p.u) * armLen[4];
    if (d < -1) return BLACK;
    const float age = k - (1 - sqrtf(max(0.0f, 1 - p.u / s.top))); // time since it passed here
    return colorAdd(dim(RGBW32(255, 205, 140, 0), bell(d, 1.1f) * 0.95f), dim(RGBW32(255, 150, 40, 0), expf(-age * RISING * 5) * (r < 0.45f ? 0.75f * r2 + 0.15f : 0.08f)));
  }
  float D = p.arm == 4 ? (p.u - s.top) * armLen[4] : p.u * armLen[p.arm]; // distance from where this arm's stars start
  const int g = D < 0 ? 9 : p.arm;
  D = fabsf(D);
  const float q = s.since[g];
  if (q < 0) return BLACK;
  uint32_t o = BLACK;
  for (int j = 0; j < stars; j++) {
    const Star& star = s.star[g][j];
    const float d = star.at - D;
    if (star.bright <= 0 || d < -3 || (d > 4 && d > star.tail * 6.5f)) continue;
    const float f = d < 0 ? expf(-d * d) : bell(d, 1.2f) + 0.55f * expf(-d / star.tail) * (0.55f + 0.45f * r);
    const uint32_t c = s.kind == 2 && d > 0 ? colorMix(star.color, RGBW32(255, 190, 110, 0), clamp1(d / star.tail) * 0.8f) : star.color;
    o = colorAdd(o, dim(c, f * star.bright));
  }
  const bool crackles = s.kind == 1 || s.kind == 2;
  if (D < 56 && r2 < (crackles ? 0.12f + z * 0.4f : z * 0.14f)) { // each LED can pop once
    const float w = q - 0.7f - 1.7f * r;
    if (w > 0) o = colorAdd(o, dim(s.kind == 1 ? RGBW32(255, 200, 110, 0) : RGBW32(255, 245, 225, 0), expf(-w * 8) * 0.95f));
  }
  return colorAdd(o, dim(s.flash, expf(-q * 13 - D / 16)));
}

// 60. Shells climb the stem and burst into the branches: stars that streak, slow, droop and burn out. Intensity adds stars and crackle.
static void mode_fireworks(void) {
  const double t = fxTime();
  const float z = fxIntensity();
  const int stars = 4 + (int)(z * 5 + 0.5f), last = (int)floor(t / 2.9);
  for (int i = 0; i < 3; i++) { const int n = last - 2 + i; launch(shells[i], n, (float)(t - n * 2.9 - hashOf(n + 5) * 1.1), stars); }
  paintEach([&](const Pixel& p, unsigned i) {
    const float r = randomAt(i, 1), r2 = randomAt(i, 2);
    uint32_t o = BLACK;
    for (const Shell& s : shells) o = colorAdd(o, shellAt(s, p, r, r2, stars, z));
    return o;
  });
}
static const char _data_FIREWORKS[] PROGMEM = "Fireworks@!,!;;;1;sx=128,ix=128";
