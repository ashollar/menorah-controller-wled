#include "wled.h"
#include "menorah_page.h" // the homepage, made from its artifact by make_page.py
#include <algorithm>
#include <atomic>
#include <vector>

/*
 * Beams of Light menorah, color model.
 *
 * All menorah code lives here. The only change to WLED itself is the WLED_DISABLE_BUILTIN_FX switch in FX.cpp.
 *
 * Every effect is a normal WLED effect. Its id is the number it has on the homepage. Numbers are never reused,
 * so presets and the remote's list stay right when effects are added or cut.
 *
 * Pixels run in the order of the data lines: nights 1-8, stem, top (10 ft only).
 * Pixel 0 of a line with a flame is the bulb. Effects leave it alone. The usermod draws it last.
 */

struct Section {
  uint8_t  arm;      // 0-8, left to right from the front. 4 = stem
  uint16_t count;    // LEDs, not counting the bulb
  bool     bulb;     // pixel 0 is a flame bulb
  bool     tipFirst; // the strip starts at the flame end
};

struct Model {
  float height, halfWidth, tip, angle; // inches, degrees
  uint8_t sections;
  Section s[10];
};

// Night 1 is at the far right from the front. LED counts are ESTIMATES until the real strips are counted.
static const Model MODELS[] = {
  { 120.0f, 46.0f, 105.0f, 39.5f, 10, {          // 10 ft: two-section stem
    {8,110,true,true}, {7,83,true,true}, {6,55,true,true}, {5,28,true,true},
    {3,28,true,true},  {2,55,true,true}, {1,83,true,true}, {0,110,true,true},
    {4,143,false,false}, {4,18,true,true} } },
  { 72.0f, 27.5f, 61.0f, 39.5f, 9, {             // 6 ft: one-piece stem
    {8,66,true,true}, {7,49,true,true}, {6,33,true,true}, {5,16,true,true},
    {3,16,true,true}, {2,33,true,true}, {1,49,true,true}, {0,66,true,true},
    {4,92,true,true} } },
};
static const uint8_t NIGHT_OF_ARM[9] = {8, 7, 6, 5, 0, 4, 3, 2, 1}; // 0 = shamash

struct Pixel {
  float x;       // -1 left to 1 right
  float y;       // 0 ground to 1 full height
  float q;       // distance the light travels from the foot of the stem, 0-1
  float u;       // how far up its own branch or stem, 0-1
  uint8_t arm;
  bool bulb;
};

static std::vector<Pixel> pixels;
static float armLen[9], armStart[9], armY0[9]; // inches: length, distance from the foot to where it joins, height of the joint
static uint8_t night = 1;                      // 0-8

// Model numbers 0 and 1 are the real menorahs. 2 is a bench setup: one branch, bulb first, any strip length.
constexpr uint8_t ONE_BRANCH = 2;

/*
 * What the Advanced page sets. Sections have fixed numbers, the same as on the homepage:
 * 0-8 = arms from the left, 4 = stem, 9 = top (10 ft only). Data lines run in the order of MODELS: nights 1-8, stem, top.
 */
constexpr uint8_t SECTIONS = 10, PARTS = 21;
constexpr uint16_t LINE_MILLIAMPS = 5000; // by WLED's estimate of 55 mA for an LED at full white. 12 V strips really take much less
constexpr int COUNT_MAX = 600; // LEDs in one section, not counting the bulb
struct Adjust {
  int8_t  shift = 0;       // LEDs the light moves up
  int16_t more = 0;        // LEDs more or fewer than built in
  bool    flip = false;    // the strip runs the other way
  bool    counted = false; // "more" comes from a real count
  bool operator==(const Adjust& b) const { return shift == b.shift && more == b.more && flip == b.flip && counted == b.counted; }
};
static Adjust adjust[SECTIONS];

// Pins in the homepage's order: nights 1-8, stem, top, sunset sensor, 4 buttons, 4 button lights, clock chip (2). -1 = not used.
// Only the first 10 do something so far. The rest are kept for when those parts are in the firmware.
#ifdef CONFIG_IDF_TARGET_ESP32S3
static const char BOARD[] = "nano";
static const int8_t FACTORY_PINS[PARTS] = {5,6,7,8,9,10,17,18,21,38, 1, 2,3,4,13, 47,48,44,43, 11,12};
#else
static const char BOARD[] = "esp32";
static const int8_t FACTORY_PINS[PARTS] = {16,17,18,19,23,25,26,27,13,14, 36, 33,34,35,39, 4,5,32,2, 21,22};
#endif
static int8_t pins[PARTS];

static int sectionOf(const Model& m, int line) { return m.sections == 10 && line == 9 ? 9 : m.s[line].arm; }
static int lineOf(const Model& m, int section) { // -1 = this size doesn't have it
  for (int i = 0; i < m.sections; i++) if (sectionOf(m, i) == section) return i;
  return -1;
}
static int countOf(const Model& m, int line, const Adjust* adj) { return constrain(m.s[line].count + adj[sectionOf(m, line)].more, 1, COUNT_MAX); }

// "8:2:-5:0:1" = section 8, shift 2, 5 LEDs fewer, not flipped, counted. Sections with nothing set are left out
static void readAdjust(const char* text, Adjust* adj) {
  for (int i = 0; i < SECTIONS; i++) adj[i] = Adjust();
  while (*text) {
    long v[5];
    char* end;
    int k = 0;
    for (; k < 5; k++) {
      v[k] = strtol(text, &end, 10);
      if (end == text) return;
      text = *end ? end + 1 : end;
      if (*end != ':') { k++; break; }
    }
    if (k < 5 || v[0] < 0 || v[0] >= SECTIONS) return;
    Adjust& a = adj[v[0]];
    a.shift = constrain(v[1], -20L, 20L);
    a.more = constrain(v[2], -(long)COUNT_MAX, (long)COUNT_MAX);
    a.flip = v[3];
    a.counted = v[4];
  }
}

static String adjustText() {
  String text;
  char part[32];
  for (int i = 0; i < SECTIONS; i++) {
    const Adjust& a = adjust[i];
    if (a == Adjust()) continue;
    snprintf(part, sizeof(part), "%s%d:%d:%d:%d:%d", text.length() ? "," : "", i, a.shift, a.more, a.flip, a.counted);
    text += part;
  }
  return text;
}

// All 21 or nothing: no pin twice, and at least one data line
static bool readPins(const char* text, int8_t* to) {
  int8_t p[PARTS];
  bool lines = false;
  for (int i = 0; i < PARTS; i++) {
    char* end;
    const long v = strtol(text, &end, 10);
    if (end == text || v < -1 || v > 48) return false;
    for (int k = 0; k < i; k++) if (v >= 0 && p[k] == v) return false;
    p[i] = v;
    if (i < SECTIONS && v >= 0) lines = true;
    text = *end ? end + 1 : end;
  }
  if (!lines || *text) return false;
  memcpy(to, p, sizeof(p));
  return true;
}

static String pinsText() {
  String text;
  char part[8];
  for (int i = 0; i < PARTS; i++) { snprintf(part, sizeof(part), "%s%d", i ? "," : "", pins[i]); text += part; }
  return text;
}

// The strip types on the Advanced page, in the page's order. Same signal for the first three, only the power estimate differs
struct StripType { uint8_t type, milliAmps; };
static const StripType STRIPS[] = {
  {TYPE_WS2812_RGB, 55},     // WS2812B, 5 V
  {TYPE_WS2812_RGB, 255},    // WS2815, 12 V. 255 is WLED's sign for its 12 mA an LED
  {TYPE_WS2812_RGB, 54},     // WS2811, 12 V, 3 LEDs work as one
  {TYPE_WS2811_400KHZ, 55},  // WS2811, older slow kind
  {TYPE_SK6812_RGBW, 55},    // SK6812 or WS2814, with a separate white. The white stays off, colors are mixed from the other three
};
constexpr int STRIP_TYPES = sizeof(STRIPS) / sizeof(STRIPS[0]);

static int16_t lineFirst[SECTIONS]; // first pixel of each data line, its bulb if it has one. -1 = no such line, or no pin

