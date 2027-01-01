#pragma once
// Measures what every bulb and every branch takes, right after the plug goes in. It is also the test of the wiring: everything lights by itself, once.

/*
 * Order: from right to left, seen from the front, with the shamash in its place in the middle.
 *   1. everything dark, for the idle current   2. each bulb alone   3. each branch alone in red, then green, blue, and white if the strip has a white LED
 * Then the lights go on as they were set. About 0.1 seconds for each step: the first part to settle, the average of the rest counts.
 * On the 10 ft the stem and the top that comes off are two steps, because the top can be gone without the stem.
 * The table is saved in a file of its own, and only used while the menorah is built as it was then (layoutNow()).
 * A branch that adds nothing is missing. The table says so, but keeps what that branch took the last time, so the rest can go on working with it. If it was never there,
 * it gets what the others take for as many LEDs. Which ones are missing is left as a request, for branch_watch.h.
 * When: at every start, if there is a power meter. And from the button on the Advanced page, POST /menorah measure=1, also without a meter: then it only lights.
 */
static Tune measureAtStart = {0, 1, 1}, stepTime = {50, 2000, 100}, settleTime = {10, 1000, 40}, idleTime = {100, 5000, 500}; // ms, the last three

static Tune leastBranch = {1, 1000, 30}; // mA: a branch that takes less than this in all colors together is missing
static Tune boxTakes = {0, 2000, 100};   // mA: the part of idle that isn't the strips, but the controller and the converter

static const char CURRENTS_FILE[] = "/menorah-currents.bin";
constexpr uint32_t CURRENTS_MAGIC = 0x43555233;
constexpr int COLORS = 4; // red, green, blue, white
static const uint8_t RIGHT_TO_LEFT[SECTIONS] = {8, 7, 6, 5, 9, 4, 3, 2, 1, 0}; // sections, 9 = the top, 4 = the stem

struct CurrentTable { // all in mA. Everything but idle is what comes on top of idle
  uint32_t magic, layout, madeAt;   // madeAt = the time, 0 = not known
  float idle;                       // all dark, with every branch on it
  float bulb[SECTIONS];
  float branch[SECTIONS][COLORS];   // all its LEDs at full in one color
  uint32_t missing, deadBulbs;      // one bit for each section
  uint32_t check;
};
static CurrentTable currents = {};  // magic = 0: there is none
enum NoTable : uint8_t { TABLE_MADE, NO_METER, METER_SILENT, ONE_STRIP, NOBODY };
static NoTable noTable = TABLE_MADE; // why the last calibration made no table, for the log
static uint32_t calibrationsDone = 0;
static uint32_t currentsMade = 0;   // counts up with every new table, so others notice

static uint32_t checkOf(const CurrentTable& t) {
  const uint8_t* b = (const uint8_t*)&t;
  uint32_t sum = CURRENTS_MAGIC;
  for (size_t i = 0; i < offsetof(CurrentTable, check); i++) sum = sum * 33 + b[i];
  return sum;
}

// ---- the lines as they are now
static int lineFor(int section) { const int i = shared.oneStrip ? -1 : lineOf(shared.model, section); return i >= 0 && lineFirst[i] >= 0 ? i : -1; } // -1 = this menorah doesn't have it, or no pin
static const Bus* busOf(int line) {
  int k = 0;
  for (int i = 0; i < line; i++) k += shared.pins[i] >= 0;
  return BusManager::getBus(k);
}
static bool hasWhite() { const Bus* bus = BusManager::getBus(0); return bus && Bus::hasWhite(bus->getType()); }

static uint32_t layoutNow() { // another number for another menorah: size, LEDs, bulbs, strips, resistor
  uint32_t sum = shared.stripType * 7 + shared.white * 131 + shared.shunt * 1009 + shared.skip * 5003;
  for (int k = 0; k < SECTIONS; k++) {
    const int i = lineFor(k);
    sum = sum * 31 + (i < 0 ? 0 : countOf(shared.model, i, shared.adjust) * 2 + bulbOf(shared.model, i, shared.adjust) + 1);
  }
  return sum;
}
static bool currentsFit() { return currents.magic == CURRENTS_MAGIC && currents.layout == layoutNow(); }

