#pragma once
// The one place that carries out requests. Nothing else changes what the owner set

static const uint32_t BASIC[9] = {0xFFFFFF, 0x0028FF, 0xFF0000, 0x00DC28, 0xFF5000, 0xFFB400, 0x8C00FF, 0xFF146E, 0x000000}; // the remote's colors

static void lightsChanged() {
  stateChanged = true;
  stateUpdated(CALL_MODE_BUTTON);
}

static void changed() {
  lightsChanged();
  saveSoon();
}

static void useColors(const uint32_t* color, uint8_t n) {
  Segment& seg = strip.getMainSegment();
  seg.setColor(0, color[0]);
  seg.setColor(1, color[1]);
  for (int i = 2; i < n; i++) shared.moreColors[i - 2] = color[i];
  shared.themeSize = n;
}

// Turns an effect on. It always starts at its own speed and intensity, whatever they were changed to before
static void show(uint8_t number) {
  const Start& start = startOf(toNumber(number));
  Segment& seg = strip.getMainSegment();
  seg.setMode(number);
  seg.speed = start.speed ? start.speed : 128;
  seg.intensity = start.intensity ? start.intensity : 128;
}

// ---- demo and favorites
static bool playFavorite() { // false = there is no real effect in My effects
  for (int i = 0; i < shared.mineCount; i++) {
    if (shared.demo >= shared.mineCount) shared.demo = 0;
    const uint8_t number = shared.mine[shared.demo++];
    if (isEffect(number)) { show(number); return true; }
  }
  return false;
}

static void playNext() {
  if (!shared.demo || shared.demo >= EFFECT_COUNT) { shufflePlaylist(toNumber(strip.getMainSegment().mode)); shared.demo = 0; }
  const uint8_t number = playlist[shared.demo++];
  if (const DemoTheme* theme = demoTheme(number)) { useColors(theme->color, theme->n); shared.themeSmooth = theme->smooth; }
  show(number);
}

static void endDemo(bool effectBack, bool colorsBack);

static void startDemo(bool favorites = false) {
  if (shared.demo && shared.favorites == favorites) return;
  endDemo(true, true); // from one to the other
  const Segment& seg = strip.getMainSegment();
  Look& b = shared.before;
  b.effect = toNumber(seg.mode);
  b.speed = seg.speed;
  b.intensity = seg.intensity;
  b.size = shared.themeSize;
  b.smooth = shared.themeSmooth;
  for (int i = 0; i < b.size; i++) b.color[i] = i < 2 ? seg.colors[i] & 0xFFFFFF : shared.moreColors[i - 2];
  shared.favorites = favorites && playFavorite();
  if (!shared.favorites) { shared.demo = 0; playNext(); }
}

// Nothing back = it stays on the effect and the colors that are on now
static void endDemo(bool effectBack, bool colorsBack) {
  if (!shared.demo) return;
  shared.demo = 0;
  if (shared.favorites) colorsBack = false; // they were the owner's all along
  shared.favorites = false;
  if (colorsBack) { useColors(shared.before.color, shared.before.size); shared.themeSmooth = shared.before.smooth; }
  if (effectBack) {
    show(shared.before.effect);
    strip.getMainSegment().speed = shared.before.speed;
    strip.getMainSegment().intensity = shared.before.intensity;
  }
}

// Any effect, or the demo, or the favorites
static void choose(uint8_t number) {
  if (isShow(number)) return startDemo(number == FAVORITES);
  endDemo(false, true);
  show(number);
}

static void stepEffect(int by) {
  auto placeOf = [](uint8_t number) { for (int i = 0; i < shared.mineCount; i++) if (shared.mine[i] == number) return i; return -1; };
  int k = placeOf(nowOn());
  if (k < 0 && shared.favorites) k = placeOf(toNumber(strip.getMainSegment().mode)); // on from the one that shows
  choose(shared.mine[k < 0 ? (by > 0 ? 0 : shared.mineCount - 1) : (k + by + shared.mineCount) % shared.mineCount]);
  turnLights(true);
}

// A and B are never the same color. The remote works with two colors, so the rest of the theme drops
static void stepColor(uint8_t slot) {
  if (!shared.favorites) endDemo(false, false);
  shared.themeSize = 2;
  shared.themeSmooth = false;
  Segment& seg = strip.getMainSegment();
  int k = -1;
  for (int i = 0; i < 9; i++) if (BASIC[i] == (seg.colors[slot] & 0xFFFFFF)) k = i;
  do k = (k + 1) % 9; while (BASIC[k] == (seg.colors[1 - slot] & 0xFFFFFF));
  seg.setColor(slot, BASIC[k]);
}

