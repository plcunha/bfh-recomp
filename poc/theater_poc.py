#!/usr/bin/env python3
"""Minimal Theater server for Battlefield Heroes 1.42 (POC).

Theater reuses FESL framing over plain TCP: 12-byte header
(4 ASCII command + uint32 id + uint32 total length) followed by "k=v\\n" lines
terminated with NUL. Replies echo the request's TID and command name.

Commands handled (names from the reference implementations and the client's own
strings): CONN, USER, GLST, GDAT, ECNL, EGAM, PENT, UBRA, ECHO, plus a generic
reply for anything unknown so the client never sees a dropped handshake.
"""
import argparse
import os
import socket
import struct
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
LOG = os.path.join(HERE, "evidence", "theater.log")
os.makedirs(os.path.dirname(LOG), exist_ok=True)
_lock = threading.Lock()


def log(msg):
    line = f"{time.strftime('%H:%M:%S')} {msg}"
    print(line, flush=True)
    with _lock, open(LOG, "a") as f:
        f.write(line + "\n")


def encode(cmd, number, fields, kind=0x00):
    payload = ("\n".join(f"{k}={v}" for k, v in fields.items()) + "\n").encode("latin-1") + b"\x00"
    number = (kind << 24) | (number & 0xFFFFFF)
    return struct.pack(">4sII", cmd.encode("ascii"), number, 12 + len(payload)) + payload


def parse_payload(raw):
    text = raw.rstrip(b"\x00").decode("latin-1")
    out = {}
    for line in text.split("\n"):
        if "=" in line:
            k, v = line.split("=", 1)
            out[k] = v
    return out


# Simulated game server state
GAME_SERVERS = {
    "1": {
        "GID": "1",
        "LID": "1",
        "NAME": "POC Tutorial Server",
        "STATE": "OPEN",
        "IP": "127.0.0.1",
        "PORT": "18567",  # Game server port (from ServerSettings.con)
        "MAP": "seaside_skirmish",
        "MODE": "gpm_tut",
        "PLAYERS": "0",
        "MAXPLAYERS": "16",
    }
}

# Track clients waiting for matchmaking
PENDING_MATCH = {}  # cid -> {GID, LID, state}


class Conn:
    def __init__(self, sock, addr):
        self.sock = sock
        self.addr = addr
        self.buf = b""

    def reply(self, cmd, number, fields):
        fields = dict(fields)
        self.sock.sendall(encode(cmd, number, fields))
        log(f"  -> TX {cmd} {fields}")

    def handle(self, cmd, number, fields):
        kind = number >> 24
        num = number & 0xFFFFFF
        tid = fields.get("TID", "")
        log(f"RX {cmd} no={num} kind=0x{kind:02x} {fields}")

        base = {"TID": tid}

        if cmd == "CONN":
            base.update({"TIME": str(int(time.time())), "activityTimeoutSecs": "3600",
                         "PROT": fields.get("PROT", "2")})
            self.reply("CONN", num, base)
        elif cmd == "USER":
            base.update({"NAME": "POCHero", "CID": "1"})
            self.reply("USER", num, base)
        elif cmd == "GLST":
            # Server list - return our simulated game server
            servers = []
            for gid, srv in GAME_SERVERS.items():
                servers.append(f"{srv['GID']} {srv['LID']} {srv['NAME']} {srv['STATE']} {srv['IP']} {srv['PORT']} {srv['MAP']} {srv['MODE']} {srv['PLAYERS']} {srv['MAXPLAYERS']}")
            base.update({"LID": "1", "GID": "0", "USR": "0",
                         "servers.[]": str(len(servers))})
            for i, srv_line in enumerate(servers):
                base[f"servers.{i}"] = srv_line
            self.reply("GLST", num, base)
            log(f"  GLST returning {len(servers)} server(s)")
        elif cmd == "GDAT":
            gid = fields.get("GID", "0")
            srv = GAME_SERVERS.get(gid, GAME_SERVERS["1"])
            base.update({"GID": gid, "LID": fields.get("LID", "1"),
                         "NAME": srv["NAME"], "STATE": srv["STATE"]})
            self.reply("GDAT", num, base)
        elif cmd == "ECNL":
            base.update({"GID": fields.get("GID", "0"), "LID": fields.get("LID", "1")})
            self.reply("ECNL", num, base)
        elif cmd == "EGAM":
            # Enter Game - client wants to join a server
            gid = fields.get("GID", "1")
            lid = fields.get("LID", "1")
            cid = fields.get("CID", "1")
            srv = GAME_SERVERS.get(gid, GAME_SERVERS["1"])
            # Tell client to connect to the game server
            base.update({
                "GID": gid,
                "LID": lid,
                "IP": srv["IP"],
                "PORT": srv["PORT"],
                "RESULT": "0",
            })
            self.reply("EGAM", num, base)
            log(f"  EGAM: client {cid} directed to game server {srv['IP']}:{srv['PORT']} for GID={gid}")
        elif cmd == "PENT":
            # Player Enter - game server notifies theater that player joined
            gid = fields.get("GID", "1")
            cid = fields.get("CID", "1")
            base.update({"GID": gid, "CID": cid, "RESULT": "0"})
            self.reply("PENT", num, base)
            log(f"  PENT: player {cid} entered game {gid}")
        elif cmd == "UBRA":
            base.update({"GID": fields.get("GID", "1"), "CID": fields.get("CID", "1")})
            self.reply("UBRA", num, base)
        elif cmd == "ECHO":
            base.update({"ECHO": fields.get("ECHO", "")})
            self.reply("ECHO", num, base)
        else:
            # Echo TID back with no payload so the client's transaction completes.
            self.reply(cmd, num, base)

    def loop(self):
        while True:
            data = self.sock.recv(65536)
            if not data:
                return
            self.buf += data
            while len(self.buf) >= 12:
                cmd, number, length = struct.unpack(">4sII", self.buf[:12])
                cmd = cmd.decode("latin-1").rstrip("\x00")
                if length < 12 or length > 4 * 1024 * 1024:
                    log(f"!! bad length {length} for {cmd!r}")
                    self.buf = b""
                    break
                if len(self.buf) < length:
                    break
                self.handle(cmd, number, parse_payload(self.buf[12:length]))
                self.buf = self.buf[length:]


