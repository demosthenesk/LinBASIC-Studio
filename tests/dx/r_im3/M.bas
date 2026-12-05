Attribute VB_Name = "M"
' Phase 20.1 oracle rd22: Direct3D 7 IM textures: the stages, addressing, filters, color keys, alpha (64x48)
Private Type TLV2
    sx As Single
    sy As Single
    sz As Single
    rhw As Single
    color As Long
    tu As Single
    tv As Single
    tu2 As Single
    tv2 As Single
End Type
Dim dx As New DirectX7
Dim dd As DirectDraw7, s As DirectDrawSurface7, d3d As Direct3D7, dev As Direct3DDevice7
Dim t1 As DirectDrawSurface7, t2 As DirectDrawSurface7, t3 As DirectDrawSurface7
Dim fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Sub Dump(nm As String)
    Dim d As DDSURFACEDESC2, r As RECT, x As Long, y As Long, ln As String, v As Long
    s.Lock r, d, DDLOCK_WAIT, 0
    L "== " & nm
    For y = 0 To 47
        ln = ""
        For x = 0 To 63
            v = s.GetLockedPixel(x, y) And &HFFFFFF
            ln = ln & Right$("00000" & Hex(v), 6) & " "
        Next
        L RTrim$(ln)
    Next
    s.Unlock r
End Sub
Sub M4(nm As String, m As D3DMATRIX)
    L nm & " " & Format(m.rc11, "0.0000") & " " & Format(m.rc12, "0.0000") & " " & Format(m.rc13, "0.0000") & " " & Format(m.rc14, "0.0000") & " | " & _
        Format(m.rc21, "0.0000") & " " & Format(m.rc22, "0.0000") & " " & Format(m.rc23, "0.0000") & " " & Format(m.rc24, "0.0000") & " | " & _
        Format(m.rc31, "0.0000") & " " & Format(m.rc32, "0.0000") & " " & Format(m.rc33, "0.0000") & " " & Format(m.rc34, "0.0000") & " | " & _
        Format(m.rc41, "0.0000") & " " & Format(m.rc42, "0.0000") & " " & Format(m.rc43, "0.0000") & " " & Format(m.rc44, "0.0000")
End Sub
Sub Mats()
    Dim a As D3DMATRIX, b As D3DMATRIX, c As D3DMATRIX
    dx.RotateXMatrix a, 0.5: M4 "rotx", a
    dx.RotateYMatrix a, 0.5: M4 "roty", a
    dx.RotateZMatrix a, 0.5: M4 "rotz", a
    dx.IdentityMatrix b: b.rc41 = 1: b.rc42 = 2: b.rc43 = 3
    dx.MatrixMultiply c, a, b: M4 "mul rz*t", c
    dev.SetTransform D3DTRANSFORMSTATE_WORLD, b
    dev.MultiplyTransform D3DTRANSFORMSTATE_WORLD, a
    dev.GetTransform D3DTRANSFORMSTATE_WORLD, c
    M4 "multiply t,rz", c
    dx.IdentityMatrix b
    dev.SetTransform D3DTRANSFORMSTATE_WORLD, b
End Sub
Sub Cls1(c As Long)
    Dim rc(0) As D3DRECT
    rc(0).x1 = 0: rc(0).y1 = 0: rc(0).x2 = 64: rc(0).y2 = 48
    dev.Clear 1, rc(), D3DCLEAR_TARGET, c, 1, 0
End Sub
Function Tex(w As Long, h As Long, alpha As Boolean) As DirectDrawSurface7
    Dim d As DDSURFACEDESC2
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT Or DDSD_PIXELFORMAT
    d.ddsCaps.lCaps = DDSCAPS_TEXTURE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = w: d.lHeight = h
    d.ddpfPixelFormat.lSize = 32
    d.ddpfPixelFormat.lFlags = DDPF_RGB Or IIf(alpha, DDPF_ALPHAPIXELS, 0)
    d.ddpfPixelFormat.lRGBBitCount = 32
    d.ddpfPixelFormat.lRBitMask = &HFF0000: d.ddpfPixelFormat.lGBitMask = &HFF00&: d.ddpfPixelFormat.lBBitMask = &HFF&
    If alpha Then d.ddpfPixelFormat.lRGBAlphaBitMask = &HFF000000
    Set Tex = dd.CreateSurface(d)
End Function
Sub Q(x0 As Single, y0 As Single, x1 As Single, y1 As Single, u0 As Single, v0 As Single, u1 As Single, v1 As Single, c As Long)
    Dim v(0 To 3) As D3DTLVERTEX
    dx.CreateD3DTLVertex x0, y0, 0.5, 1, c, 0, u0, v0, v(0)
    dx.CreateD3DTLVertex x1, y0, 0.5, 1, c, 0, u1, v0, v(1)
    dx.CreateD3DTLVertex x0, y1, 0.5, 1, c, 0, u0, v1, v(2)
    dx.CreateD3DTLVertex x1, y1, 0.5, 1, c, 0, u1, v1, v(3)
    dev.DrawPrimitive D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v(0), 4, D3DDP_DEFAULT
