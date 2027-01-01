#pragma once
// Input: the 4 buttons on the box, and the lights in two of them. Everything about how they behave is here.

/*
 * Blue        short: at sunset. Hold 3 seconds: every 24 hours. When one of them is on, a short press turns it off.
 *             Light: solid = at sunset (not without a UV sensor, because nothing happens then), breathing = every 24 hours, two short blinks = by date (only the page can turn that on), off = the night moves only by hand.
 * Green       short: eco on or off. Holding it does nothing (Aharon, Dec 31: no more dimmer at night).
 *             For 10 seconds after blue turned something on, each press is the delay instead: 1 to 8, then 0. The bulbs flash the number.
 *             Light: on = eco.
 * Brightness  100, 80 ... 0%, then 100% again.   Night  the next night.   These two have no light.
 * Blue and green together for 10 seconds: hard reset. All the lights flash 5 times. This one also works while the box is locked on the page.
 * Something is wrong (shared.boxFlashes): blue and green flash. How long, and for what, is in errors.h. What it is, is on the page.
 *
 * Each button connects its pin to ground when pressed. The pin of a light is high when the light is on. NOT TESTED with real buttons.
 */
enum { BOX_BLUE, BOX_GREEN, BOX_BRIGHTNESS, BOX_NIGHT, BOX_BUTTONS };
constexpr uint32_t STEADY = 30, HOLD = 3000, HOLD_RESET = 10000; // ms

struct BoxButton {
  int8_t pin = -1;
  bool raw = false, down = false; // raw = right now, down = after it stayed that way for a moment
  bool used = false;              // this press already did something, letting go does nothing
  uint32_t changedAt = 0, since = 0;
};
static BoxButton button[BOX_BUTTONS];

static const char* const BOX_NAMES[] = {"blue", "green", "brightness", "night"};
static void lockedPress(int which) { // for the log, once in a while
  static uint32_t at = 0;
  if (at && millis() - at < 5000) return;
  at = max(1UL, (unsigned long)millis());
  leaveLog("box", "the %s button did nothing: the box is locked on the page", BOX_NAMES[which]);
}
static void shortPress(int which) {
  if (shared.lockBox) return lockedPress(which);
  switch (which) {
    case BOX_BLUE:       leave(shared.nightMode != BY_HAND ? NIGHT_BY_HAND : NIGHT_AT_SUNSET, BY_BOX); break;
    case BOX_GREEN:      leave(shared.askDelay.running() ? NEXT_DELAY : shared.saving != NO_SAVING ? SAVING_OFF : SAVING_ECO, BY_BOX); break;
    case BOX_BRIGHTNESS: leave(DIMMER_ROUND, BY_BOX); break;
    case BOX_NIGHT:      leave(NEXT_NIGHT, BY_BOX); break;
  }
}

static void longPress(int which) {
  if (shared.lockBox) return lockedPress(which);
  if (which == BOX_BLUE) leave(NIGHT_EVERY_24H, BY_BOX);
}

// Pins can change on the Advanced page. A pin that WLED still uses for something else is tried again later
static bool havePin(int8_t& mine, int8_t want, bool output) {
  if (mine == want) return want >= 0;
  if (mine >= 0) { pinMode(mine, INPUT); PinManager::deallocatePin(mine, PinOwner::UM_Unspecified); mine = -1; }
#ifdef CONFIG_IDF_TARGET_ESP32
  if (!output && want >= 34) return false; // these pins of the regular ESP32 can't hold themselves up, so without a resistor on the board they would press by themselves
#endif
  if (want < 0 || !PinManager::allocatePin(want, output, PinOwner::UM_Unspecified)) return false;
  pinMode(want, output ? OUTPUT : INPUT_PULLUP);
  mine = want;
  return true;
}

static void runButton(int which) {
  BoxButton& b = button[which];
  const int8_t before = b.pin;
  if (!havePin(b.pin, shared.pins[PIN_BUTTONS + which], false)) { b.raw = b.down = false; return; }
  const uint32_t now = millis();
  const bool raw = digitalRead(b.pin) == LOW;
  if (b.pin != before) { b.raw = b.down = raw; b.used = true; b.changedAt = b.since = now; } // held while starting: not a press
  if (raw != b.raw) { b.raw = raw; b.changedAt = now; }
  if (b.raw != b.down && now - b.changedAt >= STEADY) {
    b.down = b.raw;
    if (detailed()) leaveLog("box", "%s button (pin %d) %s", BOX_NAMES[which], b.pin, b.down ? "down" : b.used ? "up" : "up, a short press");
    const bool holds = which == BOX_BLUE || which == BOX_GREEN;
    if (b.down) { b.since = now; b.used = !holds; }
    if (b.down ? !holds : !b.used) shortPress(which); // a button that can be held waits until it is let go
  }
  if (b.down && !b.used && now - b.since >= HOLD) { b.used = true; longPress(which); }
}

static void runReset() {
  static bool both = false, done = false;
  static uint32_t since = 0;
  BoxButton& a = button[BOX_BLUE], &b = button[BOX_GREEN];
  if (!a.down || !b.down) { both = false; return; }
  if (!both) { both = true; done = false; since = millis(); leaveLog("box", "blue and green held together: a hard reset after 10 seconds"); }
  a.used = b.used = true;
  if (!done && millis() - since >= HOLD_RESET) { done = true; leave(HARD_RESET, BY_BOX); }
}

static void runButtonLights() {
  static int8_t pin[2] = {-1, -1};
  static int shown[2] = {-1, -1};
  const uint32_t now = millis();
  const float wave = 0.5f - 0.5f * cosf(now % 3000 * (float)TWO_PI / 3000);
  const bool alarm = shared.boxFlashes;
  const uint8_t mode[2] = {shared.nightMode == AT_SUNSET && !uvLive ? (uint8_t)BY_HAND : shared.nightMode, shared.saving}; // both: 0 = off, 1 = solid, 2 = breathing, 3 = blinks
  for (int i = 0; i < 2; i++) {
    const int8_t before = pin[i];
    if (!havePin(pin[i], shared.pins[PIN_BUTTON_LIGHTS + i], true)) continue;
    const int light = alarm ? (now % 1000 < 500 ? 255 : 0) : mode[i] == 1 ? 255 : mode[i] == 2 ? (int)(5 + 250 * wave * wave) : mode[i] == 3 && now % 3000 < 600 && now % 300 < 150 ? 255 : 0;
    if (pin[i] == before && light == shown[i]) continue;
    analogWrite(pin[i], light);
    shown[i] = light;
  }
}

static void runButtons() {
  static uint32_t at = 0;
  if (millis() - at < 5) return;
  at = millis();
  for (int i = 0; i < BOX_BUTTONS; i++) runButton(i);
  runReset();
  runButtonLights();
}
