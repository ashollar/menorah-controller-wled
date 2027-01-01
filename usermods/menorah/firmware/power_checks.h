#pragma once
// Input: is the power all right? Looks before the strips get power, right after, and while they run. It leaves flags (PowerFlag in shared.h), and power_switch.h asks it whether it may go on.

/*
 * Every time the lights go on, also at the start:
 * 1. The two wires: does the power meter answer? If it was there before and doesn't now, the wires are started over once. The app says that it is missing (E301) as long as meterLive is false. The lights go on anyway:
 *    a broken sensor must not leave a menorah dark.
 * 2. MOSFET still off: the voltage has to be between voltLeast and voltMost, or the strips get no power until it is (WRONG_VOLTAGE). Below NEARLY_NONE it isn't believed: the chip runs, so there is
 *    power, and only the wire to the meter is missing (NO_VOLTAGE). Current is looked at too: with the MOSFET off nobody should take more than the box.
 *    More than stuckMost over that, for 0.6 seconds, counted from half a second after it went off, and it is stuck on (STUCK_ON). The strips can't be turned off then. The same is looked at as long as the lights are off.
 * 3. MOSFET on, still dark: after inrushWait ms the capacitors are full. More than inrushMost over the idle current now is a short, even if it is too little for the alert. overcurrent.h takes over.
 * While they run: nearly no current for a second (NO_CURRENT: everything unplugged, or the MOSFET doesn't let anything through), nearly no voltage, and whether this looks like a battery.
 * And the voltage: outside voltLeast to voltMost for VOLT_WAIT ms in a row, and the strips are rated for 13.5 V at most, so the MOSFET goes off (WRONG_VOLTAGE, power_switch.h does it) and the checks of step 2
 * keep it off. They turn it on again only after the voltage was right for VOLT_HOLD ms, so a weak battery that drops under the load doesn't go on and off every few seconds.
 * The same range as at the start, and the wait lets a car's starter pass: a 12 V car runs at 13.5 to 14.8 V, and nothing in here is only for cars (Aharon, Dec 31).
 * A battery: at the start the voltage isn't the one of a 12 V supply, and later it goes down, slowly and only down. Counted without what the wires lose. It is only a hint for the page.
 * Without a meter everything just goes on.
 */
static Tune inrushMost = {100, 20000, 2500};   // mA over idle
static Tune voltLeast = {0, 12000, 9000};      // mV
static Tune voltMost = {12000, 30000, 15500};  // mV
static Tune batteryDrop = {20, 2000, 80};      // mV
static Tune stuckMost = {50, 5000, 200};       // mA over what the box takes
constexpr uint32_t VOLT_WAIT = 3000;           // ms the voltage has to be wrong while they are on. Guesses, not on the Advanced page yet
constexpr uint32_t VOLT_HOLD = 30000;          // ms it has to be right again after that, before they go on
constexpr float NEARLY_NONE = 2000;            // mV
constexpr uint32_t PART_OF_DROP = 600000;      // ms: averages of 10 minutes

struct TurnOn { MeterTotal from; uint32_t at = 0, asked = 0; float volts = 0, mA = 0; bool on = false, measured = false; }; // volts, mA = with the MOSFET still off
static TurnOn turnOn;
static uint32_t cutForVolts = 0, rightSince = 0; // when they went off for a wrong voltage while on, 0 = they didn't. And since when it is right again

// For the log: why the MOSFET doesn't go on yet. Once for each reason, not every time it looks again
static const char* waitSaid = nullptr;
static void waitsFor(const char* why, float mV, float mA) {
  if (why == waitSaid) return;
  waitSaid = why;
  if (why) leaveStep("power", "MOSFET WAITS: %s. %ld mV, %ld mA with it off", why, lroundf(mV), lroundf(mA));
}

