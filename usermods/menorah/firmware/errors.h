#pragma once
// Everything that can be wrong, and how bad it is. The only place that says so: the box, the page and the log go by this list. The codes are in docs/error-codes.md.

/*
 * severe     the box flashes until it is over
 * minor      the box flashes for 3 minutes after the plug goes in, every time, until it is over or someone pressed "Got it" on the page (seen)
 * app only   only the page shows it
 * Seen is saved on the menorah, so it counts for every phone. It is for exactly this: another dead bulb next to the first one is new again. Minor ones are also forgotten once they are over
 * for 3 minutes, so the same bulb counts again next time. App only ones stay seen. A severe one can't be seen.
 * Plugged in while it was on (207) is about a moment: it is saved, and is over once someone has seen it.
 * detail = what exactly, a number that is another one when something else is wrong. Mostly one bit for each section.
 * GET /menorah has the list as es = "203.2.0.16,302.2.1.0": code, level, seen, detail, the most urgent first. POST /menorah seen=203,302.
 */
enum ErrorLevel : uint8_t { NO_ERRORS, APP_ONLY, MINOR_ERROR, SEVERE_ERROR };
struct ErrorKind { uint16_t code; ErrorLevel level; };
static const ErrorKind ERRORS[] = { // the most urgent first
  {101, SEVERE_ERROR}, // wrong voltage
  {102, SEVERE_ERROR}, // hard short
  {103, SEVERE_ERROR}, // too much current
  {106, SEVERE_ERROR}, // the MOSFET is stuck on
  {201, SEVERE_ERROR}, // a branch is damaged
  {208, SEVERE_ERROR}, // much too much current for a long time, and no branch is it
  {301, MINOR_ERROR},  // no power meter, or it stopped answering
  {302, MINOR_ERROR},  // no clock chip
  {303, MINOR_ERROR},  // its battery is empty
  {203, MINOR_ERROR},  // a dead bulb
  {209, MINOR_ERROR},  // a branch has power but doesn't answer: its first LED or data wire is broken
  {206, MINOR_ERROR},  // dead pixels or colors, from the self-check
  {207, APP_ONLY},     // a branch was plugged in while the menorah was on
  {305, APP_ONLY},     // a data line that could not start
  {205, APP_ONLY},     // measured, but no branch takes any current
  {105, APP_ONLY},     // the lights are on, but nothing gets power
  {202, APP_ONLY},     // a branch is gone
  {104, APP_ONLY},     // the meter sees no voltage
  {204, APP_ONLY},     // something is off
  {304, APP_ONLY},     // no UV sensor: at sunset is not there then, that is all
};
constexpr int ERROR_KINDS = sizeof(ERRORS) / sizeof(ERRORS[0]);
constexpr uint32_t MINOR_FLASHES = 180000, SEEN_KEEPS = 180000; // ms

static int32_t detailOf(uint16_t code) { // -1 = that is all right
  const Branches& w = shared.branches;
  auto flag = [](uint16_t f) { return shared.flags & f ? 0 : -1; };
  auto bits = [](uint32_t b) { return b ? (int32_t)b : -1; };
  switch (code) {
    case 101: return flag(WRONG_VOLTAGE);
    case 102: return flag(HARD_SHORT);
    case 103: return shared.anomalyKind == OVERCURRENT && !(shared.flags & HARD_SHORT) ? 0 : -1;
    case 104: return flag(NO_VOLTAGE);
    case 105: return flag(NO_CURRENT);
    case 106: return flag(STUCK_ON);
    case 201: return bits(w.damaged | w.leaks);
    case 202: return bits(w.gone & ~w.damaged & ~w.noData);
    case 209: return bits(w.noData & ~w.damaged);
    case 203: return bits(w.deadBulbs & ~w.gone);
    case 204: return w.strange ? 0 : -1;
    case 205: return flag(NOBODY_THERE);
    case 206: return deadPixelsNow();
    case 207: return bits(shared.hotPlug);
    case 208: return w.leakAll ? 0 : -1;
    case 301: return !meterLive ? 0 : -1;
    case 302: return clockChip == NO_CHIP ? 0 : -1;
    case 303: return clockChip == CHIP_LOST_TIME ? 0 : -1;
    case 304: return uvLive ? -1 : 0;
    case 305: return bits(shared.badLines);
  }
  return -1;
}

