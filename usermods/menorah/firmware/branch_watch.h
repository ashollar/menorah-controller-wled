#pragma once
// Decides what a difference in the current means: is a branch or a bulb gone? It takes the readings of current_monitor.h and what the calibration found missing, and leaves an anomaly as a request, only when it changes.

/*
 * It says a place and a kind. 0 = normal.  1 to 9 = that branch, counted from right to left seen from the front, the shamash is 5.  -1 = something is off, but it isn't one branch.
 * The kinds: gone, damaged (gone right after an overcurrent trip, see overcurrent.h, or right after a spike: its own fuse tripped), no data (it still takes what its dark LEDs take,
 * so it has power, but its first LED or data wire is broken), its bulb is dead. The spike and the no data are from Aharon, Jan 1; their numbers are guesses for the prototype. If more than one thing is wrong, the worst counts.
 * 1. The menorah takes something else than it should, for watchSteady ms. Shorter is a flicker of a connector.
 * 2. Which branch? Each takes a known part, that changes with the picture. The one whose part is missing, frame after frame, is the first suspect. Others that fit too come after it,
 *    like the same branch on the other side.
 * 3. The suspects are tested one by one, see branch_probe.h: dark for two frames. The current drops: that branch is still there. It doesn't: it is gone.
 * 4. One is gone: its number. None is: -1, and it tries again after watchAgain ms, if it is still off by then. More than one is gone: -1 too, the log says which.
 * A branch that is gone is tested again every 2 seconds, nobody sees that. Once it answers, all is normal.
 * What the calibration found missing needs no test, that was one.
 * More than it should, and it lasts: a branch is damaged, like water in it or a bad LED. All of them go dark in turn, for two frames. The one whose current doesn't go down by what it should
 * (it doesn't listen, or it takes more than its picture) is the damaged one. If all of them do what they should, it is -1. It is normal again when the current is.
 * Much more, LEAK_MOST mA over what it should, for LEAK_FOR ms, and the flashing found no branch: a leak that doesn't follow the picture, like water in a connector across the wires.
 * Dark LEDs don't stop that, so no test can find the branch. It becomes the severe E208, and the lights stay on (Aharon, Dec 31): the person unplugs one branch after the other until it stops.
 * It is over when the current is normal again.
 * A bulb: when a little less is taken than a moment ago, just what one bulb takes, the bulb that fits best is tested once. If that isn't it, nothing is said, and it isn't tested again for this.
 * All bulbs take about the same, so it often picks the wrong one. The calibration at the start measures each of them, that finds a dead one for sure.
 * All thresholds are here. They are GUESSES, only tried on the made-up menorah in nano-flash/menorah-tests/current.cpp.
 */
static Tune watchLeast = {10, 5000, 60};        // mA: a smaller difference is nothing
static Tune watchPercent = {0, 50, 3};          // or this much of the whole current, whichever is more
static Tune watchSteady = {50, 10000, 600};     // ms: how long something has to be off
static Tune watchAgain = {2000, 60000, 30000};  // ms: when nothing was found, how long until it looks again
constexpr float LEAK_MOST = 3000;               // mA more than it should, steady: E208 when no branch is it. Guesses, not on the Advanced page yet
constexpr uint32_t LEAK_FOR = 60000;            // ms that has to last
constexpr float ROUGH = 0.3f;                   // how far off a suspect may be, as a part of what it should take
constexpr uint32_t STILL_GONE = 2000;           // ms
constexpr int BEFORE = 4, MOST_READINGS = 24, MOST_TESTS = 3;
constexpr float SPIKE_MOST = 1500;              // mA more than it should for a moment: a short, right before a fuse trips
constexpr int32_t SPIKE_NEAR = 2000;            // ms: a spike this close to when the branch's current went missing means its own fuse tripped. A steady leak before is no spike