static bool mayTurnOn() {
  TurnOn& c = turnOn;
  const uint32_t now = millis();
  if (!c.on) { c = TurnOn(); c.on = true; c.at = now; c.from = meterTotal(); }
  if (!meterLive) {
    if (currents.magic == CURRENTS_MAGIC && !c.asked) { c.asked = now; leaveLookAgain(); return false; } // there was one: the loop looks for them right after this
    c.on = false;
    return true;
  }
  const MeterTotal to = meterTotal();
  if (to.n - c.from.n < 3) { if (now - c.at < 300) return false; c.on = false; return true; } // it says nothing new
  c.volts = milliVoltsBetween(c.from, to);
  c.mA = milliAmpsBetween(c.from, to);
  c.from = to;
  c.at = now;
  const bool none = c.volts < NEARLY_NONE, wrong = !none && (c.volts < voltLeast || c.volts > voltMost);
  leaveFlag(NO_VOLTAGE, none);
  if (cutForVolts && !none) { // it went wrong while they were on: right for a while first. None = the meter's wire is gone, then nobody knows, as at the start
    if (wrong) rightSince = 0;
    else if (!rightSince) rightSince = max(1UL, (unsigned long)now);
    if (!rightSince || now - rightSince < VOLT_HOLD) { leaveFlag(WRONG_VOLTAGE, true); waitsFor(wrong ? "the voltage is wrong" : "the voltage went wrong while on, it has to be right for 30 seconds first", c.volts, c.mA); return false; }
  }
  cutForVolts = 0;
  leaveFlag(WRONG_VOLTAGE, wrong);
  if (wrong) { waitsFor("the voltage is outside the range", c.volts, c.mA); return false; } // and look again
  if (!none && shared.powerSwitch && c.mA > boxTakes + stuckMost && now - shared.stripsSince < 1500) { waitsFor("current flows with the MOSFET off, looking whether it is stuck on", c.volts, c.mA); return false; } // watchStuck() needs a moment to be sure
  waitSaid = nullptr;
  c.on = false;
  c.measured = !none && shared.powerSwitch;
  c.from = meterTotal();
  return true;
}

static bool roseWell() {
  TurnOn& c = turnOn;
  if (!meterLive || !shared.powerSwitch) return true;
  static MeterTotal before;
  static uint32_t since = 0;
  if (since != shared.stripsSince) { since = shared.stripsSince; before = meterTotal(); return false; } // only what comes in from now on, without the rush itself
  const MeterTotal now = meterTotal();
  if (now.n - before.n < 2) { if (millis() - shared.stripsSince <= 500) return false; leaveLog("power", "on, but the power meter said nothing after the MOSFET went on"); return true; } // no news: go on
  const float mA = milliAmpsBetween(before, now), most = (currentsFit() ? idleNow() : boxTakes + 1000.0f) + inrushMost;
  if (mA <= most) {
    if (c.measured) leaveStep("power", "on: %ld mV, %ld mA before the MOSFET. %lu ms after it, %ld mA dark (%ld is too much)", lroundf(c.volts), lroundf(c.mA), (unsigned long)(millis() - shared.stripsSince), lroundf(mA), lroundf(most));
    else leaveStep("power", "on. %lu ms after the MOSFET, %ld mA dark (%ld is too much)", (unsigned long)(millis() - shared.stripsSince), lroundf(mA), lroundf(most));
    return true;
  }
  leaveFault("power", "E103 TOO MUCH RIGHT AFTER THE MOSFET WENT ON: %ld mA dark, %ld is too much. Cut by the firmware, not by the meter's alert. %ld mV before", lroundf(mA), lroundf(most), lroundf(c.volts));
  leaveTooMuch();
  return false;
}

