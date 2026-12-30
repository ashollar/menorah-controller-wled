#pragma once
// The pop-up when a phone joins the menorah's Wi-Fi, and letting WLED's phone apps find the menorah

/*
 * When a phone or computer joins the menorah's Wi-Fi, it asks a known web address whether there is internet.
 * WLED points every address at the menorah, so the question lands here.
 * First answer: go to /hello, a tiny page that opens fast. That makes the pop-up appear.
 * After its button is pressed: "all is well", so the phone stays on this Wi-Fi.
 */

// one bit per address 4.3.2.x: this phone pressed the button since it joined
static std::atomic<uint32_t> welcomed[8];
static void setWelcomed(uint8_t n, bool yes) {
  if (yes) welcomed[n >> 5] |= 1UL << (n & 31); else welcomed[n >> 5] &= ~(1UL << (n & 31));
}
static bool isWelcomed(uint8_t n) { return welcomed[n >> 5] >> (n & 31) & 1; }

static const char PAGE_HELLO[] PROGMEM =
  "<!DOCTYPE html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'>"
  "<title>Beams of Light</title><style>body{margin:0;min-height:100vh;display:grid;place-content:center;gap:20px;"
  "padding:24px;box-sizing:border-box;text-align:center;background:#03050b;color:#f5f8ff;font:18px/1.4 system-ui,sans-serif}"
  "h1{margin:0;font-size:28px}p{margin:0;color:#adbbdb}a{background:#ffd447;color:#03050b;font-weight:700;"
  "padding:18px 24px;border-radius:14px;text-decoration:none}b{color:#f5f8ff}</style>"
  "<h1>You're connected to the menorah</h1><a href='http://4.3.2.1/open'>Open menorah controls</a>"
  "<p>To come back later, stay on this Wi-Fi and open <b>4.3.2.1</b> in your browser.</p></html>";

static void sendFresh(AsyncWebServerRequest* request, int code, const char* type, const char* body) {
  AsyncWebServerResponse* r = request->beginResponse(code, type, body);
  r->addHeader(F("Cache-Control"), F("no-store"));
  request->send(r);
}

static void goTo(AsyncWebServerRequest* request, const char* url) {
  AsyncWebServerResponse* r = request->beginResponse(302);
  r->addHeader(F("Location"), url);
  r->addHeader(F("Cache-Control"), F("no-store"));
  request->send(r);
}

struct Check { const char* path; int code; const char* type; const char* body; }; // what each system wants to hear
static const char APPLE_OK[] = "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>";
static const Check CHECKS[] = {
  {"/hotspot-detect.html",       200, "text/html",  APPLE_OK},                 // iPhone, iPad, Mac
  {"/library/test/success.html", 200, "text/html",  APPLE_OK},                 // older Apple
  {"/generate_204",              204, "text/plain", ""},                       // Android, Chromebook
  {"/gen_204",                   204, "text/plain", ""},                       // Android backup
  {"/connecttest.txt",           200, "text/plain", "Microsoft Connect Test"}, // Windows 10 and 11
  {"/ncsi.txt",                  200, "text/plain", "Microsoft NCSI"},         // older Windows
  {"/success.txt",               200, "text/plain", "success\n"},              // Firefox
  {"/canonical.html",            200, "text/html",  "<meta http-equiv=\"refresh\" content=\"0;url=https://support.mozilla.org/kb/captive-portal\"/>"}, // Firefox
};

static void setupPortal() {
  for (const Check& c : CHECKS) {
    server.on(c.path, HTTP_GET, [&c](AsyncWebServerRequest* request) {
      if (isWelcomed(request->client()->remoteIP()[3])) sendFresh(request, c.code, c.type, c.body);
      else goTo(request, "http://4.3.2.1/hello");
    });
  }
  server.on("/redirect", HTTP_GET, [](AsyncWebServerRequest* request) { goTo(request, "http://4.3.2.1/hello"); }); // Windows opens this one itself
  server.on("/hello", HTTP_GET, [](AsyncWebServerRequest* request) { sendFresh(request, 200, "text/html", PAGE_HELLO); });
  server.on("/open", HTTP_GET, [](AsyncWebServerRequest* request) {
    setWelcomed(request->client()->remoteIP()[3], true);
    goTo(request, "http://4.3.2.1/");
  });
  // a phone that joins again gets the pop-up again
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) { setWelcomed(info.wifi_ap_staipassigned.ip.addr >> 24, false); },
               ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED);
}

/*
 * WLED's phone apps look for "_wled._tcp" on the network. WLED only calls that out on a home Wi-Fi, so on the menorah's own Wi-Fi an iPhone finds nothing.
 * So call it out here too, but only without a home Wi-Fi: with one, WLED does it itself, and it stops and starts it around every try to connect.
 */
static void callOut() {
  static bool out = false;
  static unsigned long since = 0; // WLED stops it whenever it starts its Wi-Fi again
  if (!apActive || interfacesInited || WLED_WIFI_CONFIGURED || !cmDNS[0]) { out = false; return; }
  if (out && since == lastReconnectAttempt) return;
  out = true;
  since = lastReconnectAttempt;
  MDNS.end();
  if (!MDNS.begin(cmDNS)) return;
  MDNS.addService("http", "tcp", 80);
  MDNS.addService("wled", "tcp", 80);
  MDNS.addServiceTxt("wled", "tcp", "mac", escapedMac.c_str());
}
