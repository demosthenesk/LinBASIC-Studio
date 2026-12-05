#!/usr/bin/env python3
"""dx8wrap.py - the members of DirectX 8 for VB that are those of DirectX 7 (Phase 20.2): DirectSound8, DirectInput8 and
their objects have the members of DirectSound, DirectInput ... with the same parameters (records of the same layout).
Writes dx8_wrap.inc: DXM8(Interface8, Member) calling dxm_<Interface7>_<Member> of dx_sound.inc / dx_input.inc; an object
the member gives back gets the interface of DirectX 8 its parameter has (d8_rewrap). Members dx8_*.inc writes itself
(DXM8 there) are left out. Run before dxgen.py dx8.

Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception."""
import json, os, re

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, '..', '..', 'data', 'vb6', 'typelibs', 'own')
d7 = json.load(open(os.path.join(DATA, 'DxVBLib.json'), encoding='utf-8'))
d8 = json.load(open(os.path.join(DATA, 'DxVBLibA.json'), encoding='utf-8'))
T7 = {t['name']: t for t in d7['types']}
T8 = {t['name']: t for t in d8['types']}

PAIRS = {
    'DirectSound8': 'DirectSound', 'DirectSoundSecondaryBuffer8': 'DirectSoundBuffer',
    'DirectSoundPrimaryBuffer8': 'DirectSoundBuffer', 'DirectSound3DBuffer8': 'DirectSound3DBuffer',
    'DirectSound3DListener8': 'DirectSound3DListener', 'DirectSoundEnum8': 'DirectSoundEnum',
    'DirectSoundCapture8': 'DirectSoundCapture', 'DirectSoundCaptureBuffer8': 'DirectSoundCaptureBuffer',
    'DirectInput8': 'DirectInput', 'DirectInputDevice8': 'DirectInputDevice',
    'DirectInputEnumDevices8': 'DirectInputEnumDevices', 'DirectInputDeviceInstance8': 'DirectInputDeviceInstance',
    'DirectInputEnumDeviceObjects': 'DirectInputEnumDeviceObjects',
    'DirectInputDeviceObjectInstance': 'DirectInputDeviceObjectInstance',
    'DirectInputEffect': 'DirectInputEffect', 'DirectInputEnumEffects': 'DirectInputEnumEffects',
    'DirectMusicLoader8': 'DirectMusicLoader', 'DirectMusicSegment8': 'DirectMusicSegment',
    'DirectMusicSegmentState8': 'DirectMusicSegmentState', 'DirectMusicPerformance8': 'DirectMusicPerformance',
    'DirectMusicStyle8': 'DirectMusicStyle', 'DirectMusicBand8': 'DirectMusicBand',
    'DirectMusicChordMap8': 'DirectMusicChordMap', 'DirectMusicComposer8': 'DirectMusicComposer',
    'DirectMusicCollection8': 'DirectMusicCollection',
}
# the members of DirectX 7 written by hand (DXM(...) in dx_*.inc): only those are called
impl7 = set()
own8 = set()
for f in sorted(os.listdir(HERE)):
    if f.startswith('dx') and f.endswith('.inc') and f not in ('dx_gen.inc', 'dx_tab.inc', 'dx8_gen.inc', 'dx8_tab.inc', 'dx8_wrap.inc'):
        txt = open(os.path.join(HERE, f), encoding='utf-8').read()
        for m in re.finditer(r'\bDXM\(\s*(\w+)\s*,\s*(\w+)\s*\)', txt):
            impl7.add((m.group(1), m.group(2)))
        for m in re.finditer(r'\bDXM8\(\s*(\w+)\s*,\s*(\w+)\s*\)', txt):
            own8.add((m.group(1), m.group(2)))

sigs7 = {}
for ln in open(os.path.join(HERE, 'dx_sigs.txt'), encoding='utf-8'):
    m = re.match(r'DXM\((\w+), (\w+)\)\((.*)\)$', ln.strip())
    if m:
        sigs7[(m.group(1), m.group(2).lower())] = (m.group(2), [p.strip() for p in m.group(3).split(',')])