// What the four LEDs in a pixel really get, 0-255: after WLED's correction for the eye, and what it does with the white one (autoWhiteCalc() in bus_manager.cpp)
static inline void channelsOf(uint32_t c, bool whiteLed, uint8_t* to) {
  uint8_t r = R(c), g = G(c), b = B(c), w = W(c);
  if (gammaCorrectCol) { r = gamma8(r); g = gamma8(g); b = gamma8(b); w = gamma8(w); }
  if (!whiteLed) w = 0;
  else if (shared.white == RGBW_MODE_MAX) w = max(r, max(g, b));
  else if (shared.white != RGBW_MODE_MANUAL_ONLY && !(shared.white == RGBW_MODE_DUAL && w)) {
    w = min(r, min(g, b));
    if (shared.white == RGBW_MODE_AUTO_ACCURATE) { r -= w; g -= w; b -= w; }
  }
  to[0] = r; to[1] = g; to[2] = b; to[3] = w;
}

// WLED dims a line that would go over its limit, by its own estimate. 0-1, the same math as estimateCurrent() and applyBriLimit() in bus_manager.cpp.
// sum = of all channels of all pixels, highest = of the highest of red, green and blue of all pixels
static float limiterOf(const Bus* bus, uint32_t sum, uint32_t highest, bool whiteLed) {
  const uint32_t each = bus->getLEDCurrent(), most = bus->getMaxCurrent(), n = bus->getLength();
  if (!each || !most) return 1;
  if (most <= n) return 1 / 255.0f;
  const uint32_t estimate = (uint64_t)(each == 255 ? highest * 3 : sum) * (each == 255 ? 12 : each) / (whiteLed ? 1020 : 765) + n;
  return estimate > most ? min(1.0f, (most * 255 / estimate + 1) / 255.0f) : 1;
}

// ---- the sequence
enum Pass : uint8_t { PASS_IDLE, PASS_BULB, PASS_RED, PASS_GREEN, PASS_BLUE, PASS_WHITE };
struct CalStep { uint8_t pass, section; };
struct Calibration {
  bool on = false, ready = false;    // ready = the lines are up and the brightness is there, so the steps run
  bool offAfter = false;             // the lights were off before
  bool failed = false, marked = false;
  uint32_t since = 0, drawnAt = 0;   // drawnAt: when this step was really lit. 0 = not yet
  size_t step = 0;
  MeterTotal mark;                   // where the average of this step starts
  uint16_t spiked = 0;               // branches that took more than FUSE_SPIKE for a moment in their own steps
  float before = 0;                  // what the step before took: its tail shows at the start of the next one
  std::vector<CalStep> steps;
  CurrentTable table = {};
};
static Calibration calibration;
static bool calibrating() { return calibration.on; }
// The step that is lit, for the page, that is another task: the list of steps can go away any moment. pass * 256 + section
static std::atomic<uint16_t> stepShown{0};
static bool calibrationLeavesOn() { return !calibration.offAfter; }

static void askForFrame() { stateChanged = true; stateUpdated(CALL_MODE_BUTTON); strip.trigger(); }

static void startCalibration() {
  if (calibrating()) return;
  if (toolOn()) { // a page that was closed in the middle of it. One that is still open starts it again, and ends this
    leaveTool(Tool());
    endTool();
  }
  calibration = Calibration();
  calibration.on = true;
  calibration.offAfter = bri == 0;
  calibration.since = millis();
  leaveLog("calibration", "starts");
  turnLights(true);
  askForFrame();
}

static void endCalibration() {
  const bool off = calibration.offAfter;
  calibration = Calibration();
  if (off) turnLights(false);
  askForFrame();
}

static void restartCalibration() { // the menorah was set up differently in the middle of it
  if (!calibrating()) return;
  leaveLog("calibration", "starts over, the menorah was set up differently in the middle of it");
  calibration.ready = false;
  calibration.since = millis();
}

static void calibrationLeaves(bool on) { // someone pressed on or off in the middle of it. Off ends it at once, on lets it finish
  if (!calibrating()) return;
  calibration.offAfter = false;
  if (!on) endCalibration();
}

static void makeSteps() {
  std::vector<CalStep>& steps = calibration.steps;
  steps.assign(1, {PASS_IDLE, 0});
  auto isHere = [](int section) { return shared.oneStrip ? section != 9 : lineFor(section) >= 0; }; // a test strip on the bench stands in for all of them
  for (uint8_t k : RIGHT_TO_LEFT) if (isHere(k) && (shared.oneStrip ? shared.bulbFirst : bulbOf(shared.model, lineFor(k), shared.adjust))) steps.push_back({PASS_BULB, k});
  for (int pass = PASS_RED; pass <= (hasWhite() ? PASS_WHITE : PASS_BLUE); pass++) for (uint8_t k : RIGHT_TO_LEFT) if (isHere(k)) steps.push_back({(uint8_t)pass, k});
}

