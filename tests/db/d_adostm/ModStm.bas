Attribute VB_Name = "ModStm"
' Phase 58: ADODB.Stream without a reference (CreateObject: wqweto's VBD3D11 tutorials 9 and 10 read their .obj
' files so) - text in the character sets, files, binary, lines, the errors (VB6 oracle VB-TESTS/DEV-58/adostm)
Option Explicit

Private gF As Integer

Private Sub Out(ByVal s As String)
    Print #gF, s
End Sub

Private Sub Chk(ByVal what As String)
    If Err.Number <> 0 Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
        Err.Clear
    End If
End Sub

Private Function Hx(b As Variant) As String
    Dim i As Long, s As String
    If IsNull(b) Then Hx = "Null": Exit Function
    If IsEmpty(b) Then Hx = "Empty": Exit Function
    If VarType(b) <> vbArray + vbByte Then Hx = "?" & TypeName(b): Exit Function
    If UBound(b) < LBound(b) Then Hx = "(none)": Exit Function
    For i = LBound(b) To UBound(b)
        s = s & Right$("0" & Hex$(b(i)), 2)
    Next
    Hx = LBound(b) & ":" & s
End Function

Private Function Esc(ByVal s As String) As String
    Dim i As Long, c As Long, r As String
    For i = 1 To Len(s)
        c = AscW(Mid$(s, i, 1)) And &HFFFF&
        If c < 32 Or c > 126 Then r = r & "<" & Hex$(c) & ">" Else r = r & Mid$(s, i, 1)
    Next
    Esc = "[" & r & "]"
End Function

Private Function P1(stm As Object, ByVal n As String) As String
    Dim v As Variant
    On Error Resume Next
    v = CallByName(stm, n, VbGet)
    If Err.Number <> 0 Then P1 = " " & n & "!" & Err.Number: Err.Clear Else P1 = " " & n & "=" & v
End Function

Private Function St(stm As Object) As String
    St = Mid$(P1(stm, "State") & P1(stm, "Type") & P1(stm, "Size") & P1(stm, "Position") & P1(stm, "EOS") & _
         P1(stm, "Charset") & P1(stm, "LineSeparator") & P1(stm, "Mode"), 2)
End Function

Private Function NewText(ByVal cs As String) As Object
    Set NewText = CreateObject("ADODB.Stream")
    NewText.Type = 2
    NewText.Charset = cs
    NewText.Open
End Function

Private Sub WriteBytes(ByVal p As String, b() As Byte)
    Dim f As Integer
    If Dir(p) <> "" Then Kill p
    f = FreeFile
    Open p For Binary As #f
    Put #f, , b
    Close #f
End Sub

Private Function FileHex(ByVal p As String) As String
    Dim f As Integer, b() As Byte
    f = FreeFile
    Open p For Binary As #f
    If LOF(f) = 0 Then Close #f: FileHex = "(empty)": Exit Function
    ReDim b(0 To LOF(f) - 1)
    Get #f, , b
    Close #f
    FileHex = Hx(b)
End Function

