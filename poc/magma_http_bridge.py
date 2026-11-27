#!/usr/bin/env python3
"""Plain-HTTP CORS bridge in front of the Magma POC (HTTPS :443).

Why this exists — and why it is not a fake backend:

  bfheroes.exe builds its Magma base URL from the literal
  "http://play.battlefield-heroes.com" (.rdata) and appends "nucleus/authToken".
  The BottleShip winhttp HLE performs the request with the *browser* fetch(), so
  two things it cannot do on its own are TLS to a self-signed cert and cross-
  origin fetch without CORS headers. This bridge supplies exactly those two
  transport concerns and nothing else: every request is forwarded verbatim to
  the real Magma POC on 127.0.0.1:443, and the real response body/status are
  returned. No path, body or header is invented here — if Magma says 404 the
  guest sees 404.

  Log of every forwarded request is appended to evidence/magma-bridge.log.
"""
import http.server
import os
import ssl
import sys
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
LOG = os.path.join(HERE, "evidence", "magma-bridge.log")
os.makedirs(os.path.dirname(LOG), exist_ok=True)

UPSTREAM = os.environ.get("MAGMA_UPSTREAM", "https://127.0.0.1:443")
CTX = ssl.create_default_context()
CTX.check_hostname = False
CTX.verify_mode = ssl.CERT_NONE

HOP_BY_HOP = {
    "connection", "keep-alive", "proxy-authenticate", "proxy-authorization",
    "te", "trailers", "transfer-encoding", "upgrade", "content-length",
    "access-control-allow-origin", "access-control-allow-headers",
    "access-control-allow-methods", "access-control-max-age",
}


def log(msg):
    line = f"{time.strftime('%H:%M:%S')} {msg}"
    print(line, flush=True)
    with open(LOG, "a") as f:
        f.write(line + "\n")


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def _cors(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Headers", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, HEAD, OPTIONS")
        self.send_header("Access-Control-Max-Age", "600")

    def _forward(self):
        length = int(self.headers.get("Content-Length") or 0)
        body = self.rfile.read(length) if length else None

        url = UPSTREAM + self.path
        headers = {k: v for k, v in self.headers.items() if k.lower() not in HOP_BY_HOP}
        req = urllib.request.Request(url, data=body, headers=headers, method=self.command)
        log(f"{self.command} {self.path} ({len(body) if body else 0} B body)")
        for k, v in headers.items():
            log(f"   H {k}: {v}")
        if body:
            log(f"   B {body[:800]!r}")

        try:
            with urllib.request.urlopen(req, context=CTX, timeout=20) as resp:
                status, payload, resp_headers = resp.status, resp.read(), resp.headers
        except urllib.error.HTTPError as e:
            status, payload, resp_headers = e.code, e.read(), e.headers
        except Exception as e:  # upstream down / TLS refused
            log(f"   !! upstream error: {e!r}")
            payload = b""
            self.send_response(502)
            self._cors()
            self.send_header("Content-Type", "text/plain")
            self.send_header("Content-Length", "0")
            self.end_headers()
            return

        log(f"   -> {status} {len(payload)} B {payload[:300]!r}")
        self.send_response(status)
        for k, v in resp_headers.items():
            if k.lower() not in HOP_BY_HOP:
                self.send_header(k, v)
        self._cors()
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(payload)

    do_GET = _forward
    do_POST = _forward
    do_PUT = _forward
    do_DELETE = _forward
    do_HEAD = _forward

    def do_OPTIONS(self):
        log(f"OPTIONS {self.path} (CORS preflight)")
        self.send_response(204)
        self._cors()
        self.send_header("Content-Length", "0")
        self.end_headers()

    def log_message(self, fmt, *args):
        pass


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", port), Handler)
    log(f"Magma HTTP/CORS bridge listening on 127.0.0.1:{port} -> {UPSTREAM}")
    httpd.serve_forever()


if __name__ == "__main__":
    main()
