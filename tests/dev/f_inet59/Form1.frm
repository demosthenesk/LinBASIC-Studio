VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "f_inet59"
   ClientHeight    =   1200
   ClientLeft      =   60
   ClientTop       =   348
   ClientWidth     =   3600
   LinkTopic       =   "Form1"
   ScaleHeight     =   1200
   ScaleWidth      =   3600
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   30000
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 59: wqweto's cHttpRequest (InitAddressOfMethod for its reader) and cRateLimiter (InitAddressOfMethod and the
' FireOnce timer thunk of 27.3.2019) of VbAsyncSocket (MIT licence, LICENSE-VbAsyncSocket.txt) against the HTTP server
' of tests/dev/inet_server.py (server.txt: its address)
Private WithEvents m_oDown As cHttpDownload
Attribute m_oDown.VB_VarHelpID = -1
Private m_oLimiter As cRateLimiter
Private m_sServer As String
Private m_dStart As Double
Private m_bDone As Boolean

Private Sub LogLine(s As String)
    Dim f As Integer
    If Dir$(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    f = FreeFile
    Open App.Path & "\expected\f_inet59.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Url(sPath As String) As String
    Url = "http://" & m_sServer & ":47120" & sPath
End Function

Private Sub Form_Load()
    Dim f As Integer, r As cHttpRequest, b() As Byte, i As Long, lSum As Long
    On Error GoTo EH
    f = FreeFile
    Open App.Path & "\server.txt" For Input As #f
    Line Input #f, m_sServer
    Close #f
    m_sServer = Trim$(m_sServer)
    Set r = New cHttpRequest
    r.Open_ "GET", Url("/hello.txt"), False
    r.Send
    LogLine "hello: " & r.Status & " " & r.StatusText
    LogLine "text: " & Replace(r.ResponseText, vbCrLf, "|")
    LogLine "X-Test: " & r.GetResponseHeader("X-Test")
    Set r = New cHttpRequest
    r.Open_ "GET", Url("/big"), False
    r.Send
    b = r.ResponseBody
    For i = 0 To UBound(b): lSum = (lSum * 31 + b(i)) Mod 1000003: Next
    LogLine "big: " & r.Status & " " & (UBound(b) + 1) & " bytes, sum " & lSum
    Set r = New cHttpRequest
    r.Open_ "GET", Url("/missing"), False
    r.Send
    LogLine "missing: " & r.Status & " " & r.ResponseText
    Set m_oDown = New cHttpDownload
    On Error Resume Next
    Kill App.Path & "\big.bin"
    On Error GoTo EH
    m_oDown.DownloadFile Url("/big"), App.Path & "\big.bin"
    Exit Sub
EH:
    LogLine "error " & Err.Number & " " & Err.Description
    Finish
End Sub

Private Sub m_oDown_OperationStart()
    m_dStart = Timer
    Set m_oLimiter = New cRateLimiter
    LogLine "rate limiter: " & m_oLimiter.Init(m_oDown.Socket, 40000)
End Sub

Private Sub m_oDown_DownloadComplete(ByVal LocalFileName As String)
    Dim d As Double
    d = Timer - m_dStart
    LogLine "download: " & FileLen(LocalFileName) & " bytes"
    LogLine "limited to 40000 bytes a second (2 s or more): " & (d >= 2)
    LogLine "not too slow (less than 10 s): " & (d < 10)
    Finish
End Sub

Private Sub m_oDown_OperationError(ByVal Number As Long, ByVal Description As String, ByVal Source As String)
    LogLine "download error " & Number & " " & Description
    Finish
End Sub

Private Sub Timer1_Timer()
    LogLine "timeout"
    Finish
End Sub

Private Sub Finish()
    If m_bDone Then Exit Sub
    m_bDone = True
    Timer1.Enabled = False
    Set m_oLimiter = Nothing
    LogLine "end"
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Set m_oDown = Nothing
End Sub
