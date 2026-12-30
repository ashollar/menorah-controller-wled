/*
 * Beams of Light menorah, color model.
 *
 * This file runs the menorah: it does what the remote and the page ask, and draws the bulbs. The other parts are in firmware/, one file each.
 * The homepage is in page/. The only change to WLED itself is the WLED_DISABLE_BUILTIN_FX switch in FX.cpp.
 *
 * Every effect is a normal WLED effect. Its id is the number it has on the homepage. Numbers are never reused,
 * so presets and the remote's list stay right when effects are added or cut.
 *
 * Pixels run in the order of the data lines: nights 1-8, stem, top (10 ft only).
 * Pixel 0 of a line with a flame is the bulb. Effects leave it alone. The usermod draws it last.
 */

#include "wled.h"
#include "menorah_page.h" // the homepage, made from its artifact by make_page.py
#include <algorithm>
#include <atomic>
#include <vector>

// The order matters: each part uses the ones above it
#include "firmware/shape.h"
#include "firmware/wiring.h"
#include "firmware/led_map.h"
#include "firmware/effects/_shared.h"
#include "firmware/effects/patterns.h"
#include "firmware/effects/whole.h"
#include "firmware/effects/chanukah.h"
#include "firmware/effects/moving.h"
#include "firmware/effects/fire.h"
#include "firmware/effects/water.h"
#include "firmware/effects/sky.h"
#include "firmware/effect_table.h"
#include "firmware/portal.h"
#include "firmware/remote.h"
#include "firmware/tools.h"
#include "firmware/web.h"

class MenorahUsermod : public Usermod {
  uint8_t  model = 0;          // 0 = 10 ft, 1 = 6 ft, 2 = one branch on the bench
  uint8_t  level = 5;          // branch brightness, 0-5 = 0-100%. The bulbs are never dimmed by it
  uint8_t  effect = 18;        // the last one used, for after a power loss
  uint32_t savedColor[6] = {0x0028FF, 0xFFFFFF}; // the theme from before a power loss
  uint8_t  mine[MAX_MINE];     // My effects, what S3 and S4 step through
  uint8_t  mineCount = 0;
  uint8_t  tune[MAX_NUMBER + 1][2];       // speed and intensity, remembered for each effect
  bool     started = false;
  volatile bool rebuild = false;
  uint32_t saveAt = 0;         // 0 = nothing to save
  uint32_t showNightUntil = 0; // a test strip has no bulbs, so it shows the night on its first LEDs for a moment

  bool     pinsRead = false;   // pins came from the saved settings
  bool     laidOut = false;    // the data lines were checked after the start
  uint8_t  order = 0;          // color order of the strips, WLED's numbers
  int8_t   stripType = 0;      // which of STRIPS, -1 = something else was picked in WLED's own settings
  uint16_t badLines = 0;       // sections whose data line could not start, one bit each

  Tool     tool;               // what is lit now
  std::vector<Pixel> tried;    // LINE_UP: the map with the settings being tried
  int16_t  triedFirst[SECTIONS];
  unsigned countFrom = 0;      // the first LED it counts
  int      countLine = -1;     // the data line that is made longer now
  bool     counted = false;    // Count the nights finished its first round: all of tonight's bulbs are on
  bool     wasOff = false;     // lights were off before counting
  std::vector<BusConfig> lines; // the data lines as they are set, to go back to

  static constexpr uint32_t BASIC[9] = {0xFFFFFF, 0x0028FF, 0xFF0000, 0x00DC28, 0xFF5000, 0xFFB400, 0x8C00FF, 0xFF146E, 0x000000};

  bool bench() const { return strip.getLengthTotal() != pixels.size(); }

  void changed() {
    stateChanged = true;
    stateUpdated(CALL_MODE_BUTTON);
    saveAt = millis() + 5000; // saves once the pressing stops, to spare the memory chip
    if (!saveAt) saveAt = 1;
  }

  bool toolOn() const { return tool.kind != NO_TOOL; }

