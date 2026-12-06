# ESPHome 2026.11.2 integration design

Inspected the upstream 2026.11.2 sources:
- esphome/components/web_server_base/web_server_base.{h,cpp}
- esphome/components/web_server_idf/web_server_idf.{h,cpp}
- esphome/components/web_server/web_server.cpp
- esphome/components/captive_portal/captive_portal.cpp

WebServerBase::add_handler wraps registered handlers with GuardMiddlewareHandler. Both the main web server and event stream use this path. The guard already checks request origin and checks authentication before request and body/upload dispatch. Replace its authentication check with session validation in a version-pinned external component, retaining origin checks. Do not simply register a login handler ahead of the unprotected server. The captive portal intentionally calls add_handler_without_auth; audit its matching and activation conditions to keep provisioning available only in the intended context. Audit the onNotFound handler separately.

Proposed routes: GET /auth/login renders an embedded HTML page; POST /auth/login accepts bounded form data (no query credentials), verifies local credentials and issues a single session cookie; POST /auth/logout revokes the session and expires the cookie. Require same-origin writes; preserve the existing web guard and explicitly reject cross-origin login and logout. Use no-store and deny framing on authentication responses. Use HttpOnly; SameSite=Strict; Path=/; Max-Age=28800. Do not set Secure on HTTP-only operation; use it if HTTPS terminates at the device. Plain HTTP does not protect passwords or cookies in transit.

Authentication inputs must be taken from Device Builder !secret references. Generate a salted password verifier during code generation, never publish the generated credential-bearing firmware or build files. No runtime cloud dependency.

SSE authentication at connect time is insufficient: use a per-session generation marker, check it before sending any data, and close invalid streams via the IDF server's safe close lifecycle. Expire sessions using a monotonic 64-bit clock or an independently scheduled expiry check, including while no HTTP requests arrive. Synchronize state shared across HTTP and ESPHome loop tasks. Do not allow SSE to keep an expired session alive.

The current policy header is a standalone prototype, not an active web component. Retain native auth in both main and development YAML until end-to-end tests are passed.
