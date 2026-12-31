#pragma once
// The MOSFET that cuts the strips' power while the lights are off. High = power. Pin: shared.pins[PIN_POWER], -1 = there is none.

/*
 * WLED does the switching, this is its relay (handleOnOff() in button.cpp). We give it our pin, and make sure the data is quiet first.
 * On:  MOSFET on, 50 ms for the power to settle, then the data starts.
 * Off: the lights go dark, the data stops after 0.5 seconds and its pins stay low, 0.1 seconds later MOSFET off. WLED alone would do both at the same moment.
 * The other way around, a strip without power would feed itself through its data wire.
 * The board needs a resistor from the gate to ground, so it stays off until the menorah has started.
 * nano-flash/menorah-tests/power_order.py checks the order with WLED's own code. NOT TRIED with a real MOSFET yet.
 */
static void holdData() {
  static bool held = false;
  const bool dark = rlyPin >= 0 && !strip.getBrightness();
  if (dark && !offMode && strip.needsUpdate() && millis() - lastOnTime > 400) lastOnTime = millis() - 400; // one more frame has to go out first
  if (dark && (offMode || (millis() - lastOnTime > 500 && !strip.needsUpdate()))) { strip.suspend(); held = true; } // every time: WLED lets go of it after some changes
  else if (held) { strip.resume(); held = false; }
}

static void usePowerSwitch() {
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