static void buildMap(uint8_t model, unsigned total, const Adjust* adj = adjust, std::vector<Pixel>& pixels = ::pixels, int16_t* lineFirst = ::lineFirst) {
  const bool oneBranch = model == ONE_BRANCH;
  const Model& m = MODELS[oneBranch ? 0 : model];
  const Section single = {8, (uint16_t)(total > 1 ? total - 1 : 1), true, true};
  const Section* sections = oneBranch ? &single : m.s;
  const int count = oneBranch ? 1 : m.sections;
  constexpr float foot = 5.0f;
  const float stemTop = m.height - (m.height - m.tip) * 0.62f;
  float *y0 = armY0, *len = armLen, *start = armStart, longest = 0;
  for (int a = 0; a < 9; a++) {
    if (a == 4) { y0[a] = foot; len[a] = stemTop - foot; start[a] = 0; }
    else {
      const float x = fabsf(m.halfWidth * (a - 4) / 4.0f);
      y0[a] = max(foot + 4.0f, m.tip - x / tanf(m.angle * DEG_TO_RAD));
      len[a] = sqrtf(x * x + (m.tip - y0[a]) * (m.tip - y0[a]));
      start[a] = y0[a] - foot;
    }
    longest = max(longest, start[a] + len[a]);
  }
  // the 10 ft stem is two sections: count both, so the top continues where the stem ends
  unsigned onArm[9] = {0}, before[9] = {0};
  Section list[SECTIONS];
  for (int i = 0; i < count; i++) {
    list[i] = sections[i];
    if (!oneBranch) {
      list[i].count = countOf(m, i, adj);
      list[i].tipFirst = sections[i].tipFirst != adj[sectionOf(m, i)].flip;
    }
    onArm[list[i].arm] += list[i].count;
  }

  pixels.clear();
  for (int i = 0; i < SECTIONS; i++) lineFirst[i] = -1;
  for (int i = 0; i < count; i++) {
    const Section& s = list[i];
    const int shift = oneBranch ? 0 : adj[sectionOf(m, i)].shift;
    if (!oneBranch && pins[i] < 0) { before[s.arm] += s.count; continue; } // no pin: nothing to light
    lineFirst[i] = pixels.size();
    const int a = s.arm;
    const float half = m.halfWidth, x1 = (a == 4) ? 0 : half * (a - 4) / 4.0f, y1 = (a == 4) ? stemTop : m.tip;
    if (s.bulb) pixels.push_back({x1 / half, y1 / m.height, (start[a] + len[a]) / longest, 1, (uint8_t)a, true});
    for (unsigned k = 0; k < s.count; k++) {
      const int up = (int)before[a] + (int)(s.tipFirst ? s.count - 1 - k : k) - shift;
      const float u = constrain((up + 0.5f) / onArm[a], 0.0f, 1.0f);
      pixels.push_back({x1 * u / half, (y0[a] + (y1 - y0[a]) * u) / m.height, (start[a] + u * len[a]) / longest, u, (uint8_t)a, false});
    }
    before[a] += s.count;
  }
}

// With any other number of LEDs (a test strip on the bench), the strip acts as one straight stem.
static Pixel pixelAt(unsigned i, unsigned length) {
  if (length == pixels.size()) return pixels[i];
  const float u = (i + 0.5f) / length;
  return {0, u, u, u, 4, false};
}

/////////////////////////
//  shared by effects  //
/////////////////////////

static inline float frac(double v) { return (float)(v - floor(v)); }
static inline float clamp1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// Seconds of effect time. Speed 20% = a third of normal, 50% = normal, 100% = almost double.
// Time is added up frame by frame, so changing the speed never makes the light jump.
// Double, because a float turns choppy after some hours of running.
static double fxTime() {
  const uint16_t now = strip.now;
  if (SEGENV.call == 0) { SEGENV.step = 0; SEGENV.aux0 = now; }
  const uint16_t passed = now - SEGENV.aux0;
  SEGENV.aux0 = now;
  const float k = SEGMENT.speed / 255.0f;
  const float rate = k < 0.5f ? 0.15f * powf(1 / 0.15f, k / 0.5f) : powf(1.85f, (k - 0.5f) / 0.5f);
  SEGENV.step += (uint32_t)(passed * rate * 16.0f + 0.5f); // 1/16 ms
  return SEGENV.step / 16000.0;
}

// Intensity 20% = the least an effect can do, 100% = the most.
static float fxIntensity() {
  const float k = SEGMENT.intensity / 255.0f;
  return k < 0.5f ? max(0.0f, (k - 0.2f) / 0.3f * 0.5f) : k;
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
static inline float hashOf(int n) { return frac(sin(n * 127.1) * 43758.5453); }          // same fixed "random" numbers as the homepage. Slow: per frame only
static inline float squared(float v) { return v * v; }
constexpr float WIDE = 0.39f;                                                            // half width in menorah heights, so circles look round

// Runs an effect's color function for every LED. Bulbs stay black here, the usermod lights them last.
template <typename F> static void paint(F color) {
  const unsigned n = SEGLEN;
  for (unsigned i = 0; i < n; i++) {
    const Pixel p = pixelAt(i, n);
    SEGMENT.setPixelColor(i, p.bulb ? BLACK : color(p));
  }
}

// The active theme. Its first two colors are WLED's own color 1 and 2 (A and B), so WLED and the remote can change them.
static uint32_t moreColors[4];      // colors 3-6
static uint8_t  themeSize = 2;      // 2-6
static bool     themeSmooth = false; // blend from color to color, or clean bands
static bool     rainbow = false;    // no A and B: the colors change by themselves

static uint32_t wheel(double at) {
  const float h = frac(at) * 6;
  auto part = [h](float n) { return 255 * clamp1(fabsf(fmodf(h + n, 6) - 3) - 1); };
  return rgb(part(0), part(4), part(2));
}
static uint32_t colorA() { return rainbow ? wheel(SEGENV.step / 16000.0 * 0.04) : SEGCOLOR(0); }
static uint32_t colorB() { return rainbow ? wheel(SEGENV.step / 16000.0 * 0.04 + 0.5) : SEGCOLOR(1); }

// The whole theme as a loop, h = 0-1 once around
static uint32_t themeColor(float h) {
  if (rainbow) return wheel(h);
  h = frac(h) * themeSize;
  const int i = min((int)h, themeSize - 1), next = (i + 1) % themeSize;
  auto color = [](int n) { return n < 2 ? (uint32_t)SEGCOLOR(n) : moreColors[n - 2]; };
  return colorMix(color(i), color(next), themeSmooth ? smooth(h - i) : smooth((h - i - 0.78f) / 0.22f));
}

// Color number n of the theme, starting over after the last
static uint32_t themeStep(double n) {
  const int i = (int)fmod(floor(n), themeSize);
  return i < 2 ? (uint32_t)SEGCOLOR(i) : moreColors[i - 2];
}

/////////////////////////
//  effects            //
/////////////////////////
// In every effect: A = main color, B = background, t = time, z = intensity 0-1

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

// 1. Points of A race along the arms and stem and bounce off each other with a spark. Intensity adds more.
// Five tracks: 4 matching pairs of arms, tip to tip, and the stem. Equal balls swap speeds when they hit,
// so free paths sorted by position are exact collisions.
static void mode_bumper(void) {
  const double t = fxTime();
  const float z = fxIntensity(), R0 = 2.4f;
  float pos[5][6], hit[5][6], power[5][6];
  int n[5];
  for (int k = 0; k < 5; k++) {
    const float L = k == 4 ? armLen[4] : 2 * armLen[k];
    n[k] = max(2, min((int)(L / 16), 2 + (int)(z * 4 + 0.5f)));
    const float room = L - 2 * R0 * n[k];
    float q[6];
    for (int i = 0; i < n[k]; i++) q[i] = room * zigzag(t * (24 + 40 * hashOf(k * 9 + i + 2)) / (2 * room) + hashOf(k * 5 + i * 3 + 1));
    std::sort(q, q + n[k]);
    for (int i = 0; i < n[k]; i++) {
      pos[k][i] = q[i] + R0 * (2 * i + 1);
      if (i) { hit[k][i] = (q[i] + q[i - 1]) / 2 + 2 * R0 * i; power[k][i] = expf(-(q[i] - q[i - 1]) / 1.6f); }
    }
  }
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const int k = p.arm == 4 ? 4 : min((int)p.arm, 8 - p.arm);
    const float h = p.u * armLen[p.arm], x = p.arm == 4 ? h : p.arm < 4 ? armLen[p.arm] - h : armLen[p.arm] + h;
    uint32_t c = B;
    for (int i = 0; i < n[k]; i++) c = colorMix(c, A, (R0 - fabsf(x - pos[k][i])) / 0.9f + 0.3f);
    for (int i = 1; i < n[k]; i++) if (power[k][i] > 0.05f) c = colorAdd(c, rgb(255, 240, 200, power[k][i] * bell(x - hit[k][i], 3.5f)));
    return c;
  });
}
static const char _data_BUMPER[] PROGMEM = "Bumper lights@!,!;!,!;;1;sx=128,ix=128";

// 2. Lights of A drop down the arms, smack into their partner at the stem and bounce back up, over B.
static void mode_bounce(void) {
  const double t = fxTime() * (0.75f + fxIntensity() * 0.5f);
  float height[5], impact[5];
  for (int k = 0; k < 5; k++) { // a ball kicked up from the joint, bouncing lower each time
    const float first = 2 * sqrtf(2 * (armLen[k] - 3) / 95), keep = 0.78f;
    float total = 0, d = first;
    for (int i = 0; i < 7; i++, d *= keep) total += d;
    float q = (float)fmod(t + k * 1.7, total), e = 1;
    height[k] = impact[k] = 0;
    for (int i = 0; i < 7; i++, e *= keep) {
      d = first * e;
      if (q < d) { const float f = q / d; height[k] = 4 * f * (1 - f) * e * e; impact[k] = expf(-q * 9) * e; break; }
      q -= d;
    }
  }
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const int k = p.arm == 4 ? 4 : min((int)p.arm, 8 - p.arm);
    const float h = p.u * armLen[p.arm], d = fabsf(h - 1.5f - height[k] * (armLen[p.arm] - 3));
    return colorAdd(colorMix(B, A, 3.3f - d), rgb(255, 240, 200, impact[k] * bell(h, 5)));
  });
}
static const char _data_BOUNCE[] PROGMEM = "Bouncing lights@!,!;!,!;;1;sx=128,ix=128";

