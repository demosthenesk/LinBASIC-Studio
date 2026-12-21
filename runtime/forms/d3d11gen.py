#!/usr/bin/env python3
"""d3d11gen.py - the tables of Direct3D 11 on Linux (Phase 58) for d3d11.inc: writes d3d11_tab.inc

Input: vbd3d11.idl (wqweto's "DirectX 11 for VB6" type library, MIT: licenses/VBD3D11-MIT.txt) - the interfaces
as a VB6 program calls them (32-bit: pointers, SIZE_T, HWND are Longs) - and the C headers of DirectX of
DXVK-native (mingw-w64's d3d11.h, dxgi.h ...: the vtables of the native objects, 64-bit). For each interface of
the type library a vtable of our own: its slot k is a function that takes the arguments as the program passes them
(dll.c: Longs as numbers, VarPtr numbers, Types as their VB6 layout, objects as our interface pointers) and calls
the slot of the same name of the native object with the native types: our interface pointers unwrapped, the
returned objects wrapped, VarPtr numbers made addresses. The members whose records have pointers or wide
strings (the 32-bit / 64-bit layouts differ) and those with windows are written by hand in d3d11.inc with
D3W(Interface, Member); the generator leaves them to it and stops if one is missing.

    python3 d3d11gen.py <the folder of DXVK's include/native/directx>

Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception."""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
IDL = os.path.join(HERE, 'vbd3d11.idl')
OUT = os.path.join(HERE, 'd3d11_tab.inc')
IDS = os.path.join(HERE, 'd3d11_ids.inc')
HAND = os.path.join(HERE, 'd3d11.inc')
NATIVE_HEADERS = ('d3dcommon.h', 'd3d11.h', 'd3d11_1.h', 'd3d11sdklayers.h', 'dxgi.h', 'dxgi1_2.h', 'dxgi1_3.h',
                  'dxgi1_4.h', 'dxgi1_5.h', 'dxgi1_6.h')


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    return re.sub(r'//[^\n]*', ' ', s)


# ---------------------------------------------------------------- the type library (IDL)
def parse_idl(path):
    s = strip_comments(open(path, encoding='latin-1').read())
    aliases = {}
    for m in re.finditer(r'typedef\s+(?:\[[^\]]*\]\s*)?(\w+)\s+(\w+)\s*;', s):
        aliases[m.group(2)] = m.group(1)
    structs = set(m.group(1) for m in re.finditer(r'typedef\s+(?:\[[^\]]*\]\s*)?struct\s+(\w+)', s))
    structs |= set(m.group(1) for m in re.finditer(r'\}\s*(\w+)\s*;', s))
    enums = set(m.group(1) for m in re.finditer(r'typedef\s+(?:\[[^\]]*\]\s*)?enum\s+(\w+)', s))
    ifaces = []
    for m in re.finditer(r'\[\s*odl\s*,\s*uuid\(\s*([0-9a-fA-F-]+)\s*\)[^\]]*\]\s*interface\s+(\w+)\s*:\s*(\w+)\s*\{', s):
        start = m.end()
        depth, i = 1, start
        while depth:
            depth += {'{': 1, '}': -1}.get(s[i], 0)
            i += 1
        body = s[start:i - 1]
        methods = []
        for mm in re.finditer(r'([\w\s\*]+?)\s+(\w+)\s*\(([^;]*?)\)\s*;', body):
            ret = ' '.join(mm.group(1).split())
            params = []
            ptxt = mm.group(3).strip()
            if ptxt and ptxt != 'void':
                for p in split_params(ptxt):
                    a = re.match(r'\s*(?:\[([^\]]*)\])?\s*(.*)$', p, re.S)
                    attrs = [x.strip() for x in (a.group(1) or '').split(',') if x.strip()]
                    decl = ' '.join(a.group(2).split())
                    dm = re.match(r'(.*?)(\w+)\s*(\[\s*\d*\s*\])?$', decl)
                    typ = dm.group(1).replace(' *', '*').strip()
                    if dm.group(3):
                        typ += '*'
                    params.append({'attrs': attrs, 'type': typ, 'name': dm.group(2)})
            methods.append({'name': mm.group(2), 'ret': ret, 'params': params})
        ifaces.append({'name': m.group(2), 'iid': m.group(1).upper(), 'base': m.group(3), 'methods': methods})
    return aliases, structs, enums, ifaces


