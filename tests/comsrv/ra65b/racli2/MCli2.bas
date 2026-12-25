Attribute VB_Name = "MCli2"
Option Explicit
' Phase 65 part 2 client: RaCli65b.exe MODE [SERVER] [TAG] -> out-TAG.txt next to the program
'   MODE: local (CreateObject of the ProgID: Remote Automation or DCOM as the registry says), dcom (CreateObject(ProgID, SERVER))
'   The values of each type both ways, ByRef, arrays, optional and named arguments, errors, objects, long strings.
Private f As Integer
Private c As Object

Private Sub W(ByVal s As String)
    Print #f, s
End Sub

Private Sub E(ByVal what As String)
    If Err.Number Then W "  err " & what & ": " & Err.Number & " (" & Hex$(Err.Number) & ") " & Err.Source & ": " & Esc(Err.Description) & " [" & Err.HelpFile & "|" & Err.HelpContext & "]"
    Err.Clear
End Sub

Private Function Esc(ByVal s As String) As String
    Dim i As Long, ch As Long, r As String
    For i = 1 To Len(s)
        ch = AscW(Mid$(s, i, 1)) And &HFFFF&
        If ch < 32 Or ch > 126 Then r = r & "\u" & Right$("000" & Hex$(ch), 4) Else r = r & Mid$(s, i, 1)
    Next
    Esc = r
End Function

Private Function NDims(v As Variant) As Long
    Dim k As Long, x As Long
    On Error GoTo done
    For k = 1 To 60
        x = UBound(v, k)
    Next
done:
    NDims = k - 1
End Function

