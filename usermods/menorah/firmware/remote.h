#pragma once
// The remote: hearing it, what each button asks for, pairing, and the log of what it sent

/*
 * The remote sends each press by ESP-NOW. Every remote works, unless the owner paired one or more: then only those do.
 * Messages arrive on the Wi-Fi task. Each press only leaves a request, see requests.h.
 * http://4.3.2.1/remote lists the last presses, to learn the codes of a new remote.
 */
enum RemoteButton : uint8_t { B_ON = 1, B_OFF = 2, B_MOON = 3, B_DOWN = 8, B_UP = 9, B_S1 = 16, B_S2, B_S3, B_S4, B_S5, B_S6, B_S7 };

struct Press { uint8_t from[6]; uint8_t len; uint8_t raw[16]; uint8_t code; bool known; uint32_t at; };
constexpr uint8_t KEEP = 32;       // presses remembered for the log. A power of 2
static Press presses[KEEP];        // newest at (pressCount - 1) % KEEP
static uint32_t pressCount = 0;
static portMUX_TYPE pressLock = portMUX_INITIALIZER_UNLOCKED;

// Paired remotes, by the last 3 bytes of their address, the way the log shows them. None = every remote works.
// The page starts the pairing, then the next remote that presses ON is added. That ON does nothing else.
constexpr uint32_t PAIR_TIME = 30000;
static Paired paired;              // this and the next three are shared between tasks: only inside pressLock
static bool pairing = false;       // waiting for ON
static uint32_t pairingSince = 0;
static bool pairedNew = false;     // a remote was added, the loop has to save it

// What each button asks for. The second code is from other remotes of the same kind
static int stepOf(uint8_t code) { // -1 = nothing
  switch (code) {
    case B_ON: case 100:   return TURN_ON;
    case B_OFF: case 101:  return TURN_OFF;
    case B_UP: case 102:   return BRIGHTER;
    case B_DOWN: case 103: return DIMMER;
    case B_MOON: return NEXT_NIGHT;
    case B_S1: return INTENSITY;
    case B_S2: return FASTER;
    case B_S3: return EFFECT_BACK;
    case B_S4: return EFFECT_NEXT;
    case B_S5: return COLOR_A;
    case B_S6: return SLOWER;
    case B_S7: return COLOR_B;
    default: return -1;
  }
}

static const char* buttonName(uint8_t code) {
  switch (code) {
    case B_ON: return "ON";   case B_OFF: return "OFF"; case B_MOON: return "Moon"; case B_DOWN: return "Small sun"; case B_UP: return "Large sun";
    case B_S1: return "S1";   case B_S2: return "S2";   case B_S3: return "S3";     case B_S4: return "S4";
    case B_S5: return "S5";   case B_S6: return "S6";   case B_S7: return "S7";
    default: return "?";
  }
}

// true = this was a remote and WLED's own remote code should skip it
static bool remoteMessage(const uint8_t* from, const uint8_t* data, uint8_t len) {
  const bool remote = len == 13 && (data[0] == 0x91 || data[0] == 0x81 || data[0] == 0x80); // WiZmote format, 13 bytes
  bool repeat = false;
  int step = -1;
  portENTER_CRITICAL(&pressLock);
  // one press is sent many times with the same count (bytes 1-4). Look back a few, in case two remotes are used at once
  for (uint32_t i = 0; i < min(pressCount, (uint32_t)4) && !repeat; i++) {
    const Press& p = presses[(pressCount - 1 - i) % KEEP];
    repeat = p.len == len && !memcmp(p.from, from, 6) && !memcmp(p.raw, data, min((int)len, remote ? 7 : 16));
  }
  if (!repeat) {
    Press& p = presses[pressCount % KEEP];
    memcpy(p.from, from, 6);
    memset(p.raw, 0, sizeof(p.raw));
    memcpy(p.raw, data, min((int)len, 16));
    p.len = len; p.code = remote ? data[6] : 0; p.known = remote; p.at = millis();
    pressCount++;
    if (pairing && millis() - pairingSince > PAIR_TIME) pairing = false;
    if (remote && pairing && (p.code == B_ON || p.code == 100)) {
      if (paired.add(from + 3)) { pairing = false; pairedNew = true; }
    } else if (remote && (!paired.count || paired.has(from + 3))) step = stepOf(p.code);
  }
  portEXIT_CRITICAL(&pressLock);
  if (step >= 0 && !shared.lockRemotes) leave((Step)step, BY_REMOTE, from + 3);
  return remote;
}

static void setPairing(bool on) {
  portENTER_CRITICAL(&pressLock);
  pairing = on && paired.count < MAX_PAIRED;
  pairingSince = millis();
  portEXIT_CRITICAL(&pressLock);
}

static void setPaired(const Paired& list) {
  portENTER_CRITICAL(&pressLock);
  paired = list;
  portEXIT_CRITICAL(&pressLock);
}

static bool newlyPaired() { // true once
  portENTER_CRITICAL(&pressLock);
  const bool yes = pairedNew;
  pairedNew = false;
  portEXIT_CRITICAL(&pressLock);
  return yes;
}

