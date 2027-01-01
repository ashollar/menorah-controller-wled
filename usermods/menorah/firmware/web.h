#pragma once
// The homepage: sending it, telling it how everything is set, and taking its requests

/*
 * http://4.3.2.1/          our homepage. http://4.3.2.1/?wled is WLED's own page, for testing
 * GET  /menorah            how everything is set now. The page asks for it a few times a second
 * POST /menorah            changes, only the ones that are sent: on, bri 0-5, night 0-8, fx, sx, ix, mine, c, sm, pair (the paired remotes, empty = any),
 *                          md = when the night moves on, 0 by hand 1 at sunset 2 every 24 hours 3 by date, tl = by date: when it lights, minutes after midnight: most evenings,Friday,Saturday night, dl = delay 0-8, ec = 1 power save is on, ps = its schedule, bt = the battery, both as in settings.h,
 *                          lr = 1 locks the remotes, lb = 1 locks the buttons on the box,
 *                          tm = the time on the phone, seconds since 1970, tz = minutes ahead of UTC there in December. sl = below this much UV it is night, 0 = not set, sr = the power meter's resistor in tenths of a milliohm.
 *                          Only in GET: sn = minutes since nightfall, -1 = it is day, -2 = not known. nf = minutes until the next nightfall, -1 = only the sensor will see. lm = the clock where the menorah is, minutes after midnight, -1 = not known.
 *                          ed = what the strips take in the effect that is on, at 100%, on average, mA, -1 = not known. er = 1 if that is from how it looks now. eb = tonight's bulbs, ei = all dark, mA
 *                          Only in GET: uv and lx = UV and lux, -1 = no sensor, mv and ma = the power meter, mv -1 = none, mm = the most mA since it was plugged in
 *                          dm = 1 starts the demo, 0 stops it. In GET it is which effect of the round is on, 0 = no demo. df = 1 with it: Favorites, only My effects. fx is always the effect that shows
 *                          wn = join this Wi-Fi, wp = its password. wn empty = forget it. In GET: see home_wifi.h, the password never comes back
 *                          measure = 1 runs the calibration of the current, restart = 1 starts the menorah again, the way out of a hard short, tu = its numbers, in the order of settings.h
 *                          Only in GET: cl = the step of it that is lit, pass:section, empty = it doesn't run. an = the anomaly, ak = its kind, fl = the flags, ac = how many there were, see shared.h.
 *                          li and pr = what the lights take and what they should, mA, -1 = not known. cm = counts the calibrations, cv = 1 if the last one still fits, gb = the branches that are gone, bb = the dead bulbs, one bit for each section
 *                          seen = errors that someone has seen, by code: 203,302. Only in GET: es = what is wrong, see errors.h
 *                          check = 1 starts the full self-check, 0 cancels it, 2 uses the lengths it found. va = 1 the vandal alarm is on. Only in GET: fc = how far the self-check is in percent, -1 = it doesn't run,
 *                          fa = 1 it runs by itself, fn = another number for another result, ag = 1 the alarm goes off now
 *                          pairing 1 = add the next remote that presses ON, 0 = stop waiting
 *                          ld = 1 more detail in the log for 24 hours, 0 = off. In GET: seconds left, -1 = off
 *                          rec = the sensor recorder, one bit each: 1 voltage, 2 current, 4 UV and light, 8 chip temperature, 0 = stop. re = every 1, 5 or 30 seconds. In GET: rl = seconds left, -1 = off, rm and rv = what and how often
 * GET  /record?last=3600&points=300   what the sensor recorder has, see recorder.h. ?csv=1 all of it as a table
 * GET  /updating           how much of an update the menorah has written, 0-100. -1 = none is coming in
 * GET  /log?after=N        remote presses after number N. "lg" in /menorah is the newest number
 * GET  /logbook            the log on the chip, as a text file. See logbook.h
 * POST /download?name=a.json  a file the page made, as text/plain: the setup or the support file. It is kept on the chip, the newest one only
 * GET  /download           that file, to save. A phone's pop-up browser can't save what a page made itself, only what comes from an address (Aharon, Jan 1)
 * GET  /currents           the table of the last calibration, in mA. See currentsText()
 * GET  /check              the result of the last full self-check. See checkText()
 * POST /tool               Count LEDs, Line up the lights and the alignment check, see tools.h
 * The Advanced page's own settings go through /menorah too: ft 6 or 10, sh = the shape, cal, pins, reset=1,
 * and the strips: st = type, co = color order 0-5, wh = white LEDs 0-2, sp = LEDs to skip, mx = mA for a line
 * Requests arrive on another task, so they only leave a change, see requests.h.
 */
