#pragma once
// The full self-check: lights every pixel alone, in each color, and measures it. Finds dead pixels and colors, and how long every strip really is.

/*
 * Started from the Advanced page (POST /menorah check=1, 0 = cancel), and by itself once: at the very first start of a new menorah, right after the calibration of the current (Aharon, Dec 31).
 * Not after updates. shared.checkedVersion is empty only on a menorah that has never been set up: settings.h fills it for one that comes from an older version,
 * and a saved result counts as done too. A hard reset forgets all of it, so the menorah starts like a new one (Aharon, Jan 1).
 * After the one that runs by itself, the visual check follows (tools.h).
 * While it runs it is a tool like Count LEDs (tools.h): the lights, the remote and the box wait, nobody judges the current, and the line that it is on is made longer.
 * For each section: one pixel after the other from the bulb on, red, green, blue, and white if there is one. All dark again every DARK_EVERY pixels, that is what a pixel is compared with.
 * The end of a strip: ENDS_AFTER pixels in a row that take nothing. So it needs no length to begin with.
 * A branch has more than one strip on the same data line, and one can be longer than the others (Aharon, Dec 31). Where the shorter one ends the current drops, and stays down until the end of the longer one.
 * That is a step, not a dead pixel: a pixel is only compared with others on the same step. The length is that of the longest one.
 * Dead: in some color it takes less than deadBelow percent of what the ones around it do. With two strips, one dead pixel in one of them is half of the current, so it has to be well over 50.
 * One short look at a pixel is lost in the noise of the meter now and then. So whatever looks dead, and an end that isn't clear, is looked at again, AGAIN times as long, and what still does after that, once more, that much longer again. Only the last look counts.
 * Only a pixel that was looked at again can be dead. The new looks change what its neighbours take, so one that was never looked at again can fall below them at the end (Dec 31: a good LED was called dead that way).
 * The result is saved in a file of its own. Dead pixels are the error E206 until a check finds none. GET /check has all of it.
 * By itself: lengths within 10% of the preset are used from then on, the others only show in the app and the log. It isn't done after a crash or a voltage drop, see startedBadly(), but at the next start.
 * Interrupted: nothing changes, and it starts over at the next start, at most MOST_TRIES times.
 * NOT TRIED on a real strip. One pixel takes a few mA and the meter counts in steps of 1.25 mA, only the average of many readings can see that.
 */
static Tune pixelTime = {20, 1000, 70}; // ms. How long each pixel is measured
static Tune deadBelow = {10, 95, 70};   // percent of the ones around it
constexpr int ENDS_AFTER = 5, DARK_EVERY = 16, MOST_DEAD = 60, MOST_TRIES = 3, STEPS = 4, AGAIN = 4, LOOKS = 3, MOST_AGAIN = 60, UNSURE_END = 8;
constexpr float LEAST_PIXEL = 2, LIT = 0.3f;   // mA, and as a part of a usual one, all colors together: less is nothing. One strip of two is still half
constexpr float LEAST_LOSS = 1.2f;             // mA. Less than that missing is noise
constexpr float SAME_STEP = 0.8f;              // less than this part of it until the end: a shorter strip ended
constexpr float DIM_END = 0.15f;               // the first ones after the end take more than this part of a usual pixel: maybe the end of a longer strip, look again
static const char CHECK_FILE[] = "/menorah-check.bin";
constexpr uint32_t CHECK_MAGIC = 0x43484B31;

struct DeadPixel { uint8_t section, colors; uint16_t pixel; }; // colors: one bit for red, green, blue, white. pixel = 1 is the first after the bulb
struct CheckResult {
  uint32_t magic, madeAt;       // madeAt = the time, 0 = not known
  char     version[24];
  uint8_t  size, byItself;
  int16_t  found[SECTIONS];     // how long the longest strip is. 0 = nothing lights, -1 = this menorah doesn't have it
  int16_t  shorter[SECTIONS];   // where the shortest one ends, 0 = they are the same
  int16_t  preset[SECTIONS], had[SECTIONS]; // had = as it was set when it was checked
  uint16_t deadCount;           // all of them, the list has the first MOST_DEAD
  DeadPixel dead[MOST_DEAD];
  uint32_t check;
};
static CheckResult checked = {};         // the last one that was finished. magic = 0: none
static uint32_t checksDone = 0;

