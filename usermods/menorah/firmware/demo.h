#pragma once
// Demo: one round of every effect, in a new random order each time, each in a theme that suits it, until someone stops it.
// Which theme suits which effect is "demo" in page/effects.json. js/demo.js does the same in the preview, match.js checks that both agree.
// Favorites is the same for My effects only: in their own order, in the owner's colors, and each for at least 30 seconds.
// This part only keeps the time and asks for the next one, apply.h does it. Turning the lights off pauses it.

struct DemoTheme { bool smooth; uint8_t n; uint32_t color[6]; };
static const DemoTheme CLASSY_THEMES[] = {
  {false, 2, {START_A, START_B}},
  {true, 5, {0x00BE5A, 0x00AAAA, 0x0A32BE, 0x640ABE, 0x003C78}}, {true, 5, {0x00148C, 0x0082BE, 0xBEEBFF, 0x4646E6, 0x140078}}};
static const DemoTheme FUN_THEMES[] = {
  {false, 3, {0x0F5FC8, 0xFFBE00, 0xFFFFFF}}, {false, 3, {0x00A5E8, 0xFF8C3C, 0xFFFFFF}}, {false, 4, {0xEE283C, 0x1E41C8, 0x00B4A0, 0xFFB928}},
  {false, 3, {0xFF0000, 0xFFFFFF, 0x0014FF}}, {false, 3, {0x5F2DC8, 0xFFA523, 0x6EBE5A}}, {true, 6, {0xFFAF28, 0xFF4600, 0x5A003C, 0x0014AA, 0x3CAAFF, 0xC8E1FF}}};
static const DemoTheme FULL_THEMES[] = {
  {true, 6, {0xFF0000, 0xFFFF00, 0x00FF00, 0x00FFFF, 0x0000FF, 0xFF00FF}}, {true, 5, {0x0019BE, 0x009655, 0xFF960A, 0xBE001E, 0x5A00AA}},
  {false, 3, {0x00A5E8, 0xFF8C3C, 0xFFFFFF}}, {true, 5, {0x00148C, 0x0082BE, 0xBEEBFF, 0x4646E6, 0x140078}}, {false, 3, {0x0F5FC8, 0xFFBE00, 0xFFFFFF}},
  {true, 6, {0xFFAF28, 0xFF4600, 0x5A003C, 0x0014AA, 0x3CAAFF, 0xC8E1FF}}, {false, 3, {0xFF0000, 0xFFFFFF, 0x0014FF}}, {false, 2, {0xAA0A2D, 0xFF5F14}},
  {false, 3, {0x00A5AA, 0xFFFFFF, 0x00161A}}, {true, 5, {0x00BE5A, 0x00AAAA, 0x0A32BE, 0x640ABE, 0x003C78}}};
struct DemoThemes { const DemoTheme* list; uint8_t n; };
static const DemoThemes DEMO_THEMES[] = { // in the order of enum Suits
  {nullptr, 0}, {CLASSY_THEMES, 3}, {FUN_THEMES, 6}, {FULL_THEMES, 10}, {CLASSY_THEMES, 1}, {FUN_THEMES + 5, 1}};

constexpr uint8_t EFFECT_COUNT = sizeof(EFFECTS) / sizeof(EFFECTS[0]);
static uint8_t playlist[EFFECT_COUNT];
static uint8_t themeTurn[sizeof(DEMO_THEMES) / sizeof(DEMO_THEMES[0])];

static void shufflePlaylist(uint8_t last) { // never the same effect twice in a row
  for (int i = 0; i < EFFECT_COUNT; i++) playlist[i] = EFFECTS[i].id;
  for (int i = EFFECT_COUNT - 1; i > 0; i--) std::swap(playlist[i], playlist[esp_random() % (i + 1)]);
  if (playlist[0] == last) std::swap(playlist[0], playlist[EFFECT_COUNT - 1]);
}

// The next theme for this effect, nullptr = it has its own colors
static const DemoTheme* demoTheme(uint8_t number) {
  const uint8_t suits = startOf(number).suits;
  const DemoThemes& themes = DEMO_THEMES[suits];
  return themes.n ? &themes.list[themeTurn[suits]++ % themes.n] : nullptr;
}

// Seconds that one round of an effect takes. Short ones repeat until it is at least 8. The same as round() in js/engine.js
static float roundOf(uint8_t number) {
  float s = 8;
  switch (number) {
    case 8:   s = Blocks(9.5f - fxIntensity() * 6).period; break;
    case 18:  s = 1 / 0.32f; break;
    case 19:  s = ((shared.night ? shared.night : 8) + 5) / 0.7f; break;
    case 21:  s = 1 / 0.08f; break;
    case 24:  s = Route(false).length / 105; break;
    case 25:  s = shared.themeSize * Route(false).length / 125; break;
    case 26:  s = Route(true).length / 70; break;
    case 52:  s = 1 / 0.045f; break;
    case 60:  s = 8.7f; break;
    case 70:  s = 10; break;
    case 79:  s = 1 / 0.13f; break;
    case 109: s = 3 * shared.themeSize; break;
    case 110: s = 2 * shared.themeSize; break;
    case 135: s = 1100 / 30.0f; break;
    case 137: s = MarbleSize().period; break;
    case 138: s = 24; break;
  }
  return s * ceilf(7.9f / s);
}

constexpr float LEAST_FAVORITE = 29.5f; // seconds

static void runDemo() {
  static uint32_t last = 0;
  static uint8_t playing = 0; // which one the time below is about
  static float played = 0, seconds = 0; // played runs faster when the effect does
  static bool favorites = false;
  const uint32_t now = millis(), passed = min(now - last, (uint32_t)1000);
  last = now;
  if (shared.demo != playing || shared.favorites != favorites) { playing = shared.demo; favorites = shared.favorites; played = seconds = 0; return; }
  if (!playing || !bri) return;
  const Segment& seg = strip.getMainSegment();
  seconds += passed / 1000.0f;
  played += passed / 1000.0f * fxRate(toNumber(seg.mode), seg.speed);
  if (played >= roundOf(toNumber(seg.mode))) { // always at the end of a round
    played = 0;
    if (favorites && seconds < LEAST_FAVORITE) return;
    seconds = 0;
    leave(NEXT_IN_DEMO);
  }
}
