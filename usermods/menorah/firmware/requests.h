#pragma once
// Where every input leaves what it wants: the remote, the page, the box buttons, the sunset sensor and the timer.
// An input does nothing by itself. The loop carries everything out in one place, apply.h, so two inputs never fight over a value.

/*
 * leave(NEXT_NIGHT)   one step, like a button press. For anything that has buttons
 * saveSoon()          the settings have to be saved
 * leaveChange(c)      values, like the page sends them. Only the ones that are set
 * The first two can be left from any task.
 */
enum Step : uint8_t { TURN_ON, TURN_OFF, BRIGHTER, DIMMER, NEXT_NIGHT, EFFECT_BACK, EFFECT_NEXT, FASTER, SLOWER, INTENSITY, COLOR_A, COLOR_B,
  DIMMER_ROUND, NIGHT_BY_HAND, NIGHT_AT_SUNSET, NIGHT_EVERY_24H, NEXT_DELAY, SAVING_OFF, SAVING_ECO, HARD_RESET, // the box
  NEXT_IN_DEMO,
  MEASURE, // the calibration of the current, see current_calibration.h
  RESTART, // the way out of a hard short, see overcurrent.h
  CHECK_ALL, CHECK_STOP, USE_LENGTHS, USE_MATCHING, // the full self-check, see self_check.h. Use the lengths it found: all, or only those that match the preset
  VISUAL_ALL, VISUAL_STOP, // the visual check, see tools.h
  // these happen by themselves, so they are never skipped. STARTS_DARK = it was already dark when the plug went in
  NIGHT_PASSED, SUNSET, SUNRISE, STARTS_DARK, CANDLE_TIME, DATE_SAYS };
static bool byItself(int step) { return step >= NIGHT_PASSED; }
// While a tool is on (tools.h, self_check.h) a press does nothing, it only shows in the log. These still count
static bool worksWithTool(int step) { return byItself(step) || step == MEASURE || step == CHECK_STOP || step == VISUAL_STOP || step == RESTART || step == HARD_RESET; }

static portMUX_TYPE requestLock = portMUX_INITIALIZER_UNLOCKED;
enum Who : uint8_t { BY_ITSELF, BY_REMOTE, BY_BOX, BY_PAGE }; // only for the log
struct Asked { uint8_t step; Who who; uint8_t id[3]; }; // id = the end of the remote's address
static Asked steps[8];             // the loop has not carried these out yet
static Asked asked;                // the one it carries out now
static uint8_t stepsIn = 0, stepsOut = 0;

static void leave(Step step, Who who = BY_ITSELF, const uint8_t* id = nullptr) {
  portENTER_CRITICAL(&requestLock);
  if ((uint8_t)(stepsIn - stepsOut) >= 8 && byItself(step)) { // full: the oldest press makes room
    uint8_t i = stepsOut;
    while (i != stepsIn && byItself(steps[i & 7].step)) i++;
    if (i != stepsIn) { for (stepsIn--; i != stepsIn; i++) steps[i & 7] = steps[(uint8_t)(i + 1) & 7]; }
  }
  if ((uint8_t)(stepsIn - stepsOut) < 8) steps[stepsIn++ & 7] = {step, who, {id ? id[0] : (uint8_t)0, id ? id[1] : (uint8_t)0, id ? id[2] : (uint8_t)0}};
  portEXIT_CRITICAL(&requestLock);
}

static int nextStep() { // -1 = none
  int step = -1;
  portENTER_CRITICAL(&requestLock);
  if (stepsIn != stepsOut) { asked = steps[stepsOut++ & 7]; step = asked.step; }
  portEXIT_CRITICAL(&requestLock);
  return step;
}

// Presses from while nobody carried anything out, like during an update: too late now. What happened by itself stays
static void dropPresses() {
  portENTER_CRITICAL(&requestLock);
  uint8_t to = stepsOut;
  for (uint8_t i = stepsOut; i != stepsIn; i++) if (byItself(steps[i & 7].step)) steps[to++ & 7] = steps[i & 7];
  stepsIn = to;
  portEXIT_CRITICAL(&requestLock);
}

