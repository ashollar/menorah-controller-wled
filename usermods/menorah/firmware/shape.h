#pragma once
// The menorah's shape: measures, sections, LED counts, and where every LED is

struct Section {
  uint8_t  arm;      // 0-8, left to right from the front. 4 = stem
  uint16_t count;    // LEDs, not counting the bulb
  bool     bulb;     // pixel 0 is a flame bulb
  bool     tipFirst; // the strip starts at the flame end
};

// Everything that decides where the lights are. Set on the Advanced page, saved, and filled in by the size buttons.
// The homepage has the same numbers and the same math in js/shape.js.
struct Shape {
  float   height, width;     // inches. Width = from the outer flame to the other outer flame
  float   angle;             // of the arms, degrees from straight up
  float   tip, stemTop;      // inches from the ground: where the arms end, where the stem's lights end
  float   foot;              // where the stem's lights start
  float   top;               // how much of the stem comes off as a part of its own, with its own data line. 0 = one piece
  float   perMeter;          // LEDs in a meter of strip
  uint8_t perPixel;          // LEDs that light as one, like the 3 of a 12 V WS2811
};
static const Shape PRESETS[] = {
  {120, 92, 39.5f, 105, 110.7f, 5, 12, 60, 1}, // 10 ft
  { 72, 55, 39.5f,  61,  65.2f, 5,  0, 60, 1}, // 6 ft
};

// The sections, in the order of the data lines: nights 1-8, stem, top. Night 1 is at the far right from the front.
// The LED counts come from the shape, so they are ESTIMATES until the real strips are counted.
struct Model {
  uint8_t sections;
  Section s[10];
};
static Model modelOf(const Shape& p) {
  Model m = {};
  const float pitch = 39.37f / p.perMeter * p.perPixel;
  auto fits = [pitch](float length) { return max(2, (int)floorf(length / pitch + 0.5f)); };
  static const uint8_t ARMS[8] = {8, 7, 6, 5, 3, 2, 1, 0};
  for (uint8_t a : ARMS) {
    const float x = fabsf(p.width / 2 * (a - 4) / 4), rise = p.tip - max(p.foot + 4, p.tip - x / tanf(p.angle * (float)DEG_TO_RAD));
    m.s[m.sections++] = {a, (uint16_t)fits(sqrtf(x * x + rise * rise)), true, true};
  }
  const float length = p.stemTop - p.foot;
  const int all = fits(length);
  int top = 0; // LEDs that are on the part that comes off
  if (p.top > 0) while (top < all - 1 && (all - top - 0.5f) / all * length > length - p.top) top++;
  if (top) {
    m.s[m.sections++] = {4, (uint16_t)(all - top), false, false}; // no bulb, and data comes in at the bottom
    m.s[m.sections++] = {4, (uint16_t)top, true, true};
  } else m.s[m.sections++] = {4, (uint16_t)all, true, true};
  return m;
}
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
static float fullHeight = 120;                 // inches
