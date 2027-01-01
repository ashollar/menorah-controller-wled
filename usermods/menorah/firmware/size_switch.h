#pragma once
// Input: the size switch in the box, one DIP switch. Open = 10 ft, closed (to ground) = 6 ft.

/*
 * It is read once at every start, again when its pin is changed on the Advanced page, and after a hard reset. Flipping it while the menorah is on does nothing until the next start,
 * because another size clears the calibration: a loose contact must not do that.
 * While it has a pin, the switch decides and the page can't change the size. No switch connected reads as open, 10 ft. Pin "Not used" = the page decides.
 */
static bool switchAgain = false; // a hard reset reads it again
static void readSizeSwitchAgain() { switchAgain = true; }
static void runSizeSwitch() {
  static int8_t pin = -1;
  const int8_t before = pin;
  if (!havePin(pin, shared.pins[PIN_SIZE_SWITCH], false) || shared.size == ONE_BRANCH) { shared.sizeSwitch = false; return; }
  shared.sizeSwitch = true;
  if (pin == before && !switchAgain) return;
  switchAgain = false;
  int closed = 0;
  for (int i = 0; i < 9; i++) { delay(1); closed += digitalRead(pin) == LOW; }
  const int8_t size = closed > 4 ? 1 : 0;
  if (size == shared.size) return;
  Change c;
  c.size = size;
  c.bySwitch = true;
  leaveChange(c);
}