// Paired remotes, by the last 3 bytes of their address, the way the log shows them. None = every remote works.
constexpr uint8_t MAX_PAIRED = 4;
struct Paired {
  uint8_t count = 0, id[MAX_PAIRED][3];
  bool has(const uint8_t* end) const { for (int i = 0; i < count; i++) if (!memcmp(id[i], end, 3)) return true; return false; }
  bool add(const uint8_t* end) { if (count >= MAX_PAIRED || has(end)) return false; memcpy(id[count++], end, 3); return true; }
};

constexpr int TUNES = 25;             // numbers for the current check on the Advanced page
struct Change {
  int8_t   on = -1, level = -1, night = -1, smooth = -1; // -1 = leave it as it is
  int8_t   nightMode = -1, delay = -1, saving = -1, lockRemotes = -1, lockBox = -1;
  bool     hasSchedule = false, hasBattery = false;
  Schedule schedule;
  Battery  battery;
  int32_t  sunLevel = -1;
  int32_t  shunt = -1;
  bool     hasLightAt = false;
  uint16_t lightAt[3];
  int8_t   demo = -1;
  bool     favorites = false;         // with demo = 1
  int16_t  effect = -1, speed = -1, intensity = -1;
  uint8_t  mineCount = 0, mine[MAX_MINE];
  uint8_t  colorCount = 0;
  uint32_t color[6];
  int8_t   pairing = -1;
  bool     hasPaired = false;
  Paired   paired;
  bool     bySwitch = false;          // the size comes from the switch in the box
  int8_t   size = -1, order = -1, strip = -1, white = -1, skip = -1;
  int32_t  limit = -1;
  bool     hasShape = false;
  Shape    shape;
  bool     hasAdjust = false, hasPins = false, reset = false;
  Adjust   adjust[SECTIONS];
  int8_t   pins[PARTS];
  bool     hasTunes = false;
  uint16_t tune[TUNES];               // in the order of settings.h
  int8_t   alarm = -1;
  uint8_t  seenCount = 0;             // errors that someone has seen, by code
  uint16_t seen[MOST_SEEN];
  int8_t   wifi = -1;                 // 1 = join this one, 0 = forget it
  char     wifiName[33] = "", wifiPass[65] = "";

  void add(const Change& c) { // c came later: only what is set in it counts. Every value above needs its line here, the check in rules.py looks
    if (c.reset) { // whatever was asked before it doesn't matter anymore, but the switch in the box is still where it is
      const int8_t box = bySwitch ? size : -1;
      *this = c;
      if (box >= 0) { size = box; bySwitch = true; }
      return;
    }
    const auto one = [](int8_t& to, int8_t v) { if (v >= 0) to = v; };
    one(on, c.on); one(level, c.level); one(night, c.night); one(smooth, c.smooth);
    one(nightMode, c.nightMode); one(delay, c.delay); one(saving, c.saving); one(lockRemotes, c.lockRemotes); one(lockBox, c.lockBox);
    if (c.hasSchedule) { hasSchedule = true; schedule = c.schedule; }
    if (c.hasBattery) { hasBattery = true; battery = c.battery; }
    if (c.sunLevel >= 0) sunLevel = c.sunLevel;
    if (c.shunt >= 0) shunt = c.shunt;
    if (c.hasLightAt) { hasLightAt = true; memcpy(lightAt, c.lightAt, sizeof(lightAt)); }
    if (c.demo >= 0) { demo = c.demo; favorites = c.favorites; }
    if (c.effect >= 0) effect = c.effect;
    if (c.speed >= 0) speed = c.speed;
    if (c.intensity >= 0) intensity = c.intensity;
    if (c.mineCount) { mineCount = c.mineCount; memcpy(mine, c.mine, sizeof(mine)); }
    if (c.colorCount) { colorCount = c.colorCount; memcpy(color, c.color, sizeof(color)); }
    one(pairing, c.pairing);
    if (c.hasPaired) { hasPaired = true; paired = c.paired; }
    if (c.bySwitch || !bySwitch) { one(size, c.size); bySwitch |= c.bySwitch; } // the switch decides, not the page
    one(order, c.order); one(strip, c.strip); one(white, c.white); one(skip, c.skip);
    if (c.limit >= 0) limit = c.limit;
    if (c.hasShape) { hasShape = true; shape = c.shape; }
    if (c.hasAdjust) { hasAdjust = true; for (int i = 0; i < SECTIONS; i++) adjust[i] = c.adjust[i]; }
    if (c.hasPins) { hasPins = true; memcpy(pins, c.pins, sizeof(pins)); }
    if (c.hasTunes) { hasTunes = true; memcpy(tune, c.tune, sizeof(tune)); }
    one(alarm, c.alarm);
    for (int i = 0; i < c.seenCount && seenCount < MOST_SEEN; i++) seen[seenCount++] = c.seen[i];
    if (c.wifi >= 0) { wifi = c.wifi; memcpy(wifiName, c.wifiName, sizeof(wifiName)); memcpy(wifiPass, c.wifiPass, sizeof(wifiPass)); }
  }
};
static std::atomic<uint32_t> phoneTime{0}; // from the phone's clock, for clock.h. 0 = nothing new
static std::atomic<int> phoneZone{NO_ZONE};      // minutes ahead of UTC in December, also from the phone
// ---- the sensor test on the Advanced page (Aharon, Jan 1): made-up readings go into the same values that the real chips fill, so everything after them works as usual.
// The owners take them: power_meter.h the volts and amps, sensor.h the UV, clock.h the time. It ends by itself after FAKE_LASTS, or at a restart, since it is only in memory
constexpr uint32_t FAKE_LASTS = 600000; // ms
struct Fake { int32_t milliVolts = -1, milliAmps = -1, uv = -1; uint32_t time = 0; uint32_t since = 0; bool on = false; }; // -1 or 0 = the real one
static Fake fakeAsked;
static void leaveFake(const Fake& f) { portENTER_CRITICAL(&requestLock); fakeAsked = f; fakeAsked.since = millis(); portEXIT_CRITICAL(&requestLock); }
static Fake fakeNow() { // also from the meter's task
  portENTER_CRITICAL(&requestLock);
  if (fakeAsked.on && millis() - fakeAsked.since >= FAKE_LASTS) fakeAsked = Fake();
  const Fake f = fakeAsked;
  portEXIT_CRITICAL(&requestLock);
  return f;
}
static long fakeLeft() { const Fake f = fakeNow(); return f.on ? (long)((FAKE_LASTS - (millis() - f.since)) / 1000) : -1; } // seconds, for the page. -1 = off