  // Gives every section its own data line in WLED: pin, start and length. The strip type stays as it is without newStrip, the color order always.
  // The first lines use the outputs WLED normally uses (4 on the Nano), the rest go out together through a second method.
  // WLED starts them again and saves them at the end of this loop. false = they already were like this.
  bool layLines(int newStrip = -1) {
    const Bus* now = BusManager::getBus(0);
    if (model >= ONE_BRANCH || !now) return false;
    const Model& m = MODELS[model];
    std::vector<BusConfig> want;
    // WLED starts with one 850 mA limit for everything, and counts 1 mA for every LED even when dark: with 10 lines nothing would be left to shine with.
    // So each line gets a limit of its own. It can be changed at /?wled, and is kept
    const bool firstTime = BusManager::getNumBusses() < 2;
    const uint16_t limit = firstTime ? LINE_MILLIAMPS : now->getMaxCurrent();
    const uint8_t type = newStrip < 0 ? now->getType() | (now->isOffRefreshRequired() << 7) : STRIPS[newStrip].type;
    const uint8_t milliAmps = newStrip < 0 ? now->getLEDCurrent() : STRIPS[newStrip].milliAmps;
    unsigned at = 0;
    bool same = newStrip < 0;
    for (int i = 0; i < m.sections; i++) {
      if (pins[i] < 0) continue;
      const unsigned k = want.size(), length = countOf(m, i, adjust) + m.s[i].bulb;
      uint8_t p[OUTPUT_MAX_PINS] = {(uint8_t)pins[i], 255, 255, 255, 255};
      want.emplace_back(type, p, at, length, now->getColorOrder(), false, 0, now->getAutoWhiteMode(),
                        now->getFrequency(), milliAmps, limit, k < WLED_MAX_RMT_CHANNELS ? 0 : 1);
      const Bus* bus = BusManager::getBus(k);
      uint8_t q[OUTPUT_MAX_PINS] = {255, 255, 255, 255, 255};
      if (bus) bus->getPins(q);
      if (!bus || q[0] != p[0] || bus->getStart() != at || bus->getLength() != length || bus->isReversed()) same = false;
      at += length;
    }
    if (same && want.size() == BusManager::getNumBusses()) return false;
    if (firstTime) BusManager::setMilliampsMax(0); // 0 = a limit for each line
    busConfigs = want;
    doInitBusses = true;
    return true;
  }

  void checkLines() {
    const Bus* first = BusManager::getBus(0);
    if (first) {
      order = min((int)(first->getColorOrder() & 15), 5);
      stripType = -1;
      for (int i = 0; i < STRIP_TYPES; i++) if (first->getType() == STRIPS[i].type && first->getLEDCurrent() == STRIPS[i].milliAmps) stripType = i;
    }
    uint16_t bad = 0;
    if (!oneStrip && BusManager::getNumBusses() > 1) {
      const Model& m = MODELS[model];
      for (int i = 0, k = 0; i < m.sections; i++) if (pins[i] >= 0) {
        const Bus* bus = BusManager::getBus(k++);
        if (!bus || !bus->isOk()) bad |= 1 << sectionOf(m, i);
      }
    }
    badLines = bad;
  }

  void startMine() {
    mineCount = 0;
    for (uint8_t number : START_MINE) if (isEffect(number)) mine[mineCount++] = number;
  }

  // Everything back to new, except the menorah size, and the strips' type and color order
  void resetAll() {
    night = 1;
    level = 5;
    themeSmooth = false;
    const uint32_t start[2] = {0x0028FF, 0xFFFFFF};
    useColors(start, 2);
    memset(tune, 128, sizeof(tune));
    startMine();
    setPairing(false);
    setPaired(Paired());
    show(18);
    for (Adjust& a : adjust) a = Adjust();
    memcpy(pins, FACTORY_PINS, sizeof(pins));
    turn(true);
  }

  // Starts the data lines again with one of them long enough to count on. -1 = all as they are set.
  // This goes around WLED's settings on purpose, so nothing of it is saved.
  void stretch(int line) {
    if (line == countLine) return;
    countLine = line;
    busConfigs = lines;
    unsigned moved = 0;
    for (int i = 0; i < (int)busConfigs.size(); i++) {
      busConfigs[i].start += moved;
      if (i != line) continue;
      const unsigned room = busConfigs[i].count + COUNT_MAX + 1;
      moved = room - busConfigs[i].count;
      busConfigs[i].count = room;
    }
    strip.finalizeInit();
    BusManager::setBrightness(scaledBri(bri));
  }

