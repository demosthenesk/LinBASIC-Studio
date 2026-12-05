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
Function Quad(r As Single, g As Single, b As Single, tex As Direct3DRMTexture3) As Direct3DRMMeshBuilder3
    Dim mb As Direct3DRMMeshBuilder3, fc As Direct3DRMFace2
    Set mb = rm.CreateMeshBuilder()
    Set fc = mb.CreateFace
    fc.AddVertex -0.4, -0.3, 0
    fc.AddVertex -0.4, 0.3, 0
    fc.AddVertex 0.4, 0.3, 0
    fc.AddVertex 0.4, -0.3, 0
    fc.SetTextureCoordinates 0, 0, 1
    fc.SetTextureCoordinates 1, 0, 0
    fc.SetTextureCoordinates 2, 1, 0
    fc.SetTextureCoordinates 3, 1, 1
    fc.SetColorRGB r, g, b
    If Not tex Is Nothing Then fc.SetTexture tex
    Set Quad = mb
End Function
Sub Show(nm As String, mb As Direct3DRMMeshBuilder3, amb As Single)
    Set scene = rm.CreateFrame(Nothing)
    Set cam = rm.CreateFrame(scene)
    cam.SetPosition Nothing, 0, 0, -1
    Set vp = Nothing
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 32, 24)
    Set obj = rm.CreateFrame(scene)
    obj.AddVisual mb
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, amb, amb, amb)
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    dev.Update
    L nm & " amb=" & Replace(Format(amb, "0.00"), ",", ".") & " c=" & Px(16, 12)
End Sub
Sub Main()
    Dim d As DDSURFACEDESC2, i As Long, tw As Direct3DRMTexture3, tg As Direct3DRMTexture3, tr As Direct3DRMTexture3
    Dim a As Single, mt As Direct3DRMMaterial2, mb As Direct3DRMMeshBuilder3, x As Long, y As Long, ln As String, rr As RECT
    On Error Resume Next
    Kill App.Path & "\out.txt"
    On Error GoTo 0
    ChDir App.Path
    Set rm = dx.Direct3DRMCreate()
    Set dd = dx.DirectDraw4Create("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 32: d.lHeight = 24
    Set s = dd.CreateSurface(d)
    Set dev = rm.CreateDeviceFromSurface("IID_IDirect3DRGBDevice", dd, s, 0)
    Set tw = rm.LoadTexture("white.bmp")
    Set tg = rm.LoadTexture("gray.bmp")
    Set tr = rm.LoadTexture("grad.bmp")
    For i = 0 To 5
        a = Choose(i + 1, 0.1, 0.3, 0.5, 0.7, 0.9, 1)
        Show "plain white", Quad(1, 1, 1, Nothing), a
        Show "tex white", Quad(1, 1, 1, tw), a
        Show "tex gray", Quad(1, 1, 1, tg), a
        Show "tex white face.5", Quad(1, 0.5, 0.25, tw), a
    Next
    Set mb = Quad(1, 1, 1, tw)
    Set mt = rm.CreateMaterial(0)
    mt.SetSpecular 0, 0, 0
    mt.SetEmissive 0.2, 0.2, 0.2
    mb.SetMaterial mt
    Show "tex white emissive.2", mb, 0.5
    Set mb = Quad(1, 1, 1, Nothing)
    mb.SetMaterial mt
    Show "plain white emissive.2", mb, 0.5
    ' the texels across a face (nearest, perspective)
    Show "grad", Quad(1, 1, 1, tr), 1
    s.Lock rr, d, DDLOCK_WAIT, 0
    ' (pixels away from the edges of the texels: the RGB device's steps decide those)
    For y = 3 To 21 Step 2
        ln = ""
        For x = 3 To 29 Step 2
            ln = ln & Right("00000" & Hex(s.GetLockedPixel(x, y) And &HFFFFFF), 6) & " "
        Next
        L ln
    Next
    s.Unlock rr
    ' Gouraud: a face with normals of its vertices, a directional light
    Dim fc As Direct3DRMFace2, n0 As Long
    Set mb = rm.CreateMeshBuilder()
    mb.AddVertex -0.4, -0.3, 0: mb.AddVertex -0.4, 0.3, 0: mb.AddVertex 0.4, 0.3, 0: mb.AddVertex 0.4, -0.3, 0
    mb.AddNormal -0.8, 0, -0.6: mb.AddNormal -0.8, 0, -0.6: mb.AddNormal 0.8, 0, -0.6: mb.AddNormal 0.8, 0, -0.6
    Set fc = mb.CreateFace
    fc.AddVertexAndNormalIndexed 0, 0: fc.AddVertexAndNormalIndexed 1, 1: fc.AddVertexAndNormalIndexed 2, 2: fc.AddVertexAndNormalIndexed 3, 3
    fc.SetColorRGB 1, 1, 1
    dev.SetQuality D3DRMRENDER_GOURAUD
    Set scene = rm.CreateFrame(Nothing)
    Set cam = rm.CreateFrame(scene)
    cam.SetPosition Nothing, 0, 0, -1
    Set vp = Nothing
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 32, 24)
    Set obj = rm.CreateFrame(scene)
    obj.AddVisual mb
    Dim lf As Direct3DRMFrame3
    Set lf = rm.CreateFrame(scene)
    lf.AddLight rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, 1, 1, 1)
    lf.SetOrientation Nothing, 0.6, 0, 0.8, 0, 1, 0
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    s.Lock rr, d, DDLOCK_WAIT, 0
    ln = ""
    For x = 0 To 31
        ln = ln & Right("0" & Hex(s.GetLockedPixel(x, 12) And &HFF), 2) & " "
    Next
    L "gouraud row: " & ln
    s.Unlock rr
    L "done"
End Sub
