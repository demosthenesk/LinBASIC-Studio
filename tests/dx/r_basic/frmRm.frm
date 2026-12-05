VERSION 5.00
Begin VB.Form frmRm
   Caption         =   "Rm"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   240
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   320
   StartUpPosition =   0  'Manual
   Begin VB.PictureBox Picture1
      BackColor       =   &H00808080&
      BorderStyle     =   0  'None
      Height          =   2880
      Left            =   300
      ScaleHeight     =   192
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   256
      TabIndex        =   0
      Top             =   300
      Width           =   3840
   End
End
Attribute VB_Name = "frmRm"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 19.0: Direct3DRM defaults, a flat lit cube on a device of a clipper (VB6 oracle with d3drm.dll of DirectX 7)
Dim dx As New DirectX7
Dim dd As DirectDraw7
Dim clip As DirectDrawClipper
Dim rm As Direct3DRM3
Dim dev As Direct3DRMDevice3
Dim vp As Direct3DRMViewport2
Dim scene As Direct3DRMFrame3, cam As Direct3DRMFrame3, box As Direct3DRMFrame3, lf As Direct3DRMFrame3
Dim mb As Direct3DRMMeshBuilder3
Dim f As Integer

Sub L(s As String)
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Function F3(v As Single) As String
    F3 = Replace(Format(v, "0.000"), ",", ".")
End Function

Function V3(v As D3DVECTOR) As String
    V3 = F3(v.x) & " " & F3(v.y) & " " & F3(v.z)
End Function

Sub Quad(r As Single, g As Single, b As Single, ax As Single, ay As Single, az As Single, bx As Single, by As Single, bz As Single, _
         cx As Single, cy As Single, cz As Single, dx_ As Single, dy As Single, dz As Single)
    Dim fc As Direct3DRMFace2
    Set fc = mb.CreateFace
    fc.AddVertex ax, ay, az
    fc.AddVertex bx, by, bz
    fc.AddVertex cx, cy, cz
    fc.AddVertex dx_, dy, dz
    fc.SetColorRGB r, g, b
End Sub