static int numberIn(AsyncWebServerRequest* request, const char* name, int low, int high) { // -1 = not sent, or not valid
  if (!request->hasArg(name)) return -1;
  const int v = atoi(request->arg(name).c_str());
  return v < low || v > high ? -1 : v;
}

static void receiveChange(AsyncWebServerRequest* request) {
  if (request->hasArg("tm")) { const int zone = request->hasArg("tz") ? atoi(request->arg("tz").c_str()) : (int)NO_ZONE; leaveTime(strtoul(request->arg("tm").c_str(), nullptr, 10), zone); return sendFresh(request, 200, "text/plain", "ok"); } // always sent by itself
  if (request->hasArg("measure")) { leave(MEASURE, BY_PAGE); return sendFresh(request, 200, "text/plain", "ok"); } // always sent by itself too
  if (request->hasArg("restart")) { leave(RESTART, BY_PAGE); return sendFresh(request, 200, "text/plain", "ok"); }
  if (request->hasArg("fake")) { // the sensor test: fake=1 with fv (mV), fi (mA), fu (UV), fz (seconds since 1970, the UTC of it). Left out = the real one. fake=0 ends it
    Fake f;
    if (numberIn(request, "fake", 1, 1) == 1) {
      f.on = true;
      f.milliVolts = numberIn(request, "fv", 0, 60000);
      f.milliAmps = numberIn(request, "fi", 0, 40000);
      f.uv = numberIn(request, "fu", 0, 1000000);
      if (request->hasArg("fz")) { const unsigned long t = strtoul(request->arg("fz").c_str(), nullptr, 10); if (t > 1700000000UL && t < 4100000000UL) f.time = t; }
      if (f.milliVolts < 0 && f.milliAmps < 0 && f.uv < 0 && !f.time) f.on = false;
    }
    leaveFake(f);
    leaveNote(NOTE_FAKE, f.on ? "ON, made-up readings for 10 minutes" : "off");
    return sendFresh(request, 200, "text/plain", "ok");
  }
  if (request->hasArg("rec")) { const int m = numberIn(request, "rec", 0, REC_ALL), e = numberIn(request, "re", 1, 60); if (m >= 0) leaveRecording(m, e == 1 || e == 5 || e == 30 ? e : 5); return sendFresh(request, 200, "text/plain", "ok"); }
  if (request->hasArg("ld")) { const int v = numberIn(request, "ld", 0, 1); if (v >= 0) { leaveDetail(v); leaveLog("log", v ? "more detail: on, for 24 hours" : "more detail: off"); } return sendFresh(request, 200, "text/plain", "ok"); }
  if (request->hasArg("visual")) { leave(numberIn(request, "visual", 1, 1) == 1 ? VISUAL_ALL : VISUAL_STOP, BY_PAGE); return sendFresh(request, 200, "text/plain", "ok"); }
  if (request->hasArg("check")) { const int v = numberIn(request, "check", 0, 2); if (v >= 0) leave(v == 2 ? USE_LENGTHS : v ? CHECK_ALL : CHECK_STOP, BY_PAGE); return sendFresh(request, 200, "text/plain", "ok"); }
  Change c;
  int v;
  if ((v = numberIn(request, "on", 0, 1)) >= 0) c.on = v;
  if ((v = numberIn(request, "bri", 0, 5)) >= 0) c.level = v;
  if ((v = numberIn(request, "night", 0, 8)) >= 0) c.night = v;
  if ((v = numberIn(request, "sm", 0, 1)) >= 0) c.smooth = v;
  if ((v = numberIn(request, "md", 0, 3)) >= 0) c.nightMode = v;
  if ((v = numberIn(request, "dl", 0, 8)) >= 0) c.delay = v;
  if (request->hasArg("tl") && readLightAt(request->arg("tl").c_str(), c.lightAt)) c.hasLightAt = true;
  if ((v = numberIn(request, "ec", 0, 1)) >= 0) c.saving = v;
  if (request->hasArg("ps") && readSchedule(request->arg("ps").c_str(), c.schedule)) c.hasSchedule = true;
  if (request->hasArg("bt") && readBattery(request->arg("bt").c_str(), c.battery)) c.hasBattery = true;
  if ((v = numberIn(request, "lr", 0, 1)) >= 0) c.lockRemotes = v;
  if ((v = numberIn(request, "lb", 0, 1)) >= 0) c.lockBox = v;
  if ((v = numberIn(request, "va", 0, 1)) >= 0) c.alarm = v;
  if ((v = numberIn(request, "sl", 0, 60000)) >= 0) c.sunLevel = v;
  if ((v = numberIn(request, "sr", 1, 1000)) >= 0) c.shunt = v;
  if (request->hasArg("tu") && readTunes(request->arg("tu").c_str(), c.tune)) c.hasTunes = true;
  if ((v = numberIn(request, "fx", 1, MAX_NUMBER)) >= 0 && canShow(v)) c.effect = v;
  if ((v = numberIn(request, "dm", 0, 1)) >= 0) { c.demo = v; c.favorites = numberIn(request, "df", 0, 1) == 1; }
  if ((v = numberIn(request, "sx", 0, 255)) >= 0) c.speed = v;
  if ((v = numberIn(request, "ix", 0, 255)) >= 0) c.intensity = v;
  if (request->hasArg("mine")) { const uint8_t n = readMine(request->arg("mine").c_str(), c.mine); if (n) c.mineCount = n; }
  if (request->hasArg("c")) { const uint8_t n = readColors(request->arg("c").c_str(), c.color); if (n >= 2) c.colorCount = n; }
  if (request->hasArg("seen")) for (const char* text = request->arg("seen").c_str(); c.seenCount < MOST_SEEN;) {
    char* end;
    const long code = strtol(text, &end, 10);
    if (end == text || code < 100 || code > 999) break;
    c.seen[c.seenCount++] = code;
    if (*end != ',') break;
    text = end + 1;
  }
  if (request->hasArg("pair")) { c.paired = readPaired(request->arg("pair").c_str()); c.hasPaired = true; }
  if ((v = numberIn(request, "pairing", 0, 1)) >= 0) c.pairing = v;
  if (request->hasArg("wn")) {
    const String& name = request->arg("wn");
    const String& pass = request->arg("wp");
    if (name.length() > 32 || pass.length() > 64 || (pass.length() && pass.length() < 8)) return sendFresh(request, 400, "text/plain", "Wi-Fi name or password");
    c.wifi = name.length() > 0;
    strlcpy(c.wifiName, name.c_str(), sizeof(c.wifiName));
    strlcpy(c.wifiPass, pass.c_str(), sizeof(c.wifiPass));
  }
  if (request->hasArg("reset")) { c = Change(); c.reset = true; } // whatever was sent before it doesn't matter anymore
  if ((v = numberIn(request, "ft", 6, 10)) >= 0) c.size = v == 6;
  if ((v = numberIn(request, "co", 0, 5)) >= 0) c.order = v;
  if ((v = numberIn(request, "st", 0, STRIP_TYPES - 1)) >= 0) c.strip = v;
  if ((v = numberIn(request, "wh", 0, 2)) >= 0) c.white = v;
  if ((v = numberIn(request, "sp", 0, MAX_SKIP)) >= 0) c.skip = v;
  if ((v = numberIn(request, "mx", LEAST_LIMIT, MOST_LIMIT)) >= 0) c.limit = v;
  if (request->hasArg("sh") && readShape(request->arg("sh").c_str(), c.shape)) c.hasShape = true;
  if (request->hasArg("cal")) { readAdjust(request->arg("cal").c_str(), c.adjust); c.hasAdjust = true; }
  if (request->hasArg("pins") && readPins(request->arg("pins").c_str(), c.pins)) c.hasPins = true;
  leaveChange(c);
  sendFresh(request, 200, "text/plain", "ok");
}

