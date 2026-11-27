#!/usr/bin/env python3
"""Local self-test: speak to fesl_poc.py exactly like the game should."""
import socket
import struct
import sys
import time

from tlslite import TLSConnection, HandshakeSettings
from tlslite.x509 import X509
from tlslite.x509certchain import X509CertChain

HOST, PORT = "127.0.0.1", 18270


def encode(pkt_type, txn_no, fields, kind=0xC0):
    payload = ("\n".join(f"{k}={v}" for k, v in fields.items()) + "\n").encode() + b"\x00"
    number = (kind << 24) | (txn_no & 0xFFFFFF)
    return struct.pack(">4sII", pkt_type.encode(), number, 12 + len(payload)) + payload


def read_packets(conn, deadline=6.0):
    conn.settimeout(0.5)
    buf = b""
    out = []
    end = time.time() + deadline
    while time.time() < end:
        try:
            chunk = conn.recv(65536)
        except socket.timeout:
            continue
        except Exception as exc:  # noqa: BLE001
            out.append(("ERR", str(exc)))
            break
        if not chunk:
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
            out.append((t.decode("latin-1"), f"kind=0x{num >> 24:02x} no={num & 0xFFFFFF}", fields))
            buf = buf[ln:]
        if len(out) >= 2:
            break
    return out


def main():
    raw = socket.create_connection((HOST, PORT), timeout=10)
    s = HandshakeSettings()
    s.minVersion = (3, 0)
    s.maxVersion = (3, 1)
    s.cipherNames = ["rc4", "3des", "aes128", "aes256"]
    s.macNames = ["sha"]
    s.useExperimentalTackExtension = False
    conn = TLSConnection(raw)
    conn.handshakeClientCert(settings=s)
    print(f"[client] TLS OK: version={conn.version} cipher={conn.getCipherImplementation()}")

    conn.sendall(encode("fsys", 1, {
        "TXN": "Hello", "clientString": "bfwest-pc", "sku": "BFH", "locale": "en_US",
        "clientPlatform": "pc", "clientVersion": "1.42", "SDKVersion": "1.0",
        "protocolVersion": "2.0", "fragmentSize": "8096", "clientType": "client",
    }))
    for item in read_packets(conn):
        print("[client] RX", item)

    # Answer MemCheck like the game does, then ask for a login.
    conn.sendall(encode("fsys", 2, {"TXN": "MemCheck", "result": "0"}))
    conn.sendall(encode("acct", 3, {
        "TXN": "NuLogin", "nuid": "poc@local", "password": "x",
        "returnEncryptedInfo": "0", "macAddr": "00:00:00:00:00:00", "tosVersion": "1",
    }))
    for item in read_packets(conn, deadline=4):
        print("[client] RX", item)

    conn.sendall(encode("acct", 4, {"TXN": "NuGetPersonas", "namespace": ""}))
    conn.sendall(encode("acct", 5, {"TXN": "NuLoginPersona", "name": "POCHero"}))
    for item in read_packets(conn, deadline=4):
        print("[client] RX", item)
    conn.close()
    print("[client] done")


if __name__ == "__main__":
    sys.exit(main())
