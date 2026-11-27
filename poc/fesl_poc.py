#!/usr/bin/env python3
"""POC FESL server for Battlefield Heroes 1.42 running inside Boxedwine/WASM.

Design goals
------------
* Speak the real FESL framing: 12-byte header = 4 ASCII chars + uint32 BE
  (high byte = 0x80 response / 0xC0 request, low 24 bits = transaction number)
  + uint32 BE total length (header included). Payload is ASCII "k=v\\n" lines
  terminated with NUL.
* Speak old EA ProtoSSL: SSLv3 + RC4-SHA/MD5, RSA key exchange (tlslite-ng,
  pure python) because the host OpenSSL 3 has no SSLv3 anymore.
* Log the raw ClientHello *before* attempting the handshake so a failed
  handshake still yields evidence.
* Auto-detect plain TCP vs TLS so the same server works either way.

Nothing here is copied from OpenFESL/GoFesl: the framing and message sequence
follow the protocol description in out/12-fesl-protocol-research.md.
"""
import argparse
import os
import random
import socket
import ssl  # only used for cert parsing helpers, not for the handshake
import struct
import threading
import time
import traceback

from tlslite import TLSConnection, HandshakeSettings
from tlslite.x509 import X509
from tlslite.x509certchain import X509CertChain
from tlslite.utils.keyfactory import parsePrivateKey

HERE = os.path.dirname(os.path.abspath(__file__))
CERT = os.path.join(HERE, "fesl_cert.pem")
KEY = os.path.join(HERE, "fesl_key.pem")
LOG = os.path.join(HERE, "evidence", "fesl-server.log")
POOL_SESSIONS = 0  # pnow/Start session counter (matchmaking "id.id")

# ---------------------------------------------------------------- protocol knobs
# Every value below is a *measured* choice, kept switchable so a regression can be
# bisected from the environment instead of by editing code:
#   FESL_ORDER=push|reply   whether the MemCheck+GetSessionId pushes go out before the
#                           Hello reply (bfheroes-offline/GrzybDev order: pushes first,
#                           Hello last) or after it (what this PoC used to do).
#   FESL_SUBDOMAIN=<s>      override domainPartition.subDomain. Default = derived from the
#                           client's own clientType, per the master-protocol spec:
#                           "bfwest-server if the connected party is a server,
#                            bfwest-dedicated otherwise".
#   FESL_THEATER=0          do not open the Theater listener in this process.
ORDER = os.environ.get("FESL_ORDER", "push").lower()
SUBDOMAIN = os.environ.get("FESL_SUBDOMAIN", "").strip()
THEATER_ON = os.environ.get("FESL_THEATER", "1") != "0"
THEATER_PORT = int(os.environ.get("FESL_THEATER_PORT", "18275"))
THEATER_PORT_SERVER = 18056

# token -> (persona name, userId). The token is what Magma handed the client; NuLogin is
# what turns it into an account here, so this table IS the account model. Magma picks the
# token from the client's Accept-Language hint (poc-test -> the second persona), which is
# how a test login can run without taking the owner's hero away from him.
ACCOUNTS = {
    "POC-TOKEN-0001": ("POCHero", "1"),
    "POC-TOKEN-0002": ("POCTest", "2"),
}
DEFAULT_ACCOUNT = ACCOUNTS["POC-TOKEN-0001"]

# The identity handed out by NuLogin and then presented to the Theater (USER/LKEY).
# Filled by Conn.handle on a successful login; the Theater reads it so the two
# connections agree on who is playing.
#
# TWO tickets exist in a FESL session and the client is right to use them that way:
#   * the ACCOUNT ticket (fsys/Login, acct/NuLogin)  -> POC-LKEY-<userId>
#   * the PERSONA ticket (acct/NuLoginPersona)       -> POC-PLKEY-<userId>-<personaId>
# The Theater's USER carries the PERSONA one (measured 2026-11-22 16:36:
# LKEY=POC-LKEY-0002 right after NuLoginPersona; the 12:29 run of the BottleShip
# build carried the account one).  Validating USER against the single "lkey" slot
# therefore reported MISMATCH for a perfectly good ticket -- the ticket set is what
# the Theater has to check, and it must contain every ticket this process issued.
_identity = {"name": DEFAULT_ACCOUNT[0], "userId": DEFAULT_ACCOUNT[1],
             "profileId": DEFAULT_ACCOUNT[1], "lkey": "POC-LKEY-0001"}
_theater_tickets = {"POC-LKEY-0001"}     # every ticket the Theater may accept on USER
_identity_lock = threading.Lock()
_sessions = {}          # persona name -> the Conn currently logged in as it
_sessions_lock = threading.Lock()
# How long a replaced login keeps its socket before it is closed. Long enough for the
# newcomer to send its next frame (proving it is the live one), short enough that a real
# duplicate session does not linger: see Conn._claim_account.
RELOGIN_GRACE_S = 6.0
os.makedirs(os.path.dirname(LOG), exist_ok=True)

_lock = threading.Lock()


