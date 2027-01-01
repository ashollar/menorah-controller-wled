#pragma once
// The log: what happened to this menorah, for when something is wrong. Kept in files on the chip, so it is still there after a power loss, an update and a hard reset.

/*
 * http://4.3.2.1/logbook    the whole log as one text file, the oldest first. The button for it is under the log on the Advanced page. ?dl=name sends it as a file to save
 * It writes down: every start and why (also a crash, with where in the code), who changed what (remote, page, box, timer, sensor), presses that did nothing and why,
 * the customer's Wi-Fi, updates, chips that come and go, and once an hour how it is doing.
 * Never in it: Wi-Fi names and passwords.
 *
 * Space: two files of at most LOG_FILE, 512 KB on the Nano, 64 KB on the regular ESP32. When the first is full it becomes the old one, and the old one goes. The Nano has 9.8 MB for files, the regular ESP32 1 MB.
 * ?tail=N sends only the newest N bytes, for the support file: it goes to the menorah and back (POST /download, at most 400 KB), and the whole log is its own download.
 * Every line first goes to a piece of memory that survives a crash or a restart, and to the file within 10 seconds. So pulling the plug loses 10 seconds at most, and a crash nothing.
 * Anything that could repeat all day has a Budget, so it can't push the rest out.
 * This part only looks: at the shared values, and at what the loop just carried out. Everything here runs in the loop, only sendLogbook is on another task.
 */
static const char LOG_NOW[] = "/menorah-log.txt", LOG_OLD[] = "/menorah-log-old.txt", LOG_VERSION[] = "/menorah-log-version.txt"; // the last one: the firmware of the last start, to see an update
#ifdef CONFIG_IDF_TARGET_ESP32S3
constexpr size_t LOG_FILE = 512 * 1024; // the Nano: 1 MB of its 9.8 MB for files (Aharon, Jan 1), so that More detail keeps about 8 hours
#else
constexpr size_t LOG_FILE = 64 * 1024;  // the regular ESP32 has 1 MB for files in all
#endif
constexpr uint32_t LOG_MAGIC = 0x4D4C4F47, SAVE_LOG_AFTER = 10000; // ms

struct Unsaved { // not in the file yet
  uint32_t magic, up, check; // up = seconds since this start. check: after a power loss there is nonsense in here
  uint32_t used;
  char text[2000];
};
RTC_NOINIT_ATTR static Unsaved unsaved;
static portMUX_TYPE logLock = portMUX_INITIALIZER_UNLOCKED;
static uint32_t unsavedSince = 0;

static uint32_t checkOf(const Unsaved& u) {
  uint32_t sum = u.used * 31 + LOG_MAGIC;
  for (uint32_t i = 0; i < u.used; i++) sum = sum * 33 + (uint8_t)u.text[i];
  return sum;
}

static bool saveLog() {
  if (!unsaved.used) return true;
  File file = WLED_FS.open(LOG_NOW, "a");
  if (!file) return false;
  const bool ok = file.write((const uint8_t*)unsaved.text, unsaved.used) == unsaved.used;
  const size_t size = file.size();
  file.close();
  if (!ok) return false;
  portENTER_CRITICAL(&logLock);
  unsaved.used = 0;
  unsaved.check = checkOf(unsaved);
  portEXIT_CRITICAL(&logLock);
  if (size >= LOG_FILE) { WLED_FS.remove(LOG_OLD); WLED_FS.rename(LOG_NOW, LOG_OLD); } // if someone is just reading it, the next time
  return true;
}

// "2026-12-31 18:05:09", or "+    1:02:33" since the start as long as nobody told it the time
static int logTime(char* to, size_t room) {
  const uint32_t now = clockNow(), up = unsaved.up;
  if (!now) return snprintf(to, room, "+%7lu:%02lu:%02lu      ", (unsigned long)(up / 3600), (unsigned long)(up / 60 % 60), (unsigned long)(up % 60));
  const int64_t local = (int64_t)now + (shared.zone != NO_ZONE ? shared.zone * 60 : 0);
  int y, m, d;
  dateOf(local / 86400, y, m, d);
  const int s = local % 86400;
  return snprintf(to, room, "%04d-%02d-%02d %02d:%02d:%02d ", y, m, d, s / 3600, s / 60 % 60, s % 60);
}

// ---- every line also goes out on the USB cable (the serial port, 115200), to watch it live on the bench. It never waits for it: what doesn't fit right now waits here, and goes
// out bit by bit from the loop. Nobody listening, or the buffer full: it is left out there, never in the file
static char serialOut[2048];
static size_t serialUsed = 0;
static uint32_t serialLost = 0;
static void sendSerial() {
  if (!serialUsed || !serialCanTX) return;
  const int room = Serial.availableForWrite();
  if (room <= 0) return;
  const size_t n = Serial.write((const uint8_t*)serialOut, min(serialUsed, (size_t)room));
  memmove(serialOut, serialOut + n, serialUsed - n);
  serialUsed -= n;
}
static void toSerial(const char* line, size_t n) {
  if (!serialCanTX) return;
  if (serialUsed + n > sizeof(serialOut)) { serialLost++; return; }
  memcpy(serialOut + serialUsed, line, n);
  serialUsed += n;
  sendSerial();
}

