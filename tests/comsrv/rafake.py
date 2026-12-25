#!/usr/bin/env python3
# LinBASIC Studio - Phase 65 part 2: a stand-in for VB6's Automation Manager that replays what AUTMGR32 answered to VB6's
# client (VB-TESTS/DEV-65B: the GetIDsOfNames / Invoke payloads of RaCli65b against RaSrv65.CCalc65, ra65b/replay.json)
# and writes down every request that differs from VB6's client's. DCE/RPC over TCP without authentication (the
# client's class registered with AuthenticationLevel 1).
#   python3 rafake.py PORTFILE REPLAY.json LOG [--once]
#   python3 rafake.py PORTFILE - LOG --epmap-none     (an endpoint mapper where nothing is registered: a computer
#                                                        without the Automation Manager)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
import json, os, socket, struct, sys

NDR = bytes.fromhex('045d888aeb1cc9119fe808002b104860')


def recv_pdu(c):
    h = b''
    while len(h) < 16:
        x = c.recv(16 - len(h))
        if not x:
            return None
        h += x
    n = struct.unpack_from('<H', h, 8)[0]
    b = h
    while len(b) < n:
        x = c.recv(n - len(b))
        if not x:
            return None
        b += x
    return b


def pdu(ptype, flags, call, body):
    h = struct.pack('<BBBB4sHHI', 5, 0, ptype, flags, b'\x10\0\0\0', 16 + len(body), 0, call)
    return h + body


def norm_invoke(p):
    """what VB6's client leaves as it was in memory: the high byte of the mask word, puArgErr (the last DWORD)"""
    b = bytearray(p)
    if len(b) >= 24:
        b[23] = 0
        b[22] &= 0x0e
    if len(b) >= 4:
        b[-4:] = b'\0\0\0\0'
    return bytes(b)


def serve(conn, replay, log):
    calls = 0
    pend = b''
    while True:
        p = recv_pdu(conn)
        if p is None:
            return calls
        pt, fl = p[2], p[3]
        call = struct.unpack_from('<I', p, 12)[0]
        if pt in (11, 14):                      # bind / alter_context: accept the first context
            nctx = p[24]
            res = b''
            for i in range(nctx):
                res += struct.pack('<HH', 0, 0) + NDR + struct.pack('<I', 2)
            port = b'0\0'
            body = struct.pack('<HHI', 5840, 5840, 0x1234)
            if pt == 11:
                body += struct.pack('<H', len(port)) + port
            else:
                body += struct.pack('<H', 0)
            while (16 + len(body)) % 4:
                body += b'\0'
            body += struct.pack('<BBH', nctx, 0, 0) + res
            conn.sendall(pdu(12 if pt == 11 else 15, 3, call, body))
            continue
        if pt != 0:
            continue
        op = struct.unpack_from('<H', p, 22)[0]
        stub = p[24:]
        if fl & 1:
            pend = b''
        pend += stub
        if not fl & 2:
            continue
        stub, pend = pend, b''
        if EPMAP_NONE:                          # ept_map: no towers, EPT_S_NOT_REGISTERED
            out = b'\0' * 20 + struct.pack('<IIII', 0, 4, 0, 0) + struct.pack('<I', 0x16c9a0d6)
        elif op == 0:
            out = struct.pack('<I', 0) + os.urandom(16) + struct.pack('<I', 0)
        elif op == 2:
            out = struct.pack('<I', 0)
        elif op == 4:
            out = b'\0' * 20
        elif op == 3:
            meth = struct.unpack_from('<I', stub, 48)[0]
            n = struct.unpack_from('<I', stub, 56)[0]
            pay = stub[64:64 + n]
            if meth == 7:
                resp = struct.pack('<I', 1) + b'\0' * 12
            elif meth in (5, 6):
                exp = replay[calls] if calls < len(replay) else None
                calls += 1
                if exp is None:
                    log.write(f'call {calls}: m{meth} beyond the replay\n')
                    resp = struct.pack('<I', 0x8000FFFF) + b'\0' * 12
                else:
                    want = bytes.fromhex(exp['req'])
                    a, b = (pay, want) if meth == 5 else (norm_invoke(pay), norm_invoke(want))
                    if exp['m'] != meth or a != b:
                        log.write(f"call {calls}: m{meth} differs from VB6's m{exp['m']}\n  got  {pay.hex()}\n  vb6  {want.hex()}\n")
                    resp = bytes.fromhex(exp['resp'])
            else:
                resp = struct.pack('<I', 0x80004001) + b'\0' * 12
            out = struct.pack('<IIIII', len(resp), 0x20000, len(resp), 0, len(resp)) + resp
            while len(out) % 4:
                out += b'\0'
            out += struct.pack('<I', 0)
        else:
            conn.sendall(pdu(3, 3, call, struct.pack('<IHBBII', 0, 0, 0, 0, 0x1c010002, 0)))
            continue
        # the response, in fragments of the client's size
        off, room = 0, 5840 - 24
        room -= room % 8
        while True:
            k = min(room, len(out) - off)
            f = (1 if off == 0 else 0) | (2 if off + k >= len(out) else 0)
            body = struct.pack('<IHBB', len(out) - off, 0, 0, 0) + out[off:off + k]
            conn.sendall(pdu(2, f, call, body))
            off += k
            if off >= len(out):
                break


EPMAP_NONE = '--epmap-none' in sys.argv


def main():
    portfile, logf = sys.argv[1], sys.argv[3]
    replay = [] if sys.argv[2] == '-' else json.load(open(sys.argv[2]))
    s = socket.socket()
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('127.0.0.1', 0))
    s.listen(4)
    with open(portfile + '.tmp', 'w') as f:
        f.write(str(s.getsockname()[1]))
    os.rename(portfile + '.tmp', portfile)
    total = 0
    with open(logf, 'w') as log:
        while True:
            c, _ = s.accept()
            total += serve(c, replay, log)
            c.close()
            log.flush()
            if '--once' in sys.argv:
                break
        log.write(f'calls {total} of {len(replay)}\n')


if __name__ == '__main__':
    main()
