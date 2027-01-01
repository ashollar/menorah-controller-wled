#pragma once
// What several effects use: time, intensity, colors, math

static inline float frac(double v) { return (float)(v - floor(v)); }                      // for time
static inline float frac(float v) { return v - floorf(v); }                                // for LEDs, much faster on the board
static inline float clamp1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// How each effect starts, from effects.json. One that isn't in the list gets the usual numbers
static const Start& startOf(uint8_t number) {
  static const Start USUAL = {0, 4, 128, 128, FULL};
  for (const Start& s : STARTS) if (s.id == number) return s;
  return USUAL;
}

// How fast an effect runs. The same as js/speed.js: 10% = a tenth of normal, 50% = normal, 100% = its "top", mostly 4 times.
static float fxRate(uint8_t number, uint8_t speed) {
  const float k = speed / 255.0f;
  return k < 0.5f ? powf(0.1f, (0.5f - k) / 0.4f) : powf(startOf(number).top, (k - 0.5f) / 0.5f);
}

// Seconds of effect time.
// Time is added up frame by frame, so changing the speed never makes the light jump.
// Double, because a float turns choppy after some hours of running.
static double fxTime() {
  const uint16_t now = strip.now;
  if (SEGENV.call == 0) { SEGENV.step = 0; SEGENV.aux0 = now; }
  const uint16_t passed = now - SEGENV.aux0;
  SEGENV.aux0 = now;
  SEGENV.step += (uint32_t)(passed * fxRate(SEGMENT.mode, SEGMENT.speed) * 16.0f + 0.5f); // 1/16 ms
  return SEGENV.step / 16000.0;
}

// Intensity 10% = the least an effect can do, 100% = the most.
static float fxIntensity() {
  const float k = SEGMENT.intensity / 255.0f;
  return k < 0.5f ? max(0.0f, (k - 0.1f) / 0.4f * 0.5f) : k;
}

// What intensity does to an effect: the least at 10%, normal at 50%, the most at 100%
static float strength(float least, float normal, float most) {
  const float z = fxIntensity();
  return z < 0.5f ? least + (normal - least) * 2 * z : normal + (most - normal) * (2 * z - 1);
}

static uint32_t colorMix(uint32_t a, uint32_t b, float k) {
  k = clamp1(k);
  return RGBW32(R(a) + (int)lroundf((R(b) - R(a)) * k), G(a) + (int)lroundf((G(b) - G(a)) * k),
                B(a) + (int)lroundf((B(b) - B(a)) * k), W(a) + (int)lroundf((W(b) - W(a)) * k));
}

static inline uint32_t rgb(float r, float g, float b, float k = 1) {
  auto ch = [k](float v) { v = v * k + 0.5f; return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); };
  return RGBW32(ch(r), ch(g), ch(b), 0);
}
static uint32_t colorAdd(uint32_t a, uint32_t b) {
  auto ch = [](int x, int y) { return min(255, x + y); };
  return RGBW32(ch(R(a), R(b)), ch(G(a), G(b)), ch(B(a), B(b)), ch(W(a), W(b)));
}

static inline float smooth(float x) { x = clamp1(x); return x * x * (3 - 2 * x); }
static inline float edge(float d, float w) { return clamp1(d / w + 0.5f); }              // 0 outside, 1 inside, soft over w
static inline float bell(float d, float w) { d /= w; return d * d > 20 ? 0 : expf(-d * d); }
static inline float zigzag(double x) { return fabsf(frac(x) * 2 - 1); }
static inline float turn(double a) { return (float)fmod(a, TWO_PI); }                    // keeps long-running angles small and exact
static inline float hashOf(double n) { return frac(sin(n * 127.1) * 43758.5453); }        // same fixed "random" numbers as the homepage. Slow: per frame only
static inline float squared(float v) { return v * v; }
constexpr float WIDE = 0.39f;                                                            // half width in menorah heights, so circles look round

// Random numbers from two whole numbers, always the same ones. Fast enough to run for every LED.
static inline float randomAt(int32_t x, int32_t y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}
// Smooth noise, 0-1. xBase and yBase are the whole part of numbers that grow with time, so that it stays smooth after days of running.
static float noise(float x, int32_t xBase, float y, int32_t yBase = 0) {
  const float fx = floorf(x), fy = floorf(y), u = smooth(x - fx), v = smooth(y - fy);
  const int32_t i = (int32_t)fx + xBase, j = (int32_t)fy + yBase;
  const float a = randomAt(i, j) * (1 - u) + randomAt(i + 1, j) * u, b = randomAt(i, j + 1) * (1 - u) + randomAt(i + 1, j + 1) * u;
  return a * (1 - v) + b * v;
}