static void note(const char* who, const char* format, ...) {
  static char line[1100];
  size_t n = logTime(line, sizeof(line));
  n += snprintf(line + n, sizeof(line) - n, "%-13s ", who);
  va_list values;
  va_start(values, format);
  n += vsnprintf(line + n, sizeof(line) - n, format, values);
  va_end(values);
  n = min(n, sizeof(line) - 2);
  line[n++] = '\n';
  if (unsaved.used + n > sizeof(unsaved.text) && !saveLog()) { // no room and no file: the oldest goes
    portENTER_CRITICAL(&logLock);
    unsaved.used = 0;
    portEXIT_CRITICAL(&logLock);
  }
  toSerial(line, n);
  portENTER_CRITICAL(&logLock);
  memcpy(unsaved.text + unsaved.used, line, n);
  unsaved.used += n;
  unsaved.check = checkOf(unsaved);
  portEXIT_CRITICAL(&logLock);
  if (!unsavedSince) unsavedSince = max(1UL, (unsigned long)millis());
}

struct Budget { // 10 lines, and one more every 5 minutes
  uint32_t at = 0;
  uint16_t left = 10, skipped = 0;
  bool allows() {
    for (; left < 10 && millis() - at >= 300000; at += 300000) left++;
    if (left == 10) at = millis();
    if (!left) { skipped++; return false; }
    left--;
    if (skipped) { note("log", "%u more like the next one were left out", skipped); skipped = 0; }
    return true;
  }
};

// ---- how everything is set, as words. "-" = it changes by itself now
enum { S_LIGHTS, S_LEVEL, S_NIGHT, S_EFFECT, S_SPEED, S_INTENSITY, S_COLORS, S_BLEND, S_MODE, S_DELAY, S_TIMES, S_SAVING, S_SCHEDULE, S_BATTERY, S_LOCK_REMOTES, S_LOCK_BOX, S_SEEN, S_ALARM, S_SUN, S_SHUNT, S_TUNES,
  S_MINE, S_PAIRED, S_SIZE, S_SHAPE, S_CALIBRATION, S_PINS, S_STRIP, S_ORDER, S_WHITE, S_SKIP, S_LIMIT, LOGGED };
static const char* const SETTING[LOGGED] = {"lights", "brightness", "night", "effect", "speed", "intensity", "colors", "blend", "night moves", "delay", "by date at", "power save", "schedule", "battery", "remotes", "box buttons", "errors seen", "vandal alarm", "UV level", "meter resistor", "current check",
  "my effects", "paired remotes", "size", "shape", "calibration", "pins", "strip type", "color order", "white LEDs", "LEDs to skip", "mA a line"};
static String setTo[LOGGED];    // as the log knows it
static bool knowsSettings = false;

static String effectText(uint8_t number) {
  char text[48] = "?";
  if (number == DEMO) strcpy(text, "DEMO");
  else if (number == FAVORITES) strcpy(text, "FAVORITES");
  else for (const Effect& e : EFFECTS) if (e.id == number) snprintf(text, sizeof(text), "%.*s", (int)min(strcspn(e.data, "@"), (size_t)40), e.data);
  char all[56];
  snprintf(all, sizeof(all), "%s (%u)", text, number);
  return all;
}

static void readSettings(String* s) {
  static const char* const MODES[] = {"by hand", "at sunset", "every 24 hours", "by date"};
  static const char* const SAVINGS[] = {"off", "on"};
  static const char* const SIZES[] = {"10 ft", "6 ft", "one branch"};
  const Segment& seg = strip.getMainSegment();
  const bool plays = shared.demo, own = plays && !shared.favorites;
  auto number = [](long v, const char* unit = "") { char text[24]; snprintf(text, sizeof(text), "%ld%s", v, unit); return String(text); };
  s[S_LIGHTS] = lightsOn() ? "on" : "off";
  s[S_LEVEL] = number(shared.level * 20, "%");
  s[S_NIGHT] = number(shared.night);
  s[S_EFFECT] = effectText(nowOn());
  s[S_SPEED] = plays ? String("-") : number((seg.speed * 100 + 127) / 255, "%");
  s[S_INTENSITY] = plays ? String("-") : number((seg.intensity * 100 + 127) / 255, "%");
  s[S_COLORS] = own ? String("-") : String(colorText().c_str());
  s[S_BLEND] = own ? "-" : shared.themeSmooth ? "yes" : "no";
  s[S_MODE] = MODES[shared.nightMode & 3];
  s[S_DELAY] = number(shared.delay);
  s[S_TIMES] = lightAtText().c_str();
  s[S_SAVING] = SAVINGS[shared.saving == ECO];
  s[S_SCHEDULE] = scheduleText().c_str();
  s[S_BATTERY] = batteryText().c_str();
  s[S_LOCK_REMOTES] = shared.lockRemotes ? "locked" : "open";
  s[S_LOCK_BOX] = shared.lockBox ? "locked" : "open";
  s[S_SEEN] = seenText().c_str();
  s[S_ALARM] = shared.alarmOn ? "on" : "off";
  s[S_SUN] = number(shared.sunLevel);
  s[S_SHUNT] = number(shared.shunt);
  s[S_TUNES] = tunesText().c_str();
  s[S_MINE] = mineText().c_str();
  s[S_PAIRED] = pairedText().c_str();
  s[S_SIZE] = SIZES[min((int)shared.size, 2)];
  s[S_SHAPE] = shapeText().c_str();
  s[S_CALIBRATION] = adjustText().c_str();
  s[S_PINS] = pinsText().c_str();
  s[S_STRIP] = number(shared.stripType);
  s[S_ORDER] = number(shared.order);
  s[S_WHITE] = number(shared.white);
  s[S_SKIP] = number(shared.skip);
  s[S_LIMIT] = number(shared.limit);
}

