#pragma once
// On and off, as the owner wants it. Count LEDs, the self-check and the calibration light the strips whatever that is, so then it counts for afterwards.

static bool lightsOn() { return toolOn() ? toolLeavesOn() : calibrating() ? calibrationLeavesOn() : bri > 0; } // for the page and the log

// Everything dark on purpose: the branches at 0%, no bulb lit, and nothing else wants the lights. power_switch.h then cuts the power as for Off (Aharon, Jan 1)
static bool lightsDark() {
  return !shared.level && !(shared.bulbs && shared.night > 0) && !toolOn() && !calibrating()
      && !shared.flash.running() && !shared.askDelay.running() && !shared.showNight.running() && !shared.alarm.running();
}

static void wantLights(bool on) { // from apply.h
  if (toolOn()) return toolLeaves(on);
  calibrationLeaves(on);
  turnLights(on);
}