static uint32_t colorOf(uint8_t pass) {
  if (pass == PASS_RED) return RGBW32(255, 0, 0, 0);
  if (pass == PASS_GREEN) return RGBW32(0, 255, 0, 0);
  if (pass == PASS_BLUE) return RGBW32(0, 0, 255, 0);
  if (pass == PASS_WHITE && (shared.white == RGBW_MODE_MANUAL_ONLY || shared.white == RGBW_MODE_DUAL)) return RGBW32(0, 0, 0, 255);
  return RGBW32(255, 255, 255, 0); // the bulbs, and a white LED that WLED turns on by itself, see keep()
}

static void drawCalibration() {
  const unsigned n = strip.getLengthTotal();
  for (unsigned i = 0; i < n; i++) strip.setPixelColor(i, BLACK);
  if (!calibration.ready) return;
  const CalStep s = calibration.steps[calibration.step];
  if (s.pass != PASS_IDLE) {
    unsigned first = 0, end = n;
    bool bulb = shared.bulbFirst;
    if (!shared.oneStrip) {
      const int line = lineFor(s.section);
      bulb = bulbOf(shared.model, line, shared.adjust);
      first = lineFirst[line];
      end = min(n, first + bulb + countOf(shared.model, line, shared.adjust));
    }
    if (s.pass == PASS_BULB) end = first + 1; else first += bulb;
    for (unsigned i = first; i < end; i++) strip.setPixelColor(i, colorOf(s.pass));
  }
  if (!calibration.drawnAt) calibration.drawnAt = max(1UL, (unsigned long)millis());
}

constexpr int32_t FUSE_SPIKE = 1500; // mA over idle for a moment, then nothing: a short that tripped the branch's own fuse (Aharon, Jan 1). A guess, for the prototype
static void keep(const CalStep& s, float milliAmps, int32_t peak) { // one step is measured. peak = the most in it
  CurrentTable& t = calibration.table;
  if (detailed()) { static const char* const PASSES[] = {"dark", "bulb", "red", "green", "blue", "white"}; leaveLog("calibration", "step %u, %s of branch %d: %ld mA, most %ld", (unsigned)calibration.step, PASSES[s.pass], s.section == 9 ? 5 : 9 - s.section, lroundf(milliAmps), (long)peak); }
  if (milliAmps < 0) { calibration.failed = true; return; }
  const float before = calibration.before;
  calibration.before = milliAmps;
  if (s.pass == PASS_IDLE) { t.idle = milliAmps; return; }
  if (peak - max(t.idle, before) > FUSE_SPIKE) calibration.spiked |= 1 << s.section; // its bulb step too: the short may already show there
  float v = max(0.0f, milliAmps - t.idle);
  if (s.pass == PASS_BULB) { t.bulb[s.section] = v; return; }
  if (shared.oneStrip) return;
  uint8_t ch[COLORS];
  const bool white = hasWhite();
  const int line = lineFor(s.section);
  const uint32_t leds = countOf(shared.model, line, shared.adjust);
  channelsOf(colorOf(s.pass), white, ch);
  v /= limiterOf(busOf(line), leds * (ch[0] + ch[1] + ch[2] + ch[3]), leds * max(ch[0], max(ch[1], ch[2])), white);
  float* row = t.branch[s.section];
  if (s.pass == PASS_WHITE && ch[0]) v = max(0.0f, v - row[0] - row[1] - row[2]); // WLED can't light this white LED alone, so the three others were on with it
  row[s.pass - PASS_RED] = v;
}

static void loadCurrents() {
  CurrentTable t;
  File file = WLED_FS.exists(CURRENTS_FILE) ? WLED_FS.open(CURRENTS_FILE, "r") : File();
  if (!file) return;
  const bool ok = file.read((uint8_t*)&t, sizeof(t)) == sizeof(t) && t.magic == CURRENTS_MAGIC && t.check == checkOf(t);
  file.close();
  if (ok) currents = t;
}

static int ledsOf(int section) { const int line = lineFor(section); return line < 0 ? 0 : countOf(shared.model, line, shared.adjust); }

