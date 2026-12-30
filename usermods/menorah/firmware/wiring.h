#pragma once
// What is connected: calibration, pins and strip types

// Model numbers 0 and 1 are the real menorahs. 2 is a bench setup: one branch, bulb first, any strip length.
constexpr uint8_t ONE_BRANCH = 2;

/*
 * What the Advanced page sets. Sections have fixed numbers, the same as on the homepage:
 * 0-8 = arms from the left, 4 = stem, 9 = top (10 ft only). Data lines run in the order of MODELS: nights 1-8, stem, top.
 */
constexpr uint8_t SECTIONS = 10, PARTS = 19;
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

// Pins in the homepage's order: nights 1-8, stem, top, sunset sensor, 4 buttons, 2 button lights (blue and green), clock chip (2). -1 = not used.
// Only the first 10 do something so far. The rest are kept for when those parts are in the firmware.
#ifdef CONFIG_IDF_TARGET_ESP32S3
static const char BOARD[] = "nano";
static const int8_t FACTORY_PINS[PARTS] = {5,6,7,8,9,10,17,18,21,38, 1, 2,3,4,13, 47,48, 11,12};
#else
static const char BOARD[] = "esp32";
static const int8_t FACTORY_PINS[PARTS] = {16,17,18,19,23,25,26,27,13,14, 36, 33,34,35,39, 4,5, 21,22};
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

// All 19 or nothing: no pin twice, and at least one data line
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
