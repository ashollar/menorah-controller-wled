#pragma once
// The remote: hearing it, and the log of what it sent

/*
 * The remote sends each press by ESP-NOW. Every remote works: no pairing.
 * Messages arrive on the Wi-Fi task, so they're only noted here. The usermod's loop acts on them.
 * http://4.3.2.1/remote lists the last presses, to learn the codes of a new remote.
 */
enum RemoteButton : uint8_t { B_ON = 1, B_OFF = 2, B_MOON = 3, B_DOWN = 8, B_UP = 9, B_S1 = 16, B_S2, B_S3, B_S4, B_S5, B_S6, B_S7 };

struct Press { uint8_t from[6]; uint8_t len; uint8_t raw[16]; uint8_t code; bool known; uint32_t at; };
constexpr uint8_t KEEP = 32;       // presses remembered for the log. A power of 2
static Press presses[KEEP];        // newest at (pressCount - 1) % KEEP
static uint32_t pressCount = 0;
static uint8_t waiting[8];         // button codes the loop has not handled yet
static uint8_t waitingIn = 0, waitingOut = 0;
static portMUX_TYPE pressLock = portMUX_INITIALIZER_UNLOCKED;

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
    if (remote && (uint8_t)(waitingIn - waitingOut) < 8) waiting[waitingIn++ & 7] = p.code;
  }
  portEXIT_CRITICAL(&pressLock);
  return remote;
}

static int nextPress() { // -1 = none
  int code = -1;
  portENTER_CRITICAL(&pressLock);
  if (waitingIn != waitingOut) code = waiting[waitingOut++ & 7];
  portEXIT_CRITICAL(&pressLock);
  return code;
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
