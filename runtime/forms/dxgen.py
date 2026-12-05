#!/usr/bin/env python3
"""dxgen.py - the tables of DirectX 7 for VB (Phase 18) from the document of its type library
(data/vb6/typelibs/own/DxVBLib.json): writes dx_gen.inc (records, prototypes) and dx_tab.inc (stubs, thunks, vtables, classes) for dx.inc

  - the records of the library as C structs, at the offsets of the type library (static_assert);
  - for each interface, the C prototype of each member (dxm_<Interface>_<Member>, the interface pointer first, the
    parameters as the vtable has them; arrays and Variants as vbvar *), a stub for those dx*.inc does not define
    with DXM(Interface, Member) (E_NOTIMPL), the vtable in the order of the slots;
  - the thunks of early binding through Variants (vb_com_call -> the slots of vb_comvt): the arguments converted to
    the types of the parameters, the native member called, ByRef values back, the result;
  - a vb_class for each interface (TypeName: the name of the interface; IDirectX7: "DirectX7").
dx_sigs.txt: the prototypes, for writing the members.

Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception."""
import json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
# dxgen.py [dx8]: DirectX 7 (DxVBLib: dx_gen.inc, dx_tab.inc, DXM(I, M) -> dxm_I_M) or, Phase 20, DirectX 8
# (DxVBLibA: dx8_gen.inc, dx8_tab.inc, DXM8(I, M) -> dx8m_I_M, the records DX8_*: names of both libraries alike)
LIB8 = len(sys.argv) > 1 and sys.argv[1] == 'dx8'
P = 'dx8' if LIB8 else 'dx'                    # the prefix of the C names
RP = 'DX8_' if LIB8 else 'DX_'                 # of the records
MAC = 'DXM8' if LIB8 else 'DXM'
DOC = os.path.join(HERE, '..', '..', 'data', 'vb6', 'typelibs', 'own', 'DxVBLibA.json' if LIB8 else 'DxVBLib.json')

d = json.load(open(DOC, encoding='utf-8'))
T = {t['name']: t for t in d['types']}

# the members dx*.inc implements
impl = set()
for f in sorted(os.listdir(HERE)):
    if f.startswith('dx') and f.endswith('.inc') and f not in ('dx_gen.inc', 'dx_tab.inc', 'dx8_gen.inc', 'dx8_tab.inc'):
        for m in re.finditer(r'\b' + MAC + r'\(\s*(\w+)\s*,\s*(\w+)\s*\)', open(os.path.join(HERE, f), encoding='utf-8').read()):
            impl.add((m.group(1), m.group(2)))

SCALAR = {2: 'vb_i16', 3: 'vb_i32', 4: 'float', 5: 'double', 6: 'vb_i64', 7: 'double', 11: 'vb_i16', 16: 'vb_i8',
          17: 'vb_u8', 18: 'vb_u16', 19: 'vb_u32', 22: 'vb_i32', 23: 'vb_u32', 20: 'vb_i64', 21: 'vb_i64'}
FIELD = {'Long': ('vb_i32', 4), 'Integer': ('vb_i16', 2), 'Byte': ('vb_u8', 1), 'Single': ('float', 4),
         'Double': ('double', 8), 'Boolean': ('vb_i16', 2), 'Currency': ('vb_i64', 8), 'String': ('vb_i32', 4),
         'Date': ('double', 8), 'Variant': ('vb_u8', 16), 'Object': ('vb_i32', 4), 'Unknown': ('vb_i32', 4), 'IUnknown': ('vb_i32', 4), 'IDispatch': ('vb_i32', 4)}


def kind(name):
    t = T.get(name)
    return t['kind'] if t else None


def resolve_alias(name, depth=0):
    t = T.get(name)
    while t is not None and t['kind'] == 'alias' and depth < 8:
        name = t.get('alias') or ''
        t = T.get(name)
        depth += 1
    return name


# ---------------------------------------------------------------- records
sizes = {}


