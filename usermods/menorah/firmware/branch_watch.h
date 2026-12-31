#pragma once
// Decides what a difference in the current means. It takes the readings of current_monitor.h, and leaves an anomaly as a request, only when it changes.

/*
 * 0 = normal.  1 to 9 = that branch is gone, counted from right to left seen from the front, the shamash is 5.  -1 = something is off, but it isn't one branch.
 * How: every branch takes a known part of the current, and that part changes with the picture. When one is gone, exactly its part is missing, frame after frame:
 * what it shows now, and its share of the idle current. So there are ten explanations: nothing is gone, or one of the nine. For each it keeps how far off it was,
 * and for each two how much they differ in what they say. The right one is less far off than another one by just that much. If it is so against all the others, it wins.
 * From when something is off all evidence counts together, up to watchUnsure long, because the longer it looks, the smaller the difference it can see.
 * Two branches of the same length that show the same can't be told apart by the total. Then it waits for a picture in which they differ. After watchUnsure ms it says -1 until it knows.
 * A branch that took nothing in the calibration was already gone at the start. That is found from the table alone.
 * All thresholds are here. They are GUESSES, only tried on the made-up menorah in nano-flash/menorah-tests/current.cpp.
 */
static Tune watchLeast = {10, 5000, 60};      // mA: a smaller difference is nothing
static Tune watchPercent = {0, 50, 3};        // or this much of the whole current, whichever is more
static Tune watchClear = {5, 5000, 25};       // mA: two explanations that differ less than this can't be told apart
static Tune watchSteady = {50, 10000, 600};   // ms: how long something has to be off
static Tune watchUnsure = {200, 60000, 3000}; // ms: how long to look for the branch before it says -1
static Tune watchThere = {1, 1000, 30};       // mA: a branch that takes less than this in red, green and blue together isn't there
static Tune watchOwn = {0, 2000, 100};        // mA: the part of idle that isn't the strips, but the controller and the converter
constexpr float SAME = 0.07f;                 // two branches that take the same but for 7% can't be told apart either: the calibration isn't perfect
constexpr float PROOF = 0.8f;                 // how much of the expected difference has to be there. 1 = all, 0 = undecided, -1 = the other one is right
constexpr float ROUGH = 0.3f;                 // how far off the right explanation may still be, as a part of what is missing

constexpr int NOTHING = SECTIONS, WAYS = SECTIONS + 1; // the explanations: 0-9 = that section is gone, 10 = nothing is
struct BranchWatch {
  float now = 0;                          // how far off "nothing" is right now, squared, averaged over a moment
  float off[WAYS] = {0};                  // how far off each explanation was, squared, averaged
  float apart[WAYS][WAYS] = {{0}};        // how much two of them differ, the same way
  uint32_t at = 0, since = 0;             // the last reading, and the first one after a pause
  uint32_t foundAt = 0, oddAt = 0;        // since when something is off, 0 = nothing is. And when it last was
  int8_t said = 0;                        // the last anomaly it left
  int8_t next = 0;                        // what it would say now, and since when
  uint32_t nextSince = 0;
  uint32_t table = 0;
};
static BranchWatch watching;

static int8_t placeOf(int section) { return section == 9 ? 5 : 9 - section; }
static bool canGo(int section) { return lineFor(section) >= 0 && !(section == 4 && lineFor(9) >= 0); } // on the 10 ft the top comes off, the stem doesn't
static bool wasThere(int section) { const float* c = currents.branch[section]; return c[0] + c[1] + c[2] + c[3] >= watchThere; }
static bool counts(int way) { return way == NOTHING || (canGo(way) && wasThere(way)); }

static int8_t atCalibration() { // 0, the one branch that was missing already, or -1 for more than one
  int8_t place = 0;
  for (int k = 0; k < SECTIONS; k++) if (canGo(k) && !wasThere(k)) place = place ? -1 : placeOf(k);
  return place;
}

static float limitFor(const CurrentReading& r) { return max((float)watchLeast, r.predicted * watchPercent / 100); }

