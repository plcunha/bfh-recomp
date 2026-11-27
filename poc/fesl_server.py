#!/usr/bin/env python3
"""
Minimal FESL server for Battlefield Heroes 1.42
Handles Hello, MemCheck, NuLogin to get client to main menu.
"""
import ssl
import socket
import struct
import threading
import time
import logging

logging.basicConfig(level=logging.DEBUG, format='%(asctime)s [%(levelname)s] %(message)s')
log = logging.getLogger(__name__)

CERT_FILE = "/root/bfh-work/poc/fesl_cert.pem"
KEY_FILE = "/root/bfh-work/poc/fesl_key.pem"
HOST = "127.0.0.1"
PORT = 18270

# FESL packet structure:
# Type: 4 bytes ASCII (e.g., "fsys")
# ID: 4 bytes big-endian uint32
# Length: 4 bytes big-endian uint32 (total packet length including header)
# Data: Length - 12 bytes, key=value pairs separated by \n

def encode_packet(pkt_type, pkt_id, data_dict):
    """Encode a FESL packet."""
    data_str = "\n".join(f"{k}={v}" for k, v in data_dict.items())
    data_bytes = data_str.encode('ascii')
    length = 12 + len(data_bytes)
    header = struct.pack('>4sII', pkt_type.encode('ascii'), pkt_id, length)
    return header + data_bytes

def decode_packet(data):
    """Decode a FESL packet."""
    if len(data) < 12:
        return None
    pkt_type, pkt_id, length = struct.unpack('>4sII', data[:12])
    pkt_type = pkt_type.decode('ascii').rstrip('\x00')
    if len(data) < length:
        return None
    payload = data[12:length].decode('ascii')
    fields = {}
    for line in payload.split('\n'):
        if '=' in line:
            k, v = line.split('=', 1)
            fields[k] = v
    return pkt_type, pkt_id, length, fields

class FESLClient:
    def __init__(self, conn, addr):
        self.conn = conn
        self.addr = addr
        self.buffer = b""
        self.packet_id = 0
        self.running = True
        
    def send(self, pkt_type, fields):
        self.packet_id += 1
        pkt = encode_packet(pkt_type, self.packet_id, fields)
        log.debug(f"TX [{self.addr}] type={pkt_type} id={self.packet_id} fields={fields}")
        self.conn.sendall(pkt)
        
    def handle_hello(self, pkt_id, fields):
        log.info(f"Hello from client: {fields}")
        # Server Hello response
        self.send("fsys", {
            "TXN": "Hello",
            "domainPartition.domain": "eagames",
            "domainPartition.subDomain": "bfwest-dedicated",
            "curTime": time.strftime("%b-%d-%Y %H:%M:%S UTC", time.gmtime()),
            "activityTimeoutSecs": "3600",
            "messengerIp": "messaging.ea.com",
            "messengerPort": "13505",
            "theaterIp": "127.0.0.1",  # Point to local theater
            "theaterPort": "18275",
        })
        
    def handle_memcheck(self, pkt_id, fields):
        log.debug(f"MemCheck from client: {fields}")
        # Respond with result=0
        self.send("fsys", {
            "TXN": "MemCheck",
            "result": "0",
        })
        
    def handle_nulogin(self, pkt_id, fields):
        log.info(f"NuLogin from client: nuid={fields.get('nuid', '?')}")
        # Accept any login for testing
        self.send("acct", {
            "TXN": "Login",
            "lkey": "test_lkey_12345",
            "profileId": "1",
            "userId": "1",
            "displayName": fields.get('nuid', 'TestPlayer'),
        })
        
    def handle_getping(self, pkt_id, fields):
        log.debug(f"GetPingSites from client")
        self.send("fsys", {
            "TXN": "GetPingSites",
            "pingSite.0": "127.0.0.1:18275",  # theater
        })
        
    def handle_getachievementdefs(self, pkt_id, fields):
        log.debug(f"GetAchievementGroupDefinitions")
        self.send("achi", {
            "TXN": "GetAchievementGroupDefinitions",
            "names.[]": "2",
            "names.0": "Multiplayer",
            "names.1": "Singleplayer",
        })
        
    def handle_getachievementbygroup(self, pkt_id, fields):
        log.debug(f"GetAchievementDefinitionsByGroup")
        self.send("achi", {
            "TXN": "GetAchievementDefinitionsByGroup",
            "names.[]": "2",
            "names.0": "Multiplayer",
            "names.1": "Singleplayer",
        })
        
    def process_packet(self, pkt_type, pkt_id, fields):
        txn = fields.get("TXN", "")
        log.debug(f"RX [{self.addr}] type={pkt_type} id={pkt_id} TXN={txn} fields={fields}")
        
        if txn == "Hello":
            self.handle_hello(pkt_id, fields)
        elif txn == "MemCheck":
            self.handle_memcheck(pkt_id, fields)
        elif txn == "NuLogin":
            self.handle_nulogin(pkt_id, fields)
        elif txn == "GetPingSites":
            self.handle_getping(pkt_id, fields)
        elif txn == "GetAchievementGroupDefinitions":
            self.handle_getachievementdefs(pkt_id, fields)
        elif txn == "GetAchievementDefinitionsByGroup":
            self.handle_getachievementbygroup(pkt_id, fields)
        else:
            log.warning(f"Unhandled TXN: {txn}")
            
    def run(self):
        try:
            while self.running:
                data = self.conn.recv(4096)
                if not data:
                    break
                self.buffer += data
                
                while len(self.buffer) >= 12:
                    pkt_type, pkt_id, length, fields = decode_packet(self.buffer)
                    if pkt_type is None:
                        break
                    if len(self.buffer) < length:
                        break
                    self.process_packet(pkt_type, pkt_id, fields)
                    self.buffer = self.buffer[length:]
        except Exception as e:
            log.error(f"Client error: {e}")
        finally:
            self.conn.close()
            log.info(f"Client disconnected: {self.addr}")

def main():
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(CERT_FILE, KEY_FILE)
    # Allow SSLv3 for compatibility (the game uses SSL 3.0 / TLS_RSA_WITH_RC4_128_SHA)
    # Note: Modern OpenSSL may not support SSLv3 or RC4. Use compatible ciphers.
    try:
        context.options &= ~ssl.OP_NO_SSLv3
    except AttributeError:
        pass  # SSLv3 not available in this OpenSSL build
    context.set_ciphers("DEFAULT@SECLEVEL=0")
    
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((HOST, PORT))
    sock.listen(5)
    
    log.info(f"FESL server listening on {HOST}:{PORT} with TLS")
    
    while True:
        conn, addr = sock.accept()
        log.info(f"New connection from {addr}")
        try:
            tls_conn = context.wrap_socket(conn, server_side=True)
            client = FESLClient(tls_conn, addr)
            thread = threading.Thread(target=client.run, daemon=True)
            thread.start()
        except Exception as e:
            log.error(f"TLS handshake failed: {e}")
            conn.close()

if __name__ == "__main__":
    main()