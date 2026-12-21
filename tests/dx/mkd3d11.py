#!/usr/bin/env python3
"""mkd3d11.py - the tests of Direct3D 11 (Phase 58) from wqweto's VBD3D11 tutorials 1-10 (MIT,
https://github.com/wqweto/VBD3D11, licenses/VBD3D11-MIT.txt): tests/dx/d11_tNN, the tutorial as it is but for
  - the device: D3D_DRIVER_TYPE_WARP (the VMs have no Direct3D 11 of their own; LinBASIC: lavapipe), without the
    debug layer (DebugBuild = False)
  - TimerEx: the clock of d3d11t.bas (1/60 s a frame), keys held from the start (6: up and right), so that frame 30
    is the same picture everywhere
  - an error is a line of out.txt (MsgBox -> D3T_Msg, the routine of the main loop numbered for Erl)
  - d11_t09f, d11_t10f: 9 and 10 with their input layout fixed (FIX); d11_t07i: 7 with the clock standing until the
    form got a click and the key X through the picture of Direct3D over it (input_events); d11_t02p: 2 in a PictureBox
    (in_picture)
  - before Present: D3T_Frame (the back buffer of frame 30 -> d11_tNN.bmp, out.txt), the form unloaded after it
    (D3T_Hold first: the picture of the window, tests/dx/run_tests.py)
The expected pictures and texts are VB6's in Windows 7 with WARP (VB-TESTS/DEV-58/d11).

    python3 tests/dx/mkd3d11.py <the folder tutorials of VBD3D11>

Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import os, re, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__))
KEYS = {6: ['0', '3']}


NONUM = re.compile(r"^(?:'|#|Dim |Static |Const |Private Const |\.|With\b|End With|End If|Else\b|ElseIf\b|Case\b|"
                   r"Select\b|End Select|Loop\b|Next\b|Wend\b|Do\b|End Sub|Exit Sub$)", re.I)


def errors(lines):
    """an error of the tutorial is a line of out.txt, not a box: MsgBox -> D3T_Msg; the routine of the main loop
    numbered (Erl) and, without a handler of its own, given one (D3T_EH); ShowError (tutorial 10) writes too"""
    res, i = [], 0
    while i < len(lines):
        ln = lines[i]
        st = ln.strip()
        m = re.match(r'(?:Private |Public )?Sub (\w+)\(', st)
        if m:
            j = i + 1
            while not lines[j].strip().startswith('End Sub'):
                j += 1
            body = lines[i + 1:j]
            if any(b.strip() == 'Do While m_isRunning' for b in body):
                own = any(b.strip().startswith('On Error GoTo') for b in body)
                res.append(ln)
                if not own:
                    res.append('    On Error GoTo D3T_EH')
                num, prev = 10, ''
                for b in body:
                    b = re.sub(r'^(\s*)MsgBox ', r'\1D3T_Msg ', b)
                    t = b.strip()
                    if t and not prev.rstrip().endswith(' _') and not NONUM.match(t) and not re.match(r'^\w+:$', t):
                        b = f'{num} {t}'
                        num += 10
                    res.append(b)
                    prev = b
                if not own:
                    res += ['    Exit Sub', 'D3T_EH:',
                            f'    D3T_Out "error " & Err.Number & " in {m.group(1)}(" & Erl & "): " & Err.Description',
                            '    D3T_Close', '    Unload Me']
                res.append(lines[j])
                i = j + 1
                continue
            if m.group(1) == 'ShowError':
                res += [ln, '    D3T_Out "error " & Err.Number & " in " & sFunction & "(" & Erl & "): " & Err.Description & " [" & '
                        'Replace(Err.Source, vbCrLf, " < ") & "]"',
                        '    D3T_Close', '    g_d3tDone = True', '    Unload Me']
                i = j + 1
                res.append(lines[j])
                continue
        res.append(re.sub(r'^(\s*)MsgBox ', r'\1D3T_Msg ', ln))
        i += 1
    return res


# tutorials 9 and 10 as they are fail in VB6 too (error 5 at CreateInputLayout: two elements with the SemanticName of
# one buffer, the last name written - "TEX" twice, "NORM" twice: E_INVALIDARG); d11_t09f / d11_t10f: with that fixed
FIX = {9: ('inputElementDesc(1), nameBuffer(0), "TEX"', 'inputElementDesc(1), nameBuffer(1), "TEX"'),
       10: ('inputElementDesc(2), nameBuffer(1), "NORM"', 'inputElementDesc(2), nameBuffer(2), "NORM"')}


def input_events(lines):
    """d11_t07i: the form at 0, 0; its KeyDown / KeyUp and MouseDown / MouseUp logged (D3T_Key, D3T_Mouse)"""
    res = []
    for ln in lines:
        res.append(ln)
        st = ln.strip()
        if st == 'Private Sub Form_Load()':
            res.append('    Me.Move 0, 0')
        for ev, what in (('KeyDown', 'down'), ('KeyUp', 'up')):
            if st == f'Private Sub Form_{ev}(KeyCode As Integer, Shift As Integer)':
                res.append(f'    D3T_Key "{what}", KeyCode, Shift')
    res += ['', 'Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)',
            '    D3T_Mouse "down", Button, Shift, X, Y', 'End Sub', '',
            'Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)',
            '    D3T_Mouse "up", Button, Shift, X, Y', 'End Sub']
    return res


PICTURE = '''   Begin VB.PictureBox Picture1
      Height          =   1500
      Left            =   600
      ScaleHeight     =   1440
      ScaleWidth      =   2340
      TabIndex        =   0
      Top             =   450
      Width           =   2400
   End'''


def in_picture(frm):
    """d11_t02p: the swap chain in a PictureBox (its client area, inside its border) instead of the form"""
    i = frm.index('\nEnd\n')                  # (the end of the form's block in the .frm)
    frm = frm[:i + 1] + PICTURE + frm[i:]
    for a in ('CreateSwapChainForHwnd(m_d3d11Device, hWnd,', 'GetClientRect(hWnd, winRect)'):
        assert a in frm
        frm = frm.replace(a, a.replace('hWnd', 'Picture1.hWnd'))
    return frm


def make(tdir, n, fix=False, inp=False, pic=False, dbg=False):
    name = 'd11_t%02d' % n + ('f' if fix else '') + ('i' if inp else '') + ('p' if pic else '') + ('d' if dbg else '')
    out = os.path.join(HERE, name)
    if os.path.isdir(out):
        for f in os.listdir(out):
            if f != 'expected' and os.path.isfile(os.path.join(out, f)):
                os.remove(os.path.join(out, f))
    os.makedirs(out, exist_ok=True)
    for f in os.listdir(tdir):
        if f.lower().endswith(('.frm', '.vbp')):
            continue
        shutil.copy(os.path.join(tdir, f), out)
    frm = open(os.path.join(tdir, 'Form1.frm'), encoding='latin-1', newline='').read().replace('\r\n', '\n')
    frm = frm.replace('D3D_DRIVER_TYPE_HARDWARE', 'D3D_DRIVER_TYPE_WARP')
    if fix:
        assert FIX[n][0] in frm
        frm = frm.replace(*FIX[n])
    if pic:
        frm = in_picture(frm)
    # (no debug layer: Windows 7 without the SDK's d3d11_1sdklayers.dll answers E_FAIL to D3D11_CREATE_DEVICE_DEBUG,
    # not the DXGI_ERROR_SDK_COMPONENT_MISSING the tutorials retry on; d11_t01d: the tutorial as it is shipped, with
    # the debug layer - its error, as Windows 7 gives it)
    if not dbg:
        frm = frm.replace('#Const DebugBuild = True', '#Const DebugBuild = False')
    frm, k = re.subn(r'(Private Property Get TimerEx\(\) As Double\n).*?(End Property)',
                     r'\1    TimerEx = D3T_Time()\n\2', frm, flags=re.S)
    assert k <= 1
    lines = frm.split('\n')
    res, inloop, done, depth = [], False, False, 0
    for ln in lines:
        st = ln.strip()
        if inloop and (st == 'Do' or st.startswith('Do ')):
            depth += 1
        if st == 'Do While m_isRunning' and not done:
            inloop, depth = True, 1
            ind = ln[:len(ln) - len(ln.lstrip())]
            for i in KEYS.get(n, []):
                res.append(f'{ind}m_keyIsDown({i}) = True')
            if inp:
                res.append(f'{ind}g_d3tWaitInput = True')
        if inloop and st.startswith('m_d3d11SwapChain.Present 1, 0'):
            ind = ln[:len(ln) - len(ln.lstrip())]
            res.append(f'{ind}If D3T_Frame(m_d3d11Device, m_d3d11DeviceContext, m_d3d11SwapChain, "{name}") Then m_isRunning = False')
        res.append(ln)
        if inloop and (st == 'Loop' or st.startswith('Loop ')):
            depth -= 1
        if inloop and depth == 0:
            res.append(ln[:len(ln) - len(ln.lstrip())] + 'If g_d3tDone Then D3T_Hold: Unload Me')
            inloop, done = False, True
    assert done, name
    if inp:                                     # the form at 0, 0 (VB6: the click at a place of the screen); the
        res = input_events(res)                 # events it gets logged
    res = errors(res)
    open(os.path.join(out, 'Form1.frm'), 'w', encoding='latin-1', newline='').write('\r\n'.join(res))
    vbp = open(os.path.join(tdir, 'Project1.vbp'), encoding='latin-1').read().replace('\r\n', '\n')
    vbp = re.sub(r'#[^#\n]*VBD3D11\.tlb#', r'#..\\typelib\\VBD3D11.tlb#', vbp)
    vbp = vbp.replace('Form=Form1.frm\n', 'Form=Form1.frm\nModule=mdD3DTest; d3d11t.bas\n')
    vbp = re.sub(r'Name="Project1"', f'Name="{name.upper()}"', vbp)
    open(os.path.join(out, name + '.vbp'), 'w', encoding='latin-1', newline='').write(vbp.replace('\n', '\r\n'))
    shutil.copy(os.path.join(HERE, 'd3d11t.bas'), out)
    with open(os.path.join(out, 'test.txt'), 'w') as f:
        if dbg:
            f.write(f"# Phase 58b: wqweto's VBD3D11 tutorial {n} as shipped (#Const DebugBuild = True) (mkd3d11.py): "
                    f"D3D11_CREATE_DEVICE_DEBUG without the SDK's layers, as VB6 + WARP on Windows 7 (VB-TESTS/DEV-58b/d11)\n")
        else:
            f.write(f"# Phase 58: wqweto's VBD3D11 tutorial {n}{' (its input layout fixed)' if fix else ''} (mkd3d11.py), "
                    f"frame 30 against VB6 + WARP (VB-TESTS/DEV-58/d11)\n")
        f.write('d3d11\n')
        if inp:                                 # (X11 only: wlhead has no input devices; the click of the oracle
            f.write('input 49 39 x\n')        # landed at 49, 39 of the client area: 735, 585 twips)
        if (fix or n not in FIX) and not dbg:   # (9 and 10 as they are, 1 with the debug layer: the error, no picture)
            f.write(f'bmptol {name} {TOL.get(name, "2 0")}\n')
    return name


# the pictures: a channel may differ by CH, PCT percent of the pixels may differ more (tests/dx/run_tests.py bmptol);
# from the runs against the oracle (README, Direct3D 11: the differences of the rasterizers). The rest are the same to
# the pixel (2 for the rounding of sRGB). 3 and 7: the column of pixels whose centres lie on the left edge of the quad
# (x = 164.5 of 658: the top-left rule takes them) - the texture coordinate interpolated there is 0 on WARP and a hair
# under 0 on lavapipe, so the point sampler gives the border colour (white). 8, 9, 10: the edges of the multisampled
# picture - 2 samples a pixel on WARP, 4 on lavapipe, which has no 2 (multisampling above)
TOL = {'d11_t03': '2 0.1', 'd11_t07': '2 0.02', 'd11_t07i': '2 0.02', 'd11_t08': '2 0.5', 'd11_t09f': '2 0.5', 'd11_t10f': '2 0.5'}

if __name__ == '__main__':
    src = sys.argv[1]
    for d in sorted(os.listdir(src)):
        m = re.match(r'(\d\d)\.', d)
        if m and os.path.isdir(os.path.join(src, d)):
            print(make(os.path.join(src, d), int(m.group(1))))
            if int(m.group(1)) in FIX:
                print(make(os.path.join(src, d), int(m.group(1)), True))
            if int(m.group(1)) == 7:            # the input through the picture: a click into it, the key X
                print(make(os.path.join(src, d), 7, inp=True))
            if int(m.group(1)) == 2:            # the swap chain of a control: a PictureBox
                print(make(os.path.join(src, d), 2, pic=True))
            if int(m.group(1)) == 1:            # as shipped: the debug layer asked (Phase 58b)
                print(make(os.path.join(src, d), 1, dbg=True))
