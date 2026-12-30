#pragma once
// The homepage and its requests

/*
 * http://4.3.2.1/          our homepage. http://4.3.2.1/?wled is WLED's own page, for testing
 * GET  /menorah            how everything is set now. The page asks for it a few times a second
 * POST /menorah            changes, only the ones that are sent: on, bri 0-5, night 0-8, fx, sx, ix, mine, c, sm, pair (the paired remotes, empty = any),
 *                          pairing 1 = add the next remote that presses ON, 0 = stop waiting
 * GET  /log?after=N        remote presses after number N. "lg" in /menorah is the newest number
 * POST /tool               self-test, Count LEDs and Line up the lights, see above
 * The Advanced page's own settings go through /menorah too: ft 6 or 10, cal, pins, co = color order 0-5, st = strip type 0-4, reset=1
 * Requests arrive on another task, so changes are noted here and the usermod's loop carries them out.
 */
constexpr uint8_t MAX_MINE = 20;

struct Change {
  int8_t   on = -1, level = -1, night = -1, smooth = -1;
  int16_t  effect = -1, speed = -1, intensity = -1;
  uint8_t  mineCount = 0, mine[MAX_MINE];
  uint8_t  colorCount = 0;
  uint32_t color[6];
  int8_t   pairing = -1;
  bool     hasPaired = false;
  Paired   paired;
  int8_t   model = -1, order = -1, strip = -1;
  bool     hasAdjust = false, hasPins = false, reset = false;
  Adjust   adjust[SECTIONS];
  int8_t   pins[PARTS];
};
static Change change;
static volatile bool changeWaiting = false;

static int numberIn(AsyncWebServerRequest* request, const char* name, int low, int high) { // -1 = not sent, or not valid
  if (!request->hasArg(name)) return -1;
  const int v = atoi(request->arg(name).c_str());
  return v < low || v > high ? -1 : v;
}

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

static void receiveChange(AsyncWebServerRequest* request) {
  Change c;
  portENTER_CRITICAL(&pressLock);
  if (changeWaiting) c = change; // the loop hasn't got to the last one yet: add to it
  portEXIT_CRITICAL(&pressLock);
  int v;
  if ((v = numberIn(request, "on", 0, 1)) >= 0) c.on = v;
  if ((v = numberIn(request, "bri", 0, 5)) >= 0) c.level = v;
  if ((v = numberIn(request, "night", 0, 8)) >= 0) c.night = v;
  if ((v = numberIn(request, "sm", 0, 1)) >= 0) c.smooth = v;
  if ((v = numberIn(request, "fx", 1, MAX_NUMBER)) >= 0 && isEffect(v)) c.effect = v;
  if ((v = numberIn(request, "sx", 0, 255)) >= 0) c.speed = v;
  if ((v = numberIn(request, "ix", 0, 255)) >= 0) c.intensity = v;
  if (request->hasArg("mine")) { const uint8_t n = readMine(request->arg("mine").c_str(), c.mine); if (n) c.mineCount = n; }
  if (request->hasArg("c")) { const uint8_t n = readColors(request->arg("c").c_str(), c.color); if (n >= 2) c.colorCount = n; }
  if (request->hasArg("pair")) { c.paired = readPaired(request->arg("pair").c_str()); c.hasPaired = true; }
  if ((v = numberIn(request, "pairing", 0, 1)) >= 0) c.pairing = v;
  if (request->hasArg("reset")) { c = Change(); c.reset = true; } // whatever was sent before it doesn't matter anymore
  if ((v = numberIn(request, "ft", 6, 10)) >= 0) c.model = v == 6;
  if ((v = numberIn(request, "co", 0, 5)) >= 0) c.order = v;
  if ((v = numberIn(request, "st", 0, STRIP_TYPES - 1)) >= 0) c.strip = v;
  if (request->hasArg("cal")) { readAdjust(request->arg("cal").c_str(), c.adjust); c.hasAdjust = true; }
  if (request->hasArg("pins") && readPins(request->arg("pins").c_str(), c.pins)) c.hasPins = true;
  portENTER_CRITICAL(&pressLock);
  change = c;
  changeWaiting = true;
  portEXIT_CRITICAL(&pressLock);
  sendFresh(request, 200, "text/plain", "ok");
}

static void receiveTool(AsyncWebServerRequest* request) {
  Tool t;
  Adjust tried[SECTIONS];
  const int step = numberIn(request, "t", 0, TEST_STEPS - 1), section = numberIn(request, "s", 0, SECTIONS - 1);
  if (step >= 0) { t.kind = TEST; t.n = step; }
  else if (section >= 0) {
    t.kind = request->hasArg("v") ? LINE_UP : COUNT;
    t.section = section;
    t.n = max(0, numberIn(request, "n", 0, COUNT_MAX));
    if (t.kind == LINE_UP) readAdjust(request->arg("v").c_str(), tried);
  }
  t.at = millis();
  portENTER_CRITICAL(&pressLock);
  toolAsked = t;
  if (t.kind == LINE_UP) { for (int i = 0; i < SECTIONS; i++) triedAsked[i] = tried[i]; triedNew = true; }
  portEXIT_CRITICAL(&pressLock);
  char text[24];
  snprintf(text, sizeof(text), "{\"one\":%d,\"bulb\":%d}", oneStrip, bulbFirst); // so the page can say where counting starts
  sendFresh(request, 200, "application/json", text);
}

static void sendHomepage(AsyncWebServerRequest* request) {
  AsyncWebServerResponse* r = request->beginResponse_P(200, "text/html", PAGE_MENORAH, PAGE_MENORAH_LENGTH);
  r->addHeader(F("Content-Encoding"), F("gzip"));
  r->addHeader(F("Cache-Control"), F("no-store"));
  request->send(r);
}
