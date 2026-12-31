#pragma once
// Decides what a difference in the current means. It takes the readings of current_monitor.h and what the calibration found missing, and leaves an anomaly as a request, only when it changes.

/*
 * 0 = normal.  1 to 9 = that branch is gone, counted from right to left seen from the front, the shamash is 5.  -1 = something is off, but it isn't one branch.
 * 1. The menorah takes something else than it should, for watchSteady ms. Shorter is a flicker of a connector.
 * 2. Which branch? Each takes a known part, that changes with the picture. The one whose part is missing, frame after frame, is the first suspect. Others that fit too come after it,
 *    like the same branch on the other side.
 * 3. The suspects are tested one by one, see branch_probe.h: dark for two frames. The current drops: that branch is still there. It doesn't: it is gone.
 * 4. One is gone: its number. None is: -1, and it tries again after watchAgain ms, if it is still off by then. More than one is gone: -1 too, the log says which.
 * A branch that is gone is tested again every 2 seconds, nobody sees that. Once it answers, all is normal.
 * What the calibration found missing needs no test, that was one.
 * All thresholds are here. They are GUESSES, only tried on the made-up menorah in nano-flash/menorah-tests/current.cpp.
 */
static Tune watchLeast = {10, 5000, 60};        // mA: a smaller difference is nothing
static Tune watchPercent = {0, 50, 3};          // or this much of the whole current, whichever is more
static Tune watchSteady = {50, 10000, 600};     // ms: how long something has to be off
static Tune watchAgain = {2000, 60000, 30000};  // ms: when nothing was found, how long until it looks again
constexpr float ROUGH = 0.3f;                   // how far off a suspect may be, as a part of what it should take
constexpr uint32_t STILL_GONE = 2000;           // ms
constexpr int BEFORE = 4, MOST_READINGS = 24, MOST_TESTS = 3;

struct BranchWatch {
  uint16_t gone = 0;                      // one bit for each section
  bool strange = false;                   // something is off that no test explained
  int8_t said = 0;                        // the last anomaly it left
  // how far off it is, squared, averaged: right now, and for each section "it is that one", since it is off
  float now = 0, off[SECTIONS] = {0}, missing = 0;
  float idleEach = 0;                     // mA of a dark LED
  uint32_t at = 0, since = 0;             // the last reading, and the first one after a pause
  uint32_t oddAt = 0, foundAt = 0;        // when it was last off, and since when. 0 = it isn't
  uint32_t lookedAt = 0, checkedAt = 0;   // the last time it looked for a suspect, and tested one that is gone
  bool wide = false;                      // the likely ones were not it: test all that could be
  bool lookedWide = false;                // it tested all of them already for this, once is enough
  bool failed = false;                    // the tests found nothing. If it is still off a moment later, that is strange
  // the test that runs
  int8_t suspects[SECTIONS + 1], count = 0, testing = -1; // testing = the place in suspects, -1 = no test
  uint8_t tries = 0;
  uint32_t testAt = 0;
  float z[MOST_READINGS], x[MOST_READINGS]; // of the readings around the test: what is missing, and what the test took away
  int n = 0, after = 0;
};
static BranchWatch watching;

static int8_t placeOf(int section) { return section == 9 ? 5 : 9 - section; }
static bool canGo(int section) { return lineFor(section) >= 0 && !(section == 4 && lineFor(9) >= 0); } // on the 10 ft the top comes off, the stem doesn't
static bool isGone(int k) { return watching.gone >> k & 1; }
static float limitFor(const CurrentReading& r) { return max((float)watchLeast, r.predicted * watchPercent / 100); }

static float idlePerLed() {
  float leds = 0;
  for (int k = 0; k < SECTIONS; k++) leds += ledsOf(k);
  return leds ? max(0.0f, currents.idle - boxTakes) / leds : 0;
}
static float takesAll(const CurrentReading& r, int k) { return r.part[k] + watching.idleEach * ledsOf(k); } // on, dark or not