// 3. The two outer arms are the fork. A light is pulled down the stem, trembles, then snaps up and bursts out of every branch.
static void mode_sling(void) {
  const double time = fxTime();
  const float t = (float)fmod(time, 6), z = fxIntensity();
  const float shake = turn(time * 38), wave = turn(time * 18);
  const float joint = armY0[0] - armY0[4], farthest = armStart[0] + armLen[0], pw = 0.75f + z * 0.5f;
  const uint32_t A = colorA(), B = colorB();
  if (t < 2.75f) {
    const float k = 1 - powf(1 - min(1.0f, t / 2.2f), 2.2f);
    const float ball = joint - (joint - 6) * k + (t > 1.5f ? 0.7f * sinf(shake) * (t - 1.5f) : 0);
    paint([&](const Pixel& p) {
      const float h = p.u * armLen[4];
      float v = 0, w = 0;
      if (p.arm == 0 || p.arm == 8) v = clamp1(0.25f + 0.85f * k) * (1 - 0.18f * k * (0.5f + 0.5f * sinf(p.u * 30 + wave)));
      if (p.arm == 4) {
        if (h > ball && h < joint) v = 0.35f + 0.5f * k;
        v = max(v, edge(3.6f - fabsf(h - ball), 1));
        w = k * 0.35f * bell(h - ball, 1.6f);
      }
      return colorAdd(colorMix(B, A, v), rgb(255, 255, 255, w));
    });
    return;
  }
  const float e = t - 2.75f, front = 6 + 330 * pw * (1 - expf(-e * 1.7f)) / 1.7f * 1.15f, hit = e - 0.52f / pw;
  const float fade = 1.9f * expf(-max(0.0f, e - 0.45f) * 1.1f), empty = 0.5f * expf(-e * 2.2f);
  paint([&](const Pixel& p) {
    const float d = front - (armStart[p.arm] + p.u * armLen[p.arm]);
    float v = d > 0 ? clamp1(fade * expf(-d / (12 + 72 * z))) : d > -3 ? 1 : 0;
    if (hit > 0) v = max(v, clamp1(2.2f * expf(-hit * 1.35f - (1 - p.u) * armLen[p.arm] / (14 + 26 * hit))));
    if ((p.arm == 0 || p.arm == 8) && e < 1.6f) v = max(v, empty * (0.5f + 0.5f * sinf(p.u * 16 - e * 17)));
    return colorAdd(colorMix(B, A, v), rgb(255, 255, 255, front < farthest + 8 ? 0.6f * bell(d - 1.5f, 2.2f) : 0));
  });
}
static const char _data_SLING[] PROGMEM = "Slingshot@!,!;!,!;;1;sx=128,ix=128";

// 5. One big ball of A bounces across a menorah lit in B.
static void mode_ball(void) {
  const double t = fxTime();
  const float bx = 0.34f * (zigzag(t * 0.13) * 2 - 1), by = 0.17f + 0.62f * fabsf(sinf(turn(t * 1.35))), size = 0.1f + fxIntensity() * 0.12f;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(B, A, edge(size - hypotf(p.x * WIDE - bx, p.y - by), 0.02f)); });
}
static const char _data_BALL[] PROGMEM = "Bouncing ball@!,!;!,!;;1;sx=128,ix=128";

// 7. A long stick of A hangs from the top and swings across the branches over B. Intensity makes it thicker.
static void mode_pendulum(void) {
  const double t = fxTime();
  const float w = 0.024f + fxIntensity() * 0.03f;
  float sn[8], cs[8];
  for (int i = 0; i < 8; i++) { const float a = 0.72f * cosf(turn((t - i * 0.035) * 1.7)); sn[i] = sinf(a); cs[i] = cosf(a); } // the stick and 7 fading copies
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float x = p.x * WIDE, y = p.y - 0.985f;
    float v = 0;
    for (int i = 0; i < 8; i++) {
      const float along = x * sn[i] - y * cs[i];
      if (along > -0.03f && along < 0.97f) v = max(v, edge(w - fabsf(x * cs[i] + y * sn[i]), 0.014f) * (i ? 0.45f * (1 - i / 8.0f) : 1));
    }
    return colorMix(B, A, v);
  });
}
static const char _data_PENDULUM[] PROGMEM = "Swinging pendulum@!,!;!,!;;1;sx=128,ix=128";

// 11. A slow, gentle pulse between warm yellow and white. Never goes dark. Fixed colors.
static void mode_golden(void) {
  const float t = turn(fxTime()), depth = 0.2f + 0.5f * fxIntensity();
  paint([&](const Pixel& p) {
    const float w = 0.5f - 0.5f * cosf(t - p.q * 1.1f), k = smooth(w);
    return rgb(255, 160 + 75 * k, 20 + 180 * k, 1 - depth * (1 - w));
  });
}
static const char _data_GOLDEN[] PROGMEM = "Golden glow@!,!;;;1;sx=128,ix=128";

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

// 48. A dreidel in A spins and wobbles over B.
static void mode_dreidel(void) {
  const double t = fxTime();
  const float tilt = 0.16f * sinf(turn(t * 1.1)), cs = cosf(tilt), sn = sinf(tilt), dx = 0.05f * sinf(turn(t * 0.6));
  const float size = 1.05f + fxIntensity() * 0.5f, spin = (float)fmod(t * 1.6, 2);
  const uint32_t A = colorA(), B = colorB(), shade = colorMix(BLACK, A, 0.45f);
  paint([&](const Pixel& p) {
    const float a = p.x * WIDE, b = p.y - 0.6f, x = (a * cs + b * sn - dx) / size, y = (b * cs - a * sn) / size;
    const float w = y > 0.15f ? (y < 0.33f ? 0.035f : 0) : y > -0.1f ? 0.2f : y > -0.33f ? 0.2f * (y + 0.33f) / 0.23f : 0; // handle, body, point
    if (w <= 0) return B;
    const int side = (int)floorf(asinf(constrain(x / w, -1.0f, 1.0f)) / (float)PI * 2 + spin);
    return colorMix(B, (side & 1) ? A : shade, edge(w - fabsf(x), 0.015f));
  });
}
static const char _data_DREIDEL[] PROGMEM = "Spinning dreidel@!,!;!,!;;1;sx=128,ix=128";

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

// 109. The whole menorah is one color, always fading into the next one of the theme. 3 seconds a color. No intensity.
static void mode_colors_fading(void) {
  const double n = fxTime() / 3;
  const uint32_t c = rainbow ? wheel(n / 6) : colorMix(themeStep(n), themeStep(n + 1), smooth(frac(n)));
  paint([&](const Pixel&) { return c; });
}
static const char _data_COLORS_FADING[] PROGMEM = "Colors fading@!;!,!;;1;sx=128";

// 110. The whole menorah is one solid color, then the next one of the theme, all at once. 2 seconds a color. No intensity.
static void mode_colors_steps(void) {
  const double n = fxTime() / 2;
  const uint32_t c = rainbow ? wheel(fmod(floor(n), 6) / 6) : themeStep(n);
  paint([&](const Pixel&) { return c; });
}
static const char _data_COLORS_STEPS[] PROGMEM = "Colors one by one@!;!,!;;1;sx=128";

// 9. Color A everywhere, not moving.
static void mode_solid(void) {
  fxTime();
  const uint32_t A = colorA();
  paint([&](const Pixel&) { return A; });
}
static const char _data_SOLID[] PROGMEM = "Solid color@;!;;1";

struct Effect { uint8_t id; void (*run)(); const char* data; };
// id = the effect's number on the homepage. This order is also My effects on a new menorah.
static const Effect EFFECTS[] = {
  {18, mode_rise, _data_RISE},         {31, mode_arrows, _data_ARROWS},       {1, mode_bumper, _data_BUMPER},
  {2, mode_bounce, _data_BOUNCE},      {7, mode_pendulum, _data_PENDULUM},    {5, mode_ball, _data_BALL},
  {3, mode_sling, _data_SLING},        {19, mode_count, _data_COUNT},         {40, mode_star, _data_STAR},
  {48, mode_dreidel, _data_DREIDEL},   {62, mode_spinrays, _data_SPINRAYS},   {71, mode_bonfire, _data_BONFIRE},
  {97, mode_colors_up, _data_COLORS_UP}, {102, mode_colors_rings, _data_COLORS_RINGS}, {11, mode_golden, _data_GOLDEN},
  {9, mode_solid, _data_SOLID},        {109, mode_colors_fading, _data_COLORS_FADING}, {110, mode_colors_steps, _data_COLORS_STEPS},
};
constexpr uint8_t SOLID = 9;
constexpr uint8_t MAX_NUMBER = 110;    // the highest effect number. Raise it when adding effects
static bool startsInMine(uint8_t number) { return number != SOLID && number < 109; } // the rest wait in All effects
static bool noIntensity(uint8_t number) { return number == 19 || number == 109 || number == 110; }
static uint8_t toNumber(uint8_t mode) { return mode == 0 ? SOLID : mode; } // 0 is WLED's own solid, there until our first effect starts
static bool isEffect(uint8_t number) {
  for (const Effect& e : EFFECTS) if (e.id == number) return true;
  return false;
}

