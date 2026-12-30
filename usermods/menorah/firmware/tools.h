#pragma once
// Count LEDs, self-test and line up the lights: what the page asked for

/*
 * The tools on the Advanced page light the real strips, whatever the lights were doing. Settings are not touched.
 * POST /tool  s=8&n=20    Count LEDs: the first 20 of section 8
 *             t=12        Self-test, step 12. 0-8 = one bulb, then 4 steps for each arm: red, green, blue, white
 *             s=8&v=...   Line up the lights: a level line on the whole menorah, section 8 in yellow. v = the settings being tried, see readAdjust
 *             nothing     stop
 * The page repeats this every 2 seconds. If it goes quiet, the menorah goes back to normal by itself.
 * While counting or lining up, the section's line is made longer than its set length, so a longer strip works too. That is never saved.
 */
constexpr uint32_t TOOL_TIMEOUT = 10000;
constexpr int TEST_STEPS = 9 + 9 * 4;
enum ToolKind : uint8_t { NO_TOOL, COUNT, TEST, LINE_UP };
struct Tool { uint8_t kind = NO_TOOL; int8_t section = 0; uint16_t n = 0; uint32_t at = 0; };
static Tool toolAsked;                  // set by the request, carried out by the loop
static Adjust triedAsked[SECTIONS];     // for LINE_UP
static volatile bool triedNew = false;
static volatile bool oneStrip = true;   // on the bench: one strip that isn't a whole menorah
static volatile bool bulbFirst = false; // that strip starts with a bulb
