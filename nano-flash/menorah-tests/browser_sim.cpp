// The real firmware in the browser, for the online page (Aharon, Jan 1): the same menorah.cpp the board runs, on the made-up menorah of current.cpp,
// with its power meter, MOSFET and faults. Built to WebAssembly by the homepage bot, see usermods/menorah/sim/README.md. Nothing here decides anything: the firmware does.
// It can also be built for the computer, to try it: g++ -std=gnu++17 -O1 -I. browser_sim.cpp -o /tmp/bsim && /tmp/bsim
#define main main_of_current
#include "current.cpp"
#undef main
#include <sstream>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define SIM_API extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define SIM_API extern "C"
#endif

// what feeds the menorah: a 12 V supply, or a battery that runs down. Volts are what the meter sees, after the wires
struct Source { bool battery = false; double supply = 12.0, ah = 100, left = 1, ohms = 0.03; double mA = 0; } source;
static double restVolts() { // a 12 V lead-acid battery: 12.7 V full, 11.8 V empty, and under that it falls fast
  const double s = source.left;
  return s > .1 ? 11.8 + .9 * (s - .1) / .9 : 10.5 + 1.3 * s / .1;
}
static double voltsNow() { return (source.battery ? restVolts() : source.supply) - source.mA / 1000 * source.ohms; }
static void feedMeter() { Wire.volts = (int)lround(max(0.0, voltsNow()) * 1000 / 1.25); } // the chip's steps are 1.25 mV

static std::string OUT;
static int started = 0;
static int8_t sizePin = -1;

static void build(int size, bool rgbw) { // the data lines as the made-up menorah has them, before the firmware makes its own
  shared.size = size; useShape(PRESETS[size]);
  busConfigs.clear();
  uint8_t pin[5] = {5, 255, 255, 255, 255};
  unsigned at = 0;
  const Model M = modelOf(PRESETS[size]);
  for (auto& q : M.s) if (q.count) { busConfigs.emplace_back(rgbw ? 30 : 22, pin, at, q.count + q.bulb); at += q.count + q.bulb; }
  strip.finalizeInit();
  for (auto& b : BUSES) { b.c.maMax = LINE_MILLIAMPS; b.c.ma = rgbw ? 55 : 255; }
}

// start: size 0 = 10 ft, 1 = 6 ft. rgbw = strips with a white LED. seed = how this made-up menorah differs from another
SIM_API void sim_start(int size, int rgbw, int seed) {
  if (started++) return;
  dice.seed(seed);
  for (auto& r : TRUE_) { const double f = .94 + .12 * rnd(); for (int q = 0; q < 3; q++) r[q] = (q == 2 ? 5.5 : q == 1 ? 6.3 : 7) * f * (.98 + .04 * rnd()); r[3] = 9 * f; r[4] = 25 * f; }
  build(size, rgbw);
  Wire.meterOn = true; Wire.uvOn = true; Wire.uv = 0; Wire.light = 20; Wire.at = 0x68;
  feedMeter();
  sizePin = FACTORY_PINS[PIN_SIZE_SWITCH];
  PINLOW[sizePin] = size == 1;
  strlcpy(shared.checkedVersion, MENORAH_VERSION, 24); // the full self-check takes minutes: it runs from the Advanced page
  AIR = {{"Home Wi-Fi", "Shalom-1234"}};
  menorah.setup();
  run(.05);
}

// moves the made-up time on. Battery: what was taken in that time comes off
SIM_API void sim_run(double seconds) {
  for (double left = seconds; left > 0; left -= .05) {
    if (shown.size() != strip.s.px.size()) shown.assign(strip.s.px.size(), 0); // another size: the made-up menorah is built again
    run(min(.05, left));
    const double mA = (int16_t)Wire.shunt * 1.25; // what really flows: current.cpp writes the chip's steps for its 2 milliohm resistor
    source.mA = max(0.0, mA);
    if (source.battery) source.left = max(0.0, source.left - source.mA / 1000 * min(.05, left) / 3600 / source.ah);
    feedMeter();
  }
}

// a request from the page, as if over Wi-Fi. query and body are name=value&...
static std::string unescape(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '+') o += ' ';
    else if (s[i] == '%' && i + 2 < s.size()) { o += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
    else o += s[i];
  }
  return o;
}
static void takeArgs(const std::string& text, std::map<std::string, std::string>& to) {
  std::stringstream s(text);
  std::string kv;
  while (std::getline(s, kv, '&')) { if (kv.empty()) continue; const size_t e = kv.find('='); to[unescape(kv.substr(0, e))] = e == std::string::npos ? "" : unescape(kv.substr(e + 1)); }
}
// the answer: status, a tab, the content type, a tab, the body
SIM_API const char* sim_request(const char* method, const char* path, const char* body) {
  std::string p = path;
  AsyncWebServerRequest r;
  const size_t q = p.find('?');
  if (q != std::string::npos) { takeArgs(p.substr(q + 1), r.a); p = p.substr(0, q); }
  takeArgs(body ? body : "", r.a);
  const std::string key = (std::string(method) == "POST" ? "POST " : "") + p;
  if (!server.m.count(key)) { OUT = "404\ttext/plain\tnot in the simulation"; return OUT.c_str(); }
  r.r = {200, "text/plain", "", {}};
  server.m.at(key)(&r);
  run(.01);
  OUT = std::to_string(r.r.code ? r.r.code : 200) + "\t" + r.r.type + "\t" + r.r.body;
  return OUT.c_str();
}

