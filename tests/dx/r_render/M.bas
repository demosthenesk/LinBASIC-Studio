Attribute VB_Name = "M"
' Phase 19.3: what the RGB device draws (VB6 oracle): wireframe, points, fog, a spot light, transparent texels,
' alpha, the front plane, a decal, a shadow - each as a map of its colors (a letter for each)
Dim dx As New DirectX7
Dim rm As Direct3DRM3
Dim dd As DirectDraw4, s As DirectDrawSurface4, dev As Direct3DRMDevice3, vp As Direct3DRMViewport2
Dim scene As Direct3DRMFrame3, cam As Direct3DRMFrame3, obj As Direct3DRMFrame3, lf As Direct3DRMFrame3
Sub L(t As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, t
    Close #f
End Sub
Sub Map(nm As String)
    Dim r As RECT, d As DDSURFACEDESC2, x As Long, y As Long, c As Long, cols() As Long, n As Long, i As Long, ln As String, k As Long
    ReDim cols(0)
    vp.Render scene
    dev.Update
    s.Lock r, d, DDLOCK_WAIT, 0
    L "== " & nm
    For y = 0 To 23
        ln = ""
        For x = 0 To 31
            c = s.GetLockedPixel(x, y) And &HFFFFFF
            k = -1
            For i = 1 To n
                If cols(i) = c Then k = i: Exit For
            Next
            If k < 0 Then n = n + 1: ReDim Preserve cols(n): cols(n) = c: k = n
            ln = ln & Mid("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789", k, 1)
        Next
        L ln
    Next
    s.Unlock r
    ln = ""
    For i = 1 To n
        ln = ln & Mid("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789", i, 1) & "=" & Right("00000" & Hex(cols(i)), 6) & " "
    Next
    L ln
End Sub
Sub NewScene()
    Set scene = rm.CreateFrame(Nothing)
    Set cam = rm.CreateFrame(scene)
    cam.SetPosition Nothing, 0, 0, -1
    Set vp = Nothing
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 32, 24)
    Set obj = rm.CreateFrame(scene)
    Set lf = rm.CreateFrame(scene)
    scene.SetSceneBackgroundRGB 0, 0, 0
    vp.Clear D3DRMCLEAR_ALL
End Sub
Function Face(mb As Direct3DRMMeshBuilder3, z As Single, x0 As Single, y0 As Single, x1 As Single, y1 As Single) As Direct3DRMFace2
    Dim fc As Direct3DRMFace2
    Set fc = mb.CreateFace
    fc.AddVertex x0, y0, z
    fc.AddVertex x0, y1, z
    fc.AddVertex x1, y1, z
    fc.AddVertex x1, y0, z
    fc.SetTextureCoordinates 0, 0, 1
    fc.SetTextureCoordinates 1, 0, 0
    fc.SetTextureCoordinates 2, 1, 0
    fc.SetTextureCoordinates 3, 1, 1
    Set Face = fc
End Function
Sub Main()
    Dim d As DDSURFACEDESC2, mb As Direct3DRMMeshBuilder3, fc As Direct3DRMFace2, lt As Direct3DRMLight, t As Direct3DRMTexture3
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
    ' wireframe and points
    NewScene
    Set mb = rm.CreateMeshBuilder
    Set fc = Face(mb, 0, -0.4, -0.3, 0.3, 0.25)
    fc.SetColorRGB 1, 1, 1
    Set fc = mb.CreateFace
    fc.AddVertex 0.05, -0.2, -0.1: fc.AddVertex 0.35, 0.3, -0.1: fc.AddVertex 0.45, -0.25, -0.1
    fc.SetColorRGB 0, 1, 0
    mb.SetQuality D3DRMRENDER_WIREFRAME
    obj.AddVisual mb
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 1, 1, 1)
    Map "wireframe"
    vp.Clear D3DRMCLEAR_ALL
    mb.SetQuality D3DRMSHADE_FLAT Or D3DRMLIGHT_ON Or D3DRMFILL_POINTS
    Map "points"
    ' fog: two faces at different depths
    NewScene
    Set mb = rm.CreateMeshBuilder
    Face(mb, 1, -0.5, -0.3, 0, 0.3).SetColorRGB 1, 1, 1
    Face(mb, 4, 0, -1.2, 2, 1.2).SetColorRGB 1, 1, 1
    obj.AddVisual mb
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 1, 1, 1)
    scene.SetSceneFogEnable 1
    scene.SetSceneFogColor RGB(0, 0, 255)
    scene.SetSceneFogMode D3DRMFOG_LINEAR
    scene.SetSceneFogParams 1, 6, 1
    Map "fog linear"
    ' spot light
    NewScene
    Set mb = rm.CreateMeshBuilder
    Set fc = Face(mb, 0, -0.5, -0.375, 0.5, 0.375)
    fc.SetColorRGB 1, 1, 1
    mb.GenerateNormals 0, 0
    obj.AddVisual mb
    Set lt = rm.CreateLightRGB(D3DRMLIGHT_SPOT, 1, 1, 1)
    lt.SetUmbra 0.2: lt.SetPenumbra 0.4
    lf.AddLight lt
    lf.SetPosition Nothing, 0, 0, -1
    dev.SetQuality D3DRMRENDER_GOURAUD
    Map "spot gouraud"
    dev.SetQuality D3DRMRENDER_FLAT
    ' transparent texels
    NewScene
    Set mb = rm.CreateMeshBuilder
    Set fc = Face(mb, 0, -0.4, -0.3, 0.4, 0.3)
    fc.SetColorRGB 1, 1, 1
    Set t = rm.LoadTexture("key.bmp")
    t.SetDecalTransparency 1
    fc.SetTexture t
    obj.AddVisual mb
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 1, 1, 1)
    scene.SetSceneBackgroundRGB 0, 0, 1
    vp.Clear D3DRMCLEAR_ALL
    Map "texture transparent"
    ' alpha
    NewScene
    Set mb = rm.CreateMeshBuilder
    Face(mb, 0, -0.4, -0.3, 0.1, 0.3).SetColor dx.CreateColorRGBA(1, 0, 0, 0.5)
    Face(mb, 0.1, -0.1, -0.2, 0.4, 0.2).SetColorRGB 0, 1, 0
    obj.AddVisual mb
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 1, 1, 1)
    scene.SetSceneBackgroundRGB 0, 0, 1
    vp.Clear D3DRMCLEAR_ALL
    Map "alpha"
    ' the front plane: a face from z=0.5 to z=-0.5 in front of the camera at -1
    NewScene
    Set mb = rm.CreateMeshBuilder
    Set fc = mb.CreateFace
    fc.AddVertex -0.3, -0.3, 0.8: fc.AddVertex -0.3, 0.3, 0.8: fc.AddVertex 0.3, 0.3, -0.5: fc.AddVertex 0.3, -0.3, -0.5
    fc.SetColorRGB 1, 1, 0
    obj.AddVisual mb
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 1, 1, 1)
    vp.SetFront 0.8
    Map "front plane"
    ' a texture as a visual (decal)
    NewScene
    Set t = rm.LoadTexture("key.bmp")
    t.SetDecalSize 0.4, 0.3
    obj.AddVisual t
    Map "decal"
    t.SetDecalScale 0
    t.SetDecalSize 6, 4
    vp.Clear D3DRMCLEAR_ALL
    Map "decal pixels"
    L "done"
End Sub
