#!/usr/bin/env python3
# Does the power really switch in the right order? Runs WLED's own handleOnOff(), taken out of button.cpp, with its own rule for sending data from wled.cpp,
# and our runPower() from firmware/power_switch.h, in the order of WLED's loop. Also with changes that come in while it goes off, and after a short.
import re, subprocess, os, tempfile
W = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../wled00/')
f = re.search(r'void handleOnOff\(bool forceOff\)\n\{.*?\n\}\n', open(W + 'button.cpp').read(), re.S)[0]
hold = re.search(r'static int8_t powerPin.*?(?=static void usePowerSwitch)', open(W + '../usermods/menorah/firmware/power_switch.h').read(), re.S)[0]
rule = re.search(r'if \((!offMode \|\| .*?)\)\n\s*strip\.service\(\);', open(W + 'wled.cpp').read())[1]
wait = re.search(r'#define RELAY_DELAY (\d+)', open(W + 'const.h').read())[1]
src = r'''
#include <cstdio>
#include <cstdint>
#include <cassert>
#include <algorithm>
using std::max;
static bool dark = false; static bool lightsDark() { return dark; } static void leaveLog(const char*, const char*, ...) {}
#define OUTPUT 1
#define OUTPUT_OPEN_DRAIN 2
#define RELAY_DELAY %s
#define LOW 0
#define HIGH 1
enum PowerState : uint8_t { STRIPS_OFF, STRIPS_CHECK, STRIPS_RISE, STRIPS_ON };
static struct { bool powerCut = false; PowerState strips = STRIPS_OFF; uint32_t stripsSince = 0; } shared;
static bool stripsOn() { return shared.strips == STRIPS_ON; }
static bool mayTurnOn(), roseWell();
static bool voltsWrong = false; static bool nextVoltsWrong() { const bool w = voltsWrong; voltsWrong = false; return w; }
static int inrushWait = 60;
static unsigned long looked = 0; static bool good = true;
static bool TM1814 = false; // a strip that wants data all the time
static unsigned long T = 0, lastOnTime = 0, powerAt = 0, dataAt = 0; static int level = 0, power = 0; static bool offMode = false, rlyMde = true, rlyOpenDrain = false; static int8_t rlyPin = -1;
static struct { int b = 0; int getBrightness() { return b; } bool quiet = false, asked = false; bool needsUpdate() { return asked; } bool isOffRefreshRequired() { return TM1814; } void suspend() { quiet = true; } void resume() { quiet = false; } } strip;
namespace BusManager { static void on() {} static void off() {} }
static unsigned long millis() { return T; } static void delay(int n) { T += n; } static void pinMode(int, int) {}
static void digitalWrite(int, int v) { if (v != power) { power = v; powerAt = T; if (T < 7000) printf("%%6lu ms  MOSFET %%s\n", T, v ? "on" : "off"); } }
%s
%s
static bool mayTurnOn() { assert(!power); if (!looked) looked = T; if (!good || T - looked < 30) return false; looked = 0; return true; }
static bool roseWell() { assert(power && strip.quiet); return true; }
static bool sending = false;
static void loop() { T += 5; runPower(); handleOnOff(false); const bool now = (%s) && !strip.quiet; if (now) strip.asked = false; if (now != sending) { sending = now; if (T < 7000) printf("%%6lu ms  data %%s\n", T, now ? "starts" : "stopped"); } if (now) { assert(power); dataAt = T; } }
int main() { void handleOnOff(bool); powerPin = 1; handleOnOff(true); assert(!power);
  for (int round = 0; round < 3; round++) { for (int i = 0; i < 100; i++) loop(); assert(!power && !sending);
    strip.b = 255; puts("lights on"); for (int i = 0; i < 100; i++) { loop(); if (sending) assert(T - powerAt >= 60); } assert(power && sending);
    strip.b = 0; puts("lights off"); const unsigned long off = T; for (int i = 0; i < 300; i++) loop(); assert(!power && !sending && powerAt - dataAt >= 90 && powerAt - off >= 600);
    strip.asked = true; strip.resume(); for (int i = 0; i < 100; i++) loop(); assert(!power && !sending); } // something changes while it is off: still no data
  for (int at = 0; at < 160; at++) { strip.b = 255; for (int i = 0; i < 60; i++) loop(); strip.b = 0; for (int i = 0; i < 300; i++) { if (i == at) { strip.asked = true; strip.resume(); } loop(); } assert(!power && !sending && powerAt - dataAt >= 90); } // or at any moment on the way
  for (int at = 0; at < 200; at++) for (int on = 0; on < 2; on++) { strip.b = 255; for (int i = 0; i < 40; i++) loop(); assert(power && sending); // a short: the power is held off, whatever anyone does in that time
    cutPower(); assert(!power); for (int i = 0; i < 200; i++) { if (i == at) { strip.b = on ? 255 : 0; strip.asked = true; strip.resume(); } if (i == at + 5) strip.b = 255 * on; loop(); assert(!power && !sending); }
    restorePower(); const unsigned long back = T; for (int i = 0; i < 300; i++) { loop(); if (sending) assert(T - back >= 90); } assert(power == on && sending == (on == 1)); strip.b = 0; for (int i = 0; i < 300; i++) loop(); assert(!power); }
  good = false; strip.b = 255; for (int i = 0; i < 400; i++) { loop(); assert(!power && !sending); } good = true; for (int i = 0; i < 100; i++) loop(); assert(power && sending); strip.b = 0; for (int i = 0; i < 300; i++) loop(); assert(!power); // the checks say no
  for (int at = 0; at < 3; at++) { strip.b = 255; for (int i = 0; i < 100; i++) loop(); assert(power && sending); // the voltage goes wrong while it is on: off, data with it, until the checks say yes
    good = false; voltsWrong = true; loop(); assert(!power && !sending); for (int i = 0; i < 200; i++) { loop(); assert(!power && !sending); } good = true; const unsigned long back = T; for (int i = 0; i < 100; i++) { loop(); if (sending) assert(T - back >= 60); } assert(power && sending); strip.b = 0; for (int i = 0; i < 300; i++) loop(); assert(!power); }
  voltsWrong = true; for (int i = 0; i < 100; i++) loop(); strip.b = 255; for (int i = 0; i < 100; i++) loop(); assert(power && sending); strip.b = 0; for (int i = 0; i < 300; i++) loop(); // one that came while it was off is forgotten
  for (int round = 0; round < 2; round++) { strip.b = 255; for (int i = 0; i < 100; i++) loop(); assert(power && sending); // everything dark on the page or the box: as for Off, after 3 seconds
    dark = true; const unsigned long from = T; for (int i = 0; i < 590; i++) { loop(); assert(power && sending); } for (int i = 0; i < 100; i++) loop(); assert(!power && !sending && powerAt - dataAt >= 90 && powerAt - from >= 3100);
    if (round) { dark = false; loop(); dark = true; for (int i = 0; i < 100; i++) loop(); assert(power && sending); for (int i = 0; i < 700; i++) loop(); assert(!power && !sending); } // a step up and right back down: on through the checks, then the 3 seconds start again
    dark = false; const unsigned long back = T; for (int i = 0; i < 100; i++) { loop(); if (sending) assert(T - back >= 60 && T - powerAt >= 60); } assert(power && sending);
    dark = true; for (int i = 0; i < 300; i++) loop(); dark = false; for (int i = 0; i < 100; i++) { loop(); assert(power && sending); } } // sliding through zero: no blink
  strip.b = 0; for (int i = 0; i < 300; i++) loop(); assert(!power);
  TM1814 = true; for (int i = 0; i < 100; i++) loop(); assert(!sending);
  puts("POWER ORDER OK"); }
''' % (wait, f, hold, rule)
with tempfile.TemporaryDirectory() as d:
    open(d + '/a.cpp', 'w').write(src.replace('static void loop()', 'void handleOnOff(bool);\nstatic void loop()', 1))
    subprocess.run(['g++', '-std=gnu++17', '-o', d + '/a', d + '/a.cpp'], check=True); subprocess.run([d + '/a'], check=True)
