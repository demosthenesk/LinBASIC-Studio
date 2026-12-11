VERSION 5.00
Object = "{EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}#1.1#0"; "ieframe.dll"
Begin VB.Form Form1 
   Caption         =   "w34b"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   250
      Left            =   5400
      Top             =   3900
   End
   Begin SHDocVwCtl.WebBrowser WebBrowser1 
      Height          =   3735
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   5775
      ExtentX         =   10186
      ExtentY         =   6588
      ViewMode        =   0
      Offline         =   0
      Silent          =   0
      RegisterAsBrowser=   0
      RegisterAsDropTarget=   1
      AutoArrange     =   0   'False
      NoClientEdge    =   0   'False
      AlignLeft       =   0   'False
      NoWebView       =   0   'False
      HideFileNames   =   0   'False
      SingleClick     =   0   'False
      SingleSelection =   0   'False
      NoFolders       =   0   'False
      Transparent     =   0   'False
      ViewID          =   "{0057D0E0-3573-11CF-AE69-08002B2E1262}"
      Location        =   ""
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' f_web34b (w34b) - Phase 34: forms of a page that send themselves in the WebBrowser, as VB6 with Internet Explorer (oracle
' VB-TESTS/DEV-34/w34b): submit of a POST form, its submit button, submit of a GET form, its submit button.
Dim nStep As Integer, waitDC As Boolean, ticks As Integer, srv As String
Dim skipTitle As Boolean   ' (IE's first TitleChange of a page of HTTP that the program navigates to: the title before it, its address or its
'  own title, by timing - in VB6 too: not written)
Dim ie As Object

Private Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_web34b.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Norm(ByVal s As String) As String
    s = Replace(s, App.Path, "<app>", , , vbTextCompare)
    s = Replace(s, Replace(App.Path, "\", "/"), "<app>", , , vbTextCompare)
    s = Replace(s, "http://" & srv & ":47130", "<srv>", , , vbTextCompare)
    Norm = Replace(s, "\", "/")
End Function

Private Function Loc() As String
    Dim u As String
    u = WebBrowser1.LocationURL
    If InStrRev(u, "/") > 0 And Left$(u, 6) <> "about:" Then u = Mid$(u, InStrRev(u, "/") + 1)
    Loc = u
End Function

Private Function Q(ByVal s As String) As String
    s = Replace(s, vbCrLf, "\n")
    s = Replace(s, vbCr, "\r")
    s = Replace(s, vbLf, "\n")
    Q = "[" & s & "]"
End Function

Private Sub NavTo(ByVal url As String)
    waitDC = True: ticks = 0
    WebBrowser1.Navigate url
End Sub

Private Sub LogEcho()
    Dim d As Object
    Set d = WebBrowser1.Document
    Log "echo m=" & d.getElementById("m").innerText & " b=" & d.getElementById("b").innerText & " ct=" & d.getElementById("ct").innerText & " q=" & d.getElementById("q").innerText
End Sub

Private Sub Form_Load()
    Dim f As Integer
    On Error Resume Next
    Kill App.Path & "\expected\f_web34b.txt"
    srv = "127.0.0.1"
    Err.Clear
    f = FreeFile
    Open App.Path & "\server.txt" For Input As #f
    If Err.Number = 0 Then Line Input #f, srv: Close #f
    Err.Clear
    On Error GoTo 0
    NavTo "http://" & srv & ":47130/form"
    Timer1.Enabled = True
End Sub

Private Sub Timer1_Timer()
    If waitDC Then
        ticks = ticks + 1
        If ticks < 60 Then Exit Sub
        Log "timeout at step " & nStep
        waitDC = False
    End If
    On Error GoTo bad
    nStep = nStep + 1
    Select Case nStep
    Case 1
        Log "form title=" & WebBrowser1.Document.Title & " forms=" & WebBrowser1.Document.Forms.length
        waitDC = True: ticks = 0
        WebBrowser1.Document.Forms("fp").submit
    Case 3, 7, 11, 15, 19
        LogEcho
        If nStep < 19 Then NavTo "http://" & srv & ":47130/form"
    Case 5
        waitDC = True: ticks = 0
        WebBrowser1.Document.getElementById("sb").Click
    Case 9
        waitDC = True: ticks = 0
        WebBrowser1.Document.Forms("fg").submit
    Case 13
        waitDC = True: ticks = 0
        WebBrowser1.Document.getElementById("gb").Click
    Case 17
        waitDC = True: ticks = 0
        WebBrowser1.Document.getElementById("ln").Click
    Case 21
        Log "end"
        Timer1.Enabled = False
        Unload Me
    End Select
    Exit Sub
bad:
    Log "error step " & nStep & ": " & Err.Number & " " & Err.Description
    Resume Next
End Sub

Private Sub WebBrowser1_BeforeNavigate2(ByVal pDisp As Object, URL As Variant, Flags As Variant, TargetFrameName As Variant, PostData As Variant, Headers As Variant, Cancel As Boolean)
    Dim pd As String
    If Not IsEmpty(PostData) Then pd = StrConv(PostData, vbUnicode)
    Log "BeforeNavigate2 " & Norm(URL) & " flags=" & Flags & " target=[" & TargetFrameName & "] post=" & Q(pd) & " headers=" & Q(Norm(Headers)) & " top=" & (pDisp Is WebBrowser1.Object)
    skipTitle = (LCase$(Left$(URL, 4)) = "http" And Flags = 256)
End Sub

Private Sub WebBrowser1_NavigateComplete2(ByVal pDisp As Object, URL As Variant)
    Log "NavigateComplete2 " & Norm(URL) & " loc=" & Loc()
End Sub

Private Sub WebBrowser1_DocumentComplete(ByVal pDisp As Object, URL As Variant)
    Log "DocumentComplete " & Norm(URL) & " loc=" & Loc() & " name=" & Norm(WebBrowser1.LocationName) & " rs=" & WebBrowser1.ReadyState & " busy=" & WebBrowser1.Busy & " top=" & (pDisp Is WebBrowser1.Object)
    If pDisp Is WebBrowser1.Object Then waitDC = False
End Sub

Private Sub WebBrowser1_NavigateError(ByVal pDisp As Object, URL As Variant, Frame As Variant, StatusCode As Variant, Cancel As Boolean)
    Log "NavigateError " & Norm(URL) & " frame=[" & Frame & "] status=" & StatusCode
End Sub

Private Sub WebBrowser1_NewWindow2(ppDisp As Object, Cancel As Boolean)
    Log "NewWindow2 ppDisp is Nothing=" & (ppDisp Is Nothing) & " loc=" & Loc()
    Cancel = True
    waitDC = False
End Sub

Private Sub WebBrowser1_TitleChange(ByVal Text As String)
    If skipTitle Then skipTitle = False: Exit Sub
    Log "TitleChange " & Norm(Text)
End Sub
