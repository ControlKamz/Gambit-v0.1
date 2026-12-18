import base64
import hashlib
import hmac
import json
import os
import secrets
import sqlite3
import struct
import time
from wsgiref.simple_server import make_server

DB = os.environ.get("GAMBIT_DB", "gambit_accounts.db")

def connect():
    db = sqlite3.connect(DB)
    db.execute("""CREATE TABLE IF NOT EXISTS users (
        username TEXT PRIMARY KEY,
        salt BLOB NOT NULL,
        password_hash BLOB NOT NULL,
        totp_secret TEXT
    )""")
    return db

def password_hash(password, salt):
    return hashlib.pbkdf2_hmac("sha256", password.encode(), salt, 310000)

def totp(secret):
    key = base64.b32decode(secret + "=" * ((8-len(secret)%8)%8))
    counter = int(time.time()) // 30
    digest = hmac.new(key, struct.pack(">Q", counter), hashlib.sha1).digest()
    offset = digest[-1] & 15
    number = struct.unpack(">I", digest[offset:offset+4])[0] & 0x7fffffff
    return str(number % 1000000).zfill(6)

def respond(start_response, status, data):
    body = json.dumps(data).encode()
    start_response(status, [
        ("Content-Type", "application/json"),
        ("Content-Length", str(len(body))),
        ("Cache-Control", "no-store"),
    ])
    return [body]

def app(environ, start_response):
    method = environ["REQUEST_METHOD"]
    path = environ["PATH_INFO"]

    if method == "GET" and path == "/api/status":
        return respond(start_response, "200 OK", {
            "name": "GAMBIT API", "status": "development"
        })

    if method != "POST":
        return respond(start_response, "404 Not Found", {"error": "Not found"})

    try:
        size = int(environ.get("CONTENT_LENGTH") or 0)
        if size > 8192:
            return respond(start_response, "413 Payload Too Large", {"error": "Request too large"})
        data = json.loads(environ["wsgi.input"].read(size) or b"{}")
        username = str(data.get("username", "")).strip()
        password = str(data.get("password", ""))

        if not username or len(username) > 40 or len(password) < 12 or len(password) > 256:
            return respond(start_response, "400 Bad Request", {
                "error": "Username required; password must be 12–256 characters"
            })

        with connect() as db:
            if path == "/api/register":
                salt = secrets.token_bytes(16)
                try:
                    db.execute(
                        "INSERT INTO users VALUES (?, ?, ?, NULL)",
                        (username, salt, password_hash(password, salt))
                    )
                    db.commit()
                except sqlite3.IntegrityError:
                    return respond(start_response, "409 Conflict", {"error": "Username unavailable"})
                return respond(start_response, "201 Created", {"created": True})

            if path == "/api/login":
                row = db.execute(
                    "SELECT salt, password_hash, totp_secret FROM users WHERE username=?",
                    (username,)
                ).fetchone()
                if not row or not hmac.compare_digest(password_hash(password, row[0]), row[1]):
                    return respond(start_response, "401 Unauthorized", {"error": "Invalid credentials"})
                if row[2]:
                    code = str(data.get("code", ""))
                    if not hmac.compare_digest(totp(row[2]), code):
                        return respond(start_response, "401 Unauthorized", {"error": "Invalid 2FA code"})
                return respond(start_response, "200 OK", {
                    "authenticated": True,
                    "message": "Development login verified; production sessions are not yet enabled."
                })

            if path == "/api/2fa/setup":
                secret = base64.b32encode(secrets.token_bytes(20)).decode().rstrip("=")
                cursor = db.execute(
                    "UPDATE users SET totp_secret=? WHERE username=?",
                    (secret, username)
                )
                if cursor.rowcount == 0:
                    return respond(start_response, "404 Not Found", {"error": "User not found"})
                db.commit()
                return respond(start_response, "200 OK", {
                    "secret": secret,
                    "warning": "Development setup only. Protect this secret and use HTTPS in production."
                })

        return respond(start_response, "404 Not Found", {"error": "Unknown endpoint"})
    except (ValueError, TypeError, json.JSONDecodeError):
        return respond(start_response, "400 Bad Request", {"error": "Invalid request"})

if __name__ == "__main__":
    print("GAMBIT development API: http://localhost:5000")
    print("Do not expose this development server directly to the internet.")
    make_server("127.0.0.1", 5000, app).serve_forever()
