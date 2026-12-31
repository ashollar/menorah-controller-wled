#pragma once
// On and off, as the owner wants it. Count LEDs, the self-check and the calibration light the strips whatever that is, so then it counts for afterwards.

static bool lightsOn() { return toolOn() ? toolLeavesOn() : calibrating() ? calibrationLeavesOn() : bri > 0; } // for the page and the log

static void wantLights(bool on) { // from apply.h
  if (toolOn()) return toolLeaves(on);
  calibrationLeaves(on);
  turnLights(on);
}
