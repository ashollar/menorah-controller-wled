#pragma once
// Things that move, in the colors of the theme: they bounce, fall, swing, turn or travel, and most of them know the arms.
// In every effect: A = main color, B = background, t = time, z = intensity 0-1

// ---- Bounce, fall and fly ----

// 1. Points of A race along the arms and stem and bounce off each other with a spark. Intensity adds more.
// Five tracks: 4 matching pairs of arms, tip to tip, and the stem. Equal balls swap speeds when they hit,
// so free paths sorted by position are exact collisions.
static void mode_bumper(void) {
  const double t = fxTime();
  const float z = fxIntensity(), R0 = 2.4f;
  float pos[5][6], hit[5][6], power[5][6];
  int n[5];
  for (int k = 0; k < 5; k++) {
    const float L = k == 4 ? armLen[4] : 2 * armLen[k];
    n[k] = max(2, min((int)(L / 16), 2 + (int)(z * 4 + 0.5f)));
    const float room = L - 2 * R0 * n[k];
    float q[6];
    for (int i = 0; i < n[k]; i++) q[i] = room * zigzag(t * (24 + 40 * hashOf(k * 9 + i + 2)) / (2 * room) + hashOf(k * 5 + i * 3 + 1));
    std::sort(q, q + n[k]);
    for (int i = 0; i < n[k]; i++) {
      pos[k][i] = q[i] + R0 * (2 * i + 1);
      if (i) { hit[k][i] = (q[i] + q[i - 1]) / 2 + 2 * R0 * i; power[k][i] = expf(-(q[i] - q[i - 1]) / 1.6f); }
    }
  }
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const int k = p.arm == 4 ? 4 : min((int)p.arm, 8 - p.arm);
    const float h = p.u * armLen[p.arm], x = p.arm == 4 ? h : p.arm < 4 ? armLen[p.arm] - h : armLen[p.arm] + h;
    uint32_t c = B;
    for (int i = 0; i < n[k]; i++) c = colorMix(c, A, (R0 - fabsf(x - pos[k][i])) / 0.9f + 0.3f);
    for (int i = 1; i < n[k]; i++) if (power[k][i] > 0.05f) c = colorAdd(c, rgb(255, 240, 200, power[k][i] * bell(x - hit[k][i], 3.5f)));
    return c;
  });
}
static const char _data_BUMPER[] PROGMEM = "Bumper lights@!,!;!,!;;1;sx=128,ix=128";

// 2. Lights of A drop down the arms, smack into their partner at the stem and bounce back up, over B.
static void mode_bounce(void) {
  const double t = fxTime() * (0.75f + fxIntensity() * 0.5f);
  float height[5], impact[5];
  for (int k = 0; k < 5; k++) { // a ball kicked up from the joint, bouncing lower each time
    const float first = 2 * sqrtf(2 * (armLen[k] - 3) / 95), keep = 0.78f;
    float total = 0, d = first;
    for (int i = 0; i < 7; i++, d *= keep) total += d;
    float q = (float)fmod(t + k * 1.7, total), e = 1;
    height[k] = impact[k] = 0;
    for (int i = 0; i < 7; i++, e *= keep) {
      d = first * e;
      if (q < d) { const float f = q / d; height[k] = 4 * f * (1 - f) * e * e; impact[k] = expf(-q * 9) * e; break; }
      q -= d;
    }
  }
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const int k = p.arm == 4 ? 4 : min((int)p.arm, 8 - p.arm);
    const float h = p.u * armLen[p.arm], d = fabsf(h - 1.5f - height[k] * (armLen[p.arm] - 3));
    return colorAdd(colorMix(B, A, 3.3f - d), rgb(255, 240, 200, impact[k] * bell(h, 5)));
  });
}
static const char _data_BOUNCE[] PROGMEM = "Bouncing lights@!,!;!,!;;1;sx=128,ix=128";