Sub Main()
    Dim stm As Object, s2 As Object, p As String, b() As Byte, v As Variant, i As Long, s As String
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    gF = FreeFile
    Open App.Path & "\expected\d_adostm.txt" For Output As #gF
    On Error Resume Next

    Out "== new"
    Set stm = CreateObject("ADODB.Stream")
    Chk "create"
    Out TypeName(stm) & " " & St(stm)
    v = stm.ReadText: Chk "readtext closed"
    stm.WriteText "x": Chk "writetext closed"
    stm.Charset = "utf-8": Chk "charset closed"
    Out "charset now " & stm.Charset
    stm.Type = 1: Chk "type closed"
    Out St(stm)
    stm.Mode = 3: Chk "mode closed"
    Out St(stm)

    Out "== unicode text"
    Set stm = CreateObject("ADODB.Stream")
    stm.Open
    Chk "open"
    Out St(stm)
    stm.WriteText "AB" & ChrW$(&H3A9)
    Chk "write"
    Out St(stm)
    stm.Position = 0
    Out "read " & Esc(stm.ReadText) & " " & St(stm)
    stm.Position = 0
    stm.Type = 1
    Out "bytes " & Hx(stm.Read) & " " & St(stm)
    stm.Position = 2
    stm.Type = 2: Chk "type at 2"
    stm.Position = 0
    stm.Type = 2: Chk "type at 0"
    stm.Position = 2
    Out "read@2 " & Esc(stm.ReadText(2)) & " " & St(stm)
    stm.Position = 1
    v = stm.ReadText: Chk "read odd"
    Out "read@1 " & Esc(v) & " " & St(stm)
    stm.Charset = "utf-8": Chk "charset at 1"
    stm.Position = 0
    stm.Charset = "utf-8": Chk "charset at 0"
    Out St(stm)
    stm.Close
    Out "closed " & St(stm)

    Out "== utf-8 text"
    Set stm = NewText("utf-8")
    Out St(stm)
    stm.WriteText "Hello" & vbCrLf & "W" & ChrW$(&HF6) & "rld" & ChrW$(&H20AC), 1
    stm.WriteText "line3"
    Out St(stm)
    stm.Position = 0: stm.Type = 1
    Out "bytes " & Hx(stm.Read)
    stm.Position = 0: stm.Type = 2: stm.Charset = "utf-8"
    Out "all " & Esc(stm.ReadText(-1)) & " " & St(stm)
    stm.Position = 0
    Out "line1 " & Esc(stm.ReadText(-2)) & " " & St(stm)
    Out "line2 " & Esc(stm.ReadText(-2)) & " " & St(stm)
    Out "line3 " & Esc(stm.ReadText(-2)) & " " & St(stm)
    Out "past " & Esc(stm.ReadText(-2)) & " " & St(stm)
    stm.Position = 0
    stm.SkipLine
    Chk "skipline"
    Out "after skip " & Esc(stm.ReadText(3)) & " " & St(stm)
    p = App.Path & "\stm_u8.txt"
    If Dir(p) <> "" Then Kill p
    stm.SaveToFile p
    Chk "save"
    Out "file " & FileHex(p)
    stm.SaveToFile p
    Chk "save again"
    stm.SaveToFile p, 2
    Chk "save overwrite"
    stm.SaveToFile p, 1
    Chk "save notexist"
    Out St(stm)
    stm.Close

    Out "== the charsets"
    For Each v In Array("us-ascii", "iso-8859-1", "Windows-1252", "Windows-1253", "utf-8", "Unicode", "unicodeFFFE", "utf-16")
        Set s2 = CreateObject("ADODB.Stream")
        s2.Type = 2
        s2.Charset = v
        Chk "charset " & v
        s2.Open
        Out v & ": " & St(s2)
        s2.WriteText "a" & ChrW$(&HE9) & ChrW$(&H3B1) & ChrW$(&H20AC) & "z"
        Chk "write " & v
        s2.Position = 0
        s = s2.ReadText
        Out "  read " & Esc(s) & " " & St(s2)
        s2.Position = 0: s2.Type = 1
        Out "  bytes " & Hx(s2.Read)
        s2.Close
    Next

    Out "== load"
    ReDim b(0 To 9)
    b(0) = &HEF: b(1) = &HBB: b(2) = &HBF: b(3) = &H41: b(4) = &HCE: b(5) = &HA9: b(6) = &HD: b(7) = &HA: b(8) = &H42: b(9) = &HA
    p = App.Path & "\stm_bom.txt"
    WriteBytes p, b
    Set stm = NewText("utf-8")
    stm.LoadFromFile p
    Chk "load"
    Out St(stm)
    Out "text " & Esc(stm.ReadText)
    stm.Position = 0
    stm.Charset = "Windows-1252"
    Chk "1252"
    Out "as 1252 " & Esc(stm.ReadText)
    stm.Position = 0
    stm.Charset = "Unicode"
    Out "as unicode " & Esc(stm.ReadText)
    stm.Close
    ReDim b(0 To 4)
    b(0) = &H41: b(1) = &HCE: b(2) = &HA9: b(3) = &HD: b(4) = &HA
    WriteBytes p, b
    Set stm = NewText("utf-8")
    stm.LoadFromFile p
    Out "no bom " & Esc(stm.ReadText) & " " & St(stm)
    stm.LoadFromFile App.Path & "\nofile.txt"
    Chk "load missing"
    stm.Close
    stm.LoadFromFile p
    Chk "load closed"
    ReDim b(0 To 5)
    b(0) = &HFF: b(1) = &HFE: b(2) = &H41: b(3) = 0: b(4) = &HA9: b(5) = 3
    WriteBytes p, b
    Set stm = NewText("Unicode")
    stm.LoadFromFile p
    Out "unicode file " & Esc(stm.ReadText) & " " & St(stm)
    stm.Close
    Set stm = CreateObject("ADODB.Stream")
    stm.Charset = "_autodetect_all"
    Chk "autodetect"
    stm.Charset = "nosuchcharset"
    Chk "bad charset"
    stm.Charset = "UTF-8"
    Chk "UTF-8"
    Out St(stm)
    stm.Open
    stm.WriteText "x"
    Out St(stm)
    stm.Position = 0
    Out "position 0 " & St(stm)
    stm.Close

    Out "== load and the BOM"
    ReDim b(0 To 4)
    b(0) = &HEF: b(1) = &HBB: b(2) = &HBF: b(3) = &H41: b(4) = &H42
    p = App.Path & "\stm_bom.txt"
    WriteBytes p, b
    For Each v In Array("utf-8", "Unicode", "Windows-1252", "us-ascii", "bin")
        Err.Clear
        If v = "bin" Then
            Set stm = CreateObject("ADODB.Stream"): stm.Type = 1: stm.Open
        Else
            Set stm = NewText(v)
        End If
        stm.LoadFromFile p
        Out v & " load err=" & Err.Number & " " & St(stm)
        Err.Clear
        stm.LoadFromFile p
        Out v & " again err=" & Err.Number & " " & St(stm)
        Err.Clear
        If v <> "bin" Then
            s = stm.ReadText(1)
            Out v & " read1 " & Esc(s) & " err=" & Err.Number & " " & St(stm)
            Err.Clear
        End If
        stm.Close
    Next
    ReDim b(0 To 3)
    b(0) = &HFF: b(1) = &HFE: b(2) = &H41: b(3) = 0
    WriteBytes p, b
    For Each v In Array("utf-8", "Unicode", "Windows-1252")
        Err.Clear
        Set stm = NewText(v)
        stm.LoadFromFile p
        Out v & " ffbom err=" & Err.Number & " " & St(stm) & " " & Esc(stm.ReadText)
        Err.Clear
        stm.Close
    Next
    Out "== write at 0 again"
    Set stm = NewText("utf-8")
    stm.WriteText "ab"
    stm.Position = 0
    stm.WriteText "c"
    Out St(stm)
    stm.Position = 0: stm.Type = 1
    Out Hx(stm.Read)
    stm.Close
    Set stm = NewText("Unicode")
    stm.WriteText "ab"
    stm.Position = 2
    stm.WriteText "c"
    stm.Position = 0
    stm.WriteText "d"
    Out St(stm)
    stm.Position = 0: stm.Type = 1
    Out Hx(stm.Read)
    stm.Close
    Out "== mode"
    Set stm = CreateObject("ADODB.Stream")
    stm.Mode = 1
    stm.Open
    Out St(stm)
    stm.Mode = 3: Chk "mode open"
    stm.WriteText "x": Chk "write read-only"
    stm.Close

    Out "== binary"
    Set stm = CreateObject("ADODB.Stream")
    stm.Type = 1
    stm.Open
    Out St(stm)
    ReDim b(0 To 5)
    For i = 0 To 5: b(i) = i * 40 + 1: Next
    stm.Write b
    Chk "write"
    Out St(stm)
    stm.Position = 2
    Out "read 3 " & Hx(stm.Read(3)) & " " & St(stm)
    Out "read rest " & Hx(stm.Read) & " " & St(stm)
    Out "read past " & Hx(stm.Read(2)) & " " & St(stm)
    v = stm.ReadText: Chk "readtext binary"
    stm.WriteText "a": Chk "writetext binary"
    stm.Position = 3
    stm.SetEOS
    Chk "seteos"
    Out St(stm)
    stm.Position = 10: Chk "position past"
    Out St(stm)
    stm.Position = -1: Chk "position -1"
    stm.Write "abc": Chk "write string"
    stm.Position = 0
    Set s2 = CreateObject("ADODB.Stream")
    s2.Type = 1
    s2.Open
    stm.CopyTo s2
    Chk "copyto"
    Out "copy " & St(s2)
    s2.Position = 0
    Out "copied " & Hx(s2.Read)
    stm.Position = 1
    s2.Position = 0
    s2.SetEOS
    stm.CopyTo s2, 1
    s2.Position = 0
    Out "copy 1 " & Hx(s2.Read)
    stm.Flush
    Chk "flush"
    stm.Cancel
    Chk "cancel"
    stm.Type = 2
    Chk "type with data"
    stm.Position = 0
    stm.Type = 2
    Chk "type at 0"
    Out St(stm)
    Out "text " & Esc(stm.ReadText) & " " & St(stm)
    stm.Position = 0
    stm.Type = 1
    stm.Position = 3
    stm.SetEOS
    stm.Position = 0
    stm.Type = 2
    Out St(stm)
    stm.Close
    s2.Close

    Out "== lines"
    Set stm = NewText("us-ascii")
    stm.LineSeparator = 10
    stm.WriteText "a" & vbCr & "b", 1
    stm.WriteText "c", 1
    Out St(stm)
    stm.Position = 0
    Out Esc(stm.ReadText(-2)) & " " & Esc(stm.ReadText(-2)) & " " & Esc(stm.ReadText(-2))
    stm.LineSeparator = 13
    stm.Position = 0
    Out Esc(stm.ReadText(-2)) & " " & Esc(stm.ReadText(-2))
    stm.LineSeparator = 5
    Chk "separator 5"
    stm.LineSeparator = -1
    stm.Position = 0
    stm.SetEOS
    stm.WriteText "p" & vbLf & "q" & vbCr & "r" & vbCrLf & "s"
    stm.Position = 0
    Out Esc(stm.ReadText(-2)) & " " & Esc(stm.ReadText(-2)) & " " & St(stm)
    stm.Position = 0
    stm.SkipLine: stm.SkipLine
    Out "skipped 2 " & St(stm)
    stm.Close
    Out "== save in other charsets"
    Set stm = NewText("Windows-1253")
    stm.WriteText "x" & ChrW$(&H3A9)
    p = App.Path & "\stm_1253.txt"
    stm.SaveToFile p, 2
    Out "1253 " & FileHex(p)
    Kill p
    stm.Close
    Set stm = NewText("unicodeFFFE")
    stm.WriteText "x" & ChrW$(&H3A9)
    stm.SaveToFile p, 2
    Out "unicodeFFFE " & FileHex(p)
    stm.Position = 0
    Out "back " & Esc(stm.ReadText)
    Kill p
    stm.Close

    Out "== text of a file, as wqweto's ReadTextFile"
    p = App.Path & "\stm_obj.txt"
    ReDim b(0 To 13)
    s = "v 1 2" & vbCrLf & "f 1/2" & vbCrLf
    For i = 1 To Len(s): b(i - 1) = Asc(Mid$(s, i, 1)): Next
    ReDim Preserve b(0 To Len(s) - 1)
    WriteBytes p, b
    With CreateObject("ADODB.Stream")
        .Open
        .Charset = "utf-8"
        .LoadFromFile p
        s = .ReadText()
    End With
    Out Esc(s)
    Kill App.Path & "\stm_obj.txt"
    Kill App.Path & "\stm_bom.txt"
    Kill App.Path & "\stm_u8.txt"
    Out "== end"
    Close #gF
End Sub