  void startTool() {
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
    wasOff = bri == 0;
    turn(true);
  }

  // Finds the section's data line and its first LED after the bulb, and makes that line longer
  void aim(uint8_t section) {
    int line = 0;
    countFrom = bulbFirst;
    if (!oneStrip) {
      const int k = ::lineOf(MODELS[model], section);
      if (k < 0 || lineFirst[k] < 0) { countFrom = 0xFFFF; stretch(-1); return; } // no such line: nothing to light
      countFrom = lineFirst[k] + MODELS[model].s[k].bulb;
      for (int i = 0; i < (int)lines.size(); i++) if (lineFirst[k] >= (int)lines[i].start) line = i;
    }
    stretch(line);
  }

  void endTool() {
    if (!toolOn()) return;
    stretch(-1);
    tool = Tool();
    if (wasOff) turn(false);
  }

  void runTool() {
    Tool t;
    Adjust now[SECTIONS];
    bool fresh = false;
    portENTER_CRITICAL(&pressLock);
    if (toolAsked.kind && millis() - toolAsked.at > TOOL_TIMEOUT) toolAsked = Tool(); // the page is gone
    t = toolAsked;
    if (t.kind == LINE_UP && (triedNew || tool.kind != LINE_UP)) { fresh = true; triedNew = false; for (int i = 0; i < SECTIONS; i++) now[i] = triedAsked[i]; }
    portEXIT_CRITICAL(&pressLock);
    if (fresh) buildMap(model < ONE_BRANCH ? model : 0, 0, now, tried, triedFirst);
    if (t.kind == tool.kind && t.section == tool.section) { tool.n = t.n; return; }
    if (!t.kind) endTool();
    else {
      if (!toolOn()) startTool();
      if (t.kind == TEST) stretch(-1); else aim(t.section);
      tool = t;
    }
    stateChanged = true;
    stateUpdated(CALL_MODE_BUTTON);
  }

  void drawTool() {
    const unsigned n = strip.getLengthTotal();
    const uint32_t white = RGBW32(255, 255, 255, 0);
    if (tool.kind == COUNT) { // only the counted LEDs: the last one red, every 10th blue, the others a soft white
      for (unsigned i = 0; i < n; i++) {
        const unsigned k = i < countFrom ? 0 : i - countFrom + 1;
        strip.setPixelColor(i, k == 0 || k > tool.n ? BLACK : k == tool.n ? RGBW32(255, 0, 0, 0) : k % 10 ? RGBW32(110, 110, 110, 0) : RGBW32(0, 60, 255, 0));
      }
      return;
    }
    if (tool.kind == TEST) { // one bulb, or one arm in one color. A test strip on the bench stands in for every arm
      const uint32_t color[4] = {RGBW32(255, 0, 0, 0), RGBW32(0, 255, 0, 0), RGBW32(0, 0, 255, 0), white};
      const bool bulbs = tool.n < 9;
      const int arm = bulbs ? tool.n : (tool.n - 9) / 4;
      for (unsigned i = 0; i < n; i++) {
        const bool bulb = oneStrip ? bulbFirst && i == 0 : pixels[i].bulb, mine = oneStrip || pixels[i].arm == arm;
        strip.setPixelColor(i, !mine || bulb != bulbs ? BLACK : bulbs ? white : color[(tool.n - 9) % 4]);
      }
      return;
    }
    for (unsigned i = 0; i < n; i++) strip.setPixelColor(i, BLACK);
    const Model& m = MODELS[model < ONE_BRANCH ? model : 0];
    const float level = (96.5f + 4 * sinf((float)fmod(millis() / 1100.0, TWO_PI))) / 120;
    // the line in hand is longer now, so the lines after it moved
    const unsigned longEnd = countLine < 0 ? n : lines[countLine].start + lines[countLine].count, moved = countLine < 0 ? 0 : COUNT_MAX + 1;
    for (int k = 0; k < m.sections; k++) {
      if (triedFirst[k] < 0) continue;
      const bool mine = sectionOf(m, k) == tool.section;
      if (!mine && oneStrip) continue;
      const int length = countOf(m, k, adjust) + m.s[k].bulb; // what is really connected to the other lines
      for (int i = m.s[k].bulb; triedFirst[k] + i < (int)tried.size() && (k == m.sections - 1 || !nextStarts(k, triedFirst[k] + i)); i++) {
        if (!mine && i >= length) break;
        unsigned at = mine ? countFrom + i - m.s[k].bulb : lineFirst[k] + i;
        if (!mine && at >= longEnd) at += moved;
        if (at >= n) break;
        const bool on = fabsf(tried[triedFirst[k] + i].y - level) < 1 / 60.0f;
        strip.setPixelColor(at, mine ? (on ? RGBW32(255, 200, 0, 0) : RGBW32(60, 42, 0, 0)) : on ? white : BLACK);
      }
    }
  }