/////////////////////////
//  pop-up page        //
/////////////////////////

/*
 * When a phone or computer joins the menorah's Wi-Fi, it asks a known web address whether there is internet.
 * WLED points every address at the menorah, so the question lands here.
 * First answer: go to /hello, a tiny page that opens fast. That makes the pop-up appear.
 * After its button is pressed: "all is well", so the phone stays on this Wi-Fi.
 */

// one bit per address 4.3.2.x: this phone pressed the button since it joined
static std::atomic<uint32_t> welcomed[8];
static void setWelcomed(uint8_t n, bool yes) {
  if (yes) welcomed[n >> 5] |= 1UL << (n & 31); else welcomed[n >> 5] &= ~(1UL << (n & 31));
}
static bool isWelcomed(uint8_t n) { return welcomed[n >> 5] >> (n & 31) & 1; }

static const char PAGE_HELLO[] PROGMEM =
  "<!DOCTYPE html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'>"
  "<title>Beams of Light</title><style>body{margin:0;min-height:100vh;display:grid;place-content:center;gap:20px;"
  "padding:24px;box-sizing:border-box;text-align:center;background:#03050b;color:#f5f8ff;font:18px/1.4 system-ui,sans-serif}"
  "h1{margin:0;font-size:28px}p{margin:0;color:#adbbdb}a{background:#ffd447;color:#03050b;font-weight:700;"
  "padding:18px 24px;border-radius:14px;text-decoration:none}b{color:#f5f8ff}</style>"
  "<h1>You're connected to the menorah</h1><a href='http://4.3.2.1/open'>Open menorah controls</a>"
  "<p>To come back later, stay on this Wi-Fi and open <b>4.3.2.1</b> in your browser.</p></html>";

static void sendFresh(AsyncWebServerRequest* request, int code, const char* type, const char* body) {
  AsyncWebServerResponse* r = request->beginResponse(code, type, body);
  r->addHeader(F("Cache-Control"), F("no-store"));
  request->send(r);
}

static void goTo(AsyncWebServerRequest* request, const char* url) {
  AsyncWebServerResponse* r = request->beginResponse(302);
  r->addHeader(F("Location"), url);
  r->addHeader(F("Cache-Control"), F("no-store"));
  request->send(r);
}

struct Check { const char* path; int code; const char* type; const char* body; }; // what each system wants to hear
static const char APPLE_OK[] = "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>";
static const Check CHECKS[] = {
  {"/hotspot-detect.html",       200, "text/html",  APPLE_OK},                 // iPhone, iPad, Mac
  {"/library/test/success.html", 200, "text/html",  APPLE_OK},                 // older Apple
  {"/generate_204",              204, "text/plain", ""},                       // Android, Chromebook
  {"/gen_204",                   204, "text/plain", ""},                       // Android backup
  {"/connecttest.txt",           200, "text/plain", "Microsoft Connect Test"}, // Windows 10 and 11
  {"/ncsi.txt",                  200, "text/plain", "Microsoft NCSI"},         // older Windows
  {"/success.txt",               200, "text/plain", "success\n"},              // Firefox
  {"/canonical.html",            200, "text/html",  "<meta http-equiv=\"refresh\" content=\"0;url=https://support.mozilla.org/kb/captive-portal\"/>"}, // Firefox
};

static void setupPortal() {
  for (const Check& c : CHECKS) {
    server.on(c.path, HTTP_GET, [&c](AsyncWebServerRequest* request) {
      if (isWelcomed(request->client()->remoteIP()[3])) sendFresh(request, c.code, c.type, c.body);
      else goTo(request, "http://4.3.2.1/hello");
    });
  }
  server.on("/redirect", HTTP_GET, [](AsyncWebServerRequest* request) { goTo(request, "http://4.3.2.1/hello"); }); // Windows opens this one itself
  server.on("/hello", HTTP_GET, [](AsyncWebServerRequest* request) { sendFresh(request, 200, "text/html", PAGE_HELLO); });
  server.on("/open", HTTP_GET, [](AsyncWebServerRequest* request) {
    setWelcomed(request->client()->remoteIP()[3], true);
    goTo(request, "http://4.3.2.1/");
  });
  // a phone that joins again gets the pop-up again
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) { setWelcomed(info.wifi_ap_staipassigned.ip.addr >> 24, false); },
               ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED);
}

/////////////////////////
//  remote             //
/////////////////////////

/*
 * The remote sends each press by ESP-NOW. Every remote works: no pairing.
 * Messages arrive on the Wi-Fi task, so they're only noted here. The usermod's loop acts on them.
 * http://4.3.2.1/remote lists the last presses, to learn the codes of a new remote.
 */
enum RemoteButton : uint8_t { B_ON = 1, B_OFF = 2, B_MOON = 3, B_DOWN = 8, B_UP = 9, B_S1 = 16, B_S2, B_S3, B_S4, B_S5, B_S6, B_S7 };

struct Press { uint8_t from[6]; uint8_t len; uint8_t raw[16]; uint8_t code; bool known; uint32_t at; };
constexpr uint8_t KEEP = 32;       // presses remembered for the log. A power of 2
static Press presses[KEEP];        // newest at (pressCount - 1) % KEEP
static uint32_t pressCount = 0;
static uint8_t waiting[8];         // button codes the loop has not handled yet
static uint8_t waitingIn = 0, waitingOut = 0;
static portMUX_TYPE pressLock = portMUX_INITIALIZER_UNLOCKED;

static const char* buttonName(uint8_t code) {
  switch (code) {
    case B_ON: return "ON";   case B_OFF: return "OFF"; case B_MOON: return "Moon"; case B_DOWN: return "Small sun"; case B_UP: return "Large sun";
    case B_S1: return "S1";   case B_S2: return "S2";   case B_S3: return "S3";     case B_S4: return "S4";
    case B_S5: return "S5";   case B_S6: return "S6";   case B_S7: return "S7";
    default: return "?";
  }
}

// true = this was a remote and WLED's own remote code should skip it
static bool remoteMessage(const uint8_t* from, const uint8_t* data, uint8_t len) {
  const bool remote = len == 13 && (data[0] == 0x91 || data[0] == 0x81 || data[0] == 0x80); // WiZmote format, 13 bytes
  bool repeat = false;
  portENTER_CRITICAL(&pressLock);
  // one press is sent many times with the same count (bytes 1-4). Look back a few, in case two remotes are used at once
  for (uint32_t i = 0; i < min(pressCount, (uint32_t)4) && !repeat; i++) {
    const Press& p = presses[(pressCount - 1 - i) % KEEP];
    repeat = p.len == len && !memcmp(p.from, from, 6) && !memcmp(p.raw, data, min((int)len, remote ? 7 : 16));
  }
  if (!repeat) {
    Press& p = presses[pressCount % KEEP];
    memcpy(p.from, from, 6);
    memset(p.raw, 0, sizeof(p.raw));
    memcpy(p.raw, data, min((int)len, 16));
    p.len = len; p.code = remote ? data[6] : 0; p.known = remote; p.at = millis();
    pressCount++;
    if (remote && (uint8_t)(waitingIn - waitingOut) < 8) waiting[waitingIn++ & 7] = p.code;
  }
  portEXIT_CRITICAL(&pressLock);
  return remote;
}

static int nextPress() { // -1 = none
  int code = -1;
  portENTER_CRITICAL(&pressLock);
  if (waitingIn != waitingOut) code = waiting[waitingOut++ & 7];
  portEXIT_CRITICAL(&pressLock);
  return code;
}

static void sendRemotePage(AsyncWebServerRequest* request) {
  Press copy[8];
  portENTER_CRITICAL(&pressLock);
  const uint32_t n = pressCount;
  for (uint32_t i = 0; i < min(n, (uint32_t)8); i++) copy[i] = presses[(n - 1 - i) % KEEP];
  portEXIT_CRITICAL(&pressLock);
  String page = F("<!DOCTYPE html><meta charset=utf-8><meta name=viewport content='width=device-width'><meta http-equiv=refresh content=1>"
    "<title>Remote test</title><style>body{background:#03050b;color:#f5f8ff;font:18px/1.5 system-ui,sans-serif;padding:16px}"
    "td{padding:6px 14px 6px 0}small{color:#adbbdb}</style><h1>Remote test</h1><p>Press each button. The newest is on top.</p><table>");
  char line[200];
  for (uint32_t i = 0; i < min(n, (uint32_t)8); i++) {
    const Press& p = copy[i];
    char raw[50] = "";
    for (int k = 0; k < min((int)p.len, 16); k++) snprintf(raw + k * 3, 4, "%02x ", p.raw[k]);
    if (p.known) snprintf(line, sizeof(line), "<tr><td>%lu<td><b>%s</b><td>code %u<td><small>%s</small>", (unsigned long)(n - i), buttonName(p.code), p.code, raw);
    else snprintf(line, sizeof(line), "<tr><td>%lu<td>Unknown message<td>%u bytes<td><small>%s</small>", (unsigned long)(n - i), p.len, raw);
    page += line;
  }
  page += n ? F("</table>") : F("</table><p>Nothing heard yet. If the remote was asleep, hold a button for a second.</p>");
  sendFresh(request, 200, "text/html", page.c_str());
}