// The phone can't tell: it hands the whole file to its own network at once, long before the menorah has it
static void sendUpdating(AsyncWebServerRequest* request) {
  char text[16];
  snprintf(text, sizeof(text), "{\"p\":%d}", Update.isRunning() && Update.size() ? (int)(Update.progress() * 100ULL / Update.size()) : -1);
  sendFresh(request, 200, "application/json", text);
}

static void receiveTool(AsyncWebServerRequest* request) {
  Tool t;
  Adjust tried[SECTIONS];
  const int section = numberIn(request, "s", 0, SECTIONS - 1);
  if (section >= 0) {
    t.kind = request->hasArg("v") ? LINE_UP : COUNT;
    t.section = section;
    t.n = max(0, numberIn(request, "n", 0, COUNT_MAX));
    if (t.kind == LINE_UP) readAdjust(request->arg("v").c_str(), tried);
  }
  t.at = millis();
  leaveTool(t, t.kind == LINE_UP ? tried : nullptr);
  char text[24];
  snprintf(text, sizeof(text), "{\"one\":%d,\"bulb\":%d}", shared.oneStrip, shared.bulbFirst); // so the page can say where counting starts
  sendFresh(request, 200, "application/json", text);
}

// http://4.3.2.1/license: who made this, and the licence. It has to come with every copy of the firmware
static void sendLicense(AsyncWebServerRequest* request) {
  AsyncWebServerResponse* r = request->beginResponse_P(200, "text/plain; charset=utf-8", TEXT_LICENSE, TEXT_LICENSE_LENGTH);
  r->addHeader(F("Content-Encoding"), F("gzip"));
  request->send(r);
}

