#pragma once
// Input: the current. For every frame it works out what the lights should take, reads what they do take, and leaves both as a request. It decides nothing, branch_watch.h does.

/*
 * Should: the pixels just before they go out, times the table of current_calibration.h. The same corrections as WLED: for the eye, for the white LED, and its power limiter.
 * Does: the average of all readings since the frame before, power_meter.h. The meter runs by itself, so nothing here waits for it.
 * The meter is late: the data takes 5 ms to get to the LEDs, then it averages over 9 ms, and it is read every 10. So what came in since the frame before belongs to the one
 * that was lit then, and partly to the one before that. meterLag = how late, in ms. The prediction is the mix of those one or two frames.
 * Nothing is left while there is no table, no meter, or the lights are off.
 */
static Tune meterLag = {0, 60, 15}; // ms

struct Predicted { float part[SECTIONS], bulb[SECTIONS], total, probe; uint32_t at; }; // mA: what each section takes on top of idle, and its bulb alone. at = when the frame went out
static Predicted framesBack[4];
static uint32_t framesSeen = 0;     // in a row
static CurrentReading lastReading;  // for the page

// What a section should take on top of idle, with the pixels as they are now
static float takesNow(int k, float* bulbAlone = nullptr) {
  const int line = lineFor(k);
  if (bulbAlone) *bulbAlone = 0;
  if (line < 0) return 0;
  const bool white = hasWhite();
  const unsigned leds = countOf(shared.model, line, shared.adjust);
  uint8_t ch[COLORS];
  unsigned i = lineFirst[line];
  uint32_t sum[COLORS] = {0}, highest = 0, bulb = 0;
  float mA = 0;
  if (bulbOf(shared.model, line, shared.adjust)) {
    channelsOf(RGBW32(255, 255, 255, 0), white, ch);
    const float full = ch[0] + ch[1] + ch[2] + ch[3];
    channelsOf(strip.getPixelColorNoMap(i++), white, ch);
    bulb = ch[0] + ch[1] + ch[2] + ch[3];
    highest = max(ch[0], max(ch[1], ch[2]));
    mA = bulb / full * currents.bulb[k];
  }
  const float itsBulb = mA;
  for (const unsigned end = i + leds; i < end; i++) {
    const uint32_t c = strip.getPixelColorNoMap(i);
    if (!c) continue;
    channelsOf(c, white, ch);
    for (int q = 0; q < COLORS; q++) sum[q] += ch[q];
    highest += max(ch[0], max(ch[1], ch[2]));
  }
  for (int q = 0; q < COLORS; q++) mA += sum[q] / (255.0f * leds) * currents.branch[k][q];
  const float dimmed = strip.getBrightness() / 255.0f * limiterOf(busOf(line), bulb + sum[0] + sum[1] + sum[2] + sum[3], highest, white);
  if (bulbAlone) *bulbAlone = itsBulb * dimmed;
  return mA * dimmed;
}
static bool canPredict() { return meterLive && stripsOn() && !shared.powerSettles && !shared.oneStrip && !shared.rebuild && currentsFit(); }

static float probeChange = 0; // branch_probe.h changed this frame by so many mA

static void predict(Predicted& p) {
  p.at = millis();
  p.probe = probeChange;
  p.total = 0;
  for (int k = 0; k < SECTIONS; k++) p.total += p.part[k] = takesNow(k, &p.bulb[k]);
}

static void leaveAlert() { // from the loop, while the power is cut or just back: no pictures go out then. Asking the chip for its flag would clear it, so this is what overcurrent.h knows
  static uint32_t at = 0;
  if (!meterLive || !(shared.powerCut || shared.powerSettles) || millis() - at < 100) return;
  CurrentReading r;
  r.at = at = millis();
  r.live = meter.milliAmps;
  r.milliVolts = meter.milliVolts;
  r.alert = true;
  leaveReading(lastReading = r);
}

static void monitorFrame() { // right before the frame goes out
  static MeterTotal before;
  static float live = 0, volts = 0;
  if (!canPredict()) { framesSeen = 0; return; }
  if (framesSeen && millis() - framesBack[(framesSeen - 1) & 3].at > 200) framesSeen = 0; // there was a pause: the lights were off, or the calibration ran
  predict(framesBack[framesSeen & 3]);
  const MeterTotal now = meterTotal();
  if (!framesSeen) before = now;
  const float mA = milliAmpsBetween(before, now);
  if (mA >= 0) { live = mA; volts = milliVoltsBetween(before, now); before = now; }
  if (++framesSeen <= 4) return; // the first ones after a pause
  // the readings are from the time between the last two frames, but meterLag earlier. Every frame counts for as long as it was lit in that time
  CurrentReading r;
  const Predicted* f[4]; // the newest first
  for (int i = 0; i < 4; i++) f[i] = &framesBack[(framesSeen - 1 - i) & 3];
  const int32_t length = f[0]->at - f[1]->at;
  float share[4] = {0}, all = 0;
  for (int i = 1; i < 4; i++) { // in ms before the newest frame: this one was lit from "from" to "to", the readings are from meterLag + length to meterLag
    const int32_t from = f[0]->at - f[i]->at, to = f[0]->at - f[i - 1]->at;
    all += share[i] = max((int32_t)0, min(from, (int32_t)meterLag + length) - max(to, (int32_t)meterLag));
  }
  if (all <= 0) { share[1] = all = 1; }
  r.swing = max(f[1]->total, max(f[2]->total, f[3]->total)) - min(f[1]->total, min(f[2]->total, f[3]->total));
  for (int i = 1; i < 4; i++) r.probe += f[i]->probe * share[i] / all;
  r.predicted = currents.idle;
  for (int k = 0; k < SECTIONS; k++) {
    for (int i = 1; i < 4; i++) { r.part[k] += f[i]->part[k] * share[i] / all; r.bulb[k] += f[i]->bulb[k] * share[i] / all; }
    r.predicted += r.part[k];
  }
  r.frame = framesSeen;
  r.at = millis();
  r.live = live;
  r.milliVolts = volts;
  lastReading = r;
  leaveReading(r);
}