struct BranchWatch {
  int8_t said = 0;                        // the last anomaly it left, and its kind
  AnomalyKind saidKind = ALL_NORMAL;
  // how far off it is, squared, averaged: right now, and for each section "it is that one", since it is off
  float now = 0, off[SECTIONS] = {0}, missing = 0;
  float offLit[SECTIONS] = {0};           // the same as off, but with its dark LEDs still taking current: it has power and no data
  uint32_t spikeAt = 0;                   // the last spike, 0 = none
  float idleEach = 0;                     // mA of a dark LED
  uint32_t at = 0, since = 0;             // the last reading, and the first one after a pause
  uint32_t oddAt = 0, foundAt = 0;        // when it was last off, and since when. 0 = it isn't
  uint32_t lookedAt = 0, checkedAt = 0;   // the last time it looked for a suspect, and tested one that is gone
  uint32_t leakSince = 0;                 // since when it takes LEAK_MOST more than it should, 0 = it doesn't
  float excess = 0;                       // mA more than it should, over a few seconds. The tests don't start this over, so the minute goes on through them
  bool wide = false;                      // the likely ones were not it: test all that could be
  bool high = false;                      // these tests look for one that takes too much
  bool lookedWide = false;                // it tested all of them already for this, once is enough
  bool failed = false;                    // the tests found nothing. If it is still off a moment later, that is strange
  // for the bulbs: what is missing now, and what was missing before, as long as nothing changes. mA
  float lately = 0, before = 0, drop = 0, dropped = 0; // drop = the average since it dropped, times dropped ms
  uint32_t calmSince = 0, dropSince = 0, bulbAt = 0;
  uint32_t scene = 0;                     // another effect or night starts all of that over
  // the test that runs
  int8_t suspects[SECTIONS + 1], count = 0, testing = -1; // testing = the place in suspects, -1 = no test
  uint8_t tries = 0, sure = 0;
  uint32_t testAt = 0, testScene = 0;     // another effect in the middle of a test looks like a drop, so that one doesn't count
  float z[MOST_READINGS], x[MOST_READINGS]; // of the readings around the test: what is missing, and what the test took away
  int n = 0, after = 0;
  float share = 0;                        // for the log: the last answer's part of the test that the current followed, 1 = all of it
};
static BranchWatch watching;
static Branches& found = shared.branches;  // what it found so far, for everyone to read. Only written here

static int8_t placeOf(int section) { return section == 9 ? 5 : 9 - section; }
static bool canGo(int section) { return lineFor(section) >= 0 && !(section == 4 && lineFor(9) >= 0); } // on the 10 ft the top comes off, the stem doesn't
static bool isGone(int k) { return found.gone >> k & 1; }
// when each branch was found gone: the strips' power at that moment. Back after the power was off in between (Off, everything dark, a trip) = it was plugged in without power, so not E207
static uint32_t goneWhile[SECTIONS] = {};
static void markGone(uint16_t bits) { for (int k = 0; k < SECTIONS; k++) if (bits >> k & 1) goneWhile[k] = shared.stripsSince; }
static float limitFor(const CurrentReading& r) { return max((float)watchLeast, r.predicted * watchPercent / 100); }

static float takesAll(const CurrentReading& r, int k) { return r.part[k] + watching.idleEach * ledsOf(k); } // on, dark or not

static void sayIt() { // the worst first
  BranchWatch& w = watching;
  int8_t place = 0;
  AnomalyKind kind = ALL_NORMAL;
  auto one = [&](uint16_t sections, AnomalyKind what) { kind = what; place = 0; for (int k = 0; k < SECTIONS; k++) if (sections >> k & 1) place = place ? -1 : placeOf(k); };
  if (shared.powerSettles) { place = -1; kind = OVERCURRENT; } // overcurrent.h. A hard short has a flag too
  else if (found.damaged | found.leaks) one(found.damaged | found.leaks, BRANCH_DAMAGED);
  else if (found.gone & ~found.noData) one(found.gone & ~found.noData, BRANCH_GONE);
  else if (found.noData) one(found.noData, BRANCH_NO_DATA);
  else if (found.strange) { place = -1; kind = SOMETHING_OFF; }
  else if (found.deadBulbs) one(found.deadBulbs, BULB_DEAD);
  if (found.strange && place > 0) place = -1;
  if (place == w.said && kind == w.saidKind) return;
  w.said = place;
  w.saidKind = kind;
  leaveAnomaly(place, kind);
}
static void startOver(uint32_t at) { BranchWatch& w = watching; w.now = 0; w.oddAt = w.since = at; w.foundAt = 0; w.missing = 0; }

