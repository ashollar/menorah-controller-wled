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

// 3. The two outer arms are the fork. A light is pulled down the stem, trembles, then snaps up and bursts out of every branch.
static void mode_sling(void) {
  const double time = fxTime();
  const float t = (float)fmod(time, 6), z = fxIntensity();
  const float shake = turn(time * 38), wave = turn(time * 18);
  const float joint = armY0[0] - armY0[4], farthest = armStart[0] + armLen[0], pw = 0.75f + z * 0.5f;
  const uint32_t A = colorA(), B = colorB();
  if (t < 2.75f) {
    const float k = 1 - powf(1 - min(1.0f, t / 2.2f), 2.2f);
    const float ball = joint - (joint - 6) * k + (t > 1.5f ? 0.7f * sinf(shake) * (t - 1.5f) : 0);
    paint([&](const Pixel& p) {
      const float h = p.u * armLen[4];
      float v = 0, w = 0;
      if (p.arm == 0 || p.arm == 8) v = clamp1(0.25f + 0.85f * k) * (1 - 0.18f * k * (0.5f + 0.5f * sinf(p.u * 30 + wave)));
      if (p.arm == 4) {
        if (h > ball && h < joint) v = 0.35f + 0.5f * k;
        v = max(v, edge(3.6f - fabsf(h - ball), 1));
        w = k * 0.35f * bell(h - ball, 1.6f);
      }
      return colorAdd(colorMix(B, A, v), rgb(255, 255, 255, w));
    });
    return;
  }
  const float e = t - 2.75f, front = 6 + 330 * pw * (1 - expf(-e * 1.7f)) / 1.7f * 1.15f, hit = e - 0.52f / pw;
  const float fade = 1.9f * expf(-max(0.0f, e - 0.45f) * 1.1f), empty = 0.5f * expf(-e * 2.2f);
  paint([&](const Pixel& p) {
    const float d = front - (armStart[p.arm] + p.u * armLen[p.arm]);
    float v = d > 0 ? clamp1(fade * expf(-d / (12 + 72 * z))) : d > -3 ? 1 : 0;
    if (hit > 0) v = max(v, clamp1(2.2f * expf(-hit * 1.35f - (1 - p.u) * armLen[p.arm] / (14 + 26 * hit))));
    if ((p.arm == 0 || p.arm == 8) && e < 1.6f) v = max(v, empty * (0.5f + 0.5f * sinf(p.u * 16 - e * 17)));
    return colorAdd(colorMix(B, A, v), rgb(255, 255, 255, front < farthest + 8 ? 0.6f * bell(d - 1.5f, 2.2f) : 0));
  });
}
static const char _data_SLING[] PROGMEM = "Slingshot@!,!;!,!;;1;sx=128,ix=128";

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
