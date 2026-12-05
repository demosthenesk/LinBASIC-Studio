Attribute VB_Name = "M"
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
    F3 = Replace(Format(v, "0.0000"), ",", ".")
End Function
Function V3(v As D3DVECTOR) As String
    V3 = F3(v.x) & " " & F3(v.y) & " " & F3(v.z)
End Function
Sub Main()
    Dim dd As DirectDraw4, s As DirectDrawSurface4, d As DDSURFACEDESC2, dev As Direct3DRMDevice3, vp As Direct3DRMViewport2
    Dim sc As Direct3DRMFrame3, a As Direct3DRMFrame3, b As Direct3DRMFrame3, v As D3DVECTOR, w As D3DVECTOR, th As Single
    Dim pl As Single, r As Single, bo As Single, t As Single, p4 As D3DRMVECTOR4D, m(15) As Single, i As Long
    On Error Resume Next
    Kill App.Path & "\out.txt"
    On Error GoTo 0
    Set rm = dx.Direct3DRMCreate()
    Set dd = dx.DirectDraw4Create("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 40: d.lHeight = 100
    Set s = dd.CreateSurface(d)
    Set dev = rm.CreateDeviceFromSurface("IID_IDirect3DRGBDevice", dd, s, 0)
    L "dev " & dev.GetWidth & "x" & dev.GetHeight & " model=" & dev.GetColorModel & " q=" & Hex(dev.GetQuality)
    Set sc = rm.CreateFrame(Nothing)
    Set a = rm.CreateFrame(sc)
    Set vp = rm.CreateViewport(dev, a, 0, 0, 40, 100)
    vp.GetPlane pl, r, bo, t
    L "plane portrait " & F3(pl) & " " & F3(r) & " " & F3(bo) & " " & F3(t)
    v.x = 1: v.y = 1: v.z = 2
    vp.Transform p4, v
    L "vp portrait (1,1,2) " & F3(p4.x / p4.w) & " " & F3(p4.y / p4.w) & " " & F3(p4.z / p4.w) & " w=" & F3(p4.w)
    vp.SetUniformScaling 0
    vp.GetPlane pl, r, bo, t
    L "plane nonuni " & F3(pl) & " " & F3(r) & " " & F3(bo) & " " & F3(t)
    vp.Transform p4, v
    L "vp nonuni (1,1,2) " & F3(p4.x / p4.w) & " " & F3(p4.y / p4.w)
    vp.SetUniformScaling 1
    vp.SetField 1
    vp.GetPlane pl, r, bo, t
    L "plane field1 " & F3(pl) & " " & F3(r) & " " & F3(bo) & " " & F3(t)
    vp.SetPlane -1, 2, -0.5, 0.25
    vp.GetPlane pl, r, bo, t
    L "setplane " & F3(pl) & " " & F3(r) & " " & F3(bo) & " " & F3(t) & " field=" & F3(vp.GetField)
    vp.Transform p4, v
    L "vp setplane (1,1,2) " & F3(p4.x / p4.w) & " " & F3(p4.y / p4.w)
    vp.SetProjection D3DRMPROJECT_ORTHOGRAPHIC
    vp.SetField 0.5
    vp.Transform p4, v
    L "vp ortho (1,1,2) " & F3(p4.x / p4.w) & " " & F3(p4.y / p4.w) & " " & F3(p4.z / p4.w) & " w=" & F3(p4.w)
    vp.SetProjection D3DRMPROJECT_PERSPECTIVE
    ' frames and references
    Set b = rm.CreateFrame(a)
    a.SetPosition Nothing, 10, 0, 0
    a.AddRotation D3DRMCOMBINE_AFTER, 0, 1, 0, 1.5707963
    b.SetPosition Nothing, 1, 2, 3
    b.GetPosition a, v
    L "b in a after SetPosition Nothing " & V3(v)
    b.GetPosition Nothing, v
    L "b in Nothing " & V3(v)
    b.GetPosition sc, v
    L "b in scene " & V3(v)
    b.SetPosition a, 1, 2, 3
    b.GetPosition Nothing, v
    L "b SetPosition a; in Nothing " & V3(v)
    a.GetOrientation Nothing, v, w
    L "a orient " & V3(v) & " / " & V3(w)
    b.GetOrientation Nothing, v, w
    L "b orient nothing " & V3(v) & " / " & V3(w)
    b.GetOrientation a, v, w
    L "b orient a " & V3(v) & " / " & V3(w)
    b.SetOrientation Nothing, 1, 0, 0, 0, 1, 0
    b.GetOrientation a, v, w
    L "b SetOrientation Nothing (1,0,0); in a " & V3(v) & " / " & V3(w)
    a.GetTransform Nothing, m
    L "a transform " & F3(m(0)) & " " & F3(m(1)) & " " & F3(m(2)) & " " & F3(m(3)) & " | " & F3(m(4)) & " " & F3(m(5)) & " " & F3(m(6)) & " " & F3(m(7)) & " | " & F3(m(8)) & " " & F3(m(9)) & " " & F3(m(10)) & " " & F3(m(11)) & " | " & F3(m(12)) & " " & F3(m(13)) & " " & F3(m(14)) & " " & F3(m(15))
    ' combine order
    Set b = rm.CreateFrame(sc)
    b.AddTranslation D3DRMCOMBINE_REPLACE, 1, 0, 0
    b.AddRotation D3DRMCOMBINE_BEFORE, 0, 0, 1, 1.5707963
    b.GetPosition Nothing, v
    L "T then R before: pos " & V3(v)
    b.AddTranslation D3DRMCOMBINE_REPLACE, 1, 0, 0
    b.AddRotation D3DRMCOMBINE_AFTER, 0, 0, 1, 1.5707963
    b.GetPosition Nothing, v
    L "T then R after: pos " & V3(v)
    b.AddScale D3DRMCOMBINE_REPLACE, 2, 3, 4
    v.x = 1: v.y = 1: v.z = 1
    b.Transform w, v
    L "scale transform " & V3(w)
    b.GetOrientation Nothing, v, w
    L "scaled orient " & V3(v) & " / " & V3(w)
    ' motion
    Set b = rm.CreateFrame(sc)
    b.SetPosition Nothing, 0, 0, 0
    b.SetVelocity Nothing, 1, 0, 0, 0
    b.SetRotation Nothing, 0, 1, 0, 0.1
    b.GetRotation Nothing, v, th
    L "rotation " & V3(v) & " th=" & F3(th)
    b.GetVelocity Nothing, v, 0
    L "velocity " & V3(v)
    b.Move 2
    b.GetPosition Nothing, v
    L "after move 2 pos " & V3(v)
    b.GetOrientation Nothing, v, w
    L "after move 2 dir " & V3(v)
    rm.Tick 1
    b.GetPosition Nothing, v
    L "after tick 1 pos " & V3(v)
    sc.Move 1
    b.GetPosition Nothing, v
    L "after scene move 1 pos " & V3(v)
    ' lookat
    Set a = rm.CreateFrame(sc)
    Set b = rm.CreateFrame(sc)
    a.SetPosition Nothing, 0, 0, 0
    b.SetPosition Nothing, 3, 4, 5
    a.LookAt b, Nothing, 0
    a.GetOrientation Nothing, v, w
    L "lookat0 " & V3(v) & " / " & V3(w)
    a.LookAt b, sc, D3DRMCONSTRAIN_Y
    a.GetOrientation Nothing, v, w
    L "lookat Y " & V3(v) & " / " & V3(w)
    ' class names
    L "cls frame=" & sc.GetClassName & " mesh=" & rm.CreateMesh.GetClassName & " face=" & rm.CreateFace.GetClassName & " mat=" & rm.CreateMaterial(1).GetClassName & _
      " anim=" & rm.CreateAnimation.GetClassName & " aset=" & rm.CreateAnimationSet.GetClassName & " pm=" & rm.CreateProgressiveMesh.GetClassName
    On Error Resume Next
    L "cls light=" & rm.CreateLight(D3DRMLIGHT_POINT, 0).GetClassName & " wrap=" & _
      rm.CreateWrap(D3DRMWRAP_FLAT, Nothing, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 1).GetClassName
    L "err " & Hex(Err.Number): Err.Clear
    Dim mb As Direct3DRMMeshBuilder3
    Set mb = rm.CreateMeshBuilder
    L "cls shadow=" & rm.CreateShadow(mb, rm.CreateLight(D3DRMLIGHT_POINT, 0), 0, 0, 0, 0, 1, 0).GetClassName & " clipped=" & rm.CreateClippedVisual(mb).GetClassName
    L "err " & Hex(Err.Number): Err.Clear
    L "names: " & sc.GetName & "|"
    sc.SetName "Scene1"
    L "named " & sc.GetName & " get=" & (rm.GetNamedObject("Scene1") Is Nothing)
    L "appdata " & sc.GetAppData
    Dim vis As Direct3DRMVisual
    Set vis = mb
    L "vis typeof mb=" & (TypeOf vis Is Direct3DRMMeshBuilder3) & " frame=" & (TypeOf vis Is Direct3DRMFrame3)
    sc.AddVisual a
    L "frame as visual count=" & sc.GetVisualCount & " typeof=" & (TypeOf sc.GetVisual(0) Is Direct3DRMFrame3)
    L "children=" & sc.GetChildren.GetSize
    L "err " & Hex(Err.Number): Err.Clear
    L "done"
End Sub
