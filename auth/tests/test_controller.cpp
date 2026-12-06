#include "controller.h"
#include <cassert>
using namespace plug32_auth;
int main() {
  using R = Controller::Result;
  Controller auth;
  std::string cookie;
  assert(!auth.authorize("",0));
  auto a=auth.begin_login(100);
  assert(a.result==R::Accepted);
  assert(auth.begin_login(101).result==R::Busy);
  assert(auth.complete_login(a.id,false,200,cookie)==R::Rejected);
  assert(cookie.empty());
  assert(auth.begin_login(300).result==R::Throttled);
  a=auth.begin_login(2100);
  assert(auth.complete_login(a.id,true,2200,cookie)==R::Accepted);
  assert(cookie.find("HttpOnly")!=std::string::npos);
  assert(cookie.find("SameSite=Strict")!=std::string::npos);
  const auto header=cookie.substr(0,cookie.find(';'));
  assert(auth.authorize(header,2200));
  const auto g=auth.generation();
  assert(auth.stream_allowed(g,2201));
  assert(!auth.logout("wrong",2201));
  assert(auth.logout(header,2202));
  assert(!auth.stream_allowed(g,2203));
  assert(!auth.authorize(header,2203));
  a=auth.begin_login(5000);
  auth.tick(20000);
  assert(auth.complete_login(a.id,true,20001,cookie)==R::Stale);
  assert(cookie.empty());
  a=auth.begin_login(22000);
  auth.revoke();
  assert(auth.complete_login(a.id,true,22001,cookie)==R::Stale);
}