// For the log on the homepage: the presses after number "after", oldest first.
// Each one: how many ms ago, button code (-1 = not a remote we know), the end of the remote's address, the raw message
static void sendLog(AsyncWebServerRequest* request) {
  const uint32_t after = request->hasArg("after") ? strtoul(request->arg("after").c_str(), nullptr, 10) : 0;
  portENTER_CRITICAL(&pressLock);
  const uint32_t n = pressCount;
  portEXIT_CRITICAL(&pressLock);
  uint32_t i = n > KEEP ? n - KEEP : 0;
  if (after <= n) i = max(i, after); // more than n: the menorah restarted since, so send everything
  char part[100];
  snprintf(part, sizeof(part), "{\"n\":%lu,\"p\":[", (unsigned long)n);
  String text = part;
  for (bool first = true; i < n; i++, first = false) {
    portENTER_CRITICAL(&pressLock);
    const Press p = presses[i % KEEP];
    portEXIT_CRITICAL(&pressLock);
    char raw[33] = "";
    for (int k = 0; k < min((int)p.len, 16); k++) snprintf(raw + k * 2, 3, "%02x", p.raw[k]);
    snprintf(part, sizeof(part), "%s[%lu,%d,\"%02x%02x%02x\",\"%s\"]", first ? "" : ",", (unsigned long)(millis() - p.at),
             p.known ? p.code : -1, p.from[3], p.from[4], p.from[5], raw);
    text += part;
  }
  text += "]}";
  sendFresh(request, 200, "application/json", text.c_str());
}

/////////////////////////
//  count LEDs         //
/////////////////////////

/*
 * The tools on the Advanced page light the real strips, whatever the lights were doing. Settings are not touched.
 * POST /tool  s=8&n=20    Count LEDs: the first 20 of section 8
 *             t=12        Self-test, step 12. 0-8 = one bulb, then 4 steps for each arm: red, green, blue, white
 *             s=8&v=...   Line up the lights: a level line on the whole menorah, section 8 in yellow. v = the settings being tried, see readAdjust
 *             nothing     stop
 * The page repeats this every 2 seconds. If it goes quiet, the menorah goes back to normal by itself.
 * While counting or lining up, the section's line is made longer than its set length, so a longer strip works too. That is never saved.
 */
constexpr uint32_t TOOL_TIMEOUT = 10000;
constexpr int TEST_STEPS = 9 + 9 * 4;
enum ToolKind : uint8_t { NO_TOOL, COUNT, TEST, LINE_UP };
struct Tool { uint8_t kind = NO_TOOL; int8_t section = 0; uint16_t n = 0; uint32_t at = 0; };
static Tool toolAsked;                  // set by the request, carried out by the loop
static Adjust triedAsked[SECTIONS];     // for LINE_UP
static volatile bool triedNew = false;
static volatile bool oneStrip = true;   // on the bench: one strip that isn't a whole menorah
static volatile bool bulbFirst = false; // that strip starts with a bulb

/////////////////////////
//  homepage           //
/////////////////////////

/*
 * http://4.3.2.1/          our homepage. http://4.3.2.1/?wled is WLED's own page, for testing
 * GET  /menorah            how everything is set now. The page asks for it a few times a second
 * POST /menorah            changes, only the ones that are sent: on, bri 0-5, night 0-8, fx, sx, ix, mine, c, rb, sm
 * GET  /log?after=N        remote presses after number N. "lg" in /menorah is the newest number
 * POST /tool               self-test, Count LEDs and Line up the lights, see above
 * The Advanced page's own settings go through /menorah too: ft 6 or 10, cal, pins, co = color order 0-5, st = strip type 0-4, reset=1
 * Requests arrive on another task, so changes are noted here and the usermod's loop carries them out.
 */
constexpr uint8_t MAX_MINE = 20;

struct Change {
  int8_t   on = -1, level = -1, night = -1, rainbow = -1, smooth = -1;
  int16_t  effect = -1, speed = -1, intensity = -1;
  uint8_t  mineCount = 0, mine[MAX_MINE];
  uint8_t  colorCount = 0;
  uint32_t color[6];
  int8_t   model = -1, order = -1, strip = -1;
  bool     hasAdjust = false, hasPins = false, reset = false;
  Adjust   adjust[SECTIONS];
  int8_t   pins[PARTS];
};
static Change change;
static volatile bool changeWaiting = false;

static int numberIn(AsyncWebServerRequest* request, const char* name, int low, int high) { // -1 = not sent, or not valid
  if (!request->hasArg(name)) return -1;
  const int v = atoi(request->arg(name).c_str());
  return v < low || v > high ? -1 : v;
}

// "ff0000,00ff00" to colors
static uint8_t readColors(const char* text, uint32_t* color) {
  uint8_t n = 0;
  while (*text && n < 6) {
    char* end;
    const uint32_t c = strtoul(text, &end, 16);
    if (end == text) break;
    color[n++] = c & 0xFFFFFF;
    text = *end ? end + 1 : end;
  }
  return n;
}

// "18,31,1" to effect numbers, skipping any that this version doesn't have, and repeats
static uint8_t readMine(const char* text, uint8_t* mine) {
  uint8_t n = 0;
  while (*text && n < MAX_MINE) {
    char* end;
    const long v = strtol(text, &end, 10);
    if (end == text) break;
    bool ok = v > 0 && v <= MAX_NUMBER && isEffect(v);
    for (int i = 0; i < n; i++) if (mine[i] == v) ok = false;
    if (ok) mine[n++] = v;
    text = *end ? end + 1 : end;
  }
  return n;
}

static void receiveChange(AsyncWebServerRequest* request) {
  Change c;
  portENTER_CRITICAL(&pressLock);
  if (changeWaiting) c = change; // the loop hasn't got to the last one yet: add to it
  portEXIT_CRITICAL(&pressLock);
  int v;
  if ((v = numberIn(request, "on", 0, 1)) >= 0) c.on = v;
  if ((v = numberIn(request, "bri", 0, 5)) >= 0) c.level = v;
  if ((v = numberIn(request, "night", 0, 8)) >= 0) c.night = v;
  if ((v = numberIn(request, "rb", 0, 1)) >= 0) c.rainbow = v;
  if ((v = numberIn(request, "sm", 0, 1)) >= 0) c.smooth = v;
  if ((v = numberIn(request, "fx", 1, MAX_NUMBER)) >= 0 && isEffect(v)) c.effect = v;
  if ((v = numberIn(request, "sx", 0, 255)) >= 0) c.speed = v;
  if ((v = numberIn(request, "ix", 0, 255)) >= 0) c.intensity = v;
  if (request->hasArg("mine")) { const uint8_t n = readMine(request->arg("mine").c_str(), c.mine); if (n) c.mineCount = n; }
  if (request->hasArg("c")) { const uint8_t n = readColors(request->arg("c").c_str(), c.color); if (n >= 2) c.colorCount = n; }
  if (request->hasArg("reset")) { c = Change(); c.reset = true; } // whatever was sent before it doesn't matter anymore
  if ((v = numberIn(request, "ft", 6, 10)) >= 0) c.model = v == 6;
  if ((v = numberIn(request, "co", 0, 5)) >= 0) c.order = v;
  if ((v = numberIn(request, "st", 0, STRIP_TYPES - 1)) >= 0) c.strip = v;
  if (request->hasArg("cal")) { readAdjust(request->arg("cal").c_str(), c.adjust); c.hasAdjust = true; }
  if (request->hasArg("pins") && readPins(request->arg("pins").c_str(), c.pins)) c.hasPins = true;
  portENTER_CRITICAL(&pressLock);
  change = c;
  changeWaiting = true;
  portEXIT_CRITICAL(&pressLock);
  sendFresh(request, 200, "text/plain", "ok");
}