static void leaveTime(uint32_t time, int zone) { if (zone >= -720 && zone <= 840) phoneZone = zone; phoneTime = time; }
static uint32_t nextTime() { return phoneTime.exchange(0); }
static int nextZone() { return phoneZone.exchange(NO_ZONE); }
static Change change;
static volatile bool changeWaiting = false;

static void leaveChange(const Change& c) { // on top of one that still waits, so two inputs never undo each other
  portENTER_CRITICAL(&requestLock);
  change.add(c);
  changeWaiting = true;
  portEXIT_CRITICAL(&requestLock);
}
static bool nextChange(Change& c) {
  if (!changeWaiting) return false;
  portENTER_CRITICAL(&requestLock);
  c = change;
  change = Change();
  changeWaiting = false;
  portEXIT_CRITICAL(&requestLock);
  return true;
}

// ---- saving. Nobody tells WLED to save by itself: while a tool is on, one of the lines is longer than its setting, and that would be saved with it
static void saveSoon(uint32_t wait = 5000) { shared.saveAt = max(1UL, (unsigned long)(millis() + wait)); } // it waits until the pressing stops, to spare the memory chip
static bool timeToSave() { // for menorah.cpp, true once
  if (!shared.saveAt || (int32_t)(millis() - shared.saveAt) < 0) return false;
  shared.saveAt = 0;
  return true;
}