// 10, 20, 30 ... 100%. by = 1 or -1 stops at the ends, 0 goes around: after 100 comes 10. The same steps as lvl() in js/remote.js
static void stepTune(int which, int by) {
  Segment& seg = strip.getMainSegment();
  const uint8_t number = toNumber(seg.mode);
  if (!(which ? startOf(number).intensity : startOf(number).speed)) return; // it has no such setting
  uint8_t v = which ? seg.intensity : seg.speed;
  const int step = by < 0 ? max(1, (int)ceilf(v / 25.5f - 0.03f) - 1) : (int)(v / 25.5f + 0.03f) + 1;
  v = ((step > 10 ? (by ? 10 : 1) : step) * 51 + 1) / 2;
  if (which) seg.intensity = v; else seg.speed = v;
}

// When the night moves on by itself. Changing it starts over, without a delay
static void useNightMode(uint8_t mode) {
  if (mode == shared.nightMode) return;
  shared.nightMode = mode;
  shared.delay = 0;
  shared.timerSince = millis();
  shared.nextNightAt = 0;
  shared.askDelay.on = false;
}

// A sunset went by, or 24 hours. After night 8 everything stays on, until someone sets another night
static void nightPassed() { if (shared.night < 8) shared.night++; }

// Power save on or off. Off brings back what was before it
static void useSaving(bool on) {
  if (on == (shared.saving == ECO)) return;
  shared.saving = on ? ECO : NO_SAVING;
  if (on) { shared.levelBefore = shared.level; askRowAgain(); return; }
  shared.level = shared.levelBefore;
  shared.bulbs = true;
  if (rowKeepsOff()) wantLights(true);
}

static void startMine() {
  shared.mineCount = 0;
  for (uint8_t number : START_MINE) if (isEffect(number)) shared.mine[shared.mineCount++] = number;
}

// One of the sizes, with everything that belongs to it. Calibration belongs to one size
static void useSize(uint8_t size) {
  shared.size = size;
  useShape(PRESETS[size < ONE_BRANCH ? size : 0]);
  for (Adjust& a : shared.adjust) a = Adjust();
}

// Another shape brings other built-in LED counts. Sections that were counted or changed by hand keep the LEDs they have
static void changeShape(const Shape& shape) {
  int had[SECTIONS];
  for (int k = 0; k < SECTIONS; k++) { const int i = lineOf(shared.model, k); had[k] = i < 0 ? -1 : countOf(shared.model, i, shared.adjust); }
  useShape(shape);
  for (int k = 0; k < SECTIONS; k++) {
    Adjust& a = shared.adjust[k];
    const int i = lineOf(shared.model, k);
    if (i < 0) a = Adjust();
    else if (had[k] >= 0 && (a.counted || a.more)) a.more = had[k] - shared.model.s[i].count;
  }
}

// Everything back to new, except what kind of strips it has, the log, and the size where no switch decides it
static void resetAll() {
  shared.resetMark = esp_random() | 1;
  shared.demo = 0;
  shared.favorites = false;
  shared.night = 1;
  shared.level = 5;
  shared.themeSmooth = false;
  const uint32_t start[2] = {START_A, START_B};
  useColors(start, 2);
  useNightMode(AT_SUNSET);
  shared.delay = 0;
  memcpy(shared.lightAt, LIGHT_AT, sizeof(shared.lightAt));
  shared.saving = NO_SAVING;
  shared.schedule = Schedule();
  shared.battery = Battery();
  shared.levelBefore = 5;
  shared.bulbs = true;
  useTunes(nullptr);
  shared.lockRemotes = shared.lockBox = false;
  forgetAllSeen();
  shared.hotPlug = 0;
  shared.alarmOn = false;
  startMine();
  setPairing(false);
  setPaired(Paired());
  leaveHomeWifi();
  show(18);
  useSize(shared.size);
  const bool noSwitch = shared.pins[PIN_SIZE_SWITCH] < 0;
  memcpy(shared.pins, FACTORY_PINS, sizeof(shared.pins));
  if (noSwitch) shared.pins[PIN_SIZE_SWITCH] = -1; // or an unconnected switch would change the size
  readSizeSwitchAgain(); // the switch decides the size again
  forgetSelfCheck();     // starts like a new menorah: self-check, then the visual check
  wantLights(true);
}

