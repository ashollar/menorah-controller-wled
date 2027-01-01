#pragma once
// Everything the parts share. This is how they work together: a part never calls another one to ask or tell it something,
// it reads and writes here. What only one part needs stays in that part's own file.
// Every value has one owner, the only part that changes it. Most belong to apply.h: they are what the owner of the menorah set, and only a request changes them.
// The others are at the top of nano-flash/menorah-tests/rules.py, that checks it before every build. settings.h loads them all at the start.

enum NightMode : uint8_t { BY_HAND, AT_SUNSET, EVERY_24H, BY_DATE };
constexpr int16_t NO_ZONE = 32000;
constexpr uint16_t LIGHT_AT[3] = {17 * 60 + 30, 16 * 60, 18 * 60 + 15}; // to start with
enum Saving : uint8_t { NO_SAVING, ECO }; // ECO = power save is on, whatever its schedule is

// Power save: what the lights do in one part of the day. at = when it begins, minutes after midnight, only for the clock times
struct SaveRow {
  bool on; uint8_t level; bool bulbs; uint16_t at;
  SaveRow(bool on = true, uint8_t level = 5, bool bulbs = true, uint16_t at = 0) : on(on), level(level), bulbs(bulbs), at(at) {} // the chip's compiler is an older one, it needs this
};
enum DayPart : uint8_t { ROW_DAY, ROW_NIGHT, ROW_LATE, DAY_PARTS };
constexpr uint8_t MOST_TIMES = 6;
struct Schedule {
  bool    timed = false;              // by clock times, not by day and night
  uint8_t nightHours = 5;             // Night lasts this long after nightfall, then it is Late night
  SaveRow part[DAY_PARTS] = {{false, 5, true, 0}, {}, {}};
  uint8_t times = 3;
  SaveRow time[MOST_TIMES] = {{false, 5, true, 6 * 60}, {true, 5, true, 17 * 60}, {true, 2, true, 22 * 60}}; // in order
};

// The battery it runs on. Only for telling how long it lasts, nothing turns off by it yet
enum Chemistry : uint8_t { LIFEPO4, LITHIUM_ION, LEAD_ACID, CHEMISTRIES };
struct Battery {
  bool     used = false;              // false = a power supply
  uint8_t  chemistry = LIFEPO4;
  uint16_t capacity = 0;              // in tenths of an amp hour. 0 = not known
  uint8_t  protection = 1;            // 0 low, 1 medium, 2 high: how much stays in it. 3 custom: keep, set by the owner (Aharon, Jan 1)
  uint8_t  keep = 0;                  // custom: percent that stays in it, KEEP_LEAST to KEEP_MOST
};

// the customer's Wi-Fi. The page shows these, see js/home_wifi.js
enum HomeWifi : uint8_t { HOME_NONE, HOME_JOINING, HOME_ON, HOME_AWAY, HOME_WRONG_PASSWORD, HOME_NOT_FOUND, HOME_FAILED };

// What is wrong with the current
enum AnomalyKind : uint8_t { ALL_NORMAL, BRANCH_GONE, BRANCH_DAMAGED, BULB_DEAD, OVERCURRENT, SOMETHING_OFF, BRANCH_NO_DATA };
// More about it, one bit each. NO_ = nearly zero while the lights are on. LIKELY_BATTERY is no problem, only a hint
enum PowerFlag : uint16_t { NO_CURRENT = 1, NO_VOLTAGE = 2, LIKELY_BATTERY = 4, HARD_SHORT = 8, WRONG_VOLTAGE = 16, // 32 was used until 0.5.1
  NOBODY_THERE = 64,  // the last calibration: no branch took any current
  STUCK_ON = 128 };   // current flows although the MOSFET is off

enum PowerState : uint8_t { STRIPS_OFF, STRIPS_CHECK, STRIPS_RISE, STRIPS_ON }; // the strips' power, see power_switch.h

// What branch_watch.h found out about the branches. One bit for each section
struct Branches {
  uint16_t gone = 0;
  uint16_t damaged = 0;               // which of those have tripped their own fuse
  uint16_t leaks = 0;                 // one that takes too much, and doesn't follow its picture
  uint16_t deadBulbs = 0;
  uint16_t taken = 0;                 // of the ones that are gone: came off while it was lit, not by a short. For the alarm
  uint16_t noData = 0;                // of the ones that are gone: it still takes what its dark LEDs take, so it has power but doesn't answer. Its first LED or data wire is broken
  bool     strange = false;           // something is off that no test explained
  bool     leakAll = false;           // much more than it should for a long time, and no branch is it: a leak across the wires, like water in a plug (E208)
};

