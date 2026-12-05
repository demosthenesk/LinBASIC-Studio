Attribute VB_Name = "M"
Dim dx As New DirectX7
Dim rm As Direct3DRM3
Dim dd As DirectDraw4, s As DirectDrawSurface4, dev As Direct3DRMDevice3, vp As Direct3DRMViewport2
Dim scene As Direct3DRMFrame3, cam As Direct3DRMFrame3, obj As Direct3DRMFrame3
Sub L(t As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, t
    Close #f
End Sub
Function Px(x As Long, y As Long) As String
    Dim r As RECT, d As DDSURFACEDESC2
    s.Lock r, d, DDLOCK_WAIT, 0
    Px = Right("00000" & Hex(s.GetLockedPixel(x, y) And &HFFFFFF), 6)
    s.Unlock r
End Function
Function Quad(r As Single, g As Single, b As Single) As Direct3DRMMeshBuilder3
    Dim mb As Direct3DRMMeshBuilder3, fc As Direct3DRMFace2
    Set mb = rm.CreateMeshBuilder()
    Set fc = mb.CreateFace
    fc.AddVertex -0.4, -0.3, 0
    fc.AddVertex -0.4, 0.3, 0
    fc.AddVertex 0.4, 0.3, 0
    fc.AddVertex 0.4, -0.3, 0
    fc.SetColorRGB r, g, b
    Set Quad = mb
End Function
Function Show(mb As Direct3DRMMeshBuilder3, amb As Single, kind As Long) As String
    Set scene = rm.CreateFrame(Nothing)
    Set cam = rm.CreateFrame(scene)
    cam.SetPosition Nothing, 0, 0, -1
    Set vp = Nothing
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 32, 24)
    Set obj = rm.CreateFrame(scene)
    obj.AddVisual mb
    If kind = 0 Then
        scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, amb, amb, amb)
    Else
        Dim lf As Direct3DRMFrame3
        Set lf = rm.CreateFrame(scene)
        lf.AddLight rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, amb, amb, amb)
    End If
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    dev.Update
    Show = Px(16, 12)
End Function
Sub Main()
    Dim d As DDSURFACEDESC2, i As Long, j As Long, a As Single, c As Single, ln As String
    On Error Resume Next
    Kill App.Path & "\out.txt"
    On Error GoTo 0
    Set rm = dx.Direct3DRMCreate()
    Set dd = dx.DirectDraw4Create("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 32: d.lHeight = 24
    Set s = dd.CreateSurface(d)
    Set dev = rm.CreateDeviceFromSurface("IID_IDirect3DRGBDevice", dd, s, 0)
    For j = 0 To 1
        For i = 0 To 8
            a = Choose(i + 1, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9)
            ln = IIf(j = 0, "amb ", "dir ") & Replace(Format(a, "0.0"), ",", ".") & ":"
            ln = ln & " " & Show(Quad(1, 0.5, 0.25), a, j)
            ln = ln & " " & Show(Quad(0.75, 0.1, 0.3), a, j)
            ln = ln & " " & Show(Quad(0.6, 0.9, 0.05), a, j)
            ln = ln & " " & Show(Quad(0.33, 0.66, 0.99), a, j)
            L ln
        Next
    Next
    L "done"
End Sub