// 5. One big ball of A bounces across a menorah lit in B.
static void mode_ball(void) {
  const double t = fxTime();
  const float bx = 0.34f * (zigzag(t * 0.13) * 2 - 1), by = 0.17f + 0.62f * fabsf(sinf(turn(t * 1.35))), size = strength(0.06f, 0.16f, 0.34f);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(B, A, edge(size - hypotf(p.x * WIDE - bx, p.y - by), 0.02f)); });
}
static const char _data_BALL[] PROGMEM = "Bouncing ball@!,!;!,!;;1;sx=128,ix=128";

// 7. A long stick of A hangs from the top and swings across the branches over B. Intensity makes it thicker.
static void mode_pendulum(void) {
  const double t = fxTime();
  const float w = strength(0.014f, 0.039f, 0.11f);
  float sn[8], cs[8];
  for (int i = 0; i < 8; i++) { const float a = 0.72f * cosf(turn((t - i * 0.035) * 1.7)); sn[i] = sinf(a); cs[i] = cosf(a); } // the stick and 7 fading copies
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float x = p.x * WIDE, y = p.y - 0.985f;
    float v = 0;
    for (int i = 0; i < 8; i++) {
      const float along = x * sn[i] - y * cs[i];
      if (along > -0.03f && along < 0.97f) v = max(v, edge(w - fabsf(x * cs[i] + y * sn[i]), 0.014f) * (i ? 0.45f * (1 - i / 8.0f) : 1));
    }
    return colorMix(B, A, v);
  });
}
static const char _data_PENDULUM[] PROGMEM = "Swinging pendulum@!,!;!,!;;1;sx=128,ix=128";

// Falling blocks: how each arm is cut into blocks, and when each step starts. One block per step comes down the stem.
// Once the stack passes a joint, that pair of arms gets a block from each tip on the same step.
constexpr int MOST_BLOCKS = 60;
struct Blocks {
  struct Cut { int n, from; float size, length; } cut[9];
  int steps = 0;
  float at[MOST_BLOCKS + 1], end, period;
  explicit Blocks(float block) {
    auto cutUp = [&](float length, int from) { const int n = max(2, (int)(length / block + 0.5f)); return Cut{n, from, length / n, length}; };
    cut[4] = cutUp(armLen[4], 0);
    for (int a = 0; a < 9; a++) {
      if (a != 4) cut[a] = cutUp(armLen[a], (int)ceilf(armStart[a] / cut[4].size));
      steps = max(steps, cut[a].from + cut[a].n);
    }
    steps = min(steps, (int)MOST_BLOCKS);
    at[0] = 0;
    for (int m = 0; m < steps; m++) at[m + 1] = at[m] + max(0.34f, 0.9f - 0.6f * m / steps); // speeds up like the game
    end = at[steps] + 0.5f;
    period = at[steps] + 3.2f;
  }
};

// 8. Blocks drop down the stem and stack up over B. When the stack reaches a branch, blocks fall from both tips too. Intensity makes smaller blocks.
static void mode_stack(void) {
  const Blocks blocks(9.5f - fxIntensity() * 6);
  const double t = fxTime();
  const float c = (float)fmod(t, blocks.period);
  const uint32_t B = colorB(), white = RGBW32(255, 255, 255, 0);
  uint32_t color[6]; // the theme without the background color
  int colors = 0, now = 0;
  for (int i = 0; i < shared.themeSize; i++) if (themeStep(i) != B) color[colors++] = themeStep(i);
  if (!colors) color[colors++] = colorA();
  const int first = (int)fmod(floor(t / blocks.period) * 3, colors);
  while (now < blocks.steps && c >= blocks.at[now + 1]) now++;
  paint([&](const Pixel& p) {
    const Blocks::Cut& arm = blocks.cut[p.arm];
    const float h = p.u * arm.length, gravity = p.arm == 4 ? 430 : 330;
    auto fall = [&](int k) { return sqrtf(2 * max(0.0f, arm.length - k * arm.size) / gravity); }; // seconds until block k lands
    uint32_t o = B;
    auto piece = [&](float low, int step) { o = colorMix(o, color[(step + first) % colors], (min(h - low, low + arm.size - h) - 0.35f) * 2 + 0.5f); };
    const int mine = min((int)(h / arm.size), arm.n - 1), step = min(mine + arm.from, blocks.steps - 1), falling = now - arm.from;
    const float age = c - blocks.at[step] - fall(mine);
    if (step < now || (step == now && age >= 0)) {
      piece(mine * arm.size, step);
      o = colorAdd(o, dim(white, 0.45f * expf(-age * 9)));
    }
    if (now < blocks.steps && falling >= 0 && falling < arm.n) {
      const float e = c - blocks.at[now];
      if (e < fall(falling)) piece(arm.length - 0.5f * gravity * e * e, now);
    }
    if (c > blocks.end) { // full: a flash wipes it away from the bottom up
      const float w = (c - blocks.end) / 1.1f - p.q;
      o = colorMix(o, B, smooth(w * 5));
      if (w > 0) o = colorAdd(o, dim(white, expf(-w * 7) * 0.8f));
    }
    return o;
  });
}
static const char _data_STACK[] PROGMEM = "Falling blocks@!,!;!,!;;1;sx=128,ix=128";

