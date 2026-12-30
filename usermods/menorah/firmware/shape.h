#pragma once
// The menorah's shape: sizes, sections, LED counts, and where every LED is

struct Section {
  uint8_t  arm;      // 0-8, left to right from the front. 4 = stem
  uint16_t count;    // LEDs, not counting the bulb
  bool     bulb;     // pixel 0 is a flame bulb
  bool     tipFirst; // the strip starts at the flame end
};

struct Model {
  float height, halfWidth, tip, angle; // inches, degrees
  uint8_t sections;
  Section s[10];
};

// Night 1 is at the far right from the front. LED counts are ESTIMATES until the real strips are counted.
static const Model MODELS[] = {
  { 120.0f, 46.0f, 105.0f, 39.5f, 10, {          // 10 ft: two-section stem
    {8,110,true,true}, {7,83,true,true}, {6,55,true,true}, {5,28,true,true},
    {3,28,true,true},  {2,55,true,true}, {1,83,true,true}, {0,110,true,true},
    {4,143,false,false}, {4,18,true,true} } },
  { 72.0f, 27.5f, 61.0f, 39.5f, 9, {             // 6 ft: one-piece stem
    {8,66,true,true}, {7,49,true,true}, {6,33,true,true}, {5,16,true,true},
    {3,16,true,true}, {2,33,true,true}, {1,49,true,true}, {0,66,true,true},
    {4,92,true,true} } },
};
static const uint8_t NIGHT_OF_ARM[9] = {8, 7, 6, 5, 0, 4, 3, 2, 1}; // 0 = shamash

struct Pixel {
  float x;       // -1 left to 1 right
  float y;       // 0 ground to 1 full height
  float q;       // distance the light travels from the foot of the stem, 0-1
  float u;       // how far up its own branch or stem, 0-1
  uint8_t arm;
  bool bulb;
};

static std::vector<Pixel> pixels;
static float armLen[9], armStart[9], armY0[9]; // inches: length, distance from the foot to where it joins, height of the joint
static float fullHeight = 120;                 // inches
static uint8_t night = 1;                      // 0-8