// What the strips and the box take when all is dark, without the branches that are gone. idlePerLed = one dark LED
static float idlePerLed() {
  float leds = 0;
  for (int k = 0; k < SECTIONS; k++) leds += ledsOf(k);
  return leds ? max(0.0f, currents.idle - boxTakes) / leds : 0;
}
static float idleNow() {
  float mA = currents.idle;
  for (int k = 0; k < SECTIONS; k++) if (shared.branches.gone >> k & 1) mA -= idlePerLed() * ledsOf(k);
  return mA;
}

static bool findMissing(CurrentTable& t) { // false = none of them took anything, so it's the meter
  auto takes = [](const CurrentTable& t, int k) { const float* c = t.branch[k]; return c[0] + c[1] + c[2] + c[3]; };
  const bool same = currents.magic == CURRENTS_MAGIC && currents.layout == t.layout; // the table from before is of the same menorah
  float leds = 0, each[COLORS] = {0}, bulbs = 0;
  int withBulb = 0;
  t.missing = t.deadBulbs = 0;
  for (int k = 0; k < SECTIONS; k++) {
    if (lineFor(k) < 0) continue;
    if (takes(t, k) < leastBranch) { t.missing |= 1 << k; continue; }
    leds += ledsOf(k);
    for (int q = 0; q < COLORS; q++) each[q] += t.branch[k][q];
    if (bulbOf(shared.model, lineFor(k), shared.adjust)) { bulbs += t.bulb[k]; withBulb++; }
  }
  if (!leds) return false;
  const float idleEach = max(0.0f, t.idle - boxTakes) / leds;
  for (int k = 0; k < SECTIONS; k++) {
    if (!(t.missing >> k & 1)) continue;
    const bool known = same && takes(currents, k) >= leastBranch;
    t.bulb[k] = known ? currents.bulb[k] : bulbOf(shared.model, lineFor(k), shared.adjust) && withBulb ? bulbs / withBulb : 0;
    for (int q = 0; q < COLORS; q++) t.branch[k][q] = known ? currents.branch[k][q] : each[q] / leds * ledsOf(k);
    t.idle += idleEach * ledsOf(k);
  }
  // a bulb that takes much less than the others is dead. The one in the middle of all of them is what a good one takes
  std::vector<float> all;
  for (int k = 0; k < SECTIONS; k++) if (lineFor(k) >= 0 && !(t.missing >> k & 1) && bulbOf(shared.model, lineFor(k), shared.adjust)) all.push_back(t.bulb[k]);
  if (all.size() < 3) return true;
  std::sort(all.begin(), all.end());
  const float good = all[all.size() / 2];
  if (good < 5) return true; // too little to tell
  for (int k = 0; k < SECTIONS; k++) {
    if (lineFor(k) < 0 || t.missing >> k & 1 || !bulbOf(shared.model, lineFor(k), shared.adjust) || t.bulb[k] >= good / 4) continue;
    t.deadBulbs |= 1 << k;
    t.bulb[k] = same && currents.bulb[k] >= good / 4 ? currents.bulb[k] : good;
  }
  return true;
}

static uint32_t calibrationFrom = 0; // ms, when its steps began, for the log
static void finishCalibration() {
  CurrentTable& t = calibration.table;
  leaveLog("calibration", "done: %u steps in %lu ms, %ld mA all dark%s", (unsigned)calibration.steps.size(), (unsigned long)(millis() - calibrationFrom), lroundf(t.idle), calibration.failed ? ". THE POWER METER SAID NOTHING in a step" : "");
  t.magic = CURRENTS_MAGIC;
  t.layout = layoutNow();
  t.madeAt = clockNow();
  noTable = !meterLive ? NO_METER : calibration.failed ? METER_SILENT : shared.oneStrip ? ONE_STRIP : findMissing(t) ? TABLE_MADE : NOBODY;
  calibrationsDone++;
  leaveFlag(NOBODY_THERE, noTable == NOBODY);
  if (noTable == TABLE_MADE) {
    t.check = checkOf(t);
    portENTER_CRITICAL(&requestLock); // the page may be reading it
    currents = t;
    portEXIT_CRITICAL(&requestLock);
    currentsMade++;
    leaveMissing(t.missing, t.deadBulbs, calibration.spiked);
    if (File file = WLED_FS.open(CURRENTS_FILE, "w")) { file.write((const uint8_t*)&t, sizeof(t)); file.close(); }
  }
  endCalibration();
}