def field_type(ty):
    """(C type, size, alignment, array count or None)"""
    m = re.match(r'^(\w+)\((\d+) To (\d+)\)$', ty)
    n = None
    if m:
        ty, n = m.group(1), int(m.group(3)) - int(m.group(2)) + 1
    ty = resolve_alias(ty)
    if ty.endswith('()'):                       # a dynamic array in a record (DIACTIONFORMAT.ActionArray of DX8): its pointer
        return 'vb_i32', 4, 4, n
    if ty in FIELD:
        c, s = FIELD[ty]
        return c, s, min(s, 4), n
    k = kind(ty)
    if k == 'enum':
        return 'vb_i32', 4, 4, n
    if k in ('record', 'union'):
        rec(ty)
        return RP + ty, sizes[ty][0], sizes[ty][1], n
    if k in ('interface', 'dispatch', 'coclass'):
        return 'vb_i32', 4, 4, n
    raise SystemExit(f"dxgen: field type {ty}")


recs_out = []


def rec(name):
    if name in sizes:
        return
    t = T[name]
    sizes[name] = None
    lines, end, al = [], 0, 1
    if t['kind'] == 'union':
        mx = 0
        for m in t['members']:
            c, s, a, n = field_type(m['type'])
            mx = max(mx, s * (n or 1)); al = max(al, a)
        sz = (mx + al - 1) // al * al
        recs_out.append(f"struct {RP}{name} {{ vb_u8 b[{sz}]; }};")
        sizes[name] = (sz, al)
        return
    pad = 0
    asserts = []
    for m in t['members']:
        c, s, a, n = field_type(m['type'])
        off = m['offset']
        if off > end:
            lines.append(f"    vb_u8 pad{pad}[{off - end}];")
            pad += 1
        fname = m['name']
        lines.append(f"    {c} {fname}{f'[{n}]' if n else ''};")
        asserts.append(f"static_assert(offsetof({RP}{name}, {fname}) == {off}, \"{RP}{name}.{fname}\");")
        end = off + s * (n or 1)
        al = max(al, a)
    sz = (end + al - 1) // al * al
    if sz > end:
        lines.append(f"    vb_u8 pad{pad}[{sz - end}];")
    recs_out.append(f"struct {RP}{name} {{\n" + "\n".join(lines) + "\n};")
    recs_out.append(f"static_assert(sizeof({RP}{name}) == {sz}, \"sizeof {RP}{name}\");")
    recs_out.extend(asserts)
    sizes[name] = (sz, al)


# ---------------------------------------------------------------- interfaces
IFACES = [t for t in d['types'] if t['kind'] == 'interface' and t['name'] not in ('IFont',)]
IFNAMES = {t['name'] for t in IFACES}