def log(msg):
    line = f"{time.strftime('%H:%M:%S')} {msg}"
    print(line, flush=True)
    with _lock:
        with open(LOG, "a") as f:
            f.write(line + "\n")


# ---------------------------------------------------------------- FESL_TS=1
# (card t_52fcc0f8) Linha do tempo em ms de parede.  Cada record que este
# servidor ESCREVE e cada byte que ele LE aparecem com o instante exato, para
# comparar com o [netts] do cliente: a pergunta e' "o ServerHello saiu antes ou
# depois de o cliente desistir?".  Desligado (default) nao muda nada.
TS = os.environ.get("FESL_TS", "") not in ("", "0")


def ts_log(msg):
    if not TS:
        return
    t = time.time()
    line = (time.strftime("%H:%M:%S", time.localtime(t)) + f".{int((t % 1) * 1000):03d} TS {msg}")
    print(line, flush=True)
    with _lock:
        with open(LOG, "a") as f:
            f.write(line + "\n")


class TSSock:
    """Proxy de socket que carimba send/recv (FESL_TS=1).  O tlslite envolve o
    socket em BufferedSocket, que delega em .send/.sendall/.recv -- por isso o
    proxy so' precisa destes quatro mais o repasse por __getattr__."""

    def __init__(self, sock, tag):
        self._s = sock
        self._tag = tag

    def __getattr__(self, name):
        return getattr(self._s, name)

    def send(self, data):
        n = self._s.send(data)
        ts_log(f"{self._tag} SEND {len(data)} B -> {n}")
        return n

    def sendall(self, data):
        r = self._s.sendall(data)
        ts_log(f"{self._tag} SENDALL {len(data)} B")
        return r

    def recv(self, n, *a):
        d = self._s.recv(n, *a)
        ts_log(f"{self._tag} RECV {len(d) if d else 0} B (ask {n}{', PEEK' if a else ''})")
        return d

    def close(self):
        ts_log(f"{self._tag} CLOSE")
        return self._s.close()


# ---------------------------------------------------------------- FESL framing

def encode(pkt_type, txn_no, fields, kind=0x80):
    """kind: 0x80 response, 0xC0 request, 0x00 raw/push number."""
    lines = []
    for k, v in fields.items():
        lines.append(f"{k}={v}")
    payload = ("\n".join(lines) + "\n").encode("ascii")
    payload += b"\x00"
    number = (kind << 24) | (txn_no & 0xFFFFFF)
    header = struct.pack(">4sII", pkt_type.encode("ascii"), number, 12 + len(payload))
    return header + payload


def parse_payload(raw):
    text = raw.rstrip(b"\x00").decode("latin-1")
    out = {}
    for line in text.split("\n"):
        if "=" in line:
            k, v = line.split("=", 1)
            out[k] = v
    return out


def keepalive(conn):
    """Heartbeat: the protocol spec says MemCheck is a 10 s heartbeat in BOTH
    directions and that a missing MemCheck is treated as connection loss. The
    client stops at the hero-select screen and, ~90 s later, raises
    "Unable to connect (1009)" when it only ever sees the single MemCheck sent
    with the Hello reply. So push MemCheck every 8 s, plus a Ping every 100 s.
    """
    last_ping = time.time()
    while True:
        time.sleep(8)
        try:
            conn._push("fsys", {"TXN": "MemCheck", "memcheck.[]": "0",
                                "salt": str(random.randint(1, 0x7FFFFFFF))})
            if time.time() - last_ping >= 100:
                last_ping = time.time()
                conn._push("fsys", {"TXN": "Ping"})
        except Exception:  # noqa: BLE001
            return


