#pragma once
// Count LEDs, line up the lights and the alignment check: what the page asked for, and lighting it

/*
 * The tools on the Advanced page light the real strips, whatever the lights were doing. Settings are not touched.
 * POST /tool  s=8&n=20    Count LEDs: the first 20 of section 8
 *             s=8&v=...   Line up the lights: a level line on the whole menorah, section 8 in yellow. v = the settings being tried, see readAdjust
 *             a=0         The alignment check (Aharon, Jan 1): only to look at. 0 = level lines a few rows apart, all moving up together, 1 = upright lines, all moving left to right.
 *                         2 to 9 one level line each, still, from low to high, 10 to 17 one upright line each, from left to right, to find where a bend is. The page moves the steps on.
 *                         The same drawing is alnC() in line_up.js
 *             e=1         The ends check (Aharon, Jan 1): a red dot on the lowest and the highest LED of every branch and the stem, so you see that each end is where it should be
 *             nothing     stop
 * The page repeats this every 2 seconds. If it goes quiet, the menorah goes back to normal by itself.
 * While counting or lining up, the section's line is made longer than its set length, so a longer strip works too. That is never saved.
 */
static Tool tool;                       // what is lit now
static std::vector<Pixel> tried;        // LINE_UP: the map with the settings being tried
static int16_t  triedFirst[SECTIONS];
static unsigned countFrom = 0;          // the first LED it counts
static int      countLine = -1;         // the data line that is made longer now
static bool     wasOff = false;         // lights were off before counting
static std::vector<BusConfig> lines;    // the data lines as they are set, to go back to

static bool toolOn() { return tool.kind != NO_TOOL; }
constexpr int ALIGN_MOVING = 2, ALIGN_LINES = 8, ALIGN_STEPS = ALIGN_MOVING + 2 * ALIGN_LINES; // the two moving steps, then the still lines: level ones, and as many upright ones
constexpr float ALIGN_LEVEL = 0.03f, ALIGN_UPRIGHT = 0.04f;   // how thick, in the map's measures (height 0 to 1, width -1 to 1)
constexpr float ALIGN_GAP_Y = 1 / 6.0f, ALIGN_GAP_X = 0.4f;   // how far apart the moving lines are
constexpr uint32_t ALIGN_PERIOD = 3000;                      // ms for the moving lines to move on by one gap

// how far p is from the nearest of lines every gap apart, moved on by off
static float toLines(float p, float off, float gap) { float d = fmodf(p - off, gap); if (d < 0) d += gap; return min(d, gap - d); }

static void turnLights(bool on) { if (on != (bri > 0)) toggleOnOff(); }

// Starts the data lines again with one of them long enough to count on. -1 = all as they are set.
// This goes around WLED's settings on purpose, so nothing of it is saved.
static int      longerBy = 0;           // by so many LEDs
static void stretch(int line, int more = COUNT_MAX + 1) {
  if (line == countLine && (line < 0 || more == longerBy)) return;
  countLine = line;
  longerBy = more;
  busConfigs = lines;
  unsigned moved = 0;
  for (int i = 0; i < (int)busConfigs.size(); i++) {
    busConfigs[i].start += moved;
    if (i != line) continue;
    const unsigned room = busConfigs[i].count + more;
    moved = room - busConfigs[i].count;
    busConfigs[i].count = room;
  }
  strip.finalizeInit();
  BusManager::setBrightness(scaledBri(bri));
}

static unsigned busLength(int line) { return lines[line].count + (line == countLine ? longerBy : 0); }
// For self_check.h: the line that is longer now, how many LEDs it has, and the first LED after it
static unsigned longLength() { return busLength(countLine); }
static unsigned longEnds() { return lines[countLine].start + longLength(); }
// What changes in the meantime, for when the tool ends
static void toolLeaves(bool on) { wasOff = !on; }
static void toolLeavesOrder(uint8_t order) { for (BusConfig& line : lines) line.colorOrder = order; }
static bool toolLeavesOn() { return !wasOff; }

static void startTool(ToolKind kind) {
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
  tool.kind = kind;
  wasOff = bri == 0;
  turnLights(true);
}

// Finds the section's data line and its first LED after the bulb, and makes that line longer
static void aim(uint8_t section) {
  int line = 0;
  countFrom = shared.bulbFirst;
  if (!shared.oneStrip) {
    const int k = lineOf(shared.model, section);
    if (k < 0 || lineFirst[k] < 0) { countFrom = 0xFFFF; stretch(-1); return; } // no such line: nothing to light
    countFrom = lineFirst[k] + bulbOf(shared.model, k, shared.adjust);
    for (int i = 0; i < (int)lines.size(); i++) if (lineFirst[k] >= (int)lines[i].start) line = i;
  }
  stretch(line);
}

static void endTool() {
  if (!toolOn()) return;
  stretch(-1);
  tool = Tool();
  if (wasOff) turnLights(false);
}

