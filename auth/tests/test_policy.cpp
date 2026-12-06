#include "auth_policy.h"
#include <cassert>
#include <string>
using namespace plug32_auth;
int main() {
  Session s;
  Session::Token zero{}, parsed{};
  assert(!s.valid(zero,0));
  auto token = s.issue(100);
  auto hex = encode_token(token);
  std::string cookie = std::string("other=1; plug32_session=") + hex.data();
  assert(read_cookie(cookie,parsed));
  assert(parsed==token && s.valid(parsed,100));
  assert(!read_cookie(cookie+"; "+cookie,parsed));
  assert(!read_cookie("plug32_session=xyz",parsed));
  assert(!read_cookie(std::string(1025,'x'),parsed));
  assert(!read_cookie("other=1",parsed));
  assert(!decode_token(std::string(64,'g'),parsed));
  assert(s.valid(token,100+Session::TTL_MS-1));
  assert(!s.valid(token,100+Session::TTL_MS));
  auto next=s.issue(200);
  assert(!s.valid(token,200) && s.valid(next,200));
  s.revoke();
  assert(!s.valid(next,201));
  auto long_uptime=s.issue(uint64_t(UINT32_MAX)-100);
  auto generation=s.generation();
  assert(s.valid(long_uptime,uint64_t(UINT32_MAX)+100));
  assert(s.valid_generation(generation,uint64_t(UINT32_MAX)+100));
  assert(!s.valid(long_uptime,uint64_t(UINT32_MAX)+Session::TTL_MS));
  assert(!s.valid_generation(generation,uint64_t(UINT32_MAX)+Session::TTL_MS));
  auto replacement=s.issue(uint64_t(UINT32_MAX)+Session::TTL_MS);
  assert(!s.valid_generation(generation,uint64_t(UINT32_MAX)+Session::TTL_MS));
  assert(s.valid(replacement,uint64_t(UINT32_MAX)+Session::TTL_MS));
  LoginThrottle gate;
  for (uint32_t i=0;i<5;++i) {
    assert(gate.begin(i*2000));
    gate.finish(false);
    assert(!gate.begin(i*2000+1));
  }
  assert(!gate.begin(67999));
  assert(gate.begin(68000));
  gate.finish(true);
  assert(!gate.begin(68001));
  assert(gate.begin(70000));
  gate.finish(true);
}
