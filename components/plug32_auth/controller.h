#pragma once
#include "auth_policy.h"
#include <string>

namespace plug32_auth {
// Independent of ESPHome HTTP internals. All calls must be serialized by the
// adapter. Credential work runs on a worker; stale completions are rejected.
class Controller {
 public:
  enum class Result { Accepted, Rejected, Throttled, Busy, Stale };
  struct Attempt { Result result; uint64_t id; };
  Attempt begin_login(uint64_t now) {
    if (pending_) return {Result::Busy, 0};
    if (!throttle_.begin(now)) return {Result::Throttled, 0};
    pending_ = true;
    started_ = now;
    return {Result::Accepted, ++attempt_id_};
  }
  Result complete_login(uint64_t id, bool verified, uint64_t now, std::string &cookie) {
    cookie.clear();
    if (!pending_ || id != attempt_id_) return Result::Stale;
    pending_ = false;
    if (now < started_ || now - started_ >= 15000) {
      throttle_.finish(false);
      return Result::Stale;
    }
    throttle_.finish(verified);
    if (!verified) return Result::Rejected;
    auto hex = encode_token(session_.issue(now));
    cookie = std::string(COOKIE_NAME) + "=" + hex.data() +
             "; Path=/; HttpOnly; SameSite=Strict; Max-Age=28800";
    return Result::Accepted;
  }
  bool authorize(std::string_view cookie, uint64_t now) {
    Session::Token token{};
    return read_cookie(cookie,token) && session_.valid(token,now);
  }
  bool logout(std::string_view cookie, uint64_t now) {
    if (!authorize(cookie,now)) return false;
    revoke();
    return true;
  }
  void revoke() {
    session_.revoke();
    if (pending_) throttle_.finish(false);
    pending_ = false;
  }
  void tick(uint64_t now) {
    session_.alive(now);
    if (pending_ && (now < started_ || now - started_ >= 15000)) {
      pending_ = false;
      throttle_.finish(false);
    }
  }
  uint64_t generation() const { return session_.generation(); }
  bool stream_allowed(uint64_t generation, uint64_t now) {
    return session_.valid_generation(generation,now);
  }
  static constexpr const char *CLEAR_COOKIE =
      "plug32_session=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0";
 private:
  Session session_;
  LoginThrottle throttle_;
  uint64_t attempt_id_{0}, started_{0};
  bool pending_{false};
};
} // namespace plug32_auth