class Conn:
    def __init__(self, sock, addr):
        self.sock = sock
        self.addr = addr
        self.buf = b""
        self.stream = sock  # replaced by TLSConnection when TLS is used
        self.tls = False
        self.send_lock = threading.Lock()
        self.account = DEFAULT_ACCOUNT
        # Set False the moment this connection ends: the re-login handover consults it
        # before it closes a replaced socket, so a newcomer that died is not allowed to
        # retire a session that is still serving.
        self.alive = True

    # -------------------------------------------------------------- sessions
    def _claim_account(self, name):
        """Take the persona for this connection, retiring an older login of the same one.

        A reload leaves the previous session's socket open from the server's point of
        view (the browser never sends Goodbye, and the relay may hold the TCP for a
        while). Without a takeover the second login silently coexists with a zombie, the
        client sees a session it does not own, and the next request that needs the
        persona fails — the owner's "Unable to connect (1000)".

        The retirement is *graceful* on purpose. One client can legitimately hold two
        sockets (it opens one for the fsys stream and one for the acct traffic, and it
        retries the login on a reload); closing the loser the instant the newcomer
        authenticates was measured to kill the very connection the newcomer was using,
        which then reads as "Unable to connect (1002)" a second later. So: the newcomer
        takes the registry slot immediately, the old socket is retired a few seconds
        later — and only if the newcomer is still alive. If the newcomer dies first, the
        old session gets the persona back instead of leaving it ownerless.
        """
        with _sessions_lock:
            old = _sessions.get(name)
            _sessions[name] = self
        if old is not None and old is not self:
            log(f"  (re-login: {name} taken over from {getattr(old, 'addr', '?')}; retiring it in {RELOGIN_GRACE_S}s)")
            threading.Thread(target=self._retire_previous, args=(old, name), daemon=True).start()

    def _retire_previous(self, old, name):
        time.sleep(RELOGIN_GRACE_S)
        with _sessions_lock:
            current = _sessions.get(name)
        if current is not self:
            return  # someone newer owns the persona; that login retires *us* if needed
        if not self.alive:
            with _sessions_lock:
                if _sessions.get(name) is self and old.alive:
                    _sessions[name] = old
                    log(f"  (re-login: newcomer for {name} died, previous session restored)")
            return
        log(f"  (re-login: retiring previous {name} session from {getattr(old, 'addr', '?')})")
        try:
            old.sock.shutdown(socket.SHUT_RDWR)
        except Exception:  # noqa: BLE001
            pass
        try:
            old.sock.close()
        except Exception:  # noqa: BLE001
            pass

    def _release_account(self):
        with _sessions_lock:
            for name, conn in list(_sessions.items()):
                if conn is self:
                    del _sessions[name]

    # ------------------------------------------------------------ transport
    def send(self, data):
        with self.send_lock:
            self.stream.sendall(data)

    def recv_some(self):
        return self.stream.recv(65536)

    # ------------------------------------------------------------- handlers
    def _push(self, pkt_type, fields):
        fields = dict(fields)
        self.send(encode(pkt_type, 0, fields, kind=0x00))
        log(f"  TX push {pkt_type} {fields.get('TXN')}")

    def _reply(self, pkt_type, txn_no, fields):
        self.send(encode(pkt_type, txn_no, fields, kind=0x80))
        log(f"  -> TX {pkt_type} {fields.get('TXN')} keys={len(fields)}")

    def handle(self, pkt_type, number, fields):
        global POOL_SESSIONS
        kind = number >> 24
        txn_no = number & 0xFFFFFF
        txn = fields.get("TXN", "")
        shown = {k: v for k, v in fields.items() if k != "TXN"}
        log(f"RX {pkt_type}/{txn} no={txn_no} kind=0x{kind:02x} {shown}")

        if pkt_type == "fsys" and txn == "Hello":
            # The client tells us who it is; that decides the partition it belongs to and
            # the Theater port it is allowed to use (master-protocol spec, TXN=Hello):
            #   bfwest-server      + 18056  -> a *dedicated server* connecting
            #   bfwest-dedicated   + 18275  -> a game *client* (what we serve)
            ctype = (fields.get("clientType") or "client").strip()
            is_server = ctype.startswith("server")
            subdomain = SUBDOMAIN or ("bfwest-server" if is_server else "bfwest-dedicated")
            tport = THEATER_PORT_SERVER if is_server else THEATER_PORT
            log(f"  clientType={ctype!r} -> subDomain={subdomain} theaterPort={tport}")

            # Order matters: the reference servers queue the two pushes and send the Hello
            # response last, so the client sees "heartbeat + session-id" as part of the same
            # batch it is waiting on. Measured client behaviour is identical either way for
            # the pushes, so this is the documented order by default (FESL_ORDER=reply
            # restores the old reply-first sequence).
            memcheck = {"TXN": "MemCheck", "memcheck.[]": "0",
                        "salt": random.randint(1, 0x7FFFFFFF)}
            if ORDER == "push":
                self._push("fsys", memcheck)
                self._push("gsum", {"TXN": "GetSessionId"})

            self._reply("fsys", txn_no, {
                "curTime": time.strftime("%b-%d-%Y %H:%M:%S UTC", time.gmtime()),
                "messengerIp": "127.0.0.1",
                "messengerPort": "13505",
                "TXN": "Hello",
                "domainPartition.subDomain": subdomain,
                "theaterIp": "127.0.0.1",
                "theaterPort": str(tport),
                "domainPartition.domain": "eagames",
                "activityTimeoutSecs": "3600",
            })
            log(f"  TX Hello reply (subDomain={subdomain} theaterPort={tport})")

            if ORDER != "push":
                self._push("fsys", memcheck)
                self._push("gsum", {"TXN": "GetSessionId"})

        elif txn == "MemCheck":
            log("  (client MemCheck answer, ignored)")
        elif txn == "MemCheckResult":
            log("  (client MemCheckResult, ignored)")
        elif txn == "Ping":
            log("  (client Ping, ignored)")
        elif txn == "Goodbye":
            log("  (Goodbye)")
        elif txn == "NuLogin":
            token = (fields.get("encryptedInfo") or "").strip()
            self.account = ACCOUNTS.get(token, DEFAULT_ACCOUNT)
            name, uid = self.account
            log(f"  account={name} (userId {uid}) from token {token!r}")
            self._claim_account(name)
            lkey = f"POC-LKEY-{uid.zfill(4)}"
            with _identity_lock:
                _identity.update({"name": name, "userId": uid, "profileId": uid, "lkey": lkey})
                _theater_tickets.add(lkey)
            self._reply("acct", txn_no, {
                "TXN": "NuLogin",
                "lkey": lkey,
                "nuid": fields.get("nuid", "poc@local"),
                "userId": uid,
                "profileId": uid,
                "encryptedLoginInfo": "",
            })
        elif txn == "Login":
            # fsys Login: the master-protocol spec keeps it for clients that authenticate
            # with a plaintext name/password on the fsys connection instead of going through
            # acct/NuLogin with a Magma token. Same answer shape as NuLogin: the ticket the
            # Theater will be asked for, plus the ids the client publishes to the world.
            name = (fields.get("name") or fields.get("nuid") or DEFAULT_ACCOUNT[0]).strip()
            uid = (next((u for n, u in ACCOUNTS.values() if n == name), None)
                   or DEFAULT_ACCOUNT[1])
            lkey = f"POC-LKEY-{uid.zfill(4)}"
            log(f"  fsys/Login name={name!r} clientType={fields.get('clientType')!r} -> {lkey}")
            self.account = (name, uid)
            self._claim_account(name)
            with _identity_lock:
                _identity.update({"name": name, "userId": uid, "profileId": uid, "lkey": lkey})
                _theater_tickets.add(lkey)
            self._reply(pkt_type or "fsys", txn_no, {
                "TXN": "Login",
                "lkey": lkey,
                "userId": uid,
                "profileId": uid,
                "nuid": name,
            })
        elif txn == "GetServers":
            # Only reached if the client asks; it advertises the Theater it should join.
            self._reply(pkt_type or "fsys", txn_no, {
                "TXN": "GetServers",
                "theaterIp": "127.0.0.1",
                "theaterPort": str(THEATER_PORT),
            })
        elif txn == "NuGetPersonas":
            self._reply("acct", txn_no, {
                "TXN": "NuGetPersonas",
                "personas.[]": "1",
                "personas.0": self.account[0],
            })
        elif txn == "NuLoginPersona":
            # The persona login hands out the ticket the Theater's USER will carry.
            # It has to be a ticket this server actually recorded, otherwise the
            # Theater validation (see TheaterConn.handle) rejects a valid client.
            name = fields.get("name", self.account[0])
            uid, pid = self.account[1], self.account[1]
            plkey = f"POC-PLKEY-{uid.zfill(4)}-{pid}"
            log(f"  acct/NuLoginPersona name={name!r} -> persona ticket {plkey}")
            with _identity_lock:
                _theater_tickets.add(plkey)
            self._reply("acct", txn_no, {
                "TXN": "NuLoginPersona",
                "lkey": plkey,
                "userId": self.account[1],
                "profileId": self.account[1],
                "personaId": pid,
                "name": name,
            })
        elif txn == "NuLookupUserInfo":
            # The client asks who owns the persona names it just received; an
            # error here makes it believe the account has no hero at all.
            # Field names taken from the exe (0xa8bd10..0xa8bd90):
            #   userInfo.%i.namespace / .xuid / .masterUserId / .userId / .userName
            count = int(fields.get("userInfo.[]", "1") or 1)
            reply = {"TXN": "NuLookupUserInfo", "userInfo.[]": str(count)}
            for i in range(count):
                name = fields.get(f"userInfo.{i}.userName", self.account[0])
                reply[f"userInfo.{i}.userId"] = self.account[1]
                reply[f"userInfo.{i}.userName"] = name
                reply[f"userInfo.{i}.namespace"] = "bfheroes_web"
                reply[f"userInfo.{i}.xuid"] = self.account[1]
                reply[f"userInfo.{i}.masterUserId"] = self.account[1]
                reply[f"userInfo.{i}.cid"] = self.account[1]
            self._reply("acct", txn_no, reply)
        elif txn == "NuAddPersona":
            self._reply("acct", txn_no, {
                "TXN": "NuAddPersona", "lkey": "POC-LKEY-0003",
                "userId": self.account[1], "profileId": self.account[1],
                "personaId": self.account[1], "name": fields.get("name", self.account[0]),
            })
        elif txn == "NuGetAccount":
            self._reply("acct", txn_no, {
                "TXN": "NuGetAccount",
                "heroName": self.account[0],
                "nuid": "poc@local",
                "userId": self.account[1],
                "profileId": self.account[1],
                "DOBDay": "1", "DOBMonth": "1", "DOBYear": "1990",
                "country": "US", "language": "en", "globalOptin": "0",
                "thidPartyOptin": "0",
            })
        elif txn == "GetPingSites":
            self._reply("fsys", txn_no, {
                "TXN": "GetPingSites",
                "minPingSitesToPing": "1",
                "pingSites.[]": "1",
                "pingSites.0.addr": "127.0.0.1",
                "pingSites.0.name": "POC",
                "pingSites.0.type": "0",
                "pingSites.0.port": "18275",
            })
        elif pkt_type == "pnow" and txn == "Start":
            # PlayNow entry point. For sessionType=listServers, the client expects
            # a Start reply (id.id/id.partition) followed IMMEDIATELY by a Status
            # push (kind=0x00) with sessionState=COMPLETE and the available games.
            # This matches the BFH Master Protocol (GoFesl reference).
            stype = fields.get("players.0.props.{sessionType}", "listServers")
            part = fields.get("partition.partition", "/eagames/bfwest")
            POOL_SESSIONS += 1
            session_id = str(POOL_SESSIONS)
            log(f"  pnow/Start sessionType={stype} partition={part} -> id.id={session_id}")
            self._reply("pnow", txn_no, {
                "TXN": "Start",
                "id.id": session_id,
                "id.partition": part,
                "sessionType": stype,
            })
            # Immediately push Status with the simulated game server (GID=1, LID=1)
            # This is what the client waits for before calling Theater EGAM.
            self._push("pnow", {
                "TXN": "Status",
                "id.id": session_id,
                "id.partition": part,
                "sessionState": "COMPLETE",
                "props.{}.[]": "2",
                "props.{resultType}": "JOIN",
                "props.{games}.[]": "1",
                "props.{games}.0.gid": "1",
                "props.{games}.0.lid": "1",
                "props.{games}.0.fit": "1000",
            })
        elif txn == "GetTelemetryToken":
            self._reply("acct", txn_no, {
                "TXN": "GetTelemetryToken",
                "telemetryToken": "0" * 32,
                "enabled": "0",
            })
        elif txn in ("GetStats", "GetStatsForOwners"):
            # Wire shape per the BFH master-protocol spec (and the format strings
            # at 0xa8c3d0..0xa8c440 in this exe):
            #   GetStats:            ownerId/ownerType + stats.<j>.key|value|text + stats.[]
            #   GetStatsForOwners:   stats.<i>.ownerId/ownerType +
            #                        stats.<i>.stats.<j>.key|value|text +
            #                        stats.<i>.stats.[] + stats.[]
            # `.text` is what the character-selection list renders; without it the
            # hero row exists but its label is blank.
            keys = []
            nkeys = int(fields.get("keys.[]", "0") or 0)
            for i in range(nkeys):
                k = fields.get(f"keys.{i}")
                if k:
                    keys.append(k)
            # Loadout served from stats (session 5): the equipment bar in My Stuff is
            # filled from these keys, not from the Magma entitlement XML. c_eqp is a
            # semicolon-separated slot template (10 slots); the numeric keys below it
            # are the item instance ids. See §13 of out/12-poc-report.md.
            TEMPLATE_KEYS = {
                "c_eqp": "3012;0;0;0;0;0;0;0;0;0",
            }
            defaults = {"level": "1", "xp": "0", "elo": "1000",
                        "c_kit": "1", "c_skc": "1", "c_apr": "0", "c_tut": "1",
                        "c_ltm": "0", "c_slm": "0", "c_fhrs": "0", "c_ft": "0",
                        "c_hrc": "1", "c_hrs": "0", "c_team": "1",
                        "c_ltp": "13678.0",
                        "c_wmid0": "6000", "c_wmid1": "0", "c_wmid2": "0",
                        "c_cmid0": "0", "c_cmid1": "0", "c_cmid2": "0", "c_emo": "0"}
            for k in TEMPLATE_KEYS:
                defaults[k] = TEMPLATE_KEYS[k]
            owner = fields.get("owner", self.account[1])
            otype = fields.get("ownerType", "1")

            def value_of(k):
                # aw#### are per-weapon unlock counters: 1 so the inventory lists them
                if k.startswith("aw") and k[2:].isdigit():
                    return "1"
                return defaults.get(k, "0")

            def text_of(k):
                # c_eqp carries its payload in .text (the client sends it that way too)
                if k in TEMPLATE_KEYS:
                    return TEMPLATE_KEYS[k]
                try:
                    return f"{float(value_of(k)):.4f}"
                except ValueError:
                    return value_of(k)
            if txn == "GetStatsForOwners":
                reply = {"TXN": txn, "stats.[]": "1",
                         "stats.0.ownerId": owner, "stats.0.ownerType": otype,
                         "stats.0.stats.[]": str(len(keys))}
                for j, k in enumerate(keys):
                    reply[f"stats.0.stats.{j}.key"] = k
                    reply[f"stats.0.stats.{j}.value"] = ("0" if k in TEMPLATE_KEYS else value_of(k))
                    reply[f"stats.0.stats.{j}.text"] = text_of(k)
            else:
                reply = {"TXN": txn, "ownerId": owner, "ownerType": otype,
                         "stats.[]": str(len(keys))}
                for j, k in enumerate(keys):
                    reply[f"stats.{j}.key"] = k
                    reply[f"stats.{j}.value"] = ("0" if k in TEMPLATE_KEYS else value_of(k))
                    reply[f"stats.{j}.text"] = text_of(k)
            self._reply("rank", txn_no, reply)
        elif txn == "UpdateStats":
            # Spec: the answer copies the query's values back.
            reply = {k: v for k, v in fields.items() if k != "TXN"}
            reply["TXN"] = "UpdateStats"
            self._reply("rank", txn_no, reply)
        elif txn == "NuGetEntitlements":
            self._reply("acct", txn_no, {"TXN": txn, "entitlements.[]": "0"})
        elif txn == "GetMessages":
            self._reply("acct", txn_no, {"TXN": txn, "messages.[]": "0"})
        elif txn == "GetAssociations":
            self._reply("acct", txn_no, {"TXN": txn, "associations.[]": "0"})
        elif txn == "SetPresenceStatus":
            self._reply(pkt_type, txn_no, {"TXN": txn})
        elif txn == "ModifySettings":
            self._reply(pkt_type, txn_no, {"TXN": txn})
        elif txn in ("GetRecord", "GetRecordAsMap"):
            self._reply(pkt_type, txn_no, {"TXN": txn, "rows.[]": "0"})
        elif txn == "GetLockerURL":
            self._reply(pkt_type, txn_no, {"TXN": txn,
                                           "url": "http://127.0.0.1/game/store"})
        elif txn == "GetAchievementGroupDefinitions":
            self._reply("achi", txn_no, {"TXN": txn, "names.[]": "0"})
        elif txn == "GetAchievementDefinitionsByGroup":
            self._reply("achi", txn_no, {"TXN": txn, "names.[]": "0"})
        else:
            log(f"  !! unhandled TXN {pkt_type}/{txn} -> error 99")
            self._reply(pkt_type if pkt_type else "fsys", txn_no, {
                "TXN": txn or "Unknown",
                "errorCode": "99",
                "errorContainer.[]": "0",
                "localizedMessage": "POC: unhandled transaction",
            })

    def frame_loop(self):
        while True:
            data = self.recv_some()
            if not data:
                return
            self.buf += data
            while len(self.buf) >= 12:
                pkt_type, number, length = struct.unpack(">4sII", self.buf[:12])
                pkt_type = pkt_type.decode("latin-1").rstrip("\x00")
                if length < 12 or length > 4 * 1024 * 1024:
                    log(f"!! bad length {length} in {pkt_type!r}, dropping buffer")
                    self.buf = b""
                    break
                if len(self.buf) < length:
                    break
                fields = parse_payload(self.buf[12:length])
                if "TXN" not in fields:
                    log(f"?? {pkt_type} without TXN, payload={self.buf[12:length][:120]!r}")
                self.handle(pkt_type, number, fields)
                self.buf = self.buf[length:]