# the other interfaces an object of an interface has (Phase 19): QueryInterface, TypeOf, a parameter of one of them
# (frame.AddVisual meshbuilder: the Direct3DRMVisual of the meshbuilder); the classes' comvts after their own
RMOBJ = ['Direct3DRMObject']
RMVIS = ['Direct3DRMVisual', 'Direct3DRMObject']
MORE = {
    'DirectDraw7': ['DirectDraw4'], 'DirectDrawSurface7': ['DirectDrawSurface4'],
    'Direct3DRMFrame3': RMVIS, 'Direct3DRMMeshBuilder3': RMVIS, 'Direct3DRMMesh': RMVIS, 'Direct3DRMTexture3': RMVIS,
    'Direct3DRMShadow2': RMVIS, 'Direct3DRMProgressiveMesh': RMVIS, 'Direct3DRMClippedVisual': RMVIS,
    'Direct3DRMLight': RMOBJ, 'Direct3DRMMaterial2': RMOBJ, 'Direct3DRMFace2': RMOBJ, 'Direct3DRMWrap': RMOBJ,
    'Direct3DRMAnimation2': RMOBJ, 'Direct3DRMAnimationSet2': RMOBJ, 'Direct3DRMDevice3': RMOBJ,
    'Direct3DRMViewport2': RMOBJ, 'Direct3DRMVisual': RMOBJ,
    'Direct3DRMFrameInterpolator': ['Direct3DRMInterpolator', 'Direct3DRMObject'],
    'Direct3DRMMeshInterpolator': ['Direct3DRMInterpolator', 'Direct3DRMObject'],
    'Direct3DRMTextureInterpolator': ['Direct3DRMInterpolator', 'Direct3DRMObject'],
    'Direct3DRMMaterialInterpolator': ['Direct3DRMInterpolator', 'Direct3DRMObject'],
    'Direct3DRMViewportInterpolator': ['Direct3DRMInterpolator', 'Direct3DRMObject'],
    'Direct3DRMLightInterpolator': ['Direct3DRMInterpolator', 'Direct3DRMObject'],
}
# DirectX 8 (Phase 20): the interfaces an object has besides its own (QueryInterface: Set obj As Direct3DBaseTexture8 =
# a texture, Set o As DirectXFileObject = data.GetNextObject())
D8RES = ['Direct3DResource8']
MORE8 = {
    'Direct3DTexture8': ['Direct3DBaseTexture8', 'Direct3DResource8'], 'Direct3DVertexBuffer8': D8RES,
    'Direct3DIndexBuffer8': D8RES, 'Direct3DSurface8': D8RES,
    'DirectXFileData': ['DirectXFileObject'], 'DirectXFileReference': ['DirectXFileObject'], 'DirectXFileBinary': ['DirectXFileObject'],
    'D3DXMesh': ['D3DXBaseMesh'], 'D3DXSkinMesh': ['D3DXBaseMesh'],
}
# a member an interface does not implement itself: that of another interface with the same prototype (the same
# object behind it: DirectDraw4 = DirectDraw7, GetName of a frame = GetName of Direct3DRMObject ...)
def fallbacks(I):
    if LIB8:
        return []
    if I == 'DirectDraw4':
        return ['DirectDraw7']
    if I == 'DirectDrawSurface4':
        return ['DirectDrawSurface7']
    if I.startswith('Direct3DRM') and I.endswith('Array'):
        return ['Direct3DRMObjectArray']
    if I.startswith('Direct3DRM') and I.endswith('Interpolator') and I != 'Direct3DRMInterpolator':
        return ['Direct3DRMInterpolator', 'Direct3DRMObject']
    if I.startswith('Direct3DRM') and I not in ('Direct3DRM3', 'Direct3DRMObject'):
        return ['Direct3DRMVisual', 'Direct3DRMObject'] if I != 'Direct3DRMVisual' else ['Direct3DRMObject']
    return []


def ptype(raw):
    """the C type of a parameter of a member as the vtable has it; ('kind', C type)"""
    vt, lv, tn = raw[0], raw[1], raw[2]
    if vt & 0x2000:
        return 'arr', 'vbvar *'
    if vt == 12:
        return 'var', 'vbvar *'
    if vt == 8:
        return ('bstr', 'vb_wchar *') if lv == 0 else ('bstrref', 'vb_wchar **')
    if vt in (9, 13):
        return ('obj', 'dxif *') if lv == 0 else ('objout', 'dxif **')
    if vt == 24:
        return 'any', 'void *'
    if vt == 29:
        tn = resolve_alias(tn)
        k = kind(tn)
        if k in ('interface', 'dispatch', 'coclass'):
            return ('obj', 'dxif *') if lv == 1 else ('objout', 'dxif **')
        if k == 'enum':
            return ('l', 'vb_i32') if lv == 0 else ('lref', 'vb_i32 *')
        if k in ('record', 'union'):
            rec(tn)
            return 'rec', f'{RP}{tn} *'
        if tn in FIELD:
            c = FIELD[tn][0]
            return ('l', c) if lv == 0 else ('lref', c + ' *')
        return 'l', 'vb_i32'                    # (wireHDC ...)
    if vt in SCALAR:
        c = SCALAR[vt]
        return ('s%d' % vt, c) if lv == 0 else ('r%d' % vt, c + ' *')
    raise SystemExit(f"dxgen: parameter {raw}")