static void receiveTool(AsyncWebServerRequest* request) {
  Tool t;
  Adjust tried[SECTIONS];
  const int step = numberIn(request, "t", 0, TEST_STEPS - 1), section = numberIn(request, "s", 0, SECTIONS - 1);
  if (step >= 0) { t.kind = TEST; t.n = step; }
  else if (section >= 0) {
    t.kind = request->hasArg("v") ? LINE_UP : COUNT;
    t.section = section;
    t.n = max(0, numberIn(request, "n", 0, COUNT_MAX));
    if (t.kind == LINE_UP) readAdjust(request->arg("v").c_str(), tried);
  }
  t.at = millis();
  portENTER_CRITICAL(&pressLock);
  toolAsked = t;
  if (t.kind == LINE_UP) { for (int i = 0; i < SECTIONS; i++) triedAsked[i] = tried[i]; triedNew = true; }
  portEXIT_CRITICAL(&pressLock);
  char text[24];
  snprintf(text, sizeof(text), "{\"one\":%d,\"bulb\":%d}", oneStrip, bulbFirst); // so the page can say where counting starts
  sendFresh(request, 200, "application/json", text);
}

static void sendHomepage(AsyncWebServerRequest* request) {
  AsyncWebServerResponse* r = request->beginResponse_P(200, "text/html", PAGE_MENORAH, PAGE_MENORAH_LENGTH);
  r->addHeader(F("Content-Encoding"), F("gzip"));
  r->addHeader(F("Cache-Control"), F("no-store"));
  request->send(r);
}

/////////////////////////
//  usermod            //
/////////////////////////

class MenorahUsermod : public Usermod {
  uint8_t  model = 0;          // 0 = 10 ft, 1 = 6 ft, 2 = one branch on the bench
  uint8_t  level = 5;          // branch brightness, 0-5 = 0-100%. The bulbs are never dimmed by it
  uint8_t  effect = 18;        // the last one used, for after a power loss
  uint32_t savedColor[6] = {0x0028FF, 0xFFFFFF}; // the theme from before a power loss
  uint8_t  mine[MAX_MINE];     // My effects, what S3 and S4 step through
  uint8_t  mineCount = 0;
  uint8_t  tune[MAX_NUMBER + 1][2];       // speed and intensity, remembered for each effect until power off
  bool     started = false;
  volatile bool rebuild = false;
  uint32_t saveAt = 0;         // 0 = nothing to save
  uint32_t showNightUntil = 0; // a test strip has no bulbs, so it shows the night on its first LEDs for a moment

  bool     pinsRead = false;   // pins came from the saved settings
  bool     laidOut = false;    // the data lines were checked after the start
  uint8_t  order = 0;          // color order of the strips, WLED's numbers
  int8_t   stripType = 0;      // which of STRIPS, -1 = something else was picked in WLED's own settings
  uint16_t badLines = 0;       // sections whose data line could not start, one bit each

  Tool     tool;               // what is lit now
  std::vector<Pixel> tried;    // LINE_UP: the map with the settings being tried
  int16_t  triedFirst[SECTIONS];
  unsigned countFrom = 0;      // the first LED it counts
  int      countLine = -1;     // the data line that is made longer now
  bool     wasOff = false;     // lights were off before counting
  std::vector<BusConfig> lines; // the data lines as they are set, to go back to

  static constexpr uint32_t BASIC[9] = {0xFFFFFF, 0x0028FF, 0xFF0000, 0x00DC28, 0xFF5000, 0xFFB400, 0x8C00FF, 0xFF146E, 0x000000};

  bool bench() const { return strip.getLengthTotal() != pixels.size(); }

  void changed() {
    stateChanged = true;
    stateUpdated(CALL_MODE_BUTTON);
    saveAt = millis() + 5000; // saves once the pressing stops, to spare the memory chip
    if (!saveAt) saveAt = 1;
  }

  bool toolOn() const { return tool.kind != NO_TOOL; }

  // Gives every section its own data line in WLED: pin, start and length. The strip type stays as it is without newStrip, the color order always.
  // The first lines use the outputs WLED normally uses (4 on the Nano), the rest go out together through a second method.
  // WLED starts them again and saves them at the end of this loop. false = they already were like this.
  bool layLines(int newStrip = -1) {
    const Bus* now = BusManager::getBus(0);
    if (model >= ONE_BRANCH || !now) return false;
    const Model& m = MODELS[model];
    std::vector<BusConfig> want;
    // WLED starts with one 850 mA limit for everything, and counts 1 mA for every LED even when dark: with 10 lines nothing would be left to shine with.
    // So each line gets a limit of its own. It can be changed at /?wled, and is kept
    const bool firstTime = BusManager::getNumBusses() < 2;
    const uint16_t limit = firstTime ? LINE_MILLIAMPS : now->getMaxCurrent();
    const uint8_t type = newStrip < 0 ? now->getType() | (now->isOffRefreshRequired() << 7) : STRIPS[newStrip].type;
    const uint8_t milliAmps = newStrip < 0 ? now->getLEDCurrent() : STRIPS[newStrip].milliAmps;
    unsigned at = 0;
    bool same = newStrip < 0;
    for (int i = 0; i < m.sections; i++) {
      if (pins[i] < 0) continue;
      const unsigned k = want.size(), length = countOf(m, i, adjust) + m.s[i].bulb;
      uint8_t p[OUTPUT_MAX_PINS] = {(uint8_t)pins[i], 255, 255, 255, 255};
      want.emplace_back(type, p, at, length, now->getColorOrder(), false, 0, now->getAutoWhiteMode(),
                        now->getFrequency(), milliAmps, limit, k < WLED_MAX_RMT_CHANNELS ? 0 : 1);
      const Bus* bus = BusManager::getBus(k);
      uint8_t q[OUTPUT_MAX_PINS] = {255, 255, 255, 255, 255};
      if (bus) bus->getPins(q);
      if (!bus || q[0] != p[0] || bus->getStart() != at || bus->getLength() != length || bus->isReversed()) same = false;
      at += length;
    }
    if (same && want.size() == BusManager::getNumBusses()) return false;
    if (firstTime) BusManager::setMilliampsMax(0); // 0 = a limit for each line
    busConfigs = want;
    doInitBusses = true;
    return true;
  }

  void checkLines() {
    const Bus* first = BusManager::getBus(0);
    if (first) {
      order = min((int)(first->getColorOrder() & 15), 5);
      stripType = -1;
      for (int i = 0; i < STRIP_TYPES; i++) if (first->getType() == STRIPS[i].type && first->getLEDCurrent() == STRIPS[i].milliAmps) stripType = i;
    }
    uint16_t bad = 0;
    if (!oneStrip && BusManager::getNumBusses() > 1) {
      const Model& m = MODELS[model];
      for (int i = 0, k = 0; i < m.sections; i++) if (pins[i] >= 0) {
        const Bus* bus = BusManager::getBus(k++);
        if (!bus || !bus->isOk()) bad |= 1 << sectionOf(m, i);
      }
    }
    badLines = bad;
  }

  // Everything back to new, except the menorah size, and the strips' type and color order
  void resetAll() {
    night = 1;
    level = 5;
    themeSmooth = false;
    const uint32_t start[2] = {0x0028FF, 0xFFFFFF};
    useColors(start, 2);
    memset(tune, 128, sizeof(tune));
    mineCount = 0;
    for (const Effect& e : EFFECTS) if (startsInMine(e.id)) mine[mineCount++] = e.id;
    show(18);
    for (Adjust& a : adjust) a = Adjust();
    memcpy(pins, FACTORY_PINS, sizeof(pins));
    turn(true);
  }

  // Starts the data lines again with one of them long enough to count on. -1 = all as they are set.
  // This goes around WLED's settings on purpose, so nothing of it is saved.
  void stretch(int line) {
    if (line == countLine) return;
    countLine = line;
    busConfigs = lines;
    unsigned moved = 0;
    for (int i = 0; i < (int)busConfigs.size(); i++) {
      busConfigs[i].start += moved;
      if (i != line) continue;
      const unsigned room = busConfigs[i].count + COUNT_MAX + 1;
      moved = room - busConfigs[i].count;
      busConfigs[i].count = room;
    }
    strip.finalizeInit();
    BusManager::setBrightness(scaledBri(bri));
  }

  void startTool() {
    lines.clear();
    for (size_t i = 0; i < BusManager::getNumBusses(); i++) {
      const Bus* bus = BusManager::getBus(i);
      if (!bus) break;
      uint8_t pins[OUTPUT_MAX_PINS] = {255, 255, 255, 255, 255};
      bus->getPins(pins);
      lines.emplace_back(bus->getType() | (bus->isOffRefreshRequired() << 7), pins, bus->getStart(), bus->getLength(), bus->getColorOrder(),
                         bus->isReversed(), bus->skippedLeds(), bus->getAutoWhiteMode(), bus->getFrequency(), bus->getLEDCurrent(),
                         bus->getMaxCurrent(), bus->getDriverType(), bus->getCustomText());
    }
    wasOff = bri == 0;
    turn(true);
  }

  // Finds the section's data line and its first LED after the bulb, and makes that line longer
  void aim(uint8_t section) {
    int line = 0;
    countFrom = bulbFirst;
    if (!oneStrip) {
      const int k = ::lineOf(MODELS[model], section);
      if (k < 0 || lineFirst[k] < 0) { countFrom = 0xFFFF; stretch(-1); return; } // no such line: nothing to light
      countFrom = lineFirst[k] + MODELS[model].s[k].bulb;
      for (int i = 0; i < (int)lines.size(); i++) if (lineFirst[k] >= (int)lines[i].start) line = i;
    }
    stretch(line);
  }

