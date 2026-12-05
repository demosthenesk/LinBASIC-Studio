Attribute VB_Name = "M"
' Phase 19.2: our own .x files (text and binary, mkx.py) through Direct3DRM: builders, frames, an animation set,
' a textured render (VB6 oracle with d3drm.dll of DirectX 7)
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
Function V3(v As D3DVECTOR) As String
    V3 = F3(v.x) & " " & F3(v.y) & " " & F3(v.z)
End Function
Sub Builder(fname As String)
    Dim mb As Direct3DRMMeshBuilder3, i As Long, v As D3DVECTOR, n As D3DVECTOR, u As Single, w As Single
    Dim mt As Direct3DRMMaterial2, r As Single, g As Single, b As Single
    Set mb = rm.CreateMeshBuilder
    mb.LoadFromFile fname, 0, 0, Nothing, Nothing
    L fname & " name=" & mb.GetName & " v=" & mb.GetVertexCount & " f=" & mb.GetFaceCount & " n=" & mb.GetNormalCount & " fd=" & mb.GetFaceDataSize
    For i = 0 To mb.GetFaceCount - 1
        With mb.GetFace(i)
            .GetVertex 0, v, n
            Set mt = .GetMaterial
            L " face" & i & " color=" & Hex(.GetColor) & " v0=" & V3(v) & " n0=" & V3(n) & " nomat=" & (mt Is Nothing)
            If Not mt Is Nothing Then
                mt.GetSpecular r, g, b
                L "  power=" & F3(mt.GetPower) & " spec=" & F3(r) & " " & F3(g) & " " & F3(b)
                mt.GetEmissive r, g, b
                L "  emissive=" & F3(r) & " " & F3(g) & " " & F3(b) & " name=" & mt.GetName
            End If
        End With
    Next
    For i = 0 To 7 Step 3
        mb.GetTextureCoordinates i, u, w
        L " uv" & i & "=" & F3(u) & " " & F3(w)
    Next
End Sub
Sub Main()
    Dim sc As Direct3DRMFrame3, ch As Direct3DRMFrameArray, f As Direct3DRMFrame3, v As D3DVECTOR, i As Long
    On Error Resume Next
    Kill App.Path & "\out.txt"
    On Error GoTo 0
    ChDir App.Path
    Set rm = dx.Direct3DRMCreate()
    Builder "cube.x"
    Builder "cubeb.x"
    Set sc = rm.CreateFrame(Nothing)
    sc.LoadFromFile "cube.x", 0, 0, Nothing, Nothing
    Set ch = sc.GetChildren
    L "frame children=" & ch.GetSize & " scene visuals=" & sc.GetVisualCount
    For i = 0 To ch.GetSize - 1
        Set f = ch.GetElement(i)
        f.GetPosition Nothing, v
        L " child " & f.GetName & " pos=" & V3(v) & " visuals=" & f.GetVisualCount & " kids=" & f.GetChildren.GetSize
        If f.GetChildren.GetSize > 0 Then
            f.GetChildren.GetElement(0).GetPosition Nothing, v
            L "  grandchild " & f.GetChildren.GetElement(0).GetName & " pos=" & V3(v)
        End If
    Next
    Dim aset As Direct3DRMAnimationSet2
    Set aset = rm.CreateAnimationSet
    aset.LoadFromFile "cube.x", 0, 0, Nothing, Nothing, sc
    L "animations=" & aset.GetAnimations.GetSize & " opts=" & aset.GetAnimations.GetElement(0).GetOptions & " frame=" & aset.GetAnimations.GetElement(0).GetFrame.GetName
    aset.SetTime 5
    Set f = ch.GetElement(0)
    f.GetPosition Nothing, v: L "t5 box pos=" & V3(v)
    aset.SetTime 15
    f.GetPosition Nothing, v: L "t15 box pos=" & V3(v)
    ' a render of the builder of the text file
    Dim dd As DirectDraw4, s As DirectDrawSurface4, d As DDSURFACEDESC2, dev As Direct3DRMDevice3, vp As Direct3DRMViewport2
    Dim cam As Direct3DRMFrame3, obj As Direct3DRMFrame3, lf As Direct3DRMFrame3, mb As Direct3DRMMeshBuilder3
    Set dd = dx.DirectDraw4Create("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 48: d.lHeight = 36
    Set s = dd.CreateSurface(d)
    Set dev = rm.CreateDeviceFromSurface("IID_IDirect3DRGBDevice", dd, s, 0)
    dev.SetQuality D3DRMRENDER_GOURAUD
    Set sc = rm.CreateFrame(Nothing)
    Set cam = rm.CreateFrame(sc)
    cam.SetPosition Nothing, 0, 0, -4
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 48, 36)
    Set obj = rm.CreateFrame(sc)
    Set mb = rm.CreateMeshBuilder
    mb.LoadFromFile "cube.x", 0, 0, Nothing, Nothing
    obj.AddVisual mb
    obj.AddRotation D3DRMCOMBINE_REPLACE, 0.3, 1, 0, 0.5
    sc.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 0.3, 0.3, 0.3)
    Set lf = rm.CreateFrame(sc)
    lf.AddLight rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, 0.8, 0.8, 0.8)
    lf.SetOrientation Nothing, 0.3, -0.4, 1, 0, 1, 0
    sc.SetSceneBackgroundRGB 0, 0, 0.25
    vp.Clear D3DRMCLEAR_ALL
    vp.Render sc
    dev.Update
    Dim x As Long, y As Long, ln As String, rr As RECT
    s.Lock rr, d, DDLOCK_WAIT, 0
    For y = 0 To 35 Step 3
        ln = ""
        For x = 0 To 47 Step 3
            ln = ln & Right("00000" & Hex(s.GetLockedPixel(x, y) And &HFFFFFF), 6) & " "
        Next
        L ln
    Next
    s.Unlock rr
    L "done"
End Sub