// Writes down what is different now. what = what was asked for, it is written even if that changed nothing. Without it only a real change is
static void logChange(const char* who, const char* what = "", Budget* budget = nullptr) {
  static String now[LOGGED];
  if (!shared.started) return;
  readSettings(now);
  String text = what;
  if (knowsSettings) for (int i = 0; i < LOGGED; i++) {
    if (now[i] == setTo[i] || now[i] == "-" || setTo[i] == "-") continue;
    if (text.length()) text += text == what ? ": " : ", ";
    text += SETTING[i];
    text += " ";
    text += setTo[i].length() ? setTo[i] : String("none");
    text += " > ";
    text += now[i].length() ? now[i] : String("none");
  }
  if (text.length() && budget && !budget->allows()) return; // the change stays, for the next line
  for (int i = 0; i < LOGGED; i++) setTo[i] = now[i];
  knowsSettings = true;
  if (text.length()) note(who, "%s", text.c_str());
}

// ---- the page sends a lot while a finger slides. That becomes one line, once it is quiet for a moment
static uint32_t pageAt = 0, pageSince = 0; // 0 = nothing to write
static void pageChanged() { pageAt = max(1UL, (unsigned long)millis()); if (!pageSince) pageSince = pageAt; }
static void settlePage() { if (pageAt) logChange("page"); pageAt = pageSince = 0; }

static void logStep(int step, const char* skipped = nullptr) { // right after it was carried out. asked = who wanted it. skipped = why it wasn't
  static const char* const NAMES[] = {"on", "off", "brighter", "dimmer", "next night", "effect back", "next effect", "faster", "slower", "intensity", "color A", "color B",
    "brightness", "night by hand", "night at sunset", "night every 24 hours", "delay", "saving off", "eco", "HARD RESET",
    "", "measure the current", "restart", "self-check", "cancel the self-check", "use the lengths it found", "use the lengths that match the preset", "visual check", "stop the visual check", "24 hours are over", "sunset", "sunrise", "it was dark already", "time to light", "the date"};
  static_assert(sizeof(NAMES) / sizeof(NAMES[0]) == DATE_SAYS + 1, "a step without a name");
  if (step == NEXT_IN_DEMO || step > DATE_SAYS) return;
  char who[16] = "box";
  if (asked.who == BY_PAGE) strcpy(who, "page");
  else if (asked.who == BY_REMOTE) snprintf(who, sizeof(who), "remote %02x%02x%02x", asked.id[0], asked.id[1], asked.id[2]);
  else if (asked.who == BY_ITSELF) strcpy(who, step == NIGHT_PASSED ? "timer" : step == CANDLE_TIME || step == DATE_SAYS ? "date" : step == TURN_ON || step == TURN_OFF ? "eco" : step == SUNSET || step == SUNRISE || step == STARTS_DARK ? "sensor" : "check");
  if (skipped && asked.who == BY_REMOTE) return; // logIgnored() has it already
  if (skipped) { note(who, "%s: did nothing, %s", NAMES[step], skipped); return; }
  logChange(who, NAMES[step]);
}

static void logRequest(const Change& c) { // what the page sent, or the size switch
  if (c.reset) logChange("page", "HARD RESET");
  else if (c.bySwitch) logChange("size switch", "read");
  else pageChanged();
}

// Presses that did nothing
static void logIgnored() {
  static uint32_t heard = 0;
  static Budget budget;
  Press p;
  bool stranger;
  while (nextPress(heard, p, stranger)) {
    const char* why = !p.known ? "a message that isn't from a remote we know" : stranger ? "not paired" : shared.lockRemotes ? "remotes are locked" : stepOf(p.code) < 0 ? "a button we don't know" : toolOn() ? "a tool is on" : nullptr;
    if (!why || !budget.allows()) continue;
    char who[16];
    snprintf(who, sizeof(who), "remote %02x%02x%02x", p.from[3], p.from[4], p.from[5]);
    note(who, "ignored, %s. Button %s, code %u, %u bytes", why, p.known ? buttonName(p.code) : "?", p.code, p.len);
  }
}

