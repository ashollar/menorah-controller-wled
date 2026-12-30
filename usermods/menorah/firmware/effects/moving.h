#pragma once
// Things that move and bounce. In every effect: A = main color, B = background, t = time, z = intensity 0-1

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
  const float bx = 0.34f * (zigzag(t * 0.13) * 2 - 1), by = 0.17f + 0.62f * fabsf(sinf(turn(t * 1.35))), size = 0.1f + fxIntensity() * 0.12f;
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(B, A, edge(size - hypotf(p.x * WIDE - bx, p.y - by), 0.02f)); });
}
static const char _data_BALL[] PROGMEM = "Bouncing ball@!,!;!,!;;1;sx=128,ix=128";

// 7. A long stick of A hangs from the top and swings across the branches over B. Intensity makes it thicker.
static void mode_pendulum(void) {
  const double t = fxTime();
  const float w = 0.024f + fxIntensity() * 0.03f;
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

// 48. A dreidel in A spins and wobbles over B.
static void mode_dreidel(void) {
  const double t = fxTime();
  const float tilt = 0.16f * sinf(turn(t * 1.1)), cs = cosf(tilt), sn = sinf(tilt), dx = 0.05f * sinf(turn(t * 0.6));
  const float size = 1.05f + fxIntensity() * 0.5f, spin = (float)fmod(t * 1.6, 2);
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

// 35. Each arm launches its own shooting light in A, over B. Intensity makes longer tails.
static void mode_comets(void) {
  const double t = fxTime();
  const float length = 0.2f + fxIntensity() * 0.5f;
  float head[9];
  for (int a = 0; a < 9; a++) { const float r = hashOf(a + 3); head[a] = frac(t * (0.35f + r * 0.25f) + r * 5) * 1.5f; }
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) {
    const float d = head[p.arm] - p.u;
    return colorMix(B, A, d >= 0 && d < length ? squared(1 - d / length) : 0);
  });
}
static const char _data_COMETS[] PROGMEM = "Comets@!,!;!,!;;1;sx=128,ix=128";

// 39. A waving flag: stars on blue at the upper left, red and white stripes. Fixed colors. Intensity makes more stars twinkle.
static void mode_america(void) {
  const double t = fxTime();
  const float stars = 0.1f + fxIntensity() * 0.2f, wind = turn(t * 2.4);
  const uint32_t white = RGBW32(255, 255, 255, 0), red = RGBW32(255, 0, 0, 0), blue = RGBW32(0, 20, 255, 0);
  paintEach([&](const Pixel& p, unsigned i) {
    const float w = 0.72f + 0.28f * sinf(p.x * 5 - wind + p.y * 2);
    if (p.x < -0.02f && p.y > 0.62f) {
      const float r = randomAt(i, 1), twinkle = randomAt(i, 2) < stars ? max(0.0f, sinf(frac(t * (0.25f + r * 0.3f) + r * 9) * (float)TWO_PI)) : 0;
      return colorMix(dim(blue, w), white, twinkle * twinkle);
    }
    return dim(((int)floorf((p.y + 0.012f * sinf(p.x * 5 - wind)) * 13) & 1) ? white : red, w);
  });
}
static const char _data_AMERICA[] PROGMEM = "God Bless America@!,!;;;1;sx=128,ix=128";

// 47. Big soft blobs of A rise, merge and split in B.
static void mode_blobs(void) {
  const double t = fxTime();
  const float z = fxIntensity();
  float x[5], y[5], size[5];
  for (int i = 0; i < 5; i++) {
    x[i] = 0.27f * sinf(turn(t * (0.23 + i * 0.05) + i * 2.1));
    y[i] = 0.5f + 0.5f * sinf(turn(t * (0.31 + i * 0.04) + i * 1.7));
    size[i] = squared(0.07f + 0.05f * hashOf(i + 3) + z * 0.05f);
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
  const float w = 0.05f + fxIntensity() * 0.05f;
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

// 68. Two beams of A from the ground sway and cross over the menorah, over B. Intensity makes them wider.
static void mode_search(void) {
  const double t = fxTime();
  const float w = 0.07f + fxIntensity() * 0.12f, a = 1.05f + 0.42f * sinf(turn(t * 0.8)), b = (float)PI - 1.05f + 0.42f * sinf(turn(t * 0.63 + 1));
  const uint32_t A = colorA(), B = colorB();
  paint([&](const Pixel& p) { return colorMix(B, A, max(beam(p, -1.3f, -0.1f, a, w), beam(p, 1.3f, -0.1f, b, w))); });
}
static const char _data_SEARCH[] PROGMEM = "Searchlights@!,!;!,!;;1;sx=128,ix=128";

// 131. Soft spots pop up all over, each in a color of the theme. Intensity adds more.
static void mode_confetti(void) {
  const double t = fxTime();
  const float many = 0.25f + 0.7f * fxIntensity();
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