static void watchStuck() { // from the loop, while the MOSFET is off
  static MeterTotal from;
  static uint32_t since = 0;
  static bool off = false;
  static uint8_t times = 0; // 0.2 seconds each, three in a row
  if (!shared.powerSwitch || !meterLive) { off = false; leaveFlag(STUCK_ON, false); return; }
  if (shared.strips != STRIPS_OFF && shared.strips != STRIPS_CHECK) { off = false; return; } // while it is on nobody can tell, so what was known stays
  if (!off) { off = true; since = millis(); times = 0; }
  const MeterTotal now = meterTotal();
  if (millis() - since < 500) { from = now; return; }
  if (now.n - from.n < 20) return;
  const float mA = milliAmpsBetween(from, now);
  times = mA > boxTakes + stuckMost ? min(times + 1, 3) : 0;
  static bool told = false;
  if (times == 3 && !told) keepBlackBox("E106 current with the MOSFET off");
  if (times == 3 && !told) leaveFault("power", "E106 CURRENT FLOWS WITH THE MOSFET OFF: %ld mA for 0.6 seconds. The box takes %d, more than %d over that is too much", lroundf(mA), (int)boxTakes, (int)stuckMost);
  if (!times || times == 3) { told = times == 3; leaveFlag(STUCK_ON, times); }
  from = now;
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

// Too high a voltage is a danger to the board too, so it is watched while the strips' power is off as well (Off, everything dark, a cut): E101, severe, the box flashes.
// Too low is not: without the load it means little, so that one only counts on the way on and while lit (Aharon, Jan 1)
static void watchOverWhileOff() {
  static MeterTotal before;
  static uint32_t at = 0;
  static uint8_t over = 0;
  if (!meterLive || shared.strips != STRIPS_OFF) { before = meterTotal(); at = millis(); over = 0; return; }
  if (millis() - at < 500) return;
  at = millis();
  const MeterTotal now = meterTotal();
  const float volts = milliVoltsBetween(before, now);
  before = now;
  if (volts < 0) return;
  over = volts > voltMost ? min(over + 1, 9) : 0;
  if (over == 2) { keepBlackBox("E101 too high a voltage while off"); leaveFault("power", "E101 TOO HIGH A VOLTAGE WHILE OFF: %ld mV, for 1 s. At most %d mV. The strips stay without power", lroundf(volts), (int)voltMost); }
  leaveFlag(WRONG_VOLTAGE, over >= 2);
}

static void watchPower() { // from the loop, while they are on
  if (!meterLive) leaveFlag(WRONG_VOLTAGE, false); // nobody measures it
  if (meterLive && (offMode || (lightsDark() && shared.strips == STRIPS_OFF))) cutForVolts = 0; // nobody wants to turn anything on
  watchOverWhileOff();
  static MeterTotal before;
  static uint32_t at = 0, wrongSince = 0;
  static uint8_t noVolts = 0;
  if (!meterLive || !stripsOn() || shared.powerSettles) { before = meterTotal(); at = millis(); noVolts = 0; wrongSince = 0; return; }
  if (millis() - at < 500) return;
  at = millis();
  const MeterTotal now = meterTotal();
  const float volts = milliVoltsBetween(before, now), mA = milliAmpsBetween(before, now);
  before = now;
  if (volts < 0) return;
  noVolts = volts < NEARLY_NONE ? min(noVolts + 1, 9) : 0;
  leaveFlag(NO_VOLTAGE, noVolts >= 2);
  if (noVolts || (volts >= voltLeast && volts <= voltMost)) wrongSince = 0; // none is a missing wire, not a wrong voltage
  else if (!wrongSince) wrongSince = at;
  else if (at - wrongSince >= VOLT_WAIT) { keepBlackBox("E101 wrong voltage while on"); leaveFault("power", "E101 WRONG VOLTAGE WHILE ON: %ld mV at %ld mA, for %lu ms. Right is %d to %d mV. MOSFET off", lroundf(volts), lroundf(mA), (unsigned long)(at - wrongSince), (int)voltLeast, (int)voltMost); wrongSince = 0; cutForVolts = at; rightSince = 0; leaveFlag(WRONG_VOLTAGE, true); leaveVoltsWrong(); return; }
  if (noVolts || calibrating()) return;
  lookForBattery(volts, mA);
}
