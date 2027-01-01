#pragma once
// Input: the two DIP switches in the box. The first is the size: open = 10 ft, closed (to ground) = 6 ft. The second is spare, for later (Aharon, Jan 1).

/*
 * It is read once at every start, again when its pin is changed on the Advanced page, and after a hard reset. Flipping it while the menorah is on does nothing until the next start,
 * because another size clears the calibration: a loose contact must not do that.
 * While it has a pin, the switch decides and the page can't change the size. No switch connected reads as open, 10 ft. Pin "Not used" = the page decides.
 * The spare switch is read at the same moments, into shared.spareSwitch. Together they make four modes: size (bit 0) and spare (bit 1). The two with the spare closed do
 * the same as the two without it, until someone decides what they are for.
 */
static bool switchAgain = false, spareAgain = false; // a hard reset reads them again
static void readSizeSwitchAgain() { switchAgain = spareAgain = true; }
static bool closedNow(int8_t pin) { int closed = 0; for (int i = 0; i < 9; i++) { delay(1); closed += digitalRead(pin) == LOW; } return closed > 4; }
static void runSpareSwitch() {
  static int8_t pin = -1;
  const int8_t before = pin;
  if (!havePin(pin, shared.pins[PIN_SPARE_SWITCH], false)) { shared.spareSwitch = -1; return; }
  if (pin == before && !spareAgain) return;
  spareAgain = false;
  shared.spareSwitch = closedNow(pin);
  leaveLog("switches", "spare DIP switch, pin %d: %s. Nothing uses it yet", pin, shared.spareSwitch ? "closed" : "open");
}
static void runSizeSwitch() {
  static int8_t pin = -1;
  const int8_t before = pin;
  const bool have = havePin(pin, shared.pins[PIN_SIZE_SWITCH], false);
  if (pin != before) spareAgain = true; // read at the same moments
  runSpareSwitch();
  if (!have || shared.size == ONE_BRANCH) { shared.sizeSwitch = false; return; }
  shared.sizeSwitch = true;
  if (pin == before && !switchAgain) return;
  switchAgain = false;
  const int8_t size = closedNow(pin) ? 1 : 0;
  leaveLog("switches", "size DIP switch, pin %d: %s = %s%s", pin, size ? "closed" : "open", size ? "6 ft" : "10 ft", size == shared.size ? ", as it was" : ", ANOTHER SIZE: that clears the calibration");
  if (size == shared.size) return;
  Change c;
  c.size = size;
  c.bySwitch = true;
  leaveChange(c);
}
