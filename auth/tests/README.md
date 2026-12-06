# Host unit tests
From repository root, with a C++17 compiler:
```sh
g++ -std=c++17 -Wall -Wextra -Werror -Iauth/tests -Icomponents/plug32_auth auth/tests/test_policy.cpp -o /tmp/plug32-auth-test
/tmp/plug32-auth-test
```
The fake random header is strictly host-test-only. These tests exercise the policy and session core, not real random generation, credential verification, HTTP routes, firmware compilation, or hardware. The development branch must not be deployed until those gates pass.