// After a crash, or when the voltage dropped, it doesn't measure at the start. Or a weak battery would go around forever: measure, drop, start, measure. The table from before is still there
static bool startedBadly() {
  const esp_reset_reason_t why = esp_reset_reason();
  return why == ESP_RST_BROWNOUT || errorFlag == ERR_SYS_BROWNOUT || why == ESP_RST_PANIC || why == ESP_RST_INT_WDT || why == ESP_RST_TASK_WDT || why == ESP_RST_WDT;
}

static bool startDone = false; // it decided whether to measure at the start. Before that nothing should turn the lights off
static void stepCalibration() {
  if (!shared.started || !shared.laidOut || shared.rebuild || doInitBusses) return;
  if (!startDone) {
    startDone = true;
    loadCurrents();
    if (measureAtStart && meterLive && !startedBadly()) startCalibration();
  }
  Calibration& c = calibration;
  if (!c.on) return;
  if (toolOn()) { c.offAfter = false; endCalibration(); return; }
  if (shared.flags & HARD_SHORT) return endCalibration(); // the power doesn't come back
  const uint32_t now = millis();
  if (shared.powerCut || shared.powerSettles || !stripsOn()) { // see overcurrent.h
    if (c.ready) leaveStep("calibration", "waits, the strips' power %s. It starts over once it is back", shared.powerCut ? "is cut" : shared.powerSettles ? "was just cut" : "is off");
    c.ready = false; c.since = now; return;
  }
  if (!c.ready) {
    if (strip.getBrightness() < bri && now - c.since < 3000) return; // still fading in
    makeSteps();
    c.table = CurrentTable();
    c.spiked = 0;
    takePeak(); // only what the steps take counts
    c.failed = c.marked = false;
    c.step = 0;
    c.drawnAt = 0;
    c.ready = true;
    calibrationFrom = now;
    if (detailed()) leaveLog("calibration", "%u steps, %d ms each", (unsigned)c.steps.size(), (int)stepTime);
    strip.trigger();
    return;
  }
  if (!c.drawnAt) return;
  const uint32_t length = c.steps[c.step].pass == PASS_IDLE ? idleTime : stepTime, settle = min((uint32_t)(int)settleTime, length * 4 / 5), t = now - c.drawnAt;
  if (!c.marked && t >= settle) { c.mark = meterTotal(); c.marked = true; }
  if (t < length) return;
  const uint16_t spiked = c.spiked;
  keep(c.steps[c.step], c.marked ? milliAmpsBetween(c.mark, meterTotal()) : -1, takePeak());
  c.marked = false;
  c.drawnAt = 0;
  takePeak();
  if (c.spiked != spiked) { // a branch's own fuse just tripped: what was measured before it has that branch's idle in it. Once more from the start, it stays in spiked
    for (int k = 0; k < SECTIONS; k++) if ((c.spiked ^ spiked) >> k & 1) leaveFault("calibration", "starts over: a SPIKE in the step of branch %d, its own fuse may have tripped", k == 9 ? 5 : 9 - k);
    c.table = CurrentTable();
    c.failed = false;
    c.step = 0;
    strip.trigger();
    return;
  }
  if (++c.step >= c.steps.size()) finishCalibration(); else strip.trigger();
}

static void runCalibration() {
  stepCalibration();
  const CalStep now = calibration.ready ? calibration.steps[calibration.step] : CalStep{PASS_IDLE, 0};
  stepShown = now.pass << 8 | now.section;
}

static String currentsText() { // GET /currents. missing and dead (bulbs) = one bit for each section, their numbers are from before. rows: section, bulb, red, green, blue, white
  portENTER_CRITICAL(&requestLock);
  const CurrentTable currents = ::currents;
  portEXIT_CRITICAL(&requestLock);
  char part[150];
  snprintf(part, sizeof(part), "{\"ok\":%d,\"at\":%lu,\"white\":%d,\"idle\":%ld,\"missing\":%lu,\"dead\":%lu,\"rows\":[", currentsFit(), (unsigned long)currents.madeAt, hasWhite(), lroundf(currents.idle), (unsigned long)currents.missing, (unsigned long)currents.deadBulbs);
  String text = part;
  bool first = true;
  if (currentsFit()) for (uint8_t k : RIGHT_TO_LEFT) {
    if (lineFor(k) < 0) continue;
    const float* c = currents.branch[k];
    snprintf(part, sizeof(part), "%s[%u,%ld,%ld,%ld,%ld,%ld]", first ? "" : ",", k, lroundf(currents.bulb[k]), lroundf(c[0]), lroundf(c[1]), lroundf(c[2]), lroundf(c[3]));
    text += part;
    first = false;
  }
  text += "]}";
  return text;
}
