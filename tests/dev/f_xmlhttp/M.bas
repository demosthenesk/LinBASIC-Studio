Attribute VB_Name = "M"
Option Explicit
' XMLHTTP and ServerXMLHTTP of MSXML (late bound, as the programs of the corpus use them; on Linux the runtime's own:
' runtime/xmlhttp.c) against tests/dev/inet_server.py: open, send (String, Byte array), setRequestHeader, status,
' statusText, readyState, responseText (charsets), responseBody, responseXML, getResponseHeader,
' getAllResponseHeaders, abort, credentials, redirects, the errors. server.txt next to the program: the address of
' the HTTP server.

Dim gHost As String

Private Sub L(ByVal s As String)
    Dim f As Integer
    If gHost <> "" Then s = Replace(s, gHost, "<server>")
    f = FreeFile
    Open App.Path & "\expected\f_xmlhttp.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Vis(ByVal s As String) As String
    Dim i As Long, c As Long, r As String
    For i = 1 To Len(s)
        c = AscW(Mid$(s, i, 1)) And &HFFFF&
        If c = 13 Then
            r = r & "\r"
        ElseIf c = 10 Then
            r = r & "\n"
        ElseIf c = 0 Then
            r = r & "\0"
        ElseIf c < 32 Or c > 126 Then
            r = r & "\u" & Right$("000" & Hex$(c), 4)
        Else
            r = r & Mid$(s, i, 1)
        End If
    Next
    Vis = r
End Function

Private Function U(ByVal p As String) As String
    U = "http://" & gHost & ":47120" & p
End Function

Private Sub E(ByVal what As String)
    L "  " & what & ": err " & Err.Number & " " & Vis(Err.Description)
    Err.Clear
End Sub

' a request and what it gives
Private Sub Req(ByVal progid As String, ByVal verb As String, ByVal path As String, Optional body As Variant, _
                Optional ByVal user As String = "", Optional ByVal pass As String = "")
    Dim x As Object, v As Variant, s As String
    On Error Resume Next
    Set x = CreateObject(progid)
    If Err.Number Then E "CreateObject " & progid: Exit Sub
    L progid & " " & verb & " " & path & IIf(user <> "", " as " & user & "/" & pass, "")
    If user <> "" Then
        x.open verb, U(path), False, user, pass
    Else
        x.open verb, U(path), False
    End If
    If Err.Number Then E "open"
    L "  after open readyState " & x.readyState
    If IsMissing(body) Then x.send Else x.send body
    If Err.Number Then E "send"
    L "  readyState " & x.readyState & " status " & x.Status & " [" & x.statusText & "]"
    If Err.Number Then E "status"
    s = x.responseText
    If Err.Number Then E "responseText" Else L "  text " & Len(s) & ": " & Vis(s)
    v = x.responseBody
    If Err.Number Then
        E "responseBody"
    Else
        L "  body " & TypeName(v) & " " & VarType(v) & " " & (UBound(v) - LBound(v) + 1) & " from " & LBound(v)
    End If
    If Err.Number Then E "responseBody bounds"
    L "  Content-Type [" & x.getResponseHeader("Content-Type") & "] X-Test [" & x.getResponseHeader("x-test") & "]"
    If Err.Number Then E "getResponseHeader"
    s = x.getResponseHeader("X-None")
    If Err.Number Then E "getResponseHeader X-None" Else L "  X-None [" & s & "]"
End Sub

' the lines of /echo that do not depend on the computer
Private Sub Echo(ByVal progid As String, ByVal verb As String, body As Variant, ByVal ctype As String)
    Dim x As Object, a() As String, i As Long, k As String
    On Error Resume Next
    Set x = CreateObject(progid)
    x.open verb, U("/echo?q=1"), False
    x.setRequestHeader "X-Mine", "mine"
    If ctype <> "" Then x.setRequestHeader "Content-Type", ctype
    If IsEmpty(body) Then x.send Else x.send body
    If Err.Number Then E "send"
    L progid & " echo " & verb & " " & TypeName(body) & " " & ctype
    If x.readyState <> 4 Then L "  readyState " & x.readyState: Err.Clear: Exit Sub
    a = Split(x.responseText, vbCrLf)
    For i = 0 To UBound(a)
        k = LCase$(Left$(a(i), InStr(a(i) & ":", ":") - 1))
        If i = 0 Or k = "content-type" Or k = "content-length" Or k = "x-mine" Or Left$(a(i), 5) = "<body" Then
            L "  " & Vis(a(i))
        End If
    Next
