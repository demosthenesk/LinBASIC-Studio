#!/usr/bin/env python3
# A recognizer for the tests (LINBASIC_AGENT_SR, runtime/forms/agent_listen.inc): it reads the phrases (a line each,
# then an empty line), then "hears" what the test writes to $LBVC_SR_SAY (a file: one phrase), a line each.
import os, sys, time
say = os.environ['LBVC_SR_SAY']
try:
    os.remove(say)                              # said before it listened: not heard
except OSError:
    pass
for line in sys.stdin:
    if not line.strip():
        break
while True:
    if os.path.exists(say):
        time.sleep(0.05)
        text = open(say, encoding='utf-8').read().strip()
        os.remove(say)
        time.sleep(0.8)                         # the time of speaking it
        print(text + '\t100', flush=True)
    time.sleep(0.05)