// the made-up hardware. k = a branch as the firmware counts them (section 0-9), or -1
SIM_API void sim_set(const char* what, int k, double v) {
  const std::string w = what;
  const bool ok = k >= 0 && k < SECTIONS;
  if (w == "battery") source.battery = v > 0;
  else if (w == "ah") source.ah = max(1.0, v);
  else if (w == "charge") source.left = constrain(v, 0.0, 1.0);
  else if (w == "supply") source.supply = constrain(v, 0.0, 30.0);
  else if (w == "ohms") source.ohms = max(0.0, v);
  else if (w == "box") own = max(0.0, v);
  else if (w == "idle") each = max(0.0, v);
  else if (w == "led") { for (auto& r : TRUE_) { const double f = v / 18.8; r[0] = 7 * f; r[1] = 6.3 * f; r[2] = 5.5 * f; r[3] = 9 * f; } } // mA of one LED in full white
  else if (w == "gone" && ok) gone[k] = v > 0;
  else if (w == "nodata" && ok) noData[k] = v > 0;
  else if (w == "deadbulb" && ok) deadBulb[k] = v > 0;
  else if (w == "fuse" && ok) { extra = 3000; run(.03); extra = 0; gone[k] = true; } // a short in that branch for a moment, then its own fuse is open
  else if (w == "leak") soft = v > 0 ? 3200 : 0;
  else if (w == "short") shorted = v > 0;
  else if (w == "stuck") leaky = v > 0 ? 1500 : 0; // the MOSFET lets current through while it is off
  else if (w == "meter" || w == "clock" || w == "uv") {
    if (w == "meter") Wire.meterOn = v > 0; else if (w == "clock") Wire.at = v > 0 ? 0x68 : 0; else Wire.uvOn = v > 0;
    leaveLookAgain(); // the firmware looks for its chips again, as after a loose wire
  }
  else if (w == "sun") { Wire.uv = v > 0 ? 850 : 0; Wire.light = v > 0 ? 1500 : 20; }
  else if (w == "dip1" || w == "dip2") PINLOW[FACTORY_PINS[w == "dip1" ? PIN_SIZE_SWITCH : PIN_SPARE_SWITCH]] = v > 0; // read at the next start
}

// the plug out and in again: what is saved stays, everything else starts over, like powerLoss() in inputs.cpp
SIM_API void sim_restart() {
  JsonObject cfg;
  menorah.addToConfig(cfg);
  cfgHas = true;
  shared = Shared();
  stepsIn = stepsOut = 0;
  MS += 1000;
  menorah.readFromConfig(cfg);
  leaveLookAgain();
  readSizeSwitchAgain();
  Wire.shunt = (int)lround(own / 1.25); Wire.latched = false; // the power was out: only the box takes current, and the chip starts over
  menorah.setup();
  sim_run(.05);
}

// what the made-up hardware is doing now, for the Simulate menu
SIM_API const char* sim_state() {
  char t[400];
  int goneBits = 0, noDataBits = 0, deadBits = 0;
  for (int k = 0; k < SECTIONS; k++) { goneBits |= gone[k] << k; noDataBits |= noData[k] << k; deadBits |= deadBulb[k] << k; }
  snprintf(t, sizeof t, "{\"v\":%.2f,\"ma\":%.0f,\"battery\":%d,\"ah\":%.0f,\"left\":%.4f,\"supply\":%.2f,\"on\":%d,\"tripped\":%d,\"gone\":%d,\"nodata\":%d,\"deadbulb\":%d,\"leak\":%d,\"short\":%d,\"stuck\":%d,\"meter\":%d,\"clock\":%d,\"uv\":%d,\"sun\":%d,\"dip1\":%d,\"dip2\":%d,\"ms\":%u}",
    voltsNow(), source.mA, source.battery, source.ah, source.left, source.supply, (int)PINOUT[1], (int)Wire.latched, goneBits, noDataBits, deadBits, soft > 0, shorted, leaky > 0,
    Wire.meterOn, Wire.at != 0, Wire.uvOn, Wire.uv > 0, (int)PINLOW[FACTORY_PINS[PIN_SIZE_SWITCH]], (int)PINLOW[FACTORY_PINS[PIN_SPARE_SWITCH]], (unsigned)MS);
  OUT = t;
  return OUT.c_str();
}

// the branches this menorah has: section as the firmware counts them, and its place as people count them (from the right, the shamash is 5)
SIM_API const char* sim_branches() {
  OUT = "[";
  for (int k = 0; k < SECTIONS; k++) if (lineFor(k) >= 0) OUT += (OUT.size() > 1 ? "," : "") + std::string("[") + std::to_string(k) + "," + std::to_string(placeOf(k)) + "," + std::to_string(canGo(k)) + "]";
  OUT += "]";
  return OUT.c_str();
}

#ifndef __EMSCRIPTEN__
int main() { // a quick look on the computer
  sim_start(0, 0, 7);
  sim_run(8);
  puts(sim_request("GET", "/menorah", ""));
  puts(sim_state());
  sim_set("gone", 3, 1); sim_run(8);
  printf("one branch off: an=%d\n", shared.anomaly);
  puts(sim_branches());
  sim_set("gone", 3, 0); sim_set("dip1", -1, 1); sim_restart(); sim_run(10);
  printf("6 ft after a restart: %d %s strips %d flags %d pin %d bri %d\n", shared.size, sim_branches(), shared.strips, shared.flags, powerPin, bri);
  puts(sim_state());
  sim_set("battery", -1, 1); sim_set("ah", -1, 20); sim_run(5);
  puts(sim_state());
}
#endif
