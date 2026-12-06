"""Compile the actual C++ version parser extracted from the firmware package."""
from pathlib import Path
import os
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]


class VersionTest(unittest.TestCase):
    def test_firmware_parser_and_comparison(self):
        yaml = (ROOT / "localbytes-plug32-monitor-ui.yaml").read_text(encoding="utf-8")
        match = re.search(r"auto parse_version = .*?^                  };", yaml, re.M | re.S)
        self.assertIsNotNone(match)
        source = """#include <string>
#include <cstdint>
#include <cassert>
int main() {
""" + match.group(0) + """
auto check = [&](std::string s, bool valid) {
    uint32_t parts[3] = {};
    assert(parse_version(s, parts) == valid);
};
for (auto s : {"0.31", "0.31.1", "1.0.0", "999999.0.0"}) check(s, true);
for (auto s : {"", "1", "v1.0", "01.2", "1.02", "1.0.00", "1..2",
               "1.2.", "1.2.3.4", "1.1000000", "-1.2", "1.2-rc1"}) check(s, false);
uint32_t a[3] = {}, b[3] = {}, c[3] = {};
assert(parse_version("0.31.1", a));
assert(parse_version("0.31", b));
assert(parse_version("0.31.0", c));
assert(a[2] > b[2] && b[0] == c[0] && b[1] == c[1] && b[2] == c[2]);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            cpp = Path(tmp) / "version.cpp"
            binary = Path(tmp) / "version-test"
            cpp.write_text(source, encoding="utf-8")
            subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17",
                            "-Wall", "-Wextra", "-Werror", str(cpp), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    unittest.main()
