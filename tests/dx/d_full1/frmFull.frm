VERSION 5.00
Begin VB.Form frmFull
   BorderStyle     =   0  'None
   Caption         =   "Full"
   ClientHeight    =   3000
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   4000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   StartUpPosition =   0  'Manual
   Begin VB.Timer Timer1
      Interval        =   4000
      Left            =   0
      Top             =   0
   End
   Begin VB.Timer Timer2
      Interval        =   50
      Left            =   600
      Top             =   0
   End
End
Attribute VB_Name = "frmFull"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim dx As New DirectX7, dd As DirectDraw7, prim As DirectDrawSurface7, back As DirectDrawSurface7, spr As DirectDrawSurface7
Dim f As Integer

Sub L(s As String)
    Print #f, s
End Sub

Function E() As String
    E = Err.Number & " (" & Hex(Err.Number) & ") " & Replace(Err.Description, vbLf, "|")
    Err.Clear
End Function

Function SD(q As DDSURFACEDESC2) As String
    SD = "flags=" & Hex(q.lFlags) & " w=" & q.lWidth & " h=" & q.lHeight & " pitch=" & q.lPitch & " bb=" & q.lBackBufferCount & _
      " caps=" & Hex(q.ddsCaps.lCaps) & " bpp=" & q.ddpfPixelFormat.lRGBBitCount
End Function

Function Px(s As DirectDrawSurface7, x As Long, y As Long) As String
    Dim r As RECT, d As DDSURFACEDESC2
    s.Lock r, d, DDLOCK_WAIT, 0
    Px = Hex(s.GetLockedPixel(x, y))
    s.Unlock r
End Function

Private Sub Form_Load()
    Dim d As DDSURFACEDESC2, r As RECT, caps As DDSCAPS2, ck As DDCOLORKEY, i As Long, rs As RECT
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Me.Show
    DoEvents
    On Error Resume Next
    Set dd = dx.DirectDrawCreate("")
    dd.SetCooperativeLevel Me.hWnd, DDSCL_FULLSCREEN Or DDSCL_EXCLUSIVE Or DDSCL_ALLOWMODEX
    L "coop " & E()
    dd.SetDisplayMode 640, 480, 32, 0, DDSDM_DEFAULT
    L "mode " & E()
    dd.GetDisplayMode d
    L "display " & SD(d)
    d.lFlags = DDSD_CAPS Or DDSD_BACKBUFFERCOUNT
    d.ddsCaps.lCaps = DDSCAPS_PRIMARYSURFACE Or DDSCAPS_FLIP Or DDSCAPS_COMPLEX
    d.lBackBufferCount = 1
    Set prim = dd.CreateSurface(d)
    L "primary " & E()
    prim.GetSurfaceDesc d
    L "prim " & SD(d)
    caps.lCaps = DDSCAPS_BACKBUFFER
    Set back = prim.GetAttachedSurface(caps)
    L "back " & E()
    back.GetSurfaceDesc d
    L "backdesc " & SD(d)
    prim.GetCaps caps
    L "prim caps " & Hex(caps.lCaps)
    back.GetCaps caps
    L "back caps " & Hex(caps.lCaps)
    ' a sprite with a color key
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN
    d.lWidth = 32: d.lHeight = 32
    Set spr = dd.CreateSurface(d)
    spr.BltColorFill rs, &HFF00FF
    r.Left = 8: r.Top = 8: r.Right = 24: r.Bottom = 24
    spr.BltColorFill r, &HFF00&
    spr.SetForeColor &HFF&
    spr.DrawLine 0, 0, 31, 31
    ck.low = &HFF00FF: ck.high = &HFF00FF
    spr.SetColorKey DDCKEY_SRCBLT, ck
    Scene
    L "before flip back=" & Px(back, 100, 300) & " " & E()
    prim.Flip Nothing, DDFLIP_WAIT
    L "flip " & E()
    L "after flip back=" & Px(back, 100, 300) & " " & E()
    caps.lCaps = DDSCAPS_BACKBUFFER
    L "attached after flip " & (prim.GetAttachedSurface(caps) Is back) & " " & E()
    Close #f
End Sub

Sub Scene()
    Dim r As RECT, rs As RECT, i As Long
    ' the scene on the back buffer
    back.BltColorFill rs, &H102040
    For i = 0 To 9
        r.Left = i * 64: r.Top = 400: r.Right = i * 64 + 32: r.Bottom = 480
        back.BltColorFill r, RGB(i * 25, 255 - i * 25, 128)
    Next
    rs.Right = 32: rs.Bottom = 32
    For i = 0 To 7
        back.BltFast 40 + i * 70, 100 + (i Mod 2) * 40, spr, rs, DDBLTFAST_SRCCOLORKEY Or DDBLTFAST_WAIT
    Next
    r.Left = 300: r.Top = 250: r.Right = 396: r.Bottom = 346
    back.Blt r, spr, rs, DDBLT_KEYSRC Or DDBLT_WAIT
    back.SetForeColor &HFFFFFF
    back.DrawLine 0, 0, 639, 479
    back.SetFillStyle 0
    back.SetFillColor &H8080&
    back.DrawBox 500, 250, 600, 300
End Sub

Private Sub Timer2_Timer()
    Static n As Long
    On Error Resume Next
    Scene
    prim.Flip Nothing, DDFLIP_WAIT
    n = n + 1
    If n = 10 Then Open App.Path & "\ready.txt" For Output As #3: Close #3
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    dd.RestoreDisplayMode
    dd.SetCooperativeLevel Me.hWnd, DDSCL_NORMAL
    Unload Me
End Sub
