import hashlib
import importlib.util
from pathlib import Path
import unittest

path = Path(__file__).resolve().parents[2] / "components/plug32_auth/credentials.py"
spec = importlib.util.spec_from_file_location("credentials", path)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class CredentialsTest(unittest.TestCase):
    def test_verifier(self):
        salt = bytes(range(16))
        record = module.make_verifier("local-user", "test-password-only", salt=salt)
        self.assertEqual(record["salt"], salt)
        self.assertEqual(record["username_hash"], hashlib.sha256(b"local-user").digest())
        self.assertEqual(record["password_hash"], hashlib.pbkdf2_hmac(
            "sha256", b"test-password-only", salt, record["iterations"]))
        self.assertNotIn("password", record)
        self.assertNotIn("username", record)

    def test_random_salt(self):
        a = module.make_verifier("local-user", "test-password-only")
        b = module.make_verifier("local-user", "test-password-only")
        self.assertNotEqual(a["salt"], b["salt"])
        self.assertNotEqual(a["password_hash"], b["password_hash"])

    def test_invalid(self):
        for username, password in [("", "test-password-only"), ("a", "short"),
                                   ("a"*65, "test-password-only"), ("a", "x"*129),
                                   ("a", "valid-password\x00")]:
            with self.assertRaises(ValueError):
                module.make_verifier(username, password)


if __name__ == "__main__":
    unittest.main()