def xor_gamespy(data):
    """Theater UDP datagrams are XOR'd with the ASCII key "gameSpy" (appendix of
    the master-protocol spec)."""
    key = b"gameSpy"
    return bytes(b ^ key[i % len(key)] for i, b in enumerate(data))


def udp_loop(sock):
    while True:
        try:
            data, addr = sock.recvfrom(65536)
        except OSError:
            return
        raw = data
        encoding = "plain"
        if len(data) < 12 or not (65 <= data[0] <= 90 and 65 <= data[1] <= 90):
            data = xor_gamespy(raw)
            encoding = "xor"
        try:
            cmd, number, length = struct.unpack(">4sII", data[:12])
        except struct.error:
            log(f"UDP bad datagram from {addr} len={len(raw)}")
            continue
        cmd = cmd.decode("latin-1").rstrip("\x00")
        fields = parse_payload(data[12:length]) if 12 <= length <= len(data) else {}
        log(f"UDP RX {cmd} from {addr} ({encoding}) {fields}")
        tid = fields.get("TID", "")
        if cmd == "ECHO":
            answer = {"TID": tid, "TXN": "ECHO", "IP": addr[0], "PORT": str(addr[1]),
                      "ERR": "0", "TYPE": "1"}
        else:
            answer = {"TID": tid, "TXN": cmd, "ERR": "0"}
        payload = encode(cmd, number & 0xFFFFFF, answer)
        if encoding == "xor":
            payload = xor_gamespy(payload)
        sock.sendto(payload, addr)
        log(f"UDP TX {cmd} -> {addr} {answer}")


def serve(sock, addr):
    c = Conn(sock, addr)
    try:
        sock.settimeout(3600)
        log(f"== theater client {addr}")
        c.loop()
    except Exception as e:  # noqa: BLE001
        log(f"!! {addr} {type(e).__name__}: {e}")
    finally:
        log(f"closed {addr}")
        try:
            sock.close()
        except Exception:  # noqa: BLE001
            pass


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=18275)
    a = ap.parse_args()
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind((a.host, a.port))
    srv.listen(16)
    log(f"theater POC listening on {a.host}:{a.port}")
    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    udp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    udp.bind((a.host, a.port))
    threading.Thread(target=udp_loop, args=(udp,), daemon=True).start()
    log(f"theater POC UDP listening on {a.host}:{a.port}")
    while True:
        s, addr = srv.accept()
        threading.Thread(target=serve, args=(s, addr), daemon=True).start()


if __name__ == "__main__":
    main()