// 47. Big soft blobs of A rise, merge and split in B.
static void mode_blobs(void) {
  const double t = fxTime();
  const float bigger = strength(0, 0.025f, 0.055f);
  float x[5], y[5], size[5];
  for (int i = 0; i < 5; i++) {
    x[i] = 0.27f * sinf(turn(t * (0.23 + i * 0.05) + i * 2.1));
    y[i] = 0.5f + 0.5f * sinf(turn(t * (0.31 + i * 0.04) + i * 1.7));
    size[i] = squared(0.07f + 0.05f * hashOf(i + 3) + bigger);
  }
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    float v = 0;
    for (int i = 0; i < 5; i++) v += size[i] / (squared(p.x * WIDE - x[i]) + squared(p.y - y[i]) + 0.0004f);
    return colorMix(B, A, edge(v - 1, 0.25f));
  });
}
static const char _data_BLOBS[] PROGMEM = "Lava lamp@!,!;!,!;;1;sx=128,ix=128";

// 50. Two lights chase each other in a figure eight, over a dim B. Intensity makes them bigger.
static void mode_orbit(void) {
  const double t = fxTime();
  const float w = strength(0.035f, 0.075f, 0.16f);
  float x[11], y[11]; // the light and 10 fading copies behind it. The other light is the same, upside down and mirrored
  for (int i = 0; i < 11; i++) { const float q = turn(t * 1.2 - i * 0.085); x[i] = 0.33f * sinf(q); y[i] = 0.26f * sinf(2 * q); }
  const uint32_t A = colorA(), other = colorMix(colorB(), RGBW32(255, 255, 255, 0), 0.5f), back = dim(colorB(), 0.16f);
  paint([&](const Pixel& p) {
    const float px = p.x * WIDE, py = p.y - 0.62f;
    float a = 0, b = 0;
    for (int i = 0; i < 11; i++) {
      const float d1 = (squared(px - x[i]) + squared(py - y[i])) / (w * w), d2 = (squared(px + x[i]) + squared(py + y[i])) / (w * w), f = 1 - i / 11.0f;
      if (d1 < 8) a = max(a, f * expf(-d1));
      if (d2 < 8) b = max(b, f * expf(-d2));
    }
    return colorAdd(back, colorAdd(dim(A, a), dim(other, b)));
  });
}
static const char _data_ORBIT[] PROGMEM = "Orbiting lights@!,!;!,!;;1;sx=128,ix=128";

// 35. Each arm launches its own shooting light in A, over B. Intensity makes longer tails.
static void mode_comets(void) {
  const double t = fxTime();
  const float length = strength(0.1f, 0.45f, 1.2f), way = max(1.5f, 1 + length); // far enough for the whole tail to leave the arm
  float head[9];
  for (int a = 0; a < 9; a++) { const float r = hashOf(a + 3); head[a] = frac(t * (0.35f + r * 0.25f) + r * 5) * way; }
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float d = head[p.arm] - p.u;
    return colorMix(B, A, d >= 0 && d < length ? squared(1 - d / length) : 0);
  });
}
static const char _data_COMETS[] PROGMEM = "Comets@!,!;!,!;;1;sx=128,ix=128";