# ----------------------------------------------------------------- Theater server
# The client opens a *second* TCP connection to theaterIp:theaterPort (18275 for a game
# client, 18056 for a dedicated server) as soon as the FESL side hands it a session. The
# Theater speaks the same 12-byte framing but its own vocabulary (CONN/USER/GLST/GDAT/
# ECNL/EGAM/...) and — measured on this client — answers with kind 0x00 packets. UDP on
# the same port carries GameSpy queries XOR'd with the ASCII key "gameSpy".

THEATER_TIDS = ("TID",)


def gamespy_xor(data):
    key = b"gameSpy"
    return bytes(b ^ key[i % len(key)] for i, b in enumerate(data))


class TheaterConn:
    def __init__(self, sock, addr):
        self.sock = sock
        self.addr = addr
        self.buf = b""
        self.tid = "0"

    def reply(self, cmd, number, fields):
        payload = dict(fields)
        payload.setdefault("TID", self.tid)
        self.sock.sendall(encode(cmd, number, payload, kind=0x00))
        log(f"  -> theater TX {cmd} {payload}")

    def handle(self, cmd, number, fields):
        kind = number >> 24
        num = number & 0xFFFFFF
        self.tid = fields.get("TID", self.tid)
        log(f"RX theater {cmd} no={num} kind=0x{kind:02x} {fields}")
        with _identity_lock:
            name, cid, lkey = _identity["name"], _identity["userId"], _identity["lkey"]
            tickets = set(_theater_tickets)

        if cmd == "CONN":
            # PROT is echoed: the client compares it against its own protocol version.
            self.reply("CONN", num, {"TIME": str(int(time.time())),
                                     "activityTimeoutSecs": "3600",
                                     "PROT": fields.get("PROT", "2")})
        elif cmd == "USER":
            # The LKEY is the ticket the last acct login issued: the persona ticket
            # from NuLoginPersona on this client (POC-PLKEY-...), the account ticket
            # on clients that skip persona login.  Both are valid; anything else is
            # not.  NAME is the persona the ticket belongs to.
            presented = fields.get("LKEY", "")
            ok = bool(presented) and presented in tickets
            log(f"  theater USER lkey={'match' if ok else 'MISMATCH'} "
                f"(presented {presented!r}, tickets {sorted(tickets)})")
            self.reply("USER", 0, {"NAME": name, "CID": cid})
        elif cmd == "GLST":
            # Server list, in the one-line-per-server form this client parses
            # ("GID LID NAME STATE IP PORT MAP MODE PLAYERS MAXPLAYERS"). One simulated
            # tutorial server; the id pair matches GDAT/EGAM below.
            self.reply("GLST", num, {
                "LID": "1", "GID": "0", "USR": "0", "servers.[]": "1",
                "servers.0": ("1 1 POC Tutorial Server OPEN 127.0.0.1 18567 "
                              "seaside_skirmish gpm_tut 0 16"),
            })
        elif cmd == "GDAT":
            self.reply("GDAT", num, {"GID": fields.get("GID", "1"),
                                     "LID": fields.get("LID", "1"),
                                     "NAME": "POC Tutorial Server", "STATE": "OPEN"})
        elif cmd == "ECNL":
            self.reply("ECNL", num, {"GID": fields.get("GID", "0"),
                                     "LID": fields.get("LID", "1")})
        elif cmd == "EGAM":
            # Enter Game: point the client at the game-server port that the
            # server actually bound.  `sv.serverPort` in
            # mods/bfheroes/Settings/ServerSettings.con is 18567 -- the port the
            # Refractor engine reads for the game socket -- so the default here
            # is that value and not an assumption.  BFH_GAME_PORT overrides it
            # for the run where the server logs a different port (the engine
            # falls back to a random one if 18567 is taken and
            # GameManagerSettings.setPortUnavailableBehavior is 1).  The one
            # place that knows the truth is the server's own log line, so the
            # override exists to keep this answer aligned with it.
            game_port = os.environ.get("BFH_GAME_PORT", "18567")
            self.reply("EGAM", num, {"GID": fields.get("GID", "1"),
                                     "LID": fields.get("LID", "1"),
                                     "IP": "127.0.0.1", "PORT": game_port, "RESULT": "0"})
            log(f"  EGAM: client directed to game server 127.0.0.1:{game_port} (not served)")
        elif cmd == "PENT":
            self.reply("PENT", num, {"GID": fields.get("GID", "1"),
                                     "CID": fields.get("CID", cid), "RESULT": "0"})
        elif cmd == "UBRA":
            self.reply("UBRA", num, {"GID": fields.get("GID", "1"),
                                     "CID": fields.get("CID", cid)})
        elif cmd == "ECHO":
            self.reply("ECHO", num, {"ECHO": fields.get("ECHO", "")})
        else:
            # Echo the command back with the TID so the client's transaction completes.
            self.reply(cmd, num, {})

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
                    log(f"!! theater bad length {length} for {cmd!r}")
                    self.buf = b""
                    break
                if len(self.buf) < length:
                    break
                self.handle(cmd, number, parse_payload(self.buf[12:length]))
                self.buf = self.buf[length:]


