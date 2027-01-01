#pragma once
// What is connected: calibration, pins and strip types

// Sizes 0 and 1 are the real menorahs, see PRESETS. 2 is a bench setup: one branch, bulb first, any strip length.
constexpr uint8_t ONE_BRANCH = 2;

/*
 * What the Advanced page sets. Sections have fixed numbers, the same as on the homepage:
 * 0-8 = arms from the left, 4 = stem, 9 = top (10 ft only). Data lines run in this order: nights 1-8, stem, top.
 */
constexpr uint8_t SECTIONS = 10, PARTS = 21;
constexpr uint16_t LINE_MILLIAMPS = 5000; // by WLED's estimate of 55 mA for an LED at full white. 12 V strips really take much less
constexpr uint8_t MAX_MINE = 20;          // My effects
constexpr int COUNT_MAX = 600; // LEDs in one section, not counting the bulb
struct Adjust {
  int8_t  shift = 0;       // LEDs the light moves up
  int16_t more = 0;        // LEDs more or fewer than built in
  bool    flip = false;    // the strip runs the other way
  bool    counted = false; // "more" comes from a real count
  bool    otherBulb = false; // a bulb where this menorah normally has none, or no bulb where it has one
  bool operator==(const Adjust& b) const { return shift == b.shift && more == b.more && flip == b.flip && counted == b.counted && otherBulb == b.otherBulb; }
};

// Pins in the homepage's order: nights 1-8, stem, top, the power switch (it was the sunset sensor, now one of the chips), 4 buttons, 2 button lights (blue and green), the chips' data and clock (chips.h), size switch, spare switch. -1 = not used.
enum Part : uint8_t { PIN_POWER = 10, PIN_BUTTONS = 11, PIN_BUTTON_LIGHTS = 15, PIN_CLOCK = 17, PIN_SIZE_SWITCH = 19, PIN_SPARE_SWITCH = 20 };
#ifdef CONFIG_IDF_TARGET_ESP32S3
static const char BOARD[] = "nano";
static const int8_t FACTORY_PINS[PARTS] = {5,6,7,8,9,10,17,18,21,38, 1, 2,3,4,13, 47,48, 11,12, 14, 44}; // the spare switch on D0: the board talks over USB, so that pin is free, and it is no strapping pin
#else
static const char BOARD[] = "esp32";
static const int8_t FACTORY_PINS[PARTS] = {16,17,18,19,23,25,26,27,13,14, 2, 33,34,35,39, 4,5, 21,22, 32, 15};
#endif

static int sectionOf(const Model& m, int line) { return m.sections == 10 && line == 9 ? 9 : m.s[line].arm; }
static int lineOf(const Model& m, int section) { // -1 = this size doesn't have it
  for (int i = 0; i < m.sections; i++) if (sectionOf(m, i) == section) return i;
  return -1;
}
static bool bulbOf(const Model& m, int line, const Adjust* adj) { return m.s[line].bulb != adj[sectionOf(m, line)].otherBulb; }
static int countOf(const Model& m, int line, const Adjust* adj) { return constrain(m.s[line].count + adj[sectionOf(m, line)].more, 1, COUNT_MAX); }

// The strip types on the Advanced page, in the page's order. Same signal for the first three, only the power estimate differs
struct StripType { uint8_t type, milliAmps; };
static const StripType STRIPS[] = {
  {TYPE_WS2812_RGB, 55},     // WS2812B, 5 V
  {TYPE_WS2812_RGB, 255},    // WS2815, 12 V. 255 is WLED's sign for its 12 mA an LED
  {TYPE_WS2812_RGB, 54},     // WS2811, 12 V, 3 LEDs work as one
  {TYPE_WS2811_400KHZ, 55},  // WS2811, older slow kind
  {TYPE_SK6812_RGBW, 55},    // SK6812 or WS2814, with a separate white. What the white does is a setting of its own
  {TYPE_TM1814, 55},         // TM1814, with white
  {TYPE_WS2805, 55},         // WS2805, with two whites
  {TYPE_UCS8903, 55},        // UCS8903, 16 bits for each color
  {TYPE_UCS8904, 55},        // UCS8904, 16 bits, with white
  {TYPE_GS8608, 55},         // GS8608
};
constexpr int STRIP_TYPES = sizeof(STRIPS) / sizeof(STRIPS[0]);
constexpr int MAX_SKIP = 10, LEAST_LIMIT = 100, MOST_LIMIT = 20000; // LEDs to skip, mA for a line
