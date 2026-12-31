#pragma once
// Where every input leaves what it wants: the remote, the page, the box buttons, the sunset sensor and the timer.
// An input does nothing by itself. The loop carries everything out in one place, apply.h, so two inputs never fight over a value.

/*
 * leave(NEXT_NIGHT)   one step, like a button press. For anything that has buttons
 * change              values, like the page sends them. Only the ones that are set
 * Both can be left from any task.
 */
enum Step : uint8_t { TURN_ON, TURN_OFF, BRIGHTER, DIMMER, NEXT_NIGHT, EFFECT_BACK, EFFECT_NEXT, FASTER, SLOWER, INTENSITY, COLOR_A, COLOR_B,
  DIMMER_ROUND, NIGHT_BY_HAND, NIGHT_AT_SUNSET, NIGHT_EVERY_24H, NEXT_DELAY, SAVING_OFF, SAVING_ECO, SAVING_DIMMER, HARD_RESET, // the box
  NEXT_IN_DEMO,
  // these happen by themselves, so they are never skipped. STARTS_DARK = it was already dark when the plug went in
  NIGHT_PASSED, SUNSET, SUNRISE, STARTS_DARK, CANDLE_TIME, DATE_SAYS };
static bool byItself(int step) { return step >= NIGHT_PASSED; }

static portMUX_TYPE requestLock = portMUX_INITIALIZER_UNLOCKED;
enum Who : uint8_t { BY_ITSELF, BY_REMOTE, BY_BOX }; // only for the log
struct Asked { uint8_t step; Who who; uint8_t id[3]; }; // id = the end of the remote's address
static Asked steps[8];             // the loop has not carried these out yet
static Asked asked;                // the one it carries out now
static uint8_t stepsIn = 0, stepsOut = 0;

static void leave(Step step, Who who = BY_ITSELF, const uint8_t* id = nullptr) {
  portENTER_CRITICAL(&requestLock);
  if ((uint8_t)(stepsIn - stepsOut) < 8) steps[stepsIn++ & 7] = {step, who, {id ? id[0] : (uint8_t)0, id ? id[1] : (uint8_t)0, id ? id[2] : (uint8_t)0}};
  portEXIT_CRITICAL(&requestLock);
}

static int nextStep() { // -1 = none
  int step = -1;
  portENTER_CRITICAL(&requestLock);
  if (stepsIn != stepsOut) { asked = steps[stepsOut++ & 7]; step = asked.step; }
  portEXIT_CRITICAL(&requestLock);
  return step;
}

// Paired remotes, by the last 3 bytes of their address, the way the log shows them. None = every remote works.
constexpr uint8_t MAX_PAIRED = 4;
struct Paired {
  uint8_t count = 0, id[MAX_PAIRED][3];
  bool has(const uint8_t* end) const { for (int i = 0; i < count; i++) if (!memcmp(id[i], end, 3)) return true; return false; }
  bool add(const uint8_t* end) { if (count >= MAX_PAIRED || has(end)) return false; memcpy(id[count++], end, 3); return true; }
};

struct Change {
  int8_t   on = -1, level = -1, night = -1, smooth = -1; // -1 = leave it as it is
  int8_t   nightMode = -1, delay = -1, saving = -1, lockRemotes = -1, lockBox = -1;
  int32_t  sunLevel = -1;
  int32_t  shunt = -1;
  bool     hasLightAt = false;
  uint16_t lightAt[3];
  int8_t   demo = -1;
  bool     favorites = false;         // with demo = 1
  int16_t  effect = -1, speed = -1, intensity = -1;
  uint8_t  mineCount = 0, mine[MAX_MINE];
  uint8_t  colorCount = 0;
  uint32_t color[6];
  int8_t   pairing = -1;
  bool     hasPaired = false;
  Paired   paired;
  bool     bySwitch = false;          // the size comes from the switch in the box
  int8_t   size = -1, order = -1, strip = -1, white = -1, skip = -1;
  int32_t  limit = -1;
  bool     hasShape = false;
  Shape    shape;
  bool     hasAdjust = false, hasPins = false, reset = false;
  Adjust   adjust[SECTIONS];
  int8_t   pins[PARTS];
  int8_t   wifi = -1;                 // 1 = join this one, 0 = forget it
  char     wifiName[33] = "", wifiPass[65] = "";
};
static std::atomic<uint32_t> phoneTime{0}; // from the phone's clock, for clock.h. 0 = nothing new
static std::atomic<int> phoneZone{NO_ZONE};      // minutes ahead of UTC in December, also from the phone
static Change change;
static volatile bool changeWaiting = false;

static bool nextChange(Change& c) {
  if (!changeWaiting) return false;
  portENTER_CRITICAL(&requestLock);
  c = change;
  change = Change();
  changeWaiting = false;
  portEXIT_CRITICAL(&requestLock);
  return true;
}