static uint32_t pressesSoFar() {
  portENTER_CRITICAL(&pressLock);
  const uint32_t n = pressCount;
  portEXIT_CRITICAL(&pressLock);
  return n;
}
// The press after number "heard", for the log. stranger = not one of the paired remotes. false = no more
static bool nextPress(uint32_t& heard, Press& p, bool& stranger) {
  portENTER_CRITICAL(&pressLock);
  if (heard > pressCount || pressCount - heard > KEEP) heard = pressCount > KEEP ? pressCount - KEEP : 0;
  const bool more = heard < pressCount;
  if (more) { p = presses[heard++ % KEEP]; stranger = paired.count && !paired.has(p.from + 3); }
  portEXIT_CRITICAL(&pressLock);
  return more;
}

// "4A2F1C,91B07E"
static String pairedText() {
  portENTER_CRITICAL(&pressLock);
  const Paired list = paired;
  portEXIT_CRITICAL(&pressLock);
  String text;
  char part[8];
  for (int i = 0; i < list.count; i++) { snprintf(part, sizeof(part), "%s%02X%02X%02X", i ? "," : "", list.id[i][0], list.id[i][1], list.id[i][2]); text += part; }
  return text;
}
static Paired readPaired(const char* text) { // anything that isn't 6 hex digits is skipped
  Paired list;
  while (*text) {
    char* end;
    const unsigned long v = strtoul(text, &end, 16);
    const uint8_t id[3] = {(uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v};
    if (end - text == 6 && (*end == ',' || !*end)) list.add(id);
    while (*end && *end != ',') end++;
    text = *end ? end + 1 : end;
  }
  return list;
}

static void sendRemotePage(AsyncWebServerRequest* request) {
  Press copy[8];
  portENTER_CRITICAL(&pressLock);
  const uint32_t n = pressCount;
  for (uint32_t i = 0; i < min(n, (uint32_t)8); i++) copy[i] = presses[(n - 1 - i) % KEEP];
  portEXIT_CRITICAL(&pressLock);
  String page = F("<!DOCTYPE html><meta charset=utf-8><meta name=viewport content='width=device-width'><meta http-equiv=refresh content=1>"
    "<title>Remote test</title><style>body{background:#03050b;color:#f5f8ff;font:18px/1.5 system-ui,sans-serif;padding:16px}"
    "td{padding:6px 14px 6px 0}small{color:#adbbdb}</style><h1>Remote test</h1><p>Press each button. The newest is on top.</p><table>");
  char line[200];
  for (uint32_t i = 0; i < min(n, (uint32_t)8); i++) {
    const Press& p = copy[i];
    char raw[50] = "";
    for (int k = 0; k < min((int)p.len, 16); k++) snprintf(raw + k * 3, 4, "%02x ", p.raw[k]);
    if (p.known) snprintf(line, sizeof(line), "<tr><td>%lu<td><b>%s</b><td>code %u<td><small>%s</small>", (unsigned long)(n - i), buttonName(p.code), p.code, raw);
    else snprintf(line, sizeof(line), "<tr><td>%lu<td>Unknown message<td>%u bytes<td><small>%s</small>", (unsigned long)(n - i), p.len, raw);
    page += line;
  }
  page += n ? F("</table>") : F("</table><p>Nothing heard yet. If the remote was asleep, hold a button for a second.</p>");
  sendFresh(request, 200, "text/html", page.c_str());
}

// For the log on the homepage: the presses after number "after", oldest first.
// Each one: how many ms ago, button code (-1 = not a remote we know), the end of the remote's address, the raw message
static void sendLog(AsyncWebServerRequest* request) {
  const uint32_t after = request->hasArg("after") ? strtoul(request->arg("after").c_str(), nullptr, 10) : 0;
  portENTER_CRITICAL(&pressLock);
  const uint32_t n = pressCount;
  portEXIT_CRITICAL(&pressLock);
  uint32_t i = n > KEEP ? n - KEEP : 0;
  if (after <= n) i = max(i, after); // more than n: the menorah restarted since, so send everything
  char part[100];
  snprintf(part, sizeof(part), "{\"n\":%lu,\"p\":[", (unsigned long)n);
  String text = part;
  for (bool first = true; i < n; i++, first = false) {
    portENTER_CRITICAL(&pressLock);
    const Press p = presses[i % KEEP];
    portEXIT_CRITICAL(&pressLock);
    char raw[33] = "";
    for (int k = 0; k < min((int)p.len, 16); k++) snprintf(raw + k * 2, 3, "%02x", p.raw[k]);
    snprintf(part, sizeof(part), "%s[%lu,%d,\"%02x%02x%02x\",\"%s\"]", first ? "" : ",", (unsigned long)(millis() - p.at),
             p.known ? p.code : -1, p.from[3], p.from[4], p.from[5], raw);
    text += part;
  }
  text += "]}";
  sendFresh(request, 200, "application/json", text.c_str());
}
