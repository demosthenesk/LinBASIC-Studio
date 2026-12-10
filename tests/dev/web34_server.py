#!/usr/bin/env python3
# LinBASIC Studio - the HTTP server of the WebBrowser tests of Phase 34 (tests/dev/f_web34, f_web34b, oracle VB-TESTS/DEV-34):
# /echo answers with what it got (method, body, X-Test, Content-Type), /form has a POST and a GET form, /missing is 404,
# others 404 too.
# Fixed headers, so that VB6 with Internet Explorer (the VM, 192.168.56.1) and LinBASIC Studio see the same pages.
#   python3 web34_server.py [--bind 127.0.0.1[,192.168.56.1]] [--port 47130]
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
import argparse, html, threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer


class H(BaseHTTPRequestHandler):
    server_version = 'web34'
    sys_version = ''

    def log_message(self, *a):
        pass

    def date_time_string(self, timestamp=None):
        return 'Thu, 10 Dec 2026 12:00:00 GMT'

    def answer(self, code, body):
        b = body.encode('utf-8')
        self.send_response(code)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.send_header('Content-Length', str(len(b)))
        self.send_header('Cache-Control', 'no-cache')
        self.end_headers()
        if self.command != 'HEAD':
            self.wfile.write(b)

    def page(self):
        path = self.path.split('?')[0]
        n = int(self.headers.get('Content-Length') or 0)
        data = self.rfile.read(n).decode('latin-1') if n else ''
        if path == '/echo':
            e = html.escape
            self.answer(200, '<html><head><title>Echo</title></head><body>'
                        '<p id="m">%s</p><p id="b">%s</p><p id="x">%s</p><p id="ct">%s</p><p id="q">%s</p></body></html>'
                        % (e(self.command), e(data), e(self.headers.get('X-Test') or '-'),
                           e(self.headers.get('Content-Type') or '-'), e(self.path.partition('?')[2] or '-')))
        elif path == '/form':                    # forms that send themselves (f_web34b): POST and GET
            self.answer(200, '<html><head><title>Form</title></head><body>'
                        '<form id="fp" name="fp" method="post" action="/echo?via=post">'
                        '<input type="text" name="a" value="1"><input type="text" name="b" value="two words &amp; more">'
                        '<input type="submit" id="sb" value="Send"></form>'
                        '<form id="fg" name="fg" method="get" action="/echo">'
                        '<input type="text" name="q" value="find me"><input type="submit" id="gb" value="Find"></form>'
                        '<a id="ln" href="/echo?via=link">link</a></body></html>')
        else:
            self.answer(404, '<html><head><title>Not Found</title></head><body><p>404 Not Found</p></body></html>')

    do_GET = do_POST = do_HEAD = page


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--bind', default='127.0.0.1')
    ap.add_argument('--port', type=int, default=47130)
    a = ap.parse_args()
    ss = [ThreadingHTTPServer((ip, a.port), H) for ip in a.bind.split(',')]
    for s in ss[1:]:
        threading.Thread(target=s.serve_forever, daemon=True).start()
    ss[0].serve_forever()


if __name__ == '__main__':
    main()
