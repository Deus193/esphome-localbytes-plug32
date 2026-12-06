#pragma once
#include <cstdint>
#include <cstddef>
// Deterministic host-test stub. Never include this in device builds.
inline void esp_fill_random(void *buf, std::size_t n) {
  static uint8_t sequence = 0;
  auto *p = static_cast<uint8_t *>(buf);
  for (std::size_t i = 0; i < n; ++i) p[i] = sequence++;
}
