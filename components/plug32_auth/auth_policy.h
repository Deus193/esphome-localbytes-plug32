#pragma once
#include "session.h"
#include <string_view>

namespace plug32_auth {

// The HTTP server must serialize accesses to this state.
// Call Session::alive() periodically even when no browser requests arrive.
inline constexpr std::string_view COOKIE_NAME = "plug32_session";

inline int hex_digit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

inline bool decode_token(std::string_view value, Session::Token &out) {
  out.fill(0);
  if (value.size() != 64) return false;
  Session::Token decoded{};
  for (size_t i = 0; i < decoded.size(); ++i) {
    int hi = hex_digit(value[2*i]), lo = hex_digit(value[2*i+1]);
    if (hi < 0 || lo < 0) return false;
    decoded[i] = static_cast<uint8_t>((hi << 4) | lo);
  }
  out = decoded;
  return true;
}

inline std::array<char, 65> encode_token(const Session::Token &token) {
  constexpr char hex[] = "0123456789abcdef";
  std::array<char, 65> result{};
  for (size_t i = 0; i < token.size(); ++i) {
    result[2*i] = hex[token[i] >> 4];
    result[2*i+1] = hex[token[i] & 15];
  }
  return result;
}

// Reject ambiguous duplicate session cookies and oversized headers.
inline bool read_cookie(std::string_view header, Session::Token &out) {
  out.fill(0);
  if (header.size() > 1024) return false;
  bool found = false;
  Session::Token decoded{};
  while (!header.empty()) {
    auto pos = header.find(';');
    auto part = header.substr(0, pos);
    while (!part.empty() && (part.front() == ' ' || part.front() == '\t'))
      part.remove_prefix(1);
    while (!part.empty() && (part.back() == ' ' || part.back() == '\t'))
      part.remove_suffix(1);
    auto eq = part.find('=');
    if (eq != std::string_view::npos && part.substr(0, eq) == COOKIE_NAME) {
      if (found || !decode_token(part.substr(eq + 1), decoded)) return false;
      found = true;
    }
    if (pos == std::string_view::npos) break;
    header.remove_prefix(pos + 1);
  }
  if (found) out = decoded;
  return found;
}

class LoginThrottle {
 public:
  static constexpr uint64_t RETRY_MS = 2000;
  static constexpr uint64_t LOCKOUT_MS = 60000;
  static constexpr uint8_t MAX_FAILURES = 5;
  bool begin(uint64_t now) {
    if (failures_ >= MAX_FAILURES) {
      if (uint64_t(now - last_) < LOCKOUT_MS) return false;
      failures_ = 0;
    }
    if (attempted_ && uint64_t(now - last_) < RETRY_MS) return false;
    attempted_ = true;
    last_ = now;
    return true;
  }
  void finish(bool success) {
    if (success) failures_ = 0;
    else if (failures_ < MAX_FAILURES) ++failures_;
  }
 private:
  bool attempted_{false};
  uint8_t failures_{0};
  uint64_t last_{0};
};

} // namespace plug32_auth