struct Until { // on for some time, then off by itself
  uint32_t end = 0;
  bool on = false;
  void start(uint32_t ms) { end = millis() + ms; on = true; }
  bool running() { if (on && (int32_t)(millis() - end) >= 0) on = false; return on; }
};

constexpr uint32_t START_A = 0xFFB400, START_B = 0x8C00FF; // the first two colors of a new menorah: yellow on purple. On purpose no country's or party's colors

// An error that someone has seen on the page, see errors.h. at = when it was last there, ms
struct Seen { uint16_t code = 0, detail = 0; uint32_t at = 0; };
constexpr int MOST_SEEN = 12;

struct Look { // an effect, how it was set, and its theme
  uint8_t  effect = 18, speed = 128, intensity = 128;
  uint8_t  size = 2;                  // of the theme, 2-6
  uint32_t color[6] = {START_A, START_B};
  bool     smooth = false;
};

struct Shared {
  // the night and the lights. On and off is WLED's own "bri", the effect with its speed and intensity is in WLED's segment
  uint8_t  night = 1;                 // 0-8
  uint8_t  level = 5;                 // branch brightness, 0-5 = 0-100%. The bulbs are never dimmed by it
  bool     bulbs = true;              // tonight's bulbs are lit. Power save can turn them off
  Until    showNight;                 // a test strip has no bulbs, so it shows the night on its first LEDs for a moment

  // when the night moves on by itself, and saving power
  uint8_t  nightMode = AT_SUNSET;
  uint8_t  delay = 0;                 // 0-8. At sunset: how many sunsets to skip. Every 24 hours: hours more, the first time
  uint32_t timerSince = 0;            // ms. When this round of 24 hours started
  uint32_t nextNightAt = 0;           // from before a power loss: the time of the next night. 0 = not known, or done
  uint16_t lightAt[3] = {LIGHT_AT[0], LIGHT_AT[1], LIGHT_AT[2]}; // by date: when a candle is lit, minutes after midnight. Most evenings, Friday, Saturday night
  int16_t  zone = NO_ZONE;            // by date: minutes ahead of UTC here in December
  Until    askDelay;                  // the box is asking for the delay: the bulbs flash it
  Until    flash;                     // all the lights flash 5 times: a hard reset from the box
  uint8_t  saving = NO_SAVING;
  Schedule schedule;                  // for power save, see saving.h
  uint8_t  levelBefore = 5;           // the brightness from before power save was turned on
  uint32_t nightfallAt = 0;           // the time of the last sunset, for after a power loss. 0 = not known
  Battery  battery;
  bool     dark = false;              // it is night outside, says the sensor
  uint16_t sunLevel = 0;              // below this much UV it is night. 0 = not set
  uint16_t shunt = 20;                // the resistor on the power meter, in tenths of a milliohm

  // the theme. Its first two colors are WLED's own color 1 and 2 (A and B)
  uint32_t moreColors[4] = {};        // colors 3-6
  uint8_t  themeSize = 2;             // 2-6
  bool     themeSmooth = false;       // blend from color to color, or clean bands

  // effects
  uint8_t  mine[MAX_MINE];            // My effects, what S3 and S4 step through
  uint8_t  mineCount = 0;
  uint8_t  demo = 0;                  // demo: which effect of this round is on, from 1. 0 = no demo
  bool     favorites = false;         // that demo is the one of My effects: in their own order, in the owner's colors
  Look     before;                    // what was on before the demo, for when it is stopped

