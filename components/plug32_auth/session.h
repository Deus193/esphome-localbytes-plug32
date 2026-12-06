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
  static constexpr uint64_t TTL_MS = 8u * 60u * 60u * 1000u;
  ~Session() { revoke(); }
  Session() = default;
  Session(const Session &) = delete;
  Session &operator=(const Session &) = delete;
  Token issue(uint64_t now) {
    revoke();
    esp_fill_random(token_.data(), token_.size());
    issued_ = now;
    active_ = true;
    return token_;
  }
  bool valid(const Token &candidate, uint64_t now) {
    if (!alive(now)) return false;
    volatile uint8_t difference = 0;
    for (size_t i = 0; i < token_.size(); ++i)
      difference = difference | (token_[i] ^ candidate[i]);
    return difference == 0;
  }
  bool alive(uint64_t now) {
    if (active_ && (now < issued_ || now - issued_ >= TTL_MS)) revoke();
    return active_;
  }
  uint64_t generation() const { return generation_; }
  bool valid_generation(uint64_t generation, uint64_t now) {
    return alive(now) && generation == generation_;
  }
  void revoke() {
    ++generation_;
    active_ = false;
    volatile uint8_t *p = token_.data();
    for (size_t i = 0; i < token_.size(); ++i) p[i] = 0;
    issued_ = 0;
  }
 private:
  Token token_{};
  uint64_t issued_{0};
  bool active_{false};
  uint64_t generation_{0};
};
}  // namespace plug32_auth