static void keepScore(const CurrentReading& r) {
  BranchWatch& w = watching;
  const bool pause = !w.at || r.at - w.at > 500;
  if (pause) { w.since = w.nextSince = r.at; w.foundAt = 0; }
  const float dt = pause ? 0 : r.at - w.at;
  const float sure = 1 / (1 + squared(0.3f * r.swing / limitFor(r))); // 0-1. While the picture jumps, a reading says little
  auto partOf = [&](float ms) { return pause ? 1 : sure * dt / (ms + dt); };
  w.at = max(1UL, (unsigned long)r.at);
  float leds = 0;
  for (int k = 0; k < SECTIONS; k++) if (lineFor(k) >= 0 && wasThere(k)) leds += countOf(shared.model, lineFor(k), shared.adjust);
  const float missing = r.predicted - r.live, idle = max(0.0f, currents.idle - watchOwn) / max(1.0f, leds); // idle per LED
  float would[WAYS] = {0}; // what would be missing
  for (int k = 0; k < SECTIONS; k++) if (counts(k)) would[k] = r.part[k] + idle * countOf(shared.model, lineFor(k), shared.adjust);

  auto add = [](float& average, float v, float part) { average += (v * v - average) * part; };
  add(w.now, r.predicted - r.live, partOf(watchSteady / 2.0f));
  if (sqrtf(w.now) > limitFor(r)) {
    w.oddAt = w.at;
    if (!w.foundAt) w.foundAt = w.at;
  } else if (w.foundAt && w.at - w.oddAt > (uint32_t)watchUnsure / 2) w.foundAt = 0; // not right away: while that branch is dark, all looks normal
  const float slow = partOf(w.said > 0 ? watchUnsure / 2.0f : w.foundAt ? min((float)(w.at - w.foundAt), (float)watchUnsure) : watchSteady / 2.0f);
  for (int a = 0; a < WAYS; a++) {
    if (!counts(a)) continue;
    add(w.off[a], missing - would[a], slow);
    for (int b = 0; b < WAYS; b++) if (b != a && counts(b)) add(w.apart[a][b], would[a] - would[b], slow);
  }
}

static bool beats(int a, int b, float proof = PROOF) { // a explains it, and b doesn't
  const BranchWatch& w = watching;
  const float least = max((float)watchClear, SAME * sqrtf(max(w.apart[a][NOTHING], w.apart[b][NOTHING])));
  return w.apart[a][b] >= least * least && w.off[b] - w.off[a] >= proof * w.apart[a][b];
}
static bool fits(int k, float limit) { return watching.off[k] <= squared(max(limit, ROUGH * sqrtf(watching.apart[k][NOTHING]))); }

static int8_t judge(const CurrentReading& r) {
  const BranchWatch& w = watching;
  const float limit = limitFor(r);
  const int8_t usual = atCalibration();
  const bool normal = sqrtf(w.now) <= limit;
  int is = -1; // the section it said is gone
  for (int k = 0; k < SECTIONS; k++) if (counts(k) && placeOf(k) == w.said) is = k;
  if (is >= 0 && beats(NOTHING, is, 0.4f) && fits(NOTHING, limit)) return usual;
  if (!usual && (w.foundAt || is >= 0)) for (int k = 0; k < SECTIONS; k++) { // when one was missing at the start already, it doesn't look for a second one
    if (!counts(k) || !fits(k, limit)) continue;
    bool all = true;
    for (int b = 0; b < WAYS && all; b++) all = b == k || !counts(b) || beats(k, b);
    if (all) return placeOf(k);
  }
  if (is >= 0 && (normal || fits(is, limit))) return w.said; // that branch is dark right now, or it can't be told apart from another one
  return normal || sqrtf(w.off[NOTHING]) <= limit ? usual : -1; // the second: only a moment, like a very quick picture
}

static void runBranchWatch() {
  CurrentReading r;
  if (!nextReading(r)) return;
  BranchWatch& w = watching;
  if (w.table != currentsMade) { const int8_t said = w.said; w = BranchWatch(); w.said = said; w.table = currentsMade; } // another table: start over
  keepScore(r);
  if (r.at - w.since < (uint32_t)watchSteady) return; // after a pause it first looks for a moment
  const int8_t now = judge(r);
  if (now != w.next) { w.next = now; w.nextSince = r.at; }
  if (now == w.said) return;
  // a branch: the evidence was collected long enough. Normal: it stays that way. Something else: it had time to find the branch
  const uint32_t odd = w.foundAt ? r.at - w.foundAt : 0, same = r.at - w.nextSince;
  if (now > 0 && now != atCalibration()) { if (odd < (uint32_t)watchSteady || same < (uint32_t)watchSteady / 2) return; }
  else if (now == -1) { if (odd < (uint32_t)watchUnsure || same < (uint32_t)watchSteady) return; }
  else if (same < (uint32_t)watchSteady || (w.said == -1 && w.foundAt)) return;
  w.said = now;
  leaveAnomaly(now);
}
