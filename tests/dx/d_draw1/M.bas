Attribute VB_Name = "M"
Option Explicit
Public dx As New DirectX7
Public dd As DirectDraw7
Dim f As Integer

Sub L(s As String)
    Print #f, s
End Sub

Function SD(q As DDSURFACEDESC2) As String
    SD = "flags=" & Hex(q.lFlags) & " w=" & q.lWidth & " h=" & q.lHeight & " pitch=" & q.lPitch & _
      " bb=" & q.lBackBufferCount & " caps=" & Hex(q.ddsCaps.lCaps) & "/" & Hex(q.ddsCaps.lCaps2) & " bpp=" & q.ddpfPixelFormat.lRGBBitCount & _
      " pf=" & Hex(q.ddpfPixelFormat.lFlags) & " r=" & Hex(q.ddpfPixelFormat.lRBitMask) & _
      " g=" & Hex(q.ddpfPixelFormat.lGBitMask) & " b=" & Hex(q.ddpfPixelFormat.lBBitMask) & " a=" & Hex(q.ddpfPixelFormat.lRGBAlphaBitMask) & _
      " ck=" & Hex(q.ddckCKSrcBlt.low) & "," & Hex(q.ddckCKSrcBlt.high) & " rr=" & q.lRefreshRate & " surf=" & (q.lpSurface <> 0)
End Function

Function E() As String
    E = Err.Number & " (" & Hex(Err.Number) & ") " & Replace(Err.Description, vbLf, "|") & " src=" & Err.Source
    Err.Clear
End Function

Function Mk(w As Long, h As Long, caps As Long) As DirectDrawSurface7
    Dim d As DDSURFACEDESC2
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = caps
    d.lWidth = w: d.lHeight = h
    Set Mk = dd.CreateSurface(d)
End Function

Function Px(s As DirectDrawSurface7, x As Long, y As Long) As String
    Dim r As RECT, d As DDSURFACEDESC2
    s.Lock r, d, DDLOCK_WAIT, 0
    Px = Hex(s.GetLockedPixel(x, y))
    s.Unlock r
End Function