  void endTool() {
    if (!toolOn()) return;
    stretch(-1);
    tool = Tool();
    if (wasOff) turn(false);
  }

  void runTool() {
    Tool t;
    Adjust now[SECTIONS];
    bool fresh = false;
    portENTER_CRITICAL(&pressLock);
    if (toolAsked.kind && millis() - toolAsked.at > TOOL_TIMEOUT) toolAsked = Tool(); // the page is gone
    t = toolAsked;
    if (t.kind == LINE_UP && (triedNew || tool.kind != LINE_UP)) { fresh = true; triedNew = false; for (int i = 0; i < SECTIONS; i++) now[i] = triedAsked[i]; }
    portEXIT_CRITICAL(&pressLock);
    if (fresh) buildMap(model < ONE_BRANCH ? model : 0, 0, now, tried, triedFirst);
    if (t.kind == tool.kind && t.section == tool.section) { tool.n = t.n; return; }
    if (!t.kind) endTool();
    else {
      if (!toolOn()) startTool();
      if (t.kind == TEST) stretch(-1); else aim(t.section);
      tool = t;
    }
    stateChanged = true;
    stateUpdated(CALL_MODE_BUTTON);
  }

  void drawTool() {
    const unsigned n = strip.getLengthTotal();
    const uint32_t white = RGBW32(255, 255, 255, 0);
    if (tool.kind == COUNT) { // only the counted LEDs: the last one red, every 10th blue, the others a soft white
      for (unsigned i = 0; i < n; i++) {
        const unsigned k = i < countFrom ? 0 : i - countFrom + 1;
        strip.setPixelColor(i, k == 0 || k > tool.n ? BLACK : k == tool.n ? RGBW32(255, 0, 0, 0) : k % 10 ? RGBW32(110, 110, 110, 0) : RGBW32(0, 60, 255, 0));
      }
      return;
    }
    if (tool.kind == TEST) { // one bulb, or one arm in one color. A test strip on the bench stands in for every arm
      const uint32_t color[4] = {RGBW32(255, 0, 0, 0), RGBW32(0, 255, 0, 0), RGBW32(0, 0, 255, 0), white};
      const bool bulbs = tool.n < 9;
      const int arm = bulbs ? tool.n : (tool.n - 9) / 4;
      for (unsigned i = 0; i < n; i++) {
        const bool bulb = oneStrip ? bulbFirst && i == 0 : pixels[i].bulb, mine = oneStrip || pixels[i].arm == arm;
        strip.setPixelColor(i, !mine || bulb != bulbs ? BLACK : bulbs ? white : color[(tool.n - 9) % 4]);
      }
      return;
    }
    for (unsigned i = 0; i < n; i++) strip.setPixelColor(i, BLACK);
    const Model& m = MODELS[model < ONE_BRANCH ? model : 0];
    const float level = (96.5f + 4 * sinf((float)fmod(millis() / 1100.0, TWO_PI))) / 120;
    // the line in hand is longer now, so the lines after it moved
    const unsigned longEnd = countLine < 0 ? n : lines[countLine].start + lines[countLine].count, moved = countLine < 0 ? 0 : COUNT_MAX + 1;
    for (int k = 0; k < m.sections; k++) {
      if (triedFirst[k] < 0) continue;
      const bool mine = sectionOf(m, k) == tool.section;
      if (!mine && oneStrip) continue;
      const int length = countOf(m, k, adjust) + m.s[k].bulb; // what is really connected to the other lines
      for (int i = m.s[k].bulb; triedFirst[k] + i < (int)tried.size() && (k == m.sections - 1 || !nextStarts(k, triedFirst[k] + i)); i++) {
        if (!mine && i >= length) break;
        unsigned at = mine ? countFrom + i - m.s[k].bulb : lineFirst[k] + i;
        if (!mine && at >= longEnd) at += moved;
        if (at >= n) break;
        const bool on = fabsf(tried[triedFirst[k] + i].y - level) < 1 / 60.0f;
        strip.setPixelColor(at, mine ? (on ? RGBW32(255, 200, 0, 0) : RGBW32(60, 42, 0, 0)) : on ? white : BLACK);
      }
    }
  }

  bool nextStarts(int k, int pixel) const {
    for (int i = k + 1; i < SECTIONS; i++) if (triedFirst[i] >= 0) return pixel >= triedFirst[i];
    return false;
  }

  void turn(bool on) { if (on != (bri > 0)) toggleOnOff(); }

  void show(uint8_t number) {
    Segment& seg = strip.getMainSegment();
    seg.setMode(number);
    seg.speed = tune[number][0];
    seg.intensity = tune[number][1];
  }

  void stepEffect(int by) {
    const uint8_t now = toNumber(strip.getMainSegment().mode);
    int k = -1;
    for (int i = 0; i < mineCount; i++) if (mine[i] == now) k = i;
    show(mine[k < 0 ? (by > 0 ? 0 : mineCount - 1) : (k + by + mineCount) % mineCount]);
    turn(true);
  }

  void useColors(const uint32_t* color, uint8_t n) {
    Segment& seg = strip.getMainSegment();
    seg.setColor(0, color[0]);
    seg.setColor(1, color[1]);
    for (int i = 2; i < n; i++) moreColors[i - 2] = color[i];
    themeSize = n;
    rainbow = false;
  }

  // A and B are never the same color
  void stepColor(uint8_t slot) {
    if (rainbow) { const uint32_t start[2] = {0xFFFFFF, 0x0028FF}; useColors(start, 2); return; } // out of Rainbow, starting from white and blue
    Segment& seg = strip.getMainSegment();
    int k = -1;
    for (int i = 0; i < 9; i++) if (BASIC[i] == (seg.colors[slot] & 0xFFFFFF)) k = i;
    do k = (k + 1) % 9; while (BASIC[k] == (seg.colors[1 - slot] & 0xFFFFFF));
    seg.setColor(slot, BASIC[k]);
  }

  // 20, 40, 60, 80, 100%. by = 1 or -1 stops at the ends, 0 goes around: after 100 comes 20
  void stepTune(int which, int by) {
    Segment& seg = strip.getMainSegment();
    const uint8_t number = toNumber(seg.mode);
    if (number > MAX_NUMBER || number == SOLID || (which == 1 && noIntensity(number))) return; // Solid has neither
    uint8_t& v = tune[number][which];
    const int step = by < 0 ? max(1, (int)ceilf(v / 51.0f - 0.02f) - 1) : (int)(v / 51.0f + 0.02f) + 1;
    v = (step > 5 ? (by ? 5 : 1) : step) * 51;
    if (which) seg.intensity = v; else seg.speed = v;
  }

  void press(uint8_t code) {
    switch (code) {
      case B_ON: case 100:   turn(true); break;
      case B_OFF: case 101:  turn(false); break;
      case B_UP: case 102:   if (level < 5) level++; break;
      case B_DOWN: case 103: if (level > 0) level--; break;
      case B_MOON: night = (night + 1) % 9; showNightUntil = millis() + 2000; break;
      case B_S1: stepColor(0); break;
      case B_S2: stepColor(1); break;
      case B_S3: stepEffect(-1); break;
      case B_S4: stepEffect(1); break;
      case B_S5: stepTune(0, 1); break;
      case B_S6: stepTune(1, 0); break;
      case B_S7: stepTune(0, -1); break;
      default: return;
    }
    changed();
  }

  void apply(const Change& c) {
    const bool setup = c.reset || c.model >= 0 || c.strip >= 0 || c.hasAdjust || c.hasPins;
    if (setup) endTool(); // it starts again by itself, on the new lines
    if (c.reset) resetAll();
    if (c.model >= 0 && c.model != model) { model = c.model; for (Adjust& a : adjust) a = Adjust(); } // calibration belongs to one size
    if (c.hasAdjust) for (int i = 0; i < SECTIONS; i++) adjust[i] = c.adjust[i];
    if (c.hasPins) memcpy(pins, c.pins, sizeof(pins));
    if (c.order >= 0) {
      for (size_t i = 0; i < BusManager::getNumBusses(); i++) BusManager::getBus(i)->setColorOrder(c.order);
      for (BusConfig& line : lines) line.colorOrder = c.order; // for when a tool ends
    }
    if (setup) { layLines(c.strip); rebuild = true; }
    if (c.colorCount) useColors(c.color, c.colorCount);
    if (c.rainbow >= 0) rainbow = c.rainbow;
    if (c.smooth >= 0) themeSmooth = c.smooth;
    if (c.mineCount) { memcpy(mine, c.mine, sizeof(mine)); mineCount = c.mineCount; }
    if (c.effect >= 0) show(c.effect);
    Segment& seg = strip.getMainSegment();
    const uint8_t number = min((int)toNumber(seg.mode), (int)MAX_NUMBER);
    if (c.speed >= 0) seg.speed = tune[number][0] = c.speed;
    if (c.intensity >= 0) seg.intensity = tune[number][1] = c.intensity;
    if (c.level >= 0) level = c.level;
    if (c.night >= 0) { night = c.night; showNightUntil = millis() + 2000; }
    if (c.on >= 0) { if (toolOn()) wasOff = !c.on; else turn(c.on); } // while counting: for afterwards
    changed();
  }