def theater_serve(sock, addr):
    c = TheaterConn(sock, addr)
    try:
        sock.settimeout(3600)
        log(f"== THEATER connection from {addr}")
        c.loop()
    except Exception as exc:  # noqa: BLE001
        log(f"!! theater {addr} {type(exc).__name__}: {exc}")
    finally:
        log(f"theater closed {addr}")
        try:
            sock.close()
        except Exception:  # noqa: BLE001
            pass


def theater_udp(sock):
    while True:
        try:
            data, addr = sock.recvfrom(65536)
        except OSError:
            return
        raw = data
        encoding = "plain"
        if len(data) < 12 or not (65 <= data[0] <= 90 and 65 <= data[1] <= 90):
            data = gamespy_xor(raw)
            encoding = "xor"
        try:
            cmd, number, length = struct.unpack(">4sII", data[:12])
        except struct.error:
            log(f"theater UDP bad datagram from {addr} len={len(raw)}")
            continue
        cmd = cmd.decode("latin-1").rstrip("\x00")
        fields = parse_payload(data[12:length]) if 12 <= length <= len(data) else {}
        log(f"theater UDP RX {cmd} from {addr} ({encoding}) {fields}")
        answer = {"TID": fields.get("TID", ""), "TXN": cmd, "ERR": "0"}
        payload = encode(cmd, number & 0xFFFFFF, answer, kind=0x00)
        if encoding == "xor":
            payload = gamespy_xor(payload)
        sock.sendto(payload, addr)