End Sub

Sub Main()
    Dim f As Integer, x As Object, v As Variant, b() As Byte, s As String, d As Object, i As Long, p As Variant
    gHost = "127.0.0.1"
    If Dir(App.Path & "\server.txt") <> "" Then
        f = FreeFile
        Open App.Path & "\server.txt" For Input As #f
        Line Input #f, gHost
        gHost = Trim$(gHost)
        Close #f
    End If
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(App.Path & "\expected\f_xmlhttp.txt") <> "" Then Kill App.Path & "\expected\f_xmlhttp.txt"

    For Each p In Array("Microsoft.XMLHTTP", "MSXML2.ServerXMLHTTP")
        ' before open, before send
        On Error Resume Next
        Set x = CreateObject(p)
        L p & " new: readyState " & x.readyState
        s = x.Status: E "status before open"
        s = x.statusText: E "statusText before open"
        s = x.responseText: E "responseText before open"
        v = x.responseBody: E "responseBody before open"
        s = x.getAllResponseHeaders: E "getAllResponseHeaders before open"
        x.send: E "send before open"
        x.setRequestHeader "A", "b": E "setRequestHeader before open"
        x.open "GET", U("/hello.txt"), False
        L "  open: readyState " & x.readyState
        s = x.Status: E "status before send"
        s = x.responseText: E "responseText before send"
        x.send
        L "  sent: readyState " & x.readyState & " status " & x.Status
        x.setRequestHeader "A", "b": E "setRequestHeader after send"
        x.send: E "send again"
        L "  all headers: " & Vis(x.getAllResponseHeaders)
        x.abort
        L "  abort: readyState " & x.readyState
        s = x.Status: E "status after abort"
        x.open "GET", U("/hello.txt"), False
        x.send
        L "  open again: status " & x.Status & " " & Vis(x.responseText)
        E "open again"
        L "  TypeName " & TypeName(x)
        x.open "GET", U("/headers"), False
        x.send
        L "  /headers: " & Vis(x.getAllResponseHeaders)
        L "  Set-Cookie [" & x.getResponseHeader("set-cookie") & "] X-A [" & x.getResponseHeader("X-A") & "] Location [" & _
          x.getResponseHeader("Location") & "]"
        E "headers"
        On Error GoTo 0

        Req p, "GET", "/hello.txt"
        Req p, "GET", "/missing"
        Req p, "GET", "/redirect"
        Req p, "GET", "/empty"
        Req p, "GET", "/error"
        Req p, "HEAD", "/hello.txt"
        Req p, "GET", "/greek"
        Req p, "GET", "/utf8"
        Req p, "GET", "/utf8bom"
        Req p, "GET", "/latin"
        Req p, "GET", "/bin"
        ' (/auth without a user: XMLHTTP of Windows asks for one in a dialog of its own)
        If p <> "Microsoft.XMLHTTP" Then Req p, "GET", "/auth"
        Req p, "GET", "/auth", , "vb", "six"

        ' responseBody of /bin
        On Error Resume Next
        Set x = CreateObject(p)
        x.open "GET", U("/bin"), False
        x.send
        b = x.responseBody
        s = ""
        For i = LBound(b) To UBound(b)
            s = s & Right$("0" & Hex$(b(i)), 2)
        Next
        L "  /bin bytes " & s
        If Err.Number Then E "bin"

        ' responseXML
        x.open "GET", U("/xml"), False
        x.send
        Set d = x.responseXML
        If Err.Number Then E "responseXML"
        L "  xml: " & TypeName(d) & " [" & d.documentElement.nodeName & "] items " & d.getElementsByTagName("item").length & _
          " a=" & d.documentElement.getAttribute("a") & " parseError " & d.parseError.errorCode
        If Err.Number Then E "xml"
        L "  xml text: " & Vis(d.xml)
        x.open "GET", U("/badxml"), False
        x.send
        Set d = x.responseXML
        L "  badxml: " & TypeName(d) & " root " & (d.documentElement Is Nothing) & " parseError " & Hex$(d.parseError.errorCode) & _
          " [" & Vis(d.parseError.reason) & "]"
        If Err.Number Then E "badxml"
        x.open "GET", U("/hello.txt"), False
        x.send
        Set d = x.responseXML
        L "  text as xml: " & TypeName(d) & " root " & (d.documentElement Is Nothing) & " parseError " & Hex$(d.parseError.errorCode)
        If Err.Number Then E "text as xml"

        ' bodies and headers that go out
        Echo p, "POST", "a=1&b=two", ""
        Echo p, "POST", "a=1&b=two", "application/x-www-form-urlencoded"
        Echo p, "POST", ChrW(&H39A) & ChrW(&H3B1) & ChrW(&H3BB) & ChrW(&H3B7) & ChrW(&H3BC) & ChrW(&H3AD) & ChrW(&H3C1) & ChrW(&H3B1), ""
        ' a Byte array by value or in a Variant (MSXML of Windows refuses an array by reference: x.send b with
        ' b() As Byte gives E_FAIL there; LinBASIC's sends it)
        b = StrConv("bytes", vbFromUnicode)
        v = b
        Echo p, "PUT", v, "application/octet-stream"
        For i = 2 To 3
            Set x = CreateObject(p)
            x.open "PUT", U("/echo"), False
            If i = 2 Then x.send (b)
            If i = 3 Then v = b: x.send v
            If Err.Number Then E "bytes " & i
            L "  bytes " & i & ": readyState " & x.readyState
            If x.readyState = 4 Then L "  " & Vis(Mid$(x.responseText, InStr(x.responseText, "<body")))
            Err.Clear
        Next
        Echo p, "POST", 42, ""
        Echo p, "GET", Empty, ""
        Echo p, "DELETE", Empty, ""

        ' a server that is not there
        Set x = CreateObject(p)
        x.open "GET", "http://" & gHost & ":47199/", False
        x.send
        E "no server"
        L "  no server: readyState " & x.readyState
        L "  no server: status " & x.Status: E "no server status"
        L "  no server: text [" & x.responseText & "]": E "no server responseText"
        L "  no server: headers [" & x.getAllResponseHeaders & "]": E "no server headers"
        x.open "GET", "nothing://what", False
        E "bad url open"
        x.send
        E "bad url send"
        x.open "BAD VERB", U("/hello.txt"), False
        E "bad verb"
        On Error GoTo 0
    Next

    ' ServerXMLHTTP: timeouts, waitForResponse, options
    On Error Resume Next
    Set x = CreateObject("MSXML2.ServerXMLHTTP")
    x.setTimeouts 5000, 5000, 5000, 1000
    x.open "GET", U("/slow"), False
    x.send
    E "slow with 1 s"
    L "  slow: readyState " & x.readyState
    Set x = CreateObject("MSXML2.ServerXMLHTTP")
    x.open "GET", U("/slow"), True
    x.send
    L "  async sent: readyState " & x.readyState
    L "  waitForResponse(10) " & x.waitForResponse(10)
    L "  async: readyState " & x.readyState & " status " & x.Status & " " & x.responseText
    E "async"
    L "  getOption(-1) " & x.getOption(-1): E "getOption(-1)"
    L "  getOption(2) " & x.getOption(2): E "getOption(2)"
    x.setOption 2, 13056: E "setOption(2)"
    L "  getOption(2) " & x.getOption(2): E "getOption(2) again"

    ' XMLHTTP asynchronous
    Set x = CreateObject("Microsoft.XMLHTTP")
    x.open "GET", U("/hello.txt"), True
    x.send
    i = 0
    Do While x.readyState <> 4 And i < 500
        DoEvents
        i = i + 1
    Loop
    L "XMLHTTP async: readyState " & x.readyState & " status " & x.Status & " " & Vis(x.responseText)
    E "XMLHTTP async"
    L "done"
End Sub