struct SelfCheck {
  bool on = false, byItself = false, ready = false, marked = false, settled = false; // settled = the first all dark of this section was thrown away
  uint32_t since = 0, drawnAt = 0;       // drawnAt = when this step was really lit, 0 = not yet
  int  place = 0;                        // in RIGHT_TO_LEFT
  int  pixel = 0, color = -1;            // color -1 = all dark
  int  dark = 0, fails = 0;              // dark = pixels in a row that took nothing
  int  behind = 0, all = 1;              // pixels, for the progress
  float darkTakes = 0, darkSum = 0, darkWeight = 0; // all dark: the average of the last ones in this section
  float usual[COLORS] = {0};             // what a pixel takes, the average so far
  uint32_t many = 0;
  MeterTotal mark;
  float now[COLORS] = {0};               // of this pixel, mA
  std::vector<float> took[COLORS];       // of this section, mA
  std::vector<uint16_t> again;           // pixels to look at once more. pixel is again[againAt] then
  std::vector<uint8_t> looked;           // of this section: how often each pixel was looked at again
  size_t againAt = 0;
  int looks = 0;                         // how often the unclear ones were looked at again
  CheckResult result = {};
};
static SelfCheck self;
static bool selfChecking() { return self.on; }
static std::atomic<int8_t> checkPercent{-1};     // for the page, that is another task: what is in self can change any moment. -1 = it doesn't run
static std::atomic<bool> checkAlone{false};      // and it began by itself
static int selfCheckPercent() { return checkPercent; }
static bool selfCheckAlone() { return checkAlone; }
static void showCheck() {
  checkPercent = self.on ? min(99, (self.behind + (self.again.empty() ? self.pixel : (int)self.took[0].size())) * 100 / max(1, self.all)) : -1;
  checkAlone = self.on && self.byItself;
}

static uint32_t checkOf(const CheckResult& r) {
  const uint8_t* b = (const uint8_t*)&r;
  uint32_t sum = CHECK_MAGIC;
  for (size_t i = 0; i < offsetof(CheckResult, check); i++) sum = sum * 33 + b[i];
  return sum;
}
static void loadCheck() {
  File file = WLED_FS.exists(CHECK_FILE) ? WLED_FS.open(CHECK_FILE, "r") : File();
  if (!file) return;
  CheckResult r;
  const bool ok = file.read((uint8_t*)&r, sizeof(r)) == sizeof(r) && r.magic == CHECK_MAGIC && r.check == checkOf(r);
  file.close();
  if (ok) checked = r;
}
static int32_t deadPixelsNow() { // for errors.h. Another number for other pixels, -1 = none
  if (checked.magic != CHECK_MAGIC || !checked.deadCount || checked.size != shared.size) return -1;
  uint32_t sum = checked.deadCount;
  for (int i = 0; i < min((int)checked.deadCount, MOST_DEAD); i++) sum = sum * 31 + checked.dead[i].section * 5000 + checked.dead[i].pixel * 8 + checked.dead[i].colors;
  return (sum ^ sum >> 16) & 0xFFFF;
}

// ---- lighting it
static void aimCheck() { // the line of this section gets longer, but no more than needed: a long one takes longer to light
  const int k = RIGHT_TO_LEFT[self.place], line = lineFor(k), count = countOf(shared.model, line, shared.adjust);
  int bus = 0;
  for (int i = 0; i < line; i++) bus += shared.pins[i] >= 0;
  stretch(bus, min(COUNT_MAX, max(count, self.pixel) / 4 + 20 + max(0, self.pixel - count)));
}
static unsigned checkFirst() { // the first pixel after the bulb. Only the lines after this one have moved
  const int line = lineFor(RIGHT_TO_LEFT[self.place]);
  return lineFirst[line] + bulbOf(shared.model, line, shared.adjust);
}
static void drawSelfCheck() {
  const unsigned n = strip.getLengthTotal();
  for (unsigned i = 0; i < n; i++) strip.setPixelColor(i, BLACK);
  if (!self.on || !self.ready) return;
  const unsigned at = checkFirst() + self.pixel;
  if (self.color >= 0 && at < n) strip.setPixelColor(at, colorOf(PASS_RED + self.color));
  if (!self.drawnAt) self.drawnAt = max(1UL, (unsigned long)millis());
}