// Noise that streams along: where = position, plus time times speed. Keeps the whole and the broken part of time apart
struct Flow {
  float part;
  int32_t whole;
  explicit Flow(double v) : part(frac(v)), whole((int32_t)floor(v)) {}
  float operator()(float x, float y) const { return noise(x + part, whole, y); }
};
struct Flames { // a wide fire and a fine one on top, rising from the foot
  Flow wide, fine;
  explicit Flames(double t) : wide(-t * 2.4), fine(-t * 4.6) {}
  float operator()(const Pixel& p) const { return 0.65f * wide(p.q * 9, p.x * 4) + 0.35f * fine(p.q * 22, p.x * 9 + 7); }
};

// Runs an effect's color function for every LED. Bulbs stay black here, the usermod lights them last.
template <typename F> static void paint(F color) {
  const unsigned n = SEGLEN;
  for (unsigned i = 0; i < n; i++) {
    const Pixel p = pixelAt(i, n);
    SEGMENT.setPixelColor(i, p.bulb ? BLACK : color(p));
  }
}

// The same, for effects that also use the LED's own number i, for example for randomAt(i, 1)
template <typename F> static void paintEach(F color) {
  const unsigned n = SEGLEN;
  for (unsigned i = 0; i < n; i++) {
    const Pixel p = pixelAt(i, n);
    SEGMENT.setPixelColor(i, p.bulb ? BLACK : color(p, i));
  }
}
static uint32_t dim(uint32_t c, float k) { return colorMix(BLACK, c, k); }

// A beam of light from a point (x in half widths, y in heights) at an angle, w = how wide
static float beam(const Pixel& p, float x, float y, float angle, float w) {
  return bell(remainderf(atan2f(p.y - y, (p.x - x) * WIDE) - angle, (float)TWO_PI), w);
}

// Colors of an effect's own, in a list of n: from the first to the last for k = 0-1, or as a loop
struct Rgb { uint8_t r, g, b; };
static uint32_t between(const Rgb& a, const Rgb& b, float k) { return rgb(a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k); }
static uint32_t along(const Rgb* list, int n, float k) {
  k = clamp1(k) * (n - 1);
  const int i = min(n - 2, (int)k);
  return between(list[i], list[i + 1], k - i);
}
static uint32_t around(const Rgb* list, int n, float k) {
  k = (k - floorf(k)) * n;
  const int i = min(n - 1, (int)k);
  return between(list[i], list[(i + 1) % n], smooth(k - i));
}

// The active theme. Its first two colors are WLED's own color 1 and 2 (A and B), so WLED and the remote can change them. The rest is in shared.h

// The whole theme as a loop, h = 0-1 once around. blend = colors melt into each other, otherwise clean bands
static uint32_t themeColor(float h, bool blend = shared.themeSmooth) {
  h = (h - floorf(h)) * shared.themeSize;
  const int i = min((int)h, shared.themeSize - 1), next = (i + 1) % shared.themeSize;
  auto color = [](int n) { return n < 2 ? (uint32_t)SEGCOLOR(n) : shared.moreColors[n - 2]; };
  return colorMix(color(i), color(next), blend ? h - i : smooth((h - i - 0.78f) / 0.22f));
}

// A and B for the two-color effects. On a blended theme with more than two colors they move through it slowly, half a theme apart.
// Otherwise they are its first two colors. Solid, Falling blocks, Glitter, Marbles and Ball pit never move them. The same as pair() in js/colors.js.
static bool colorsMove() { const uint8_t n = SEGMENT.mode; return shared.themeSmooth && shared.themeSize > 2 && n != 9 && n != 8 && n != 132 && n != 137 && n != 140; }
static uint32_t colorA() { return colorsMove() ? themeColor(frac(SEGENV.step / 16000.0 * 0.04)) : (uint32_t)SEGCOLOR(0); }
static uint32_t colorB() { return colorsMove() ? themeColor(frac(SEGENV.step / 16000.0 * 0.04 + 0.5)) : (uint32_t)SEGCOLOR(1); }

// Color number n of the theme, starting over after the last
static uint32_t themeStep(double n) {
  const int i = (int)fmod(floor(n), shared.themeSize);
  return i < 2 ? (uint32_t)SEGCOLOR(i) : shared.moreColors[i - 2];
}
