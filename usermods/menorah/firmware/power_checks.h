#pragma once
// Input: is the power all right? Looks before the strips get power, right after, and while they run. It leaves flags (PowerFlag in shared.h), and power_switch.h asks it whether it may go on.

/*
 * Every time the lights go on, also at the start:
 * 1. The two wires: does the power meter answer? If it was there before and doesn't now, the wires are started over once, and NO_ANSWER is set until it is back. The lights go on anyway:
 *    a broken sensor must not leave a menorah dark.
 * 2. MOSFET still off: the voltage has to be between voltLeast and voltMost, or the strips get no power until it is (WRONG_VOLTAGE). Below NEARLY_NONE it isn't believed: the chip runs, so there is
 *    power, and only the wire to the meter is missing (NO_VOLTAGE). Current is looked at too: with the MOSFET off nobody should take more than the box.
 * 3. MOSFET on, still dark: after inrushWait ms the capacitors are full. More than inrushMost over the idle current now is a short, even if it is too little for the alert. overcurrent.h takes over.
 * While they run: nearly no current for a second (NO_CURRENT: everything unplugged, or the MOSFET doesn't let anything through), nearly no voltage, and whether this looks like a battery.
 * A battery: at the start the voltage isn't the one of a 12 V supply, and later it goes down, slowly and only down. Counted without what the wires lose. It is only a hint for the page.
 * Without a meter everything just goes on.
 */
static Tune inrushMost = {100, 20000, 2500};   // mA over idle
static Tune voltLeast = {0, 12000, 9000};      // mV
static Tune voltMost = {12000, 30000, 15500};  // mV
static Tune batteryDrop = {20, 2000, 80};      // mV
constexpr float NEARLY_NONE = 2000;            // mV
constexpr uint32_t PART_OF_DROP = 600000;      // ms: averages of 10 minutes
static bool tooMuchAtStart = false;            // for overcurrent.h
static float idleNow();                        // in branch_watch.h: what the strips and the box take when all is dark, without the branches that are gone

struct TurnOn { MeterTotal from; uint32_t at = 0, asked = 0; float volts = 0, mA = 0; bool on = false, measured = false; }; // volts, mA = with the MOSFET still off
static TurnOn turnOn;

static bool mayTurnOn() {
  TurnOn& c = turnOn;
  const uint32_t now = millis();
  if (!c.on) { c = TurnOn(); c.on = true; c.at = now; c.from = meterTotal(); }
  if (!meter.at) {
    const bool hadOne = currents.magic == CURRENTS_MAGIC;
    if (hadOne && !c.asked) { c.asked = now; lookAgain = true; return false; } // the loop looks for them right after this
    leaveFlag(NO_ANSWER, hadOne);
    c.on = false;
    return true;
  }
  leaveFlag(NO_ANSWER, false);
  const MeterTotal to = meterTotal();
  if (to.n - c.from.n < 3) { if (now - c.at < 300) return false; leaveFlag(NO_ANSWER, true); c.on = false; return true; } // it says nothing new
  c.volts = milliVoltsBetween(c.from, to);
  c.mA = milliAmpsBetween(c.from, to);
  c.from = to;
  c.at = now;
  const bool none = c.volts < NEARLY_NONE, wrong = !none && (c.volts < voltLeast || c.volts > voltMost);
  leaveFlag(NO_VOLTAGE, none);
  leaveFlag(WRONG_VOLTAGE, wrong);
  if (wrong) return false; // and look again
  c.on = false;
  c.measured = !none && powerPin >= 0;
  c.from = meterTotal();
  return true;
}

static bool roseWell() {
  TurnOn& c = turnOn;
  if (!meter.at || powerPin < 0) return true;
  static MeterTotal before;
  static uint32_t since = 0;
  if (since != powerSince) { since = powerSince; before = meterTotal(); return false; } // only what comes in from now on, without the rush itself
  const MeterTotal now = meterTotal();
  if (now.n - before.n < 2) return millis() - powerSince > 500; // no news: go on
  const float mA = milliAmpsBetween(before, now);
  if (mA <= (currentsFit() ? idleNow() : boxTakes + 1000.0f) + inrushMost) return true;
  tooMuchAtStart = true;
  return false;
}

struct BatteryWatch {
  float loss = 0.05f;                 // ohms: what the wires and the battery itself lose
  float sumV = 0, sumA = 0, start = 0, last = 0;
  uint32_t n = 0, partAt = 0;
  bool window = false, first = true;  // window = not the voltage of a 12 V supply at the start
};
static BatteryWatch battery;
static void batteryFresh() { battery = BatteryWatch(); }

static void lookForBattery(float volts, float mA) {
  BatteryWatch& b = battery;
  if (b.first && turnOn.measured) { b.first = false; b.window = (turnOn.volts > 12400 && turnOn.volts < 15000) || (turnOn.volts > 10000 && turnOn.volts < 11700); }
  if (turnOn.measured && mA - turnOn.mA > 500) { b.loss = constrain((turnOn.volts - volts) / (mA - turnOn.mA), 0.0f, 0.5f); turnOn.measured = false; }
  if (!b.n) b.partAt = millis();
  b.sumV += volts; b.sumA += mA; b.n++;
  if (millis() - b.partAt < PART_OF_DROP) return;
  const float rest = (b.sumV + b.sumA * b.loss) / b.n; // without load
  b.sumV = b.sumA = b.n = 0;
  if (!b.start || rest > b.start) b.start = rest; // it is being charged, or the first one
  const bool down = rest <= b.last + batteryDrop / 4.0f;
  b.last = rest;
  if (b.window && down && b.start - rest >= batteryDrop) leaveFlag(LIKELY_BATTERY, true);
}

static void watchPower() { // from the loop, while they are on
  static MeterTotal before;
  static uint32_t at = 0;
  static uint8_t noVolts = 0;
  if (!meter.at || !stripsOn() || shared.powerSettles) { before = meterTotal(); at = millis(); noVolts = 0; return; }
  if (millis() - at < 500) return;
  at = millis();
  const MeterTotal now = meterTotal();
  const float volts = milliVoltsBetween(before, now), mA = milliAmpsBetween(before, now);
  before = now;
  if (volts < 0) return;
  noVolts = volts < NEARLY_NONE ? min(noVolts + 1, 9) : 0;
  leaveFlag(NO_VOLTAGE, noVolts >= 2);
  if (noVolts || calibrating()) return;
  lookForBattery(volts, mA);
}