def split_params(t):
    out, depth, cur = [], 0, ''
    for ch in t:
        if ch == '[':
            depth += 1
        elif ch == ']':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return out


# ---------------------------------------------------------------- the native headers (vtables, IIDs)
def parse_native(folder):
    vtbls, guids = {}, {}
    for h in NATIVE_HEADERS:
        p = os.path.join(folder, h)
        if not os.path.exists(p):
            continue
        s = strip_comments(open(p, encoding='latin-1').read())
        for m in re.finditer(r'typedef struct (\w+)Vtbl\s*\{(.*?)\}\s*\1Vtbl\s*;', s, re.S):
            slots = []
            for f in re.finditer(r'([\w\s\*]+?)\s*\(\s*STDMETHODCALLTYPE\s*\*\s*(\w+)\s*\)\s*\((.*?)\)\s*;', m.group(2), re.S):
                ps = [' '.join(x.split()) for x in split_params(f.group(3))][1:]   # (without This)
                slots.append({'name': f.group(2), 'ret': ' '.join(f.group(1).split()), 'params': ps})
            vtbls.setdefault(m.group(1), slots)
        for m in re.finditer(r'__CRT_UUID_DECL\((\w+),\s*0x([0-9a-fA-F]+),\s*0x([0-9a-fA-F]+),\s*0x([0-9a-fA-F]+),\s*'
                             r'((?:0x[0-9a-fA-F]+\s*,\s*){7}0x[0-9a-fA-F]+)\)', s):
            b = [int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]+)', m.group(5))]
            g = '{%08X-%04X-%04X-%02X%02X-%s}' % (int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16), b[0], b[1],
                                                   ''.join('%02X' % x for x in b[2:]))
            guids.setdefault(m.group(1), g)
    guids.setdefault('IUnknown', '{00000000-0000-0000-C000-000000000046}')
    guids.setdefault('ID3DBlob', guids.get('ID3D10Blob'))
    if 'ID3DBlob' not in vtbls and 'ID3D10Blob' in vtbls:
        vtbls['ID3DBlob'] = vtbls['ID3D10Blob']
    return vtbls, guids


def native_structs(folder):
    """the native records whose layout is not the one of the type library (32-bit): a pointer, SIZE_T, a handle,
    WCHAR (4 bytes in DXVK-native) - also inside a record they hold"""
    fields = {}
    for h in NATIVE_HEADERS + ('dxgitype.h', 'dxgicommon.h', 'dxgiformat.h'):
        p = os.path.join(folder, h)
        if not os.path.exists(p):
            continue
        s = strip_comments(open(p, encoding='latin-1').read())
        for m in re.finditer(r'typedef struct (\w+)\s*\{([^{}]*)\}\s*(\w+)\s*;', s):
            fl = [' '.join(x.split()) for x in m.group(2).split(';') if x.strip()]
            fields.setdefault(m.group(3), fl)
    bad = {'SIZE_T', 'HANDLE', 'HWND', 'HMONITOR', 'HMODULE', 'HDC', 'WCHAR', 'LPCSTR', 'LPSTR', 'LPVOID', 'LPCVOID',
           'LPCWSTR', 'LPWSTR', 'ULONG_PTR', 'UINT_PTR', 'LONG_PTR'}
    sens = set()
    changed = True
    while changed:
        changed = False
        for n, fl in fields.items():
            if n in sens:
                continue
            for f in fl:
                toks = re.findall(r'\w+', f)
                if '*' in f or any(t in bad or t in sens for t in toks[:-1]):
                    sens.add(n)
                    changed = True
                    break
    return set(fields), sens


SCALAR32 = {'UINT', 'INT', 'LONG', 'ULONG', 'DWORD', 'BOOL', 'HRESULT', 'WINBOOL', 'int', 'UINT32', 'INT32'}
PTRSIZE = {'SIZE_T', 'HANDLE', 'HMONITOR', 'HMODULE', 'HDC', 'ULONG_PTR', 'UINT_PTR', 'LONG_PTR'}


