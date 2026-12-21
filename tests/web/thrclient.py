#!/usr/bin/env python3
"""thrclient.py URL OUT [ROUNDS] - Phase 57b: requests at once against Thr57's WebClass1.ASP (VB-TESTS/DEV-57/thr).
Each response: id=..;thread=..;count=..;first=..;app=..;t0=..;t1=.. (the module counter of the thread that ran it, the
first request that thread ran, the Application's counter). OUT: what VB6's apartment-threaded DLL shows, as properties
that do not depend on which thread got which request; OUT.raw: the responses."""
import socket
import sys
import threading
import time
import urllib.parse


def get(base, q):
    u = urllib.parse.urlsplit(base)
    s = socket.create_connection((u.hostname, u.port or 80), timeout=60)
    path = u.path + 'WebClass1.ASP?' + q
    s.sendall(f'GET {path} HTTP/1.1\r\nHost: {u.hostname}\r\nConnection: close\r\nUser-Agent: thrclient\r\n\r\n'.encode())
    b = b''
    while True:
        d = s.recv(65536)
        if not d:
            break
        b += d
    s.close()
    head, _, body = b.partition(b'\r\n\r\n')
    return head.split(b'\r\n')[0].decode(), body.decode('latin-1')


def main():
    base, out = sys.argv[1], sys.argv[2]
    rounds = int(sys.argv[3]) if len(sys.argv) > 3 else 2
    if not base.endswith('/'):
        base += '/'
    res, raw = [], []
    lock = threading.Lock()

    def one(i, sleep):
        st, body = get(base, f'id={i}&sleep={sleep}')
        with lock:
            raw.append(f'{i} {st} {body}')
            res.append((i, st, body))
    n = 0
    t_start = time.time()
    for r in range(rounds):
        ths = []
        for k in range(8):                      # 8 at once, each 1.5 s
            n += 1
            t = threading.Thread(target=one, args=(f'c{n}', 1500))
            t.start()
            ths.append(t)
            time.sleep(0.05)
        for t in ths:
            t.join()
        for k in range(12):                     # 12 one after another
            n += 1
            one(f's{n}', 0)
    took = time.time() - t_start
    with open(out + '.raw', 'w') as f:
        f.write(f'took {took:.2f}s\n' + '\n'.join(sorted(raw)) + '\n')
    lines = []
    ok = all(st.endswith('200 OK') for _, st, _ in res)
    recs = []
    for i, st, body in res:
        d = dict(kv.split('=', 1) for kv in body.strip().split(';') if '=' in kv)
        for k in ('t0', 't1'):                  # (a decimal comma in some locales)
            d[k] = d.get(k, '0').replace(',', '.')
        if 'count' in d and 'thread' in d:
            recs.append(d)
    lines.append(f'requests {len(res)} all 200 OK: {"yes" if ok else "no"}')
    threads = {}
    for d in recs:
        threads.setdefault(d.get('thread'), []).append(d)
    lines.append(f'more than one thread: {"yes" if len(threads) > 1 else "no"}')
    iv = sorted((float(d['t0']), float(d['t1'])) for d in recs if d.get('id', '').startswith('c'))
    most = max(sum(1 for a, b in iv if a <= t < b) for t, _ in iv) if iv else 0
    lines.append(f'requests running at once (the 8 of a round, 1.5 s each): {"yes" if most >= 4 else "no"}')
    lines.append(f'the rounds took less than the sum of their sleeps: {"yes" if took < rounds * 8 * 1.5 else "no"}')
    good = True
    firsts = True
    for tid, ds in threads.items():
        ds.sort(key=lambda d: (float(d['t0']), int(d['count'])))
        cs = [int(d['count']) for d in ds]
        if cs != list(range(1, len(cs) + 1)):
            good = False
        if ds and ds[0]['first'] != ds[0]['id']:
            firsts = False
        if any(d['first'] != ds[0]['first'] for d in ds):
            firsts = False
    lines.append(f'each thread counts its own requests 1, 2, 3 ... (module data per thread): {"yes" if good else "no"}')
    lines.append(f'each thread keeps the id of its own first request (module data per thread): {"yes" if firsts else "no"}')
    apps = sorted(int(d['app']) for d in recs)
    lines.append(f'the Application counter is shared (1..{len(recs)} once each): {"yes" if apps == list(range(1, len(recs) + 1)) else "no"}')
    with open(out, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    with open(out + '.raw', 'a') as f:
        f.write(f'threads {len(threads)} most-at-once {most}\n')
    print('\n'.join(lines))


main()
