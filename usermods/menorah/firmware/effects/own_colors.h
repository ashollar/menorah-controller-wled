#pragma once
// Effects with colors of their own: the theme does not change them.
// In every effect: t = time, z = intensity 0-1

// ---- Glow and light ----

// 11. A slow, gentle pulse between warm yellow and white. Never goes dark. Fixed colors.
static void mode_golden(void) {
  const float t = turn(fxTime()), depth = strength(0.1f, 0.45f, 0.9f);
  paint([&](const Pixel& p) {
    const float w = 0.5f - 0.5f * cosf(t - p.q * 1.1f), k = smooth(w);
    return rgb(255, 160 + 75 * k, 20 + 180 * k, 1 - depth * (1 - w));
  });
}
static const char _data_GOLDEN[] PROGMEM = "Golden glow@!,!;;;1;sx=128,ix=128";

static const Rgb NORTH[5] = {{0,190,90}, {0,170,170}, {10,50,190}, {100,10,190}, {0,60,120}};
// 95. Curtains of green, teal and violet sway across the arms. Fixed colors.
static void mode_north(void) {
  const double t = fxTime();
  const float k = strength(1.5f, 5.5f, 13), slow = frac(t * 0.04), t1 = turn(t * 0.35), t2 = turn(t * 0.5), t3 = turn(t * 0.7);
  paint([&](const Pixel& p) {
    const float w = p.x * 1.6f + 0.5f * sinf(p.y * 4 - t1) + 0.3f * sinf(p.x * 3 + t2), b = 0.5f + 0.5f * sinf(w * k + t3);
    return dim(around(NORTH, 5, w * 0.22f + slow + p.y * 0.25f), 0.35f + 0.65f * b * sqrtf(b));
  });
}
static const char _data_NORTH[] PROGMEM = "Northern lights@!,!;;;1;sx=128,ix=128";

