#!/usr/bin/env python3
"""Magma ("nucleus") HTTPS backend for Battlefield Heroes 1.42 — POC.

Findings that drive the shapes below (from bfheroes.exe strings, Magma.cpp):
  * `nucleus/authToken`            -> parser looks for a `token` node
  * `nucleus/name/%I64d`           -> `MagmaNameResult` looks for a `name` node
  * `nucleus/wallets/%I64d`        -> billingAccounts/walletAccount/currency,balance
  * `nucleus/entitlements/%I64d`   -> entitlement/entitlementId,entitlementTag,useCount,status
  * `nucleus/personas/%s`          -> persona/userId,displayName,namespaceName
  * `ofb/products`                 -> products/product/productId,pricePoints
  * errors are reported as `Magma request %s responded with error %d: %s`
Everything is logged so the next iteration is data-driven, not guesswork.
"""
import http.server
import os
import re
import ssl
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
LOG = os.path.join(HERE, "evidence", "magma-https.log")
CERT = os.path.join(HERE, "magma_cert.pem")
KEY = os.path.join(HERE, "magma_key.pem")
os.makedirs(os.path.dirname(LOG), exist_ok=True)

# MEASURED (card t_b402c487): the client's TiXml rejects a body that starts with
# an XML declaration -- `sub_0068809c` then stores code 0x1771 ("parse failed"),
# which the caller turns into "magma rejected request" -> Backend Error #1002.
# Every Magma response the client parses must therefore start directly with the
# root element.  (The game's own XML files, all parsed fine by the same TiXml,
# carry no declaration either.)
XML_HEAD = ""

# The relationship-status update is the one Magma transaction this client
# denied (error 6003) against `<relationship><status>ACTIVE</status>`; these
# are the shapes its own parsers accept elsewhere, walked one per request.
_REL_BODIES = [
    "<success></success>",
    "<update><status>ACTIVE</status></update>",
    "<relationship><status>ACTIVE</status></relationship>",
]
_REL_N = 0


# --- MEASURED (card t_b402c487, R37): the client's XML parser reads a tag name
# as "everything up to the next whitespace".  Its '<', '>' and '/' tests do not
# stop the name, so `<success>` yields the node value "success>" (measured on
# the game's own mod.xml: "mod>", and on a Magma body: "success></success>"),
# and `strcmp(value, "success")` can never match.  The characters after the
# name must therefore be whitespace before the '>' (or before an attribute
# name/value and before '='), exactly like the game's own XML files, which are
# written one tag per line.  This rewriter puts every body into that dialect:
#
#     <success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>
#  -> <success
#     ><token
#     code
#     =
#     "NEW_TOKEN"
#     >POC-TOKEN-0001</token></success
#     >
#
# Measured both ways with the token probe: root name "success" (7 chars) and
# `[magma] token len=14 code=0`; an attribute keeps working when split this way.
_ATTR = re.compile(r'([^\s=<>/]+)\s*=\s*"([^"]*)"')


def xml_dialect(xml):
    """Rewrite compact XML into the dialect this client's parser accepts."""
    out = []
    i, n = 0, len(xml)
    while i < n:
        if xml[i] != '<':
            j = xml.find('<', i)
            j = n if j < 0 else j
            out.append(xml[i:j])
            i = j
            continue
        j = xml.find('>', i)
        if j < 0:                      # unterminated tag: leave it alone
            out.append(xml[i:])
            break
        tag = xml[i + 1:j]
        if tag.startswith('!'):        # comment / doctype
            out.append(xml[i:j + 1])
        elif tag.startswith('?'):      # processing instruction
            out.append(xml[i:j + 1])
        elif tag.startswith('/'):      # end tag
            out.append('</' + tag[1:].strip() + '>')
        elif tag.endswith('/'):        # self closing
            name = tag[:-1].strip().split()[0]
            out.append('<%s\n/>' % name)
        else:
            body = tag.strip()
            m0 = re.match(r'[^\s=<>/]+', body)
            name = m0.group(0) if m0 else ''
            attrs = ['%s\n=\n"%s"\n' % (m.group(1), m.group(2))
                     for m in _ATTR.finditer(body[m0.end():] if m0 else '')]
            out.append('<%s\n%s>' % (name, ''.join(attrs)))
        i = j + 1
    return ''.join(out)



def log(msg):
    line = f"{time.strftime('%H:%M:%S')} {msg}"
    print(line, flush=True)
    with open(LOG, "a") as f:
        f.write(line + "\n")


PERSONAS = {
    # first entry is the default (the owner's client: pt-BR Chrome, no hint)
    "default": ("POCHero", "1", "POC-TOKEN-0001"),
    # A test client sets Accept-Language to carry the "poc-test" hint (see the POC test
    # driver): a second persona exists so a test login never takes over the owner's hero.
    "poc-test": ("POCTest", "2", "POC-TOKEN-0002"),
}


def persona_for(headers):
    """(name, userId, token) — picked from the client's Accept-Language hint.

    Magma is asked for authToken before anything identifies the user, so the POC needs a
    channel the *browser* controls. Accept-Language is one: it is sent on every fetch and
    the test Chrome sets it explicitly, while the owner's browser keeps its own.
    """
    lang = (headers.get("Accept-Language") or "").lower()
    return PERSONAS["poc-test"] if "poc-test" in lang else PERSONAS["default"]