  String colorText() const {
    const Segment& seg = strip.getMainSegment();
    String text;
    char hex[9];
    for (int i = 0; i < themeSize; i++) {
      const uint32_t c = started ? (i < 2 ? seg.colors[i] : moreColors[i - 2]) : savedColor[i];
      snprintf(hex, sizeof(hex), "%s%06x", i ? "," : "", (unsigned)(c & 0xFFFFFF));
      text += hex;
    }
    return text;
  }

  String mineText() const {
    String text;
    char number[6];
    for (int i = 0; i < mineCount; i++) { snprintf(number, sizeof(number), "%s%u", i ? "," : "", mine[i]); text += number; }
    return text;
  }

  void sendState(AsyncWebServerRequest* request) const {
    const Segment& seg = strip.getMainSegment();
    char part[160];
    snprintf(part, sizeof(part), "{\"on\":%d,\"bri\":%u,\"night\":%u,\"fx\":%u,\"sx\":%u,\"ix\":%u,\"rb\":%d,\"sm\":%d,\"lg\":%lu,\"c\":\"",
             toolOn() ? !wasOff : bri > 0, level, night, toNumber(seg.mode), seg.speed, seg.intensity, rainbow, themeSmooth, (unsigned long)pressCount);
    String text = part;
    text += colorText();
    text += "\",\"mine\":\"";
    text += mineText();
    text += "\",\"cal\":\"";
    text += adjustText();
    text += "\",\"pins\":\"";
    text += pinsText();
    snprintf(part, sizeof(part), "\",\"ft\":%d,\"co\":%u,\"st\":%d,\"board\":\"%s\",\"bad\":%u,\"one\":%d}", model == 1 ? 6 : 10, order, stripType, BOARD, badLines, oneStrip);
    text += part;
    sendFresh(request, 200, "application/json", text.c_str());
  }

public:
  void setup() override {
    if (!pinsRead) memcpy(pins, FACTORY_PINS, sizeof(pins));
    memset(tune, 128, sizeof(tune));
    if (!mineCount) for (const Effect& e : EFFECTS) if (startsInMine(e.id)) mine[mineCount++] = e.id;
    buildMap(model, strip.getLengthTotal());
    rebuild = false;
    // each menorah gets its own Wi-Fi name: "Menorah-" and the last 6 characters of the board's number
    if (strcmp_P(apSSID, PSTR(WLED_AP_SSID)) == 0) snprintf_P(apSSID, 33, PSTR(WLED_AP_SSID "-%s"), escapedMac.c_str() + 6);
    apBehavior = AP_BEHAVIOR_ALWAYS; // the menorah's own Wi-Fi never turns off
    enableESPNow = true;             // listen for remotes
    setupPortal();                   // runs before WLED adds its own pages, so ours answer first
    server.on("/remote", HTTP_GET, sendRemotePage);
    server.on("/log", HTTP_GET, sendLog);
    server.on("/tool", HTTP_POST, receiveTool);
    server.on("/menorah", HTTP_GET, [this](AsyncWebServerRequest* request) { sendState(request); });
    server.on("/menorah", HTTP_POST, receiveChange);
    server.on("/", HTTP_GET, sendHomepage).setFilter([](AsyncWebServerRequest* request) { return !request->hasParam("wled"); });
    for (const Effect& e : EFFECTS) strip.addEffect(e.id, e.run, e.data);
  }

  void loop() override {
    showWelcomePage = false; // skip WLED's first-start page
    if (doInitBusses) return; // WLED makes the data lines again at the end of this loop
    if (!laidOut) { laidOut = true; rebuild = true; if (layLines()) return; }
    if (!toolOn() && (rebuild || (model == ONE_BRANCH && bench()))) { // settings arrive on another task, so the map is only rebuilt here
      rebuild = false;
      buildMap(model, strip.getLengthTotal());
    }
    if (!started) { // first pass: everything is running, go back to how it was
      started = true;
      const bool wasRainbow = rainbow;
      useColors(savedColor, themeSize);
      rainbow = wasRainbow;
      show(effect);
      bri = briLast = 255; // the 0-100% steps are ours, so that the bulbs stay bright
      stateChanged = true;
      stateUpdated(CALL_MODE_INIT);
    }
    if (!toolOn()) { oneStrip = model == ONE_BRANCH || bench(); bulbFirst = model == ONE_BRANCH; checkLines(); }
    if (!rebuild) runTool(); // not on an old map
    for (int code; (code = nextPress()) >= 0;) if (!toolOn()) press(code); // while counting, presses only show in the log
    if (changeWaiting) {
      Change c;
      portENTER_CRITICAL(&pressLock);
      c = change;
      change = Change();
      changeWaiting = false;
      portEXIT_CRITICAL(&pressLock);
      apply(c);
    }
    if (saveAt && !toolOn() && (int32_t)(millis() - saveAt) >= 0) { saveAt = 0; configNeedsWrite = true; }
  }

  bool onEspNowMessage(uint8_t* sender, uint8_t* payload, uint8_t len) override { return remoteMessage(sender, payload, len); }

  // Last step before the lights: dim the branches, then draw the bulbs on top at full.
  void handleOverlayDraw() override {
    const unsigned n = strip.getLengthTotal();
    if (toolOn()) { drawTool(); return; }
    const bool test = bench();
    if (level < 5) {
      // WLED corrects colors for the eye after this, so undo that here: 20% is then really 20% of the light
      const float k = level == 0 ? 0 : gammaCorrectCol ? powf(level / 5.0f, 1 / gammaCorrectVal) : level / 5.0f;
      const uint32_t f = (uint32_t)(k * 256);
      for (unsigned i = 0; i < n; i++) {
        const uint32_t c = strip.getPixelColorNoMap(i);
        if (c) strip.setPixelColor(i, RGBW32((R(c) * f) >> 8, (G(c) * f) >> 8, (B(c) * f) >> 8, (W(c) * f) >> 8));
      }
    }
    if (test) {
      if ((int32_t)(showNightUntil - millis()) > 0) for (unsigned i = 0; i < 9 && i < n; i++) strip.setPixelColor(i, i < night ? RGBW32(255, 255, 255, 0) : BLACK);
      return;
    }
    for (unsigned i = 0; i < n; i++) {
      if (!pixels[i].bulb) continue;
      strip.setPixelColor(i, (night > 0 && NIGHT_OF_ARM[pixels[i].arm] <= night) ? RGBW32(255, 255, 255, 0) : BLACK);
    }
  }

  void addToConfig(JsonObject& root) override {
    if (started) {
      effect = toNumber(strip.getMainSegment().mode);
    }
    JsonObject top = root.createNestedObject(F("Menorah"));
    top[F("model")] = model;
    top[F("night")] = night;
    top[F("level")] = level;
    top[F("effect")] = effect;
    top[F("theme")] = colorText();
    top[F("rainbow")] = rainbow;
    top[F("smooth")] = themeSmooth;
    top[F("mine")] = mineText();
    top[F("cal")] = adjustText();
    top[F("pins")] = pinsText();
  }

  bool readFromConfig(JsonObject& root) override {
    JsonObject top = root[F("Menorah")];
    bool ok = !top.isNull();
    ok &= getJsonValue(top[F("model")], model, 0);
    ok &= getJsonValue(top[F("night")], night, 1);
    ok &= getJsonValue(top[F("level")], level, 5);
    ok &= getJsonValue(top[F("effect")], effect, 18);
    ok &= getJsonValue(top[F("rainbow")], rainbow, false);
    ok &= getJsonValue(top[F("smooth")], themeSmooth, false);
    String text;
    if (getJsonValue(top[F("mine")], text)) { const uint8_t n = readMine(text.c_str(), mine); if (n) mineCount = n; } else ok = false;
    if (getJsonValue(top[F("cal")], text)) readAdjust(text.c_str(), adjust); else ok = false;
    if (getJsonValue(top[F("pins")], text) && readPins(text.c_str(), pins)) pinsRead = true;
    else { ok = false; if (!pinsRead) memcpy(pins, FACTORY_PINS, sizeof(pins)); pinsRead = true; }
    uint32_t color[6];
    const uint8_t n = getJsonValue(top[F("theme")], text) ? readColors(text.c_str(), color) : 0;
    if (n >= 2 && !started) { memcpy(savedColor, color, sizeof(savedColor)); themeSize = n; }
    if (n < 2) ok = false;
    if (!isEffect(effect)) effect = 18;
    if (model > ONE_BRANCH) model = 0;
    if (night > 8) night = 8;
    if (level > 5) level = 5;
    rebuild = true;
    return ok;
  }
};
constexpr uint32_t MenorahUsermod::BASIC[9];

static MenorahUsermod menorah;
REGISTER_USERMOD(menorah);