CONV_IN = {'vb_i32': 'vb_v2l', 'vb_i16': 'vb_v2i', 'float': 'vb_v2f', 'double': 'vb_v2d', 'vb_u8': 'vb_v2byte',
           'vb_u32': '(vb_u32)vb_v2l', 'vb_u16': '(vb_u16)vb_v2l', 'vb_i8': '(vb_i8)vb_v2i', 'vb_i64': '(vb_i64)vb_v2d'}
CONV_OUT = {'vb_i32': 'vb_v_l', 'vb_i16': 'vb_v_i', 'float': 'vb_v_f', 'double': 'vb_v_d', 'vb_u8': 'vb_v_byte',
            'vb_u32': 'vb_v_l((vb_i32)', 'vb_u16': 'vb_v_l((vb_i32)', 'vb_i8': 'vb_v_i((vb_i16)',
            'vb_i64': 'vb_v_d((double)'}


def conv_out(c, x, vt=None):
    f = CONV_OUT[c]
    if vt == 11:
        return f"vb_v_bool({x})"
    return f"{f}({x}))" if f.endswith('(') else f"{f}({x})"


# members whose [out] parameters VB gets back when they fail too (dx8vb: the ErrLog and the Constants of
# AssembleShader when the source has an error, oracle rd34)
ALWAYS_OUT = {('ID3DX8', 'AssembleShader'), ('ID3DX8', 'AssembleShaderFromFile')}
protos, stubs, vtabs, thunks, classes, sigs, cvsl = [], [], [], [], [], [], []
PTYPES = {}                                     # (I, M) -> the C types of the parameters
for t in IFACES:
    for m in t['members']:
        PTYPES[(t['name'], m['name'])] = [ptype(raw)[1] for raw in m['sig']['params']]