// Another part of the day begins, see saving.h
static void applyRow(const SaveRow& row) {
  if (row.on) { shared.level = row.level; shared.bulbs = row.bulbs; }
  wantLights(row.on);
  changed();
}

// Something is different about the current, or normal again. Not saved, a start begins with 0
// More about the power, see PowerFlag. Not saved either
static void applyFlags(uint16_t flags) { shared.flags = flags; }

static void applyHotPlug(uint16_t sections) {
  shared.hotPlug |= sections;
  saveSoon();
}

static void applyAnomaly(int8_t anomaly, AnomalyKind kind) {
  shared.anomaly = anomaly;
  shared.anomalyKind = kind;
  shared.anomalyCount++;
}

// New firmware comes in, and WLED takes the lights apart: from here on the look is saved from shared.h, not from the lights
static void keepLook() {
  const Segment& seg = strip.getMainSegment();
  shared.effect = nowOn();
  if (shared.demo && !shared.favorites) { shared.themeSize = shared.before.size; shared.themeSmooth = shared.before.smooth; memcpy(shared.savedColor, shared.before.color, sizeof(shared.savedColor)); }
  else for (int i = 0; i < shared.themeSize; i++) shared.savedColor[i] = i < 2 ? seg.colors[i] & 0xFFFFFF : shared.moreColors[i - 2];
  shared.demo = 0;
  shared.favorites = false;
}

static void apply(const Change& c);

static void carryOut(int step) {
  switch (step) {
    case TURN_ON:     wantLights(true); break;
    case TURN_OFF:    wantLights(false); break;
    case BRIGHTER:    if (shared.level < 5) shared.level++; break;
    case DIMMER:      if (shared.level > 0) shared.level--; break;
    case NEXT_NIGHT:  shared.night = (shared.night + 1) % 9; shared.bulbs = true; shared.showNight.start(2000); break;
    case EFFECT_BACK: stepEffect(-1); break;
    case EFFECT_NEXT: stepEffect(1); break;
    case FASTER:      stepTune(0, 1); break;
    case SLOWER:      stepTune(0, -1); break;
    case INTENSITY:   stepTune(1, 0); break;
    case COLOR_A:     stepColor(0); break;
    case COLOR_B:     stepColor(1); break;
    case DIMMER_ROUND:    shared.level = shared.level ? shared.level - 1 : 5; break;
    case NIGHT_BY_HAND:   useNightMode(BY_HAND); break;
    case NIGHT_AT_SUNSET: useNightMode(AT_SUNSET); shared.askDelay.start(10000); break;
    case NIGHT_EVERY_24H: useNightMode(EVERY_24H); shared.askDelay.start(10000); break;
    case NEXT_DELAY:      shared.delay = (shared.delay + 1) % 9; shared.askDelay.start(10000); break;
    case SAVING_OFF:      useSaving(false); break;
    case SAVING_ECO:      shared.schedule.timed = false; shared.schedule.part[ROW_DAY].on = false; useSaving(true); break; // eco = by day and night, off by day
    case HARD_RESET: { Change c; c.reset = true; apply(c); shared.flash.start(5000); return; } // the same as on the Advanced page
    case MEASURE:         startCalibration(); return;
    case CHECK_ALL:       startSelfCheck(false); return;
    case VISUAL_ALL:      wantVisual(); return;
    case VISUAL_STOP:     stopVisual(); return;
    case CHECK_STOP:      cancelSelfCheck(); return;
    case USE_LENGTHS:
    case USE_MATCHING: {
      Change c;
      if (!lengthsFound(c.adjust, step == USE_MATCHING)) return;
      c.hasAdjust = true;
      apply(c);
      leave(MEASURE); // the table was for the lengths from before
      return;
    }
    case RESTART:         doReboot = true; return;
    case NEXT_IN_DEMO: if (shared.demo) { if (!shared.favorites) playNext(); else if (!playFavorite()) endDemo(true, true); lightsChanged(); } return; // not saved: that would wear out the memory chip
    case NIGHT_PASSED: // the timer. The delay was only for the first time
      if (shared.nightMode != EVERY_24H) return;
      shared.timerSince += timerLength();
      shared.delay = 0;
      nightPassed();
      break;
    case SUNSET:
      shared.dark = true;
      shared.nightfallAt = clockNow();
      if (shared.nightMode != AT_SUNSET) return;
      if (shared.delay) shared.delay--; else nightPassed();
      break;
    case CANDLE_TIME: // calendar.h. The lights go on too, if they were off
    case DATE_SAYS:
      if (shared.nightMode != BY_DATE || !knowsDate()) return;
      shared.night = nightByDate(localMinutes());
      if (step == CANDLE_TIME) wantLights(true);
      break;
    case STARTS_DARK: shared.dark = true; return;
    case SUNRISE:     shared.dark = false; return;
    default: return;
  }
  changed();
}