static uint32_t sceneNow() { return strip.getMainSegment().mode * 1000 + shared.night * 100 + shared.level * 10 + shared.bulbs; }
static void startTest(uint32_t at) {
  BranchWatch& w = watching;
  w.testScene = sceneNow();
  w.testAt = at;
  w.n = w.after = 0;
}
// For the log: the suspects as places, "3, 7" or "the bulb of 4"
static String suspectsText() {
  const BranchWatch& w = watching;
  String text;
  char part[24];
  for (int i = 0; i < w.count; i++) {
    const int k = w.suspects[i];
    snprintf(part, sizeof(part), k >= BULB_OF ? "%sthe bulb of %d" : "%s%d", i ? ", " : "", placeOf(k >= BULB_OF ? k - BULB_OF : k));
    text += part;
  }
  return text;
}
static void endTests(uint32_t at) { BranchWatch& w = watching; w.testing = -1; w.count = 0; w.high = false; w.calmSince = w.dropSince = 0; startOver(at); }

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
  float quiet[MOST_READINGS];
  for (int i = 0; i < w.n; i++) if (fabsf(w.x[i]) <= 1) quiet[calm++] = w.z[i];
  if (calm < BEFORE) return -2;
  std::sort(quiet, quiet + calm);
  usual = quiet[calm / 2]; // the middle one, so one jump of the picture doesn't count
  for (int i = 0; i < w.n; i++) { xx += w.x[i] * w.x[i]; xz += w.x[i] * (usual - w.z[i]); } // it is gone: the prediction followed the test, the current didn't
  const float share = xx > 0 ? xz / xx : 0.5f;
  if (w.high) { // how much more or less it went down than it should, as a part of what is too much
    const float change = sqrtf(xx / max(1, w.n - calm)), wrong = fabsf(share) * change, much = min(0.5f * -w.missing, 0.65f * change);
    w.share = much > 0 ? wrong / much : 0;
    return wrong > much ? 1 : wrong < 0.55f * much ? 0 : -2;
  }
  if (w.suspects[w.testing] >= BULB_OF) { // so little that the picture alone could look like it
    float noise = 0;
    for (int i = 0; i < w.n; i++) if (fabsf(w.x[i]) <= 1) noise += squared(w.z[i] - usual);
    if (sqrtf(noise / max(1, calm)) > 0.15f * sqrtf(xx)) return -2;
  }
  w.share = share;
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
  w.tries = w.sure = 0;
  if (++w.testing < w.count) return startTest(at);
  endTests(at);
}

