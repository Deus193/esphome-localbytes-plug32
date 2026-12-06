#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for name in test_policy test_controller; do
  "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -Iauth/tests -Icomponents/plug32_auth "auth/tests/$name.cpp" -o "$tmp/$name"
  "$tmp/$name"
done
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s auth/tests -p 'test_*.py' -v
