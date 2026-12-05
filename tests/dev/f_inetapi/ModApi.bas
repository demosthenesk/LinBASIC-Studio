Attribute VB_Name = "ModApi"
Option Explicit
' WinINet through Declare (wininet.dll; on Linux the runtime's own: runtime/wininet.inc), against
' tests/dev/inet_server.py: InternetOpen, InternetOpenUrl, InternetReadFile, HttpQueryInfo, InternetConnect,
' HttpOpenRequest, HttpAddRequestHeaders, HttpSendRequest, the Ftp... procedures, the errors in LastDllError.
' server.txt next to the program: the address of the HTTP server, then (a second line) that of the FTP one.
Private Declare Function InternetOpen Lib "wininet" Alias "InternetOpenA" (ByVal sAgent As String, ByVal lAccessType As Long, ByVal sProxyName As String, ByVal sProxyBypass As String, ByVal lFlags As Long) As Long
Private Declare Function InternetCloseHandle Lib "wininet" (ByVal hInet As Long) As Integer
Private Declare Function InternetReadFile Lib "wininet" (ByVal hFile As Long, ByVal sBuffer As String, ByVal lNumBytesToRead As Long, lNumberOfBytesRead As Long) As Integer
Private Declare Function InternetReadFileB Lib "wininet" Alias "InternetReadFile" (ByVal hFile As Long, bBuffer As Byte, ByVal lNumBytesToRead As Long, lNumberOfBytesRead As Long) As Integer
Private Declare Function InternetOpenUrl Lib "wininet" Alias "InternetOpenUrlA" (ByVal hInternetSession As Long, ByVal lpszUrl As String, ByVal lpszHeaders As String, ByVal dwHeadersLength As Long, ByVal dwFlags As Long, ByVal dwContext As Long) As Long
Private Declare Function InternetConnect Lib "wininet" Alias "InternetConnectA" (ByVal hInternetSession As Long, ByVal sServerName As String, ByVal nServerPort As Long, ByVal sUsername As String, ByVal sPassword As String, ByVal lService As Long, ByVal lFlags As Long, ByVal lContext As Long) As Long
Private Declare Function HttpOpenRequest Lib "wininet" Alias "HttpOpenRequestA" (ByVal hHttpSession As Long, ByVal sVerb As String, ByVal sObjectName As String, ByVal sVersion As String, ByVal sReferer As String, ByVal something As Long, ByVal lFlags As Long, ByVal lContext As Long) As Long
Private Declare Function HttpAddRequestHeaders Lib "wininet" Alias "HttpAddRequestHeadersA" (ByVal hHttpRequest As Long, ByVal sHeaders As String, ByVal lHeadersLength As Long, ByVal lModifiers As Long) As Integer
Private Declare Function HttpSendRequest Lib "wininet" Alias "HttpSendRequestA" (ByVal hHttpRequest As Long, ByVal sHeaders As String, ByVal lHeadersLength As Long, ByVal sOptional As String, ByVal lOptionalLength As Long) As Integer
Private Declare Function HttpQueryInfo Lib "wininet" Alias "HttpQueryInfoA" (ByVal hHttpRequest As Long, ByVal lInfoLevel As Long, ByRef sBuffer As Any, ByRef lBufferLength As Long, ByRef lIndex As Long) As Integer
Private Declare Function FtpGetFile Lib "wininet" Alias "FtpGetFileA" (ByVal hFtpSession As Long, ByVal lpszRemoteFile As String, ByVal lpszNewFile As String, ByVal fFailIfExists As Boolean, ByVal dwFlagsAndAttributes As Long, ByVal dwFlags As Long, ByVal dwContext As Long) As Boolean
Private Declare Function FtpPutFile Lib "wininet" Alias "FtpPutFileA" (ByVal hFtpSession As Long, ByVal lpszLocalFile As String, ByVal lpszRemoteFile As String, ByVal dwFlags As Long, ByVal dwContext As Long) As Boolean
Private Declare Function FtpSetCurrentDirectory Lib "wininet" Alias "FtpSetCurrentDirectoryA" (ByVal hFtpSession As Long, ByVal lpszDirectory As String) As Boolean
Private Declare Function FtpGetCurrentDirectory Lib "wininet" Alias "FtpGetCurrentDirectoryA" (ByVal hFtpSession As Long, ByVal lpszCurrentDirectory As String, lpdwCurrentDirectory As Long) As Boolean
Private Declare Function FtpDeleteFile Lib "wininet" Alias "FtpDeleteFileA" (ByVal hFtpSession As Long, ByVal lpszFileName As String) As Boolean
Private Declare Function FtpCreateDirectory Lib "wininet" Alias "FtpCreateDirectoryA" (ByVal hFtpSession As Long, ByVal lpszDirectory As String) As Boolean
Private Declare Function FtpRemoveDirectory Lib "wininet" Alias "FtpRemoveDirectoryA" (ByVal hFtpSession As Long, ByVal lpszDirectory As String) As Boolean
Private Declare Function FtpRenameFile Lib "wininet" Alias "FtpRenameFileA" (ByVal hFtpSession As Long, ByVal lpszExisting As String, ByVal lpszNew As String) As Boolean
Private Declare Function InternetGetConnectedState Lib "wininet" (lpdwFlags As Long, ByVal dwReserved As Long) As Long

