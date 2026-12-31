#pragma once
// Made by make_page.py from page/effects.json. Do not edit.
// How each effect starts, every time it is turned on: speed and intensity as WLED has them (128 = 50%), 0 = it has no such setting.
// top = how many times faster than normal it is at 100%. suits = which themes the demo shows it in, see demo.h
// cycle = seconds at normal speed until the picture starts over, for effect_draw.h. Or the round of the demo, or as long as its stripes take, or it never does: random
enum Suits : uint8_t { ITS_OWN, CLASSY, FUN, FULL, TWO_COLORS, FIRE_ICE };
constexpr float RANDOM = 0, ITS_ROUND = -1, ITS_STRIPES = -2;
struct Start { uint8_t id; float top; uint8_t speed, intensity; Suits suits; float cycle; };
static const Start STARTS[] = {
  {1, 4.0f, 128, 128, FUN, RANDOM}, // Bumper lights
  {2, 1.85f, 128, 128, FUN, RANDOM}, // Bouncing lights
  {5, 4.0f, 128, 128, FUN, RANDOM}, // Bouncing ball
  {7, 4.0f, 128, 128, FUN, 3.696f}, // Swinging pendulum
  {8, 4.0f, 128, 128, FUN, ITS_ROUND}, // Falling blocks
  {9, 4.0f, 0, 0, CLASSY, RANDOM}, // Solid
  {10, 6.0f, 128, 0, CLASSY, 4.1888f}, // Breathe
  {11, 8.0f, 128, 128, ITS_OWN, 6.2832f}, // Golden glow
  {14, 4.0f, 0, 0, FULL, RANDOM}, // Left and right
  {15, 8.0f, 128, 128, CLASSY, RANDOM}, // Aurora
  {18, 4.0f, 128, 128, CLASSY, ITS_ROUND}, // Rise to the flames
  {19, 8.0f, 128, 0, TWO_COLORS, ITS_ROUND}, // Count the nights
  {21, 1.85f, 128, 128, ITS_OWN, ITS_ROUND}, // Charge up
  {24, 4.0f, 128, 128, FUN, ITS_ROUND}, // Traveling light
  {25, 8.0f, 128, 0, FULL, ITS_ROUND}, // Painter
  {26, 4.0f, 128, 128, FUN, ITS_ROUND}, // Twin travelers
  {28, 4.0f, 128, 128, FUN, 3.696f}, // Dreidel spin
  {35, 4.0f, 128, 128, FUN, RANDOM}, // Comets
  {39, 4.0f, 128, 128, ITS_OWN, RANDOM}, // God Bless America
  {41, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Diamonds
  {44, 8.0f, 128, 0, FULL, 7.854f}, // Turning halves
  {45, 4.0f, 128, 128, FULL, RANDOM}, // Kaleidoscope
  {47, 6.0f, 128, 128, FUN, RANDOM}, // Lava lamp
  {48, 4.0f, 128, 128, TWO_COLORS, RANDOM}, // Spinning dreidel
  {50, 6.0f, 128, 128, FUN, 5.236f}, // Orbiting lights
  {52, 8.0f, 128, 128, ITS_OWN, ITS_ROUND}, // Growing tree
  {56, 6.0f, 128, 128, ITS_OWN, RANDOM}, // Galaxy
  {58, 4.0f, 128, 128, ITS_OWN, RANDOM}, // Bubbles
  {59, 6.0f, 128, 128, ITS_OWN, RANDOM}, // Meteor shower
  {60, 1.85f, 128, 128, ITS_OWN, ITS_ROUND}, // Fireworks
  {65, 4.0f, 128, 128, FULL, RANDOM}, // Palette rays
  {66, 4.0f, 128, 128, CLASSY, 6.9813f}, // Shamash lighthouse
  {68, 4.0f, 128, 128, CLASSY, RANDOM}, // Searchlights
  {70, 4.0f, 128, 0, ITS_OWN, ITS_ROUND}, // Volcano
  {71, 1.85f, 128, 128, ITS_OWN, RANDOM}, // Bonfire
  {72, 1.85f, 128, 128, ITS_OWN, RANDOM}, // Every arm burning
  {73, 6.0f, 128, 128, ITS_OWN, RANDOM}, // Lava flow
  {74, 4.0f, 128, 128, ITS_OWN, RANDOM}, // Embers
  {77, 1.85f, 128, 128, FIRE_ICE, RANDOM}, // Fire in your colors
  {79, 4.0f, 128, 128, ITS_OWN, ITS_ROUND}, // Crashing wave
  {80, 4.0f, 128, 128, ITS_OWN, RANDOM}, // Waterfall
  {81, 4.0f, 128, 128, ITS_OWN, 20.0f}, // Fountain
  {82, 4.0f, 128, 128, ITS_OWN, RANDOM}, // Raindrops
  {83, 4.0f, 128, 128, ITS_OWN, RANDOM}, // Underwater
  {92, 8.0f, 128, 128, FULL, 14.2857f}, // Colors in a spiral
  {95, 8.0f, 128, 128, ITS_OWN, RANDOM}, // Northern lights
  {101, 4.0f, 128, 128, FULL, 6.6667f}, // Colors on a diagonal
  {103, 8.0f, 128, 128, FULL, 8.3333f}, // Colors in a pinwheel
  {104, 8.0f, 128, 0, FULL, 10.0f}, // Colors arm by arm
  {105, 8.0f, 128, 128, FULL, 8.3333f}, // Colors in nested Vs
  {107, 4.0f, 128, 128, FULL, 6.6667f}, // Colors up and down
  {109, 6.0f, 128, 0, FULL, ITS_ROUND}, // Color fade
  {110, 5.0f, 128, 0, FULL, ITS_ROUND}, // Colors one by one
  {111, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes up
  {112, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes up, smooth
  {113, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes down
  {114, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes down, smooth
  {115, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes right
  {116, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes right, smooth
  {117, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes left
  {118, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes left, smooth
  {119, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes out to the sides
  {120, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes out to the sides, smooth
  {121, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes out up and down
  {122, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Stripes out up and down, smooth
  {123, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Circles out
  {124, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Circles out, smooth
  {125, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Circles in
  {126, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Circles in, smooth
  {127, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Arrows up
  {128, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Arrows up, smooth
  {129, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Arrows down
  {130, 4.0f, 128, 128, FULL, ITS_STRIPES}, // Arrows down, smooth
  {131, 6.0f, 128, 128, FULL, RANDOM}, // Confetti
  {132, 4.0f, 128, 128, CLASSY, RANDOM}, // Glitter
  {135, 4.0f, 128, 128, FUN, ITS_ROUND}, // Caterpillar
  {137, 4.0f, 128, 128, FUN, ITS_ROUND}, // Marbles
  {138, 4.0f, 128, 128, FULL, ITS_ROUND}, // Mixing paint
  {140, 4.0f, 128, 128, FUN, RANDOM}, // Ball pit
};