def tnorm(t):
    t = t or ''
    return 'Long' if t.startswith('CONST_') else t


def same_layout(r):
    """the record of DirectX 8 laid out as that of DirectX 7: the same offsets and types (enums as Long), the records
    inside alike too (DSCBUFFERDESC is not: fxFormat where DirectX 7 has pFormat)"""
    a, b = T7.get(r), T8.get(r)
    if not a or not b:
        return False
    ma = [(m.get('offset'), tnorm(m.get('type'))) for m in a.get('members', [])]
    mb = [(m.get('offset'), tnorm(m.get('type'))) for m in b.get('members', [])]
    if ma != mb:
        return False
    return all(same_layout(t) for _, t in ma if t in T7 and T7[t]['kind'] == 'record')


out = ["/* dx8_wrap.inc - made by dx8wrap.py: the members of DirectX 8 for VB that are those of DirectX 7 - do not edit */", ""]
recs = set()
n = 0
for ln in open(os.path.join(HERE, 'dx8_sigs.txt'), encoding='utf-8'):
    m = re.match(r'DXM8\((\w+), (\w+)\)\((.*)\)$', ln.strip())
    if not m:
        continue
    I8, M, plist = m.group(1), m.group(2), m.group(3)
    I7 = PAIRS.get(I8)
    if not I7 or (I8, M) in own8:
        continue
    s7 = sigs7.get((I7, M.lower()))
    if not s7 or (I7, s7[0]) not in impl7:
        continue
    p8 = [p.strip() for p in plist.split(',')]
    p7 = s7[1]
    if len(p8) != len(p7):
        continue
    args, ok = [], True
    for a, b in zip(p8, p7):
        ta, na = a.rsplit(' ', 1) if not a.endswith('*self') else ('dxif *', 'self')
        tb = b.rsplit(' ', 1)[0] if ' ' in b else b
        na = na.lstrip('*')
        ta_full = a[: len(a) - len(na)].strip()
        tb_full = b[: len(b) - len(b.rsplit(' ', 1)[-1].lstrip('*'))].strip()
        ca, cb = ta_full.replace(' ', ''), tb_full.replace(' ', '')
        if ca == cb:
            args.append(na)
        elif ca.startswith('DX8_') and cb.startswith('DX_') and ca[4:] == cb[3:] and same_layout(ca[4:].rstrip('*')):
            recs.add(ca[4:].rstrip('*'))
            args.append(f"({tb_full}){na}")
        else:
            ok = False
            break
    if not ok:
        continue
    # the [out] objects: the interface of DirectX 8 of the parameter
    t8 = next((t for t in d8['types'] if t['name'] == I8), None)
    mem = next((x for x in (t8 or {}).get('members', []) if x['name'] == M), None)
    rew = []
    if mem:
        names = [p.rsplit(' ', 1)[-1].lstrip('*') for p in p8[1:]]
        for i, pr in enumerate(mem.get('params', [])):
            ty = pr.get('type') or ''
            if i < len(names) and ty in T8 and T8[ty]['kind'] in ('interface', 'dispatch') and pr.get('byref') and 'dxif**' in p8[i + 1].replace(' ', ''):
                rew.append((names[i], ty))
    body = f"DXM8({I8}, {M})({plist})\n{{\n    DXHR hr = dxm_{I7}_{s7[0]}({', '.join(args)});\n"
    for nm, ty in rew:
        body += f"    if (hr >= 0) d8_rewrap({nm}, \"{ty}\");\n"
    body += "    return hr;\n}"
    out.append(body)
    n += 1
out.insert(2, '\n'.join(f'static_assert(sizeof(DX8_{r}) == sizeof(DX_{r}), "{r}");' for r in sorted(recs)) + '\n')
open(os.path.join(HERE, 'dx8_wrap.inc'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print(f"dx8_wrap.inc: {n} members of DirectX 8 from DirectX 7")
