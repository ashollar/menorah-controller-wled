#pragma once
// The MOSFET that cuts the strips' power while the lights are off, and the order of power and data. High = power. Pin: shared.pins[PIN_POWER], -1 = there is none.

/*
 * WLED decides whether the lights are on (offMode, 0.6 seconds after the last picture), we do the switching. WLED has a relay function of its own, but that would turn on without looking first.
 * On:   the checks of power_checks.h with the power still off, MOSFET on, wait for the rush of current to be over and look at it, then the data starts. About 0.1 seconds.
 * Off:  the lights go dark, the data stops after 0.5 seconds and its pins stay low, 0.1 seconds later MOSFET off.
 *       A strip without power would feed itself through its data wire, so there is never data without power.
 * Dark: the branches at 0% and no bulb lit (on_off.h lightsDark) for 3 seconds: the data stops, 0.1 seconds later MOSFET off, as for Off. WLED still says on,
 *       so the page and the remote go on as before, and any step up turns it back on through the checks. The 3 seconds are for sliding through 0%.
 * Held: overcurrent.h cut the power, or a check says no. Then nothing turns it on, whatever anyone presses.
 * Wrong voltage while it is on (power_checks.h leaves it): MOSFET off, and back to the checks, which keep it off until the voltage is right.
 * No pin: the strips always have power, and all of this only passes the data through.
 * FET 2 is a P-channel MOSFET, driven by a transistor: this pin drives the transistor's input, which needs a resistor to ground, so the MOSFET stays off until the menorah has started.
 * The ALERT pin of the power meter pulls that same input low, never the MOSFET's gate: on a P-channel gate, low turns it ON.
 * nano-flash/menorah-tests/power_order.py checks the order with WLED's own code. NOT TRIED with a real MOSFET yet.
 */
static Tune inrushWait = {20, 1000, 60}; // ms from MOSFET on until the data starts
static int8_t powerPin = -1;
constexpr uint32_t DARK_WAIT = 3000, DARK_DATA = 100; // ms of everything dark before the data stops, and after that the MOSFET
static uint32_t darkSince = 0;                       // 0 = not dark

static void setPower(bool on) { if (powerPin >= 0) digitalWrite(powerPin, on ? HIGH : LOW); }
static void powerGoesTo(PowerState state) { shared.strips = state; shared.stripsSince = millis(); }

// For overcurrent.h: cuts the power and holds it, and lets it go again
static void cutPower() {
  shared.powerCut = true;
  setPower(false);
  powerGoesTo(STRIPS_OFF);
  strip.suspend();
}
static void restorePower() { shared.powerCut = false; }

static void runPower() {
  static bool held = false;
  const uint32_t t = millis() - shared.stripsSince;
  const bool voltsWrong = nextVoltsWrong(); // always taken, so an old one can't cut it later
  const bool dark = powerPin >= 0 && !offMode && lightsDark();
  if (!dark) darkSince = 0;
  else if (!darkSince) darkSince = max(1UL, (unsigned long)millis());
  const uint32_t darkFor = darkSince ? millis() - darkSince : 0;
  const bool darkOff = darkFor >= DARK_WAIT + DARK_DATA;
  if (offMode || shared.powerCut || darkOff) {
    if (shared.strips != STRIPS_OFF) { if (darkOff && !offMode && !shared.powerCut) leaveLog("power", "everything dark for %lu ms: branches at 0%%, no bulb lit. Data stopped, MOSFET off, as for Off", (unsigned long)darkFor); setPower(false); powerGoesTo(STRIPS_OFF); }
  }
  else if (voltsWrong && shared.strips != STRIPS_CHECK) { setPower(false); powerGoesTo(STRIPS_CHECK); }
  else if (shared.strips == STRIPS_OFF) powerGoesTo(STRIPS_CHECK);
  else if (shared.strips == STRIPS_CHECK) { if (mayTurnOn()) { setPower(true); powerGoesTo(STRIPS_RISE); } }
  else if (shared.strips == STRIPS_RISE && (powerPin < 0 || t >= (uint32_t)(int)inrushWait)) { if (roseWell()) powerGoesTo(STRIPS_ON); }
  // the data
  bool quiet = !stripsOn() || darkFor >= DARK_WAIT; // dark: the data stops first, the power after it
  if (powerPin >= 0 && !strip.getBrightness() && stripsOn()) {
    if (strip.needsUpdate() && millis() - lastOnTime > 400) lastOnTime = millis() - 400; // one more frame has to go out first
    quiet = millis() - lastOnTime > 500 && !strip.needsUpdate();
  }
  if (quiet) { strip.suspend(); held = true; } // every time: WLED lets go of it after some changes
  else if (held) { strip.resume(); held = false; }
}

static void usePowerSwitch(bool inLoop) {
  static int8_t tried = -2;
  static bool loops = false; // WLED turns its relay off while it starts, so until the loop runs it may have the pin
  const int8_t want = shared.pins[PIN_POWER];
  loops |= inLoop;
  shared.powerSwitch = powerPin >= 0;
  if (want == tried) { if (loops) rlyPin = -1; return; } // from here on it is only ours
  tried = want;
  if (powerPin >= 0) { pinMode(powerPin, INPUT); PinManager::deallocatePin(powerPin, PinOwner::Relay); }
  powerPin = -1;
  shared.powerSwitch = false;
  const bool wledHasIt = rlyPin >= 0 && rlyPin == want; // it remembered it from an older version
  if (rlyPin >= 0 && !wledHasIt) { pinMode(rlyPin, INPUT); PinManager::deallocatePin(rlyPin, PinOwner::Relay); }
  rlyPin = -1;
  if (want < 0 || (!wledHasIt && !PinManager::allocatePin(want, true, PinOwner::Relay))) return;
  digitalWrite(want, LOW);
  pinMode(want, OUTPUT);
  powerPin = want;
  shared.powerSwitch = true;
  powerGoesTo(STRIPS_OFF); // the checks first, also after a change of pin
  if (!loops) { rlyPin = want; rlyMde = true; rlyOpenDrain = false; }
}