def native_param(t):
    """'const ID3D11Buffer *const *ppVertexBuffers' -> ('ID3D11Buffer', 2, 'ppVertexBuffers')"""
    t = t.replace('*', ' * ').replace('[', ' [ ')
    toks = t.split()
    arr = 0
    if '[' in toks:
        i = toks.index('[')
        toks = toks[:i]
        arr = 1
    name = toks[-1]
    rest = [x for x in toks[:-1] if x not in ('const', 'CONST', 'struct', 'enum')]
    stars = rest.count('*') + arr
    base = [x for x in rest if x != '*'][0]
    if base in ('REFIID', 'REFGUID', 'REFCLSID'):
        base, stars = 'GUID', 1
    if base == 'LPCSTR' or base == 'LPSTR':
        base, stars = 'char', stars + 1
    if base in ('LPVOID', 'LPCVOID', 'PVOID'):
        base, stars = 'void', stars + 1
    return base, stars, name


def classify(base, stars, vbp, ifaces_native, sens, enums):
    attrs = vbp['attrs'] if vbp else []
    if stars == 0:
        if base in ('FLOAT', 'float'):
            return 'f'
        if base in ('UINT8', 'BYTE', 'UCHAR'):
            return 'b'
        if base in PTRSIZE:
            return 'z'
        if base == 'HWND':
            return 'H'                          # (by hand: a window of the program)
        if base in ('UINT64', 'INT64', 'LARGE_INTEGER', 'ULONGLONG', 'LONGLONG'):
            return 'q'
        if base in SCALAR32 or base in enums or base.startswith(('D3D11_', 'D3D_', 'DXGI_', 'D3D10_')):
            if base in sens:
                return 'H'
            return 'i'
        return 'H'
    if stars == 1:
        if base in ifaces_native:
            return 'o'
        if base in sens:
            return 'H'
        if base == 'HWND':
            return 'H'
        if base in PTRSIZE:
            return 'H'                          # (a SIZE_T * / HANDLE *: 8 bytes where VB6 has 4)
        return 'P'
    if stars == 2:
        if base in ifaces_native or base == 'void':
            if 'retval' in attrs:
                return 'R'
            if 'out' in attrs:
                return 'Q'
            return 'A'
    return 'H'