// ---- one section is measured: what does it say?
static float middleOf(std::vector<float>& v) { if (v.empty()) return 0; std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); return v[v.size() / 2]; }

static void judgeSection(int section, int length, std::vector<uint16_t>* unsure) { // length = up to the last one that lit. unsure = only say which ones need another look
  CheckResult& r = self.result;
  const float below = unsure ? min(95, deadBelow + 5) : (int)deadBelow;
  const int colors = hasWhite() ? 4 : 3;
  // all colors of a pixel together, 1 = usual
  std::vector<float> each(length), some;
  float good[COLORS];
  for (int q = 0; q < colors; q++) { some.assign(self.took[q].begin(), self.took[q].begin() + length); good[q] = max(0.1f, middleOf(some)); }
  for (int i = 0; i < length; i++) { for (int q = 0; q < colors; q++) each[i] += self.took[q][i] / good[q] / colors; }
  // where shorter strips end
  int from[STEPS + 1] = {0}, steps = 1;
  while (steps < STEPS) {
    const int a = from[steps - 1];
    some.assign(each.begin() + a, each.begin() + min(length, a + 15));
    const float level = middleOf(some);
    int t = length;
    while (t > a && each[t - 1] < SAME_STEP * level) t--;
    if (t >= length || t <= a) break;
    if (unsure && length - t <= UNSURE_END) { for (int i = t; i < length; i++) unsure->push_back(i); length = t; break; }
    from[steps++] = t;
  }
  if (!unsure) r.shorter[section] = steps > 1 ? from[1] : 0;
  from[steps] = length;
  // dead ones, each against its neighbours on the same step
  for (int s = 0; s < steps; s++) for (int i = from[s]; i < from[s + 1]; i++) {
    uint8_t dead = 0;
    for (int q = 0; q < colors; q++) {
      some.clear();
      for (int k = max(from[s], i - 6); k < min(from[s + 1], i + 7); k++) if (k != i) some.push_back(self.took[q][k]);
      if (some.size() < 2) continue;
      const float usual = middleOf(some);
      if (self.took[q][i] < min(usual * below / 100, usual - LEAST_LOSS)) dead |= 1 << q;
    }
    if (!dead) continue;
    if (unsure) { unsure->push_back(i); continue; }
    if (self.looks && (i >= (int)self.looked.size() || !self.looked[i])) continue; // it didn't look dead before, the others moved
    if (r.deadCount < MOST_DEAD) r.dead[r.deadCount] = {(uint8_t)section, dead, (uint16_t)(i + 1)};
    r.deadCount++;
  }
}

// ---- the sequence
static bool nextSection(bool first = false) { // false = that was the last one
  if (!first) { self.behind += ledsOf(RIGHT_TO_LEFT[self.place]); self.place++; }
  while (self.place < SECTIONS && lineFor(RIGHT_TO_LEFT[self.place]) < 0) self.place++;
  if (self.place >= SECTIONS) return false;
  self.pixel = self.dark = 0;
  self.color = -1;
  self.darkSum = self.darkWeight = 0;
  self.settled = false;
  for (auto& t : self.took) t.clear();
  self.again.clear();
  self.looked.clear();
  self.looks = 0;
  aimCheck();
  return true;
}
static void nextStep_() { self.drawnAt = 0; self.marked = false; strip.trigger(); }

static bool canSelfCheck() { return !self.on && !toolOn() && !calibrating() && meterLive && !shared.oneStrip && !shared.rebuild && !shared.powerCut; }

