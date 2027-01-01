#pragma once
// One number that can be set on the Advanced page: what it may be, and what it is on a new menorah. Each part keeps its own next to the code that uses them, settings.h has the list

struct Tune {
  uint16_t low, high, start, value;
  constexpr Tune(uint16_t low, uint16_t high, uint16_t start) : low(low), high(high), start(start), value(start) {}
  operator int() const { return value; }
  bool allows(long v) const { return v >= low && v <= high; }
};