Private Const INTERNET_FLAG_RELOAD = &H80000000
Private Const HTTP_QUERY_CONTENT_TYPE = 1
Private Const HTTP_QUERY_CONTENT_LENGTH = 5
Private Const HTTP_QUERY_STATUS_CODE = 19
Private Const HTTP_QUERY_STATUS_TEXT = 20
Private Const HTTP_QUERY_VERSION = 18
Private Const HTTP_QUERY_CUSTOM = 65535
Private Const HTTP_QUERY_FLAG_NUMBER = &H20000000

Dim gHost As String, gFtp As String

Private Sub L(ByVal s As String)
    Dim f As Integer
    If gHost <> "" Then s = Replace(s, gHost, "<server>")
    If gFtp <> "" Then s = Replace(s, gFtp, "<server>")
    s = Replace(s, App.Path, "<dir>", , , vbTextCompare)
    f = FreeFile
    Open App.Path & "\expected\f_inetapi.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Vis(ByVal s As String) As String
    s = Replace(s, vbCrLf, "\r\n")
    s = Replace(s, vbCr, "\r")
    s = Replace(s, vbLf, "\n")
    Vis = Replace(s, vbNullChar, "\0")
End Function

' everything of a handle, read in pieces of n bytes
Private Function ReadAll(ByVal h As Long, ByVal n As Long, pieces As Long) As String
    Dim b As String, got As Long, r As Integer, s As String
    pieces = 0
    Do
        b = String$(n, "#")
        r = InternetReadFile(h, b, n, got)
        If r = 0 Then s = s & "<read failed " & Err.LastDllError & ">": Exit Do
        If got = 0 Then Exit Do
        pieces = pieces + 1
        s = s & Left$(b, got)
    Loop
    ReadAll = s
End Function

Private Function Q(ByVal h As Long, ByVal lvl As Long, Optional ByVal custom As String) As String
    Dim b() As Byte, n As Long, idx As Long, r As Integer, i As Long, s As String
    n = 256
    ReDim b(0 To 255)
    If custom <> "" Then
        For i = 1 To Len(custom): b(i - 1) = Asc(Mid$(custom, i, 1)): Next
    End If
    r = HttpQueryInfo(h, lvl, b(0), n, idx)
    If r = 0 Then Q = "<fail " & Err.LastDllError & ">": Exit Function
    If lvl And HTTP_QUERY_FLAG_NUMBER Then
        Q = "number " & (b(0) + b(1) * 256& + b(2) * 65536) & " len " & n
    Else
        For i = 0 To n - 1: s = s & Chr$(b(i)): Next
        Q = "[" & s & "] len " & n
    End If
End Function

Private Sub Get1(ByVal hs As Long, ByVal path As String)
    Dim h As Long, s As String, k As Long
    h = InternetOpenUrl(hs, "http://" & gHost & ":47120" & path, vbNullString, 0, INTERNET_FLAG_RELOAD, 0)
    L "OpenUrl " & path & " -> " & (h <> 0) & " err " & IIf(h = 0, Err.LastDllError, 0)
    If h = 0 Then Exit Sub
    L "  status " & Q(h, HTTP_QUERY_STATUS_CODE) & " / " & Q(h, HTTP_QUERY_STATUS_CODE Or HTTP_QUERY_FLAG_NUMBER)
    L "  text " & Q(h, HTTP_QUERY_STATUS_TEXT) & " version " & Q(h, HTTP_QUERY_VERSION)
    L "  type " & Q(h, HTTP_QUERY_CONTENT_TYPE) & " length " & Q(h, HTTP_QUERY_CONTENT_LENGTH) & " x-test " & Q(h, HTTP_QUERY_CUSTOM, "X-Test")
    L "  missing header " & Q(h, HTTP_QUERY_CUSTOM, "X-None")
    s = ReadAll(h, 7, k)
    L "  body " & Len(s) & " in " & k & ": " & Vis(Left$(s, 60))
    L "  close " & InternetCloseHandle(h)