static bool startSelfCheck(bool byItself) {
  if (!canSelfCheck()) return false;
  self = SelfCheck();
  self.on = true;
  self.byItself = byItself;
  self.since = millis();
  CheckResult& r = self.result;
  r.size = shared.size;
  r.byItself = byItself;
  strlcpy(r.version, MENORAH_VERSION, sizeof(r.version));
  self.all = 0;
  for (int k = 0; k < SECTIONS; k++) {
    const int line = lineFor(k);
    r.found[k] = -1;
    if (line < 0) continue;
    r.preset[k] = shared.model.s[line].count;
    self.all += r.had[k] = ledsOf(k);
  }
  startTool(SELF_CHECK);
  nextSection(true);
  askForFrame();
  leaveNote(NOTE_CHECK, byItself ? "self-check: starts, the first start of this menorah" : "self-check: starts");
  return true;
}

static void stopSelfCheck(const char* why) { // nothing changes
  if (!self.on) return;
  self = SelfCheck();
  if (tool.kind == SELF_CHECK) endTool();
  askForFrame();
  leaveNote(NOTE_CHECK, why);
}

static void cancelSelfCheck() { if (!self.byItself) stopSelfCheck("self-check: cancelled"); } // the owner can't stop the one of the first start

static bool fitsPreset(const CheckResult& r, int k) { return r.found[k] > 0 && abs(r.found[k] - r.preset[k]) <= max(1, r.preset[k] / 10); }
// The lengths it found, as the calibration of each section. matching = only those within 10% of the preset. false = nothing is different
static bool lengthsFound(Adjust* to, bool matching) {
  bool other = false;
  for (int k = 0; k < SECTIONS; k++) to[k] = shared.adjust[k];
  if (checked.magic != CHECK_MAGIC || checked.size != shared.size) return false;
  for (int k = 0; k < SECTIONS; k++) {
    const int line = lineFor(k);
    if (line < 0 || checked.found[k] < 1 || (matching && !fitsPreset(checked, k))) continue;
    to[k].more = checked.found[k] - shared.model.s[line].count;
    to[k].counted = true;
    other |= !(to[k] == shared.adjust[k]);
  }
  return other;
}

static void finishSelfCheck() {
  CheckResult& r = self.result;
  r.magic = CHECK_MAGIC;
  r.madeAt = clockNow();
  r.check = checkOf(r);
  portENTER_CRITICAL(&requestLock); // the page may be reading it
  checked = r;
  portEXIT_CRITICAL(&requestLock);
  checksDone++;
  if (File file = WLED_FS.open(CHECK_FILE, "w")) { file.write((const uint8_t*)&r, sizeof(r)); file.close(); }
  const bool byItself = self.byItself;
  self = SelfCheck();
  endTool();
  askForFrame();
  if (!byItself) return;
  strlcpy(shared.checkedVersion, MENORAH_VERSION, sizeof(shared.checkedVersion));
  shared.checkTries = 0;
  saveSoon(1000);
  leave(USE_MATCHING);
  leave(VISUAL_ALL); // then the visual check, once the lengths are in (Aharon, Jan 1)
}

static bool litPixel(const float* mA) {
  float sum = 0, usual = 0;
  for (int q = 0; q < (hasWhite() ? 4 : 3); q++) { sum += mA[q]; usual += self.usual[q]; }
  return sum > max(LEAST_PIXEL, LIT * usual);
}

static void endSection() { // everything that it needs is measured
  const int k = RIGHT_TO_LEFT[self.place], colors = hasWhite() ? 4 : 3;
  int length = self.took[0].size();
  for (; length; length--) {
    float mA[COLORS] = {0};
    for (int q = 0; q < colors; q++) mA[q] = self.took[q][length - 1];
    if (litPixel(mA)) break;
  }
  if (length && self.looks < LOOKS - 1) {
    self.again.clear();
    judgeSection(k, length, &self.again);
    float usual = 0; // the end isn't clear when the next ones take a part of a pixel. With one strip of two, the last ones take half
    for (int q = 0; q < colors; q++) usual += self.usual[q];
    for (int i = min((int)self.took[0].size(), length + 2) - 1; i >= length; i--) {
      float sum = 0;
      for (int q = 0; q < colors; q++) sum += self.took[q][i];
      if (sum > DIM_END * usual) self.again.insert(self.again.begin(), (uint16_t)i);
    }
    if (self.again.size() > MOST_AGAIN) self.again.resize(MOST_AGAIN);
    if (!self.again.empty()) { self.looks++; self.againAt = 0; self.pixel = self.again[0]; self.color = -1; return; }
  }
  self.result.found[k] = length;
  if (length) judgeSection(k, length, nullptr);
  if (!nextSection()) finishSelfCheck();
}