// ---- the tools on the Advanced page, from the page every 2 seconds. It stays until another one comes, or until the page goes quiet
constexpr uint32_t TOOL_TIMEOUT = 10000;
enum ToolKind : uint8_t { NO_TOOL, COUNT, LINE_UP, SELF_CHECK, VISUAL }; // SELF_CHECK and VISUAL are never asked for here, see self_check.h and startVisual()
struct Tool { uint8_t kind = NO_TOOL; int8_t section = 0; uint16_t n = 0; uint32_t at = 0; };
static Tool toolAsked;
static Adjust triedAsked[SECTIONS];     // for LINE_UP
static bool triedNew = false;
static void leaveTool(const Tool& t, const Adjust* tried = nullptr) {
  portENTER_CRITICAL(&requestLock);
  toolAsked = t;
  if (tried) { for (int i = 0; i < SECTIONS; i++) triedAsked[i] = tried[i]; triedNew = true; }
  portEXIT_CRITICAL(&requestLock);
}
static Tool toolWanted(Adjust* tried, bool& fresh) { // fresh = give me what is being tried, also if it isn't new. Afterwards: it is in tried
  portENTER_CRITICAL(&requestLock);
  if (toolAsked.kind && millis() - toolAsked.at > TOOL_TIMEOUT) toolAsked = Tool(); // the page is gone
  const Tool t = toolAsked;
  fresh = t.kind == LINE_UP && (triedNew || fresh);
  if (fresh) { triedNew = false; for (int i = 0; i < SECTIONS; i++) tried[i] = triedAsked[i]; }
  portEXIT_CRITICAL(&requestLock);
  return t;
}

// ---- lines for the log, from parts that come before logbook.h. Written with the numbers of that moment, not of when the log gets to it.
// A queue, so that two in the same moment both get there. When it is full, the newest are counted and left out, the log says how many. From any task
constexpr int LOG_WAITING = 12;
struct LogLine { uint32_t at = 0; char who[14] = ""; char text[200] = ""; }; // at = ms
static LogLine logWaiting[LOG_WAITING];
static uint8_t logFirst = 0, logCount = 0;
static uint16_t logDropped = 0;
// An incident: one problem, from the part that first notices it to the end. Its number is on every line of every part that handles it, "#14 ...", so it can be
// followed through the branch watch, a probe, the overcurrent and the errors, also with other lines in between. One at a time: what goes wrong while one is open is part of it.
// logbook.h ends it once everything is normal again for 5 seconds, or when nothing new came for 2 minutes (a branch that stays unplugged). Only from the loop
static uint16_t incident = 0, incidents = 0; // the open one, 0 = none. And how many there were since the start
static uint32_t incidentSince = 0, incidentLast = 0; // ms: when it began, and its last line
static void openIncident() { if (!incident) { incident = ++incidents; incidentSince = millis(); } incidentLast = millis(); }
static void closeIncident() { incident = 0; }

static void leaveText(const char* who, bool tagged, const char* format, va_list values) {
  LogLine l;
  l.at = millis();
  strlcpy(l.who, who, sizeof(l.who));
  int n = tagged && incident ? snprintf(l.text, sizeof(l.text), "#%u ", (unsigned)incident) : 0;
  if (n) incidentLast = l.at;
  vsnprintf(l.text + n, sizeof(l.text) - n, format, values);
  portENTER_CRITICAL(&requestLock);
  if (logCount < LOG_WAITING) logWaiting[(logFirst + logCount++) % LOG_WAITING] = l;
  else logDropped++;
  portEXIT_CRITICAL(&requestLock);
}
static void leaveLog(const char* who, const char* format, ...) { va_list v; va_start(v, format); leaveText(who, false, format, v); va_end(v); }
static void leaveFault(const char* who, const char* format, ...) { openIncident(); va_list v; va_start(v, format); leaveText(who, true, format, v); va_end(v); } // something is wrong: it starts an incident, or is part of the open one
static void leaveStep(const char* who, const char* format, ...) { va_list v; va_start(v, format); leaveText(who, true, format, v); va_end(v); } // a step in handling it: with the number of the open incident, if there is one
static bool nextLog(LogLine& l, uint16_t& dropped) { // the oldest first. dropped = how many were left out before it
  portENTER_CRITICAL(&requestLock);
  const bool any = logCount > 0;
  if (any) { l = logWaiting[logFirst]; logFirst = (logFirst + 1) % LOG_WAITING; logCount--; }
  dropped = logDropped;
  logDropped = 0;
  portEXIT_CRITICAL(&requestLock);
  return any || dropped;
}
// More in the log, for finding a fault: every probe, every step of the calibration, the power every 10 seconds. From the Advanced page, POST /menorah ld=1 (0 = off).
// It ends by itself after DETAIL_LASTS and at a restart, so it can't fill the log of a menorah that is sold. From any task
constexpr uint32_t DETAIL_LASTS = 24 * 3600000UL;
static std::atomic<uint32_t> detailSince{0}; // ms, 0 = off
static void leaveDetail(bool on) { detailSince = on ? max(1UL, (unsigned long)millis()) : 0; }
static bool detailed() { const uint32_t since = detailSince; return since && millis() - since < DETAIL_LASTS; }
static long detailLeft() { const uint32_t since = detailSince; return detailed() ? (long)((DETAIL_LASTS - (millis() - since)) / 1000) : -1; } // seconds, for the page. -1 = off
// The sensor recorder (recorder.h), from the Advanced page: POST /menorah rec=which (one bit each: 1 voltage, 2 current, 4 UV and light, 8 chip temperature, 0 = stop) and re=seconds
struct RecordAsk { uint8_t mask = 0, every = 5; bool fresh = false; };
static RecordAsk recordAsked;
static void leaveRecording(uint8_t mask, uint8_t every) { portENTER_CRITICAL(&requestLock); recordAsked.mask = mask; recordAsked.every = every; recordAsked.fresh = true; portEXIT_CRITICAL(&requestLock); }
static bool nextRecording(RecordAsk& r) { portENTER_CRITICAL(&requestLock); r = recordAsked; recordAsked.fresh = false; portEXIT_CRITICAL(&requestLock); return r.fresh; }
// The alarm's line gets the branches that are gone added by the log, so it keeps its own place. All others are lines like any other
enum NoteFrom : uint8_t { NOTE_ALARM, NOTE_CHECK, NOTE_POWER, NOTE_FAKE, NOTES };
static const char* notesLeft[NOTES] = {nullptr};
static void leaveNote(NoteFrom from, const char* text) {
  static const char* const WHO[NOTES] = {"ALARM", "check", "power", "sensor test"};
  if (from == NOTE_ALARM) notesLeft[from] = text;
  else leaveLog(WHO[from], "%s", text);
}
static const char* nextNote(NoteFrom from) { const char* text = notesLeft[from]; notesLeft[from] = nullptr; return text; }