def start_theater(host, port):
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind((host, port))
    srv.listen(16)
    log(f"THEATER listening on {host}:{port} (TCP)")
    try:
        udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        udp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        udp.bind((host, port))
        threading.Thread(target=theater_udp, args=(udp,), daemon=True).start()
        log(f"THEATER listening on {host}:{port} (UDP gamespy)")
    except Exception as exc:  # noqa: BLE001
        log(f"!! theater UDP bind failed: {exc}")

    def accept_loop():
        while True:
            s, addr = srv.accept()
            threading.Thread(target=theater_serve, args=(s, addr), daemon=True).start()

    threading.Thread(target=accept_loop, daemon=True).start()


def hexdump(prefix, data, limit=192):
    body = data[:limit]
    hexs = " ".join(f"{b:02x}" for b in body)
    log(f"{prefix} ({len(data)} bytes): {hexs}")


def parse_client_hello(data):
    """Best-effort SSLv3/TLS ClientHello parser (version + cipher list + SNI)."""
    try:
        if len(data) < 9 or data[0] != 0x16:
            return "not a TLS record"
        rec_ver = "0x%02x%02x" % (data[1], data[2])
        hs_type = data[5]
        hs_len = int.from_bytes(data[6:9], "big")
        client_ver = "0x%02x%02x" % (data[9], data[10])
        off = 9 + 2 + 32
        sid_len = data[off]; off += 1 + sid_len
        cs_len = int.from_bytes(data[off:off + 2], "big"); off += 2
        ciphers = [int.from_bytes(data[off + i:off + i + 2], "big")
                   for i in range(0, cs_len, 2)]
        off += cs_len
        comp_len = data[off]; off += 1 + comp_len
        sni = None
        if hs_len > (off - 9):
            ext_total = int.from_bytes(data[off:off + 2], "big"); off += 2
            end = off + ext_total
            while off + 4 <= min(end, len(data)):
                etype = int.from_bytes(data[off:off + 2], "big")
                elen = int.from_bytes(data[off + 2:off + 4], "big")
                if etype == 0 and off + 4 + elen <= len(data):
                    blk = data[off + 4:off + 4 + elen]
                    sni = blk[5:5 + int.from_bytes(blk[3:5], "big")].decode("latin-1", "replace")
                off += 4 + elen
        names = {
            0x0005: "RC4-SHA", 0x0004: "RC4-MD5", 0x000A: "3DES-SHA",
            0x002F: "AES128-SHA", 0x0035: "AES256-SHA", 0x0033: "DHE-RSA-AES128-SHA",
            0x0039: "DHE-RSA-AES256-SHA", 0x0009: "DES-CBC-SHA", 0x006B: "NULL",
        }
        pretty = ", ".join(f"{c:#06x}({names.get(c, '?')})" for c in ciphers)
        return (f"record_ver={rec_ver} hs_type={hs_type} hs_len={hs_len} "
                f"client_version={client_ver} ciphers=[{pretty}] sni={sni}")
    except Exception as exc:  # noqa: BLE001
        return f"parse error: {exc}"


