#pragma once
// Every effect this firmware has, by its number on the homepage (page/effects.json)

struct Effect { uint8_t id; void (*run)(); const char* data; };
// id = the effect's number on the homepage
static const Effect EFFECTS[] = {
  {1, mode_bumper, _data_BUMPER}, {2, mode_bounce, _data_BOUNCE}, {5, mode_ball, _data_BALL},
  {7, mode_pendulum, _data_PENDULUM}, {8, mode_stack, _data_STACK}, {9, mode_solid, _data_SOLID},
  {10, mode_breathe, _data_BREATHE}, {11, mode_golden, _data_GOLDEN}, {14, mode_sides, _data_SIDES},
  {15, mode_aurora, _data_AURORA}, {18, mode_rise, _data_RISE}, {19, mode_count, _data_COUNT},
  {21, mode_charge, _data_CHARGE}, {24, mode_travel, _data_TRAVEL}, {25, mode_paint, _data_PAINT},
  {26, mode_twins, _data_TWINS}, {28, mode_spin, _data_SPIN}, {35, mode_comets, _data_COMETS},
  {39, mode_america, _data_AMERICA}, {41, mode_diamond, _data_DIAMOND}, {44, mode_flip, _data_FLIP},
  {45, mode_kaleido, _data_KALEIDO}, {47, mode_blobs, _data_BLOBS}, {48, mode_dreidel, _data_DREIDEL},
  {50, mode_orbit, _data_ORBIT}, {52, mode_tree, _data_TREE}, {56, mode_galaxy, _data_GALAXY},
  {58, mode_bubbles, _data_BUBBLES}, {59, mode_meteors, _data_METEORS}, {60, mode_fireworks, _data_FIREWORKS},
  {65, mode_rrays, _data_RRAYS}, {66, mode_lighthouse, _data_LIGHTHOUSE}, {68, mode_search, _data_SEARCH},
  {70, mode_volcano, _data_VOLCANO}, {71, mode_bonfire, _data_BONFIRE}, {72, mode_armfire, _data_ARMFIRE},
  {73, mode_lava, _data_LAVA}, {74, mode_embers, _data_EMBERS}, {77, mode_cfire, _data_CFIRE},
  {79, mode_crash, _data_CRASH}, {80, mode_falls, _data_FALLS}, {81, mode_fountain, _data_FOUNTAIN},
  {82, mode_drops, _data_DROPS}, {83, mode_deep, _data_DEEP}, {92, mode_jswirl, _data_JSWIRL},
  {95, mode_north, _data_NORTH}, {101, mode_rdiag, _data_RDIAG}, {103, mode_rpin, _data_RPIN},
  {104, mode_rarms, _data_RARMS}, {105, mode_rnest, _data_RNEST}, {107, mode_rzig, _data_RZIG},
  {109, mode_colors_fading, _data_COLORS_FADING}, {110, mode_colors_steps, _data_COLORS_STEPS}, {111, mode_sup, _data_SUP},
  {112, mode_supb, _data_SUPB}, {113, mode_sdn, _data_SDN}, {114, mode_sdnb, _data_SDNB},
  {115, mode_srt, _data_SRT}, {116, mode_srtb, _data_SRTB}, {117, mode_slt, _data_SLT},
  {118, mode_sltb, _data_SLTB}, {119, mode_sout, _data_SOUT}, {120, mode_soutb, _data_SOUTB},
  {121, mode_sud, _data_SUD}, {122, mode_sudb, _data_SUDB}, {123, mode_cout, _data_COUT},
  {124, mode_coutb, _data_COUTB}, {125, mode_cin, _data_CIN}, {126, mode_cinb, _data_CINB},
  {127, mode_aup, _data_AUP}, {128, mode_aupb, _data_AUPB}, {129, mode_adn, _data_ADN},
  {130, mode_adnb, _data_ADNB}, {131, mode_confetti, _data_CONFETTI}, {132, mode_glitter, _data_GLITTER},
  {135, mode_worm, _data_WORM}, {137, mode_marbles, _data_MARBLES}, {138, mode_paints, _data_PAINTS},
  {140, mode_ballpit, _data_BALLPIT},
};
// Puts our effects in WLED's list, each at its own number, and takes WLED's own ones off it. They are still in the firmware, but nothing shows or picks them.
// WLED has room for 255 effects and brings about 220, so both together don't fit. A slot counts as free when its text is WLED's own "RSVD",
// the very same one, so it is taken from a slot that WLED doesn't use itself. 16.1.0 has several.
static void takeOverEffects() {
  const char** names = strip.getModeDataSrc();
  const int slots = strip.getModeCount();
  const char* unused = nullptr;
  for (int i = 1; i < slots && !unused; i++) if (strncmp_P("RSVD", names[i], 5) == 0) unused = names[i];
  if (unused) for (int i = 1; i < slots; i++) names[i] = unused; // 0 is WLED's Solid, it has to stay
  for (const Effect& e : EFFECTS) strip.addEffect(e.id, e.run, e.data);
}
constexpr uint8_t SOLID = 9;
constexpr uint8_t DEMO = 136;          // not an effect of its own: it plays all the others, see demo.h
constexpr uint8_t FAVORITES = 139;     // the same, for My effects only
constexpr uint8_t MAX_NUMBER = 140;    // the highest number. Raise it when adding effects
// My effects on a new menorah, in order. The same list as START in page/js/state.js. Ones that aren't in the firmware yet are skipped
static const uint8_t START_MINE[] = {18, 127, 1, 2, 7, 5, 19, 48, 65, 71, 112, 124, 11};
static uint8_t toNumber(uint8_t mode) { return mode == 0 ? SOLID : mode; } // 0 is WLED's own solid, there until our first effect starts
static bool isEffect(uint8_t number) {
  for (const Effect& e : EFFECTS) if (e.id == number) return true;
  return false;
}
static bool isShow(uint8_t number) { return number == DEMO || number == FAVORITES; }
static bool canShow(uint8_t number) { return isShow(number) || isEffect(number); }
// What is on, as the owner picked it
static uint8_t nowOn() { return shared.demo ? shared.favorites ? FAVORITES : DEMO : toNumber(strip.getMainSegment().mode); }