// ---- a new part of the day begins, from saving.h. Only the newest counts
static SaveRow rowLeft;
static volatile bool rowWaiting = false;
static void leaveRow(const SaveRow& row) {
  portENTER_CRITICAL(&requestLock);
  rowLeft = row;
  rowWaiting = true;
  portEXIT_CRITICAL(&requestLock);
}
static bool nextRow(SaveRow& row) {
  if (!rowWaiting) return false;
  portENTER_CRITICAL(&requestLock);
  row = rowLeft;
  rowWaiting = false;
  portEXIT_CRITICAL(&requestLock);
  return true;
}

// ---- the current, from current_monitor.h, every frame. Not a row: a new one takes the place of the one before, so whoever is late only gets the newest
struct CurrentReading {
  uint32_t frame = 0, at = 0;           // at = ms
  float live = 0, predicted = 0;        // mA, both for the same frame
  float milliVolts = 0;
  bool  alert = false;                  // the power meter cut the power, and it isn't over yet. Then predicted is 0, and the current and the voltage mean nothing
  float swing = 0;                      // mA between the frames around this one. A lot = the picture jumps, and a few ms make a big difference
  float probe = 0;                      // of predicted: how much a test changed it, mA. Less than 0 = it made a branch dark
  float part[SECTIONS] = {0};           // of predicted: what every section takes on top of idle
  float bulb[SECTIONS] = {0};           // its bulb alone, that is in part too
};
static CurrentReading reading;
static volatile bool readingWaiting = false;

static void leaveReading(const CurrentReading& r) {
  portENTER_CRITICAL(&requestLock);
  reading = r;
  readingWaiting = true;
  portEXIT_CRITICAL(&requestLock);
}
static bool nextReading(CurrentReading& r) {
  if (!readingWaiting) return false;
  portENTER_CRITICAL(&requestLock);
  r = reading;
  readingWaiting = false;
  portEXIT_CRITICAL(&requestLock);
  return true;
}

