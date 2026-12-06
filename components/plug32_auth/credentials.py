"""Build-time verifier creation. No network, no file writes or logging."""
import hashlib
import secrets

# Provisional until ESP32-C3 latency, watchdog and heap tests pass.
ITERATIONS = 100_000


def make_verifier(username: str, password: str, *, salt: bytes | None = None):
    user = username.encode("utf-8")
    secret = password.encode("utf-8")
    if not 1 <= len(user) <= 64 or not 12 <= len(secret) <= 128:
        raise ValueError("Username must be 1-64 UTF-8 bytes; password 12-128 bytes")
    if b"\x00" in user or b"\x00" in secret:
        raise ValueError("NUL is not supported in credentials")
    if salt is None:
        salt = secrets.token_bytes(16)
    if len(salt) != 16:
        raise ValueError("Verifier salt must contain exactly 16 bytes")
    return {
        "username_hash": hashlib.sha256(user).digest(),
        "salt": salt,
        "password_hash": hashlib.pbkdf2_hmac("sha256", secret, salt, ITERATIONS, 32),
        "iterations": ITERATIONS,
    }
