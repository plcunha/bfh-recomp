#!/usr/bin/env python3
"""Theater sniffer: accepts the BFH client's Theater TCP connection and logs the
raw handshake so the real packet layout can be derived from bytes, not guesses."""
import socket, threading, time, os

LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "evidence", "theater.log")
lock = threading.Lock()


def log(msg):
    line = f"{time.strftime('%H:%M:%S')} {msg}"
    print(line, flush=True)
    with lock, open(LOG, "a") as f:
        f.write(line + "\n")


def dump(prefix, data):
    hexs = " ".join(f"{b:02x}" for b in data[:400])
    asc = "".join(chr(b) if 32 <= b < 127 else "." for b in data[:400])
    log(f"{prefix} len={len(data)} hex={hexs}")
    log(f"{prefix} ascii={asc}")


def serve(sock, addr):
    try:
        sock.settimeout(30)
        first = sock.recv(4096)
        if not first:
            log(f"{addr} closed immediately")
            return
        dump(f"RX {addr}", first)
        # keep the socket open so the client does not immediately retry
        end = time.time() + 20
        while time.time() < end:
            try:
                d = sock.recv(4096)
                if not d:
                    break
                dump(f"RX {addr}", d)
            except socket.timeout:
                break
    except Exception as e:
        log(f"{addr} error {type(e).__name__}: {e}")
    finally:
        log(f"closed {addr}")
        sock.close()


def main():
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(("127.0.0.1", 18275))
    srv.listen(16)
    log("theater sniffer listening on 127.0.0.1:18275")
    while True:
        s, a = srv.accept()
        log(f"== connection from {a}")
        threading.Thread(target=serve, args=(s, a), daemon=True).start()


if __name__ == "__main__":
    main()