// ---- starting
static bool crashed(esp_reset_reason_t why) { return why == ESP_RST_PANIC || why == ESP_RST_INT_WDT || why == ESP_RST_TASK_WDT || why == ESP_RST_WDT; }
static const char* whyStarted(esp_reset_reason_t why) {
  if (why == ESP_RST_BROWNOUT || errorFlag == ERR_SYS_BROWNOUT) return "THE VOLTAGE DROPPED TOO LOW"; // WLED finds some that the first one misses
  if (why == ESP_RST_PANIC) return "CRASH";
  if (crashed(why)) return "CRASH, it hung";
  if (why == ESP_RST_SW) return "restarted itself, after an update or a setting";
  if (why == ESP_RST_POWERON) return "plugged in, or the reset button";
  return "other reason";
}

static void logCrash() { // where in the code it was, see crash.h. firmware.elf of the same version turns the numbers into lines of code: HANDOFF.md
  Crash crash;
  if (!nextCrash(crash)) return;
  String text;
  char part[12];
  for (uint32_t i = 0; i < crash.n; i++) { snprintf(part, sizeof(part), " %08lx", (unsigned long)crash.at[i]); text += part; }
  note("CRASH", "%s, at%s", crash.reason, text.c_str());
}

static bool toldSettings = false;
static void startLog() {
  const esp_reset_reason_t why = esp_reset_reason();
  const bool kept = unsaved.magic == LOG_MAGIC && unsaved.used <= sizeof(unsaved.text) && unsaved.check == checkOf(unsaved);
  const uint32_t ran = kept ? unsaved.up : 0;
  if (!kept) { unsaved.used = 0; unsaved.magic = LOG_MAGIC; }
  unsaved.up = 0;
  unsaved.check = checkOf(unsaved);
  knowsSettings = toldSettings = false;
  char before[40] = "";
  if (kept) snprintf(before, sizeof(before), " It ran %lu:%02lu:%02lu before.", (unsigned long)(ran / 3600), (unsigned long)(ran / 60 % 60), (unsigned long)(ran % 60));
  note("==== START", "%s (%d).%s Firmware %s, board %s %s", whyStarted(why), (int)why, before, MENORAH_VERSION, BOARD, escapedMac.c_str() + 6);
  char had[24] = "";
  if (File file = WLED_FS.open(LOG_VERSION, "r")) { had[file.read((uint8_t*)had, sizeof(had) - 1)] = 0; file.close(); }
  if (strcmp(had, MENORAH_VERSION)) {
    if (had[0]) note("update", "the firmware is new: %s > %s", had, MENORAH_VERSION);
    if (File file = WLED_FS.open(LOG_VERSION, "w")) { file.write((const uint8_t*)MENORAH_VERSION, strlen(MENORAH_VERSION)); file.close(); }
  }
  if (crashed(why)) logCrash();
}

// ---- once a second
static int32_t leastVolts = -1, mostVolts = -1; // mV, since the last line about how it is doing
static uint32_t longestLoop = 0;                 // ms between two loops, the longest since the last line about how it is doing