def make_tls_settings():
    s = HandshakeSettings()
    s.minVersion = (3, 0)      # SSLv3
    s.maxVersion = (3, 1)      # up to TLS 1.0 (ProtoSSL era)
    s.cipherNames = ["rc4", "3des", "aes128", "aes256"]
    s.macNames = ["sha"]
    s.dhParams = None
    s.certificateTypes = ["x509"]
    s.useExperimentalTackExtension = False
    return s


def serve_client(sock, addr, cert_chain, key, tls_mode):
    if TS:
        sock = TSSock(sock, f"{addr[1]}")
        ts_log(f"{addr[1]} == accepted")
    conn = Conn(sock, addr)
    try:
        sock.settimeout(45)
        first = sock.recv(4096, socket.MSG_PEEK)
        if not first:
            return
        hexdump(f"RAW from {addr}", first)
        is_tls = first[:1] == b"\x16"
        log(f"first bytes from {addr}: tls={is_tls} :: {parse_client_hello(first)}")

        if is_tls and tls_mode != "plain":
            settings = make_tls_settings()
            settings.validate()
            tls = TLSConnection(sock)
            log(f"TLS handshake start (SSLv3..TLS1.0, rc4/3des/aes)")
            tls.handshakeServer(certChain=cert_chain, privateKey=key, settings=settings)
            log(f"TLS handshake OK with {addr} version={tls.version} cipher={tls.getCipherImplementation()}")
            conn.stream = tls
            conn.tls = True
            sock.settimeout(3600)
            threading.Thread(target=keepalive, args=(conn,), daemon=True).start()
        conn.frame_loop()
    except Exception as exc:  # noqa: BLE001
        log(f"!! client {addr} error: {type(exc).__name__}: {exc}")
        log(traceback.format_exc().replace("\n", " | ")[:900])
    finally:
        conn.alive = False
        try:
            sock.close()
        except Exception:  # noqa: BLE001
            pass
        conn._release_account()
        log(f"closed {addr}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=18270)
    ap.add_argument("--tls", default="auto", choices=["auto", "plain", "tls"])
    args = ap.parse_args()

    cert = X509()
    cert.parse(open(CERT, "r").read())
    cert_chain = X509CertChain([cert])
    key = parsePrivateKey(open(KEY, "r").read())
    log(f"cert chain loaded: {cert_chain.getNumCerts()} cert(s); key={type(key).__name__} bits={key.n.bit_length()}")

    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind((args.host, args.port))
    srv.listen(16)
    log(f"FESL POC listening on {args.host}:{args.port} (tls={args.tls})")
    if THEATER_ON:
        try:
            start_theater(args.host, THEATER_PORT)
        except Exception as exc:  # noqa: BLE001
            # The FESL side is the deliverable; a busy theater port is logged, not fatal.
            log(f"!! theater listener could not bind {args.host}:{THEATER_PORT}: {exc}")
    while True:
        sock, addr = srv.accept()
        log(f"== connection from {addr}")
        threading.Thread(target=serve_client, args=(sock, addr, cert_chain, key, args.tls),
                         daemon=True).start()


if __name__ == "__main__":
    main()