  bool nextStarts(int k, int pixel) const {
    for (int i = k + 1; i < SECTIONS; i++) if (triedFirst[i] >= 0) return pixel >= triedFirst[i];
    return false;
  }

  void turn(bool on) { if (on != (bri > 0)) toggleOnOff(); }

  void show(uint8_t number) {
    Segment& seg = strip.getMainSegment();
    seg.setMode(number);
    seg.speed = tune[number][0];
    seg.intensity = tune[number][1];
  }

  void stepEffect(int by) {
    const uint8_t now = toNumber(strip.getMainSegment().mode);
    int k = -1;
    for (int i = 0; i < mineCount; i++) if (mine[i] == now) k = i;
    show(mine[k < 0 ? (by > 0 ? 0 : mineCount - 1) : (k + by + mineCount) % mineCount]);
    turn(true);
  }

  void useColors(const uint32_t* color, uint8_t n) {
    Segment& seg = strip.getMainSegment();
    seg.setColor(0, color[0]);
    seg.setColor(1, color[1]);
    for (int i = 2; i < n; i++) moreColors[i - 2] = color[i];
    themeSize = n;
  }

  // A and B are never the same color. The remote works with two colors, so the rest of the theme drops
  void stepColor(uint8_t slot) {
    if (themeSize > 2) { themeSize = 2; themeSmooth = false; }
    Segment& seg = strip.getMainSegment();
    int k = -1;
    for (int i = 0; i < 9; i++) if (BASIC[i] == (seg.colors[slot] & 0xFFFFFF)) k = i;
    do k = (k + 1) % 9; while (BASIC[k] == (seg.colors[1 - slot] & 0xFFFFFF));
    seg.setColor(slot, BASIC[k]);
  }

  // 10, 20, 30 ... 100%. by = 1 or -1 stops at the ends, 0 goes around: after 100 comes 10. The same steps as lvl() in js/remote.js
  void stepTune(int which, int by) {
    Segment& seg = strip.getMainSegment();
    const uint8_t number = toNumber(seg.mode);
    if (number > MAX_NUMBER || (which ? noIntensity(number) : noSpeed(number))) return;
    uint8_t& v = tune[number][which];
    const int step = by < 0 ? max(1, (int)ceilf(v / 25.5f - 0.03f) - 1) : (int)(v / 25.5f + 0.03f) + 1;
    v = ((step > 10 ? (by ? 10 : 1) : step) * 51 + 1) / 2;
    if (which) seg.intensity = v; else seg.speed = v;
  }

  void press(uint8_t code) {
    switch (code) {
      case B_ON: case 100:   turn(true); break;
      case B_OFF: case 101:  turn(false); break;
      case B_UP: case 102:   if (level < 5) level++; break;
      case B_DOWN: case 103: if (level > 0) level--; break;
      case B_MOON: night = (night + 1) % 9; showNightUntil = millis() + 2000; break;
      case B_S1: stepTune(1, 0); break;
      case B_S2: stepTune(0, 1); break;
      case B_S3: stepEffect(-1); break;
      case B_S4: stepEffect(1); break;
      case B_S5: stepColor(0); break;
      case B_S6: stepTune(0, -1); break;
      case B_S7: stepColor(1); break;
      default: return;
    }
    changed();
  }

