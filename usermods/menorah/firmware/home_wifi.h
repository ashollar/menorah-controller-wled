#pragma once
// The customer's Wi-Fi. The menorah's own Wi-Fi always stays on next to it

/*
 * WLED does the staying connected, it is WLED's own Wi-Fi setting (multiWiFi, also at 4.3.2.1/settings/wifi). We only do the first try:
 * WLED turns the menorah's own Wi-Fi off and on around every try, so with a wrong password the phone would keep falling off.
 * So first we connect ourselves, with the menorah's own Wi-Fi left alone. Only when that worked it is handed to WLED and saved.
 */
struct Joining {
  char name[33] = "", pass[65] = "";
  uint32_t since = 0;
  bool begun = false;
};
static Joining joining;
static std::atomic<uint8_t> whyNot{0}; // the last reason the connection failed, Espressif's numbers

static void setupHomeWifi() {
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    if (info.wifi_sta_disconnected.reason != WIFI_REASON_ASSOC_LEAVE) whyNot = info.wifi_sta_disconnected.reason; // that one is us, hanging up
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
}

static void leaveHomeWifi() {
  memset(joining.pass, 0, sizeof(joining.pass));
  shared.homeWifi = HOME_NONE;
  if (!WLED_WIFI_CONFIGURED) return;
  multiWiFi.resize(1);
  multiWiFi[0] = WiFiConfig("", "");
  selectedWiFi = 0;
  WiFi.disconnect();
}

static void joinHomeWifi(const char* name, const char* pass) {
  leaveHomeWifi();
  strlcpy(joining.name, name, sizeof(joining.name));
  strlcpy(joining.pass, pass, sizeof(joining.pass));
  joining.begun = false;
  joining.since = millis();
  shared.homeWifi = HOME_JOINING;
}

static void stopJoining(HomeWifi how) {
  shared.homeWifi = how;
  memset(joining.pass, 0, sizeof(joining.pass));
  if (how != HOME_ON) WiFi.disconnect();
}

static void runHomeWifi() {
  if (shared.homeWifi != HOME_JOINING) {
    if (WLED_WIFI_CONFIGURED) shared.homeWifi = Network.isConnected() ? HOME_ON : HOME_AWAY;
    else if (shared.homeWifi == HOME_ON || shared.homeWifi == HOME_AWAY) shared.homeWifi = HOME_NONE; // taken out in WLED's own settings
    return;
  }
  const uint32_t t = millis() - joining.since;
  if (!joining.begun) {
    if (WiFi.scanComplete() == WIFI_SCAN_RUNNING && t < 8000) return; // still looking for networks
    whyNot = 0;
    joining.begun = true;
    joining.since = millis();
    WiFi.begin(joining.name, joining.pass);
    WiFi.setSleep(!noWifiSleep);
    return;
  }
  if (Network.isConnected()) {
    multiWiFi.resize(1);
    multiWiFi[0] = WiFiConfig(joining.name, joining.pass);
    selectedWiFi = 0;
    lastReconnectAttempt = millis();
    configNeedsWrite = true;
    return stopJoining(HOME_ON);
  }
  const uint8_t why = whyNot;
  const bool password = why == WIFI_REASON_AUTH_FAIL || why == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || why == WIFI_REASON_HANDSHAKE_TIMEOUT || why == WIFI_REASON_MIC_FAILURE;
  if (t > 10000 && password) stopJoining(HOME_WRONG_PASSWORD); // the first try can fail by itself, so not right away
  else if (t > 12000 && why == WIFI_REASON_NO_AP_FOUND) stopJoining(HOME_NOT_FOUND);
  else if (t > 25000) stopJoining(HOME_FAILED);
}

// ,"wi":2,"wn":"Shop","wa":"192.168.1.50"  how it stands, which Wi-Fi, and the menorah's address there. Never the password
static String homeWifiText() {
  const bool ours = WLED_WIFI_CONFIGURED && shared.homeWifi != HOME_JOINING;
  char part[48];
  snprintf(part, sizeof(part), ",\"wi\":%u,\"wn\":\"", (unsigned)shared.homeWifi);
  String text = part;
  for (const char* c = ours ? multiWiFi[0].clientSSID : joining.name; *c; c++) { // a Wi-Fi name can hold anything
    if (*c == '"' || *c == '\\' || (uint8_t)*c < 32) snprintf(part, sizeof(part), "\\u%04x", (uint8_t)*c);
    else { part[0] = *c; part[1] = 0; }
    text += part;
  }
  text += "\",\"wa\":\"";
  if (shared.homeWifi == HOME_ON) text += Network.localIP().toString();
  text += "\"";
  return text;
}
