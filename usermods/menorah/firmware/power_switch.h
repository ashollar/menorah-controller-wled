#pragma once
// The MOSFET that cuts the strips' power while the lights are off, and the order of power and data. High = power. Pin: shared.pins[PIN_POWER], -1 = there is none.

/*
 * WLED decides whether the lights are on (offMode, 0.6 seconds after the last picture), we do the switching. WLED has a relay function of its own, but that would turn on without looking first.
 * On:   the checks of power_checks.h with the power still off, MOSFET on, wait for the rush of current to be over and look at it, then the data starts. About 0.1 seconds.
 * Off:  the lights go dark, the data stops after 0.5 seconds and its pins stay low, 0.1 seconds later MOSFET off.
 *       A strip without power would feed itself through its data wire, so there is never data without power.
 * Held: overcurrent.h cut the power, or a check says no. Then nothing turns it on, whatever anyone presses.
 * No pin: the strips always have power, and all of this only passes the data through.
 * The board needs a resistor from the gate to ground, so it stays off until the menorah has started.
 * nano-flash/menorah-tests/power_order.py checks the order with WLED's own code. NOT TRIED with a real MOSFET yet.
 */
static Tune inrushWait = {20, 1000, 60}; // ms from MOSFET on until the data starts
enum PowerState : uint8_t { STRIPS_OFF, STRIPS_CHECK, STRIPS_RISE, STRIPS_ON };
static PowerState powerState = STRIPS_OFF;
static uint32_t powerSince = 0;          // when that began
static int8_t powerPin = -1;
static bool mayTurnOn(), roseWell();     // power_checks.h

static void setPower(bool on) { if (powerPin >= 0) digitalWrite(powerPin, on ? HIGH : LOW); }
static void powerGoesTo(PowerState state) { powerState = state; powerSince = millis(); }
static bool stripsOn() { return powerState == STRIPS_ON; } // they have power, and the data runs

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
  const uint32_t t = millis() - powerSince;
  if (offMode || shared.powerCut) { if (powerState != STRIPS_OFF) { setPower(false); powerGoesTo(STRIPS_OFF); } }
  else if (powerState == STRIPS_OFF) powerGoesTo(STRIPS_CHECK);
  else if (powerState == STRIPS_CHECK) { if (mayTurnOn()) { setPower(true); powerGoesTo(STRIPS_RISE); } }
  else if (powerState == STRIPS_RISE && (powerPin < 0 || t >= (uint32_t)(int)inrushWait)) { if (roseWell()) powerGoesTo(STRIPS_ON); }
  // the data
  bool quiet = !stripsOn();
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
  if (want == tried) { if (loops) rlyPin = -1; return; } // from here on it is only ours
  tried = want;
  if (powerPin >= 0) { pinMode(powerPin, INPUT); PinManager::deallocatePin(powerPin, PinOwner::Relay); }
  powerPin = -1;
  const bool wledHasIt = rlyPin >= 0 && rlyPin == want; // it remembered it from an older version
  if (rlyPin >= 0 && !wledHasIt) { pinMode(rlyPin, INPUT); PinManager::deallocatePin(rlyPin, PinOwner::Relay); }
  rlyPin = -1;
  if (want < 0 || (!wledHasIt && !PinManager::allocatePin(want, true, PinOwner::Relay))) return;
  digitalWrite(want, LOW);
  pinMode(want, OUTPUT);
  powerPin = want;
  powerGoesTo(STRIPS_OFF); // the checks first, also after a change of pin
  if (!loops) { rlyPin = want; rlyMde = true; rlyOpenDrain = false; }
}