  void apply(const Change& c) {
    const bool setup = c.reset || c.model >= 0 || c.strip >= 0 || c.hasAdjust || c.hasPins;
    if (setup) endTool(); // it starts again by itself, on the new lines
    if (c.reset) resetAll();
    if (c.model >= 0 && c.model != model) { model = c.model; for (Adjust& a : adjust) a = Adjust(); } // calibration belongs to one size
    if (c.hasAdjust) for (int i = 0; i < SECTIONS; i++) adjust[i] = c.adjust[i];
    if (c.hasPins) memcpy(pins, c.pins, sizeof(pins));
    if (c.order >= 0) {
      for (size_t i = 0; i < BusManager::getNumBusses(); i++) BusManager::getBus(i)->setColorOrder(c.order);
      for (BusConfig& line : lines) line.colorOrder = c.order; // for when a tool ends
    }
    if (setup) { layLines(c.strip); rebuild = true; }
    if (c.colorCount) useColors(c.color, c.colorCount);
    if (c.smooth >= 0) themeSmooth = c.smooth;
    if (c.mineCount) { memcpy(mine, c.mine, sizeof(mine)); mineCount = c.mineCount; }
    if (c.effect >= 0) show(c.effect);
    Segment& seg = strip.getMainSegment();
    const uint8_t number = min((int)toNumber(seg.mode), (int)MAX_NUMBER);
    if (c.speed >= 0) seg.speed = tune[number][0] = c.speed;
    if (c.intensity >= 0) seg.intensity = tune[number][1] = c.intensity;
    if (c.hasPaired) setPaired(c.paired);
    if (c.pairing >= 0) setPairing(c.pairing);
    if (c.level >= 0) level = c.level;
    if (c.night >= 0) { night = c.night; showNightUntil = millis() + 2000; }
    if (c.on >= 0) { if (toolOn()) wasOff = !c.on; else turn(c.on); } // while counting: for afterwards
    changed();
  }

  String colorText() const {
    const Segment& seg = strip.getMainSegment();
    String text;
    char hex[9];
    for (int i = 0; i < themeSize; i++) {
      const uint32_t c = started ? (i < 2 ? seg.colors[i] : moreColors[i - 2]) : savedColor[i];
      snprintf(hex, sizeof(hex), "%s%06x", i ? "," : "", (unsigned)(c & 0xFFFFFF));
      text += hex;
    }
    return text;
  }

  String mineText() const {
    String text;
    char number[6];
    for (int i = 0; i < mineCount; i++) { snprintf(number, sizeof(number), "%s%u", i ? "," : "", mine[i]); text += number; }
    return text;
  }

  // "18:153:128" = effect 18, speed 153, intensity 128. Effects still at 50% are left out
  String tuneText() const {
    String text;
    char part[16];
    for (const Effect& e : EFFECTS) {
      const uint8_t* t = tune[e.id];
      if (t[0] == 128 && t[1] == 128) continue;
      snprintf(part, sizeof(part), "%s%u:%u:%u", text.length() ? "," : "", e.id, t[0], t[1]);
      text += part;
    }
    return text;
  }

  void readTune(const char* text) {
    memset(tune, 128, sizeof(tune));
    while (*text) {
      long v[3];
      char* end;
      for (int k = 0; k < 3; k++) {
        v[k] = strtol(text, &end, 10);
        if (end == text || v[k] < 0 || v[k] > 255) return;
        text = *end ? end + 1 : end;
      }
      if (v[0] <= MAX_NUMBER && isEffect(v[0])) { tune[v[0]][0] = v[1]; tune[v[0]][1] = v[2]; }
    }
  }