for t in IFACES:
    I = t['name']
    members = sorted(t['members'], key=lambda m: m['sig']['slot'])
    slots = {}
    for m in members:
        M = m['name']
        cps, names = [], []
        kinds_ = []
        for i, raw in enumerate(m['sig']['params']):
            k, c = ptype(raw)
            kinds_.append((k, c, raw))
            nm = (m['params'][i]['name'] if i < len(m.get('params', [])) else f'p{i}') or f'p{i}'
            names.append(re.sub(r'\W', '_', nm))
            cps.append(c)
        fn = f"{P}m_{I}_{M}"
        plist = ', '.join(['dxif *self'] + [f"{c}{'' if c.endswith('*') else ' '}{n}" for c, n in zip(cps, names)])
        protos.append(f"static DXHR VB_STDCALL {fn}({plist});")
        sigs.append(f"{MAC}({I}, {M})({plist})")
        if (I, M) not in impl:
            fw = next((F for F in fallbacks(I) if (F, M) in impl and PTYPES.get((F, M)) == cps), None)
            if fw:
                stubs.append(f"static DXHR VB_STDCALL {fn}({plist})\n{{ return {P}m_{fw}_{M}(" + ', '.join(['self'] + names) + "); }")
            else:
                stubs.append(f"static DXHR VB_STDCALL {fn}({plist})\n{{ (void)self; "
                             + ''.join(f"(void){n}; " for n in names) + f"return dx_notimpl(\"{I}.{M}\"); }}")
        slots[m['sig']['slot']] = fn
        # the thunk (vb_com_call)
        body, call, post, frees = [], ['dx_if(o)'], [], []
        ok, ret = True, None
        ai = 0
        # optional parameters (AssembleShader's ErrLog of DX8): a call may leave out the last ones
        nin = sum(1 for raw in m['sig']['params'] if not ((raw[3] if len(raw) > 3 else 1) & 8))
        nreq = nin
        while nreq > 0:
            rawp = [raw for raw in m['sig']['params'] if not ((raw[3] if len(raw) > 3 else 1) & 8)][nreq - 1]
            if not ((rawp[3] if len(rawp) > 3 else 1) & 16):
                break
            nreq -= 1
        opt = nreq < nin
        for k, c, raw in kinds_:
            fl = raw[3] if len(raw) > 3 else 1
            if fl & 8:                          # [out, retval]
                ret = (k, c, raw)
                if k == 'objout':
                    body.append("    dxif *rv = 0;")
                elif k == 'bstrref':
                    body.append("    vb_wchar *rv = 0;")
                elif k == 'lref' or (k.startswith('r') and k[1:].isdigit()):
                    body.append(f"    {c[:-2]} rv = 0;")
                elif k == 'var':
                    body.append("    vbvar rv = vb_v_empty();")
                elif k == 'arr':
                    body.append("    vbvar rv = vb_v_empty();")
                else:
                    ok = False
                call.append('&rv')
                continue
            a = f"argv[{ai}]" if not opt else f"(*ap[{ai}])"
            if k == 'l' or (k.startswith('s') and k[1:].isdigit()):
                vt = raw[0]
                body.append(f"    {c} a{ai} = ({c}){CONV_IN[c]}({a});" if vt != 11 else f"    vb_i16 a{ai} = vb_v2bool({a});")
                call.append(f"a{ai}")
            elif k == 'lref' or (k.startswith('r') and k[1:].isdigit()):
                cc = c[:-2]
                vt = raw[0]
                body.append(f"    {cc} a{ai} = ({cc}){CONV_IN[cc]}({a});" if vt != 11 else f"    vb_i16 a{ai} = vb_v2bool({a});")
                call.append(f"&a{ai}")
                post.append(f"    vb_vset(&{a}, {conv_out(cc, f'a{ai}', vt)});")
            elif k == 'bstr':
                body.append(f"    vbs s{ai} = vb_v2s({a}); vb_wchar *a{ai} = (vb_wchar *)vb_com_bstr_make(&s{ai});")
                call.append(f"a{ai}")
                frees.append(f"vb_com_bstr_free(a{ai});")
            elif k == 'bstrref':
                body.append(f"    vbs s{ai} = vb_v2s({a}); vb_wchar *a{ai} = (vb_wchar *)vb_com_bstr_make(&s{ai});")
                call.append(f"&a{ai}")
                post.append(f"    vb_vset(&{a}, vb_v_s(vb_com_bstr_take(a{ai}))); a{ai} = 0;")
                frees.append(f"vb_com_bstr_free(a{ai});")
            elif k == 'obj':
                iid = T[resolve_alias(raw[2])].get('guid') if raw[2] and raw[2] in T else None
                body.append(f"    dxif *a{ai} = dx_arg({a}, {json.dumps(iid) if iid else '0'});")
                call.append(f"a{ai}")
                frees.append(f"dx_unarg(a{ai});")
            elif k == 'objout':
                body.append(f"    dxif *a{ai} = 0;")
                call.append(f"&a{ai}")
                post.append(f"    vb_vset(&{a}, vb_v_obj(dx_take(a{ai})));")
            elif k in ('arr', 'var'):
                call.append(f"&{a}")
            else:
                ok = False
            ai += 1
        th = f"{P}t_{I}_{M}"
        if ok:
            lines = [f"static vbvar {th}(vbobj o, vb_i32 argc, vbvar *argv)", "{"]
            if opt:
                lines += [f"    if (argc > {ai} || argc < {nreq}) {{ vb_raise(450); return vb_v_empty(); }}",
                          f"    vbvar vb_pad[{ai} + 1] = {{}}; vbvar *ap[{ai} + 1];",
                          f"    for (int i = 0; i < {ai}; i++) ap[i] = i < argc ? &argv[i] : &vb_pad[i];"]
                frees.append(f"for (int i = argc; i < {ai}; i++) vb_vfree(&vb_pad[i]);")
            else:
                lines.append(f"    (void)argv; if (argc != {ai}) {{ vb_raise(450); return vb_v_empty(); }}")
            lines += body
            lines.append(f"    DXHR hr = {fn}({', '.join(call)});")
            for fr in frees:
                pass
            if (I, M) in ALWAYS_OUT:            # (the [out] parameters even when it fails: the ErrLog of D3DX)
                lines += post
            else:
                lines.append("    if (hr >= 0) {")
                lines += ['    ' + p for p in post]
                lines.append("    }")
            lines += ['    ' + fr for fr in frees]
            lines.append("    if (hr < 0) { vb_com_raise_hr((vb_i32)hr); return vb_v_empty(); }")
            if ret is None:
                lines.append("    return vb_v_empty();")
            else:
                k, c, raw = ret
                if k == 'objout':
                    lines.append("    return vb_v_obj(dx_take(rv));")
                elif k == 'bstrref':
                    lines.append("    return vb_v_s(vb_com_bstr_take(rv));")
                elif k in ('var', 'arr'):
                    lines.append("    return rv;")
                else:
                    lines.append(f"    return {conv_out(c[:-2], 'rv', raw[0])};")
            lines.append("}")
        else:
            lines = [f"static vbvar {th}(vbobj o, vb_i32 argc, vbvar *argv)",
                     "{ (void)o; (void)argc; (void)argv; vb_raise(458); return vb_v_empty(); }"]
        thunks.append('\n'.join(lines))
    # the vtable and the slots of vb_comvt
    top = max(slots) if slots else 2
    ents = ['(void *)dx_qi', '(void *)dx_addref', '(void *)dx_release']
    for s in range(3, top + 1):
        ents.append(f"(void *){slots[s]}" if s in slots else '(void *)dx_badslot')
    vtabs.append(f"static void *const {P}vt_{I}[] = {{\n    " + ',\n    '.join(ents) + "\n};")
    sl = ',\n    '.join(f'{{ "{m["name"].lower()}", VBM_METHOD | VBM_GET, {P}t_{I}_{m["name"]}, {m["memid"]}, "", 0 }}'
                       for m in members)
    vtabs.append(f"static const vb_comslot {P}sl_{I}[] = {{\n    {sl}\n}};" if members else
                 f"static const vb_comslot *const {P}sl_{I} = 0;")
    vtabs.append(f'static const vb_comvt {P}cv_{I} = {{ "{t["guid"]}", 0, {len(members)}, '
                 f'{P + "sl_" + I}, {P}vt_{I} }};')
    more = ''.join(f"&{P}cv_{x}, " for x in (MORE.get(I, []) if not LIB8 else MORE8.get(I, [])))
    cvsl.append(f"static const vb_comvt *const {P}cvs_{I}[] = {{ &{P}cv_{I}, {more}0 }};")
    tn = 'Unknown'                         # (VB6: TypeName of an object of dx7vb, which has no IDispatch)
    classes.append(f'const vb_class {P}cls_{I} = {{ "{tn}", (vb_i32)sizeof(dxobj), 0, 0, dx_clear, 0, 0, 0, 0, 0, 0, 0, 0, '
                   f'0, 0, {P}cvs_{I} }};')

