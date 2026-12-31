#pragma once
// The MOSFET that cuts the strips' power while the lights are off. High = power. Pin: shared.pins[PIN_POWER], -1 = there is none.

/*
 * WLED does the switching, this is its relay (handleOnOff() in button.cpp). We give it our pin, and make sure the data is quiet first.
 * On:  MOSFET on, 50 ms for the power to settle, then the data starts.
 * Off: the lights go dark, the data stops after 0.5 seconds and its pins stay low, 0.1 seconds later MOSFET off. WLED alone would do both at the same moment.
 * The other way around, a strip without power would feed itself through its data wire.
 * overcurrent.h can hold it off (shared.powerCut). WLED doesn't have the pin then, so nothing else can turn it on.
 * The board needs a resistor from the gate to ground, so it stays off until the menorah has started.
 * nano-flash/menorah-tests/power_order.py checks the order with WLED's own code. NOT TRIED with a real MOSFET yet.
 */
static uint32_t powerBackAt = 0;
static void holdData() {
  static bool held = false;
  if (shared.dataWaits && millis() - powerBackAt >= 50) shared.dataWaits = false;
  if (shared.powerCut || shared.dataWaits) { strip.suspend(); held = true; return; }
  const bool dark = rlyPin >= 0 && !strip.getBrightness();
  if (dark && !offMode && strip.needsUpdate() && millis() - lastOnTime > 400) lastOnTime = millis() - 400; // one more frame has to go out first
  if (dark && (offMode || (millis() - lastOnTime > 500 && !strip.needsUpdate()))) { strip.suspend(); held = true; } // every time: WLED lets go of it after some changes
  else if (held) { strip.resume(); held = false; }
}

// For overcurrent.h: takes the pin away from WLED and cuts the power, and gives it back
static int8_t cutPin = -1;
static void cutPower() {
  if (shared.powerCut) return;
  cutPin = rlyPin;
  if (cutPin >= 0) digitalWrite(cutPin, LOW);
  rlyPin = -1;
  shared.powerCut = true;
}
static void restorePower() {
  if (!shared.powerCut) return;
  rlyPin = cutPin;
  if (rlyPin >= 0 && !offMode) digitalWrite(rlyPin, HIGH);
  powerBackAt = millis();
  shared.dataWaits = true;
  shared.powerCut = false;
}

static void usePowerSwitch() {
  if (shared.powerCut) return;
  static int8_t tried = -2;
  const int8_t want = shared.pins[PIN_POWER];
  if (want == tried) return;
  tried = want;
  if (rlyPin == want) { rlyMde = true; return; } // WLED remembered it
  if (rlyPin >= 0) { pinMode(rlyPin, INPUT); PinManager::deallocatePin(rlyPin, PinOwner::Relay); }
  rlyPin = -1;
  if (want < 0 || !PinManager::allocatePin(want, true, PinOwner::Relay)) return;
  rlyMde = true;
  rlyOpenDrain = false;
  digitalWrite(want, offMode ? LOW : HIGH);
  pinMode(want, OUTPUT);
  rlyPin = want;
}
