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
    Dim sc As Direct3DRMFrame3, a As Direct3DRMFrame3, v As D3DVECTOR, w As D3DVECTOR, i As Long
    On Error Resume Next
    Kill App.Path & "\out.txt"
    Set rm = dx.Direct3DRMCreate()
    Set sc = rm.CreateFrame(Nothing)
    Set a = rm.CreateFrame(sc)
    Dim mb As Direct3DRMMeshBuilder3
    Set mb = rm.CreateMeshBuilder
    sc.AddVisual mb
    sc.AddVisual a
    For i = 0 To 1
        Err.Clear
        Dim vv As Direct3DRMVisual
        Set vv = Nothing
        Set vv = sc.GetVisual(i)
        L "getvisual " & i & " err=" & Hex(Err.Number) & " nothing=" & (vv Is Nothing)
    Next
    Dim va As Direct3DRMVisualArray
    Set va = sc.GetVisuals
    L "visuals n=" & va.GetSize & " e0 mb=" & (va.GetElement(0) Is mb)
    Err.Clear
    ' animation: keys, SetTime with the default options
    Dim an As Direct3DRMAnimation2, q As D3DRMQUATERNION, ax As D3DVECTOR
    Set an = rm.CreateAnimation
    an.SetFrame a
    ax.y = 1
    dx.QuaternionRotation q, ax, 0
    an.AddRotateKey 0, q
    dx.QuaternionRotation q, ax, 1.5707963
    an.AddRotateKey 10, q
    an.AddPositionKey 0, 0, 0, 0
    an.AddPositionKey 10, 10, 0, 0
    an.AddPositionKey 20, 10, 10, 0
    an.AddScaleKey 0, 1, 1, 1
    an.AddScaleKey 10, 2, 2, 2
    an.SetTime 5
    a.GetPosition Nothing, v: L "t5 pos " & V3(v)
    a.GetOrientation Nothing, v, w: L "t5 dir " & V3(v) & " / " & V3(w)
    v.x = 1: v.y = 0: v.z = 0
    a.Transform w, v: L "t5 transform(1,0,0) " & V3(w)
    an.SetTime 15
    a.GetPosition Nothing, v: L "t15 pos " & V3(v)
    an.SetTime 25
    a.GetPosition Nothing, v: L "t25 pos " & V3(v)
    an.SetTime -5
    a.GetPosition Nothing, v: L "t-5 pos " & V3(v)
    an.SetOptions D3DRMANIMATION_OPEN Or D3DRMANIMATION_SPLINEPOSITION Or D3DRMANIMATION_POSITION
    an.SetTime 5
    a.GetPosition Nothing, v: L "spline t5 pos " & V3(v)
    an.SetTime 15
    a.GetPosition Nothing, v: L "spline t15 pos " & V3(v)
    an.SetTime 25
    a.GetPosition Nothing, v: L "spline t25 pos " & V3(v)
    a.GetOrientation Nothing, v, w: L "pos-only dir " & V3(v)
    L "keys=" & an.GetKeysCount(0, 100)
    ' builders
    Dim f As Direct3DRMFace2
    Set mb = rm.CreateMeshBuilder
    Set f = mb.CreateFace
    L "new face color=" & Hex(f.GetColor) & " verts=" & f.GetVertexCount
    f.AddVertex 0, 0, 0: f.AddVertex 0, 1, 0: f.AddVertex 1, 0, 0
    f.GetVertex 0, v, w
    L "face v0 " & V3(v) & " n " & V3(w)
    mb.GetNormal 0, w: L "mb normal0 " & V3(w)
    Set f = mb.CreateFace
    f.AddVertex 1, 0, 0: f.AddVertex 0, 1, 0: f.AddVertex 1, 1, 1
    L "before gen: v=" & mb.GetVertexCount & " n=" & mb.GetNormalCount
    mb.GenerateNormals 0, 0
    L "gen: v=" & mb.GetVertexCount & " n=" & mb.GetNormalCount & " fd=" & mb.GetFaceDataSize
    mb.GetNormal 0, w: L "gen n0 " & V3(w)
    mb.GetFace(1).GetVertex 0, v, w: L "gen face1 v0 " & V3(v) & " n " & V3(w)
    Set mb = rm.CreateMeshBuilder
    Dim vx(3) As D3DVECTOR, nx(0) As D3DVECTOR, fd(10) As Long, fa As Direct3DRMFaceArray
    vx(0).x = 0: vx(1).y = 1: vx(2).x = 1: vx(3).x = 1: vx(3).y = 1
    nx(0).z = -1
    fd(0) = 3: fd(1) = 0: fd(2) = 0: fd(3) = 1: fd(4) = 0: fd(5) = 2: fd(6) = 0: fd(7) = 0
    Set fa = mb.AddFaces(4, vx, 1, nx, fd)
    L "addfaces n=" & fa.GetSize & " v=" & mb.GetVertexCount & " nn=" & mb.GetNormalCount & " fd=" & mb.GetFaceDataSize
    Err.Clear
    ' textures
    Dim t As Direct3DRMTexture3, x As Long, y As Long, ww As Single, hh As Single
    Set t = rm.LoadTexture(App.Path & "\t.bmp")
    L "tex err=" & Hex(Err.Number) & " nothing=" & (t Is Nothing) & " class=" & t.GetClassName & " colors=" & t.GetColors & " shades=" & t.GetShades
    t.GetDecalOrigin x, y: t.GetDecalSize ww, hh
    L "decal o=" & x & "," & y & " size=" & F3(ww) & "," & F3(hh) & " scale=" & t.GetDecalScale & " trans=" & t.GetDecalTransparency & " tc=" & Hex(t.GetDecalTransparentColor)
    L "tex name=" & Mid(t.GetName, Len(App.Path) + 2)
    Err.Clear
    Dim ms As Direct3DRMMesh, gid As Long, gd(5) As Long
    Set ms = rm.CreateMesh
    gd(0) = 0: gd(1) = 1: gd(2) = 2: gd(3) = 0: gd(4) = 2: gd(5) = 3
    gid = ms.AddGroup(4, 2, 3, gd)
    Dim c1 As Long, c2 As Long, c3 As Long, c4 As Long
    ms.GetSizes gid, c1, c2, c3, c4
    L "mesh group=" & gid & " sizes=" & c1 & "," & c2 & "," & c3 & "," & c4 & " color=" & Hex(ms.GetGroupColor(gid)) & " q=" & Hex(ms.GetGroupQuality(gid)) & " map=" & ms.GetGroupMapping(gid) & " err=" & Hex(Err.Number)
    L "done"
End Sub