static void logHealth() {
  char power[80] = "", wifi[40] = "", sun[40] = "";
  if (meter.milliVolts >= 0) snprintf(power, sizeof(power), ". Power %ld mV (%ld to %ld), %ld mA, most %ld", (long)meter.milliVolts, (long)leastVolts, (long)mostVolts, (long)meter.milliAmps, (long)meter.most);
  if (shared.homeWifi == HOME_ON) snprintf(wifi, sizeof(wifi), ". Home Wi-Fi %d dBm", (int)WiFi.RSSI());
  if (uvNow >= 0) snprintf(sun, sizeof(sun), ". UV %ld, %ld lux", (long)uvNow, (long)lightNow);
  note("health", "runs %lu h. Memory free %lu, least %lu, biggest piece %lu. Chip %d C. %u pictures a second, the longest loop %lu ms. Phones on its Wi-Fi: %d%s%s%s. Unanswered chip questions since the start: meter %lu, clock %lu, UV %lu. Lines not on the cable: %lu",
       (unsigned long)(unsaved.up / 3600), (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap(), (unsigned long)ESP.getMaxAllocHeap(), (int)temperatureRead(), (unsigned)strip.getFps(), (unsigned long)longestLoop,
       (int)WiFi.softAPgetStationNum(), wifi, power, sun, (unsigned long)chipFails[0], (unsigned long)chipFails[1], (unsigned long)chipFails[2], (unsigned long)serialLost);
  leastVolts = mostVolts = meter.milliVolts;
  longestLoop = 0;
}

static void logSettings() { // everything, so that the log can be understood by itself
  settlePage();
  logChange("other");
  String text;
  for (int i = 0; i < LOGGED; i++) { if (i) text += ", "; text += SETTING[i]; text += " "; text += setTo[i].length() ? setTo[i] : String("none"); }
  note("settings", "%s", text.c_str());
}

static String tag() { char t[10] = ""; if (incident) snprintf(t, sizeof(t), "#%u ", (unsigned)incident); return t; } // the open incident, see requests.h

static String placesText(uint32_t sections, const char* what, const char* how) { // "BRANCH 2, 5 IS GONE (from the right, 5 = shamash)"
  String text;
  char part[8];
  for (int k = SECTIONS - 1; k >= 0; k--) if (sections >> k & 1) { snprintf(part, sizeof(part), "%s%d", text.length() ? ", " : "", placeOf(k)); text += part; }
  return String(what) + " " + text + " IS " + how + " (from the right, 5 = shamash)";
}

// The black box of power_meter.h: the 5 seconds around something that went wrong with the power. mV/mA, the older part as the average of every 10 readings, the last half second before it
// and the half second after it each one, the reading when it happened marked with >. About 2.5 KB each time, so it has a Budget
static void logBlackBox() {
  static Budget budget;
  if (!keptReady) return;
  if (!budget.allows()) { blackBoxWritten(); return; }
  const BlackBox& b = keptBox;
  const uint32_t have = min((uint32_t)BOX_READINGS, b.n), first = b.n - have, close = keptEvent >= first + BOX_AFTER ? keptEvent - BOX_AFTER : first;
  auto at = [&](uint32_t i) -> const BoxReading& { return b.r[(b.next + BOX_READINGS - (b.n - i)) % BOX_READINGS]; };
  auto mV = [](const BoxReading& x) { return (long)x.volts * 5 / 4; };
  auto mA = [](const BoxReading& x) { return (long)abs(x.shunt) * 25 / max(1, (int)shared.shunt); };
  long leastV = 1L << 30, mostV = 0, leastA = 1L << 30, mostA = 0;
  for (uint32_t i = first; i < b.n; i++) { leastV = min(leastV, mV(at(i))); mostV = max(mostV, mV(at(i))); leastA = min(leastA, mA(at(i))); mostA = max(mostA, mA(at(i))); }
  if (!have) { note("BLACK BOX", "%s, but there are no readings", keptWhy); blackBoxWritten(); return; }
  note("BLACK BOX", "%s%s. %lu readings, one every %d ms: %ld to %ld mV, %ld to %ld mA. mV/mA, > = when it happened", tag().c_str(), keptWhy, (unsigned long)have, (int)readEvery, leastV, mostV, leastA, mostA);
  String line;
  int inLine = 0;
  char part[24];
  auto flush = [&](const char* title) { if (inLine) note("BLACK BOX", "%s%s", title, line.c_str()); line = ""; inLine = 0; };
  for (uint32_t i = first; i + 10 <= close; i += 10) {
    long v = 0, a = 0;
    for (uint32_t j = i; j < i + 10; j++) { v += mV(at(j)); a += mA(at(j)); }
    snprintf(part, sizeof(part), " %ld/%ld", v / 10, a / 10);
    line += part;
    if (++inLine == 20) flush("every 10:");
  }
  flush("every 10:");
  for (uint32_t i = close; i < b.n; i++) {
    snprintf(part, sizeof(part), " %s%ld/%ld", i == keptEvent ? ">" : "", mV(at(i)), mA(at(i)));
    line += part;
    if (++inLine == 20) flush("each:");
  }
  flush("each:");
  blackBoxWritten();
}

static void logParts() { // what comes and goes by itself
  static const char* const WIFI[] = {"not set", "trying to join", "joined", "lost, trying again", "wrong password", "not found", "could not join"};
  static const char* const CLOCK[] = {"no clock chip", "E303 clock chip lost its time, is the battery empty?", "clock chip is right", "clock chip runs, but nobody told it the real time yet"};
  static int wifi = HOME_NONE, chip = NO_CHIP;
  static bool uv = false, volts = false, tools = false;
  static uint16_t bad = 0;
  static uint8_t error = 0;
  static uint32_t time = 0, timeAt = 0;
  static Budget wifiBudget, chipBudget, otherBudget;
  static bool told = false;
  logBlackBox();
  if (!told) { // once at every start: which of the three chips are there. After this only what changes
    told = true;
    chip = clockChip; uv = uvLive; volts = meterLive;
    note("chips", "%s, UV sensor %s, power meter %s", chip == NO_CHIP ? "E302 clock NOT FOUND" : CLOCK[chip], uv ? "found" : "NOT FOUND (E304)", volts ? "found" : "NOT FOUND (E301), so missing branches can't be noticed");
  }
  if (wifi != shared.homeWifi && wifiBudget.allows()) {
    wifi = shared.homeWifi;
    if (wifi == HOME_ON) note("home Wi-Fi", "joined, %d dBm", (int)WiFi.RSSI());
    else note("home Wi-Fi", "%s. Last reason %u", WIFI[wifi], (unsigned)whyNot);
  }
  if (chip != clockChip && chipBudget.allows()) note("chips", "%s", CLOCK[chip = clockChip]);
  if (uv != uvLive && chipBudget.allows()) note("chips", "UV sensor %s", (uv = uvLive) ? "found" : "DOES NOT ANSWER ANYMORE");
  if (volts != (meterLive) && chipBudget.allows()) note("chips", "power meter %s", (volts = meterLive) ? "found" : "DOES NOT ANSWER ANYMORE");
  if (bad != shared.badLines && chipBudget.allows()) note("strips", "E305 data lines that could not start: %u (one bit for each section)", bad = shared.badLines);
  if (tools != toolOn()) note("tools", (tools = toolOn()) ? selfChecking() ? "self-check: on" : "counting or lining up: on" : "off");
  if (error != errorFlag) { error = errorFlag; if (error && chipBudget.allows()) note("WLED", "error %u", error); }
  // the time: when it becomes known, and when the phone moves it
  const uint32_t now = clockNow();
  if (now && (!time || unsaved.up < timeAt)) note("clock", "knows the time now, %lu seconds after the start", (unsigned long)unsaved.up);
  // when it moves, clock.h says by how much and who moved it
  time = now;
  timeAt = unsaved.up;
  if (meter.milliVolts >= 0) {
    const int32_t now = meter.milliVolts;
    leastVolts = leastVolts < 0 ? now : min(leastVolts, now);
    mostVolts = max(mostVolts, now);
  }
  // the current
  static uint32_t anomalies = 0, tables = 0;
  static Budget currentBudget;
  if (anomalies != shared.anomalyCount && currentBudget.allows()) {
    anomalies = shared.anomalyCount;
    String what = shared.anomalyKind == OVERCURRENT && shared.flags & HARD_SHORT ? "E102 HARD SHORT, the strips stay without power" : shared.anomalyKind == OVERCURRENT ? "E103 OVERCURRENT, the strips' power was cut (the power lines before say by what)" : "";
    if (!what.length() && shared.branches.leaks) what = placesText(shared.branches.leaks, "E201 BRANCH", "DAMAGED, it takes too much");
    else if (!what.length() && shared.branches.damaged) what = placesText(shared.branches.damaged, "E201 BRANCH", "DAMAGED, a short");
    else if (!what.length() && shared.branches.gone & ~shared.branches.noData) what = placesText(shared.branches.gone & ~shared.branches.noData, "E202 BRANCH", "GONE");
    else if (!what.length() && shared.branches.noData) what = placesText(shared.branches.noData, "E209 BRANCH", "HAS POWER, NO DATA");
    else if (!what.length() && shared.anomalyKind == SOMETHING_OFF) what = "E204 SOMETHING IS OFF, but no branch is gone";
    else if (!what.length() && shared.branches.deadBulbs) what = placesText(shared.branches.deadBulbs, "E203 THE BULB OF BRANCH", "DEAD");
    else if (!what.length()) what = "normal again";
    if (what != "normal again") openIncident(); // what comes by itself, like a branch the calibration found missing
    note("errors", "%s%s. It takes %ld mA, it should be %ld", tag().c_str(), what.c_str(), lroundf(lastReading.live), lroundf(lastReading.predicted));
  }
  static bool leakAll = false;
  if (leakAll != shared.branches.leakAll) {
    leakAll = shared.branches.leakAll;
    if (leakAll) openIncident();
    note("errors", leakAll ? "%sE208 A LEAK: much too much current for a long time, and no branch is it. It takes %ld mA, it should be %ld" : "%sE208 the leak is over. It takes %ld mA, it should be %ld", tag().c_str(), lroundf(lastReading.live), lroundf(lastReading.predicted));
  }
  static uint16_t flags = 0;
  if (flags != shared.flags) {
    static const char* const FLAG[] = {"E105 nearly no current", "E104 nearly no voltage", "looks like a battery", "E102 hard short", "E101 WRONG VOLTAGE, the strips get no power", "E301 THE POWER METER DOESN'T ANSWER", "E205 measured, but NO BRANCH TAKES ANY CURRENT: nothing is plugged in, or the meter is wired wrong", "E106 THE MOSFET IS STUCK ON, current flows while it is off"};
    for (int i = 0; i < 8; i++) if ((flags ^ shared.flags) >> i & 1) { if (shared.flags >> i & 1 && (1 << i) != LIKELY_BATTERY) openIncident(); note("errors", "%s%s%s. Now %ld mV, %ld mA", tag().c_str(), FLAG[i], shared.flags >> i & 1 ? "" : ": over", (long)meter.milliVolts, (long)meter.milliAmps); }
    flags = shared.flags;
  }
  static uint32_t done = 0;
  if (done != calibrationsDone) {
    done = calibrationsDone;
    static const char* const WHY[] = {"", "there is no power meter", "the power meter said nothing new", "this is one test strip, not a menorah", "no branch takes any current"};
    if (noTable != TABLE_MADE) note("current", "not measured: %s", WHY[noTable]);
  }
  if (tables != currentsMade) {
    tables = currentsMade;
    if (currents.missing) note("current", "%s, says the calibration", placesText(currents.missing, "BRANCH", "GONE").c_str());
    if (currents.deadBulbs) note("current", "%s, says the calibration", placesText(currents.deadBulbs, "THE BULB OF BRANCH", "DEAD").c_str());
    note("current", "measured, mA. [section,bulb,red,green,blue,white]: %s", currentsText().c_str());
  }
  if (const char* alarmNote = nextNote(NOTE_ALARM)) { note("ALARM", "%s. %s", alarmNote, shared.branches.gone ? placesText(shared.branches.gone, "BRANCH", "GONE").c_str() : "All branches are there"); }
  static uint16_t hot = 0;
  if (shared.hotPlug & ~hot) note("errors", "%s%s", tag().c_str(), placesText(shared.hotPlug & ~hot, "E207 BRANCH", "PLUGGED IN WHILE THE MENORAH WAS ON").c_str());
  hot = shared.hotPlug;
  static uint32_t checks = 0;
  if (checks != checksDone) {
    checks = checksDone;
    note("check", "self-check done, %u dead pixels%s. rows [section,LEDs found,the shorter strip ends at,preset,as it was set]: %s", checked.deadCount, checked.deadCount ? " (E206)" : "", checkText().c_str());
  }
  // more detail: the power every 10 seconds, with the lowest and highest second in between. And when it ends by itself
  static int32_t detailLeast = -1, detailMost = -1, detailLeastMa = -1, detailMostMa = -1;
  static uint32_t detailAt = 0;
  static bool detailWas = false;
  if (detailWas && !detailed() && detailSince) note("log", "more detail: ended by itself, after 24 hours");
  detailWas = detailed();
  if (detailWas && meter.milliVolts >= 0) {
    auto widen = [](int32_t& least, int32_t& most, int32_t v) { least = least < 0 ? v : min(least, v); most = max(most, v); };
    widen(detailLeast, detailMost, meter.milliVolts);
    widen(detailLeastMa, detailMostMa, meter.milliAmps);
    if (unsaved.up - detailAt >= 10) {
      static const char* const STRIPS[] = {"off", "check", "rise", "on"};
      const bool fresh = lastReading.at && millis() - lastReading.at < 2000;
      note("power", "%ld mV (%ld to %ld), %ld mA (%ld to %ld), should be %ld. Strips %s%s%s, most since plugged in %ld mA", (long)meter.milliVolts, (long)detailLeast, (long)detailMost, (long)meter.milliAmps, (long)detailLeastMa, (long)detailMostMa,
           fresh ? lroundf(lastReading.predicted) : -1L, STRIPS[shared.strips & 3], shared.powerCut ? ", CUT" : "", shared.powerSettles ? ", settling" : "", (long)meter.most);
      detailAt = unsaved.up;
      detailLeast = detailMost = detailLeastMa = detailMostMa = -1;
    }
  }
  // the incident is over once everything is normal for 5 seconds
  static uint32_t calmSince = 0;
  const bool calm = !shared.anomaly && shared.anomalyKind == ALL_NORMAL && !(shared.flags & ~LIKELY_BATTERY) && !shared.powerCut && !shared.powerSettles && !shared.branches.leakAll && trip.state == POWER_OK && !calibrating();
  if (!incident || !calm) calmSince = 0;
  else if (!calmSince) calmSince = max(1UL, (unsigned long)millis());
  else if (millis() - calmSince >= 5000) { note("errors", "%sover: all normal again, %lu seconds after it began", tag().c_str(), (unsigned long)((calmSince - incidentSince) / 1000)); closeIncident(); calmSince = 0; }
  if (incident && !calm && millis() - incidentLast >= 120000) { note("errors", "%ssettled: nothing new for 2 minutes, what is wrong stays as the lines before say. The next problem gets a number of its own", tag().c_str()); closeIncident(); }
  // set by something else than us, like WLED's own page or app
  if (!pageAt && !toolOn() && unsaved.up % 5 == 0 && toldSettings) logChange("other", "", &otherBudget);
}

static void runLog() {
  static uint32_t at = 0, healthAt = 0, loopAt = 0;
  if (loopAt && !shared.updating) longestLoop = max(longestLoop, (uint32_t)(millis() - loopAt));
  loopAt = millis();
  static bool updating = false;
  if (updating != shared.updating) {
    updating = shared.updating;
    note("update", updating ? "new firmware is coming in" : "BROKE OFF, goes on with the old firmware");
    saveLog();
    unsavedSince = 0;
  }
  if (updating) return;
  if (pageAt && (millis() - pageAt >= 1500 || millis() - pageSince >= 15000)) settlePage();
  logIgnored();
  LogLine l;
  uint16_t dropped;
  while (nextLog(l, dropped)) {
    if (dropped) note("log", "%u lines were left out here, too many at once", dropped);
    if (!l.at) continue;
    const uint32_t ago = millis() - l.at;
    if (ago >= 2000) note(l.who, "%s (%lu.%lu s ago)", l.text, (unsigned long)(ago / 1000), (unsigned long)(ago / 100 % 10));
    else note(l.who, "%s", l.text);
    l.at = 0;
  }
  sendSerial();
  if (unsavedSince && millis() - unsavedSince >= SAVE_LOG_AFTER) unsavedSince = saveLog() ? 0 : millis();
  const uint32_t seconds = (millis() - at) / 1000;
  if (!seconds || !shared.started) return;
  if (at) unsaved.up += seconds;
  at += seconds * 1000;
  logParts();
  if (!toldSettings && unsaved.up >= 5) { toldSettings = true; logSettings(); healthAt = 0; }
  if (unsaved.up >= healthAt + (healthAt ? 3600 : 60)) { healthAt = unsaved.up; logHealth(); }
}

// ---- the whole log as one file, piece by piece, so it needs almost no memory
// A file to save, not to show: with its name. A phone's pop-up browser for the menorah's Wi-Fi can't save what a page made itself, only what comes from an address (Aharon, Jan 1)
static bool endsIn(const char* text, const char* end) { const size_t a = strlen(text), b = strlen(end); return a >= b && !strcmp(text + a - b, end); }
static bool goodFileName(const String& name) {
  const char* t = name.c_str();
  const size_t n = strlen(t);
  if (n < 5 || n > 47 || !(endsIn(t, ".txt") || endsIn(t, ".json"))) return false;
  for (size_t i = 0; i < n; i++) if (!isalnum((unsigned char)t[i]) && t[i] != '.' && t[i] != '-' && t[i] != '_') return false;
  return true;
}
static void asFile(AsyncWebServerResponse* r, const char* name) {
  char text[80];
  snprintf(text, sizeof(text), "attachment; filename=\"%s\"", name);
  r->addHeader("Content-Disposition", text);
}

static void sendLogbook(AsyncWebServerRequest* request) { // ?dl=menorah-log-2027-01-01.txt: as a file with that name. ?tail=N: only the newest N bytes
  struct Sending { File file[2]; size_t left[2] = {0, 0}; std::vector<uint8_t> rest; size_t sent = 0; bool skipLine = false; };
  auto s = std::make_shared<Sending>();
  s->rest.resize(sizeof(unsaved.text));
  portENTER_CRITICAL(&logLock);
  const size_t rest = min((size_t)unsaved.used, sizeof(unsaved.text));
  memcpy(s->rest.data(), unsaved.text, rest);
  portEXIT_CRITICAL(&logLock);
  s->rest.resize(rest);
  const char* const names[2] = {LOG_OLD, LOG_NOW};
  for (int i = 0; i < 2; i++) if (WLED_FS.exists(names[i]) && (s->file[i] = WLED_FS.open(names[i], "r"))) s->left[i] = s->file[i].size(); // as it is now, more may come
  if (request->hasArg("tail")) { // from the front: whole lines only, so the first one that was cut is skipped too
    const size_t want = strtoul(request->arg("tail").c_str(), nullptr, 10), all = s->left[0] + s->left[1] + s->rest.size();
    size_t skip = want < all ? all - want : 0;
    for (int i = 0; i < 2 && skip; i++) { const size_t n = min(skip, s->left[i]); if (n) { s->file[i].seek(s->file[i].position() + n); s->left[i] -= n; skip -= n; } }
    s->sent = min(skip, s->rest.size());
    s->skipLine = want < all;
  }
  AsyncWebServerResponse* r = request->beginChunkedResponse("text/plain; charset=utf-8", [s](uint8_t* to, size_t room, size_t) -> size_t {
    while (s->skipLine) { // up to and with the end of the line that was cut
      uint8_t c;
      if (s->left[0]) { if (s->file[0].read(&c, 1) != 1) { s->left[0] = 0; continue; } s->left[0]--; }
      else if (s->left[1]) { if (s->file[1].read(&c, 1) != 1) { s->left[1] = 0; continue; } s->left[1]--; }
      else if (s->sent < s->rest.size()) c = s->rest[s->sent++];
      else break;
      if (c == '\n') s->skipLine = false;
    }
    for (int i = 0; i < 2; i++) if (s->left[i]) {
      const size_t n = s->file[i].read(to, min(room, s->left[i]));
      s->left[i] = n ? s->left[i] - n : 0;
      if (n) return n;
    }
    const size_t n = min(room, s->rest.size() - s->sent);
    memcpy(to, s->rest.data() + s->sent, n);
    s->sent += n;
    return n; // 0 = that was all
  });
  r->addHeader("Cache-Control", "no-store");
  if (request->hasArg("dl") && goodFileName(request->arg("dl"))) asFile(r, request->arg("dl").c_str());
  request->send(r);
}