HEAD = "/* %s - made by dxgen.py from data/vb6/typelibs/own/" + os.path.basename(DOC) + ": do not edit */"
out = [HEAD % f'{P}_gen.inc', ""]
out += ["/* ---------------------------------------------------------------- records */"] + recs_out + [""]
out += ["/* ---------------------------------------------------------------- members */"] + protos + [""]
out += [f"extern const vb_class {P}cls_{t['name']};" for t in IFACES] + [""]
open(os.path.join(HERE, f'{P}_gen.inc'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
out = [HEAD % f'{P}_tab.inc', ""]
out += stubs + [""] + thunks + [""] + vtabs + [""] + cvsl + [""] + classes
out.append("static const struct { const char *name; void *const *vtbl; const vb_class *cls; } " + P + "_ifaces[] = {")
out += [f'    {{ "{t["name"]}", {P}vt_{t["name"]}, &{P}cls_{t["name"]} }},' for t in IFACES]
out.append("};")
open(os.path.join(HERE, f'{P}_tab.inc'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
open(os.path.join(HERE, f'{P}_sigs.txt'), 'w', encoding='utf-8').write('\n'.join(sigs) + '\n')
print(f"{P}_gen.inc: {len(IFACES)} interfaces, {len(protos)} members ({len(impl)} implemented), {len(sizes)} records")