def body_for(path, headers=None):
    """Return (content_type, body) for a Magma request.

    Root element names come from the client's own parsers in .rdata:
      * MagmaGetWalletsResult      -> root <billingAccounts>, children <walletAccount>
      * MagmaGetOffersResult       -> root <products>, children <product>
      * MagmaGetInventoryResult    -> <entitlement> with entitlementId/entitlementTag/status
      * MagmaNameResult            -> <success><name>
      * authToken                  -> <success><token>
    """
    p = path.split("?")[0]
    name, user_id, token = persona_for(headers or {})
    if p.endswith("/nucleus/authToken"):
        ov = "/tmp/magma_token_body.xml"
        if os.path.exists(ov):
            with open(ov, "rb") as f:
                return "text/xml", f.read().decode("utf-8", "replace")
        # Compact on purpose: `xml_dialect()` at send time puts it into the
        # whitespace-delimited shape the client's parser requires (see above).
        # Token text must be 14 chars -- `[magma] token len=14 code=0` is the
        # probe that proves MagmaNewNucleusTokenResult() accepted the body.
        return "text/xml", XML_HEAD + (
            '<success><token code="NEW_TOKEN">%s</token></success>' % token)
    if "/nucleus/name/" in p:
        return "text/xml", XML_HEAD + "<success><name>%s</name></success>" % name
    if "/nucleus/personas/" in p:
        return "text/xml", XML_HEAD + (
            "<success><personas><persona><userId>%s</userId>"
            "<displayName>%s</displayName>"
            "<namespaceName>bfheroes_web</namespaceName></persona></personas></success>"
            % (user_id, name))
    if "/nucleus/wallets/" in p:
        return "text/xml", XML_HEAD + (
            "<billingAccounts>"
            "<walletAccount><currency>hp</currency><balance>1000</balance></walletAccount>"
            "<walletAccount><currency>bf</currency><balance>1000</balance></walletAccount>"
            "</billingAccounts>")
    if "/nucleus/entitlements/" in p:
        return "text/xml", XML_HEAD + (
            "<entitlements>"
            "<entitlement><entitlementId>3011</entitlementId>"
            "<entitlementTag>WEST_Custom_Item_3011</entitlementTag>"
            "<status>ACTIVE</status><userId>%s</userId></entitlement>"
            "<entitlement><entitlementId>3012</entitlementId>"
            "<entitlementTag>WEST_Custom_Item_3012</entitlementTag>"
            "<status>ACTIVE</status><userId>%s</userId></entitlement>"
            "<entitlement><entitlementId>3005</entitlementId>"
            "<entitlementTag>WEST_Custom_Item_3005</entitlementTag>"
            "<status>ACTIVE</status><userId>%s</userId></entitlement>"
            "<entitlement><entitlementId>3006</entitlementId>"
            "<entitlementTag>WEST_Custom_Item_3006</entitlementTag>"
            "<status>ACTIVE</status><userId>%s</userId></entitlement>"
            "<entitlement><entitlementId>51</entitlementId>"
            "<entitlementTag>WEST_Custom_Item_51</entitlementTag>"
            "<status>ACTIVE</status><userId>%s</userId></entitlement>"
            "<entitlement><entitlementId>54</entitlementId>"
            "<entitlementTag>WEST_Custom_Item_54</entitlementTag>"
            "<status>ACTIVE</status><userId>%s</userId></entitlement>"
            "</entitlements>" % ((user_id,) * 6))
    if "/nucleus/entitlement/" in p:
        return "text/xml", XML_HEAD + (
            "<entitlement><status>ACTIVE</status><useCount>0</useCount></entitlement>")
    if "/ofb/products" in p:
        return "text/xml", XML_HEAD + "<products></products>"
    if "/relationships/" in p:
        # A/B (card t_05fd9e83): the client's UpdateUserStatusTransaction denied
        # `error: 6003` against `<relationship><status>ACTIVE</status></relationship>`,
        # so walk the documented Magma shapes one per request and let the
        # client's own log say which one it accepts (the variant is logged).
        global _REL_N
        k = _REL_N % len(_REL_BODIES)
        _REL_N += 1
        body = _REL_BODIES[k]
        log(f"   REL variant {k} (of {len(_REL_BODIES)}): {body}")
        return "text/xml", XML_HEAD + body
    if "/dc/submit" in p:
        return "text/xml", XML_HEAD + "<success>OK</success>"
    # Unknown paths still get a valid document so the request completes.
    return "text/xml", XML_HEAD + "<success></success>"


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def _handle(self):
        length = int(self.headers.get("Content-Length") or 0)
        body = self.rfile.read(length) if length else b""
        log(f"{self.command} {self.path}")
        for k, v in self.headers.items():
            log(f"   H {k}: {v}")
        if body:
            log(f"   B {body[:1500]!r}")
        ctype, payload = body_for(self.path, self.headers)
        if ctype == "text/xml":
            payload = xml_dialect(payload)
        payload = payload.encode()
        log(f"   -> {ctype} {payload[:300]!r}")
        self.send_response(200)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)

    do_GET = _handle
    do_POST = _handle
    do_PUT = _handle
    do_HEAD = _handle

    def log_message(self, fmt, *args):
        pass


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 443
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(CERT, KEY)
    ctx.set_ciphers("DEFAULT@SECLEVEL=0")
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", port), Handler)
    httpd.socket = ctx.wrap_socket(httpd.socket, server_side=True)
    log(f"Magma HTTPS backend listening on 127.0.0.1:{port}")
    httpd.serve_forever()


if __name__ == "__main__":
    main()