Sub Main()
    Dim d As DDSURFACEDESC2, r As RECT, rs As RECT, s As DirectDrawSurface7, s2 As DirectDrawSurface7, ck As DDCOLORKEY
    Dim i As Long, x As Long, y As Long, t As String
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    L "bpp=" & dx.SystemBpp
    L "typename dx=" & TypeName(dx)
    Set dd = dx.DirectDrawCreate("")
    L "create: " & E() & " typename=" & TypeName(dd)
    Set s = Mk(8, 8, DDSCAPS_OFFSCREENPLAIN)
    L "before coop: " & E()
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    L "coop 0: " & E()
    L "test coop=" & Hex(dd.TestCooperativeLevel) & " " & E()
    dd.GetDisplayMode d
    L "mode " & SD(d) & " " & E()
    L "freq=" & dd.GetMonitorFrequency & " " & E()
    L "vbstatus=" & dd.GetVerticalBlankStatus & " " & E()
    Dim caps As DDSCAPS2
    caps.lCaps = DDSCAPS_VIDEOMEMORY
    L "totalmem=" & dd.GetAvailableTotalMem(caps) & " free=" & dd.GetFreeMem(caps) & " " & E()
    Dim en As DirectDrawEnumModes, d0 As DDSURFACEDESC2
    Dim de As DirectDrawEnum
    Set de = dx.GetDDEnum
    L "ddenum count=" & de.GetCount & " name=" & de.GetName(1) & " desc=" & de.GetDescription(1) & " guid=" & de.GetGuid(1) & " " & E()
    ' surfaces
    Set s = Mk(10, 6, DDSCAPS_OFFSCREENPLAIN)
    s.GetSurfaceDesc d
    L "plain " & SD(d) & " " & E()
    s.GetSurfaceDesc d
    Set s = Mk(10, 6, 0)
    s.GetSurfaceDesc d
    L "caps0 " & SD(d) & " " & E()
    Set s = Mk(10, 6, DDSCAPS_TEXTURE)
    s.GetSurfaceDesc d
    L "texture " & SD(d) & " " & E()
    d.lFlags = DDSD_CAPS
    d.ddsCaps.lCaps = DDSCAPS_PRIMARYSURFACE
    Dim p As DirectDrawSurface7
    Set p = dd.CreateSurface(d)
    p.GetSurfaceDesc d
    L "primary " & SD(d) & " " & E()
    d.lFlags = DDSD_CAPS
    d.ddsCaps.lCaps = DDSCAPS_PRIMARYSURFACE
    Set s2 = dd.CreateSurface(d)
    L "primary2 " & E()
    d.lFlags = DDSD_CAPS Or DDSD_BACKBUFFERCOUNT
    d.ddsCaps.lCaps = DDSCAPS_PRIMARYSURFACE Or DDSCAPS_FLIP Or DDSCAPS_COMPLEX
    d.lBackBufferCount = 1
    Set s2 = dd.CreateSurface(d)
    L "flip in normal " & E()
    p.Flip Nothing, DDFLIP_WAIT
    L "flip primary " & E()
    caps.lCaps = DDSCAPS_BACKBUFFER
    Set s2 = p.GetAttachedSurface(caps)
    L "attached " & E()
    ' 16-bit surface
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT Or DDSD_PIXELFORMAT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 5: d.lHeight = 5
    d.ddpfPixelFormat.lFlags = DDPF_RGB
    d.ddpfPixelFormat.lRGBBitCount = 16
    d.ddpfPixelFormat.lRBitMask = &HF800&: d.ddpfPixelFormat.lGBitMask = &H7E0&: d.ddpfPixelFormat.lBBitMask = &H1F&
    Set s2 = dd.CreateSurface(d)
    s2.GetSurfaceDesc d
    L "16bit " & SD(d) & " " & E()
    rs.Right = 5: rs.Bottom = 5
    s2.BltColorFill rs, &HFFFFFF
    L "16 fill px=" & Px(s2, 1, 1) & " " & E()
    s2.SetForeColor RGB(255, 0, 0)
    s2.DrawLine 0, 2, 5, 2
    L "16 line px=" & Px(s2, 1, 2) & " " & E()
    Set s = Mk(5, 5, DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY)
    s.BltColorFill rs, &H112233
    s.Blt rs, s2, rs, DDBLT_WAIT
    L "blt 16->32 " & E() & " px=" & Px(s, 1, 1)
    i = s.BltFast(0, 0, s2, rs, DDBLTFAST_WAIT)
    L "bltfast 16->32 " & i & " " & E() & " px=" & Px(s, 1, 1)
    ' 8-bit
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT Or DDSD_PIXELFORMAT
    d.ddpfPixelFormat.lFlags = DDPF_RGB Or DDPF_PALETTEINDEXED8
    d.ddpfPixelFormat.lRGBBitCount = 8
    d.ddpfPixelFormat.lRBitMask = 0: d.ddpfPixelFormat.lGBitMask = 0: d.ddpfPixelFormat.lBBitMask = 0
    Set s2 = dd.CreateSurface(d)
    s2.GetSurfaceDesc d
    L "8bit " & SD(d) & " " & E()
    ' errors of blits
    Set s = Mk(20, 20, DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY)
    Set s2 = Mk(10, 10, DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY)
    rs.Left = 0: rs.Top = 0: rs.Right = 10: rs.Bottom = 10
    s.BltColorFill r, &H10203
    L "fill emptyrect " & E() & " px=" & Px(s, 19, 19)
    i = s.BltFast(15, 15, s2, rs, DDBLTFAST_WAIT)
    L "bltfast out " & i & " " & E()
    i = s.BltFast(-1, 0, s2, rs, DDBLTFAST_WAIT)
    L "bltfast neg " & i & " " & E()
    rs.Right = 11
    i = s.BltFast(0, 0, s2, rs, DDBLTFAST_WAIT)
    L "bltfast srcbig " & i & " " & E()
    rs.Right = 10
    r.Left = 15: r.Top = 15: r.Right = 25: r.Bottom = 25
    i = s.Blt(r, s2, rs, DDBLT_WAIT)
    L "blt out " & i & " " & E()
    r.Left = 0: r.Top = 0: r.Right = 20: r.Bottom = 20
    s2.BltColorFill rs, &HFF
    i = s.Blt(r, s2, rs, DDBLT_WAIT)
    L "blt stretch " & i & " " & E() & " px=" & Px(s, 19, 19)
    Dim rz As RECT
    i = s.Blt(rz, s2, rz, DDBLT_WAIT)
    L "blt zero rects " & i & " " & E() & " px=" & Px(s, 1, 1)
    ' color keys
    s.BltColorFill r, &H202020
    s2.BltColorFill rs, &HFF00FF
    rs.Right = 5
    s2.BltColorFill rs, &HFF00&
    rs.Right = 10
    ck.low = &HFF00FF: ck.high = &HFF00FF
    s2.SetColorKey DDCKEY_SRCBLT, ck
    L "setck " & E()
    s2.GetColorKey DDCKEY_SRCBLT, ck
    L "getck " & Hex(ck.low) & "," & Hex(ck.high) & " " & E()
    s2.GetSurfaceDesc d
    L "ckdesc " & SD(d)
    i = s.BltFast(0, 0, s2, rs, DDBLTFAST_SRCCOLORKEY Or DDBLTFAST_WAIT)
    L "bltfast ck " & i & " " & E() & " px=" & Px(s, 1, 1) & " " & Px(s, 7, 1)
    r.Right = 10: r.Bottom = 10
    s.BltColorFill r, &H202020
    i = s.Blt(r, s2, rs, DDBLT_KEYSRC Or DDBLT_WAIT)
    L "blt ck " & i & " " & E() & " px=" & Px(s, 1, 1) & " " & Px(s, 7, 1)
    s.GetColorKey DDCKEY_SRCBLT, ck
    L "getck none " & E()
    ' lock
    Dim dl As DDSURFACEDESC2
    r.Right = 20: r.Bottom = 20
    s.Lock r, dl, DDLOCK_WAIT, 0
    L "lock " & SD(dl) & " " & E()
    s.Lock r, dl, DDLOCK_WAIT, 0
    L "lock2 " & E()
    Dim a() As Byte
    s.GetLockedArray a
    L "arr " & LBound(a, 1) & " " & UBound(a, 1) & " " & LBound(a, 2) & " " & UBound(a, 2) & " " & E() & " a(4,0)=" & a(4, 0) & " a(0,1)=" & a(0, 1)
    a(0, 0) = &H11: a(1, 0) = &H22: a(2, 0) = &H33
    s.SetLockedPixel 3, 3, &HABCDEF
    L "setpx " & Hex(s.GetLockedPixel(3, 3)) & " " & Hex(s.GetLockedPixel(0, 0)) & " " & E()
    s.Unlock r
    L "unlock " & E()
    s.Unlock r
    L "unlock2 " & E()
    L "px nolock=" & Hex(s.GetLockedPixel(0, 0)) & " " & E()
    L "after unlock a(0,0)=" & a(0, 0) & " " & E()
    rs.Left = 2: rs.Top = 2: rs.Right = 6: rs.Bottom = 6
    s.Lock rs, dl, DDLOCK_WAIT, 0
    L "lock sub " & SD(dl) & " px(0,0)=" & Hex(s.GetLockedPixel(0, 0)) & " px(3,3)=" & Hex(s.GetLockedPixel(3, 3)) & " " & E()
    s.GetLockedArray a
    L "arr sub " & UBound(a, 1) & " " & UBound(a, 2) & " " & E()
    s.Unlock rs
    ' GDI drawing
    Set s = Mk(40, 40, DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY)
    r.Left = 0: r.Top = 0: r.Right = 40: r.Bottom = 40
    s.BltColorFill r, 0
    s.SetForeColor &HFF&
    s.DrawLine 1, 1, 10, 1
    L "line " & Px(s, 1, 1) & " " & Px(s, 9, 1) & " " & Px(s, 10, 1)
    s.DrawBox 2, 3, 8, 9
    L "box " & Px(s, 2, 3) & " " & Px(s, 7, 8) & " " & Px(s, 8, 9) & " " & Px(s, 4, 5) & " " & Px(s, 7, 3)
    s.SetFillColor &HFF00&
    s.SetFillStyle 0
    s.DrawBox 12, 3, 18, 9
    L "fillbox " & Px(s, 12, 3) & " " & Px(s, 14, 5) & " " & Px(s, 17, 8)
    s.DrawCircle 30, 30, 5
    L "circle " & Px(s, 30, 25) & " " & Px(s, 30, 30) & " " & Px(s, 25, 30) & " " & Px(s, 35, 30) & " " & Px(s, 30, 35)
    s.SetFillStyle 1
    s.SetDrawWidth 3
    s.DrawLine 1, 20, 10, 20
    L "wide " & Px(s, 1, 19) & " " & Px(s, 1, 21) & " " & Px(s, 1, 22)
    s.SetDrawWidth 1
    s.SetDrawStyle 2
    s.DrawLine 1, 25, 20, 25
    t = ""
    For x = 1 To 20: t = t & IIf(Px(s, x, 25) = "FF", "#", "."): Next
    L "dot " & t
    s.SetDrawStyle 0
    s.DrawRoundedBox 0, 30, 10, 39, 3, 3
    L "round " & E()
    s.DrawEllipse 20, 10, 30, 16
    L "ellipse " & Px(s, 25, 10) & " " & Px(s, 20, 13) & " " & E()
    s.SetFontTransparency False
    s.SetFontBackColor &HFF0000
    s.DrawText 0, 0, "A", False
    L "text " & Px(s, 0, 0) & " " & E()
    i = s.GetDC
    L "dc " & (i <> 0) & " " & E()
    s.ReleaseDC i
    L "rdc " & E()
    L "fore=" & Hex(s.GetForeColor) & " fill=" & Hex(s.GetFillColor) & " fs=" & s.GetFillStyle & " dw=" & s.GetDrawWidth & " ds=" & s.GetDrawStyle & " ft=" & s.GetFontTransparency & " fb=" & Hex(s.GetFontBackColor) & " " & E()
    ' misc
    L "lost=" & s.IsLost & " " & E()
    s.Restore
    L "restore " & E()
    Dim pf As DDPIXELFORMAT
    s.GetPixelFormat pf
    L "pf " & Hex(pf.lFlags) & " " & pf.lRGBBitCount & " " & E()
    Dim sc As DDSCAPS2
    s.GetCaps sc
    L "caps " & Hex(sc.lCaps) & " " & E()
    Dim cl As DirectDrawClipper
    Set cl = s.GetClipper
    L "getclipper " & (cl Is Nothing) & " " & E()
    Set cl = dd.CreateClipper(0)
    L "clip hwnd=" & cl.GetHWnd & " " & E()
    s.SetClipper cl
    L "setclipper offscreen " & E()
    Dim pal As DirectDrawPalette
    Set pal = s.GetPalette
    L "getpalette " & E()
    ' tick
    Dim t1 As Long
    t1 = dx.TickCount
    L "tick>0 " & (t1 > 0) & " " & E()
    dd.WaitForVerticalBlank DDWAITVB_BLOCKBEGIN, 0
    L "waitvb " & E()
    dd.SetDisplayMode 640, 480, 16, 0, 0
    L "setmode normal " & E()
    dd.RestoreDisplayMode
    L "restoremode " & E()
    dd.FlipToGDISurface
    L "fliptogdi " & E()
    Set s = dd.CreateSurfaceFromFile(App.Path & "\nofile.bmp", d)
    L "fromfile missing " & E()
    d.lFlags = 0
    Set s = dd.CreateSurfaceFromFile(App.Path & "\t.bmp", d)
    s.GetSurfaceDesc d
    L "fromfile " & SD(d) & " " & E() & " px=" & Px(s, 0, 0) & " " & Px(s, 3, 1)
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 8: d.lHeight = 6
    Set s = dd.CreateSurfaceFromFile(App.Path & "\t.bmp", d)
    s.GetSurfaceDesc d
    L "fromfile scaled " & SD(d) & " " & E() & " px=" & Px(s, 0, 0) & " " & Px(s, 7, 5)
    Close #f
End Sub