static void runTool() {
  if (tool.kind == SELF_CHECK) return;
  Adjust now[SECTIONS];
  bool fresh = tool.kind != LINE_UP;
  const Tool t = toolWanted(now, fresh);
  if (fresh) buildMap(0, now, tried, triedFirst);
  if (t.kind == tool.kind && t.section == tool.section) { tool.n = t.n; return; }
  if (!t.kind) endTool();
  else {
    if (!toolOn()) startTool((ToolKind)t.kind);
    if (t.kind == ALIGN || t.kind == ENDS) stretch(-1); // all lines as they are set
    else aim(t.section);
    tool = t;
  }
  stateChanged = true;
  stateUpdated(CALL_MODE_BUTTON);
}

static bool nextStarts(int k, int pixel) {
  for (int i = k + 1; i < SECTIONS; i++) if (triedFirst[i] >= 0) return pixel >= triedFirst[i];
  return false;
}

static void drawTool() {
  const unsigned n = strip.getLengthTotal();
  const uint32_t white = RGBW32(255, 255, 255, 0);
  if (tool.kind == COUNT) { // only the counted LEDs: the last one red, every 10th blue, the others a soft white
    for (unsigned i = 0; i < n; i++) {
      const unsigned k = i < countFrom ? 0 : i - countFrom + 1;
      strip.setPixelColor(i, k == 0 || k > tool.n ? BLACK : k == tool.n ? RGBW32(255, 0, 0, 0) : k % 10 ? RGBW32(110, 110, 110, 0) : RGBW32(0, 60, 255, 0));
    }
    return;
  }
  for (unsigned i = 0; i < n; i++) strip.setPixelColor(i, BLACK);
  if (tool.kind == ALIGN) {
    const int st = tool.n;
    const float moved = (float)fmod(millis() / (double)ALIGN_PERIOD, 1.0);
    for (unsigned i = 0; i < n; i++) {
      const Pixel p = pixelAt(i, n);
      bool on;
      if (st == 0) on = toLines(p.y, moved * ALIGN_GAP_Y, ALIGN_GAP_Y) < ALIGN_LEVEL;
      else if (st == 1) on = toLines(p.x, moved * ALIGN_GAP_X, ALIGN_GAP_X) < ALIGN_UPRIGHT;
      else if (st < ALIGN_MOVING + ALIGN_LINES) on = fabsf(p.y - (st - ALIGN_MOVING + 1.0f) / (ALIGN_LINES + 1)) < ALIGN_LEVEL;
      else on = fabsf(p.x - (-1 + 2 * (st - ALIGN_MOVING - ALIGN_LINES + 1.0f) / (ALIGN_LINES + 1))) < ALIGN_UPRIGHT;
      if (on) strip.setPixelColor(i, white);
    }
    return;
  }
  if (tool.kind == ENDS) { // the lowest and the highest LED of every arm, bulbs left out
    int low[9], high[9];
    for (int a = 0; a < 9; a++) low[a] = high[a] = -1;
    for (unsigned i = 0; i < n; i++) {
      const Pixel p = pixelAt(i, n);
      if (p.bulb || p.arm > 8) continue;
      if (low[p.arm] < 0 || p.u < pixelAt(low[p.arm], n).u) low[p.arm] = i;
      if (high[p.arm] < 0 || p.u > pixelAt(high[p.arm], n).u) high[p.arm] = i;
    }
    for (int a = 0; a < 9; a++) {
      if (low[a] >= 0) strip.setPixelColor(low[a], RGBW32(255, 0, 0, 0));
      if (high[a] >= 0) strip.setPixelColor(high[a], RGBW32(255, 0, 0, 0));
    }
    return;
  }
  const Model& m = shared.model;
  const float level = (96.5f + 4 * sinf((float)fmod(millis() / 1100.0, TWO_PI))) / 120;
  // the line in hand is longer now, so the lines after it moved
  const unsigned longEnd = countLine < 0 ? n : lines[countLine].start + lines[countLine].count, moved = countLine < 0 ? 0 : COUNT_MAX + 1;
  for (int k = 0; k < m.sections; k++) {
    if (triedFirst[k] < 0) continue;
    const bool mine = sectionOf(m, k) == tool.section;
    if (!mine && shared.oneStrip) continue;
    const int bulb = bulbOf(m, k, shared.adjust), length = countOf(m, k, shared.adjust) + bulb; // what is really connected to the other lines
    for (int i = bulb; triedFirst[k] + i < (int)tried.size() && (k == m.sections - 1 || !nextStarts(k, triedFirst[k] + i)); i++) {
      if (!mine && i >= length) break;
      unsigned at = mine ? countFrom + i - bulb : lineFirst[k] + i;
      if (!mine && at >= longEnd) at += moved;
      if (at >= n) break;
      const bool on = fabsf(tried[triedFirst[k] + i].y - level) < 1 / 60.0f;
      strip.setPixelColor(at, mine ? (on ? RGBW32(255, 200, 0, 0) : RGBW32(60, 42, 0, 0)) : on ? white : BLACK);
    }
  }
}
