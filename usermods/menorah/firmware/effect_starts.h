#pragma once
// Made by make_page.py from page/effects.json. Do not edit.
// How each effect starts, every time it is turned on: speed and intensity as WLED has them (128 = 50%), 0 = it has no such setting.
// top = how many times faster than normal it is at 100%. suits = which themes the demo shows it in, see demo.h
enum Suits : uint8_t { ITS_OWN, CLASSY, FUN, FULL, TWO_COLORS, FIRE_ICE };
struct Start { uint8_t id; float top; uint8_t speed, intensity; Suits suits; };
static const Start STARTS[] = {
  {1, 4.0f, 128, 128, FUN}, // Bumper lights
  {2, 1.85f, 128, 128, FUN}, // Bouncing lights
  {5, 4.0f, 128, 128, FUN}, // Bouncing ball
  {7, 4.0f, 128, 128, FUN}, // Swinging pendulum
  {8, 4.0f, 128, 128, FUN}, // Falling blocks
  {9, 4.0f, 0, 0, CLASSY}, // Solid
  {10, 6.0f, 128, 0, CLASSY}, // Breathe
  {11, 8.0f, 128, 128, ITS_OWN}, // Golden glow
  {14, 4.0f, 0, 0, FULL}, // Left and right
  {15, 8.0f, 128, 128, CLASSY}, // Aurora
  {18, 4.0f, 128, 128, CLASSY}, // Rise to the flames
  {19, 8.0f, 128, 0, TWO_COLORS}, // Count the nights
  {21, 1.85f, 128, 128, ITS_OWN}, // Charge up
  {24, 4.0f, 128, 128, FUN}, // Traveling light
  {25, 8.0f, 128, 0, FULL}, // Painter
  {26, 4.0f, 128, 128, FUN}, // Twin travelers
  {28, 4.0f, 128, 128, FUN}, // Dreidel spin
  {35, 4.0f, 128, 128, FUN}, // Comets
  {39, 4.0f, 128, 128, ITS_OWN}, // God Bless America
  {41, 4.0f, 128, 128, FULL}, // Diamonds
  {44, 8.0f, 128, 0, FULL}, // Turning halves
  {45, 4.0f, 128, 128, FULL}, // Kaleidoscope
  {47, 6.0f, 128, 128, FUN}, // Lava lamp
  {48, 4.0f, 128, 128, TWO_COLORS}, // Spinning dreidel
  {50, 6.0f, 128, 128, FUN}, // Orbiting lights
  {52, 8.0f, 128, 128, ITS_OWN}, // Growing tree
  {56, 6.0f, 128, 128, ITS_OWN}, // Galaxy
  {58, 4.0f, 128, 128, ITS_OWN}, // Bubbles
  {59, 6.0f, 128, 128, ITS_OWN}, // Meteor shower
  {60, 1.85f, 128, 128, ITS_OWN}, // Fireworks
  {65, 4.0f, 128, 128, FULL}, // Palette rays
  {66, 4.0f, 128, 128, CLASSY}, // Shamash lighthouse
  {68, 4.0f, 128, 128, CLASSY}, // Searchlights
  {70, 4.0f, 128, 0, ITS_OWN}, // Volcano
  {71, 1.85f, 128, 128, ITS_OWN}, // Bonfire
  {72, 1.85f, 128, 128, ITS_OWN}, // Every arm burning
  {73, 6.0f, 128, 128, ITS_OWN}, // Lava flow
  {74, 4.0f, 128, 128, ITS_OWN}, // Embers
  {77, 1.85f, 128, 128, FIRE_ICE}, // Fire in your colors
  {79, 4.0f, 128, 128, ITS_OWN}, // Crashing wave
  {80, 4.0f, 128, 128, ITS_OWN}, // Waterfall
  {81, 4.0f, 128, 128, ITS_OWN}, // Fountain
  {82, 4.0f, 128, 128, ITS_OWN}, // Raindrops
  {83, 4.0f, 128, 128, ITS_OWN}, // Underwater
  {92, 8.0f, 128, 128, FULL}, // Colors in a spiral
  {95, 8.0f, 128, 128, ITS_OWN}, // Northern lights
  {101, 4.0f, 128, 128, FULL}, // Colors on a diagonal
  {103, 8.0f, 128, 128, FULL}, // Colors in a pinwheel
  {104, 8.0f, 128, 0, FULL}, // Colors arm by arm
  {105, 8.0f, 128, 128, FULL}, // Colors in nested Vs
  {107, 4.0f, 128, 128, FULL}, // Colors up and down
  {109, 6.0f, 128, 0, FULL}, // Color fade
  {110, 5.0f, 128, 0, FULL}, // Colors one by one
  {111, 4.0f, 128, 128, FULL}, // Stripes up
  {112, 4.0f, 128, 128, FULL}, // Stripes up, smooth
  {113, 4.0f, 128, 128, FULL}, // Stripes down
  {114, 4.0f, 128, 128, FULL}, // Stripes down, smooth
  {115, 4.0f, 128, 128, FULL}, // Stripes right
  {116, 4.0f, 128, 128, FULL}, // Stripes right, smooth
  {117, 4.0f, 128, 128, FULL}, // Stripes left
  {118, 4.0f, 128, 128, FULL}, // Stripes left, smooth
  {119, 4.0f, 128, 128, FULL}, // Stripes out to the sides
  {120, 4.0f, 128, 128, FULL}, // Stripes out to the sides, smooth
  {121, 4.0f, 128, 128, FULL}, // Stripes out up and down
  {122, 4.0f, 128, 128, FULL}, // Stripes out up and down, smooth
  {123, 4.0f, 128, 128, FULL}, // Circles out
  {124, 4.0f, 128, 128, FULL}, // Circles out, smooth
  {125, 4.0f, 128, 128, FULL}, // Circles in
  {126, 4.0f, 128, 128, FULL}, // Circles in, smooth
  {127, 4.0f, 128, 128, FULL}, // Arrows up
  {128, 4.0f, 128, 128, FULL}, // Arrows up, smooth
  {129, 4.0f, 128, 128, FULL}, // Arrows down
  {130, 4.0f, 128, 128, FULL}, // Arrows down, smooth
  {131, 6.0f, 128, 128, FULL}, // Confetti
  {132, 4.0f, 128, 128, CLASSY}, // Glitter
  {135, 4.0f, 128, 128, FUN}, // Caterpillar
  {137, 4.0f, 128, 128, FUN}, // Marbles
  {138, 4.0f, 128, 128, FULL}, // Mixing paint
  {140, 4.0f, 128, 128, ITS_OWN}, // Ball pit
};
