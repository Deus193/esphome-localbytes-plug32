#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <esp_random.h>

namespace plug32_auth {
// Fixed-size, single-session primitive. HTTP integration must serialize access.
// Tokens are raw bytes; HTTP layer must strictly decode 64 hex characters.
class Session {
 public:
  using Token = std::array<uint8_t, 32>;
  static constexpr uint32_t TTL_MS = 8u * 60u * 60u * 1000u;
  ~Session() { revoke(); }
  Session() = default;
  Session(const Session &) = delete;
  Session &operator=(const Session &) = delete;
  Token issue(uint32_t now) {
    revoke();
    esp_fill_random(token_.data(), token_.size());
    issued_ = now;
    active_ = true;
    return token_;
  }
  bool valid(const Token &candidate, uint32_t now) {
    if (!active_) return false;
    if (uint32_t(now - issued_) >= TTL_MS) {
      revoke();
      return false;
    }
    volatile uint8_t difference = 0;
    for (size_t i = 0; i < token_.size(); ++i)
      difference = difference | (token_[i] ^ candidate[i]);
    return difference == 0;
  }
  void revoke() {
    active_ = false;
    volatile uint8_t *p = token_.data();
    for (size_t i = 0; i < token_.size(); ++i) p[i] = 0;
    issued_ = 0;
  }
 private:
  Token token_{};
  uint32_t issued_{0};
  bool active_{false};
};
}  // namespace plug32_auth