// 131. Soft spots pop up all over, each in a color of the theme. Intensity adds more.
static void mode_confetti(void) {
  const double t = fxTime();
  const float many = strength(0.1f, 0.6f, 1);
  const uint32_t back = dim(themeStep(0), 0.07f);
  paint([&](const Pixel& p) {
    const float q = p.u * armLen[p.arm] / 2.2f; // a spot is 2.2 inches
    const int c = (int)q, spot = p.arm * 97 + c;
    const double e = t * (0.22f + 0.2f * randomAt(spot, 0)) + randomAt(spot, 1) * 9;
    const int n = (int)floor(e);
    if (randomAt(spot, n * 2 + 2) >= many) return back;
    return colorMix(back, themeStep((int)(randomAt(spot, n * 2 + 3) * 60)), squared(sinf((float)PI * frac(e))) * smooth(2.4f - fabsf(q - c - 0.5f) * 4));
  });
}
static const char _data_CONFETTI[] PROGMEM = "Confetti@!,!;!,!;;1;sx=128,ix=128";

// ---- Along the arms and the flames ----

// 18. A pulse in A climbs the stem and splits at every branch, over a background of B.
static void mode_rise(void) {
  const float length = strength(0.05f, 0.39f, 1.2f), pulse = frac(fxTime() * 0.32) * max(1.5f, 1 + length);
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
  travelers(false, (int)(strength(1, 3, 7) + 0.5f), 105, 13);
}
static const char _data_TRAVEL[] PROGMEM = "Traveling light@!,!;!,!;;1;sx=128,ix=128";

// 26. Two lights climb together, one on each side, and meet at the stem every time. Intensity adds pairs.
static void mode_twins(void) {
  travelers(true, (int)(strength(1, 2, 5) + 0.5f), 70, 12);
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
  const float a = turn(fxTime() * 1.7) - (float)PI, k = strength(12, 3, 0.6f);
  const uint32_t A = colorA(), B = dim(colorB(), 0.15f);
  paint([&](const Pixel& p) { return colorMix(B, A, powf(max(0.0f, cosf(p.x * 1.7f - a)), k)); });
}
static const char _data_SPIN[] PROGMEM = "Dreidel spin@!,!;!,!;;1;sx=128,ix=128";

// 48. A dreidel in A spins and wobbles over B.
static void mode_dreidel(void) {
  const double t = fxTime();
  const float tilt = 0.16f * sinf(turn(t * 1.1)), cs = cosf(tilt), sn = sinf(tilt), dx = 0.05f * sinf(turn(t * 0.6));
  const float size = strength(0.7f, 1.3f, 1.6f), spin = (float)fmod(t * 1.6, 2);
  const uint32_t A = colorA(), B = colorB(), shade = colorMix(BLACK, A, 0.45f);
  paint([&](const Pixel& p) {
    const float a = p.x * WIDE, b = p.y - 0.6f, x = (a * cs + b * sn - dx) / size, y = (b * cs - a * sn) / size;
    const float w = y > 0.15f ? (y < 0.33f ? 0.035f : 0) : y > -0.1f ? 0.2f : y > -0.33f ? 0.2f * (y + 0.33f) / 0.23f : 0; // handle, body, point
    if (w <= 0) return B;
    const int side = (int)floorf(asinf(constrain(x / w, -1.0f, 1.0f)) / (float)PI * 2 + spin);
    return colorMix(B, (side & 1) ? A : shade, edge(w - fabsf(x), 0.015f));
  });
}
static const char _data_DREIDEL[] PROGMEM = "Spinning dreidel@!,!;!,!;;1;sx=128,ix=128";

