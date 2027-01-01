#pragma once
// Remembers where in the code a crash was, for the log (logbook.h). WLED's build leaves out Espressif's own way of doing that.

/*
 * The linker puts our function in front of Espressif's crash handler (-Wl,--wrap=esp_panic_handler in platformio_override.ini). It writes down the addresses
 * and then lets theirs go on: that restarts the board, as always. The memory it writes to survives a restart, not a power loss.
 * In a crash the flash can't always be read, so this may only use what is in the fast memory (IRAM_ATTR), and nothing of Arduino.
 */
constexpr uint32_t CRASH_MAGIC = 0x43525348;
constexpr int CRASH_DEPTH = 16;
struct Crash {
  uint32_t magic;
  uint32_t n, at[CRASH_DEPTH]; // the first is where it was, the others who called that
  char reason[48];
};
RTC_NOINIT_ATTR static Crash crash;
static bool nextCrash(Crash& c) { // true once
  if (crash.magic != CRASH_MAGIC || !crash.n || crash.n > CRASH_DEPTH) return false;
  crash.magic = 0; // so it is not told again after the next one
  c = crash;
  c.reason[sizeof(c.reason) - 1] = 0;
  return true;
}

#ifdef ESP_PLATFORM
#include "esp_private/panic_internal.h"
#include "esp_debug_helpers.h"
#include "freertos/xtensa_context.h"
extern "C" void __real_esp_panic_handler(panic_info_t* info);
extern "C" void IRAM_ATTR __wrap_esp_panic_handler(panic_info_t* info) {
  crash.magic = 0;
  if (info && info->frame) {
    auto clean = [](uint32_t pc) __attribute__((always_inline)) { return (pc & 0x80000000 ? (pc & 0x3FFFFFFF) | 0x40000000 : pc) - 3; }; // the calling instruction, not the one after it
    const XtExcFrame* f = (const XtExcFrame*)info->frame;
    esp_backtrace_frame_t b = {};
    b.pc = f->pc;
    b.sp = f->a1;
    b.next_pc = f->a0;
    b.exc_frame = f;
    crash.at[0] = f->pc;
    crash.n = 1;
    while (crash.n < CRASH_DEPTH && b.next_pc && esp_backtrace_get_next_frame(&b)) crash.at[crash.n++] = clean(b.pc);
    int i = 0;
    for (; info->reason && info->reason[i] && i < (int)sizeof(crash.reason) - 1; i++) crash.reason[i] = info->reason[i];
    crash.reason[i] = 0;
    crash.magic = CRASH_MAGIC;
  }
  __real_esp_panic_handler(info);
}
#endif
