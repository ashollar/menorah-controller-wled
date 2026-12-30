#pragma once
// Made for a menorah. In every effect: A = main color, B = background, t = time, z = intensity 0-1

// 18. A pulse in A climbs the stem and splits at every branch, over a background of B.
static void mode_rise(void) {
  const float pulse = frac(fxTime() * 0.32) * 1.5f, length = 0.04f + fxIntensity() * 0.7f;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float d = pulse - p.q;
    return colorMix(B, A, (d >= 0 && d < length) ? squared(1 - d / length) : 0);
  });
}
static const char _data_RISE[] PROGMEM = "Rise to the flames@!,!;!,!;;1;sx=128,ix=128";

// Count the nights is the only effect that changes the bulbs: during its first round they come on one by one, shamash first,
// each when the light reaches it. After that they stay on. Seconds from its start until the bulb of this night (0 = shamash) is on.
// The same as js/bulbs.js. The usermod draws them, never past tonight's number.
static float countBulbAt(int k) { return (k == 0 ? 0.72f : k + 0.83f) / 0.7f; }

// 19. The stem fills, then one arm per night, stopping at tonight's number. The rest stay in B. No intensity.
static void mode_count(void) {
  const int nights = shared.night ? shared.night : 8;
  const float c = (float)fmod(fxTime() * 0.7, nights + 5), out = 1 - smooth((c - nights - 4.3f) / 0.7f);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const int k = NIGHT_OF_ARM[p.arm]; // 0 = stem
    const float filled = k == 0 ? smooth(c) * 1.2f : k <= nights ? clamp1(c - k) * 1.2f : 0;
    return colorMix(B, A, p.u < filled ? out : 0);
  });
}
static const char _data_COUNT[] PROGMEM = "Count the nights@!;!,!;;1;sx=128";

// The way the traveling lights go, in inches: up the stem to a joint, out an arm and back, across, up to the next joint,
// at last to the top, and home again. Every LED is passed twice. both = both sides at once.
struct Route {
  float in[9], from[5], to[5], start[5], stem, top, length;
  explicit Route(bool both) {
    float d = 0, h = 0;
    stem = armLen[4];
    for (int k = 0; k < 4; k++) { // from the lowest pair of arms up
      from[k] = h; to[k] = armStart[k]; start[k] = d;
      d += armStart[k] - h;
      h = armStart[k];
      in[k] = d;
      if (!both) d += 2 * armLen[k];
      in[8 - k] = d;
      d += 2 * armLen[k];
    }
    from[4] = h; to[4] = stem; start[4] = d;
    top = d + stem - h;
    length = top + stem;
  }
  float out(const Pixel& p) const { // when the light passes this LED on the way out
    const float h = p.u * armLen[p.arm];
    if (p.arm != 4) return in[p.arm] + h;
    int k = 0;
    while (k < 4 && h > to[k] + 0.01f) k++;
    return start[k] + h - from[k];
  }
  float back(const Pixel& p) const { // and on the way back
    const float h = p.u * armLen[p.arm];
    return p.arm == 4 ? top + stem - h : in[p.arm] + 2 * armLen[p.arm] - h;
  }
  float glow(float at, float head, float tail) const { // of a light at "head", for an LED at "at"
    float d = head - at; // both are 0 to length
    if (d < 0) d += length;
    return d >= length - 2 ? 1 - (length - d) / 2 : d < tail * 5 ? expf(-d / tail) : 0;
  }
};

// n lights of A on their way over B, white in the middle
static void travelers(bool both, int n, float speed, float tail) {
  const Route route(both);
  const float first = (float)fmod(fxTime() * speed, route.length);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float out = route.out(p), back = route.back(p);
    float v = 0;
    for (int i = 0; i < n; i++) {
      const float head = fmodf(first + i * route.length / n, route.length);
      v = max(v, max(route.glow(out, head, tail), route.glow(back, head, tail)));
    }
    return colorAdd(colorMix(B, A, v * 1.5f), dim(RGBW32(255, 255, 255, 0), v * 3 - 2.5f));
  });
}

// 24. A light walks the whole menorah: up the stem, out an arm, back, and on to the next. Intensity adds lights.
static void mode_travel(void) {
  travelers(false, 1 + (int)(fxIntensity() * 3.4f + 0.5f), 105, 13);
}
static const char _data_TRAVEL[] PROGMEM = "Traveling light@!,!;!,!;;1;sx=128,ix=128";

// 26. Two lights climb together, one on each side, and meet at the stem every time. Intensity adds pairs.
static void mode_twins(void) {
  travelers(true, 1 + (int)(fxIntensity() * 2 + 0.5f), 70, 12);
}
static const char _data_TWINS[] PROGMEM = "Twin travelers@!,!;!,!;;1;sx=128,ix=128";