Private Sub Form_Load()
    Dim v As D3DVECTOR, w As D3DVECTOR, b As D3DRMBOX
    Dim lt As Direct3DRMLight, la As Direct3DRMLight, p4 As D3DRMVECTOR4D
    On Error Resume Next
    Kill App.Path & "\out.txt"
    On Error GoTo 0
    Me.Move 0, 0, 4800 + 120, 3600 + 420
    Me.Show
    DoEvents
    Set dd = dx.DirectDrawCreate("")
    dd.SetCooperativeLevel Me.hWnd, DDSCL_NORMAL
    Set clip = dd.CreateClipper(0)
    clip.SetHWnd Picture1.hWnd
    L "create"
    Set rm = dx.Direct3DRMCreate()
    L "rm options=" & rm.GetOptions & " search=[" & rm.GetSearchPath & "]"
    L "device"
    Set dev = rm.CreateDeviceFromClipper(clip, "", 256, 192)
    L "default model=" & dev.GetColorModel
    Set dev = Nothing
    Set dev = rm.CreateDeviceFromClipper(clip, "IID_IDirect3DRGBDevice", 256, 192)
    L "dev w=" & dev.GetWidth & " h=" & dev.GetHeight & " q=" & Hex(dev.GetQuality) & " mode=" & Hex(dev.GetRenderMode) & _
      " shades=" & dev.GetShades & " dither=" & dev.GetDither & " bufs=" & dev.GetBufferCount & " model=" & dev.GetColorModel & _
      " texq=" & dev.GetTextureQuality & " wire=" & dev.GetWireframeOptions & " class=" & dev.GetClassName
    Set scene = rm.CreateFrame(Nothing)
    Set cam = rm.CreateFrame(scene)
    L "frame class=" & scene.GetClassName & " color=" & Hex(scene.GetColor) & " mm=" & scene.GetMaterialMode & _
      " bg=" & Hex(scene.GetSceneBackground) & " sort=" & scene.GetSortMode & " zb=" & scene.GetZBufferMode & _
      " trav=" & scene.GetTraversalOptions & " inherit=" & scene.GetInheritAxes & " boxen=" & scene.GetBoxEnable
    cam.GetPosition Nothing, v
    L "cam pos=" & V3(v)
    cam.GetOrientation Nothing, v, w
    L "cam dir=" & V3(v) & " up=" & V3(w)
    L "parent is scene=" & (cam.GetParent Is scene) & " scene of cam is scene=" & (cam.GetScene Is scene) & " scene parent nothing=" & (scene.GetParent Is Nothing)
    cam.SetPosition Nothing, 0, 0, -6
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 256, 192)
    L "vp x=" & vp.GetX & " y=" & vp.GetY & " w=" & vp.GetWidth & " h=" & vp.GetHeight & " field=" & F3(vp.GetField) & _
      " front=" & F3(vp.GetFront) & " back=" & F3(vp.GetBack) & " proj=" & vp.GetProjection & " uni=" & vp.GetUniformScaling & " class=" & vp.GetClassName
    Set mb = rm.CreateMeshBuilder()
    L "mb class=" & mb.GetClassName & " q=" & Hex(mb.GetQuality) & " persp=" & mb.GetPerspective & " cs=" & mb.GetColorSource
    Quad 1, 0, 0, -1, -1, -1, -1, 1, -1, 1, 1, -1, 1, -1, -1
    Quad 0, 1, 0, 1, -1, 1, 1, 1, 1, -1, 1, 1, -1, -1, 1
    Quad 0, 0, 1, -1, -1, 1, -1, 1, 1, -1, 1, -1, -1, -1, -1
    Quad 1, 1, 0, 1, -1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1
    Quad 1, 0, 1, -1, 1, -1, -1, 1, 1, 1, 1, 1, 1, 1, -1
    Quad 0, 1, 1, -1, -1, 1, -1, -1, -1, 1, -1, -1, 1, -1, 1
    L "mb faces=" & mb.GetFaceCount & " verts=" & mb.GetVertexCount & " normals=" & mb.GetNormalCount & " fdsize=" & mb.GetFaceDataSize
    mb.GetBox b
    L "mb box=" & V3(b.min) & " " & V3(b.max)
    mb.GetVertex 0, v
    L "mb v0=" & V3(v)
    mb.GetFace(0).GetNormal v
    L "face0 normal=" & V3(v) & " verts=" & mb.GetFace(0).GetVertexCount & " color=" & Hex(mb.GetFace(0).GetColor)
    mb.SetQuality D3DRMRENDER_FLAT
    Set box = rm.CreateFrame(scene)
    box.AddVisual mb
    box.AddRotation D3DRMCOMBINE_REPLACE, 1, 1, 0, 0.6
    box.GetOrientation Nothing, v, w
    L "box dir=" & V3(v) & " up=" & V3(w)
    v.x = 1: v.y = 1: v.z = 1
    box.Transform w, v
    L "box transform(1,1,1)=" & V3(w)
    box.InverseTransform v, w
    L "box inverse=" & V3(v)
    Set lf = rm.CreateFrame(scene)
    Set lt = rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, 1, 1, 1)
    L "light type=" & lt.GetType & " color=" & Hex(lt.GetColor) & " range=" & F3(lt.GetRange) & " umbra=" & F3(lt.GetUmbra) & _
      " pen=" & F3(lt.GetPenumbra) & " ca=" & F3(lt.GetConstantAttenuation) & " la=" & F3(lt.GetLinearAttenuation) & " qa=" & F3(lt.GetQuadraticAttenuation) & " class=" & lt.GetClassName
    lf.AddLight lt
    lf.SetOrientation Nothing, 0.5, -0.5, 1, 0, 1, 0
    Set la = rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 0.25, 0.25, 0.25)
    scene.AddLight la
    scene.SetSceneBackgroundRGB 0.1, 0.2, 0.4
    L "bg=" & Hex(scene.GetSceneBackground)
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    dev.Update
    v.x = 0: v.y = 0: v.z = 0
    vp.Transform p4, v
    L "vp transform(0,0,0)=" & F3(p4.x) & " " & F3(p4.y) & " " & F3(p4.z) & " " & F3(p4.w)
    v.x = 1: v.y = 1: v.z = -1
    vp.Transform p4, v
    L "vp transform(1,1,-1)=" & F3(p4.x) & " " & F3(p4.y) & " " & F3(p4.z) & " " & F3(p4.w)
    Dim pa As Direct3DRMPickArray, pd As D3DRMPICKDESC
    Set pa = vp.Pick(128, 96)
    L "pick n=" & pa.GetSize
    If pa.GetSize > 0 Then
        L "pick visual is mb=" & (pa.GetPickVisual(0, pd) Is mb) & " face=" & pd.lFaceIdx & " group=" & pd.lGroupIdx & " pos=" & V3(pd.vPosition)
        L "pick frames=" & pa.GetPickFrame(0, pd).GetSize
    End If
    On Error Resume Next
    Dim t As Direct3DRMTexture3
    Set t = rm.LoadTexture("nofile.bmp")
    L "loadtexture missing err=" & Err.Number & " " & Hex(Err.Number) & " " & Err.Description: Err.Clear
    Set vp = Nothing
    Set vp = rm.CreateViewport(Nothing, cam, 0, 0, 10, 10)
    L "viewport nothing err=" & Err.Number & " " & Hex(Err.Number) & " " & Err.Description: Err.Clear
    Set vp = rm.CreateViewport(dev, cam, 0, 0, 256, 192)
    On Error GoTo 0
    L "typename rm=" & TypeName(rm) & " frame=" & TypeName(scene) & " mb=" & TypeName(mb)
    f = FreeFile
    Open App.Path & "\ready.txt" For Output As #f: Close #f
End Sub

Private Sub Picture1_Paint()
    If vp Is Nothing Then Exit Sub
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    dev.Update
End Sub