static void sendHomepage(AsyncWebServerRequest* request) {
  AsyncWebServerResponse* r = request->beginResponse_P(200, "text/html", PAGE_MENORAH, PAGE_MENORAH_LENGTH);
  r->addHeader(F("Content-Encoding"), F("gzip"));
  r->addHeader(F("Cache-Control"), F("no-store"));
  request->send(r);
}

static const char DOWNLOAD_FILE[] = "/menorah-download.tmp";
constexpr size_t DOWNLOAD_MOST = 400 * 1024;
static File downloadFile;               // only on the web task
static bool downloadDone = false;
static char downloadName[48] = "";
static void receiveDownloadPart(AsyncWebServerRequest*, uint8_t* data, size_t length, size_t index, size_t total) {
  if (!index) {
    if (downloadFile) downloadFile.close();
    downloadDone = false;
    if (total > DOWNLOAD_MOST) return;
    downloadFile = WLED_FS.open(DOWNLOAD_FILE, "w");
  }
  if (!downloadFile) return;
  if (downloadFile.write(data, length) != length) { downloadFile.close(); return; }
  if (index + length >= total) { downloadFile.close(); downloadDone = true; }
}
static void receiveDownload(AsyncWebServerRequest* request) {
  if (!downloadDone || !request->hasArg("name") || !goodFileName(request->arg("name"))) { downloadName[0] = 0; return sendFresh(request, 400, "text/plain", "no"); }
  strlcpy(downloadName, request->arg("name").c_str(), sizeof(downloadName));
  sendFresh(request, 200, "text/plain", "ok");
}
static void sendDownload(AsyncWebServerRequest* request) {
  if (!downloadName[0] || !WLED_FS.exists(DOWNLOAD_FILE)) return sendFresh(request, 404, "text/plain", "There is no file. Press the button on the page again.");
  auto file = std::make_shared<File>(WLED_FS.open(DOWNLOAD_FILE, "r"));
  if (!*file) return sendFresh(request, 404, "text/plain", "There is no file. Press the button on the page again.");
  const bool json = endsIn(downloadName, ".json");
  AsyncWebServerResponse* r = request->beginChunkedResponse(json ? "application/json" : "text/plain; charset=utf-8", [file](uint8_t* to, size_t room, size_t) -> size_t { return file->read(to, room); });
  r->addHeader("Cache-Control", "no-store");
  asFile(r, downloadName);
  request->send(r);
}

static void sendCurrents(AsyncWebServerRequest* request) { sendFresh(request, 200, "application/json", currentsText().c_str()); }

static void sendCheck(AsyncWebServerRequest* request) { sendFresh(request, 200, "application/json", checkText().c_str()); }

