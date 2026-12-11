VERSION 5.00
Object = "{EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}#1.1#0"; "ieframe.dll"
Begin VB.Form Form1 
   Caption         =   "w34"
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
' w34 - Phase 34: the WebBrowser control as VB6 with Internet Explorer (oracle VB-TESTS/DEV-34): Navigate2 with
' PostData / Headers, NavigateError, NewWindow2, TitleChange, Silent, Offline, QueryStatusWB / ExecWB (zoom),
' Refresh2, Stop, the Document (MSHTML): title, URL, body, all, getElementById, getElementsByTagName, forms,
' innerHTML / innerText / outerHTML, value, checked, selectedIndex, click, style, createElement, appendChild,
' links, parentWindow.execScript; InternetExplorer.Application.
Dim nStep As Integer, waitDC As Boolean, ticks As Integer, srv As String
Dim skipTitle As Boolean   ' (IE's first TitleChange of a page of HTTP that the program navigates to: the title before it, its address or its
'  own title, by timing - in VB6 too: not written)
Dim ie As Object

Private Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_web34.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Norm(ByVal s As String) As String
    s = Replace(s, App.Path, "<app>", , , vbTextCompare)
    s = Replace(s, Replace(App.Path, "\", "/"), "<app>", , , vbTextCompare)
    s = Replace(s, Replace(Replace(App.Path, "\", "/"), " ", "%20"), "<app>", , , vbTextCompare)
    s = Replace(s, "http://" & srv & ":47130", "<srv>", , , vbTextCompare)
    s = Replace(s, "file:///<app>", "file://<app>")   ' Linux paths begin with /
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

Private Sub Form_Load()
    Dim f As Integer
    On Error Resume Next
    Kill App.Path & "\expected\f_web34.txt"
    srv = "127.0.0.1"
    Err.Clear
    f = FreeFile
    Open App.Path & "\server.txt" For Input As #f
    If Err.Number = 0 Then Line Input #f, srv: Close #f
    Err.Clear
    On Error GoTo 0
    Log "Load silent=" & WebBrowser1.Silent & " offline=" & WebBrowser1.Offline & " rs=" & WebBrowser1.ReadyState
    NavTo App.Path & "\p34a.html"
    Timer1.Enabled = True
End Sub

Private Sub Timer1_Timer()
    Dim d As Object, e As Object, v As Variant, b() As Byte, h As String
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
        Set d = WebBrowser1.Document
        Log "doc " & TypeName(d) & " title=" & d.Title & " url=" & Norm(d.URL) & " rs=" & d.ReadyState
        Log "body " & d.body.tagName & " id=" & d.body.id & " all=" & d.All.length
        Set e = d.getElementById("h")
        Log "h tag=" & e.tagName & " innerText=" & Q(e.innerText) & " innerHTML=" & Q(e.innerHTML)
        Log "p1 outerHTML=" & Q(d.getElementById("p1").outerHTML) & " class=" & d.getElementById("p1").className & " title=" & d.getElementById("p1").Title
        Log "p1 getAttribute(title)=" & d.getElementById("p1").getAttribute("title")
        Log "P count=" & d.getElementsByTagName("P").length & " p count=" & d.getElementsByTagName("p").length & " first=" & d.getElementsByTagName("p")(0).id & " item(1)=" & d.getElementsByTagName("p").Item(1).id
        Log "nope is Nothing=" & (d.getElementById("nope") Is Nothing)
        Log "forms=" & d.Forms.length & " f1 name=" & d.Forms(0).Name & " elements=" & d.Forms(0).elements.length & " by name=" & d.Forms("f1").id
        Log "t1 value=" & d.getElementById("t1").Value & " type=" & d.getElementById("t1").Type
        d.getElementById("t1").Value = "xyz"
        Log "t1 value now=" & d.getElementById("t1").Value & " form field=" & d.Forms(0).t1.Value
        Log "c1 checked=" & d.getElementById("c1").Checked & " s1 value=" & d.getElementById("s1").Value & " selectedIndex=" & d.getElementById("s1").selectedIndex
        d.getElementById("s1").selectedIndex = 0
        Log "s1 value now=" & d.getElementById("s1").Value
        d.getElementById("btn").Click
        Log "after click out=" & Q(d.getElementById("out").innerHTML)
        d.parentWindow.execScript "bump(); bump();", "JScript"
        Log "after execScript out=" & Q(d.getElementById("out").innerText)
        d.getElementById("p2").innerHTML = "<i>new</i> text"
        Log "p2 innerText=" & Q(d.getElementById("p2").innerText) & " outerHTML=" & Q(d.getElementById("p2").outerHTML)
        d.getElementById("p2").innerText = "plain <b>"
        Log "p2 innerHTML=" & Q(d.getElementById("p2").innerHTML)
        Set e = d.createElement("DIV")
        e.id = "made"
        e.innerText = "made here"
        d.body.appendChild e
        Log "made=" & d.getElementById("made").innerText & " parent=" & d.getElementById("made").parentElement.tagName & " all=" & d.All.length
        d.getElementById("p1").Style.Color = "red"
        Log "p1 style.color=" & d.getElementById("p1").Style.Color
        Log "links=" & d.links.length & " href=" & Norm(d.links(0).href) & " text=" & d.links(0).innerText
        Log "h children=" & d.getElementById("h").children.length & " b=" & d.getElementById("h").children(0).innerText
        d.Title = "Changed"
        Log "title now=" & d.Title & " LocationName=" & WebBrowser1.LocationName
        Log "QueryStatusWB print=" & WebBrowser1.QueryStatusWB(OLECMDID_PRINT) & " saveas=" & WebBrowser1.QueryStatusWB(OLECMDID_SAVEAS) & " zoom=" & WebBrowser1.QueryStatusWB(OLECMDID_ZOOM) & " stop=" & WebBrowser1.QueryStatusWB(OLECMDID_STOP) & " refresh=" & WebBrowser1.QueryStatusWB(OLECMDID_REFRESH)
        WebBrowser1.ExecWB OLECMDID_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, Null, v
        Log "zoom get=" & v
        WebBrowser1.ExecWB OLECMDID_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, 4, Null
        WebBrowser1.ExecWB OLECMDID_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, Null, v
        Log "zoom set 4 -> " & v
        WebBrowser1.ExecWB OLECMDID_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, 2, Null
        WebBrowser1.Silent = True: WebBrowser1.Offline = True
        Log "silent=" & WebBrowser1.Silent & " offline=" & WebBrowser1.Offline
        WebBrowser1.Silent = False: WebBrowser1.Offline = False
        Log "step 1 done busy=" & WebBrowser1.Busy & " rs=" & WebBrowser1.ReadyState
        waitDC = True: ticks = 0
        WebBrowser1.Document.getElementById("lnk").Click
    Case 2
        Log "B: " & WebBrowser1.Document.getElementById("q").innerText & " loc=" & Loc()
        NavTo App.Path & "\p34a.html"
    Case 3
        waitDC = True: ticks = 0
        WebBrowser1.Document.getElementById("pop").Click
    Case 4
        Log "after popup loc=" & Loc()
        h = "Content-Type: application/x-www-form-urlencoded" & vbCrLf & "X-Test: 34" & vbCrLf
        b = StrConv("a=1&b=two", vbFromUnicode)
        waitDC = True: ticks = 0
        WebBrowser1.Navigate2 "http://" & srv & ":47130/echo?q=5", 0, "", b, h
    Case 5
        Set d = WebBrowser1.Document
        Log "echo m=" & d.getElementById("m").innerText & " b=" & d.getElementById("b").innerText & " x=" & d.getElementById("x").innerText & " ct=" & d.getElementById("ct").innerText & " q=" & d.getElementById("q").innerText
        waitDC = True: ticks = 0
        WebBrowser1.Navigate "http://" & srv & ":47130/echo", , , , "X-Test: get" & vbCrLf
    Case 6
        Set d = WebBrowser1.Document
        Log "echo m=" & d.getElementById("m").innerText & " b=" & Q(d.getElementById("b").innerText) & " x=" & d.getElementById("x").innerText
        NavTo "http://" & srv & ":47130/missing"
    Case 7
        Log "after missing loc=" & Norm(WebBrowser1.LocationURL)
        NavTo App.Path & "\p34b.html"
    Case 8
        waitDC = True: ticks = 0
        WebBrowser1.Refresh2 3
        Log "after Refresh2 busy=" & WebBrowser1.Busy
        waitDC = False
    Case 9
        WebBrowser1.Stop
        Log "after Stop busy=" & WebBrowser1.Busy & " rs=" & WebBrowser1.ReadyState
        Set ie = CreateObject("InternetExplorer.Application")
        Log "ie " & TypeName(ie) & " visible=" & ie.Visible & " busy=" & ie.Busy & " rs=" & ie.ReadyState & " loc=[" & ie.LocationURL & "]"
        Log "ie document " & TypeName(ie.Document)
        ie.Navigate App.Path & "\p34b.html"
    Case 10 To 59
        If Not ie.Busy And ie.ReadyState = 4 And ie.LocationURL <> "" Then
            Log "ie rs=" & ie.ReadyState & " busy=" & ie.Busy & " name=" & ie.LocationName & " loc=" & Norm(ie.LocationURL) & " title=" & ie.Document.Title & " q=" & ie.Document.getElementById("q").innerText
            Log "ie silent=" & ie.Silent & " toolbar=" & ie.ToolBar & " statusbar=" & ie.StatusBar
            ie.Quit
            Set ie = Nothing
            nStep = 60
        End If
    Case 61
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
    Log "BeforeNavigate2 " & Norm(URL) & " flags=" & Flags & " target=[" & TargetFrameName & "] post=" & Q(pd) & " headers=" & Q(Headers) & " top=" & (pDisp Is WebBrowser1.Object)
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