static void sayIt() {
  BranchWatch& w = watching;
  int8_t v = 0;
  for (int k = 0; k < SECTIONS; k++) if (isGone(k)) v = v ? -1 : placeOf(k);
  if (w.strange) v = -1;
  if (v == w.said) return;
  w.said = v;
  leaveAnomaly(v);
}
static void startOver(uint32_t at) { BranchWatch& w = watching; w.now = 0; w.oddAt = w.since = at; w.foundAt = 0; w.missing = 0; }

static void startTest(uint32_t at) {
  BranchWatch& w = watching;
  w.testAt = at;
  w.n = w.after = 0;
}
static void endTests(uint32_t at) { watching.testing = -1; watching.count = 0; startOver(at); }

// One reading during a test. The first BEFORE ones are from before it, then the branch blinks, then as many after it. 1 = it is gone, 0 = it is there, -1 = not known yet, -2 = can't tell
static int answer(const CurrentReading& r) {
  BranchWatch& w = watching;
  if (w.n < MOST_READINGS) { w.z[w.n] = r.predicted - r.live; w.x[w.n] = -r.probe; w.n++; }
  if (w.n == BEFORE) leaveProbe(w.suspects[w.testing]);
  bool blinked = false;
  for (int i = 0; i < w.n; i++) blinked |= fabsf(w.x[i]) > 1;
  if (blinked && fabsf(r.probe) <= 1) w.after++;
  if (w.after < BEFORE) return w.n >= MOST_READINGS ? -2 : -1;
  float usual = 0, xx = 0, xz = 0;
  int calm = 0;
  for (int i = 0; i < w.n; i++) if (fabsf(w.x[i]) <= 1) { usual += w.z[i]; calm++; }
  usual /= max(1, calm);
  for (int i = 0; i < w.n; i++) { xx += w.x[i] * w.x[i]; xz += w.x[i] * (usual - w.z[i]); } // it is gone: the prediction followed the test, the current didn't
  const float share = xx > 0 ? xz / xx : 0.5f;
  return share > 0.65f ? 1 : share < 0.35f ? 0 : -2;
}

// Puts everything that could be missing in a row, the best first
static void findSuspects(const CurrentReading& r) {
  BranchWatch& w = watching;
  const float limit = limitFor(r);
  float score[SECTIONS];
  w.count = 0;
  auto add = [&](int k, float s) {
    int i = w.count++;
    for (; i > 0 && score[i - 1] > s; i--) { score[i] = score[i - 1]; w.suspects[i] = w.suspects[i - 1]; }
    score[i] = s;
    w.suspects[i] = k;
  };
  if (!w.wide) for (int k = 0; k < SECTIONS; k++) {
    if (!canGo(k) || isGone(k)) continue;
    const float off = sqrtf(w.off[k]);
    if (off <= max(limit, ROUGH * takesAll(r, k)) && off < sqrtf(w.now) * 1.2f) add(k, off);
  }
  if (w.count || w.lookedWide || w.missing < limit) return;
  w.wide = false;
  w.lookedWide = true; // more than one at once? Then none of them fits by itself
  for (int k = 0; k < SECTIONS; k++) if (canGo(k) && !isGone(k) && takesAll(r, k) <= w.missing + limit) add(k, -takesAll(r, k));
}

static void nextTest(uint32_t at) { // or it was the last one
  BranchWatch& w = watching;
  w.tries = 0;
  if (++w.testing < w.count) return startTest(at);
  endTests(at);
}