// 66. A beam of A swings down from the shamash across every arm. Intensity makes it wider.
static void mode_lighthouse(void) {
  const float a = -(float)PI / 2 + sinf(turn(fxTime() * 0.9)) * 1.35f, w = strength(0.1f, 0.335f, 0.9f);
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(B, A, beam(p, 0, 1, a, w)); });
}
static const char _data_LIGHTHOUSE[] PROGMEM = "Shamash lighthouse@!,!;!,!;;1;sx=128,ix=128";

// 68. Two beams of A from the ground sway and cross over the menorah, over B. Intensity makes them wider.
static void mode_search(void) {
  const double t = fxTime();
  const float w = strength(0.05f, 0.13f, 0.32f), a = 1.05f + 0.42f * sinf(turn(t * 0.8)), b = (float)PI - 1.05f + 0.42f * sinf(turn(t * 0.63 + 1));
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(B, A, max(beam(p, -1.3f, -0.1f, a, w), beam(p, 1.3f, -0.1f, b, w))); });
}
static const char _data_SEARCH[] PROGMEM = "Searchlights@!,!;!,!;;1;sx=128,ix=128";

// The caterpillar's way through one round, in inches. At every joint it picks one of the 3 ways that aren't back, if it can one its own body isn't on.
// At a tip it comes out of the tip across, at the top of the stem out of the bottom, and the other way around. The same as crawl() in js/effects/moving.js
struct Crawl {
  struct Leg { uint8_t arm; float from, to, before; } leg[200]; // before = how far it crawled before this leg
  struct Apple { uint8_t arm; float at, eaten, since; } apple[20];
  int legs, apples;
  long number = -1;
  float height = 0, stem = 0, outer = 0; // of the menorah it was made for
  float unit, round;                     // an inch on the 10 ft one, how long a round is

  void go(int arm, float from, float to, float& d) { leg[legs++] = {(uint8_t)arm, from, to, d}; d += fabsf(to - from); }
  Leg legAt(float x) const { for (int i = 0; i < legs; i++) if (x < leg[i].before + fabsf(leg[i].to - leg[i].from)) return leg[i]; return leg[0]; }
  bool passed(int arm, float h, float low, float high) const {
    for (int i = 0; i < legs; i++) {
      const Leg& g = leg[i];
      const float v = g.before + fabsf(h - g.from);
      if (g.arm == arm && h >= min(g.from, g.to) && h <= max(g.from, g.to) && v > low && v < high) return true;
    }
    return false;
  }

  void make(long k) {
    if (k == number && height == fullHeight && stem == armLen[4] && outer == armLen[0]) return;
    number = k; height = fullHeight; stem = armLen[4]; outer = armLen[0];
    unit = fullHeight / 120; round = 1100 * unit;
    const float body = 90 * unit, *J = armStart;
    float used[9], d = 0; // used = when it was last on each road between two joints
    for (float& u : used) u = -1e9f;
    legs = apples = 0;
    int n = 0, back = 1;  // the joint it is at, the way it came from. Ways: 0 up, 1 down, 2 left, 3 right
    auto road = [&](int way) { return way > 1 ? 5 + n : way ? (n ? n : 4) : n + 1; };
    go(4, 0, J[0], d);
    for (int i = 0; d < round && legs < 198; i++) {
      const int r = (int)(hashOf((double)k * 31 + i * 7 + 2) * 4);
      int way = -1, any = -1;
      for (int q = 0; q < 4 && way < 0; q++) {
        const int w = (r + q) & 3;
        if (w == back) continue;
        if (any < 0) any = w;
        if (d - used[road(w)] > body) way = w;
      }
      if (way < 0) way = any;
      const int id = road(way);
      if (way > 1) { const int a = way == 2 ? n : 8 - n; go(a, 0, armLen[a], d); go(8 - a, armLen[a], 0, d); }
      else if (!way) { if (n < 3) { go(4, J[n], J[n + 1], d); n++; } else { go(4, J[3], stem, d); go(4, 0, J[0], d); n = 0; } }
      else if (n) { go(4, J[n], J[n - 1], d); n--; }
      else { go(4, J[0], 0, d); go(4, stem, J[3], d); n = 3; }
      used[id] = d;
      back = way ^ 1;
    }
    float since = 0;
    for (int i = 0; i < 20; i++) {
      float x = 0, h = 0;
      int a = 0;
      for (int q = 0; q < 20; q++) { // somewhere ahead that it doesn't pass before
        x = since + (50 + 55 * hashOf((double)k * 13 + i * 5 + 3) + q * 13) * unit;
        const Leg g = legAt(x);
        a = g.arm;
        h = g.from + (x - g.before) * (g.to > g.from ? 1 : -1);
        if (h > 3 * unit && h < armLen[a] - 3 * unit && !passed(a, h, since - body, x - 0.1f * unit)) break;
      }
      if (x > round - 70 * unit) break;
      apple[apples++] = {(uint8_t)a, h, x, since};
      since = x;
    }
  }
};
static Crawl crawl; // too big for the stack