  void sendState(AsyncWebServerRequest* request) const {
    const Segment& seg = strip.getMainSegment();
    char part[160];
    snprintf(part, sizeof(part), "{\"on\":%d,\"bri\":%u,\"night\":%u,\"fx\":%u,\"sx\":%u,\"ix\":%u,\"sm\":%d,\"lg\":%lu,\"c\":\"",
             toolOn() ? !wasOff : bri > 0, level, night, toNumber(seg.mode), seg.speed, seg.intensity, themeSmooth, (unsigned long)pressCount);
    String text = part;
    text += colorText();
    text += "\",\"mine\":\"";
    text += mineText();
    text += "\",\"cal\":\"";
    text += adjustText();
    text += "\",\"pair\":\"";
    text += pairedText();
    text += "\",\"pins\":\"";
    text += pinsText();
    snprintf(part, sizeof(part), "\",\"ft\":%d,\"co\":%u,\"st\":%d,\"board\":\"%s\",\"bad\":%u,\"one\":%d}", model == 1 ? 6 : 10, order, stripType, BOARD, badLines, oneStrip);
    text += part;
    sendFresh(request, 200, "application/json", text.c_str());
  }

public:
  MenorahUsermod() { memset(tune, 128, sizeof(tune)); }

  void setup() override {
    if (!pinsRead) memcpy(pins, FACTORY_PINS, sizeof(pins));
    if (!mineCount) startMine();
    buildMap(model, strip.getLengthTotal());
    rebuild = false;
    // each menorah gets its own Wi-Fi name: "Menorah-" and the last 6 characters of the board's number
    if (strcmp_P(apSSID, PSTR(WLED_AP_SSID)) == 0) snprintf_P(apSSID, 33, PSTR(WLED_AP_SSID "-%s"), escapedMac.c_str() + 6);
    apBehavior = AP_BEHAVIOR_ALWAYS; // the menorah's own Wi-Fi never turns off
    enableESPNow = true;             // listen for remotes
    setupPortal();                   // runs before WLED adds its own pages, so ours answer first
    server.on("/remote", HTTP_GET, sendRemotePage);
    server.on("/log", HTTP_GET, sendLog);
    server.on("/tool", HTTP_POST, receiveTool);
    server.on("/menorah", HTTP_GET, [this](AsyncWebServerRequest* request) { sendState(request); });
    server.on("/menorah", HTTP_POST, receiveChange);
    server.on("/", HTTP_GET, sendHomepage).setFilter([](AsyncWebServerRequest* request) { return !request->hasParam("wled"); });
    for (const Effect& e : EFFECTS) strip.addEffect(e.id, e.run, e.data);
  }

  void loop() override {
    showWelcomePage = false; // skip WLED's first-start page
    if (doInitBusses) return; // WLED makes the data lines again at the end of this loop
    if (!laidOut) { laidOut = true; rebuild = true; if (layLines()) return; }
    if (!toolOn() && (rebuild || (model == ONE_BRANCH && bench()))) { // settings arrive on another task, so the map is only rebuilt here
      rebuild = false;
      buildMap(model, strip.getLengthTotal());
    }
    if (!started) { // first pass: everything is running, go back to how it was
      started = true;
      useColors(savedColor, themeSize);
      show(effect);
      bri = briLast = 255; // the 0-100% steps are ours, so that the bulbs stay bright
      stateChanged = true;
      stateUpdated(CALL_MODE_INIT);
    }
    if (!toolOn()) { oneStrip = model == ONE_BRANCH || bench(); bulbFirst = model == ONE_BRANCH; checkLines(); }
    if (!rebuild) runTool(); // not on an old map
    for (int code; (code = nextPress()) >= 0;) if (!toolOn()) press(code); // while counting, presses only show in the log
    if (changeWaiting) {
      Change c;
      portENTER_CRITICAL(&pressLock);
      c = change;
      change = Change();
      changeWaiting = false;
      portEXIT_CRITICAL(&pressLock);
      apply(c);
    }
    if (newlyPaired()) changed();
    if (saveAt && !toolOn() && (int32_t)(millis() - saveAt) >= 0) { saveAt = 0; configNeedsWrite = true; }
  }

  bool onEspNowMessage(uint8_t* sender, uint8_t* payload, uint8_t len) override { return remoteMessage(sender, payload, len); }

