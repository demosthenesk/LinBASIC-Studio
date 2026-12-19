#!/usr/bin/env python3
# LinBASIC Studio - two serial ports joined, for the tests of DirectPlay's serial and modem service providers (Phase 55)
#   python3 serialpair.py null A B [LOG]    a null modem cable between A and B
#   python3 serialpair.py modem A B [LOG]   a Hayes modem on A and one on B, with a telephone line between them:
#                                           a number dialled on one (ATD...) rings the other (RING), which answers
#                                           (ATA, or S0=n rings), then CONNECT and the bytes pass; +++ / ATH, and a
#                                           program closing its port, hang up (NO CARRIER on the other side)
# A, B: "pty" (a pseudo-terminal of this computer: its path printed), "tcp:HOST:PORT" (a serial port of a VM:
# VirtualBox's uartmode tcpserver) or "listen:PORT" (a VM's port in uartmode tcpclient 127.0.0.1:PORT). Prints "ready PATH-OR-ADDRESS-A PATH-OR-ADDRESS-B" once both are there; LOG: every
# chunk passed ("ms A>B n hex"). Stops on SIGTERM. Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
import os, pty, re, select, signal, socket, sys, termios, time, tty

T0 = time.time()
NC_DELAY = float(os.environ.get('SERIALPAIR_NOCARRIER_DELAY') or 0)


def now():
    return time.time()


class End:
    """one side: a pty (master) or a TCP connection"""
    def __init__(self, spec):
        self.spec = spec
        self.sock = None
        self.opened = False                      # (a pty: a program has it open)
        if spec == 'pty':
            self.m, s = pty.openpty()
            tty.setraw(s)
            a = termios.tcgetattr(s)
            a[3] &= ~(termios.ECHO | termios.ICANON)
            termios.tcsetattr(s, termios.TCSANOW, a)
            self.name = os.ttyname(s)
            os.close(s)                          # (the master reads EIO while no program holds the slave)
            self.fd = self.m
        elif spec.startswith('listen:'):       # (a VM's port in uartmode tcpclient: the first connection to PORT)
            ls = socket.socket()
            ls.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            ls.bind(('127.0.0.1', int(spec.split(':')[1])))
            ls.listen(1)
            self.listener = ls
            self.sock = None
            self.fd = None
            self.name = spec
        else:
            _, host, port = spec.split(':')
            self.sock = socket.create_connection((host, int(port)))
            self.fd = self.sock.fileno()
            self.name = spec

    def accept(self):
        if self.fd is None:
            self.sock, _ = self.listener.accept()
            self.fd = self.sock.fileno()

    def read(self):
        try:
            b = os.read(self.fd, 65536)
        except OSError:
            return None
        if self.sock is not None and not b:
            return None
        return b

    def write(self, b):
        try:
            os.write(self.fd, b)
        except OSError:
            pass


