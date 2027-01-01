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
    bool ok = v > 0 && v <= MAX_NUMBER && canShow(v);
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

// All 21 or nothing: no pin twice, and at least one data line. 19 is from before the size switch, 20 from before the spare switch: the ones missing get their factory pin, if it is free
static bool readPins(const char* text, int8_t* to) {
  int8_t p[PARTS];
  bool lines = false;
  for (int i = 0; i < PARTS; i++) {
    if (i >= PIN_SIZE_SWITCH && !*text) {
      for (int j = i; j < PARTS; j++) {
        p[j] = FACTORY_PINS[j];
        for (int k = 0; k < j; k++) if (p[k] == p[j]) p[j] = -1;
      }
      break;
    }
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

static String colorText(bool saving = false) {
  const Segment& seg = strip.getMainSegment();
  String text;
  char hex[9];
  const bool before = saving && shared.demo && !shared.favorites; // the demo's own colors are not saved
  for (int i = 0; i < (before ? shared.before.size : shared.themeSize); i++) {
    const uint32_t c = before ? shared.before.color[i] : shared.started ? (i < 2 ? seg.colors[i] : shared.moreColors[i - 2]) : shared.savedColor[i];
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

// "1050,960,1095" = 17:30 on most evenings, 16:00 on Friday, 18:15 on Saturday night
static String lightAtText() {
  char text[20];
  snprintf(text, sizeof(text), "%u,%u,%u", shared.lightAt[0], shared.lightAt[1], shared.lightAt[2]);
  return text;
}
static bool readLightAt(const char* text, uint16_t* to) {
  int v[3], used = 0;
  if (sscanf(text, "%d,%d,%d%n", &v[0], &v[1], &v[2], &used) != 3 || text[used]) return false;
  for (int n : v) if (n < 0 || n >= 1440) return false;
  for (int i = 0; i < 3; i++) to[i] = v[i];
  return true;
}

// Power save, as "0,5;0.5.1;1.5.1;1.5.1;1020.1.5.1;...": clock times or not, hours of Night; Day; Night; Late night as on.brightness.bulbs; the clock times with their minute in front
static String scheduleText() {
  const Schedule& s = shared.schedule;
  char text[24];
  snprintf(text, sizeof(text), "%d,%u", s.timed, s.nightHours);
  String all = text;
  for (const SaveRow& r : s.part) { snprintf(text, sizeof(text), ";%d.%u.%d", r.on, r.level, r.bulbs); all += text; }
  for (int i = 0; i < s.times; i++) { const SaveRow& r = s.time[i]; snprintf(text, sizeof(text), ";%u.%d.%u.%d", r.at, r.on, r.level, r.bulbs); all += text; }
  return all;
}
static bool readSchedule(const char* text, Schedule& to) { // all of it and all possible, or nothing
  Schedule s;
  int timed, hours, used = 0;
  if (sscanf(text, "%d,%d%n", &timed, &hours, &used) != 2 || (timed & ~1) || hours < 1 || hours > 14) return false;
  s.timed = timed;
  s.nightHours = hours;
  s.times = 0;
  for (int i = 0; text += used, *text; i++) {
    int on, level, bulbs, at = 0;
    used = 0;
    if (i >= DAY_PARTS + MOST_TIMES) return false;
    if (i < DAY_PARTS ? sscanf(text, ";%d.%d.%d%n", &on, &level, &bulbs, &used) != 3 : sscanf(text, ";%d.%d.%d.%d%n", &at, &on, &level, &bulbs, &used) != 4) return false;
    if (!used || (on & ~1) || level < 0 || level > 5 || (bulbs & ~1) || at < 0 || at >= 1440) return false;
    SaveRow& r = i < DAY_PARTS ? s.part[i] : s.time[i - DAY_PARTS];
    r.on = on; r.level = level; r.bulbs = bulbs; r.at = at;
    if (i < DAY_PARTS) continue;
    if (i > DAY_PARTS && s.time[i - DAY_PARTS - 1].at >= at) return false; // in order, and no two at the same time
    s.times++;
  }
  if (!s.times) return false;
  to = s;
  return true;
}

// The battery, as "1,0,1000,1": used or not, chemistry, tenths of an amp hour, protection. Custom protection (3) has a fifth: the percent that stays in it, "1,0,1000,3,15"
constexpr int KEEP_LEAST = 5, KEEP_MOST = 95; // percent. The firmware cuts the strips at 9 V whatever is set here, see power_checks.h
static String batteryText() {
  char text[28];
  snprintf(text, sizeof(text), "%d,%u,%u,%u", shared.battery.used, shared.battery.chemistry, shared.battery.capacity, shared.battery.protection);
  String t = text;
  if (shared.battery.protection == 3) { snprintf(text, sizeof(text), ",%u", shared.battery.keep); t += text; }
  return t;
}
static bool readBattery(const char* text, Battery& to) {
  int used, chemistry, capacity, protection, keep = 0, end = 0;
  if (sscanf(text, "%d,%d,%d,%d%n", &used, &chemistry, &capacity, &protection, &end) != 4) return false;
  const char* rest = text + end;
  if (*rest) { int more = 0; if (sscanf(rest, ",%d%n", &keep, &more) != 1 || rest[more]) return false; }
  if ((used & ~1) || chemistry < 0 || chemistry >= CHEMISTRIES || capacity < 0 || capacity > 20000 || protection < 0 || protection > 3 || (used && !capacity)) return false;
  if (protection == 3 && (keep < KEEP_LEAST || keep > KEEP_MOST)) return false;
  to.used = used; to.chemistry = chemistry; to.capacity = capacity; to.protection = protection; to.keep = protection == 3 ? keep : 0;
  return true;
}

// The numbers of the current check, as "1,100,40,...". The page has the same order, see js/current.js. New ones only at the end
static Tune* const TUNE[] = {&measureAtStart, &stepTime, &settleTime, &idleTime, &readEvery, &meterLag, &leastBranch, &boxTakes, &watchLeast, &watchPercent, &watchSteady, &watchAgain, &probeFrames, &tripAt, &tripWait, &tripLooks, &nightLength, &inrushWait, &inrushMost, &voltLeast, &voltMost, &batteryDrop, &stuckMost, &pixelTime, &deadBelow};
static_assert(sizeof(TUNE) / sizeof(TUNE[0]) == TUNES, "TUNES in requests.h");
static String tunesText() {
  String text;
  char part[8];
  for (const Tune* t : TUNE) { snprintf(part, sizeof(part), "%s%u", text.length() ? "," : "", t->value); text += part; }
  return text;
}
static bool readTunes(const char* text, uint16_t* to, bool older = false) { // all of them and all possible, or nothing. older = saved by a firmware that had fewer of them: the rest are the factory numbers
  uint16_t v[TUNES];
  for (int i = 0; i < TUNES; i++) {
    char* end;
    const long n = strtol(text, &end, 10);
    if (end == text || !TUNE[i]->allows(n)) return false;
    v[i] = n;
    if (older && !*end) { while (++i < TUNES) v[i] = TUNE[i]->start; break; }
    if (*end != (i < TUNES - 1 ? ',' : 0)) return false;
    text = end + 1;
  }
  memcpy(to, v, sizeof(v));
  return true;
}
static void useTunes(const uint16_t* v) { for (int i = 0; i < TUNES; i++) TUNE[i]->value = v ? v[i] : TUNE[i]->start; } // nullptr = as on a new menorah

static void saveSettings(JsonObject& root) {
  if (shared.started) {
    shared.effect = nowOn();
  }
  JsonObject top = root.createNestedObject(F("Menorah"));
  top[F("model")] = shared.size;
  top[F("shape")] = shapeText();
  top[F("night")] = shared.night;
  top[F("level")] = shared.level;
  top[F("effect")] = shared.effect;
  top[F("before")] = shared.before.effect;
  top[F("nightMode")] = shared.nightMode;
  top[F("delay")] = shared.delay;
  top[F("lightAt")] = lightAtText();
  top[F("zone")] = shared.zone;
  top[F("nextNight")] = shared.nightMode == EVERY_24H && steadyNow() ? steadyNow() + timerLeft() / 1000 : shared.nextNightAt; // also in the chip's made-up time, see clock.h
  top[F("saving")] = shared.saving;
  top[F("schedule")] = scheduleText();
  top[F("levelBefore")] = shared.levelBefore;
  top[F("nightfall")] = shared.nightfallAt;
  top[F("battery")] = batteryText();
  top[F("sunLevel")] = shared.sunLevel;
  top[F("shunt")] = shared.shunt;
  top[F("current")] = tunesText();
  top[F("lockRemotes")] = (bool)shared.lockRemotes;
  top[F("lockBox")] = shared.lockBox;
  top[F("seen")] = seenText();
  top[F("hotPlug")] = shared.hotPlug;
  top[F("alarm")] = shared.alarmOn;
  top[F("checked")] = String(shared.checkedVersion);
  top[F("checkTries")] = shared.checkTries;
  top[F("clockWasSet")] = shared.clockWasSet;
  top[F("resetMark")] = shared.resetMark;
  top[F("theme")] = colorText(true);
  top[F("smooth")] = shared.demo && !shared.favorites ? shared.before.smooth : shared.themeSmooth;
  top[F("mine")] = mineText();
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
  ok &= getJsonValue(top[F("before")], shared.before.effect, 18);
  ok &= getJsonValue(top[F("smooth")], shared.themeSmooth, false);
  ok &= getJsonValue(top[F("nightMode")], shared.nightMode, AT_SUNSET);
  ok &= getJsonValue(top[F("delay")], shared.delay, 0);
  ok &= getJsonValue(top[F("saving")], shared.saving, NO_SAVING);
  ok &= getJsonValue(top[F("levelBefore")], shared.levelBefore, 5);
  if (shared.levelBefore > 5) shared.levelBefore = 5;
  ok &= getJsonValue(top[F("nightfall")], shared.nightfallAt, 0);
  ok &= getJsonValue(top[F("sunLevel")], shared.sunLevel, 0);
  ok &= getJsonValue(top[F("shunt")], shared.shunt, 20);
  bool lock = false;
  ok &= getJsonValue(top[F("lockRemotes")], lock, false);
  shared.lockRemotes = lock;
  ok &= getJsonValue(top[F("lockBox")], shared.lockBox, false);
  ok &= getJsonValue(top[F("clockWasSet")], shared.clockWasSet, false);
  getJsonValue(top[F("resetMark")], shared.resetMark, (uint32_t)0); // missing = never reset: not a reason to save
  ok &= getJsonValue(top[F("hotPlug")], shared.hotPlug, 0);
  ok &= getJsonValue(top[F("alarm")], shared.alarmOn, false);
  ok &= getJsonValue(top[F("checkTries")], shared.checkTries, 0);
  uint32_t next = 0;
  ok &= getJsonValue(top[F("nextNight")], next, 0);
  if (!shared.started) shared.nextNightAt = next;
  if (shared.nightMode > BY_DATE) shared.nightMode = AT_SUNSET;
  if (shared.delay > 8) shared.delay = 0;
  if (shared.saving > ECO) shared.saving = NO_SAVING;
  if (shared.size > ONE_BRANCH) shared.size = 0;
  String text;
  if (!getJsonValue(top[F("schedule")], text) || !readSchedule(text.c_str(), shared.schedule)) ok = false;
  if (!getJsonValue(top[F("battery")], text) || !readBattery(text.c_str(), shared.battery)) ok = false;
  if (getJsonValue(top[F("checked")], text)) strlcpy(shared.checkedVersion, text.c_str(), sizeof(shared.checkedVersion));
  else { ok = false; if (!top.isNull()) strlcpy(shared.checkedVersion, "older", sizeof(shared.checkedVersion)); } // a menorah in use that gets this by update: not a first start
  if (getJsonValue(top[F("seen")], text)) readSeen(text.c_str()); else ok = false;
  if (!getJsonValue(top[F("lightAt")], text) || !readLightAt(text.c_str(), shared.lightAt)) ok = false;
  ok &= getJsonValue(top[F("zone")], shared.zone, NO_ZONE);
  Shape shape = PRESETS[shared.size < ONE_BRANCH ? shared.size : 0];
  if (shared.size < ONE_BRANCH && (!getJsonValue(top[F("shape")], text) || !readShape(text.c_str(), shape))) ok = false;
  useShape(shape);
  if (getJsonValue(top[F("mine")], text)) { const uint8_t n = readMine(text.c_str(), shared.mine); if (n) shared.mineCount = n; } else ok = false;
  if (getJsonValue(top[F("cal")], text)) readAdjust(text.c_str(), shared.adjust); else ok = false;
  uint16_t tunes[TUNES];
  if (getJsonValue(top[F("current")], text) && readTunes(text.c_str(), tunes, true)) useTunes(tunes); else ok = false;
  if (getJsonValue(top[F("paired")], text)) setPaired(readPaired(text.c_str())); else ok = false;
  if (!getJsonValue(top[F("pins")], text) || !readPins(text.c_str(), shared.pins)) ok = false; // the ones from before stay, at first the factory pins
  uint32_t color[6];
  const uint8_t n = getJsonValue(top[F("theme")], text) ? readColors(text.c_str(), color) : 0;
  if (n >= 2 && !shared.started) { memcpy(shared.savedColor, color, sizeof(shared.savedColor)); shared.themeSize = n; }
  if (n < 2) ok = false;
  if (!canShow(shared.effect)) shared.effect = 18;
  if (!isEffect(shared.before.effect)) shared.before.effect = 18;
  if (shared.night > 8) shared.night = 8;
  if (shared.level > 5) shared.level = 5;
  shared.rebuild = true;
  return ok;
}