  // the menorah and its wiring, set on the Advanced page
  uint8_t  size = 0;                  // 0 = 10 ft, 1 = 6 ft, 2 = one branch on the bench
  bool     sizeSwitch = false;        // the switch in the box decides the size
  int8_t   spareSwitch = -1;          // the second DIP switch, kept for later (Aharon, Jan 1): -1 = no pin, 0 = open, 1 = closed. Nothing uses it yet
  Shape    shape = PRESETS[0];        // change it with useShape(), so the model follows
  Model    model = modelOf(PRESETS[0]); // the sections and their LED counts, worked out from the shape
  Adjust   adjust[SECTIONS];          // calibration of each section
  int8_t   pins[PARTS];
  // The strips. These are WLED's own LED settings, read back from it after every change
  uint8_t  order = 0;                 // color order, WLED's numbers
  int8_t   stripType = 0;             // which of STRIPS, -1 = something else was picked in WLED's own settings
  uint8_t  white = 0;                 // strips with a white LED: 0 = off, 1 = on top of the colors, 2 = instead of mixing white. WLED's numbers
  uint8_t  skip = 0;                  // LEDs at the start of every line that stay dark
  uint16_t limit = LINE_MILLIAMPS;    // mA for each line
  uint16_t badLines = 0;              // sections whose data line could not start, one bit each
  volatile bool oneStrip = true;      // on the bench: one strip that isn't a whole menorah
  volatile bool bulbFirst = false;    // that strip starts with a bulb

  // set on the page: the owner can lock these. A hard reset, also the one on the box, takes both off
  volatile bool lockRemotes = false;  // remotes only show in the log
  bool     lockBox = false;           // the buttons on the box do nothing, except the hard reset

  // the current, from branch_watch.h. To react once to each event: remember anomalyCount, and look when it is another number
  int8_t   anomaly = 0;               // 0 = normal, 1-9 = that branch, from right to left, the shamash is 5. -1 = something is off, or more than one
  AnomalyKind anomalyKind = ALL_NORMAL; // what is wrong with it
  uint32_t anomalyCount = 0;
  uint16_t flags = 0;                 // PowerFlag
  Branches branches;

  // what is wrong, see errors.h
  bool     boxFlashes = false;        // bad enough that the box shows it, buttons.h. Set by errors.h
  Seen     seen[MOST_SEEN];           // the errors that someone pressed "Got it" for
  uint8_t  seenCount = 0;
  uint16_t hotPlug = 0;               // branches that were plugged in while the menorah was on, one bit for each section. Until someone has seen it
  uint32_t resetMark = 0;            // new after each hard reset, so a phone that kept Advanced open knows to lock it again (page/js/factory_code.js, rk in the poll)
  bool     clockWasSet = false;       // the clock chip was set once, see clock.h. Before that, not knowing the time doesn't mean that its battery is empty

  // power_switch.h: the strips' power and data
  bool     powerSwitch = false;       // there is a MOSFET. Without one the strips always have power
  PowerState strips = STRIPS_OFF;
  uint32_t stripsSince = 0;           // ms. When that began

  // overcurrent.h: the hardware cut the strips' power, or it is just back. Nothing may judge the current or the voltage then
  bool     powerCut = false;          // the strips' power is held off, and the data too
  bool     powerSettles = false;      // from the trip until it is sure that all is well again. After a hard short that is never
  Until    freshTrip;                 // it is just over. A branch that is gone now has tripped its own fuse

  // the full self-check, self_check.h
  char     checkedVersion[24] = "";   // the firmware version that did it by itself at the first start. Empty = never set up yet, "older" = updated from a version without it
  uint8_t  checkTries = 0;            // how often this version started it and didn't finish

  // the vandal alarm, alarm.h
  bool     alarmOn = false;           // the owner wants it
  Until    alarm;                     // it goes off now

  volatile HomeWifi homeWifi = HOME_NONE; // home_wifi.h keeps it. The name and password are WLED's own settings

  // starting up and saving
  uint8_t  effect = 18;               // from before a power loss
  uint32_t savedColor[6] = {START_A, START_B};
  bool     started = false;           // the first pass of the loop is done
  bool     laidOut = false;           // the data lines were checked after the start
  volatile bool updating = false;     // new firmware is coming in: leave everything alone
  volatile bool rebuild = false;      // the LED map has to be made again
  uint32_t saveAt = 0;                // 0 = nothing to save. Only saveSoon() in requests.h sets it

  Shared() { memcpy(pins, FACTORY_PINS, sizeof(pins)); }
};
static Shared shared;

static bool stripsOn() { return shared.strips == STRIPS_ON; } // they have power, and the data runs

static void useShape(const Shape& shape) { shared.shape = shape; shared.model = modelOf(shape); }
