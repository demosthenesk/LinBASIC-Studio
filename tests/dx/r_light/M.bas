Attribute VB_Name = "M"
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
Function Px(x As Long, y As Long) As String
    Dim r As RECT, d As DDSURFACEDESC2
    s.Lock r, d, DDLOCK_WAIT, 0
    Px = Right("00000" & Hex(s.GetLockedPixel(x, y) And &HFFFFFF), 6)
    s.Unlock r
End Function
Sub NewScene()
    Set scene = rm.CreateFrame(Nothing)
    Set cam = rm.CreateFrame(scene)
    cam.SetPosition Nothing, 0, 0, -1
    Set vp = Nothing
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 32, 24)
    Set obj = rm.CreateFrame(scene)
    Set lf = rm.CreateFrame(scene)
    scene.SetSceneBackgroundRGB 0, 0, 0
End Sub
Function Quad(r As Single, g As Single, b As Single) As Direct3DRMMeshBuilder3
    Dim mb As Direct3DRMMeshBuilder3, fc As Direct3DRMFace2
    Set mb = rm.CreateMeshBuilder()
    Set fc = mb.CreateFace
    fc.AddVertex -0.4, -0.3, 0
    fc.AddVertex -0.4, 0.3, 0
    fc.AddVertex 0.4, 0.3, 0
    fc.AddVertex 0.4, -0.3, 0
    fc.SetColorRGB r, g, b
    obj.AddVisual mb
    Set Quad = mb
End Function
Sub Show(nm As String)
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    dev.Update
    L nm & " c=" & Px(16, 12) & " e=" & Px(5, 12)
End Sub
Sub Main()
    Dim d As DDSURFACEDESC2, mb As Direct3DRMMeshBuilder3, lt As Direct3DRMLight, mt As Direct3DRMMaterial2
    Dim i As Long, a As Single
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
    NewScene
    Set mb = Quad(1, 0.5, 0.25)
    Show "nolight"
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 0.2, 0.2, 0.2)
    Show "amb.2"
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 0.3, 0.6, 1)
    Show "amb.2+.3/.6/1"
    For i = 0 To 6
        NewScene
        Set mb = Quad(1, 0.5, 0.25)
        a = i * 15 * 3.14159265 / 180
        lf.AddLight rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, 1, 1, 1)
        lf.SetOrientation Nothing, Sin(a), 0, Cos(a), 0, 1, 0
        Show "dir" & (i * 15)
    Next
    NewScene
    Set mb = Quad(1, 1, 1)
    lf.AddLight rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, 0.5, 0.25, 1)
    Show "dirwhite.5/.25/1"
    mb.SetColorRGB 0.5, 0.5, 0.5
    Show "dirgrey"
    ' point light: range and attenuation
    For i = 1 To 4
        NewScene
        Set mb = Quad(1, 1, 1)
        Set lt = rm.CreateLightRGB(D3DRMLIGHT_POINT, 1, 1, 1)
        lf.AddLight lt
        lf.SetPosition Nothing, 0, 0, -i
        Show "point d" & i
        lt.SetLinearAttenuation 0.5
        Show "point la.5 d" & i
        lt.SetConstantAttenuation 0
        lt.SetLinearAttenuation 0
        lt.SetQuadraticAttenuation 1
        Show "point qa1 d" & i
    Next
    ' material
    NewScene
    Set mb = Quad(1, 0.5, 0.25)
    lf.AddLight rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, 1, 1, 1)
    Set mt = rm.CreateMaterial(10)
    Dim r As Single, g As Single, b As Single
    mt.GetSpecular r, g, b
    L "material power=" & mt.GetPower & " spec=" & r & "," & g & "," & b
    mt.GetEmissive r, g, b
    L "emissive=" & r & "," & g & "," & b
    mb.SetMaterial mt
    Show "mat10"
    mt.SetEmissive 0.2, 0.1, 0
    Show "mat10 em"
    mt.SetSpecular 0, 0, 0
    Show "mat10 nospec"
    ' gouraud quality, flat
    dev.SetQuality D3DRMRENDER_GOURAUD
    Show "gouraud dev"
    mb.SetQuality D3DRMRENDER_FLAT
    Show "flat mb"
    mb.SetQuality D3DRMRENDER_WIREFRAME
    Show "wire"
    mb.SetQuality D3DRMRENDER_UNLITFLAT
    Show "unlit"
    ' coverage: a triangle
    NewScene
    dev.SetQuality D3DRMRENDER_UNLITFLAT
    Set mb = rm.CreateMeshBuilder()
    Dim fc As Direct3DRMFace2
    Set fc = mb.CreateFace
    fc.AddVertex -0.3, -0.25, 0
    fc.AddVertex -0.1, 0.3, 0
    fc.AddVertex 0.33, -0.12, 0
    fc.SetColorRGB 1, 1, 1
    mb.SetQuality D3DRMRENDER_UNLITFLAT
    obj.AddVisual mb
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    Dim x As Long, y As Long, ln As String, rr As RECT
    s.Lock rr, d, DDLOCK_WAIT, 0
    For y = 0 To 23
        ln = ""
        For x = 0 To 31
            If (s.GetLockedPixel(x, y) And &HFFFFFF) <> 0 Then ln = ln & "#" Else ln = ln & "."
        Next
        L ln
    Next
    s.Unlock rr
    L "done"
End Sub