class Modem:
    def __init__(self, end, tag):
        self.end, self.tag = end, tag
        self.other = None
        self.reset()
        self.state = 'cmd'                       # cmd, ringing (called), dialing, online
        self.line = b''
        self.rings = 0
        self.ring_next = 0
        self.dial_until = 0
        self.last_data = 0
        self.plus = 0
        self.plus_t = 0
        self.nc_at = 0

    def reset(self):
        self.echo, self.verbose, self.quiet, self.s0 = True, True, False, 0

    def say(self, word, code):
        if self.quiet:
            return
        if self.verbose:
            self.end.write(b'\r\n' + word.encode() + b'\r\n')
        else:
            self.end.write(str(code).encode() + b'\r')

    def connect(self):
        self.state = 'online'
        self.say('CONNECT 57600', 1)
        self.last_data = now()

    def hangup(self, tell_other=True):
        was = self.state
        self.state = 'cmd'
        o = self.other
        if tell_other and o.state in ('online', 'dialing', 'ringing', 'escaped') and o.peer_of(self):
            if NC_DELAY and o.state in ('online', 'escaped'):
                o.nc_at = now() + NC_DELAY        # (SERIALPAIR_NOCARRIER_DELAY: the other side learns it later)
                return was
            o.state = 'cmd'
            o.say('NO CARRIER', 3)
        return was

    def peer_of(self, m):
        return True

    def command(self, line):
        s = line.decode('latin-1').strip().upper()
        k = s.find('AT')                         # (what comes before "AT" is ignored: "+++ATH" -> ATH)
        if k < 0:
            return
        s = s[k + 2:]
        i = 0
        while i < len(s):
            c = s[i]
            i += 1
            if c == ' ':
                continue
            if c == 'D':                          # the rest of the line is the number
                number = re.sub(r'[^0-9*#]', '', s[i:].lstrip('TP'))
                self.dial(number)
                return
            if c == 'A':
                self.answer()
                return
            if c == 'O':
                if self.state == 'escaped':
                    self.state = 'online'
                    self.say('CONNECT 57600', 1)
                    return
                self.say('NO CARRIER', 3)
                return
            if c in '&\\%+':
                i += 1
            m = re.match(r'\d*', s[i:])
            num = m.group(0)
            i += len(num)
            v = int(num) if num else 0
            if c == 'E':
                self.echo = v != 0
            elif c == 'V':
                self.verbose = v != 0
            elif c == 'Q':
                self.quiet = v != 0
            elif c == 'Z':
                self.reset()
            elif c == 'H':
                if self.state in ('escaped', 'online'):
                    self.hangup()
                self.state = 'cmd'
            elif c == 'S':
                if i < len(s) and s[i] == '=':
                    m = re.match(r'=(\d*)', s[i:])
                    i += len(m.group(0))
                    if num == '0':
                        self.s0 = int(m.group(1) or 0)
                elif i < len(s) and s[i] == '?':
                    i += 1
                    self.end.write(b'\r\n%03d\r\n' % (self.s0 if num == '0' else 0))
        self.say('OK', 0)

    def dial(self, number):
        o = self.other
        if o.state != 'cmd':
            self.say('BUSY', 7)
            return
        self.state = 'dialing'
        self.dial_until = now() + 40
        o.state = 'ringing'
        o.rings = 0
        o.ring_next = now() + 0.5

    def answer(self):
        o = self.other
        if self.state == 'ringing' and o.state == 'dialing':
            self.connect()
            o.connect()
            return
        self.say('NO CARRIER', 3)

    def tick(self):
        t = now()
        if self.nc_at and t >= self.nc_at:
            self.nc_at = 0
            if self.state in ('online', 'escaped'):
                self.state = 'cmd'
                self.say('NO CARRIER', 3)
        if self.state == 'ringing' and t >= self.ring_next:
            self.rings += 1
            self.say('RING', 2)
            self.ring_next = t + 2
            if self.s0 and self.rings >= self.s0:
                self.answer()
        if self.state == 'dialing' and t > self.dial_until:
            self.state = 'cmd'
            self.other.state = 'cmd'
            self.say('NO ANSWER', 8)
        if self.state == 'online' and self.plus == 3 and t - self.plus_t > 1.0:
            self.plus = 0
            self.state = 'escaped'
            self.say('OK', 0)

    def data(self, b):
        """bytes from the program"""
        t = now()
        if self.state in ('online', 'escaped') and b[:2].upper() == b'AT' and b.endswith(b'\r') and len(b) < 64 \
                and t - self.last_data > 0.5:
            # (a program that opened the port again, its first command: its DTR went down meanwhile - a VM's port over
            # TCP does not carry the lines - so the call ended)
            self.hangup()
            self.state = 'cmd'
            self.reset()
        if self.state == 'online':
            if b == b'+' * len(b) and len(b) <= 3 and (self.plus or t - self.last_data > 1.0):
                self.plus += len(b)
                self.plus_t = t
            else:
                self.plus = 0
            self.last_data = t
            self.other.end.write(b)
            return
        if self.echo:
            self.end.write(b)
        for ch in b:
            if ch in (13, 10):
                if self.line.strip():
                    self.command(self.line)
                self.line = b''
            elif ch == 8:
                self.line = self.line[:-1]
            else:
                self.line += bytes([ch])

    def closed(self):
        """the program closed its port (a pty: EIO) - DTR down: hang up"""
        if self.state in ('online', 'dialing', 'escaped', 'ringing'):
            self.hangup()
        self.state = 'cmd'
        self.line = b''
        self.reset()


def main():
    signal.signal(signal.SIGTERM, lambda *a: sys.exit(0))
    mode, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
    log = open(sys.argv[4], 'a') if len(sys.argv) > 4 else None
    ea, eb = End(a), End(b)
    print('ready', ea.name, eb.name, flush=True)
    ea.accept()
    eb.accept()
    ends = {ea.fd: (ea, eb, 'A>B'), eb.fd: (eb, ea, 'B>A')}
    modems = {}
    if mode == 'modem':
        ma, mb = Modem(ea, 'A'), Modem(eb, 'B')
        ma.other, mb.other = mb, ma
        modems = {ea.fd: ma, eb.fd: mb}
    idle = set()
    while True:
        r, _, _ = select.select([fd for fd in ends if fd not in idle], [], [], 0.1)
        for fd in r:
            e, o, tag = ends[fd]
            data = e.read()
            if data is None:                     # (a pty nobody holds now, or the VM's side closed)
                if e.sock is not None:
                    return
                if fd in modems and e.opened:
                    modems[fd].closed()
                e.opened = False
                idle.add(fd)
                continue
            if not data:
                continue
            e.opened = True
            if log:
                log.write('%d %s %d %s\n' % (int((now() - T0) * 1000), tag, len(data), data.hex()))
                log.flush()
            if fd in modems:
                modems[fd].data(data)
            else:
                o.write(data)
        for m in modems.values():
            m.tick()
        if idle:                                 # (a program may open a pty again: looked at again in 50 ms)
            time.sleep(0.05)
            idle.clear()


if __name__ == '__main__':
    main()
