#pragma once
// Works out where every LED is on the menorah, from the size, the counts and the calibration

static int16_t lineFirst[SECTIONS]; // first pixel of each data line, its bulb if it has one. -1 = no such line, or no pin

static void buildMap(uint8_t model, unsigned total, const Adjust* adj = shared.adjust, std::vector<Pixel>& pixels = ::pixels, int16_t* lineFirst = ::lineFirst) {
  const bool oneBranch = model == ONE_BRANCH;
  const Model& m = MODELS[oneBranch ? 0 : model];
  const Section single = {8, (uint16_t)(total > 1 ? total - 1 : 1), true, true};
  const Section* sections = oneBranch ? &single : m.s;
  const int count = oneBranch ? 1 : m.sections;
  constexpr float foot = 5.0f;
  fullHeight = m.height;
  const float stemTop = m.height - (m.height - m.tip) * 0.62f;
  float *y0 = armY0, *len = armLen, *start = armStart, longest = 0;
  for (int a = 0; a < 9; a++) {
    if (a == 4) { y0[a] = foot; len[a] = stemTop - foot; start[a] = 0; }
    else {
      const float x = fabsf(m.halfWidth * (a - 4) / 4.0f);
      y0[a] = max(foot + 4.0f, m.tip - x / tanf(m.angle * DEG_TO_RAD));
      len[a] = sqrtf(x * x + (m.tip - y0[a]) * (m.tip - y0[a]));
      start[a] = y0[a] - foot;
    }
    longest = max(longest, start[a] + len[a]);
  }
  // the 10 ft stem is two sections: count both, so the top continues where the stem ends
  unsigned onArm[9] = {0}, before[9] = {0};
  Section list[SECTIONS];
  for (int i = 0; i < count; i++) {
    list[i] = sections[i];
    if (!oneBranch) {
      list[i].count = countOf(m, i, adj);
      list[i].tipFirst = sections[i].tipFirst != adj[sectionOf(m, i)].flip;
    }
    onArm[list[i].arm] += list[i].count;
  }

  pixels.clear();
  for (int i = 0; i < SECTIONS; i++) lineFirst[i] = -1;
  for (int i = 0; i < count; i++) {
    const Section& s = list[i];
    const int shift = oneBranch ? 0 : adj[sectionOf(m, i)].shift;
    if (!oneBranch && shared.pins[i] < 0) { before[s.arm] += s.count; continue; } // no pin: nothing to light
    lineFirst[i] = pixels.size();
    const int a = s.arm;
    const float half = m.halfWidth, x1 = (a == 4) ? 0 : half * (a - 4) / 4.0f, y1 = (a == 4) ? stemTop : m.tip;
    if (s.bulb) pixels.push_back({x1 / half, y1 / m.height, (start[a] + len[a]) / longest, 1, (uint8_t)a, true});
    for (unsigned k = 0; k < s.count; k++) {
      const int up = (int)before[a] + (int)(s.tipFirst ? s.count - 1 - k : k) - shift;
      const float u = constrain((up + 0.5f) / onArm[a], 0.0f, 1.0f);
      pixels.push_back({x1 * u / half, (y0[a] + (y1 - y0[a]) * u) / m.height, (start[a] + u * len[a]) / longest, u, (uint8_t)a, false});
    }
    before[a] += s.count;
  }
}

// With any other number of LEDs (a test strip on the bench), the strip acts as one straight stem.
static Pixel pixelAt(unsigned i, unsigned length) {
  if (length == pixels.size()) return pixels[i];
  const float u = (i + 0.5f) / length;
  return {0, u, u, u, 4, false};
}

static bool bench() { return strip.getLengthTotal() != pixels.size(); } // a test strip, not a whole menorah