static void useAnswer(int how, const CurrentReading& r) {
  BranchWatch& w = watching;
  if (detailed() && !(w.suspects[w.testing] < BULB_OF && isGone(w.suspects[w.testing]) && how == 1)) { // a branch that is gone, tested again every 2 seconds: only when that changes
    const int k = w.suspects[w.testing];
    static const char* const SAYS[] = {"can't tell", "", "is there", "is gone"};
    leaveStep("probe", "test of %s %d: %s%s (the current followed %.2f of its test, try %u, %d readings). Measured %ld mA, expected %ld", k >= BULB_OF ? "the bulb of" : "branch", placeOf(k >= BULB_OF ? k - BULB_OF : k),
             w.high ? "takes too much, " : "", w.high ? (how == 1 ? "yes" : how == 0 ? "no" : "can't tell") : SAYS[how + 2], w.share, w.tries + 1, w.n, lroundf(r.live), lroundf(r.predicted));
  }
  if (w.suspects[w.testing] >= BULB_OF) { // once, whatever comes out of it
    if (how == 1) { found.deadBulbs |= 1 << (w.suspects[w.testing] - BULB_OF); sayIt(); }
    return endTests(r.at);
  }
  const int k = w.suspects[w.testing];
  const bool check = isGone(k); // it was gone already: is it back?
  if (how == -2 && ++w.tries < MOST_TESTS) return startTest(r.at);
  if (w.high) {
    if (how == 1 && ++w.sure < 3) return startTest(r.at); // three times, a picture that jumps can look like it once
    if (how == 1) { found.leaks |= 1 << k; leaveStep("branch watch", "CONFIRMED branch %d: it went dark three times and the current didn't go down by what it should. It takes too much. Measured %ld mA, expected %ld", placeOf(k), lroundf(r.live), lroundf(r.predicted)); }
    else if (w.testing + 1 < w.count) return nextTest(r.at);
    else { found.strange = true; leaveStep("branch watch", "NOT FOUND: each branch went dark in turn, and none of them takes too much. Measured %ld mA, expected %ld", lroundf(r.live), lroundf(r.predicted)); }
    sayIt();
    const uint32_t since = w.foundAt;
    endTests(r.at);
    w.foundAt = since; // it is still too much, and that is known now
    return;
  }
  if (check) {
    if (how == 0) { found.gone &= ~(1 << k); found.damaged &= ~(1 << k); found.taken &= ~(1 << k); found.noData &= ~(1 << k); if (goneWhile[k] == shared.stripsSince) leaveHotPlug(k); found.strange = w.wide = w.lookedWide = false; w.lookedAt = 0; sayIt(); }
    return endTests(r.at);
  }
  if (how == 1) {
    found.gone |= 1 << k;
    markGone(1 << k);
    const float idle = watching.idleEach * ledsOf(k);
    if (shared.freshTrip.running() || (w.spikeAt && w.foundAt && (int32_t)(w.foundAt - w.spikeAt) < SPIKE_NEAR && (int32_t)(w.spikeAt - w.foundAt) < SPIKE_NEAR)) found.damaged |= 1 << k; // right after an overcurrent or a spike: its own fuse went
    else if (idle > (float)watchLeast && sqrtf(w.offLit[k]) + idle / 2 < sqrtf(w.off[k])) found.noData |= 1 << k; // its dark LEDs still take current: power, no data. Clearly so, or it is only gone
    else found.taken |= 1 << k;
    leaveStep("branch watch", "CONFIRMED branch %d is gone: it went dark for its test and the current didn't change (it followed %.2f of the test, 0.65 or more is gone). %s. %ld mA missing, it took %ld", placeOf(k), w.share,
             found.damaged >> k & 1 ? "Right after a trip or a spike: its own fuse" : found.noData >> k & 1 ? "Its dark LEDs still take current: power, no data" : "Taken off", lroundf(w.missing), lroundf(takesAll(r, k)));
    found.strange = w.wide = w.lookedWide = false;
    w.lookedAt = 0;
    sayIt();
    return endTests(r.at); // if there is another one, it stays off, and it looks again
  }
  if (w.testing + 1 >= w.count) {
    leaveStep("branch watch", "NOT FOUND: %s (%s) %s there. Measured %ld mA, expected %ld%s", w.lookedWide ? "every branch that could be it" : "the suspects", suspectsText().c_str(), w.count > 1 ? "are all" : "is", lroundf(r.live), lroundf(r.predicted), w.lookedWide ? "" : ". Next: all branches that could be it");
    if (w.lookedWide) w.failed = true;
    else { w.wide = true; w.lookedAt = 0; }
  }
  nextTest(r.at);
}

static int bulbThatFits(const CurrentReading& r, float drop) { // the best one, -1 = none
  int best = -1;
  float least = 1e9f;
  for (int k = 0; k < SECTIONS; k++) {
    const float takes = isGone(k) || found.deadBulbs >> k & 1 ? 0 : r.bulb[k], away = fabsf(drop - takes);
    if (takes >= 8 && away < takes * 0.35f && away < least) { least = away; best = k; }
  }
  return best;
}

