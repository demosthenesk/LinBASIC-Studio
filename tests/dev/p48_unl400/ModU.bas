Attribute VB_Name = "ModU"
Option Explicit
' Phase 48 oracle: the startup form unloads itself, its Form_Unload loads and shows another form, which later shows
' the first one modally (PSC hari-krishnan Mandelbrot: frmHowTo -> frmMain -> frmHowTo.Show vbModal, 400 here)
Public gRound As Integer
Public gLog As String
Public Sub Lg(ByVal s As String)
    gLog = gLog & s & vbCrLf
End Sub
