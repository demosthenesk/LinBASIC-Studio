VERSION 5.00
Begin VB.Form F
   BorderStyle     =   1  'Fixed Single
   Caption         =   "rd10"
   ClientHeight    =   2400
   ClientLeft      =   45
   ClientTop       =   330
   ClientWidth     =   3600
   LinkTopic       =   "Form1"
   ScaleHeight     =   160
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   240
   StartUpPosition =   3  'Windows Default
   Begin r_uctl.UC UC1
      Height          =   1440
      Left            =   300
      TabIndex        =   0
      Top             =   300
      Width           =   1920
      _ExtentX        =   3387
      _ExtentY        =   2540
   End
End
Attribute VB_Name = "F"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' Phase 19: members of a user control and of a class As Direct3DRM... bound early; a device on UserControl.hWnd
Option Explicit
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long
Dim dx As New DirectX7
Dim w As RMWin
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
Private Sub Form_Load()
    Dim f As Direct3DRMFrame3, bx As Direct3DRMFrame3, v As D3DVECTOR, o As D3DVECTOR
    Dim mb As Direct3DRMMeshBuilder3, fc As Direct3DRMFace2, s As Single
    Dim dd As DirectDraw4, clip As DirectDrawClipper, dev As Direct3DRMDevice3, vp As Direct3DRMViewport2
    On Error Resume Next
    Kill App.Path & "\out.txt"
    On Error GoTo 0
    Me.Show
    With UC1
        Set f = .RM.CreateFrame(.Scene)
        f.SetPosition Nothing, 1, 2, 3
        L "children " & .Scene.GetChildren.GetSize
        f.GetPosition .Scene, v
        L "position " & F3(v.x) & " " & F3(v.y) & " " & F3(v.z)
    End With
    UC1.Scene.SetName "scene"
    L "name " & UC1.Scene.GetName & " parent " & (UC1.Scene.GetParent Is Nothing)
    Set w = New RMWin
    Set w.m_cam = UC1.RM.CreateFrame(UC1.Scene)
    w.m_cam.SetPosition Nothing, 0, 0, -4
    o.x = 1: o.y = 2: o.z = 0
    w.m_cam.Transform v, o
    L "transform " & F3(v.x) & " " & F3(v.y) & " " & F3(v.z)
    w.m_cam.InverseTransform v, o
    L "inverse " & F3(v.x) & " " & F3(v.y) & " " & F3(v.z)
    L "children " & UC1.Scene.GetChildren.GetSize
    Set dd = dx.DirectDraw4Create("")
    dd.SetCooperativeLevel Me.hWnd, DDSCL_NORMAL
    Set clip = dd.CreateClipper(0)
    clip.SetHWnd UC1.Hw
    Set dev = UC1.RM.CreateDeviceFromClipper(clip, "IID_IDirect3DRGBDevice", 128, 96)
    Set vp = UC1.RM.CreateViewport(dev, w.m_cam, 0, 0, 128, 96)
    Set mb = UC1.RM.CreateMeshBuilder
    s = 0.5
    Set fc = mb.CreateFace: fc.AddVertex -s, -s, -s: fc.AddVertex -s, s, -s: fc.AddVertex s, s, -s: fc.AddVertex s, -s, -s
    mb.SetColorRGB 1, 0, 0
    Set bx = UC1.RM.CreateFrame(UC1.Scene)
    bx.AddVisual mb
    UC1.Scene.AddLight UC1.RM.CreateLightRGB(D3DRMLIGHT_AMBIENT, 1, 1, 1)
    vp.Clear D3DRMCLEAR_ALL
    vp.Render UC1.Scene
    dev.Update
    L "pixel center " & Hex(GetPixel(UC1.Dc, 64, 48))
    L "pixel corner " & Hex(GetPixel(UC1.Dc, 2, 2))
    L "size " & dev.GetWidth & "x" & dev.GetHeight
    Unload Me
End Sub