struct ErrorNow { uint16_t code; ErrorLevel level; bool seen; uint16_t detail; };
static ErrorNow errorsNow[ERROR_KINDS]; // the most urgent first. The page reads it on another task, so only inside requestLock
static int errorCount = 0;
static ErrorLevel worstError = NO_ERRORS;
static bool justStarted = true;         // the 3 minutes after the plug went in

static int seenAt(uint16_t code) { for (int i = 0; i < shared.seenCount; i++) if (shared.seen[i].code == code) return i; return -1; }
static ErrorLevel levelOf(uint16_t code) { for (const ErrorKind& e : ERRORS) if (e.code == code) return e.level; return NO_ERRORS; }
static void forgetAllSeen() { shared.seenCount = 0; }
static void forgetSeen(int i) { shared.seen[i] = shared.seen[--shared.seenCount]; }

static void findErrors() {
  ErrorNow found[ERROR_KINDS];
  int n = 0;
  ErrorLevel worst = NO_ERRORS;
  bool flash = false;
  if (millis() >= MINOR_FLASHES) justStarted = false; // and it stays that way, millis() starts over after 49 days
  for (const ErrorKind& e : ERRORS) {
    const int32_t detail = detailOf(e.code);
    if (detail < 0) continue;
    const int i = seenAt(e.code);
    const bool seen = i >= 0 && shared.seen[i].detail == detail;
    if (seen) shared.seen[i].at = millis();
    found[n++] = {e.code, e.level, seen, (uint16_t)detail};
    worst = max(worst, e.level);
    flash |= e.level == SEVERE_ERROR || (e.level == MINOR_ERROR && !seen && justStarted);
  }
  for (int i = shared.seenCount - 1; i >= 0; i--) { // over for a while
    if (levelOf(shared.seen[i].code) == APP_ONLY || millis() - shared.seen[i].at < SEEN_KEEPS) continue;
    forgetSeen(i);
    saveSoon();
  }
  portENTER_CRITICAL(&requestLock);
  memcpy(errorsNow, found, sizeof(found[0]) * n);
  errorCount = n;
  portEXIT_CRITICAL(&requestLock);
  worstError = worst;
  shared.boxFlashes = flash;
}

static void runErrors() { // from the loop
  static uint32_t at = 0;
  if (millis() - at < 100) return;
  at = millis();
  findErrors();
}

static void useSeen(uint16_t code) { // someone pressed "Got it"
  for (int i = 0; i < errorCount; i++) {
    const ErrorNow& e = errorsNow[i];
    if (e.code != code || e.level == SEVERE_ERROR) continue;
    int k = seenAt(code);
    if (k < 0) { if (shared.seenCount >= MOST_SEEN) forgetSeen(0); k = shared.seenCount++; }
    shared.seen[k].code = code;
    shared.seen[k].detail = e.detail;
    shared.seen[k].at = millis();
  }
}

static String errorsText() {
  ErrorNow now[ERROR_KINDS];
  portENTER_CRITICAL(&requestLock);
  const int n = errorCount;
  memcpy(now, errorsNow, sizeof(now));
  portEXIT_CRITICAL(&requestLock);
  String text;
  char part[32];
  for (int i = 0; i < n; i++) { snprintf(part, sizeof(part), "%s%u.%u.%d.%u", i ? "," : "", now[i].code, now[i].level, now[i].seen, now[i].detail); text += part; }
  return text;
}

// Saved as "203.16,302.0": code and detail
static String seenText() {
  String text;
  char part[16];
  for (int i = 0; i < shared.seenCount; i++) { snprintf(part, sizeof(part), "%s%u.%u", i ? "," : "", shared.seen[i].code, shared.seen[i].detail); text += part; }
  return text;
}
static void readSeen(const char* text) {
  shared.seenCount = 0;
  unsigned code, detail;
  for (int used = 0; shared.seenCount < MOST_SEEN && sscanf(text, "%u.%u%n", &code, &detail, &used) == 2; used = 0) {
    if (levelOf(code) != NO_ERRORS && detail <= 0xFFFF) { Seen& s = shared.seen[shared.seenCount++]; s.code = code; s.detail = detail; s.at = millis(); }
    text += used;
    if (*text != ',') break;
    text++;
  }
}