Private Function D(v As Variant) As String
    Dim s As String, i As Long, j As Long, nd As Long
    If IsObject(v) Then
        If v Is Nothing Then D = "Nothing" Else D = "obj " & TypeName(v)
        Exit Function
    End If
    If IsArray(v) Then
        nd = NDims(v)
        s = TypeName(v) & " dims " & nd
        If nd = 1 Then
            s = s & " (" & LBound(v) & " to " & UBound(v) & ")"
            For i = LBound(v) To UBound(v): s = s & " " & D(v(i)): Next
        ElseIf nd = 2 Then
            s = s & " (" & LBound(v, 1) & " to " & UBound(v, 1) & ", " & LBound(v, 2) & " to " & UBound(v, 2) & ")"
            For i = LBound(v, 1) To UBound(v, 1): For j = LBound(v, 2) To UBound(v, 2): s = s & " " & D(v(i, j)): Next: Next
        End If
        D = s
        Exit Function
    End If
    Select Case VarType(v)
    Case vbEmpty: D = "Empty"
    Case vbNull: D = "Null"
    Case vbError: D = CStr(v)
    Case vbString: D = "String """ & Esc(v) & """"
    Case vbDate: D = "Date " & Format$(v, "yyyy-mm-dd hh:nn:ss")
    Case vbBoolean: D = "Boolean " & IIf(v, "True", "False")
    Case Else: D = TypeName(v) & " " & Trim$(Str$(v))
    End Select
End Function

Private Sub Bk(ByVal what As String, v As Variant)
    W "Back " & what & ": " & D(c.Back(v))
    E what
End Sub

Sub Main()
    Dim a() As String, mode As String, srv As String, tag As String
    a = Split(Trim$(Command$), " ")
    mode = LCase$(a(0))
    If UBound(a) >= 1 Then srv = a(1)
    tag = mode
    If UBound(a) >= 2 Then tag = a(2)
    f = FreeFile
    Open App.Path & "\out-" & tag & ".txt" For Output As #f
    W "mode " & mode
    On Error Resume Next
    If mode = "dcom" Then Set c = CreateObject("RaSrv65.CCalc65", srv) Else Set c = CreateObject("RaSrv65.CCalc65")
    E "create"
    If c Is Nothing Then Close #f: Exit Sub
    W "TypeName " & TypeName(c)
    Dim v As Variant, x As Variant, i As Integer, l As Long, dd As Double, dt As Date, bo As Boolean, cu As Currency, by As Byte
    Dim s As String, la(2) As Long, sa(1 To 2) As String, d2(1, 1) As Double, ba() As Byte, emp() As Long, va(1) As Variant
    ' ---- the types, there and back
    Bk "Integer", CInt(-5)
    Bk "Long", 123456789
    Bk "Single", CSng(1.5)
    Bk "Double", -2.25
    Bk "Currency", CCur("12.3456")
    Bk "Date", CDate("2026-12-25 10:30:00")
    Bk "Date0", CDate(0)
    Bk "String", "abc"
    Bk "StringU", "p" & ChrW$(&H3C0) & ChrW$(&H20AC)
    Bk "StringE", ""
    Bk "StringN", vbNullString
    Bk "BooleanT", True
    Bk "BooleanF", False
    Bk "Byte", CByte(200)
    Bk "Empty", Empty
    Bk "Null", Null
    Bk "Decimal", CDec("123.4500")
    Bk "Error", CVErr(5)
    la(0) = 1: la(1) = -2: la(2) = 3
    Bk "LongArr", la
    sa(1) = "one": sa(2) = ""
    Bk "StrArr", sa
    d2(0, 0) = 1: d2(0, 1) = 2: d2(1, 0) = 3: d2(1, 1) = 4.5
    Bk "Dbl2D", d2
    ba = StrConv("xyz", vbFromUnicode)
    Bk "ByteArr", ba
    Bk "EmptyArr", emp
    Bk "VarArr", Array(1, "a", Null, CDate("2001-02-03"))
    va(0) = Array(1, 2): va(1) = "in"
    Bk "Nested", va
    Bk "Nothing", Nothing
    ' ---- the types out of the server
    For i = 1 To 7
        W "Arr " & i & ": " & D(c.Arr(i))
        E "Arr"
    Next
    ' ---- ByRef
    v = 1: c.SetRef v, "now a string": W "SetRef: " & D(v): E "SetRef"
    v = "x": c.SetRef v, CDate("2026-01-02"): W "SetRef date: " & D(v): E "SetRef2"
    v = Empty: c.SetRef v, Array(5, 6): W "SetRef arr: " & D(v): E "SetRef3"
    s = "str": c.SetStr s: W "SetStr: " & D(s): E "SetStr"
    i = 3: dd = 1.25: dt = CDate("2026-06-30 23:00:00"): bo = True: cu = 1: by = 9
    W "RefTyped " & c.RefTyped(i, dd, dt, bo, cu, by) & ": " & D(i) & " " & D(dd) & " " & D(dt) & " " & D(bo) & " " & D(cu) & " " & D(by)
    E "RefTyped"
    l = 21: c.Twice l: W "Twice: " & l: E "Twice"
    v = 21: c.Twice v: W "Twice v: " & D(v): E "Twice v"
    ' ---- typed parameters
    W "Many: " & c.Many(1, 2, 3, 4.5, 5.25, 6.75, CDate("2026-12-25 01:02:03"), True, "s"): E "Many"
    W "Many coerced: " & c.Many("7", 8.6, "9", 1, 2, 3, "2026-02-03", 1, 42): E "Many2"
    ' ---- optional, named, ParamArray, property with arguments
    W "Opt(): " & c.Opt(): E "Opt0"
    W "Opt(1): " & c.Opt(1): E "Opt1"
    W "Opt(,3): " & c.Opt(, 3): E "Opt2"
    W "Opt(b:=4): " & c.Opt(b:=4): E "Opt3"
    W "Opt(b:=5, a:=""q""): " & c.Opt(b:=5, a:="q"): E "Opt4"
    W "Count: " & c.Count(): E "Count0"
    W "Count: " & c.Count(1, "x", Null): E "Count3"
    c.Item(3) = "three": W "Item(3): " & c.Item(3): E "Item"
    ' ---- errors
    For l = 1 To 5
        W "Fail " & l & ": " & c.Fail(l)
        E "Fail" & l
    Next
    W "Echo(Array): " & c.Echo(Array(1, "two", 3.5, True)): E "Echo"
    ' ---- objects as arguments
    W "Obj(Nothing): " & c.Obj(Nothing): E "Obj0"
    W "Obj(Collection): " & c.Obj(New Collection): E "Obj1"
    ' ---- long strings (fragments)
    s = c.Big(9000): W "Big: " & Len(s) & " " & Right$(s, 4): E "Big"
    W "Echo big: " & Len(c.Echo(String$(9000, "y"))): E "EchoBig"
    ' ---- members that do not exist, a call on a property, the wrong number of arguments
    c.NoSuchMember: E "NoSuch"
    W "Add(): " & c.Add(): E "Add0"
    W "Add(1,2): " & c.Add(1, 2): E "Add2"
    W "Total(1): " & c.Total(1): E "Total1"
    Set c = Nothing
    E "release"
    W "end"
    Close #f
End Sub
