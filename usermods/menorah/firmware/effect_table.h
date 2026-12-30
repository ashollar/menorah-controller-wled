#pragma once
// Every effect this firmware has, by its number on the homepage (page/effects.json)

struct Effect { uint8_t id; void (*run)(); const char* data; };
// id = the effect's number on the homepage. This order is also My effects on a new menorah.
static const Effect EFFECTS[] = {
  {18, mode_rise, _data_RISE},         {31, mode_arrows, _data_ARROWS},       {1, mode_bumper, _data_BUMPER},
  {2, mode_bounce, _data_BOUNCE},      {7, mode_pendulum, _data_PENDULUM},    {5, mode_ball, _data_BALL},
  {3, mode_sling, _data_SLING},        {19, mode_count, _data_COUNT},         {40, mode_star, _data_STAR},
  {48, mode_dreidel, _data_DREIDEL},   {62, mode_spinrays, _data_SPINRAYS},   {71, mode_bonfire, _data_BONFIRE},
  {97, mode_colors_up, _data_COLORS_UP}, {102, mode_colors_rings, _data_COLORS_RINGS}, {11, mode_golden, _data_GOLDEN},
  {9, mode_solid, _data_SOLID},        {109, mode_colors_fading, _data_COLORS_FADING}, {110, mode_colors_steps, _data_COLORS_STEPS},
  {111, mode_sup, _data_SUP}, {112, mode_supb, _data_SUPB}, {113, mode_sdn, _data_SDN}, {114, mode_sdnb, _data_SDNB},
  {115, mode_srt, _data_SRT}, {116, mode_srtb, _data_SRTB}, {117, mode_slt, _data_SLT}, {118, mode_sltb, _data_SLTB},
  {119, mode_sout, _data_SOUT}, {120, mode_soutb, _data_SOUTB}, {121, mode_sud, _data_SUD}, {122, mode_sudb, _data_SUDB},
  {123, mode_cout, _data_COUT}, {124, mode_coutb, _data_COUTB}, {125, mode_cin, _data_CIN}, {126, mode_cinb, _data_CINB},
  {127, mode_aup, _data_AUP}, {128, mode_aupb, _data_AUPB}, {129, mode_adn, _data_ADN}, {130, mode_adnb, _data_ADNB},
};
constexpr uint8_t SOLID = 9;
constexpr uint8_t MAX_NUMBER = 132;    // the highest effect number. Raise it when adding effects
static bool startsInMine(uint8_t number) { return number != SOLID && number < 109; } // the rest wait in All effects
static bool noIntensity(uint8_t number) { return number == 19 || number == 109 || number == 110; }
static uint8_t toNumber(uint8_t mode) { return mode == 0 ? SOLID : mode; } // 0 is WLED's own solid, there until our first effect starts
static bool isEffect(uint8_t number) {
  for (const Effect& e : EFFECTS) if (e.id == number) return true;
  return false;
}
