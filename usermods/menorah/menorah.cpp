/*
 * Beams of Light menorah, color model.
 * Copyright (c) 2026 Beams of Light Menorah. Licensed under the EUPL v. 1.2 or later. Based on WLED 16.1.0, see NOTICE.md at the top of the repo.
 *
 * This file only starts the parts and gives each its turn. The parts are in firmware/, one file each:
 *   inputs (remote.h, web.h, buttons.h, size_switch.h, timer.h, calendar.h, sensor.h, current_monitor.h, branch_watch.h) leave requests (requests.h), apply.h carries them out and changes the shared values (shared.h),
 *   and the lights (effects/, bulbs.h, tools.h) read those. Parts don't call each other to ask for something.
 * A new input is one new file, its #include, and a line in setup() or loop().
 * The homepage is in page/. WLED itself is not changed.
 *
 * Every effect is a normal WLED effect. Its id is the number it has on the homepage. Numbers are never reused,
 * so presets and the remote's list stay right when effects are added or cut.
 *
 * Pixels run in the order of the data lines: nights 1-8, stem, top (10 ft only).
 * Pixel 0 of a line with a flame is the bulb. Effects leave it alone. bulbs.h draws it last.
 */

#include "wled.h"
#include <Update.h>
#include "menorah_page.h" // the homepage, made from page/ by make_page.py
#include <algorithm>
#include <atomic>
#include <memory>
#include <vector>

// The order matters: each part uses the ones above it
#include "firmware/version.h"
#include "firmware/license_text.h" // made from NOTICE.md and LICENSE by make_page.py
#include "firmware/shape.h"
#include "firmware/wiring.h"
#include "firmware/shared.h"    // everything the parts share
#include "firmware/requests.h"  // what the inputs ask for
#include "firmware/tunables.h"
#include "firmware/chips.h"     // the two wires that the clock, UV sensor and power meter share
#include "firmware/clock.h"
#include "firmware/power_meter.h"
#include "firmware/power_switch.h" // the MOSFET
#include "firmware/chanukah.h"  // made from docs/chanukah-dates.csv by make_page.py
#include "firmware/calendar.h"  // input: by date
#include "firmware/timer.h"     // input: every 24 hours
#include "firmware/sensor.h"    // input: sunset
#include "firmware/saving.h"    // input: power save
#include "firmware/led_map.h"
#include "firmware/effect_starts.h" // each effect's own speed and intensity
#include "firmware/effects/_shared.h"
#include "firmware/effects/patterns.h"    // formulas over the whole menorah, in the theme's colors
#include "firmware/effects/moving.h"      // things that move, in the theme's colors
#include "firmware/effects/own_colors.h"  // fire, water, sky and others the theme doesn't change
#include "firmware/effect_table.h"
#include "firmware/bulbs.h"
#include "firmware/demo.h"      // plays all the effects, one after another
#include "firmware/portal.h"
#include "firmware/home_wifi.h" // the customer's Wi-Fi
#include "firmware/remote.h"    // input: the remote
#include "firmware/buttons.h"   // input: the box
#include "firmware/size_switch.h" // input: 10 ft or 6 ft
#include "firmware/lines.h"
#include "firmware/tools.h"
#include "firmware/current_calibration.h" // what every bulb and branch takes, measured at the start
#include "firmware/power_checks.h"        // input: is the power all right
#include "firmware/current_monitor.h"     // input: the current, every frame
#include "firmware/branch_probe.h"        // tests one branch
#include "firmware/effect_draw.h"         // what the effect that is on takes, on average
#include "firmware/overcurrent.h"         // decides what happens after the hardware cut the power
#include "firmware/branch_watch.h"        // decides whether a branch is gone
#include "firmware/self_check.h"          // every pixel alone: dead ones, and how long the strips are
#include "firmware/alarm.h"               // a branch is taken off while it is lit
#include "firmware/errors.h"             // everything that can be wrong, and how bad it is
#include "firmware/settings.h"
#include "firmware/crash.h"     // where a crash was
#include "firmware/logbook.h"   // the log on the chip
#include "firmware/web.h"       // input: the page
#include "firmware/apply.h"     // carries out what the inputs ask for

class MenorahUsermod : public Usermod {
public:
  void setup() override {
    if (!shared.mineCount) startMine();
    findChips();
    loadCheck();
    startLog(); // after the chips: the clock is one of them
    shared.timerSince = millis();
    buildMap(strip.getLengthTotal());
    shared.rebuild = false;
    // each menorah gets its own Wi-Fi name: "Menorah-" and the last 6 characters of the board's number
    if (strcmp_P(apSSID, PSTR(WLED_AP_SSID)) == 0) snprintf_P(apSSID, 33, PSTR(WLED_AP_SSID "-%s"), escapedMac.c_str() + 6);
    if (strcmp_P(serverDescription, PSTR("WLED")) == 0) strncpy_P(serverDescription, PSTR(SERVERNAME), sizeof(serverDescription) - 1); // the name in WLED's phone apps, also when settings were kept
    apBehavior = AP_BEHAVIOR_ALWAYS; // the menorah's own Wi-Fi never turns off
    enableESPNow = true;             // listen for remotes
    ntpEnabled = true;               // the time from the internet, when there is Wi-Fi. See clock.h
    setupHomeWifi();
    setupPortal();                   // runs before WLED adds its own pages, so ours answer first
    server.on("/remote", HTTP_GET, sendRemotePage);
    server.on("/log", HTTP_GET, sendLog);
    server.on("/logbook", HTTP_GET, sendLogbook);
    server.on("/currents", HTTP_GET, sendCurrents);
    server.on("/check", HTTP_GET, sendCheck);
    server.on("/tool", HTTP_POST, receiveTool);
    server.on("/menorah", HTTP_GET, sendState);
    server.on("/updating", HTTP_GET, sendUpdating);
    server.on("/license", HTTP_GET, sendLicense);
    server.on("/menorah", HTTP_POST, receiveChange);
    server.on("/", HTTP_GET, sendHomepage).setFilter([](AsyncWebServerRequest* request) { return !request->hasParam("wled"); });
    takeOverEffects();
  }

