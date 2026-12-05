Attribute VB_Name = "M"
' Phase 20.1 oracle rd23: how the RGB device addresses texels: a 256x256 texture whose texel (x, y) is RGB(x, y, 0),
' point sampled with SELECTARG1, so that each pixel tells the texel it took (64x48)
Dim dx As New DirectX7
Dim dd As DirectDraw7, s As DirectDrawSurface7, d3d As Direct3D7, dev As Direct3DDevice7, t As DirectDrawSurface7
Dim fo As Integer
Sub L(x As String)
    Print #fo, x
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
Sub Cls1(c As Long)
    Dim rc(0) As D3DRECT
    rc(0).x1 = 0: rc(0).y1 = 0: rc(0).x2 = 64: rc(0).y2 = 48
    dev.Clear 1, rc(), D3DCLEAR_TARGET, c, 1, 0
End Sub
Sub Q(x0 As Single, y0 As Single, x1 As Single, y1 As Single, x2 As Single, x3 As Single, w0 As Single, w1 As Single, u0 As Single, v0 As Single, u1 As Single, v1 As Single)
    ' a quad: top x0..x1 at y0 with rhw w0, bottom x2..x3 at y1 with rhw w1
    Dim v(0 To 3) As D3DTLVERTEX
    dx.CreateD3DTLVertex x0, y0, 0.5, w0, &HFFFFFF, 0, u0, v0, v(0)
    dx.CreateD3DTLVertex x1, y0, 0.5, w0, &HFFFFFF, 0, u1, v0, v(1)
    dx.CreateD3DTLVertex x2, y1, 0.5, w1, &HFFFFFF, 0, u0, v1, v(2)
    dx.CreateD3DTLVertex x3, y1, 0.5, w1, &HFFFFFF, 0, u1, v1, v(3)
    dev.DrawPrimitive D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v(0), 4, D3DDP_DEFAULT
End Sub
Sub Tri(x0 As Single, y0 As Single, w0 As Single, u0 As Single, v0 As Single, x1 As Single, y1 As Single, w1 As Single, u1 As Single, v1 As Single, x2 As Single, y2 As Single, w2 As Single, u2 As Single, v2 As Single)
    Dim v(0 To 2) As D3DTLVERTEX
    dx.CreateD3DTLVertex x0, y0, 0.5, w0, &HFFFFFF, 0, u0, v0, v(0)
    dx.CreateD3DTLVertex x1, y1, 0.5, w1, &HFFFFFF, 0, u1, v1, v(1)
    dx.CreateD3DTLVertex x2, y2, 0.5, w2, &HFFFFFF, 0, u2, v2, v(2)
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
End Sub
Sub Both(nm As String)
    ' every case twice: perspective on (the default), then off
    Dim p As Long
    For p = 1 To 0 Step -1
        dev.SetRenderState D3DRENDERSTATE_TEXTUREPERSPECTIVE, p
        Cls1 &H0
        dev.BeginScene
        Select Case nm
        Case "full"
            Q 0, 0, 64, 48, 0, 64, 1, 1, 0, 0, 1, 1
        Case "half rhw"
            Q 0, 0, 64, 48, 0, 64, 0.5, 0.5, 0, 0, 1, 1
        Case "offset"
            Q 0.3, 0.6, 63.7, 47.2, 0.3, 63.7, 1, 1, 0.1, 0.05, 0.9, 0.95
        Case "trapezoid"
            Q 20, 0, 44, 48, 0, 64, 0.25, 1, 0, 0, 1, 1
        Case "tri"
            Tri 3, 2, 1, 0.1, 0.2, 61, 9, 0.5, 0.95, 0.1, 17, 46, 0.2, 0.3, 0.9
        Case "small"
            Q 2, 2, 10, 6, 2, 10, 1, 1, 0, 0, 1, 1
            Q 20, 3, 60, 7, 20, 60, 1, 1, 0.5, 0.5, 0.5078125, 0.5078125
            Q 2, 10, 62, 46, 2, 62, 1, 1, 0, 0, 0.234375, 0.140625
        End Select
        dev.EndScene
        Dump nm & IIf(p = 1, " persp", " affine")
    Next
End Sub
Sub Main()
    Dim d As DDSURFACEDESC2, r As RECT, x As Long, y As Long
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
    Dim td As DDSURFACEDESC2
    td.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT Or DDSD_PIXELFORMAT
    td.ddsCaps.lCaps = DDSCAPS_TEXTURE Or DDSCAPS_SYSTEMMEMORY
    td.lWidth = 256: td.lHeight = 256
    td.ddpfPixelFormat.lSize = 32
    td.ddpfPixelFormat.lFlags = DDPF_RGB
    td.ddpfPixelFormat.lRGBBitCount = 32
    td.ddpfPixelFormat.lRBitMask = &HFF0000: td.ddpfPixelFormat.lGBitMask = &HFF00&: td.ddpfPixelFormat.lBBitMask = &HFF&
    Set t = dd.CreateSurface(td)
    L "tex " & E()
    t.Lock r, td, DDLOCK_WAIT, 0
    For y = 0 To 255
        For x = 0 To 255
            t.SetLockedPixel x, y, x * &H10000 + y * &H100&
        Next
    Next
    t.Unlock r
    dev.SetTexture 0, t
    dev.SetTextureStageState 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1
    L "set " & E()
    Both "full"
    Both "half rhw"
    Both "offset"
    Both "trapezoid"
    Both "tri"
    Both "small"
    L "end"
    Close #fo
End Sub
