#pragma once
// Made by make_page.py from page/effects.json. Do not edit.
// How each effect starts, every time it is turned on: speed and intensity as WLED has them (128 = 50%), 0 = it has no such setting.
// top = how many times faster than normal it is at 100%
struct Start { uint8_t id; float top; uint8_t speed, intensity; };
static const Start STARTS[] = {
  {1, 4.0f, 128, 128}, // Bumper lights
  {2, 1.85f, 128, 128}, // Bouncing lights
  {5, 4.0f, 128, 128}, // Bouncing ball
  {7, 4.0f, 128, 128}, // Swinging pendulum
  {8, 4.0f, 128, 128}, // Falling blocks
  {9, 4.0f, 0, 0}, // Solid
  {10, 6.0f, 128, 0}, // Breathe
  {11, 8.0f, 128, 128}, // Golden glow
  {14, 4.0f, 0, 0}, // Left and right
  {15, 8.0f, 128, 128}, // Aurora
  {18, 4.0f, 128, 128}, // Rise to the flames
  {19, 8.0f, 128, 0}, // Count the nights
  {21, 1.85f, 128, 128}, // Charge up
  {24, 4.0f, 128, 128}, // Traveling light
  {25, 8.0f, 128, 0}, // Painter
  {26, 4.0f, 128, 128}, // Twin travelers
  {28, 4.0f, 128, 128}, // Dreidel spin
  {35, 4.0f, 128, 128}, // Comets
  {39, 4.0f, 128, 128}, // God Bless America
  {41, 4.0f, 128, 128}, // Diamonds
  {44, 8.0f, 128, 0}, // Turning halves
  {45, 4.0f, 128, 128}, // Kaleidoscope
  {47, 6.0f, 128, 128}, // Lava lamp
  {48, 4.0f, 128, 128}, // Spinning dreidel
  {50, 6.0f, 128, 128}, // Orbiting lights
  {52, 8.0f, 128, 128}, // Growing tree
  {56, 6.0f, 128, 128}, // Galaxy
  {58, 4.0f, 128, 128}, // Bubbles
  {59, 6.0f, 128, 128}, // Meteor shower
  {60, 1.85f, 128, 128}, // Fireworks
  {65, 4.0f, 128, 128}, // Palette rays
  {66, 4.0f, 128, 128}, // Shamash lighthouse
  {68, 4.0f, 128, 128}, // Searchlights
  {70, 4.0f, 128, 0}, // Volcano
  {71, 1.85f, 128, 128}, // Bonfire
  {72, 1.85f, 128, 128}, // Every arm burning
  {73, 6.0f, 128, 128}, // Lava flow
  {74, 4.0f, 128, 128}, // Embers
  {77, 1.85f, 128, 128}, // Fire in your colors
  {79, 4.0f, 128, 128}, // Crashing wave
  {80, 4.0f, 128, 128}, // Waterfall
  {81, 4.0f, 128, 128}, // Fountain
  {82, 4.0f, 128, 128}, // Raindrops
  {83, 4.0f, 128, 128}, // Underwater
  {92, 8.0f, 128, 128}, // Colors in a spiral
  {95, 8.0f, 128, 128}, // Northern lights
  {101, 4.0f, 128, 128}, // Colors on a diagonal
  {103, 8.0f, 128, 128}, // Colors in a pinwheel
  {104, 8.0f, 128, 0}, // Colors arm by arm
  {105, 8.0f, 128, 128}, // Colors in nested Vs
  {107, 4.0f, 128, 128}, // Colors up and down
  {109, 6.0f, 128, 0}, // Color fade
  {110, 5.0f, 128, 0}, // Colors one by one
  {111, 4.0f, 128, 128}, // Stripes up
  {112, 4.0f, 128, 128}, // Stripes up, smooth
  {113, 4.0f, 128, 128}, // Stripes down
  {114, 4.0f, 128, 128}, // Stripes down, smooth
  {115, 4.0f, 128, 128}, // Stripes right
  {116, 4.0f, 128, 128}, // Stripes right, smooth
  {117, 4.0f, 128, 128}, // Stripes left
  {118, 4.0f, 128, 128}, // Stripes left, smooth
  {119, 4.0f, 128, 128}, // Stripes out to the sides
  {120, 4.0f, 128, 128}, // Stripes out to the sides, smooth
  {121, 4.0f, 128, 128}, // Stripes out up and down
  {122, 4.0f, 128, 128}, // Stripes out up and down, smooth
  {123, 4.0f, 128, 128}, // Circles out
  {124, 4.0f, 128, 128}, // Circles out, smooth
  {125, 4.0f, 128, 128}, // Circles in
  {126, 4.0f, 128, 128}, // Circles in, smooth
  {127, 4.0f, 128, 128}, // Arrows up
  {128, 4.0f, 128, 128}, // Arrows up, smooth
  {129, 4.0f, 128, 128}, // Arrows down
  {130, 4.0f, 128, 128}, // Arrows down, smooth
  {131, 6.0f, 128, 128}, // Confetti
  {132, 4.0f, 128, 128}, // Glitter
  {135, 4.0f, 128, 128}, // Caterpillar
};
