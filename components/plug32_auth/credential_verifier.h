#pragma once
#include <array>
#include <cstdint>
#include <string_view>
#include <mbedtls/sha256.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/platform_util.h>

namespace plug32_auth {
struct CredentialVerifier {
  std::array<uint8_t, 32> username_hash{};
  std::array<uint8_t, 16> salt{};
  std::array<uint8_t, 32> password_hash{};
  uint32_t iterations{0};

  bool verify(std::string_view user, std::string_view password) const {
    if (iterations != 100000 || user.empty() || user.size() > 64 ||
        password.size() < 12 || password.size() > 128 ||
        user.find('\0') != std::string_view::npos ||
        password.find('\0') != std::string_view::npos) return false;
    std::array<uint8_t,32> u{}, p{};
    const int urc = mbedtls_sha256(reinterpret_cast<const unsigned char *>(user.data()),
                                   user.size(), u.data(), 0);
    // Derive both results even if username is wrong. Run on a bounded worker,
    // not the ESPHome main loop or HTTP server task, after benchmarking.
    const int prc = mbedtls_pkcs5_pbkdf2_hmac_ext(
        MBEDTLS_MD_SHA256, reinterpret_cast<const unsigned char *>(password.data()),
        password.size(), salt.data(), salt.size(), iterations, p.size(), p.data());
    volatile uint8_t diff = 0;
    for (size_t i = 0; i < p.size(); ++i)
      diff = diff | (u[i] ^ username_hash[i]) | (p[i] ^ password_hash[i]);
    const bool match = urc == 0 && prc == 0 && diff == 0;
    mbedtls_platform_zeroize(u.data(),u.size());
    mbedtls_platform_zeroize(p.data(),p.size());
    return match;
  }
};
} // namespace plug32_auth