End Sub

Sub Main()
    Dim f As Integer, hs As Long, hc As Long, hr As Long, r As Integer, s As String, k As Long
    Dim fl As Long, b() As Byte, got As Long, n As Long, i As Long, sum As Long, v As Variant
    gHost = "127.0.0.1"
    If Dir(App.Path & "\server.txt") <> "" Then
        f = FreeFile
        Open App.Path & "\server.txt" For Input As #f
        Line Input #f, gHost
        gHost = Trim$(gHost)
        If Not EOF(f) Then Line Input #f, gFtp
        Close #f
    End If
    gFtp = Trim$(gFtp)
    If gFtp = "" Then gFtp = gHost
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(App.Path & "\expected\f_inetapi.txt") <> "" Then Kill App.Path & "\expected\f_inetapi.txt"

    L "connected " & (InternetGetConnectedState(fl, 0) <> 0)
    hs = InternetOpen("LinBASIC wininet test", 1, vbNullString, vbNullString, 0)
    L "InternetOpen -> " & (hs <> 0)
    Get1 hs, "/hello.txt"
    Get1 hs, "/missing"
    Get1 hs, "/redirect"
    Get1 hs, "/empty"
    ' binary, into a Byte array
    hr = InternetOpenUrl(hs, "http://" & gHost & ":47120/bin", vbNullString, 0, INTERNET_FLAG_RELOAD, 0)
    ReDim b(0 To 299)
    r = InternetReadFileB(hr, b(0), 300, got)
    For i = 0 To got - 1: sum = sum + b(i) * (i Mod 5 + 1): Next
    L "bin -> " & r & " got " & got & " sum " & sum
    r = InternetReadFileB(hr, b(0), 300, got)
    L "bin again -> " & r & " got " & got
    InternetCloseHandle hr
    ' the errors
    hr = InternetOpenUrl(hs, "http://nohost.invalid/", vbNullString, 0, INTERNET_FLAG_RELOAD, 0)
    L "nohost -> " & (hr <> 0) & " err " & Err.LastDllError
    hr = InternetOpenUrl(hs, "http://127.0.0.1:1/", vbNullString, 0, INTERNET_FLAG_RELOAD, 0)
    L "refused -> " & (hr <> 0) & " err " & Err.LastDllError
    hr = InternetOpenUrl(hs, "gopher2://x/", vbNullString, 0, 0, 0)
    L "scheme -> " & (hr <> 0) & " err " & Err.LastDllError
    ' a small buffer
    hr = InternetOpenUrl(hs, "http://" & gHost & ":47120/hello.txt", vbNullString, 0, INTERNET_FLAG_RELOAD, 0)
    ReDim b(0 To 1)
    n = 2
    r = HttpQueryInfo(hr, HTTP_QUERY_CONTENT_TYPE, b(0), n, 0)
    L "small buffer -> " & r & " err " & Err.LastDllError & " len " & n
    InternetCloseHandle hr

    ' InternetConnect, HttpOpenRequest, HttpSendRequest: a POST to /echo
    hc = InternetConnect(hs, gHost, 47120, vbNullString, vbNullString, 3, 0, 0)
    L "connect -> " & (hc <> 0)
    hr = HttpOpenRequest(hc, "POST", "/echo", "HTTP/1.1", vbNullString, 0, INTERNET_FLAG_RELOAD, 0)
    L "open request -> " & (hr <> 0)
    r = HttpAddRequestHeaders(hr, "X-Mine: seven" & vbCrLf, -1, &HA0000000)
    L "add headers -> " & r
    s = "a=1&b=two"
    r = HttpSendRequest(hr, "Content-Type: application/x-www-form-urlencoded", -1, s, Len(s))
    L "send -> " & r & " status " & Q(hr, HTTP_QUERY_STATUS_CODE)
    s = ReadAll(hr, 1000, k)
    For Each v In Split(s, vbCrLf)
        If v Like "POST *" Or v Like "Content-Type:*" Or v Like "Content-Length:*" Or v Like "X-Mine:*" Or v Like "<body*" Then L "  echo " & v
    Next
    InternetCloseHandle hr
    hr = HttpOpenRequest(hc, "GET", "missing", vbNullString, vbNullString, 0, 0, 0)
    r = HttpSendRequest(hr, vbNullString, 0, vbNullString, 0)
    L "GET missing -> " & r & " status " & Q(hr, HTTP_QUERY_STATUS_CODE)
    InternetCloseHandle hr
    L "close connect " & InternetCloseHandle(hc)

    ' FTP
    hc = InternetConnect(hs, gFtp, 47121, "vb", "six", 1, &H8000000, 0)   ' passive
    L "ftp connect -> " & (hc <> 0) & " err " & IIf(hc = 0, Err.LastDllError, 0)
    If hc <> 0 Then
        s = String$(260, 0): n = 260
        r = FtpGetCurrentDirectory(hc, s, n)
        L "pwd -> " & r & " [" & Left$(s, n) & "] len " & n
        L "cd sub -> " & FtpSetCurrentDirectory(hc, "sub")
        s = String$(260, 0): n = 260
        r = FtpGetCurrentDirectory(hc, s, n)
        L "pwd -> " & r & " [" & Left$(s, n) & "]"
        If Dir(App.Path & "\inner.txt") <> "" Then Kill App.Path & "\inner.txt"
        r = FtpGetFile(hc, "inner.txt", App.Path & "\inner.txt", True, 0, 2, 0)
        L "get inner.txt -> " & r & " [" & Vis(FileText(App.Path & "\inner.txt")) & "]"
        r = FtpGetFile(hc, "inner.txt", App.Path & "\inner.txt", True, 0, 2, 0)
        L "get again, fail if exists -> " & r & " err " & Err.LastDllError
        r = FtpGetFile(hc, "inner.txt", App.Path & "\inner.txt", False, 0, 2, 0)
        L "get again, replace -> " & r
        r = FtpGetFile(hc, "nothere.txt", App.Path & "\nothere.txt", False, 0, 2, 0)
        L "get missing -> " & r & " err " & Err.LastDllError
        f = FreeFile
        Open App.Path & "\up.txt" For Output As #f
        Print #f, "uploaded by wininet"
        Close #f
        L "put -> " & FtpPutFile(hc, App.Path & "\up.txt", "up.txt", 2, 0)
        L "rename -> " & FtpRenameFile(hc, "up.txt", "up2.txt")
        If Dir(App.Path & "\up2.txt") <> "" Then Kill App.Path & "\up2.txt"
        r = FtpGetFile(hc, "up2.txt", App.Path & "\up2.txt", False, 0, 2, 0)
        L "get up2.txt -> " & r & " [" & Vis(FileText(App.Path & "\up2.txt")) & "]"
        L "delete -> " & FtpDeleteFile(hc, "up2.txt")
        L "delete again -> " & FtpDeleteFile(hc, "up2.txt") & " err " & Err.LastDllError
        L "mkdir -> " & FtpCreateDirectory(hc, "newdir")
        L "rmdir -> " & FtpRemoveDirectory(hc, "newdir")
        L "cd missing -> " & FtpSetCurrentDirectory(hc, "nodir") & " err " & Err.LastDllError
        L "close ftp " & InternetCloseHandle(hc)
    End If
    hc = InternetConnect(hs, gFtp, 47121, "vb", "wrong", 1, &H8000000, 0)
    L "ftp bad password -> " & (hc <> 0) & " err " & IIf(hc = 0, Err.LastDllError, 0)
    L "close session " & InternetCloseHandle(hs)
    L "close again " & InternetCloseHandle(hs) & " err " & Err.LastDllError
    L "done"
End Sub

Private Function FileText(ByVal p As String) As String
    Dim f As Integer
    If Dir(p) = "" Then FileText = "<none>": Exit Function
    f = FreeFile
    Open p For Binary As #f
    FileText = Space$(LOF(f))
    Get #f, , FileText
    Close #f
End Function