static void watchBulbs(const CurrentReading& r, float off, float ms) { // one reading, while all is normal
  BranchWatch& w = watching;
  const uint32_t scene = sceneNow();
  if (scene != w.scene || !w.calmSince) { w.scene = scene; w.calmSince = w.at; w.dropSince = 0; w.lately = w.before = off; }
  const uint32_t calm = w.at - w.calmSince;
  w.lately += (off - w.lately) * ms / (300 + ms);
  if (calm < 10000 || bulbThatFits(r, w.lately - w.before) < 0) { // nothing like a bulb. "Before" follows slowly
    w.dropSince = 0;
    w.before += (off - w.before) * ms / (min(calm, (uint32_t)20000) + ms + 1);
    return;
  }
  if (!w.dropSince) { w.dropSince = w.at; w.drop = 0; w.dropped = 0; }
  const uint32_t lasts = w.at - w.dropSince;
  if (lasts < 500) return; // still on its way
  w.drop += (off - w.before) * ms;
  w.dropped += ms;
  if (lasts < 500 + max((uint32_t)watchSteady, (uint32_t)2000) || !w.dropped) return;
  const int best = bulbThatFits(r, w.drop / w.dropped);
  w.calmSince = 0; // once for this, whatever comes out of it
  if (best < 0 || (w.bulbAt && w.at - w.bulbAt < 30000)) return;
  w.bulbAt = w.at;
  w.suspects[0] = BULB_OF + best;
  w.count = 1;
  w.testing = 0;
  if (detailed()) leaveStep("branch watch", "%ld mA less, like one bulb: suspected the bulb of %d, testing it", lroundf(w.drop / w.dropped), placeOf(best));
  startTest(r.at);
}