// ---- a branch or a bulb that took nothing in the calibration, from current_calibration.h after every one. One bit for each section, 0 = all there
static uint16_t missingLeft = 0, deadBulbsLeft = 0, fusedLeft = 0; // fused = of the missing ones, those that took a spike first: their own fuse tripped
static volatile bool missingWaiting = false;
static void leaveMissing(uint16_t sections, uint16_t bulbs, uint16_t fused = 0) {
  portENTER_CRITICAL(&requestLock);
  missingLeft = sections;
  fusedLeft = fused & sections;
  deadBulbsLeft = bulbs;
  missingWaiting = true;
  portEXIT_CRITICAL(&requestLock);
}
static bool nextMissing(uint16_t& sections, uint16_t& bulbs, uint16_t& fused) {
  if (!missingWaiting) return false;
  portENTER_CRITICAL(&requestLock);
  sections = missingLeft;
  fused = fusedLeft;
  bulbs = deadBulbsLeft;
  missingWaiting = false;
  portEXIT_CRITICAL(&requestLock);
  return true;
}

// ---- a quick test of one branch: branch_watch.h asks for it, branch_probe.h lights it. The answer is in the readings
constexpr int8_t BULB_OF = 16;         // + the section: only its bulb
static volatile int8_t probeAsked = -1; // the section, or BULB_OF + the section, -1 = none
static void leaveProbe(int8_t section) { probeAsked = section; }
static int8_t nextProbe() { const int8_t section = probeAsked; probeAsked = -1; return section; }
static float probeChange = 0;           // and by how many mA that changed the frame that goes out now, for current_monitor.h
static void leaveProbeChange(float mA) { probeChange = mA; }

// ---- branches that came back while the strips had power, from branch_watch.h. One bit for each section
static std::atomic<uint16_t> hotPlugged{0};
static void leaveHotPlug(int section) { hotPlugged |= 1 << section; }
static uint16_t nextHotPlug() { return hotPlugged.exchange(0); }

// ---- a chip that was there doesn't answer, from power_checks.h: chips.h starts the wires over and looks for all of them
static std::atomic<bool> lookAgain{false};
static void leaveLookAgain() { lookAgain = true; }
static bool nextLookAgain() { return lookAgain.exchange(false); }

// ---- the strips take too much right after the MOSFET went on, from power_checks.h. Too little for the alert of the meter, so overcurrent.h cuts it
static std::atomic<bool> tooMuchLeft{false};
static void leaveTooMuch() { tooMuchLeft = true; }
static bool nextTooMuch() { return tooMuchLeft.exchange(false); }

// ---- the voltage went wrong while the lights were on, from power_checks.h. power_switch.h turns the MOSFET off, and its checks keep it off until the voltage is right again
static std::atomic<bool> voltsWrongLeft{false};
static void leaveVoltsWrong() { voltsWrongLeft = true; }
static bool nextVoltsWrong() { return voltsWrongLeft.exchange(false); }

// ---- the flags in shared.flags, from power_checks.h and overcurrent.h. Only leaves something when it changes
static uint16_t flagsLeft = 0;
static volatile bool flagsWaiting = false;
static void leaveFlag(PowerFlag flag, bool on) {
  portENTER_CRITICAL(&requestLock);
  const uint16_t now = on ? flagsLeft | flag : flagsLeft & ~flag;
  if (now != flagsLeft) { flagsLeft = now; flagsWaiting = true; }
  portEXIT_CRITICAL(&requestLock);
}
static bool nextFlags(uint16_t& flags) {
  if (!flagsWaiting) return false;
  portENTER_CRITICAL(&requestLock);
  flags = flagsLeft;
  flagsWaiting = false;
  portEXIT_CRITICAL(&requestLock);
  return true;
}

// ---- what branch_watch.h and overcurrent.h make of it, only when that changes. apply.h puts it in shared.anomaly and counts it, for everyone
static int8_t anomalyLeft = 0;
static AnomalyKind anomalyKindLeft = ALL_NORMAL;
static volatile bool anomalyWaiting = false;

static void leaveAnomaly(int8_t anomaly, AnomalyKind kind) {
  portENTER_CRITICAL(&requestLock);
  anomalyLeft = anomaly;
  anomalyKindLeft = kind;
  anomalyWaiting = true;
  portEXIT_CRITICAL(&requestLock);
}
static bool nextAnomaly(int8_t& anomaly, AnomalyKind& kind) {
  if (!anomalyWaiting) return false;
  portENTER_CRITICAL(&requestLock);
  anomaly = anomalyLeft;
  kind = anomalyKindLeft;
  anomalyWaiting = false;
  portEXIT_CRITICAL(&requestLock);
  return true;
}
