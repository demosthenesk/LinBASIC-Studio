Attribute VB_Name = "M"
' Phase 19.4: Pick, Tick, Move, interpolators (VB6 oracle)
Dim dx As New DirectX7
Dim rm As Direct3DRM3
Sub L(t As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, t
    Close #f
End Sub
Function F3(v As Single) As String
    F3 = Replace(Format(v, "0.000"), ",", ".")
End Function
Function Box(s As Single) As Direct3DRMMeshBuilder3
    Dim mb As Direct3DRMMeshBuilder3, fc As Direct3DRMFace2
    Set mb = rm.CreateMeshBuilder
    Set fc = mb.CreateFace: fc.AddVertex -s, -s, -s: fc.AddVertex -s, s, -s: fc.AddVertex s, s, -s: fc.AddVertex s, -s, -s
    Set fc = mb.CreateFace: fc.AddVertex s, -s, s: fc.AddVertex s, s, s: fc.AddVertex -s, s, s: fc.AddVertex -s, -s, s
    Set fc = mb.CreateFace: fc.AddVertex -s, -s, s: fc.AddVertex -s, s, s: fc.AddVertex -s, s, -s: fc.AddVertex -s, -s, -s
    Set fc = mb.CreateFace: fc.AddVertex s, -s, -s: fc.AddVertex s, s, -s: fc.AddVertex s, s, s: fc.AddVertex s, -s, s
    Set Box = mb
End Function
Sub Main()
    Dim dd As DirectDraw4, s As DirectDrawSurface4, d As DDSURFACEDESC2, dev As Direct3DRMDevice3, vp As Direct3DRMViewport2
    Dim sc As Direct3DRMFrame3, cam As Direct3DRMFrame3, a As Direct3DRMFrame3, b As Direct3DRMFrame3, c As Direct3DRMFrame3
    Dim pa As Direct3DRMPickArray, pd As D3DRMPICKDESC, i As Long, j As Long, mba As Direct3DRMMeshBuilder3, mbb As Direct3DRMMeshBuilder3
    Dim fa As Direct3DRMFrameArray, ln As String
    On Error Resume Next
    Kill App.Path & "\out.txt"
    On Error GoTo 0
    Set rm = dx.Direct3DRMCreate()
    Set dd = dx.DirectDraw4Create("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 64: d.lHeight = 48
    Set s = dd.CreateSurface(d)
    Set dev = rm.CreateDeviceFromSurface("IID_IDirect3DRGBDevice", dd, s, 0)
    Set sc = rm.CreateFrame(Nothing): sc.SetName "scene"
    Set cam = rm.CreateFrame(sc): cam.SetName "camera"
    cam.SetPosition Nothing, 0, 0, -5
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 64, 48)
    Set a = rm.CreateFrame(sc): a.SetName "a"
    Set b = rm.CreateFrame(a): b.SetName "b"
    Set c = rm.CreateFrame(sc): c.SetName "c"
    Set mba = Box(0.5): mba.SetName "boxA"
    Set mbb = Box(0.3): mbb.SetName "boxB"
    a.AddVisual mba
    b.AddVisual mbb
    b.SetPosition Nothing, 0.6, 0.3, -1
    c.AddVisual mba
    c.SetPosition Nothing, -1.2, 0, 1
    vp.Clear D3DRMCLEAR_ALL
    vp.Render sc
    For i = 0 To 4
        Dim px As Long, py As Long
        px = Choose(i + 1, 32, 37, 20, 2, 26): py = Choose(i + 1, 24, 21, 24, 2, 27)
        Set pa = vp.Pick(px, py)
        ln = "pick " & px & "," & py & " n=" & pa.GetSize
        For j = 0 To pa.GetSize - 1
            Dim vis As Direct3DRMVisual
            Set vis = pa.GetPickVisual(j, pd)
            Set fa = pa.GetPickFrame(j, pd)
            ln = ln & " [" & vis.GetName & " face=" & pd.lFaceIdx & " grp=" & pd.lGroupIdx & " pos=" & F3(pd.vPosition.x) & "," & F3(pd.vPosition.y) & "," & F3(pd.vPosition.z) & " frames=" & fa.GetSize
            Dim k As Long
            For k = 0 To fa.GetSize - 1
                ln = ln & " " & fa.GetElement(k).GetName
            Next
            ln = ln & "]"
        Next
        L ln
    Next
    ' motion through Tick and Move
    Dim v As D3DVECTOR
    a.SetVelocity Nothing, 1, 0, 0, 0
    rm.Tick 0.5
    a.GetPosition Nothing, v: L "after tick 0.5 x=" & F3(v.x)
    sc.Move 2
    a.GetPosition Nothing, v: L "after move 2 x=" & F3(v.x)
    ' light interpolator
    Dim li As Direct3DRMLightInterpolator, lt As Direct3DRMLight, ip As Direct3DRMInterpolator
    Set lt = rm.CreateLightRGB(D3DRMLIGHT_POINT, 1, 1, 1)
    Set li = rm.CreateInterpolatorLight
    li.SetIndex 0: li.SetColorRGB 1, 0, 0: li.SetRange 10
    li.SetIndex 10: li.SetColorRGB 0, 0, 1: li.SetRange 20
    li.AttachObject lt
    L "index=" & F3(li.GetIndex) & " attached=" & li.GetAttachedObjects.GetSize
    li.Interpolate 2.5, Nothing, D3DRMINTERPOLATION_LINEAR
    L "interp 2.5 color=" & Hex(lt.GetColor) & " range=" & F3(lt.GetRange)
    li.Interpolate 2.5, Nothing, D3DRMINTERPOLATION_NEAREST
    L "nearest 2.5 color=" & Hex(lt.GetColor) & " range=" & F3(lt.GetRange)
    L "done"
End Sub