End Sub
Sub Main()
    Dim d As DDSURFACEDESC2, r As RECT, x As Long, y As Long, ck As DDCOLORKEY, a As Long
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Set dd = dx.DirectDrawCreate("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 64: d.lHeight = 48
    Set s = dd.CreateSurface(d)
    Set d3d = dd.GetDirect3D
    Set dev = d3d.CreateDevice("IID_IDirect3DRGBDevice", s)
    dev.SetRenderState D3DRENDERSTATE_CULLMODE, D3DCULL_NONE
    Mats
    ' t1: an 8x8 checker of red and white, the key black in a corner
    Set t1 = Tex(8, 8, False)
    L "tex1 " & E()
    t1.Lock r, d, DDLOCK_WAIT, 0
    For y = 0 To 7
        For x = 0 To 7
            If ((x \ 2) + (y \ 2)) Mod 2 = 0 Then t1.SetLockedPixel x, y, &HFF2020 Else t1.SetLockedPixel x, y, &HF0F0F0
            If x < 2 And y < 2 Then t1.SetLockedPixel x, y, 0
        Next
    Next
    t1.Unlock r
    ck.low = 0: ck.high = 0
    t1.SetColorKey DDCKEY_SRCBLT, ck
    ' t2: a 4x4 gradient with alpha
    Set t2 = Tex(4, 4, True)
    L "tex2 " & E()
    t2.Lock r, d, DDLOCK_WAIT, 0
    For y = 0 To 3
        For x = 0 To 3
            a = y * 64 + 32: If a >= 128 Then a = a - 256
            t2.SetLockedPixel x, y, a * &H1000000 + x * 80 * &H10000 + &H80 * &H100& + (255 - x * 80)
        Next
    Next
    t2.Unlock r
    ' 1 the default: MODULATE with the diffuse
    dev.SetTexture 0, t1
    L "settexture " & E()
    Cls1 &H202020
    dev.BeginScene
    Q 2, 2, 30, 22, 0, 0, 1, 1, &HFFFFFF
    Q 34, 2, 62, 22, 0, 0, 1, 1, &H80C0FF
    Q 2, 26, 30, 46, 0, 0, 2, 2, &HFFFFFF
    Q 34, 26, 62, 46, -0.5, -0.5, 1.5, 1.5, &HFFFFFF
    dev.EndScene
    Dump "modulate wrap"
    ' 2 SELECTARG1 (the texel), CLAMP, MIRROR
    dev.SetTextureStageState 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1
    Cls1 &H202020
    dev.BeginScene
    Q 2, 2, 30, 22, 0, 0, 1, 1, &H808080
    dev.SetTextureStageState 0, D3DTSS_ADDRESS, D3DTADDRESS_CLAMP
    Q 34, 2, 62, 22, -0.5, -0.5, 1.5, 1.5, &H808080
    dev.SetTextureStageState 0, D3DTSS_ADDRESS, D3DTADDRESS_MIRROR
    Q 2, 26, 30, 46, -1, -1, 1, 1, &H808080
    dev.SetTextureStageState 0, D3DTSS_ADDRESS, D3DTADDRESS_WRAP
    dev.SetTextureStageState 0, D3DTSS_COLOROP, D3DTOP_ADD
    Q 34, 26, 62, 46, 0, 0, 1, 1, &H203040
    dev.EndScene
    Dump "select clamp mirror add"
    ' 3 bilinear, the color key
    dev.SetTextureStageState 0, D3DTSS_COLOROP, D3DTOP_MODULATE
    Cls1 &H2040
    dev.BeginScene
    dev.SetTextureStageState 0, D3DTSS_MAGFILTER, D3DTFG_LINEAR
    dev.SetTextureStageState 0, D3DTSS_MINFILTER, D3DTFN_LINEAR
    Q 2, 2, 30, 22, 0, 0, 1, 1, &HFFFFFF
    dev.SetTextureStageState 0, D3DTSS_MAGFILTER, D3DTFG_POINT
    dev.SetTextureStageState 0, D3DTSS_MINFILTER, D3DTFN_POINT
    dev.SetRenderState D3DRENDERSTATE_COLORKEYENABLE, 1
    Q 34, 2, 62, 22, 0, 0, 1, 1, &HFFFFFF
    dev.SetRenderState D3DRENDERSTATE_COLORKEYENABLE, 0
    Q 2, 26, 6, 30, 0, 0, 1, 1, &HFFFFFF
    Q 10, 26, 13, 46, 0, 0, 1, 1, &HFFFFFF
    dev.EndScene
    Dump "linear key small"
    ' 4 the alpha of a texture: blending, alpha test
    dev.SetTexture 0, t2
    Cls1 &H204080
    dev.BeginScene
    dev.SetRenderState D3DRENDERSTATE_ALPHABLENDENABLE, 1
    dev.SetRenderState D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA
    dev.SetRenderState D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA
    Q 2, 2, 30, 22, 0, 0, 1, 1, &HFFFFFFFF
    dev.SetTextureStageState 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE
    dev.SetTextureStageState 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE
    Q 34, 2, 62, 22, 0, 0, 1, 1, &H80FFFFFF
    dev.SetRenderState D3DRENDERSTATE_ALPHABLENDENABLE, 0
    dev.SetTextureStageState 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1
    dev.SetRenderState D3DRENDERSTATE_ALPHATESTENABLE, 1
    dev.SetRenderState D3DRENDERSTATE_ALPHAREF, &H80
    dev.SetRenderState D3DRENDERSTATE_ALPHAFUNC, D3DCMP_GREATEREQUAL
    Q 2, 26, 30, 46, 0, 0, 1, 1, &HFFFFFF
    dev.SetRenderState D3DRENDERSTATE_ALPHATESTENABLE, 0
    dev.SetTextureStageState 0, D3DTSS_COLOROP, D3DTOP_BLENDTEXTUREALPHA
    dev.SetTextureStageState 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE
    Q 34, 26, 62, 46, 0, 0, 1, 1, &HFF00
    dev.EndScene
    Dump "alpha"
    ' 5 two stages: the checker modulated, then the gradient added; the texture factor
    dev.SetTextureStageState 0, D3DTSS_COLOROP, D3DTOP_MODULATE
    dev.SetTextureStageState 0, D3DTSS_COLORARG2, D3DTA_CURRENT
    dev.SetTexture 0, t1
    dev.SetTexture 1, t2
    dev.SetTextureStageState 1, D3DTSS_COLOROP, D3DTOP_ADD
    dev.SetTextureStageState 1, D3DTSS_COLORARG1, D3DTA_TEXTURE
    dev.SetTextureStageState 1, D3DTSS_COLORARG2, D3DTA_CURRENT
    Cls1 0
    dev.BeginScene
    Dim v(0 To 3) As D3DTLVERTEX, vv(0 To 3) As TLV2
    vv(0).sx = 2: vv(0).sy = 2: vv(1).sx = 30: vv(1).sy = 2: vv(2).sx = 2: vv(2).sy = 22: vv(3).sx = 30: vv(3).sy = 22
    For x = 0 To 3
        vv(x).sz = 0.5: vv(x).rhw = 1: vv(x).color = &H808080
        vv(x).tu = IIf(x Mod 2 = 1, 1, 0): vv(x).tv = IIf(x >= 2, 1, 0)
        vv(x).tu2 = vv(x).tu * 0.5: vv(x).tv2 = vv(x).tv * 0.5
    Next
    dev.DrawPrimitive D3DPT_TRIANGLESTRIP, D3DFVF_XYZRHW Or D3DFVF_DIFFUSE Or D3DFVF_TEX2, vv(0), 4, D3DDP_DEFAULT
    L "two stages " & E()
    dev.SetTextureStageState 1, D3DTSS_COLOROP, D3DTOP_DISABLE
    dev.SetTexture 1, Nothing
    dev.SetRenderState D3DRENDERSTATE_TEXTUREFACTOR, &HFF4080FF
    dev.SetTextureStageState 0, D3DTSS_COLORARG2, D3DTA_TFACTOR
    Q 34, 2, 62, 22, 0, 0, 1, 1, &HFFFFFF
    dev.SetTextureStageState 0, D3DTSS_COLORARG2, D3DTA_CURRENT
    dev.EndScene
    Dump "stages factor"
    ' 6 perspective: an untransformed quad seen at an angle
    Dim mv As D3DMATRIX, mp As D3DMATRIX, mw As D3DMATRIX, lv(0 To 3) As D3DLVERTEX
    dx.IdentityMatrix mw
    dx.RotateXMatrix mw, 1
    dx.IdentityMatrix mv
    mv.rc43 = 2.5
    dx.ProjectionMatrix mp, 0.5, 10, 1.2
    dev.SetTransform D3DTRANSFORMSTATE_WORLD, mw
    dev.SetTransform D3DTRANSFORMSTATE_VIEW, mv
    dev.SetTransform D3DTRANSFORMSTATE_PROJECTION, mp
    dev.SetRenderState D3DRENDERSTATE_LIGHTING, 0
    dx.CreateD3DLVertex -1, -1, 0, &HFFFFFF, 0, 0, 2, lv(0)
    dx.CreateD3DLVertex 1, -1, 0, &HFFFFFF, 0, 2, 2, lv(1)
    dx.CreateD3DLVertex -1, 1, 0, &HFFFFFF, 0, 0, 0, lv(2)
    dx.CreateD3DLVertex 1, 1, 0, &HFFFFFF, 0, 2, 0, lv(3)
    Cls1 &H202020
    dev.BeginScene
    dev.DrawPrimitive D3DPT_TRIANGLESTRIP, D3DFVF_LVERTEX, lv(0), 4, D3DDP_DEFAULT
    dev.EndScene
    Dump "perspective"
    dev.SetRenderState D3DRENDERSTATE_TEXTUREPERSPECTIVE, 0
    Cls1 &H202020
    dev.BeginScene
    dev.DrawPrimitive D3DPT_TRIANGLESTRIP, D3DFVF_LVERTEX, lv(0), 4, D3DDP_DEFAULT
    dev.EndScene
    Dump "affine"
    L "end"
    Close #fo
End Sub
