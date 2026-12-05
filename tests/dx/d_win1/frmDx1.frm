VERSION 5.00
Begin VB.Form frmDx1
   Caption         =   "Dx1"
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
      Height          =   1890
      Left            =   300
      ScaleHeight     =   122
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   162
      TabIndex        =   0
      Top             =   300
      Width           =   2490
   End
End
Attribute VB_Name = "frmDx1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim dx As New DirectX7
Dim dd As DirectDraw7
Dim prim As DirectDrawSurface7, back As DirectDrawSurface7
Dim clip As DirectDrawClipper
Dim f As Integer
Dim rs As RECT

Sub L(s As String)
    Print #f, s
End Sub

Sub Desc(nm As String, d As DDSURFACEDESC2)
    L nm & ": flags=" & Hex(d.lFlags) & " w=" & d.lWidth & " h=" & d.lHeight & " pitch=" & d.lPitch & _
      " caps=" & Hex(d.ddsCaps.lCaps) & " bpp=" & d.ddpfPixelFormat.lRGBBitCount & _
      " pf=" & Hex(d.ddpfPixelFormat.lFlags) & " r=" & Hex(d.ddpfPixelFormat.lRBitMask) & _
      " g=" & Hex(d.ddpfPixelFormat.lGBitMask) & " b=" & Hex(d.ddpfPixelFormat.lBBitMask)
End Sub

Sub Present()
    Dim r As RECT
    If back Is Nothing Then Exit Sub
    dx.GetWindowRect Picture1.hWnd, r
    prim.Blt r, back, rs, DDBLT_WAIT
End Sub

Private Sub Form_Load()
    Dim d As DDSURFACEDESC2, r As RECT, e As Long, ck As DDCOLORKEY
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Me.Move 0, 0, 4800 + 120, 3600 + 420
    Me.Show
    DoEvents
    L "tick type=" & TypeName(dx.TickCount)
    Set dd = dx.DirectDrawCreate("")
    dd.SetCooperativeLevel Me.hWnd, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS
    d.ddsCaps.lCaps = DDSCAPS_PRIMARYSURFACE
    Set prim = dd.CreateSurface(d)
    Set clip = dd.CreateClipper(0)
    clip.SetHWnd Picture1.hWnd
    prim.SetClipper clip
    prim.GetSurfaceDesc d
    Desc "prim", d
    Dim d2 As DDSURFACEDESC2
    d2.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d2.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_SYSTEMMEMORY
    d2.lWidth = 160: d2.lHeight = 120
    Set back = dd.CreateSurface(d2)
    Desc "back-in", d2
    back.GetSurfaceDesc d2
    Desc "back", d2
    rs.Right = 160: rs.Bottom = 120
    back.BltColorFill rs, &H203040
    r.Left = 10: r.Top = 10: r.Right = 60: r.Bottom = 50
    back.BltColorFill r, &HFF0000
    r.Left = 70: r.Top = 10: r.Right = 120: r.Bottom = 50
    back.BltColorFill r, &HFF00&
    r.Left = 10: r.Top = 60: r.Right = 60: r.Bottom = 100
    back.BltColorFill r, &HFF&
    back.SetForeColor RGB(255, 255, 0)
    back.DrawLine 0, 0, 159, 119
    back.SetFillStyle 1
    back.DrawBox 80, 60, 150, 110
    back.DrawCircle 40, 80, 15
    back.SetFontTransparency True
    back.SetForeColor RGB(255, 255, 255)
    back.DrawText 70, 60, "Hello DX7", False
    ' errors
    On Error Resume Next
    r.Left = 50: r.Top = 10: r.Right = 10: r.Bottom = 50
    back.BltColorFill r, 0
    L "badrect err=" & Hex(Err.Number) & " " & Err.Description: Err.Clear
    Dim d3 As DDSURFACEDESC2
    d3.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d3.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN
    Dim s3 As DirectDrawSurface7
    Set s3 = dd.CreateSurface(d3)
    L "zero create err=" & Hex(Err.Number) & " " & Err.Description & " nothing=" & (s3 Is Nothing): Err.Clear
    e = back.BltColorFill(rs, &H123456)
    L "bltcolorfill ret=" & e
    back.BltColorFill rs, &H203040
    r.Left = 10: r.Top = 10: r.Right = 60: r.Bottom = 50
    back.BltColorFill r, &HFF0000
    On Error GoTo 0
    ' lock
    Dim dl As DDSURFACEDESC2
    back.Lock rs, dl, DDLOCK_WAIT, 0
    L "lock px(15,15)=" & Hex(back.GetLockedPixel(15, 15)) & " px(0,0)=" & Hex(back.GetLockedPixel(0, 0))
    Desc "lock", dl
    back.Unlock rs
    back.SetForeColor RGB(255, 255, 255)
    back.DrawText 20, 104, "lb", False
    ck.low = 0: ck.high = 0
    back.SetColorKey DDCKEY_SRCBLT, ck
    dx.GetWindowRect Picture1.hWnd, r
    L "pic rect " & r.Left & "," & r.Top & "," & r.Right & "," & r.Bottom
    e = prim.Blt(r, back, rs, DDBLT_WAIT)
    L "blt ret=" & e
    Close #f
    Open App.Path & "\ready.txt" For Output As #f: Close #f
End Sub

Private Sub Picture1_Paint()
    Present
End Sub