def guid_bytes(g):
    h = g.strip('{}').replace('-', '')
    d1, d2, d3, rest = int(h[0:8], 16), int(h[8:12], 16), int(h[12:16], 16), h[16:]
    b = list(d1.to_bytes(4, 'little')) + list(d2.to_bytes(2, 'little')) + list(d3.to_bytes(2, 'little'))
    b += [int(rest[i:i + 2], 16) for i in range(0, 16, 2)]
    return ', '.join('0x%02X' % x for x in b)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    folder = sys.argv[1]
    aliases, vbstructs, vbenums, ifaces = parse_idl(IDL)
    vtbls, guids = parse_native(folder)
    nstructs, sens = native_structs(folder)
    enums = set()
    for h in NATIVE_HEADERS + ('dxgitype.h', 'dxgicommon.h', 'dxgiformat.h'):
        p = os.path.join(folder, h)
        if os.path.exists(p):
            enums |= set(re.findall(r'typedef enum (\w+)', open(p, encoding='latin-1').read()))
    hand = set(re.findall(r'\bD3W\(\s*(\w+)\s*,\s*(\w+)\s*\)', open(HAND, encoding='utf-8').read())) \
        if os.path.exists(HAND) else set()
    byname = {i['name']: i for i in ifaces}
    native_ifaces = set(vtbls) | {"IUnknown"}
    out = ['/* d3d11_tab.inc - generated by d3d11gen.py from vbd3d11.idl and the headers of DXVK-native: do not edit */', '']
    guidvars = {}

    def gvar(name):
        g = guids.get(name) or (byname[name]['iid'] if name in byname else None)
        if not g:
            return 'nullptr'
        if name not in guidvars:
            guidvars[name] = 'd3guid_' + name
            out.append(f'static const unsigned char d3guid_{name}[16] = {{ {guid_bytes(g)} }};')
        return guidvars[name]

    missing, made, notes = [], {}, []
    funcs = []
    for it in ifaces:
        nv = vtbls.get(it['name'])
        if nv is None:
            sys.exit(f"no native vtable for {it['name']}")
        nslot = {s['name']: k for k, s in enumerate(nv)}
        for m in it['methods']:
            key = (it['name'], m['name'])
            if m['name'] not in nslot:
                sys.exit(f"{it['name']}.{m['name']}: not in the native vtable")
            ns = nv[nslot[m['name']]]
            if len(ns['params']) != len(m['params']):
                notes.append(f"{it['name']}.{m['name']}: {len(m['params'])} parameters in the type library, "
                             f"{len(ns['params'])} native")
            if key in hand:
                made[key] = f"d3w_{it['name']}_{m['name']}"
                continue
            nret = ns['ret'].replace('STDMETHODCALLTYPE', '').strip()
            sig, call, pre, post, ok = ['d3if *self'], [], [], [], True
            ntypes = ['void *']
            plist = [native_param(p) for p in ns['params']]
            for k, (base, stars, pname) in enumerate(plist):
                vbp = m['params'][k] if k < len(m['params']) else None
                c = classify(base, stars, vbp, native_ifaces, sens, enums)
                a = f'a{k}'
                if c == 'H':
                    ok = False
                    break
                if c == 'i':
                    sig.append(f'vb_i32 {a}'); ntypes.append('uint32_t'); call.append(f'(uint32_t){a}')
                elif c == 'f':
                    sig.append(f'float {a}'); ntypes.append('float'); call.append(a)
                elif c == 'b':
                    sig.append(f'vb_i32 {a}'); ntypes.append('uint8_t'); call.append(f'(uint8_t){a}')
                elif c == 'z':
                    sig.append(f'vb_i32 {a}'); ntypes.append('uintptr_t'); call.append(f'(uintptr_t)(vb_u32){a}')
                elif c == 'q':
                    sig.append(f'vb_i64 {a}'); ntypes.append('uint64_t'); call.append(f'(uint64_t){a}')
                elif c == 'P':
                    sig.append(f'vb_i64 {a}'); ntypes.append('void *'); call.append(f'd3_ptr({a})')
                elif c == 'o':
                    sig.append(f'd3if *{a}'); ntypes.append('void *'); call.append(f'd3_in({a}, {gvar(base)})')
                elif c in ('A', 'Q', 'R'):
                    sig.append(f'vb_i64 {a}'); ntypes.append('void *')
                    g = gvar(base) if base != 'void' else None
                    if base == 'void':          # (void ** with the IID of what it gives: riid)
                        ri = [j for j, q in enumerate(plist) if q[0] == 'GUID']
                        if not ri or c != 'R':
                            ok = False
                            break
                        g = f'(const unsigned char *)d3_ptr(a{ri[0]})'
                    if c == 'R':
                        pre.append(f'void *{a}n = nullptr;')
                        call.append(f'&{a}n')
                        post.append(f'd3_ret({a}, {a}n, {g});')
                    else:
                        names = [(q[0], q[1], m['params'][j]['name'] if j < len(m['params']) else q[2])
                                 for j, q in enumerate(plist)]   # (the names of the type library: NumViews ...)
                        cnt = count_expr(names, k, names[k][2])
                        pre.append(f'void *{a}n[D3_MAXARR]; vb_i64 {a}c = {cnt};')
                        if c == 'A':
                            call.append(f'd3_arr_in({a}, {a}c, {g}, {a}n)')
                        else:
                            call.append(f'd3_arr_outp({a}, {a}c, {a}n)')
                            post.append(f'd3_arr_out({a}, {a}c, {a}n, {g});')
            if not ok:
                missing.append(f"{it['name']}.{m['name']}")
                continue
            if nret == 'void':
                rt, nrt, ret = 'vb_i32', 'void', 'return 0;'
            elif nret in ('FLOAT', 'float'):
                rt, nrt, ret = 'float', 'float', 'return r;'
            elif nret in PTRSIZE:
                rt, nrt, ret = 'vb_i32', 'uintptr_t', 'return (vb_i32)(r > 0xFFFFFFFFu ? 0xFFFFFFFFu : r);'
            elif nret in ('UINT64', 'INT64'):
                rt, nrt, ret = 'vb_i64', 'uint64_t', 'return (vb_i64)r;'
            elif nret in SCALAR32 or nret in enums:
                rt, nrt, ret = 'vb_i32', 'int32_t', 'return r;'
            else:
                missing.append(f"{it['name']}.{m['name']} (returns {nret})")
                continue
            fn = f"d3g_{it['name']}_{m['name']}"
            made[key] = fn
            body = [f'static {rt} VB_STDCALL {fn}({", ".join(sig)})', '{', '    void *n = self->nat;']
            body += ['    ' + x for x in pre]
            cast = f'(({nrt} (*)({", ".join(ntypes)}))(*(void ***)n)[{nslot[m["name"]]}])'
            body.append(f'    {"" if nrt == "void" else nrt + " r = "}{cast}({", ".join(["n"] + call)});')
            body += ['    ' + x for x in post]
            body += [f'    {ret}', '}']
            funcs += body
    if missing:
        sys.exit('by hand in d3d11.inc (D3W(Interface, Member)), not there:\n  ' + '\n  '.join(missing))
    out.append('')
    out += funcs
    out.append('')
    # the vtables: IUnknown's three, then the members from the first base on
    table = []
    for it in ifaces:
        chain, b = [], it
        while b:
            chain.insert(0, b)
            b = byname.get(b['base'])
        slots = ['(void *)d3_qi', '(void *)d3_addref', '(void *)d3_release']
        for c in chain:
            for m in c['methods']:
                slots.append(f"(void *){made[(c['name'], m['name'])]}")
        out.append(f"static void *const d3vt_{it['name']}[] = {{")
        out += ['    ' + ', '.join(slots[i:i + 3]) + ',' for i in range(0, len(slots), 3)]
        out.append('};')
        table.append(f'    {{ "{it["name"]}", "{{{it["iid"]}}}", {gvar(it["name"])}, d3vt_{it["name"]}, '
                     f'{len(slots)} }},')
    out.append('static void *const d3vt_IUnknown[] = { (void *)d3_qi, (void *)d3_addref, (void *)d3_release };')
    out.append('static const d3ifdef d3ifs[] = {')
    out += table
    out.append(f'    {{ "IUnknown", "{{00000000-0000-0000-C000-000000000046}}", {gvar("IUnknown")}, d3vt_IUnknown, 3 }},')
    out.append('};')
    # the GUIDs (of every interface the members name) in d3d11_ids.inc, for the members written by hand too
    for it in ifaces:
        gvar(it['name'])
    for n in sorted(guids):
        if n.startswith(('ID3D11', 'IDXGI', 'ID3D10Blob')):
            gvar(n)
    gl = sorted(x for x in out if x.startswith('static const unsigned char d3guid_'))
    rest = [x for x in out if not x.startswith('static const unsigned char d3guid_')]
    head = '/* %s - generated by d3d11gen.py from vbd3d11.idl and the headers of DXVK-native: do not edit */'
    slots = ['/* the native slots of the members (for those written by hand) */']
    for it in ifaces:
        nv = vtbls[it['name']]
        for m in it['methods']:
            k = [j for j, s in enumerate(nv) if s['name'] == m['name']][0]
            slots.append(f"#define D3S_{it['name']}_{m['name']} {k}")
    open(IDS, 'w', encoding='utf-8').write('\n'.join([head % 'd3d11_ids.inc', ''] + gl + [''] + slots) + '\n')
    open(OUT, 'w', encoding='utf-8').write('\n'.join([head % 'd3d11_tab.inc'] + rest[1:]) + '\n')
    for n in notes:
        print('note:', n)
    print(f'{OUT}: {len(ifaces)} interfaces, {len(made)} members ({len([k for k in made if k in hand])} by hand)')


def count_expr(plist, k, pname):
    """the number of objects of an array parameter: NumX by value before it (else after it), or *pNumX; one for a
    parameter of one object (ppDepthStencilView, ppTarget)"""
    if not pname.endswith('s'):
        return '1'
    for rng in (range(k - 1, -1, -1), range(k + 1, len(plist))):
        for j in rng:
            base, stars, n = plist[j]
            if n.startswith('Num') and stars == 0:
                return f'(vb_u32)a{j}'
            if n.startswith('pNum') and stars == 1:
                return f'd3_cnt(a{j})'
    return '1'


if __name__ == '__main__':
    main()