  // New firmware comes in. WLED takes the lights apart now to make room, so keep what was on: it is saved from here, not from the lights
  void onUpdateBegin(bool begins) override {
    if (!begins) { // it didn't work out: a wrong file, or the connection broke. WLED does NOT start again then, so go on here, with what was on
      if (!shared.updating) return;
      shared.rebuild = true; // WLED threw its segment away
      shared.updating = false;
      return;
    }
    if (!shared.started) return;
    const Segment& seg = strip.getMainSegment();
    shared.effect = nowOn();
    if (shared.demo && !shared.favorites) { shared.themeSize = shared.before.size; shared.themeSmooth = shared.before.smooth; memcpy(shared.savedColor, shared.before.color, sizeof(shared.savedColor)); }
    else for (int i = 0; i < shared.themeSize; i++) shared.savedColor[i] = i < 2 ? seg.colors[i] & 0xFFFFFF : shared.moreColors[i - 2];
    shared.demo = 0;
    shared.favorites = false;
    shared.updating = true;
    shared.started = false;
  }

  void loop() override {
    runLog();
    if (shared.updating) return;
    usePowerSwitch(true);
    runPower();
    runHomeWifi();
    callOut();
    showWelcomePage = false; // skip WLED's first-start page
    if (doInitBusses) return; // WLED makes the data lines again at the end of this loop
    if (!shared.laidOut) { shared.laidOut = true; shared.rebuild = true; if (layLines()) return; }
    if (!toolOn() && (shared.rebuild || (shared.size == ONE_BRANCH && bench()))) { // settings arrive on another task, so the map is only rebuilt here
      shared.rebuild = false;
      buildMap(strip.getLengthTotal());
    }
    if (!shared.started) { // first pass: everything is running, go back to how it was
      shared.started = true;
      useColors(shared.savedColor, shared.themeSize);
      show(isShow(shared.effect) ? shared.before.effect : shared.effect);
      if (isShow(shared.effect)) startDemo(shared.effect == FAVORITES);
      bri = briLast = 255; // the 0-100% steps are ours, so that the bulbs stay bright
      stateChanged = true;
      stateUpdated(CALL_MODE_INIT);
    }
    if (!toolOn()) { shared.oneStrip = shared.size == ONE_BRANCH || bench(); shared.bulbFirst = shared.size == ONE_BRANCH; checkLines(); }
    if (!shared.rebuild) runTool(); // not on an old map
    runCalibration();
    runSelfCheck();
    findChips();
    runClock();
    runTimer();
    runCalendar();
    runSensor();
    runMeter();
    keepDraws();
    watchPower();
    watchStuck();
    leaveAlert();
    runOvercurrent();
    runBranchWatch();
    if (const uint16_t back = hotPlugged.exchange(0)) applyHotPlug(back);
    runAlarm();
    uint16_t flags;
    if (nextFlags(flags)) applyFlags(flags);
    int8_t anomaly;
    AnomalyKind kind;
    if (nextAnomaly(anomaly, kind)) applyAnomaly(anomaly, kind);
    runErrors();
    if (!toolOn() && !calibrating() && startDone) runSaving();
    SaveRow row;
    if (nextRow(row)) applyRow(row);
    if (!toolOn()) runDemo();
    for (int step; (step = nextStep()) >= 0;) if (!toolOn() || byItself(step) || step == MEASURE || step == CHECK_STOP || step == RESTART || step == HARD_RESET) { settlePage(); carryOut(step); logStep(step); } // while counting, presses only show in the log
    Change c;
    if (nextChange(c)) { apply(c); logRequest(c); }
    if (newlyPaired()) { changed(); logChange("remote", "paired"); }
    runSizeSwitch();
    runButtons(); // after the requests: when pins change, the buttons let go of theirs before the data lines start again
    if (shared.saveAt && !toolOn() && (int32_t)(millis() - shared.saveAt) >= 0) { shared.saveAt = 0; configNeedsWrite = true; }
  }

  bool onEspNowMessage(uint8_t* sender, uint8_t* payload, uint8_t len) override { return remoteMessage(sender, payload, len); }

  void handleOverlayDraw() override {
    if (selfChecking()) drawSelfCheck();
    else if (toolOn()) drawTool();
    else if (calibrating()) drawCalibration();
    else { drawBulbs(); drawAlarm(); drawProbe(); monitorFrame(); collectDraw(); }
  }

  void addToConfig(JsonObject& root) override { saveSettings(root); }
  bool readFromConfig(JsonObject& root) override {
    const bool ok = loadSettings(root);
    usePowerSwitch(false); // now, so that it is off before the strips start
    return ok;
  }
};

static MenorahUsermod menorah;
REGISTER_USERMOD(menorah);