static void keepPixel(float mA) { // one step is measured
  if (self.color < 0 && !self.settled) { self.settled = true; return; } // the line was just made longer: the first look at all dark can still see the one before
  if (self.color < 0) { // all dark doesn't change within a section, but one look at it is off by a mA now and then, and that would move all pixels until the next one
    const float weight = self.looks > 1 ? AGAIN : 1;
    if (self.darkWeight > 4 * AGAIN) { self.darkSum *= 4 * AGAIN / self.darkWeight; self.darkWeight = 4 * AGAIN; } // the older ones count less, in case it moves after all
    self.darkSum += mA * weight;
    self.darkWeight += weight;
    self.darkTakes = self.darkSum / self.darkWeight;
    self.color = 0;
    return;
  }
  const int colors = hasWhite() ? 4 : 3;
  float v = max(0.0f, mA - self.darkTakes);
  if (self.color == 3) { // some settings can't light the white LED alone, so the three others are on with it
    uint8_t ch[COLORS];
    channelsOf(colorOf(PASS_WHITE), true, ch);
    if (ch[0]) v = max(0.0f, v - self.now[0] - self.now[1] - self.now[2]);
  }
  self.now[self.color] = v;
  if (++self.color < colors) return;
  self.color = 0;
  if (!self.again.empty()) { // the second look
    for (int q = 0; q < colors; q++) self.took[q][self.pixel] = self.now[q];
    if (self.looked.size() <= (size_t)self.pixel) self.looked.resize(self.pixel + 1, 0);
    self.looked[self.pixel]++;
    if (++self.againAt >= self.again.size()) return endSection();
    self.pixel = self.again[self.againAt];
    if (self.againAt % 4 == 0) self.color = -1;
    return;
  }
  for (int q = 0; q < colors; q++) self.took[q].push_back(self.now[q]);
  const bool lit = litPixel(self.now);
  if (lit) { self.many++; for (int q = 0; q < colors; q++) self.usual[q] += (self.now[q] - self.usual[q]) / min(self.many, (uint32_t)100); }
  self.dark = lit ? 0 : self.dark + 1;
  self.pixel++;
  if (self.dark >= ENDS_AFTER || self.pixel >= COUNT_MAX) return endSection();
  if (self.pixel % DARK_EVERY == 0) self.color = -1;
  if (checkFirst() + self.pixel >= longEnds()) aimCheck(); // it is longer than anyone thought
}

static bool checkDecided = false, checkCounted = false; // decided = whether this start needs one, counted = it does, and starts in a moment

// A hard reset forgets every self-check, so the menorah starts like a new one: the self-check runs again, then the visual check (Aharon, Jan 1)
static void forgetSelfCheck() {
  stopSelfCheck("self-check: stopped by the hard reset");
  portENTER_CRITICAL(&requestLock); // the page may be reading it
  checked = CheckResult();
  portEXIT_CRITICAL(&requestLock);
  checksDone++;
  WLED_FS.remove(CHECK_FILE);
  shared.checkedVersion[0] = 0;
  shared.checkTries = 0;
  checkDecided = checkCounted = false;
}