static const Rgb CHARGE[7] = {{10,0,120}, {0,60,255}, {130,0,255}, {255,0,130}, {255,90,0}, {255,190,30}, {255,245,215}};
// 21. Pulses race up faster and faster, colors heat from deep blue to white, a held breath, then the flames blast. Fixed colors.
static void mode_charge(void) {
  const double t = fxTime();
  const float c = frac(t * 0.08), many = strength(1.5f, 3, 6);
  const uint32_t white = RGBW32(255, 255, 255, 0);
  auto overNight = [](uint32_t v) { return RGBW32(R(v), max((int)G(v), 6), max((int)B(v), 48), 0); }; // a midnight blue background
  if (c < 0.76f) {
    const float k = c / 0.76f, k3 = k * k * k, level = powf(k, 1.4f) * 1.12f, calm = 1 - smooth((k - 0.5f) / 0.35f); // pulses melt together before they get fast enough to flicker
    const float shift = 2.5f * k + 13 * k3 * k, flicker = frac(t * 7);
    const int32_t flickerBase = (int32_t)floor(t * 7);
    paint([&](const Pixel& p) {
      const float tip = (1 - p.u) * armLen[p.arm] / fullHeight, w = frac(p.q * many - shift);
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

// ---- Fire ----

static uint32_t fireColor(float h) { // 0 = black, then red, orange, yellow, 1 = almost white
  static const uint8_t F[6][3] = {{0,0,0}, {110,6,0}, {235,38,0}, {255,120,0}, {255,190,40}, {255,235,170}};
  h = clamp1(h) * 5;
  const int i = min(4, (int)h);
  const float k = h - i;
  return rgb(F[i][0] + (F[i + 1][0] - F[i][0]) * k, F[i][1] + (F[i + 1][1] - F[i][1]) * k, F[i][2] + (F[i + 1][2] - F[i][2]) * k);
}

// 71. One big fire: roaring at the base, thinning into tongues up the arms. Fixed colors.
static void mode_bonfire(void) {
  const Flames flames(fxTime());
  const float k = 1.25f - fxIntensity() * 0.7f;
  paint([&](const Pixel& p) { return fireColor((1.15f - p.q * k) * (0.35f + 0.95f * flames(p))); });
}
static const char _data_BONFIRE[] PROGMEM = "Bonfire@!,!;;;1;sx=128,ix=128";

// 72. Flames start at each joint and lick up toward the tip. Fixed colors.
static void mode_armfire(void) {
  const double t = fxTime();
  const Flow wide(-t * 2.6), fine(-t * 5);
  const float k = 1.05f - fxIntensity() * 0.6f;
  paint([&](const Pixel& p) {
    const float q = p.arm == 4 ? p.q : p.u, n = 0.65f * wide(q * 6, p.arm * 5.3f) + 0.35f * fine(q * 15, p.arm * 3.1f);
    return fireColor((1.1f - q * k) * (0.35f + 0.95f * n));
  });
}
static const char _data_ARMFIRE[] PROGMEM = "Every arm burning@!,!;;;1;sx=128,ix=128";

// 73. Molten lava oozes down from the tips, with dark crust breaking apart. Fixed colors.
static void mode_lava(void) {
  const double t = fxTime();
  const Flow wide(t * 0.45), fine(t * 0.6);
  const float z = fxIntensity() * 0.3f - 0.5f;
  paint([&](const Pixel& p) {
    return fireColor(0.16f + smooth((wide(p.y * 7, p.x * 5) * 0.75f + fine(p.y * 19, p.x * 11 + 3) * 0.35f + z) * 2.6f) * 0.72f);
  });
}
static const char _data_LAVA[] PROGMEM = "Lava flow@!,!;;;1;sx=128,ix=128";

// 74. Glowing coals at the base send sparks up through the branches. Fixed colors. Intensity adds sparks and coals.
static void mode_embers(void) {
  const double t = fxTime();
  const int n = (int)(strength(2, 11, 24) + 0.5f);
  const float height = strength(0.12f, 0.3f, 0.55f), trail = strength(0.03f, 0.06f, 0.16f);
  struct { float at, bright; int arm; } spark[24];
  for (int i = 0; i < n; i++) {
    const double e = t * (0.16f + 0.1f * hashOf(i + 2)) + hashOf(i);
    spark[i].at = frac(e) * 1.1f;
    spark[i].bright = 1 - spark[i].at * 0.45f;
    spark[i].arm = min(8, (int)(hashOf(i * 31 + floor(e)) * 9));
  }
  const float glow = frac(t * 1.1), longest = armStart[0] + armLen[0];
  const int32_t glowBase = (int32_t)floor(t * 1.1);
  paint([&](const Pixel& p) {
    const float coal = smooth((height - p.q) * 5);
    float h = 0.05f;
    if (coal > 0) h += coal * (0.4f + 0.35f * noise(p.q * 16, 0, glow + p.x, glowBase));
    for (int i = 0; i < n; i++) {
      if (p.arm != spark[i].arm && (p.arm != 4 || p.q >= armStart[spark[i].arm] / longest)) continue;
      const float d = spark[i].at - p.q;
      if (d > -0.008f && d < trail) h = max(h, (1 - max(0.0f, d) / trail) * spark[i].bright);
    }
    return fireColor(h);
  });
}
static const char _data_EMBERS[] PROGMEM = "Embers@!,!;;;1;sx=128,ix=128";

// 70. Pressure builds in the stem, erupts out every arm, then lava cools and slides back. Fixed colors, no intensity.
static void mode_volcano(void) {
  const double t = fxTime();
  const float c = frac(t * 0.1), build = c < 0.42f ? smooth(c / 0.42f) : c < 0.62f ? 1 : 1 - smooth((c - 0.62f) / 0.2f);
  const Flow slow(-t * 0.8), burst(-t * 5), sliding(t * 1.6);
  const float front = 0.4f + (c - 0.42f) / 0.22f * 1.5f, cool = 1 - (c - 0.64f) / 0.36f, left = c >= 0.64f ? powf(max(0.0f, cool), 1.2f) : 0;
  paint([&](const Pixel& p) {
    float h = smooth((0.14f + 0.32f * build - p.q) * 9) * (0.42f + 0.3f * build + 0.25f * slow(p.q * 8, p.x * 4) * (0.5f + build));
    h = max(h, 0.1f + 0.16f * smooth(noise(p.q * 14, 0, p.x * 7) * 2.4f - 1.3f)); // the rock
    if (c >= 0.42f && c < 0.64f) {
      const float d = front - p.q;
      if (d > 0) h = d < 0.08f ? 1 : max(h, 1 - d * 0.35f - 0.3f * burst(p.q * 12, p.x * 6));
    }
    if (left > 0) h = max(h, left * (0.35f + 0.6f * sliding(p.q * 10, p.x * 6)));
    return fireColor(h);
  });
}
static const char _data_VOLCANO[] PROGMEM = "Volcano@!;;;1;sx=128";

// ---- Water ----

static const Rgb SEA[6] = {{0,4,40}, {0,30,130}, {0,95,200}, {0,190,210}, {150,240,240}, {255,255,255}};
static uint32_t seaColor(float k) { return along(SEA, 6, k); } // 0 = deep blue, 1 = white foam

// 58. Bubbles of all sizes float up through blue water. Intensity makes more and bigger bubbles.
static void mode_bubbles(void) {
  const double t = fxTime();
  const int n = (int)(strength(2, 9, 18) + 0.5f);
  const float big = strength(0.7f, 1, 1.4f);
  struct { float x, y, r; } bubble[18];
  for (int i = 0; i < n; i++) {
    const double e = t * (0.1f + 0.07f * hashOf(i + 8)) + hashOf(i), k = floor(e);
    bubble[i].r = (0.045f + 0.07f * hashOf(i * 3 + k)) * big;
    bubble[i].x = (hashOf(i * 7 + k * 3) * 2 - 1) * 0.36f + 0.03f * sinf(turn(t * 1.4 + i));
    bubble[i].y = -0.12f + frac(e) * 1.3f;
  }
  paint([&](const Pixel& p) {
    float v = 0;
    for (int i = 0; i < n; i++) {
      const float dx = p.x * WIDE - bubble[i].x, dy = p.y - bubble[i].y, r = bubble[i].r;
      if (fabsf(dx) > r + 0.1f || fabsf(dy) > r + 0.1f) continue;
      const float d = hypotf(dx, dy);
      v = max(v, max(bell(d - r, 0.013f), max(d < r ? 0.3f : 0.0f, bell(hypotf(dx + r * 0.4f, dy - r * 0.4f), 0.02f)))); // the skin, the inside, a glint
    }
    return seaColor(0.2f + 0.1f * p.y + v * 0.75f);
  });
}
static const char _data_BUBBLES[] PROGMEM = "Bubbles@!,!;;;1;sx=128,ix=128";

// 79. A wall of water sweeps across, breaks into foam, then washes back. Intensity makes it taller, wider and foamier.
static void mode_crash(void) {
  const double t = fxTime();
  const float c = frac(t * 0.13), tall = strength(0.3f, 0.95f, 1.7f), thin = strength(10, 5, 1.6f), foamy = strength(0.1f, 0.35f, 0.8f), k = (c - 0.45f) / 0.55f;
  const bool coming = c < 0.45f;
  const float front = coming ? -1.4f + 3 * powf(c / 0.45f, 1.5f) : 1.6f - 3 * smooth(k), lean = coming ? 0.5f : -0.3f;
  const Flow water(-t * 3), foam(t * 1.5);
  const float wet = frac(t);
  const int32_t wetBase = (int32_t)floor(t);
  paint([&](const Pixel& p) {
    const float d = front - p.x - (p.y - 0.6f) * lean;
    if (coming) {
      if (d < 0) return seaColor(0.05f);
      return seaColor(0.32f + 0.12f * water(p.x * 9, p.y * 14) + 0.75f * expf(-d * thin) * clamp1((tall - p.y) * 3 + 0.3f));
    }
    if (d < 0) return seaColor(0.05f + 0.1f * (1 - k) * noise(p.x * 12, 0, p.y * 20 + wet, wetBase));
    return seaColor(0.3f + foamy * (1 - k) * foam(p.x * 11, p.y * 17) + 0.15f * expf(-d * 8));
  });
}
static const char _data_CRASH[] PROGMEM = "Crashing wave@!,!;;;1;sx=128,ix=128";

// 80. Water pours from every tip, joins in the stem and foams at the base. Intensity adds water.
static void mode_falls(void) {
  const double t = fxTime();
  const Flow wide(t * 2.3), fine(t * 4.6);
  const float k = 0.4f + fxIntensity() * 0.45f, splash = frac(t * 3);
  const int32_t splashBase = (int32_t)floor(t * 3);
  paint([&](const Pixel& p) {
    const float n = 0.6f * wide(p.q * 9, p.arm == 4 ? 0 : p.x * 2) + 0.4f * fine(p.q * 26, p.x * 6);
    const float foam = 0.55f * expf(-p.q * 14) * (0.6f + 0.4f * noise(p.q * 30, 0, splash, splashBase));
    return seaColor(0.14f + n * k + foam + 0.22f * expf(-(1 - p.u) * 14));
  });
}
static const char _data_FALLS[] PROGMEM = "Waterfall@!,!;;;1;sx=128,ix=128";

// 81. Jets shoot up the stem and out the arms, then fall back as droplets. Intensity makes longer jets and more drops.
static void mode_fountain(void) {
  const double t = fxTime();
  const float thin = strength(8, 3.75f, 1.2f), many = strength(1, 2.5f, 5), jet = frac(t * 0.55), fall = frac(t * 0.4);
  float own[9];
  for (int a = 0; a < 9; a++) own[a] = hashOf(a * 7 + 3);
  paint([&](const Pixel& p) {
    const float w = frac(p.q * 1.6f - jet), up = powf(w, thin) * smooth((1 - w) * 14);
    const float drop = p.arm == 4 ? 0 : max(0.0f, 1 - frac(p.u * many + fall + own[p.arm]) * 8);
    return seaColor(0.1f + 0.62f * up + 0.4f * drop);
  });
}
static const char _data_FOUNTAIN[] PROGMEM = "Fountain@!,!;;;1;sx=128,ix=128";

// 82. Drops land all over and send rings across the arms. Intensity adds drops.
static void mode_drops(void) {
  const double t = fxTime();
  const int n = 3 + (int)(fxIntensity() * 5 + 0.5f);
  struct { float x, y, r, big, small; } drop[8];
  for (int i = 0; i < n; i++) {
    const double e = t * 0.32 + (double)i / n, k = floor(e);
    const float g = frac(e);
    drop[i] = {hashOf(k * 13 + i * 7) * 2 - 1, 0.35f + 0.55f * hashOf(k * 17 + i * 3), g * 0.55f, powf(1 - g, 1.3f), 0.35f * squared(1 - g)};
  }
  const float wave = turn(t);
  paint([&](const Pixel& p) {
    float v = 0;
    for (int i = 0; i < n; i++) {
      const float d = hypotf((p.x - drop[i].x) * WIDE, p.y - drop[i].y);
      v += bell(d - drop[i].r, 0.028f) * drop[i].big + bell(d - drop[i].r * 0.6f, 0.022f) * drop[i].small;
    }
    return seaColor(0.13f + 0.05f * sinf(p.y * 12 + p.x * 5 - wave) + v * 0.8f);
  });
}
static const char _data_DROPS[] PROGMEM = "Raindrops@!,!;;;1;sx=128,ix=128";

// 83. Sunlight shimmers through deep water. Intensity makes wider patches of light.
static void mode_deep(void) {
  const double t = fxTime();
  const float k = strength(14, 5, 1.5f), t1 = turn(t * 0.7), t2 = turn(t * 0.4), t3 = turn(t * 0.55), t4 = turn(t * 0.5);
  paint([&](const Pixel& p) {
    const float x = p.x * 4, y = p.y * 9, a = sinf(x + t1 + sinf(y * 0.8f + t2) * 1.4f), b = sinf(y - t3 + sinf(x * 0.9f - t4) * 1.6f);
    return seaColor(0.14f + p.y * 0.24f + powf(max(0.0f, 1 - fabsf(a + b) / 2), k) * 0.5f);
  });
}
static const char _data_DEEP[] PROGMEM = "Underwater@!,!;;;1;sx=128,ix=128";

// ---- Sky and nature ----

// 52. The trunk grows, branches bud and blossom, then autumn colors fall away and it melts into the sky blue background. Fixed colors. Intensity adds leaves and blossoms.
static void mode_tree(void) {
  const double t = fxTime();
  const float c = frac(t * 0.045), blossoms = strength(0, 0.45f, 1), breeze = turn(t * 2), end = smooth((c - 0.94f) / 0.06f);
  const uint32_t sky = RGBW32(50, 140, 235, 0);
  const float grown = smooth(c / 0.22f) * 1.05f, leaves = clamp1((c - 0.2f) / 0.18f) * strength(0.35f, 1.05f, 1.05f), turned = clamp1((c - 0.58f) / 0.16f) * 1.1f, fallen = clamp1((c - 0.76f) / 0.15f) * 1.1f;
  const float bloom = smooth((c - 0.36f) / 0.06f) * (1 - smooth((c - 0.5f) / 0.08f));
  const bool falling = c > 0.76f && c < 0.97f;
  constexpr int LEAVES = 26; // they fall straight down through the air, lighting each arm only where they cross it
  struct { float x, y, r, bright; } leaf[LEAVES];
  if (falling) for (int i = 0; i < LEAVES; i++) {
    const float z = hashOf(i * 3 + 9);
    const double e = t * 0.2 * (0.6f + 0.8f * z) + hashOf(i * 7 + 9);
    leaf[i] = {(hashOf(i * 11 + floor(e) * 5 + 9) - 0.5f) * 0.84f + 0.045f * sinf(turn(t * (0.7f + z) + i * 2)), 1.08f - frac(e) * 1.16f, 0.022f * (0.6f + 0.8f * z), 0.55f + 0.45f * z};
  }
  const uint32_t bark = RGBW32(105, 42, 8, 0), pink = RGBW32(255, 90, 150, 0), orange = RGBW32(255, 75, 0, 0), red = RGBW32(235, 25, 5, 0);
  paintEach([&](const Pixel& p, unsigned i) {
    if (p.q > grown) return sky;
    uint32_t o = dim(bark, 0.5f + 0.35f * noise(p.q * 20, 0, p.x * 9));
    const float r = randomAt(i, 1), r2 = randomAt(i, 2);
    const float green = (p.arm == 4 ? smooth((p.u - 0.62f) * 8) : smooth((p.u - 0.12f) * 6)) * edge(leaves - r, 0.08f);
    if (green <= 0) return colorMix(o, sky, end);
    uint32_t g = colorMix(RGBW32(10, 150, 15, 0), RGBW32(90, 200, 20, 0), r);
    if (r2 < blossoms) g = colorMix(g, pink, bloom);
    g = colorMix(g, r < 0.5f ? orange : red, edge(turned - r2, 0.1f));
    o = colorMix(o, dim(g, 0.8f + 0.2f * sinf(breeze + p.x * 4 + p.y * 6)), green * (1 - edge(fallen - randomAt(i, 55), 0.08f)));
    if (falling) {
      float v = 0;
      for (const auto& l : leaf) {
        const float dx = fabsf(p.x * WIDE - l.x), dy = p.y - l.y;
        if (dx > l.r * 2.5f || dy < -l.r * 2.5f || dy > l.r * 5) continue;
        v = max(v, bell(dx, l.r) * bell(dy, dy < 0 ? l.r : l.r * 2) * l.bright);
      }
      o = colorAdd(o, dim(RGBW32(255, 80, 0, 0), v));
    }
    return colorMix(o, sky, end);
  });
}
static const char _data_TREE[] PROGMEM = "Growing tree@!,!;;;1;sx=128,ix=128";

// 56. Spiral arms of blue and violet turn around a golden core. Fixed colors. Intensity makes wider arms.
static void mode_galaxy(void) {
  const double t = fxTime();
  const float k = strength(6, 2, 0.5f), spin = turn(t * 0.8);
  paintEach([&](const Pixel& p, unsigned i) {
    const float x = p.x * WIDE, y = p.y - 0.62f, d = hypotf(x, y), v = powf(0.5f + 0.5f * cosf(2 * atan2f(y, x) - 7 * logf(d + 0.06f) + spin), k);
    uint32_t o = dim(colorMix(RGBW32(190, 60, 255, 0), RGBW32(20, 70, 255, 0), d * 2.4f), 0.08f + v * 0.85f * expf(-d * 0.9f));
    o = colorAdd(o, dim(RGBW32(255, 190, 90, 0), expf(-d * 13)));
    if (randomAt(i, 2) >= 0.07f) return o;
    const float r = randomAt(i, 1), star = 0.5f + 0.5f * sinf(turn(t * (1 + r * 2) + r * 50));
    return colorAdd(o, dim(RGBW32(255, 255, 255, 0), star * star * star * 0.9f));
  });
}
static const char _data_GALAXY[] PROGMEM = "Galaxy@!,!;;;1;sx=128,ix=128";

// 59. Streaks cross the whole menorah at one angle, over a night sky. Fixed colors. Intensity makes more, wider and longer meteors.
static void mode_meteors(void) {
  const double t = fxTime();
  const int n = (int)(strength(1, 7, 14) + 0.5f);
  const float wide = strength(0.016f, 0.022f, 0.032f), fade = strength(8, 5, 2.5f);
  struct { float x, y; } meteor[14];
  for (int i = 0; i < n; i++) {
    const double e = t * (0.3f + 0.2f * hashOf(i + 2)) + hashOf(i * 3);
    meteor[i] = {(hashOf(floor(e) * 7 + i * 5) - 0.5f) * 0.95f, 0.75f - frac(e) * 2.1f};
  }
  const float cs = cosf(0.62f), sn = sinf(0.62f);
  const uint32_t white = RGBW32(255, 255, 255, 0), sky = RGBW32(3, 5, 34, 0);
  paintEach([&](const Pixel& p, unsigned i) {
    const float a = p.x * WIDE, b = p.y - 0.62f, x = a * cs + b * sn, y = b * cs - a * sn;
    uint32_t o = sky;
    if (randomAt(i, 2) < 0.06f) {
      const float r = randomAt(i, 1), star = 0.5f + 0.5f * sinf(turn(t * (1 + r) + r * 30));
      o = colorAdd(o, dim(RGBW32(200, 215, 255, 0), star * star * star * 0.5f));
    }
    for (int m = 0; m < n; m++) {
      const float d = y - meteor[m].y, w = bell(x - meteor[m].x, wide);
      if (d > -0.02f && w > 0) o = colorAdd(o, dim(colorMix(white, RGBW32(70, 130, 255, 0), d * 3), w * expf(-max(0.0f, d) * fade)));
    }
    return o;
  });
}
static const char _data_METEORS[] PROGMEM = "Meteor shower@!,!;;;1;sx=128,ix=128";

// Fireworks. Three shells can be in the air at once, one every 2.9 seconds. Distances are in inches along the real arms.
// Kinds: 0 = ball with a core in another color, 1 = gold willow, 2 = silver crackle, 3 = changes color
struct Star { float at, tail, bright; uint32_t color; };        // where it is on its arm. bright 0 = not there
struct Shell {
  bool  flying, burst;
  int   kind;
  float time, top;                                              // seconds since the launch, how far up the stem it bursts (0-1)
  float since[10];                                              // seconds since the burst reached each arm. 9 = down the stem
  uint32_t flash;
  Star  star[10][9];
};
static Shell shells[3];                                         // too big for the stack
constexpr float CLIMB = 1.15f;                                 // seconds

static void launch(Shell& s, int n, float time, int stars, float size) {
  static const Rgb BRIGHT[7] = {{255,20,30}, {30,90,255}, {20,255,70}, {170,40,255}, {255,60,150}, {0,220,255}, {255,130,10}};
  auto pick = [&](float k) { const Rgb& c = BRIGHT[(int)k % 7]; return RGBW32(c.r, c.g, c.b, 0); };
  s.flying = time >= 0 && time <= 5.2f;
  s.burst = s.flying && time >= CLIMB;
  s.time = time;
  if (!s.flying) return;
  s.kind = n & 3;
  s.top = 0.66f + 0.2f * hashOf(n + 40);
  if (!s.burst) return;
  const float h = hashOf(n * 3 + 1);
  const uint32_t A = pick(h * 7), B = pick(h * 7 + 2 + hashOf(n + 9) * 3), hot = RGBW32(255, 250, 235, 0), ember = RGBW32(255, 80, 10, 0);
  s.flash = colorMix(RGBW32(255, 245, 225, 0), A, 0.35f);
  const bool willow = s.kind == 1;
  const float drag = willow ? 2.1f : 3.1f;
  for (int g = 0; g < 10; g++) {
    const bool down = g == 9;
    const float q = s.since[g] = time - CLIMB - (g == 4 || down ? 0 : fabsf(armStart[g] / armLen[4] - s.top) * 0.16f);
    if (q < 0) continue;
    const float x = expf(-drag * q), drop = (willow ? 6.5f : 3.2f) * q * q * (down ? -1 : 1);
    for (int j = 0; j < stars; j++) {
      Star& star = s.star[g][j];
      const float r1 = randomAt(n * 90 + g * 9 + j, 3), r2 = randomAt(n * 90 + g * 9 + j, 4);
      const bool core = j < stars * 0.35f;
      const float reach = (core ? 12 + 14 * r1 : 34 + 34 * r1) * size * (down ? 0.6f : 1), age = q / ((willow ? 2.3f : 1.35f) + r2 * 1.1f);
      star.at = reach * (1 - x) - drop;
      star.bright = 0;
      if (age > 1 || star.at < -3) continue;
      star.tail = 1.5f + reach * drag * x * (willow ? 0.4f : 0.15f) + (willow ? 9 * min(1.0f, q) : 0);
      star.bright = (1 - age * age * age) * (age > 0.55f ? 0.62f + 0.38f * sinf(q * 13 + r1 * 40) : 1); // a gentle shimmer while dying
      const uint32_t c = willow ? RGBW32(255, 150, 40, 0) : s.kind == 2 ? RGBW32(210, 225, 255, 0) : core ? B : s.kind == 3 ? colorMix(A, B, smooth((q - 0.65f) * 4)) : A;
      star.color = colorMix(colorMix(hot, c, smooth(q * 6)), ember, smooth((age - 0.72f) * 3) * 0.75f);
    }
  }
}

static uint32_t shellAt(const Shell& s, const Pixel& p, float r, float r2, int stars, float crackle, float pops) {
  if (!s.flying) return BLACK;
  if (!s.burst) { // the shell climbs the stem, with sparks behind it
    if (p.arm != 4) return BLACK;
    const float k = s.time / CLIMB, d = (s.top * (1 - squared(1 - k)) - p.u) * armLen[4];
    if (d < -1) return BLACK;
    const float age = k - (1 - sqrtf(max(0.0f, 1 - p.u / s.top))); // time since it passed here
    return colorAdd(dim(RGBW32(255, 205, 140, 0), bell(d, 1.1f) * 0.95f), dim(RGBW32(255, 150, 40, 0), expf(-age * CLIMB * 5) * (r < 0.45f ? 0.75f * r2 + 0.15f : 0.08f)));
  }
  float D = p.arm == 4 ? (p.u - s.top) * armLen[4] : p.u * armLen[p.arm]; // distance from where this arm's stars start
  const int g = D < 0 ? 9 : p.arm;
  D = fabsf(D);
  const float q = s.since[g];
  if (q < 0) return BLACK;
  uint32_t o = BLACK;
  for (int j = 0; j < stars; j++) {
    const Star& star = s.star[g][j];
    const float d = star.at - D;
    if (star.bright <= 0 || d < -3 || (d > 4 && d > star.tail * 6.5f)) continue;
    const float f = d < 0 ? expf(-d * d) : bell(d, 1.2f) + 0.55f * expf(-d / star.tail) * (0.55f + 0.45f * r);
    const uint32_t c = s.kind == 2 && d > 0 ? colorMix(star.color, RGBW32(255, 190, 110, 0), clamp1(d / star.tail) * 0.8f) : star.color;
    o = colorAdd(o, dim(c, f * star.bright));
  }
  const bool crackles = s.kind == 1 || s.kind == 2;
  if (D < 56 && r2 < (crackles ? crackle : pops)) { // each LED can pop once
    const float w = q - 0.7f - 1.7f * r;
    if (w > 0) o = colorAdd(o, dim(s.kind == 1 ? RGBW32(255, 200, 110, 0) : RGBW32(255, 245, 225, 0), expf(-w * 8) * 0.95f));
  }
  return colorAdd(o, dim(s.flash, expf(-q * 13 - D / 16)));
}

// 60. Shells climb the stem and burst into the branches: stars that streak, slow, droop and burn out. Intensity makes bigger bursts, with more stars and crackle.
static void mode_fireworks(void) {
  const double t = fxTime();
  const float size = strength(0.5f, 1, 1.4f), crackle = strength(0.03f, 0.32f, 0.6f), pops = strength(0, 0.07f, 0.25f);
  const int stars = (int)(strength(2, 7, 9) + 0.5f), last = (int)floor(t / 2.9);
  for (int i = 0; i < 3; i++) { const int n = last - 2 + i; launch(shells[i], n, (float)(t - n * 2.9 - hashOf(n + 5) * 1.1), stars, size); }
  paintEach([&](const Pixel& p, unsigned i) {
    const float r = randomAt(i, 1), r2 = randomAt(i, 2);
    uint32_t o = BLACK;
    for (const Shell& s : shells) o = colorAdd(o, shellAt(s, p, r, r2, stars, crackle, pops));
    return o;
  });
}
static const char _data_FIREWORKS[] PROGMEM = "Fireworks@!,!;;;1;sx=128,ix=128";

// 39. A waving flag: stars on blue at the upper left, red and white stripes. Fixed colors. Intensity makes a stronger wave and more twinkling stars.
static void mode_america(void) {
  const double t = fxTime();
  const float stars = strength(0.04f, 0.2f, 1), depth = strength(0.03f, 0.28f, 0.45f), wind = turn(t * 2.4);
  const uint32_t white = RGBW32(255, 255, 255, 0), red = RGBW32(255, 0, 0, 0), blue = RGBW32(0, 20, 255, 0);
  paintEach([&](const Pixel& p, unsigned i) {
    const float w = 1 - depth + depth * sinf(p.x * 5 - wind + p.y * 2);
    if (p.x < -0.02f && p.y > 0.62f) {
      const float r = randomAt(i, 1), twinkle = randomAt(i, 2) < stars ? max(0.0f, sinf(frac(t * (0.25f + r * 0.3f) + r * 9) * (float)TWO_PI)) : 0;
      return colorMix(dim(blue, w), white, twinkle * twinkle);
    }
    return dim(((int)floorf((p.y + 0.012f * sinf(p.x * 5 - wind)) * 13) & 1) ? white : red, w);
  });
}
static const char _data_AMERICA[] PROGMEM = "God Bless America@!,!;;;1;sx=128,ix=128";

// 140. Ball pit: big balls shoot up from the foot, each its own way, and fall back down across the branches. Intensity makes them bigger.
static const Rgb PIT[8] = {{255,20,20}, {20,70,255}, {255,190,0}, {0,200,40}, {255,80,0}, {150,30,255}, {255,40,130}, {0,190,220}};
static void mode_ballpit(void) {
  constexpr int MOST = 8;       // in the air at once
  constexpr float TURN = 3.8f;  // every one is thrown again after this many seconds
  const double t = fxTime();
  const float big = strength(0.07f, 0.135f, 0.22f);
  struct { float x, y, r; Rgb color; } ball[MOST];
  int n = 0;
  for (int i = 0; i < MOST; i++) {
    const double e = t / TURN - (i + 0.6 * hashOf(i * 3.3 + 1)) / MOST, k = floor(e), q = i * 7.7 + k * 3.1; // k = how many times it was thrown already
    if (k < 0) continue;
    const float r = big * (0.8f + 0.4f * hashOf(q)), peak = 0.6f + 0.5f * hashOf(q + 1);
    const float v = sqrtf(2 * (peak + r)), c = frac(e) * TURN; // gravity is 1 menorah height per second, every second. It starts and ends just below the foot
    if (c > 2 * v) continue;
    ball[n++] = {(hashOf(q + 2) * 2 - 1) * 0.72f * c / (2 * v), v * c - c * c / 2 - r, r, PIT[(int)fmod(i * 3 + k * 5, 8)]};
  }
  paint([&](const Pixel& p) {
    uint32_t o = BLACK;
    for (int i = 0; i < n; i++) {
      const float x = p.x * WIDE - ball[i].x, y = p.y - ball[i].y, r = ball[i].r;
      if (fabsf(x) > r * 1.3f || fabsf(y) > r * 1.3f) continue;
      const float d = hypotf(x, y) / r;
      if (d > 1.3f) continue;
      if (d >= 1) o = dim(o, 0.1f + 0.9f * clamp1((d - 1) / 0.3f)); // a dark rim, so that balls in front of each other stay apart
      const float in = clamp1((1 - d) * r / 0.012f + 0.5f);
      if (in <= 0) continue;
      const Rgb& c = ball[i].color;
      o = colorMix(o, colorMix(rgb(c.r, c.g, c.b, 1 - 0.6f * min(1.0f, squared(d * d))), RGBW32(255, 255, 255, 0), 0.65f * bell(hypotf(x + r * 0.35f, y - r * 0.4f) / r, 0.3f)), in);
    }
    return o;
  });
}
static const char _data_BALLPIT[] PROGMEM = "Ball pit@!,!;;;1;sx=128,ix=128";
