Attribute VB_Name = "M"
Option Explicit
' XMLHTTP and ServerXMLHTTP early bound (a reference to Microsoft XML, v3.0): New, typed variables, TypeOf, TypeName,
' a DOMDocument as the body of send; against tests/dev/inet_server.py (server.txt: its address).

Dim gHost As String

Private Sub L(ByVal s As String)
    Dim f As Integer
    If gHost <> "" Then s = Replace(s, gHost, "<server>")
    f = FreeFile
    Open App.Path & "\expected\f_xmlhttp2.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Vis(ByVal s As String) As String
    s = Replace(s, vbCrLf, "\r\n")
    s = Replace(s, vbCr, "\r")
    Vis = Replace(s, vbLf, "\n")
End Function

Private Sub E(ByVal what As String)
    L "  " & what & ": err " & Err.Number & " " & Vis(Err.Description)
    Err.Clear
End Sub

Sub Main()
    Dim f As Integer, a As New MSXML2.XMLHTTP, b As MSXML2.ServerXMLHTTP30, c As XMLHTTP30, d As DOMDocument30, o As Object
    Dim r As IXMLHTTPRequest, s As String
    gHost = "127.0.0.1"
    If Dir(App.Path & "\server.txt") <> "" Then
        f = FreeFile
        Open App.Path & "\server.txt" For Input As #f
        Line Input #f, gHost
        gHost = Trim$(gHost)
        Close #f
    End If
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(App.Path & "\expected\f_xmlhttp2.txt") <> "" Then Kill App.Path & "\expected\f_xmlhttp2.txt"
    On Error Resume Next

    L "As New XMLHTTP: " & TypeName(a) & " readyState " & a.readyState
    a.open "GET", "http://" & gHost & ":47120/hello.txt", False
    a.send
    L "  " & a.Status & " " & Vis(a.responseText)
    E "a"
    Set b = New ServerXMLHTTP30
    L "ServerXMLHTTP30: " & TypeName(b)
    b.open "POST", "http://" & gHost & ":47120/echo", False
    Set d = New DOMDocument30
    d.loadXML "<doc><a>1</a></doc>"
    b.send d
    s = b.responseText
    L "  " & b.Status & " " & Vis(Mid$(s, InStr(s, "<body")))
    E "b"
    Set c = New XMLHTTP30
    L "XMLHTTP30: " & TypeName(c)
    L "TypeOf a Is XMLHTTP " & (TypeOf a Is XMLHTTP) & ", Is IXMLHTTPRequest " & (TypeOf a Is IXMLHTTPRequest) & _
      ", Is ServerXMLHTTP " & (TypeOf a Is ServerXMLHTTP)
    L "TypeOf b Is ServerXMLHTTP30 " & (TypeOf b Is ServerXMLHTTP30) & ", Is IXMLHTTPRequest " & (TypeOf b Is IXMLHTTPRequest) & _
      ", Is IServerXMLHTTPRequest " & (TypeOf b Is IServerXMLHTTPRequest)
    Set r = b
    L "As IXMLHTTPRequest: " & TypeName(r)
    Set o = CreateObject("MSXML2.XMLHTTP.3.0")
    L "TypeOf CreateObject Is XMLHTTP " & (TypeOf o Is XMLHTTP) & " " & TypeName(o)
    E "end"
    L "done"
End Sub
