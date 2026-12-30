#pragma once
// The data lines: one for each section, set up in WLED's own LED settings

// Gives every section its own data line in WLED: pin, start and length. What isn't wished for stays as it is, the color order always.
// The first lines use the outputs WLED normally uses (4 on the Nano), the rest go out together through a second method.
// WLED starts them again and saves them at the end of this loop. false = they already were like this.
struct StripWish { int type = -1, white = -1, skip = -1; int32_t limit = -1; }; // type = which of STRIPS
static bool layLines(const StripWish& wish = StripWish()) {
  const Bus* now = BusManager::getBus(0);
  if (shared.size >= ONE_BRANCH || !now) return false;
  const Model& m = shared.model;
  std::vector<BusConfig> want;
  // WLED starts with one 850 mA limit for everything, and counts 1 mA for every LED even when dark: with 10 lines nothing would be left to shine with.
  // So each line gets a limit of its own. It is a setting on the Advanced page
  const bool firstTime = BusManager::getNumBusses() < 2;
  const uint16_t limit = wish.limit >= 0 ? wish.limit : firstTime ? LINE_MILLIAMPS : now->getMaxCurrent();
  const uint8_t type = wish.type < 0 ? now->getType() | (now->isOffRefreshRequired() << 7) : STRIPS[wish.type].type;
  const uint8_t milliAmps = wish.type < 0 ? now->getLEDCurrent() : STRIPS[wish.type].milliAmps;
  const uint8_t white = wish.white < 0 ? now->getAutoWhiteMode() : wish.white, skip = wish.skip < 0 ? now->skippedLeds() : wish.skip;
  unsigned at = 0;
  bool same = wish.type < 0 && wish.white < 0 && wish.skip < 0 && wish.limit < 0;
  for (int i = 0; i < m.sections; i++) {
    if (shared.pins[i] < 0) continue;
    const unsigned k = want.size(), length = countOf(m, i, shared.adjust) + bulbOf(m, i, shared.adjust);
    uint8_t p[OUTPUT_MAX_PINS] = {(uint8_t)shared.pins[i], 255, 255, 255, 255};
    want.emplace_back(type, p, at, length, now->getColorOrder(), false, skip, white,
                      now->getFrequency(), milliAmps, limit, k < WLED_MAX_RMT_CHANNELS ? 0 : 1);
    const Bus* bus = BusManager::getBus(k);
    uint8_t q[OUTPUT_MAX_PINS] = {255, 255, 255, 255, 255};
    if (bus) bus->getPins(q);
    if (!bus || q[0] != p[0] || bus->getStart() != at || bus->getLength() != length || bus->isReversed()) same = false;
    at += length;
  }
  if (same && want.size() == BusManager::getNumBusses()) return false;
  if (firstTime) BusManager::setMilliampsMax(0); // 0 = a limit for each line
  busConfigs = want;
  doInitBusses = true;
  return true;
}

static void checkLines() {
  const Bus* first = BusManager::getBus(0);
  if (first) {
    shared.order = min((int)(first->getColorOrder() & 15), 5);
    shared.white = first->getAutoWhiteMode();
    shared.skip = first->skippedLeds();
    shared.limit = first->getMaxCurrent();
    shared.stripType = -1;
    for (int i = 0; i < STRIP_TYPES; i++) if (first->getType() == STRIPS[i].type && first->getLEDCurrent() == STRIPS[i].milliAmps) shared.stripType = i;
  }
  uint16_t bad = 0;
  if (!shared.oneStrip && BusManager::getNumBusses() > 1) {
    const Model& m = shared.model;
    for (int i = 0, k = 0; i < m.sections; i++) if (shared.pins[i] >= 0) {
      const Bus* bus = BusManager::getBus(k++);
      if (!bus || !bus->isOk()) bad |= 1 << sectionOf(m, i);
    }
  }
  shared.badLines = bad;
}
