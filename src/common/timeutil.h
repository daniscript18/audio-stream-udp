#pragma once
#include <cstdint>
#include <chrono>

static inline uint32_t now_ms() {
  using namespace std::chrono;
  return (uint32_t)duration_cast<milliseconds>(
    steady_clock::now().time_since_epoch()
  ).count();
}
