#pragma once
// The settings as text, for the page and for saving, and loading them after a power loss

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

// "8:2:-5:0:1" = section 8, shift 2, 5 LEDs fewer, not flipped, counted. ":1" more = other bulb. Sections with nothing set are left out
static void readAdjust(const char* text, Adjust* adj) {
  for (int i = 0; i < SECTIONS; i++) adj[i] = Adjust();
  while (*text) {
    long v[6] = {0};
    char* end;
    int k = 0;
    for (; k < 6; k++) {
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
    a.otherBulb = v[5];
  }
}

static String adjustText() {
  String text;
  char part[32];
  for (int i = 0; i < SECTIONS; i++) {
    const Adjust& a = shared.adjust[i];
    if (a == Adjust()) continue;
    snprintf(part, sizeof(part), "%s%d:%d:%d:%d:%d%s", text.length() ? "," : "", i, a.shift, a.more, a.flip, a.counted, a.otherBulb ? ":1" : "");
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
  for (int i = 0; i < PARTS; i++) { snprintf(part, sizeof(part), "%s%d", i ? "," : "", shared.pins[i]); text += part; }
  return text;
}

// "120,92,39.5,105,110.7,5,12,60,1", in the order of struct Shape. false = something is missing or impossible. The same limits as in js/technical.js
static bool readShape(const char* text, Shape& to) {
  float v[9];
  char* end;
  for (int i = 0; i < 9; i++) {
    v[i] = strtof(text, &end);
    if (end == text || (i < 8 ? *end != ',' : *end)) return false;
    text = end + 1;
  }
  const Shape p = {v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], (uint8_t)constrain(v[8], 0.0f, 255.0f)};
  auto within = [](float x, float low, float high) { return x >= low && x <= high; }; // also false for "nan"
  if (!within(p.height, 12, 300) || !within(p.width, 6, 300) || !within(p.angle, 10, 80) || !within(p.foot, 0, p.height / 2)) return false;
  if (!within(p.tip, p.foot + 6, p.height) || !within(p.stemTop, p.foot + 6, p.height) || !within(p.top, 0, (p.stemTop - p.foot) / 2)) return false;
  if (!within(p.perMeter, 10, 300) || !within(p.perPixel, 1, 20)) return false;
  const Model m = modelOf(p);
  for (int i = 0; i < m.sections; i++) if (m.s[i].count > COUNT_MAX) return false;
  to = p;
  return true;
}

static String shapeText() {
  const Shape& p = shared.shape;
  char text[100];
  int at = 0;
  for (float v : {p.height, p.width, p.angle, p.tip, p.stemTop, p.foot, p.top, p.perMeter, (float)p.perPixel}) {
    const int tenths = (int)floorf(v * 10 + 0.5f);
    at += snprintf(text + at, sizeof(text) - at, tenths % 10 ? "%s%d.%d" : "%s%d", at ? "," : "", tenths / 10, tenths % 10);
  }
  return text;
}

static String colorText() {
  const Segment& seg = strip.getMainSegment();
  String text;
  char hex[9];
  for (int i = 0; i < shared.themeSize; i++) {
    const uint32_t c = shared.started ? (i < 2 ? seg.colors[i] : shared.moreColors[i - 2]) : shared.savedColor[i];
    snprintf(hex, sizeof(hex), "%s%06x", i ? "," : "", (unsigned)(c & 0xFFFFFF));
    text += hex;
  }
  return text;
}

static String mineText() {
  String text;
  char number[6];
  for (int i = 0; i < shared.mineCount; i++) { snprintf(number, sizeof(number), "%s%u", i ? "," : "", shared.mine[i]); text += number; }
  return text;
}

// "18:153:128" = effect 18, speed 153, intensity 128. Effects still at 50% are left out
static String tuneText() {
  String text;
  char part[16];
  for (const Effect& e : EFFECTS) {
    const uint8_t* t = shared.tune[e.id];
    if (t[0] == 128 && t[1] == 128) continue;
    snprintf(part, sizeof(part), "%s%u:%u:%u", text.length() ? "," : "", e.id, t[0], t[1]);
    text += part;
  }
  return text;
}

static void readTune(const char* text) {
  memset(shared.tune, 128, sizeof(shared.tune));
  while (*text) {
    long v[3];
    char* end;
    for (int k = 0; k < 3; k++) {
      v[k] = strtol(text, &end, 10);
      if (end == text || v[k] < 0 || v[k] > 255) return;
      text = *end ? end + 1 : end;
    }
    if (v[0] <= MAX_NUMBER && isEffect(v[0])) { shared.tune[v[0]][0] = v[1]; shared.tune[v[0]][1] = v[2]; }
  }
}

static void saveSettings(JsonObject& root) {
  if (shared.started) {
    shared.effect = toNumber(strip.getMainSegment().mode);
  }
  JsonObject top = root.createNestedObject(F("Menorah"));
  top[F("model")] = shared.size;
  top[F("shape")] = shapeText();
  top[F("night")] = shared.night;
  top[F("level")] = shared.level;
  top[F("effect")] = shared.effect;
  top[F("theme")] = colorText();
  top[F("smooth")] = shared.themeSmooth;
  top[F("mine")] = mineText();
  top[F("tune")] = tuneText();
  top[F("cal")] = adjustText();
  top[F("paired")] = pairedText();
  top[F("pins")] = pinsText();
}

static bool loadSettings(JsonObject& root) { // false = something was missing, so WLED saves it again
  JsonObject top = root[F("Menorah")];
  bool ok = !top.isNull();
  ok &= getJsonValue(top[F("model")], shared.size, 0);
  ok &= getJsonValue(top[F("night")], shared.night, 1);
  ok &= getJsonValue(top[F("level")], shared.level, 5);
  ok &= getJsonValue(top[F("effect")], shared.effect, 18);
  ok &= getJsonValue(top[F("smooth")], shared.themeSmooth, false);
  if (shared.size > ONE_BRANCH) shared.size = 0;
  String text;
  Shape shape = PRESETS[shared.size < ONE_BRANCH ? shared.size : 0];
  if (shared.size < ONE_BRANCH && (!getJsonValue(top[F("shape")], text) || !readShape(text.c_str(), shape))) ok = false;
  useShape(shape);
  if (getJsonValue(top[F("mine")], text)) { const uint8_t n = readMine(text.c_str(), shared.mine); if (n) shared.mineCount = n; } else ok = false;
  if (getJsonValue(top[F("tune")], text)) readTune(text.c_str()); else ok = false;
  if (getJsonValue(top[F("cal")], text)) readAdjust(text.c_str(), shared.adjust); else ok = false;
  if (getJsonValue(top[F("paired")], text)) setPaired(readPaired(text.c_str())); else ok = false;
  if (!getJsonValue(top[F("pins")], text) || !readPins(text.c_str(), shared.pins)) ok = false; // the ones from before stay, at first the factory pins
  uint32_t color[6];
  const uint8_t n = getJsonValue(top[F("theme")], text) ? readColors(text.c_str(), color) : 0;
  if (n >= 2 && !shared.started) { memcpy(shared.savedColor, color, sizeof(shared.savedColor)); shared.themeSize = n; }
  if (n < 2) ok = false;
  if (!isEffect(shared.effect)) shared.effect = 18;
  if (shared.night > 8) shared.night = 8;
  if (shared.level > 5) shared.level = 5;
  shared.rebuild = true;
  return ok;
}