// 135. A caterpillar in the colors of the theme crawls around on light green, eats apples and gets longer, like in the old phone game. Intensity makes it grow faster.
static void mode_worm(void) {
  const double t = fxTime(), rounds = t * 30 / 1100;
  crawl.make((long)floor(rounds));
  const float U = crawl.unit, head = frac(rounds) * crawl.round, grow = strength(3, 8, 15) * U, left = clamp1((crawl.round - head) / (25 * U));
  float length = 10 * U, eaten[20];
  int meals = 0;
  const Crawl::Apple* next = nullptr;
  for (int i = 0; i < crawl.apples; i++) {
    const Crawl::Apple& a = crawl.apple[i];
    if (head >= a.eaten) { length += grow * smooth((head - a.eaten) / (8 * U)); eaten[meals++] = a.eaten; }
    else if (head >= a.since) next = &a;
  }
  const float size = next ? 2.4f * U * smooth((head - next->since) / (6 * U)) : 0;
  int first = crawl.legs, last = -1; // only the legs that its body is on
  for (int i = 0; i < crawl.legs; i++) {
    const Crawl::Leg& g = crawl.leg[i];
    if (g.before > head + U || g.before + fabsf(g.to - g.from) < head - length - U) continue;
    first = min(first, i);
    last = i;
  }
  const uint32_t face = colorMix(themeStep(0), RGBW32(255, 255, 255, 0), 0.6f), red = RGBW32(255, 0, 0, 0), swallowed = RGBW32(255, 40, 10, 0);
  paintEach([&](const Pixel& p, unsigned n) {
    const float h = p.u * armLen[p.arm];
    uint32_t o = rgb(100, 190, 80, 0.75f + 0.25f * randomAt(n, 1));
    if (next && p.arm == next->arm) o = colorMix(o, red, (size - fabsf(h - next->at)) / (0.8f * U) + 0.5f);
    float b = 1e9f; // how far behind its nose
    for (int i = first; i <= last; i++) {
      const Crawl::Leg& g = crawl.leg[i];
      if (g.arm != p.arm || h < min(g.from, g.to) || h > max(g.from, g.to)) continue;
      const float q = head - g.before - fabsf(h - g.from);
      if (q > -U && q < length + U) b = min(b, q);
    }
    if (b > 1e8f) return o;
    const float f = b / (3.2f * U);
    const int piece = max(0, (int)floorf(f));
    const float e = f - piece;
    uint32_t c = dim(piece ? themeStep(piece) : face, 0.15f + 0.85f * smooth(min(e, 1 - e) * 5)); // round pieces, a light head
    for (int i = 0; i < meals; i++) if (fabsf(head - b - eaten[i]) < 7 * U) c = colorMix(c, swallowed, 0.8f * bell(head - b - eaten[i], 1.6f * U) * clamp1((head - eaten[i]) / (3 * U)));
    return colorMix(o, c, clamp1(b / (0.8f * U) + 0.5f) * clamp1((length - b) / (0.8f * U) + 0.5f) * left);
  });
}
static const char _data_WORM[] PROGMEM = "Caterpillar@!,!;!,!;;1;sx=128,ix=128";
