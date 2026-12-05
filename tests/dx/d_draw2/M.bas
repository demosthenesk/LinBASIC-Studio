Attribute VB_Name = "M"
Option Explicit
Public dx As New DirectX7
Public dd As DirectDraw7
Dim f As Integer

Sub L(s As String)
    Print #f, s
End Sub

Function E() As String
    E = Err.Number & " (" & Hex(Err.Number) & ") " & Replace(Err.Description, vbLf, "|") & " src=" & Err.Source
    Err.Clear
End Function

Function Caps(w As Long, h As Long, c As Long) As String
    Dim d As DDSURFACEDESC2, s As DirectDrawSurface7
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = c
    d.lWidth = w: d.lHeight = h
    Set s = dd.CreateSurface(d)
    If Err.Number Then Caps = "create " & E(): Exit Function
    Dim q As DDSURFACEDESC2
    s.GetSurfaceDesc q
    Caps = "flags=" & Hex(q.lFlags) & " caps=" & Hex(q.ddsCaps.lCaps) & " pitch=" & q.lPitch & " " & E()
End Function

Sub Main()
    Dim v As Single, c As Long, s As DirectDrawSurface7, d As DDSURFACEDESC2
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    L "tn " & TypeName(dx) & " " & E()
    Set dd = dx.DirectDrawCreate("")
    L "tn dd " & TypeName(dd) & " is " & (TypeOf dd Is DirectDraw7) & " " & E()
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    L "plain " & Caps(10, 6, DDSCAPS_OFFSCREENPLAIN)
    L "plain2 " & Caps(10, 6, DDSCAPS_OFFSCREENPLAIN)
    L "sys " & Caps(10, 6, DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY)
    L "zero " & Caps(10, 6, 0)
    L "tex " & Caps(10, 6, DDSCAPS_TEXTURE)
    L "big " & Caps(3000, 3000, DDSCAPS_OFFSCREENPLAIN)
    L "w5 " & Caps(5, 5, DDSCAPS_OFFSCREENPLAIN)
    L "w3 " & Caps(3, 5, DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY)
    L "w1 " & Caps(1, 1, DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY)
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN
    d.lWidth = -5: d.lHeight = 5
    Set s = dd.CreateSurface(d)
    L "neg " & E()
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH
    d.lWidth = 5: d.lHeight = 5
    Set s = dd.CreateSurface(d)
    L "noheight " & E()
    d.lFlags = DDSD_WIDTH Or DDSD_HEIGHT
    Set s = dd.CreateSurface(d)
    L "nocaps " & E()
    Dim r As RECT, s2 As DirectDrawSurface7, rs As RECT
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN
    Set s = dd.CreateSurface(d)
    Set s2 = dd.CreateSurface(d)
    r.Left = 3: r.Top = 3: r.Right = 2: r.Bottom = 4
    c = s.BltColorFill(r, 0)
    L "fill inverted " & c & " " & E()
    r.Left = 0: r.Top = 0: r.Right = 9: r.Bottom = 4
    c = s.BltColorFill(r, 0)
    L "fill outside " & c & " " & E()
    rs.Right = 5: rs.Bottom = 5
    c = s.BltFast(0, 0, Nothing, rs, 0)
    L "bltfast nothing " & c & " " & E()
    c = s.BltFast(0, 0, s, rs, 0)
    L "bltfast self " & c & " " & E()
    c = s.Blt(rs, Nothing, rs, 0)
    L "blt nothing " & c & " " & E()
    rs.Right = 0
    c = s.BltFast(0, 0, s2, rs, 0)
    L "bltfast emptysrc " & c & " " & E()
    rs.Left = 3: rs.Right = 1
    c = s.BltFast(0, 0, s2, rs, 0)
    L "bltfast invsrc " & c & " " & E()
    rs.Left = 0: rs.Top = 0: rs.Right = 5: rs.Bottom = 5
    c = s.Blt(rs, s2, rs, DDBLT_COLORFILL)
    L "blt colorfill flag " & c & " " & E()
    s.Flip Nothing, 0
    L "flip " & E()
    Dim pe(0 To 255) As PALETTEENTRY, pal As DirectDrawPalette
    pe(1).red = 255: pe(1).flags = 0
    Set pal = dd.CreatePalette(DDPCAPS_8BIT Or DDPCAPS_ALLOW256, pe())
    L "pal " & E()
    Dim pe2(0 To 255) As PALETTEENTRY
    pal.GetEntries 0, 256, pe2()
    L "pal get " & pe2(1).red & " " & E()
    s.SetPalette pal
    L "setpal 32bit " & E()
    Dim de As DirectDrawEnum
    Set de = dx.GetDDEnum
    L "enum0 " & de.GetName(0) & " " & E()
    L "enum2 " & de.GetName(2) & " " & E()
    Dim en As DirectDrawEnumModes, dm As DDSURFACEDESC2
    dm.lFlags = DDSD_WIDTH Or DDSD_HEIGHT
    dm.lWidth = 640: dm.lHeight = 480
    Set en = dd.GetDisplayModesEnum(0, dm)
    en.GetItem 0, dm
    L "item0 " & E()
    Close #f
End Sub
