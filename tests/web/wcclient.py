#!/usr/bin/env python3
"""wcclient.py BASE OUT [STEPS] - Phase 57: a scripted browser for the WebClass oracle.
BASE: http://host:port/app/ ; OUT: the normalized transcript ; OUT.raw: the raw responses.
Each step: an HTTP request on a fresh connection (cookies kept as a browser keeps them), its response
normalized: the status line, the headers that matter (Date / Server dropped, Expires as its distance from
Date, the ASP session cookie's name and value as ASPSESSIONID*=*), then the body's bytes."""
import email.utils
import re
import socket
import sys
import urllib.parse

UA = 'Mozilla/4.0 (compatible; MSIE 6.0; Windows NT 5.1)'


def steps(app):
    a = 'WebClass1.ASP'
    s = [
        ('start', 'GET', a, {}, None),
        ('page2', 'GET', a + '?WCI=Page2&WCU=', {}, None),
        ('page2-rescan', 'GET', a + '?WCI=Page2&WCU=abc&rescan=1', {}, None),
        ('page2-rescan2', 'GET', a + '?WCI=Page2&WCU=abc&rescan=2', {}, None),
        ('page2-prefix', 'GET', a + '?WCI=Page2&WCU=abc&prefix=wc@o', {}, None),
        ('hyperlink3', 'GET', a + '?WCI=Page1&WCE=Hyperlink3&WCU=', {}, None),
        ('form1', 'POST', a + '?WCI=Page1&WCE=Form1&WCU=', {'Content-Type': 'application/x-www-form-urlencoded'},
         b'txtName=Anna+B%26%3C&cmdGo=Go'),
        ('page1-again', 'GET', a + '?WCI=Page1', {}, None),
        ('info', 'GET', a + '?WCI=Info&WCU=some%20data&p=1&p=2&x=%E4',
         {'Cookie': 'c1=v1; c2=a=1&b=2', 'X-Test': 'hello'}, None),
        ('info-post', 'POST', a + '?WCI=Info&WCU=', {'Content-Type': 'application/x-www-form-urlencoded'},
         b'a=1&b=x+y&a=3'),
        ('detail', 'GET', a + '?WCI=Info&WCE=Detail&WCU=d1', {}, None),
        ('info-userevent', 'GET', a + '?WCI=Info&WCE=dyn&WCU=u2', {}, None),
        ('page1-userevent', 'GET', a + '?WCI=Page1&WCE=dyn1', {}, None),
        ('page2-userevent', 'GET', a + '?WCI=Page2&WCE=dyn', {}, None),
        ('log1', 'GET', a + '?WCI=Info&act=log', {}, None),
    ]
    for act in ('redirect', 'redirect2', 'ctype', 'end', 'clear', 'status', 'cookie', 'cookie2', 'cookie3', 'header', 'expires', 'binary',
                'error', 'fatal2', 'nextself', 'urldata', 'buffer'):
        s.append(('act-' + act, 'GET', a + '?WCI=Info&act=' + act, {}, None))
    s += [
        ('log2', 'GET', a + '?WCI=Info&act=log', {}, None),
        ('badwebitem', 'GET', a + '?WCI=NoSuch', {}, None),
        ('badevent', 'GET', a + '?WCI=Page1&WCE=NoSuchEvent', {}, None),
        ('go-info', 'GET', a + '?go=info', {}, None),
        ('go-write', 'GET', a + '?go=write', {}, None),
        ('lowercase', 'GET', a.lower() + '?wci=page2&wcu=Q', {}, None),
        ('log3', 'GET', a + '?WCI=Info&act=log', {}, None),
        ('evlog1', 'GET', a + '?WCI=Info&act=evlog', {}, None),
        ('objerr', 'GET', a + '?WCI=Info&act=objerr', {}, None),
        ('err445', 'GET', a + '?WCI=Info&act=err445', {}, None),
        ('rescan3', 'GET', a + '?WCI=Page1&rescan=3', {}, None),
        ('nextitem-begin', 'GET', a + '?WCI=Info&nb=1', {}, None),
        ('wtfile', 'GET', a + '?WCI=Info&act=wtfile', {}, None),
        ('create', 'GET', a + '?WCI=Info&act=create', {}, None),
        ('enc', 'GET', a + '?WCI=Info&act=enc', {}, None),
        ('bad', 'GET', a + '?WCI=Info&act=bad', {}, None),
        ('attr', 'GET', a + '?WCI=Info&act=attr', {}, None),
        ('badurlfor', 'GET', a + '?WCI=Info&act=badurlfor', {}, None),
        ('setname', 'GET', a + '?WCI=Info&act=setname', {}, None),
        ('wtnone', 'GET', a + '?WCI=Info&act=wtnone', {}, None),
        ('wcu', 'GET', a + '?WCI=Info&act=wcu&WCU=a+b%26c&WCU=2', {}, None),
        ('browser0', 'GET', a + '?WCI=Info&act=browser', {}, None),
        ('evlog2', 'GET', a + '?WCI=Info&act=evlog', {}, None),
        ('browser1', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/4.0 (compatible; MSIE 5.5; Windows 98)'}, None),
        ('browser2', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/4.0 (compatible; MSIE 7.0; Windows NT 6.0)'}, None),
        ('browser3', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/4.0 (compatible; MSIE 8.0; Windows NT 6.1; Trident/4.0)'}, None),
        ('browser4', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/5.0 (compatible; MSIE 9.0; Windows NT 6.1; Trident/5.0)'}, None),
        ('browser5', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/5.0 (Windows NT 6.1; WOW64; Trident/7.0; rv:11.0) like Gecko'}, None),
        ('browser6', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/5.0 (Windows NT 6.1; rv:52.0) Gecko/20100101 Firefox/52.0'}, None),
        ('browser7', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/5.0 (Windows NT 6.1) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/49.0.2623.112 Safari/537.36'}, None),
        ('browser8', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Mozilla/4.79 [en] (Windows NT 5.0; U)'}, None),
        ('browser9', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'Opera/9.80 (Windows NT 6.1) Presto/2.12.388 Version/12.16'}, None),
        ('browser10', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': 'curl/7.0'}, None),
        ('browser11', 'GET', a + '?WCI=Info&act=browser', {'User-Agent': ''}, None),
        ('wc2-start', 'GET', 'WebClass2.ASP', {}, None),
        ('wc2-again', 'GET', 'WebClass2.ASP?WCI=Counter', {}, None),
        ('wc2-event', 'GET', 'WebClass2.ASP?WCI=Counter&WCE=ev', {}, None),
        ('wc2-release', 'GET', 'WebClass2.ASP?WCI=Counter&release=1', {}, None),
        ('wc2-after', 'GET', 'WebClass2.ASP?WCI=Counter', {}, None),
        ('wc2-log', 'GET', 'WebClass2.ASP?WCI=Counter&log=1', {}, None),
        ('wc2-newsession', 'GET', 'WebClass2.ASP?WCI=Counter', {'Cookie': None}, None),
        ('evlog3', 'GET', a + '?WCI=Info&act=evlog', {}, None),
        ('nextitem-end', 'GET', a + '?WCI=Info&ne=1', {}, None),
    ]
    return s


def request(host, port, method, path, headers, body):
    sock = socket.create_connection((host, port), timeout=30)
    lines = [f'{method} {path} HTTP/1.1', f'Host: {host}' + ('' if port == 80 else f':{port}'),
             'Accept: */*'] + ([] if 'User-Agent' in headers else ['User-Agent: ' + UA])
    for k, v in headers.items():
        if v is not None:
            lines.append(f'{k}: {v}') if v != '' else lines.append(k + ':')
    if body is not None:
        lines.append(f'Content-Length: {len(body)}')
    lines.append('Connection: close')
    sock.sendall(('\r\n'.join(lines) + '\r\n\r\n').encode('latin-1') + (body or b''))
    data = b''
    while True:
        try:
            chunk = sock.recv(65536)
        except socket.timeout:
            break
        if not chunk:
            break
        data += chunk
    sock.close()
    return data


def dechunk(b):
    out = b''
    while b:
        n, _, rest = b.partition(b'\r\n')
        size = int(n.split(b';')[0], 16)
        if size == 0:
            break
        out += rest[:size]
        b = rest[size + 2:]
    return out


def main():
    base, out = sys.argv[1], sys.argv[2]
    only = set(sys.argv[3].split(',')) if len(sys.argv) > 3 else None
    u = urllib.parse.urlsplit(base)
    host, port, root = u.hostname, u.port or 80, u.path if u.path.endswith('/') else u.path + '/'
    jar = {}
    norm, raw = [], []
    for name, method, rel, hdr, body in steps(root):
        if only and name not in only:
            continue
        hdr = dict(hdr)
        if 'Cookie' in hdr and hdr['Cookie'] is None:
            hdr.pop('Cookie')
            use_jar = False
        else:
            use_jar = True
        if use_jar and jar:
            ck = '; '.join(f'{k}={v}' for k, v in jar.items())
            hdr['Cookie'] = ck + ('; ' + hdr['Cookie'] if hdr.get('Cookie') else '')
        data = request(host, port, method, root + rel, hdr, body)
        raw.append(b'### ' + name.encode() + b'\r\n' + data + b'\r\n')
        head, _, content = data.partition(b'\r\n\r\n')
        hl = head.decode('latin-1').split('\r\n')
        status = hl[0]
        hs = []
        date = None
        for h in hl[1:]:
            k, _, v = h.partition(':')
            hs.append((k.strip(), v.strip()))
            if k.strip().lower() == 'date':
                date = email.utils.parsedate_to_datetime(v.strip())
        if any(k.lower() == 'transfer-encoding' and 'chunked' in v.lower() for k, v in hs):
            content = dechunk(content)
        norm.append(f'### {name}: {method} {rel}')
        norm.append(status)
        for k, v in hs:
            kl = k.lower()
            if kl in ('date', 'server', 'x-powered-by', 'connection', 'transfer-encoding'):
                continue
            if kl == 'expires' and date is not None:
                try:
                    e = email.utils.parsedate_to_datetime(v)
                    v = 'Date%+ds' % round((e - date).total_seconds() / 60) + 'min'
                except (TypeError, ValueError):
                    pass
            if kl == 'set-cookie':
                m = re.match(r'(ASPSESSIONID)\w+=\w+(.*)', v)
                if m:
                    v = m.group(1) + '*=*' + m.group(2)
                ck, _, cv = v.partition(';')[0].partition('=')
                if not use_jar:
                    pass
                elif 'expires=' in v.lower() and re.search(r'19[0-9][0-9]', v):
                    jar.pop(ck, None)
                else:
                    real = re.match(r'([^=;]+)=([^;]*)', [x for k2, x in hs if k2.lower() == 'set-cookie' and
                                                          x.split('=')[0].startswith(ck.rstrip('*'))][0])
                    jar[real.group(1)] = real.group(2)
            if kl == 'content-length':
                v = str(len(content)) if int(v) == len(content) else v + ' (body %d)' % len(content)
            norm.append(f'{k}: {v}')
        norm.append('')
        norm.append(content.decode('latin-1'))
        norm.append('')
    with open(out, 'w', encoding='latin-1', newline='\n') as f:
        f.write('\n'.join(norm))
    with open(out + '.raw', 'wb') as f:
        f.write(b''.join(raw))


if __name__ == '__main__':
    main()