// 25. The traveling light paints every arm as it goes, with the next color of the theme each time around. No intensity.
static void mode_paint(void) {
  const Route route(false);
  const double rounds = fxTime() * 125 / route.length;
  const float head = frac(rounds) * route.length;
  const uint32_t fresh = themeStep(rounds), old = themeStep(floor(rounds) + shared.themeSize - 1), glow = RGBW32(255, 240, 200, 0);
  paint([&](const Pixel& p) {
    const float out = route.out(p), v = max(route.glow(out, head, 5), route.glow(route.back(p), head, 5));
    return colorAdd(out < head ? fresh : old, dim(glow, v * 1.1f));
  });
}
static const char _data_PAINT[] PROGMEM = "Painter@!;!,!;;1;sx=128";

// 28. Light sweeps across as if the menorah were turning. Intensity makes it wider.
static void mode_spin(void) {
  const float a = turn(fxTime() * 1.7) - (float)PI, k = 5 - fxIntensity() * 4;
  const uint32_t A = colorA(), B = dim(colorB(), 0.15f);
  paint([&](const Pixel& p) { return colorMix(B, A, powf(max(0.0f, cosf(p.x * 1.7f - a)), k)); });
}
static const char _data_SPIN[] PROGMEM = "Dreidel spin@!,!;!,!;;1;sx=128,ix=128";

// 66. A beam of A swings down from the shamash across every arm. Intensity makes it wider.
static void mode_lighthouse(void) {
  const float a = -(float)PI / 2 + sinf(turn(fxTime() * 0.9)) * 1.35f, w = 0.16f + fxIntensity() * 0.35f;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(B, A, beam(p, 0, 1, a, w)); });
}
static const char _data_LIGHTHOUSE[] PROGMEM = "Shamash lighthouse@!,!;!,!;;1;sx=128,ix=128";

static const Rgb CHARGE[7] = {{10,0,120}, {0,60,255}, {130,0,255}, {255,0,130}, {255,90,0}, {255,190,30}, {255,245,215}};
// 21. Pulses race up faster and faster, colors heat from deep blue to white, a held breath, then the flames blast. Fixed colors.
static void mode_charge(void) {
  const double t = fxTime();
  const float c = frac(t * 0.08), z = fxIntensity();
  const uint32_t white = RGBW32(255, 255, 255, 0);
  auto overNight = [](uint32_t v) { return RGBW32(R(v), max((int)G(v), 6), max((int)B(v), 48), 0); }; // a midnight blue background
  if (c < 0.76f) {
    const float k = c / 0.76f, k3 = k * k * k, level = powf(k, 1.4f) * 1.12f, calm = 1 - smooth((k - 0.5f) / 0.35f); // pulses melt together before they get fast enough to flicker
    const float shift = 2.5f * k + 13 * k3 * k, flicker = frac(t * 7);
    const int32_t flickerBase = (int32_t)floor(t * 7);
    paint([&](const Pixel& p) {
      const float tip = (1 - p.u) * armLen[p.arm] / fullHeight, w = frac(p.q * (2 + z * 2) - shift);
      const float pulse = smooth((1 - w) * 12) * powf(w, 5 - 3 * k);
      const float body = smooth((level - p.q) * 7) * (0.16f + 0.62f * k * k), v = body + pulse * (0.65f + 0.35f * k) * (0.25f + 0.75f * calm);
      const float crackle = k > 0.55f && noise(p.q * 40, 0, flicker, flickerBase + p.arm * 9) > 0.86f - 0.1f * k ? (k - 0.55f) * 1.4f : 0;
      return overNight(colorAdd(dim(along(CHARGE, 7, k * 0.8f + (p.q - 0.5f) * 0.22f + pulse * 0.12f), v + 0.05f), dim(white, crackle + expf(-tip * (26 - 14 * k)) * k3)));
    });
    return;
  }
  const float held = 1 - (c - 0.76f) / 0.03f * 0.6f, b = (c - 0.79f) / 0.21f, fade = powf(clamp1(1 - b), 0.7f);
  const uint32_t deep = RGBW32(10, 0, 120, 0), cooling = colorMix(RGBW32(255, 170, 30, 0), deep, smooth((b - 0.45f) * 1.9f)), left = dim(deep, 0.07f * smooth(b));
  paint([&](const Pixel& p) {
    const float tip = (1 - p.u) * armLen[p.arm] / fullHeight, d = b * 3.2f - tip;
    if (c < 0.79f) return overNight(dim(RGBW32(255, 190, 60, 0), expf(-tip * 60) * held));
    if (d < 0) return overNight(BLACK);
    return overNight(colorAdd(dim(colorMix(white, cooling, smooth(d * 2.2f)), fade), left));
  });
}
static const char _data_CHARGE[] PROGMEM = "Charge up@!,!;;;1;sx=128,ix=128";
