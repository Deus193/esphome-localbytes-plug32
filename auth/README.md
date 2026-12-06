# Local authentication v0.32 — development contract

Status: development only; existing web authentication must remain enabled until the replacement passes qualification.

- All runtime authentication is local to the ESP32. No cloud identity service.
- Source and embedded assets live in this fork. Device Builder secrets.yaml supplies plug32_web_username and plug32_web_password; never commit real secrets or publish device-specific binaries containing them.
- Preserve captive portal and Improv provisioning; provisioning must not expose monitoring or configuration endpoints.
- Preserve existing relay, sensors, calibration and API encryption.
- Authenticate every dashboard, REST and SSE route on the server; reject unknown routes by default. Revoke open SSE streams on logout or expiry.
- Use random 256-bit session tokens, bounded session storage, constant-time comparison, monotonic expiry, login throttling and CSRF protection. Never log credentials or tokens.
- HTTP-only local deployment does not protect credentials in transit. Use a trusted LAN or an encrypted reverse proxy; no WAN exposure.
- No automatic installation. GitHub release checking is independent of authentication.

## Qualification gates
Compile with ESPHome 2026.11.2 and ESP-IDF for ESP32-C3; verify flash and heap headroom. Test anonymous REST/SSE requests, invalid credentials, throttling, session expiry, logout, reboot, cross-origin requests, concurrent clients, fallback AP provisioning and Home Assistant. Verify relay continuity during normal operation. Do not claim continuity during reboot or flashing.

## Integration
Inspect the exact ESPHome web_server_base and web_server implementation before choosing the interception point. The session core is not itself an HTTP authentication middleware. Do not remove native auth or enable the experimental component in the production YAML until all routes are protected and tested.
