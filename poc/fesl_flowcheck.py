#!/usr/bin/env python3
"""Protocol check for the FESL/Theater PoC — *client side* of the conversation.

Why this file exists: the real client (bfheroes.exe 1.42.217478.0) never sends anything
after Hello in this runtime (measured: see fesl.log — MemCheck answers only, no NuLogin, no
second TCP connection; the front end aborts with its own error 1 s after the Magma token).
That means the server half cannot be exercised by the game, and "it compiles" is not
evidence. This script drives the *same bytes the game would send* — taken from the real
FESL log and from the master-protocol spec — so the server half is proven by a run:

    fsys/Hello (client fields, verbatim from fesl.log)
      <- Hello reply (9 keys, subDomain from clientType) + MemCheck/GetSessionId pushes
    acct/NuLogin (encryptedInfo = the token Magma just handed out)
      <- lkey / userId / profileId
    TCP 18275 Theater: CONN -> USER(LKEY) -> GDAT -> EGAM
      <- CONN / USER / GDAT / EGAM

Exit code 0 only if every expected field came back. That is the contract the game needs.
"""
import socket
import struct
import sys
import time

from tlslite import TLSConnection, HandshakeSettings

HOST = "127.0.0.1"
FESL_PORT = 18270
THEATER_PORT = 18275
TOKEN = sys.argv[1] if len(sys.argv) > 1 else "POC-TOKEN-0001"

failures = []


def ok(cond, what, extra=""):
    mark = "PASS" if cond else "FAIL"
    print(f"  [{mark}] {what}{(' — ' + extra) if extra else ''}")
    if not cond:
        failures.append(what)


def encode(pkt, number, fields, kind):
    payload = ("\n".join(f"{k}={v}" for k, v in fields.items()) + "\n").encode("latin-1") + b"\x00"
    return struct.pack(">4sII", pkt.encode(), (kind << 24) | (number & 0xFFFFFF),
                       12 + len(payload)) + payload


def parse(raw):
    out = {}
    for line in raw.rstrip(b"\x00").decode("latin-1").split("\n"):
        if "=" in line:
            k, v = line.split("=", 1)
            out[k] = v
    return out


class Peer:
    def __init__(self, stream, label):
        self.stream = stream
        self.label = label
        self.buf = b""

    def send(self, pkt, number, fields, kind=0xC0):
        self.stream.sendall(encode(pkt, number, fields, kind))

    def frames(self, want_txn=None, timeout=10.0):
        """Collect frames until one carries `want_txn` (or the deadline passes)."""
        got = []
        deadline = time.time() + timeout
        self.stream.settimeout(1.0)
        while time.time() < deadline:
            while len(self.buf) >= 12:
                pkt, number, length = struct.unpack(">4sII", self.buf[:12])
                if len(self.buf) < length:
                    break
                pkt = pkt.decode("latin-1").rstrip("\x00")
                f = parse(self.buf[12:length])
                self.buf = self.buf[length:]
                got.append((pkt, number, f))
                print(f"  <- {self.label} {pkt}/{f.get('TXN')} kind=0x{number >> 24:02x} "
                      f"no={number & 0xFFFFFF} {f}")
                if want_txn and f.get("TXN") == want_txn:
                    return got
            try:
                chunk = self.stream.recv(65536)
            except socket.timeout:
                continue
            if not chunk:
                break
            self.buf += chunk
        return got


def fesl_connect():
    sock = socket.create_connection((HOST, FESL_PORT), timeout=10)
    s = HandshakeSettings()
    s.minVersion = (3, 0)
    s.maxVersion = (3, 1)
    s.cipherNames = ["rc4", "3des", "aes128", "aes256"]
    s.macNames = ["sha"]
    s.certificateTypes = ["x509"]
    s.validate()
    tls = TLSConnection(sock)
    tls.handshakeClientCert(settings=s, checker=None)
    print(f"  TLS ok version={tls.version} cipher={tls.getCipherImplementation()}")
    return Peer(tls, "fesl")