static void apply(const Change& c) {
  const bool setup = c.reset || c.size >= 0 || c.hasShape || c.strip >= 0 || c.white >= 0 || c.skip >= 0 || c.limit >= 0 || c.hasAdjust || c.hasPins;
  if (setup) { endTool(); restartCalibration(); } // a tool starts again by itself, on the new lines
  if (c.reset) resetAll();
  if (c.size >= 0 && c.size != shared.size) useSize(c.size);
  if (c.hasShape && shared.size < ONE_BRANCH) changeShape(c.shape);
  if (c.hasAdjust) for (int i = 0; i < SECTIONS; i++) shared.adjust[i] = c.adjust[i];
  if (c.hasPins) memcpy(shared.pins, c.pins, sizeof(shared.pins));
  if (c.order >= 0) {
    for (size_t i = 0; i < BusManager::getNumBusses(); i++) BusManager::getBus(i)->setColorOrder(c.order);
    toolLeavesOrder(c.order);
  }
  if (setup) {
    StripWish wish;
    wish.type = c.strip; wish.white = c.white; wish.skip = c.skip; wish.limit = c.limit;
    layLines(wish);
    shared.rebuild = true;
  }
  // Favorites goes on with other colors. The demo ends when someone picks an effect (its own theme comes back), a color (it stays on this effect), or stops it (both come back)
  if (c.demo == 0 || (c.colorCount && !shared.favorites)) endDemo(c.effect < 0 && !c.colorCount, !c.colorCount);
  if (c.colorCount) useColors(c.color, c.colorCount);
  if (c.smooth >= 0) shared.themeSmooth = c.smooth;
  if (c.mineCount) { memcpy(shared.mine, c.mine, sizeof(shared.mine)); shared.mineCount = c.mineCount; }
  if (c.effect >= 0) choose(c.effect);
  else if (c.demo > 0) startDemo(c.favorites);
  Segment& seg = strip.getMainSegment();
  if (c.speed >= 0) seg.speed = c.speed;
  if (c.intensity >= 0) seg.intensity = c.intensity;
  if (c.hasPaired) setPaired(c.paired);
  if (c.pairing >= 0) setPairing(c.pairing);
  if (c.level >= 0) shared.level = c.level;
  if (c.night >= 0) { shared.night = c.night; shared.bulbs = true; shared.showNight.start(2000); }
  if (c.nightMode >= 0) useNightMode(c.nightMode);
  if (c.hasLightAt) memcpy(shared.lightAt, c.lightAt, sizeof(shared.lightAt));
  if (c.delay >= 0 && (shared.nightMode == AT_SUNSET || shared.nightMode == EVERY_24H)) shared.delay = c.delay;
  if (c.hasSchedule) shared.schedule = c.schedule;
  if (c.hasBattery) shared.battery = c.battery;
  if (c.saving >= 0) useSaving(c.saving > 0);
  if (c.lockRemotes >= 0) shared.lockRemotes = c.lockRemotes;
  if (c.lockBox >= 0) shared.lockBox = c.lockBox;
  if (c.sunLevel >= 0) shared.sunLevel = c.sunLevel;
  if (c.shunt > 0) shared.shunt = c.shunt;
  if (c.hasTunes) useTunes(c.tune);
  if (c.alarm >= 0) shared.alarmOn = c.alarm;
  for (int i = 0; i < c.seenCount; i++) if (c.seen[i] == 207) shared.hotPlug = 0; else useSeen(c.seen[i]); // 207 is about a moment, so that ends it
  if (c.wifi > 0) joinHomeWifi(c.wifiName, c.wifiPass);
  else if (!c.wifi) leaveHomeWifi();
  if (c.on >= 0) wantLights(c.on > 0);
  changed();
}