  // Last step before the lights: dim the branches, then draw the bulbs on top at full.
  void handleOverlayDraw() override {
    const unsigned n = strip.getLengthTotal();
    if (toolOn()) { drawTool(); return; }
    const bool test = bench();
    if (level < 5) {
      // WLED corrects colors for the eye after this, so undo that here: 20% is then really 20% of the light
      const float k = level == 0 ? 0 : gammaCorrectCol ? powf(level / 5.0f, 1 / gammaCorrectVal) : level / 5.0f;
      const uint32_t f = (uint32_t)(k * 256);
      for (unsigned i = 0; i < n; i++) {
        const uint32_t c = strip.getPixelColorNoMap(i);
        if (c) strip.setPixelColor(i, RGBW32((R(c) * f) >> 8, (G(c) * f) >> 8, (B(c) * f) >> 8, (W(c) * f) >> 8));
      }
    }
    if (test) {
      if ((int32_t)(showNightUntil - millis()) > 0) for (unsigned i = 0; i < 9 && i < n; i++) strip.setPixelColor(i, i < night ? RGBW32(255, 255, 255, 0) : BLACK);
      return;
    }
    const Segment& seg = strip.getMainSegment();
    const float counting = seg.step / 16000.0f; // seconds of effect time
    if (seg.mode != 19) counted = false;
    else if (counting >= ((night ? night : 8) + 5) / 0.7f) counted = true;
    for (unsigned i = 0; i < n; i++) {
      if (!pixels[i].bulb) continue;
      const int k = NIGHT_OF_ARM[pixels[i].arm];
      const bool waits = seg.mode == 19 && !counted && counting < countBulbAt(k);
      strip.setPixelColor(i, (night > 0 && k <= night && !waits) ? RGBW32(255, 255, 255, 0) : BLACK);
    }
  }

  void addToConfig(JsonObject& root) override {
    if (started) {
      effect = toNumber(strip.getMainSegment().mode);
    }
    JsonObject top = root.createNestedObject(F("Menorah"));
    top[F("model")] = model;
    top[F("night")] = night;
    top[F("level")] = level;
    top[F("effect")] = effect;
    top[F("theme")] = colorText();
    top[F("smooth")] = themeSmooth;
    top[F("mine")] = mineText();
    top[F("tune")] = tuneText();
    top[F("cal")] = adjustText();
    top[F("paired")] = pairedText();
    top[F("pins")] = pinsText();
  }

  bool readFromConfig(JsonObject& root) override {
    JsonObject top = root[F("Menorah")];
    bool ok = !top.isNull();
    ok &= getJsonValue(top[F("model")], model, 0);
    ok &= getJsonValue(top[F("night")], night, 1);
    ok &= getJsonValue(top[F("level")], level, 5);
    ok &= getJsonValue(top[F("effect")], effect, 18);
    ok &= getJsonValue(top[F("smooth")], themeSmooth, false);
    String text;
    if (getJsonValue(top[F("mine")], text)) { const uint8_t n = readMine(text.c_str(), mine); if (n) mineCount = n; } else ok = false;
    if (getJsonValue(top[F("tune")], text)) readTune(text.c_str()); else ok = false;
    if (getJsonValue(top[F("cal")], text)) readAdjust(text.c_str(), adjust); else ok = false;
    if (getJsonValue(top[F("paired")], text)) setPaired(readPaired(text.c_str())); else ok = false;
    if (getJsonValue(top[F("pins")], text) && readPins(text.c_str(), pins)) pinsRead = true;
    else { ok = false; if (!pinsRead) memcpy(pins, FACTORY_PINS, sizeof(pins)); pinsRead = true; }
    uint32_t color[6];
    const uint8_t n = getJsonValue(top[F("theme")], text) ? readColors(text.c_str(), color) : 0;
    if (n >= 2 && !started) { memcpy(savedColor, color, sizeof(savedColor)); themeSize = n; }
    if (n < 2) ok = false;
    if (!isEffect(effect)) effect = 18;
    if (model > ONE_BRANCH) model = 0;
    if (night > 8) night = 8;
    if (level > 5) level = 5;
    rebuild = true;
    return ok;
  }
};
constexpr uint32_t MenorahUsermod::BASIC[9];

static MenorahUsermod menorah;
REGISTER_USERMOD(menorah);