static void useAnswer(int how, const CurrentReading& r) {
  BranchWatch& w = watching;
  const int k = w.suspects[w.testing];
  const bool check = isGone(k); // it was gone already: is it back?
  if (how == -2 && ++w.tries < MOST_TESTS) return startTest(r.at);
  if (check) {
    if (how == 0) { w.gone &= ~(1 << k); w.strange = w.wide = w.lookedWide = false; w.lookedAt = 0; sayIt(); }
    return endTests(r.at);
  }
  if (how == 1) {
    w.gone |= 1 << k;
    w.strange = w.wide = w.lookedWide = false;
    w.lookedAt = 0;
    sayIt();
    return endTests(r.at); // if there is another one, it stays off, and it looks again
  }
  if (w.testing + 1 >= w.count) {
    if (w.lookedWide) w.failed = true;
    else { w.wide = true; w.lookedAt = 0; }
  }
  nextTest(r.at);
}

static void runBranchWatch() {
  BranchWatch& w = watching;
  uint16_t missing;
  if (nextMissing(missing)) { // a new table, so start from there
    const int8_t said = w.said;
    w = BranchWatch();
    w.said = said;
    for (int k = 0; k < SECTIONS; k++) if (missing >> k & 1) { if (canGo(k)) w.gone |= 1 << k; else w.strange = true; }
    sayIt();
  }
  CurrentReading r;
  if (!nextReading(r)) return;
  const bool pause = !w.at || r.at - w.at > 500;
  const float dt = pause ? 0 : r.at - w.at;
  w.at = max(1UL, (unsigned long)r.at);
  if (pause) { w.testing = -1; startOver(r.at); return; }
  if (w.testing >= 0) {
    const int how = r.at - w.testAt > 2000 ? -2 : answer(r);
    if (how != -1) useAnswer(how, r);
    return;
  }

  // how far off is it, with what is gone already taken off?
  w.idleEach = idlePerLed();
  float off = r.predicted - r.live, part[SECTIONS];
  for (int k = 0; k < SECTIONS; k++) { part[k] = takesAll(r, k); if (isGone(k)) off -= part[k]; }
  const float limit = limitFor(r), sure = 1 / (1 + squared(0.3f * r.swing / limit)); // 0-1. While the picture jumps, a reading says little
  auto add = [&](float& average, float v, float ms) { average += (v - average) * sure * dt / (ms + dt); };
  add(w.now, off * off, watchSteady / 8.0f);
  const bool odd = sqrtf(w.now) > limit;
  if (odd) {
    w.oddAt = w.at;
    if (!w.foundAt) { w.foundAt = w.at; w.missing = off; for (int k = 0; k < SECTIONS; k++) w.off[k] = squared(off - part[k]); }
  } else if (w.at - w.oddAt > max((uint32_t)watchSteady, (uint32_t)1500)) { // a picture in which that branch is dark for a moment looks normal too
    w.foundAt = 0;
    w.wide = w.lookedWide = w.failed = false;
    w.lookedAt = 0;
    if (w.strange) { w.strange = false; sayIt(); }
  }
  if (w.foundAt) {
    const float seen = min((float)(w.at - w.foundAt), 3000.0f);
    add(w.missing, off, seen);
    for (int k = 0; k < SECTIONS; k++) add(w.off[k], squared(off - part[k]), seen);
  }

  const bool lasts = odd && w.at - w.foundAt >= (uint32_t)watchSteady;
  if (lasts && w.failed) { w.failed = false; w.strange = true; sayIt(); }
  if (lasts && (!w.lookedAt || w.at - w.lookedAt >= (uint32_t)watchAgain)) {
    w.lookedAt = w.at;
    findSuspects(r);
    if (!w.count) { if (!w.strange) { w.strange = true; sayIt(); } }
    else { w.testing = -1; nextTest(r.at); }
  } else if (w.gone && w.at - w.checkedAt >= STILL_GONE) { // is one of them back? In turn
    static int last = 0;
    w.checkedAt = w.at;
    do last = (last + 1) % SECTIONS; while (!isGone(last));
    w.suspects[0] = last;
    w.count = 1;
    w.testing = -1;
    nextTest(r.at);
  }
}