def main():
    print("== FESL ==")
    p = fesl_connect()
    # The client's own Hello, copied field-for-field from the game's log line.
    p.send("fsys", 1, {
        "TXN": "Hello", "clientString": "bfwest-pc", "sku": "125170", "locale": "en_US",
        "clientPlatform": "PC", "clientVersion": '"1.42.217478.0 "',
        "SDKVersion": "5.0.0.0.0", "protocolVersion": "2.0", "fragmentSize": "8096",
        "clientType": "client-noreg",
    })
    frames = p.frames("Hello")
    hello = next((f for _, _, f in frames if f.get("TXN") == "Hello" and "theaterPort" in f), {})
    required = {
        "domainPartition.domain": "eagames",
        "domainPartition.subDomain": "bfwest-dedicated",
        "theaterIp": "127.0.0.1",
        "theaterPort": str(THEATER_PORT),
        "messengerIp": "127.0.0.1",
        "messengerPort": "13505",
        "activityTimeoutSecs": "3600",
    }
    for k, v in required.items():
        ok(hello.get(k) == v, f"Hello.{k} == {v}", f"got {hello.get(k)!r}")
    ok(bool(hello.get("curTime", "").endswith("UTC")), "Hello.curTime ends with UTC",
       hello.get("curTime", ""))
    ok(any(f.get("TXN") == "MemCheck" for _, _, f in frames), "MemCheck push received")
    ok(any(f.get("TXN") == "GetSessionId" for _, _, f in frames), "GetSessionId push received")

    # NuLogin, exactly as the client sends it once Magma hands it a token.
    p.send("acct", 2, {"TXN": "NuLogin", "returnEncryptedInfo": "0",
                       "encryptedInfo": TOKEN, "macAddr": "$02005e100002"})
    frames = p.frames("NuLogin")
    login = next((f for _, _, f in frames if f.get("TXN") == "NuLogin"), {})
    ok(bool(login.get("lkey")), "NuLogin.lkey present", login.get("lkey", ""))
    ok(login.get("userId") == "1", "NuLogin.userId == 1", login.get("userId", ""))
    ok(login.get("profileId") == "1", "NuLogin.profileId == 1", login.get("profileId", ""))
    lkey = login.get("lkey", "")

    print("== THEATER (TCP %d) ==" % THEATER_PORT)
    t = Peer(socket.create_connection((HOST, THEATER_PORT), timeout=10), "theater")
    t.send("CONN", 0, {"TID": "1", "PROT": "2", "PROD": "bfwest-pc",
                       "VERS": '"1.42.217478.0 "', "PLAT": "PC", "LOCALE": "en_US",
                       "SDKVERSION": "5.0.0.0.0"}, kind=0x40)
    conn = next((f for _, _, f in t.frames("CONN") if f.get("TXN") is None), {})
    ok(conn.get("PROT") == "2", "Theater CONN.PROT == 2", conn.get("PROT", ""))
    ok(conn.get("TIME", "").isdigit(), "Theater CONN.TIME is a clock value", conn.get("TIME", ""))

    t.send("USER", 0, {"TID": "2", "CID": "", "MAC": "$02005e100002", "SKU": "125170",
                       "LKEY": lkey, "NAME": ""}, kind=0x40)
    user = next((f for _, _, f in t.frames("USER") if f.get("TXN") is None), {})
    ok(user.get("NAME") == "POCHero", "Theater USER.NAME == the persona NuLogin issued",
       user.get("NAME", ""))
    ok(bool(user.get("CID")), "Theater USER.CID present", user.get("CID", ""))

    t.send("GDAT", 0, {"TID": "3", "GID": "1", "LID": "1"}, kind=0x40)
    gdat = next((f for _, _, f in t.frames("GDAT") if f.get("TXN") is None), {})
    ok(gdat.get("STATE") == "OPEN", "Theater GDAT.STATE == OPEN", gdat.get("STATE", ""))

    t.send("EGAM", 0, {"TID": "4", "GID": "1", "LID": "1", "R-U-accid": "1",
                       "R-U-lvl": "1", "R-U-kit": "1", "PORT": "49153"}, kind=0x40)
    egam = next((f for _, _, f in t.frames("EGAM") if f.get("TXN") is None), {})
    ok(egam.get("RESULT") == "0", "Theater EGAM.RESULT == 0", egam.get("RESULT", ""))
    ok(egam.get("IP") == "127.0.0.1" and egam.get("PORT"), "Theater EGAM hands out ip:port",
       f"{egam.get('IP')}:{egam.get('PORT')}")

    print("== RESULT ==")
    if failures:
        print(f"FAIL ({len(failures)}): " + "; ".join(failures))
        return 1
    print("PASS: FESL Hello + NuLogin + Theater CONN/USER/GDAT/EGAM all answered with the "
          "fields the client expects")
    return 0


if __name__ == "__main__":
    sys.exit(main())