static void stepSelfCheck() {
  if (!shared.started || !startDone) return;
  if (!checkDecided && !calibrating() && !toolOn() && !shared.rebuild && stripsOn() && !shared.powerSettles) {
    checkDecided = true;
    if (!shared.checkedVersion[0] && checked.magic == CHECK_MAGIC) { strlcpy(shared.checkedVersion, checked.version, sizeof(shared.checkedVersion)); saveSoon(); } // it was checked before, the settings were lost
    else if (!shared.checkedVersion[0]) { // the very first start of this menorah
      if (!meterLive) leaveNote(NOTE_CHECK, "self-check of the first start: skipped, there is no power meter");
      else if (shared.oneStrip) leaveNote(NOTE_CHECK, "self-check of the first start: skipped, this is one test strip");
      else if (startedBadly()) leaveNote(NOTE_CHECK, "self-check of the first start: not now, because of how it started");
      else if (shared.checkTries >= MOST_TRIES) { leaveNote(NOTE_CHECK, "self-check of the first start: GAVE UP, it was interrupted every time"); strlcpy(shared.checkedVersion, MENORAH_VERSION, sizeof(shared.checkedVersion)); shared.checkTries = 0; saveSoon(); }
      else if (canSelfCheck()) { shared.checkTries++; saveSoon(0); checkCounted = true; }
    }
  }
  if (checkCounted && !shared.saveAt && !configNeedsWrite) { checkCounted = false; startSelfCheck(true); } // only once it is saved: a power loss would forget it, and later the lines are longer than their settings
  SelfCheck& c = self;
  if (!c.on) return;
  const uint32_t now = millis();
  if (tool.kind != SELF_CHECK) return stopSelfCheck("self-check: INTERRUPTED, the menorah was set up differently");
  if (shared.powerCut || !meterLive) return stopSelfCheck(meterLive ? "self-check: INTERRUPTED, the power was cut" : "self-check: INTERRUPTED, the power meter stopped");
  if (!stripsOn()) { c.ready = false; c.since = now; return; }
  if (!c.ready) {
    if (strip.getBrightness() < bri && now - c.since < 3000) return; // still fading in
    c.ready = true;
    return nextStep_();
  }
  if (!c.drawnAt) return;
  // until the data is out (30 us a pixel) and the meter has only seen this one: it averages over 9 ms and is read every readEvery
  const uint32_t settle = 12 + readEvery + longLength() * 33 / 1000, t = now - c.drawnAt;
  if (t < settle) return;
  if (!c.marked) { c.mark = meterTotal(); c.marked = true; return; }
  uint32_t takes = pixelTime * (c.looks || c.color < 0 ? AGAIN : 1);
  if (c.looks > 1) takes *= AGAIN;
  if (t < settle + takes) return; // all dark counts for many pixels, so that has to be right
  const float mA = milliAmpsBetween(c.mark, meterTotal());
  if (mA < 0) { if (++c.fails > 5) return stopSelfCheck("self-check: INTERRUPTED, the power meter said nothing new"); }
  else { c.fails = 0; keepPixel(mA); }
  if (c.on) nextStep_();
}

// the visual check (tools.h) waits until nothing else runs. After the self-check of a first start the lengths change, and the current is measured again first
static void stepVisual() { if (visualWaits() && !self.on && !toolOn() && !calibrating() && !shared.rebuild && stripsOn()) startVisual(); }

static void runSelfCheck() { stepSelfCheck(); stepVisual(); showCheck(); }

static uint32_t checkNumber() { return checked.magic == CHECK_MAGIC ? checked.check : 0; } // another number for another result

static String checkText() { // GET /check. rows: section, LEDs found, where the shorter strip ends (0 = the same), preset, as it was set. dead: section, LED, colors
  std::unique_ptr<CheckResult> r(new CheckResult);
  portENTER_CRITICAL(&requestLock);
  *r = checked;
  portEXIT_CRITICAL(&requestLock);
  if (r->magic != CHECK_MAGIC || r->size != shared.size) return "{\"ok\":0}";
  char part[150];
  snprintf(part, sizeof(part), "{\"ok\":1,\"at\":%lu,\"ver\":\"%s\",\"auto\":%u,\"n\":%u,\"rows\":[", (unsigned long)r->madeAt, r->version, r->byItself, r->deadCount);
  String text = part;
  bool first = true;
  for (uint8_t k : RIGHT_TO_LEFT) {
    if (r->found[k] < 0) continue;
    snprintf(part, sizeof(part), "%s[%u,%d,%d,%d,%d]", first ? "" : ",", k, r->found[k], r->shorter[k], r->preset[k], r->had[k]);
    text += part;
    first = false;
  }
  text += "],\"dead\":[";
  for (int i = 0; i < min((int)r->deadCount, MOST_DEAD); i++) { snprintf(part, sizeof(part), "%s[%u,%u,%u]", i ? "," : "", r->dead[i].section, r->dead[i].pixel, r->dead[i].colors); text += part; }
  text += "]}";
  return text;
}
