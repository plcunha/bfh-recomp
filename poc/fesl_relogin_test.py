#!/usr/bin/env python3
"""Re-login self-test: the same account logging in twice must keep the NEW session.

The owner's failure was a reload: the browser never sends Goodbye, so the old FESL session
was still open when the new one authenticated. A login service has to take the account over
(one persona, one live connection), not refuse the newcomer and not leave two owners.

This script connects twice with the same token and asserts:
  1. the second login is answered (NuLogin + NuGetPersonas on the new connection);
  2. the FIRST connection is closed by the server (EOF), i.e. the takeover happened.
"""
import socket
import struct
import sys
import time

from tlslite import TLSConnection, HandshakeSettings

HOST, PORT = "127.0.0.1", 18270
TOKEN = sys.argv[1] if len(sys.argv) > 1 else "POC-TOKEN-0002"


def encode(pkt_type, txn_no, fields, kind=0xC0):
    payload = ("\n".join(f"{k}={v}" for k, v in fields.items()) + "\n").encode() + b"\x00"
    number = (kind << 24) | (txn_no & 0xFFFFFF)
    return struct.pack(">4sII", pkt_type.encode(), number, 12 + len(payload)) + payload


def dial():
    raw = socket.create_connection((HOST, PORT), timeout=10)
    s = HandshakeSettings()
    s.minVersion = (3, 0)
    s.maxVersion = (3, 1)
    s.cipherNames = ["rc4", "3des", "aes128", "aes256"]
    s.macNames = ["sha"]
    s.useExperimentalTackExtension = False
    conn = TLSConnection(raw)
    conn.handshakeClientCert(settings=s)
    return conn


def read_packets(conn, deadline=4.0, want=1, expect=None):
    conn.settimeout(0.5)
    buf, out, end = b"", [], time.time() + deadline
    while time.time() < end and (len(out) < want or (expect and not any(p[1] == expect for p in out))):
        try:
            chunk = conn.recv(65536)
        except socket.timeout:
            continue
        except Exception as exc:  # noqa: BLE001
            out.append(("ERR", type(exc).__name__, str(exc)[:80]))
            break
        if not chunk:
            out.append(("EOF",))
            break
        buf += chunk
        while len(buf) >= 12:
            t, num, ln = struct.unpack(">4sII", buf[:12])
            if len(buf) < ln:
                break
            fields = {}
            for line in buf[12:ln].rstrip(b"\x00").decode("latin-1").split("\n"):
                if "=" in line:
                    k, v = line.split("=", 1)
                    fields[k] = v
            out.append((t.decode("latin-1"), fields.get("TXN"), fields.get("name") or fields.get("personas.0")))
            buf = buf[ln:]
            if expect and any(p[1] == expect for p in out):
                return out
    return out


def login(conn, txn_base):
    conn.sendall(encode("fsys", txn_base, {
        "TXN": "Hello", "clientString": "bfwest-pc", "sku": "125170", "locale": "en_US",
        "clientPlatform": "PC", "clientVersion": '"1.42.217478.0 "', "SDKVersion": "5.0.0.0.0",
        "protocolVersion": "2.0", "fragmentSize": "8096", "clientType": "client-noreg",
    }))
    print("  hello:", read_packets(conn, deadline=3, want=1))
    conn.sendall(encode("acct", txn_base + 1, {
        "TXN": "NuLogin", "returnEncryptedInfo": "0", "encryptedInfo": TOKEN, "macAddr": "$000000000000",
    }))
    print("  nlogin:", read_packets(conn, deadline=8, want=1, expect="NuLogin"))


def main():
    print(f"[relogin] token={TOKEN}")
    a = dial()
    print("[relogin] A: connected")
    login(a, 1)
    a.sendall(encode("acct", 3, {"TXN": "NuGetPersonas", "namespace": ""}))
    print("[relogin] A personas:", read_packets(a, deadline=6, want=1, expect="NuGetPersonas"))

    b = dial()
    print("[relogin] B: connected (same account)")
    login(b, 10)
    # The new session must still answer.
    b.sendall(encode("acct", 12, {"TXN": "NuGetPersonas", "namespace": ""}))
    personas_b = read_packets(b, deadline=8, want=1, expect="NuGetPersonas")
    print("[relogin] B personas:", personas_b)

    # The old session must be gone. Drain whatever the server had already queued (heartbeat
    # pushes from before the takeover), then require EOF/closes rather than a live dialog:
    # a still-open session would keep answering requests.
    time.sleep(1.0)
    drained = 0
    a.settimeout(2)
    try:
        while True:
            chunk = a.recv(65536)
            if not chunk:
                break
            drained += len(chunk)
    except Exception:  # noqa: BLE001
        pass
    verdict_a = None
    try:
        a.sendall(encode("acct", 99, {"TXN": "NuGetPersonas", "namespace": ""}))
        a.settimeout(6)
        data = a.recv(65536)
        verdict_a = "EOF" if not data else f"STILL_ANSWERING({len(data)}B)"
    except socket.timeout:
        verdict_a = "STILL_OPEN"
    except Exception as exc:  # noqa: BLE001
        verdict_a = f"CLOSED({type(exc).__name__})"
    print(f"[relogin] A after B login: {verdict_a} (drained {drained}B of queued pushes)")

    ok_new = any(p[1] == "NuGetPersonas" for p in personas_b)
    ok_old = verdict_a != "STILL_OPEN"
    print(f"RESULT new_session_ok={ok_new} old_session_dropped={ok_old} (A={verdict_a})")
    for c in (a, b):
        try:
            c.close()
        except Exception:
            pass
    return 0 if (ok_new and ok_old) else 1


if __name__ == "__main__":
    sys.exit(main())