static void runBranchWatch() {
  BranchWatch& w = watching;
  sayIt(); // the power can be cut or back since the last time
  uint16_t missing, dead, fused;
  if (nextMissing(missing, dead, fused)) { // a new table, so start from there
    const int8_t said = w.said;
    const AnomalyKind saidKind = w.saidKind;
    const uint16_t damaged = found.damaged | fused | (shared.freshTrip.running() ? missing & ~found.gone : 0); // fused: a spike when it was lit alone at the start
    w = BranchWatch();
    found = Branches();
    w.said = said;
    w.saidKind = saidKind;
    found.damaged = damaged & missing;
    found.deadBulbs = dead;
    for (int k = 0; k < SECTIONS; k++) if (missing >> k & 1) { if (canGo(k)) found.gone |= 1 << k; else found.strange = true; }
    markGone(found.gone);
    sayIt();
  }
  CurrentReading r;
  if (!nextReading(r) || r.alert) return;
  const bool pause = !w.at || r.at - w.at > 500;
  const float dt = pause ? 0 : r.at - w.at;
  w.at = max(1UL, (unsigned long)r.at);
  if (pause) { w.testing = -1; w.leakSince = 0; w.excess = 0; startOver(r.at); return; }
  if (w.testing >= 0) {
    const int how = r.at - w.testAt > 2000 || sceneNow() != w.testScene ? -2 : answer(r);
    if (how != -1) useAnswer(how, r);
    return;
  }

  // how far off is it, with what is gone already taken off?
  w.idleEach = idlePerLed();
  float off = r.predicted - r.live, part[SECTIONS];
  for (int k = 0; k < SECTIONS; k++) if (found.deadBulbs >> k & 1 && !isGone(k)) off -= r.bulb[k];
  for (int k = 0; k < SECTIONS; k++) { part[k] = takesAll(r, k); if (isGone(k)) off -= part[k]; }
  if (-off > SPIKE_MOST) {
    if (!w.foundAt && (!w.spikeAt || r.at - w.spikeAt > (uint32_t)SPIKE_NEAR)) keepBlackBox("a spike");
    if (!w.foundAt && (!w.spikeAt || r.at - w.spikeAt > (uint32_t)SPIKE_NEAR)) leaveFault("branch watch", "a SPIKE: %ld mA, %ld more than the picture should take. A short, right before a fuse trips?", lroundf(r.live), lroundf(-off));
    w.spikeAt = max(1UL, (unsigned long)r.at);
  }
  const float limit = limitFor(r), sure = 1 / (1 + squared(0.3f * r.swing / limit)); // 0-1. While the picture jumps, a reading says little
  auto add = [&](float& average, float v, float ms) { average += (v - average) * sure * dt / (ms + dt); };
  add(w.now, off * off, watchSteady / 8.0f);
  const bool odd = sqrtf(w.now) > limit;
  if (odd) {
    w.oddAt = w.at;
    if (!w.foundAt) { w.foundAt = w.at; w.missing = off; for (int k = 0; k < SECTIONS; k++) { w.off[k] = squared(off - part[k]); w.offLit[k] = squared(off - r.part[k]); } }
  } else if (w.at - w.oddAt > max((uint32_t)watchSteady, (uint32_t)1500)) { // a picture in which that branch is dark for a moment looks normal too
    w.foundAt = 0;
    w.wide = w.lookedWide = w.failed = false;
    w.lookedAt = 0;
    if (found.strange || found.leaks || found.leakAll) { found.strange = false; found.leaks = 0; found.leakAll = false; sayIt(); }
  }
  if (w.foundAt) {
    const float seen = min((float)(w.at - w.foundAt), 3000.0f);
    add(w.missing, off, seen);
    for (int k = 0; k < SECTIONS; k++) { add(w.off[k], squared(off - part[k]), seen); add(w.offLit[k], squared(off - r.part[k]), seen); }
  }

  const bool lasts = odd && w.at - w.foundAt >= (uint32_t)watchSteady;
  w.excess += (-off - w.excess) * dt / (3000 + dt);
  if (w.excess < LEAK_MOST) w.leakSince = 0;
  else if (!w.leakSince) w.leakSince = w.at;
  else if (w.at - w.leakSince >= LEAK_FOR && !found.leaks && !found.gone && !found.leakAll) { found.leakAll = true; sayIt(); }
  if (found.leaks) return; // until it is normal again. Next to that nothing else can be told
  if (lasts && !found.gone && w.missing < -limit) { // with one gone, it is that one coming back
    if (w.lookedAt && w.at - w.lookedAt < (uint32_t)watchAgain) return;
    w.lookedAt = w.at;
    w.count = 0;
    for (int k = 0; k < SECTIONS; k++) if (canGo(k) && !isGone(k)) w.suspects[w.count++] = k;
    w.high = w.count > 0;
    w.testing = -1;
    if (w.high) { leaveFault("branch watch", "ANOMALY: %ld mA too much for %lu ms (measured %ld, expected %ld). Each branch goes dark in turn, to find the one", lroundf(-w.missing), (unsigned long)(w.at - w.foundAt), lroundf(r.live), lroundf(r.predicted)); nextTest(r.at); }
    return;
  }
  if (lasts && w.failed) { w.failed = false; found.strange = true; sayIt(); }
  if (lasts && (!w.lookedAt || w.at - w.lookedAt >= (uint32_t)watchAgain)) {
    w.lookedAt = w.at;
    findSuspects(r);
    if (!w.count) { if (!found.strange) { leaveFault("branch watch", "ANOMALY: %ld mA %s for %lu ms (measured %ld, expected %ld), and no branch fits it", lroundf(fabsf(w.missing)), w.missing < 0 ? "too much" : "missing", (unsigned long)(w.at - w.foundAt), lroundf(r.live), lroundf(r.predicted)); found.strange = true; sayIt(); } }
    else { leaveFault("branch watch", "ANOMALY: %ld mA missing for %lu ms (measured %ld, expected %ld). Suspected, the likeliest first: %s%s. Testing them one at a time: each goes dark for two frames", lroundf(w.missing), (unsigned long)(w.at - w.foundAt), lroundf(r.live), lroundf(r.predicted), w.lookedWide ? "all that could be, " : "branch ", suspectsText().c_str()); w.testing = -1; nextTest(r.at); }
  } else if (found.gone && w.at - w.checkedAt >= STILL_GONE) { // is one of them back? In turn
    static int last = 0;
    w.checkedAt = w.at;
    do last = (last + 1) % SECTIONS; while (!isGone(last));
    w.suspects[0] = last;
    w.count = 1;
    w.testing = -1;
    nextTest(r.at);
  } else if (!w.foundAt && !found.strange) watchBulbs(r, off, dt * sure);
}
