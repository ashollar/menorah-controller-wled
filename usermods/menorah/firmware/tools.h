#pragma once
// Count LEDs, line up the lights and the alignment check: what the page asked for, and lighting it

/*
 * The tools on the Advanced page light the real strips, whatever the lights were doing. Settings are not touched.
 * POST /tool  s=8&n=20    Count LEDs: the first 20 of section 8
 *             s=8&v=...   Line up the lights: a level line on the whole menorah, section 8 in yellow. v = the settings being tried, see readAdjust
 *             nothing     stop
 * The visual check (Aharon, Jan 1) is not asked for here: POST /menorah visual=1 from Advanced, and by itself after the self-check of a new menorah's first start
 * or after a hard reset. It runs on its own, nothing to press, only to look at: 10 seconds of level lines a few rows apart, all moving up, 10 seconds of upright lines,
 * all moving left to right, then 10 seconds of the ends of every data line (Aharon, Jan 1): its first and last LED green, and red on the one after the last
 * and on the one before the first, but never on the bulb: that one is the last LED to skip at the start (the buffer), so it only shows when there is one.
 * For that part every line is a little longer: the LEDs to skip are lit too, and one more at the end. So a strip that is longer than set shows its red,
 * one that is shorter misses its green, and a wrong number of LEDs to skip shows as red or green in the wrong place.
 * A bend, a step or a gap in a line means that strip needs Line up the lights. The preview draws the same, without the LEDs past the ends, see visualC() in line_up.js.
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
constexpr uint32_t VISUAL_PART = 10000;                       // ms for each of the three parts of the visual check
constexpr float VISUAL_LEVEL = 0.03f, VISUAL_UPRIGHT = 0.04f; // how thick a line is, in the map's measures (height 0 to 1, width -1 to 1)
constexpr float VISUAL_GAP_Y = 1 / 6.0f, VISUAL_GAP_X = 0.4f; // how far apart the lines are
constexpr uint32_t VISUAL_MOVE = 3000;                        // ms for the lines to move on by one gap
static uint32_t visualSince = 0;
static bool visualWanted = false;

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

// For the ends of the visual check: every line starts with its LEDs to skip, lit like any other, and has one LED more at the end. Nothing of it is saved
constexpr int ENDS_LINES = -2;
static std::vector<uint8_t> endsBulb; // for each line: 1 = its first LED after the ones to skip is a bulb. Taken before the lines change
static void stretchEnds() {
  if (countLine == ENDS_LINES) return;
  const Model& m = shared.model;
  endsBulb.assign(lines.size(), 0);
  for (int i = 0; i < (int)lines.size(); i++) {
    if (shared.oneStrip) endsBulb[i] = shared.bulbFirst;
    else for (int k = 0; k < m.sections; k++) if (lineFirst[k] == (int)lines[i].start) endsBulb[i] = bulbOf(m, k, shared.adjust);
  }
  countLine = ENDS_LINES;
  longerBy = 0;
  busConfigs = lines;
  unsigned at = 0;
  for (BusConfig& c : busConfigs) { c.start = at; c.count += c.skipAmount + 1; c.skipAmount = 0; at += c.count; }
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
  if (tool.kind == VISUAL) {
    if (millis() - visualSince >= 2 * VISUAL_PART && millis() - visualSince < 3 * VISUAL_PART) stretchEnds(); // here, not while drawing: it starts the lines again
    if (millis() - visualSince < 3 * VISUAL_PART) return;
    endTool(); // over: back to what it was
    stateChanged = true;
    stateUpdated(CALL_MODE_BUTTON);
    return;
  }
  Adjust now[SECTIONS];
  bool fresh = tool.kind != LINE_UP;
  const Tool t = toolWanted(now, fresh);
  if (fresh) buildMap(0, now, tried, triedFirst);
  if (t.kind == tool.kind && t.section == tool.section) { tool.n = t.n; return; }
  if (!t.kind) endTool();
  else {
    if (!toolOn()) startTool((ToolKind)t.kind);
    aim(t.section);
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
  if (tool.kind == VISUAL) {
    const uint32_t at = millis() - visualSince;
    const int part = min(2, (int)(at / VISUAL_PART));
    if (part < 2) {
      const float moved = (float)(at % VISUAL_MOVE) / VISUAL_MOVE;
      for (unsigned i = 0; i < n; i++) {
        const Pixel p = pixelAt(i, n);
        if (part == 0 ? toLines(p.y, moved * VISUAL_GAP_Y, VISUAL_GAP_Y) < VISUAL_LEVEL : toLines(p.x, moved * VISUAL_GAP_X, VISUAL_GAP_X) < VISUAL_UPRIGHT)
          strip.setPixelColor(i, white);
      }
      return;
    }
    if (countLine != ENDS_LINES) return; // the longer lines come in the next round of the loop
    unsigned first = 0;
    for (int i = 0; i < (int)lines.size() && i < (int)endsBulb.size(); i++) {
      const unsigned skip = lines[i].skipAmount, count = lines[i].count;
      const int bulb = endsBulb[i];
      if ((int)count > bulb) {
        strip.setPixelColor(first + skip + bulb, RGBW32(0, 255, 0, 0));  // the first LED of the strip
        strip.setPixelColor(first + skip + count - 1, RGBW32(0, 255, 0, 0)); // the last one
      }
      strip.setPixelColor(first + skip + count, RGBW32(255, 0, 0, 0)); // the one after the last
      if (skip) strip.setPixelColor(first + skip - 1, RGBW32(255, 0, 0, 0)); // the last one to skip, before the bulb or the first LED
      first += skip + count + 1;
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

// the visual check, see the top. It waits until nothing else is lit
static void wantVisual() { if (tool.kind != SELF_CHECK && tool.kind != VISUAL) visualWanted = true; }
static bool visualWaits() { return visualWanted; } // self_check.h starts it once nothing else runs: no tool, no calibration of the current
static void startVisual() {
  visualWanted = false;
  if (toolOn()) return;
  startTool(VISUAL);
  stretch(-1);
  visualSince = millis();
  stateChanged = true;
  stateUpdated(CALL_MODE_BUTTON);
}
static void stopVisual() { visualWanted = false; if (tool.kind == VISUAL) { endTool(); stateChanged = true; stateUpdated(CALL_MODE_BUTTON); } }
static long visualAt() { return tool.kind == VISUAL ? (long)(millis() - visualSince) : visualWanted ? 0 : -1; } // ms since it started, for the page. -1 = not now