static void sendState(AsyncWebServerRequest* request) {
  const Segment& seg = strip.getMainSegment();
  char part[260];
  snprintf(part, sizeof(part), "{\"on\":%d,\"bri\":%u,\"night\":%u,\"fx\":%u,\"dm\":%u,\"sx\":%u,\"ix\":%u,\"sm\":%d,\"md\":%u,\"dl\":%u,\"ec\":%u,\"lr\":%d,\"lb\":%d,\"lg\":%lu,\"c\":\"",
           lightsOn(), shared.level, shared.night, toNumber(seg.mode), shared.demo, seg.speed, seg.intensity, shared.themeSmooth, shared.nightMode, shared.delay, shared.saving, shared.lockRemotes, shared.lockBox, (unsigned long)pressesSoFar());
  String text = part;
  text += colorText();
  text += shared.demo && shared.favorites ? "\",\"df\":1" : "\",\"df\":0";
  text += ",\"mine\":\"";
  text += mineText();
  text += "\",\"cal\":\"";
  text += adjustText();
  text += "\",\"sh\":\"";
  text += shapeText();
  text += "\",\"pair\":\"";
  text += pairedText();
  text += "\",\"pins\":\"";
  text += pinsText();
  snprintf(part, sizeof(part), "\",\"ft\":%d,\"co\":%u,\"st\":%d,\"wh\":%u,\"sp\":%u,\"mx\":%u,\"board\":\"%s\",\"bad\":%u,\"one\":%d,\"sw\":%d,\"d2\":%d,\"rm\":%u,\"ver\":\"%s\"", shared.size == 1 ? 6 : 10, shared.order, shared.stripType, shared.white, shared.skip, shared.limit, BOARD, shared.badLines, shared.oneStrip, shared.sizeSwitch, shared.spareSwitch, (unsigned)shared.resetMark, MENORAH_VERSION);
  text += part;
  text += ",\"ps\":\"";
  text += scheduleText();
  text += "\",\"bt\":\"";
  text += batteryText();
  const uint8_t shows = toNumber(seg.mode);
  const uint16_t takes = currentsFit() && shows <= MAX_NUMBER ? draws.mA[shows] : 0;
  snprintf(part, sizeof(part), "\",\"sn\":%d,\"nf\":%d,\"lm\":%d,\"ed\":%d,\"er\":%d,\"eb\":%ld,\"ei\":%ld", (int)sinceNow, untilNightfall(), knowsDate() ? (int)(localMinutes() % 1440) : -1, takes ? (int)takes : -1, drawReady, currentsFit() ? bulbsTake() : -1L, currentsFit() ? lroundf(currents.idle) : -1L);
  text += part;
  int candle = 0;
  const int32_t next = knowsDate() ? nextLighting(localMinutes(), candle) : 0; // ck = clock chip, 0 none 1 lost its time 2 ok 3 runs without the real time, nw = the time, nx = when it lights the next candle by date, nc = which
  snprintf(part, sizeof(part), ",\"tl\":\"%s\",\"ck\":%u,\"nw\":%lu,\"nx\":%lu,\"nc\":%d,\"tn\":%ld", lightAtText().c_str(), clockChip, (unsigned long)clockNow(), next ? (unsigned long)(next - shared.zone) * 60 : 0UL, candle,
           shared.nightMode == EVERY_24H ? (long)(timerLeft() / 1000) : -1L); // tn = seconds until the 24-hour timer moves the night on, -1 = another way
  text += part;
  snprintf(part, sizeof(part), ",\"sl\":%u,\"sr\":%u,\"uv\":%ld,\"lx\":%ld,\"mv\":%ld,\"ma\":%ld,\"mm\":%ld", shared.sunLevel, shared.shunt, (long)uvNow, (long)lightNow, (long)meter.milliVolts, (long)meter.milliAmps, (long)meter.most);
  text += part;
  const uint16_t step = stepShown;
  const bool fresh = lastReading.at && millis() - lastReading.at < 2000;
  snprintf(part, sizeof(part), ",\"an\":%d,\"ak\":%u,\"ac\":%lu,\"li\":%ld,\"pr\":%ld,\"cm\":%lu,\"cv\":%d,\"gb\":%u,\"bb\":%u,\"fl\":%u,\"cl\":\"", shared.anomaly, shared.anomalyKind, (unsigned long)shared.anomalyCount, fresh ? lroundf(lastReading.live) : -1L, fresh ? lroundf(lastReading.predicted) : -1L, (unsigned long)currentsMade, currentsFit(), shared.branches.gone | shared.branches.leaks, shared.branches.deadBulbs, shared.flags);
  text += part;
  if (calibrating()) { snprintf(part, sizeof(part), "%u:%u", step >> 8, step & 255); text += part; }
  text += "\",\"es\":\"";
  text += errorsText();
  snprintf(part, sizeof(part), "\",\"va\":%d,\"ag\":%d,\"vc\":%ld,\"fk\":%ld,\"ld\":%ld,\"rl\":%ld,\"rm\":%u,\"rv\":%u,\"fc\":%d,\"fa\":%d,\"fn\":%lu,\"tu\":\"", shared.alarmOn, shared.alarm.on, visualAt(), fakeLeft(), detailLeft(), recLeft(), rec.mask, rec.every, selfCheckPercent(), selfCheckAlone(), (unsigned long)checkNumber());
  text += part;
  text += tunesText();
  text += "\"";
  text += homeWifiText();
  text += "}";
  sendFresh(request, 200, "application/json", text.c_str());
}
