Attribute VB_Name = "ModMain"
Option Explicit
' c_vbs (task #57): the ScriptControl and its VBScript - the object model of msscript.ocx and the language, as VB6
' with Microsoft's msscript.ocx / vbscript.dll gives them (Win7-32); LinBASIC's own engine must give the same.
Private f As Integer
Private sc As Object

Private Sub Out(ByVal s As String)
    Print #f, s
End Sub

' a value as text: its type and the value, without the regional settings
Private Function V(x As Variant) As String
    If IsObject(x) Then
        If x Is Nothing Then V = "Nothing" Else V = "O" & TypeName(x)
        Exit Function
    End If
    Select Case VarType(x)
    Case vbNull: V = "Null"
    Case vbEmpty: V = "Empty"
    Case vbString: V = "S'" & x & "'"
    Case vbBoolean: V = "B" & IIf(x, "T", "F")
    Case vbDate: V = "D" & Format$(x, "yyyy-mm-dd hh:nn:ss")
    Case vbInteger, vbLong, vbByte: V = Left$(TypeName(x), 1) & Trim$(Str$(x))
    Case vbSingle, vbDouble: V = Left$(TypeName(x), 2) & Trim$(Str$(x))
    Case vbCurrency: V = "C" & Trim$(Str$(x))
    Case Else
        If (VarType(x) And vbArray) <> 0 Then V = "A" & VarType(x) & "(" & LBound(x) & " To " & UBound(x) & ")" Else V = "?" & VarType(x)
    End Select
End Function

Private Sub ShowErr(ByVal what As String)
    If Err.Number <> 0 Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
        On Error Resume Next
        Out "    sc.Error " & sc.Error.Number & " [" & sc.Error.Description & "] [" & sc.Error.Source & "] line " & _
            sc.Error.Line & " col " & sc.Error.Column & " text [" & sc.Error.Text & "]"
        Err.Clear
    End If
End Sub

Private Sub E(ByVal expr As String)
    Dim r As Variant
    On Error Resume Next
    r = sc.Eval(expr)
    If Err.Number = 0 Then Out expr & " => " & V(r)
    ShowErr expr
End Sub

Private Sub X(ByVal stmt As String)
    On Error Resume Next
    sc.ExecuteStatement stmt
    If Err.Number = 0 Then Out "ok: " & stmt
    ShowErr stmt
End Sub

Private Sub A(ByVal code As String)
    On Error Resume Next
    sc.AddCode code
    If Err.Number = 0 Then Out "added " & Len(code)
    ShowErr "AddCode"
End Sub

Sub Main()
    Dim h As New Host, p As Object, m As Object, i As Long, nl As String, r As Variant
    nl = vbCrLf
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Set sc = CreateObject("MSScriptControl.ScriptControl")
    On Error Resume Next
    Out "new lang [" & sc.Language & "]"
    ShowErr "language"
    Out "new state " & sc.State
    ShowErr "state"
    Out "new timeout " & sc.Timeout
    ShowErr "timeout"
    Out "new ui " & sc.AllowUI
    ShowErr "allowui"
    Out "new safe " & sc.UseSafeSubset
    ShowErr "safe"
    Out "new modules " & sc.Modules.Count
    ShowErr "modules"
    Out "new procedures " & sc.Procedures.Count
    ShowErr "procedures"
    Out "new error " & sc.Error.Number
    ShowErr "error"
    sc.AddCode "x = 1"
    ShowErr "addcode"
    sc.Eval "1"
    Out "no language: " & Err.Number & " " & Err.Description
    Err.Clear
    sc.Language = "Klingon"
    Out "bad language: " & Err.Number & " " & Err.Description
    Err.Clear
    On Error GoTo 0
    sc.Language = "vbscript"
    Out "lang " & sc.Language & " state " & sc.State & " modules " & sc.Modules.Count & " " & sc.Modules(1).Name

    Out "== expressions"
    E "1 + 2 * 3"
    E "2 ^ 10"
    E "7 \ 2"
    E "7 Mod 3"
    E "10 / 4"
    E """a"" & 1 & Null"
    E "1 + Empty"
    E "Null + 1"
    E "TypeName(1) & TypeName(100000) & TypeName(1.5) & TypeName(""s"") & TypeName(Empty) & TypeName(Null) & TypeName(True) & TypeName(Nothing)"
    E "VarType(Array(1, 2))"
    E "Len(""hello"") & Left(""hello"", 2) & Mid(""hello"", 2, 3) & Right(""hello"", 1) & Mid(""hello"", 4)"
    E "InStr(""hello"", ""l"") & InStrRev(""hello"", ""l"") & InStr(2, ""hello"", ""L"", 1)"
    E "UCase(""ab"") & LCase(""CD"") & ""["" & Trim(""  x  "") & LTrim("" y"") & RTrim(""z "") & ""]"""
    E "Replace(""a-b-c"", ""-"", ""+"")"
    E "Join(Split(""a,b,c"", "",""), ""/"")"
    E "UBound(Split(""a,b,c"", "",""))"
    E "CInt(2.5) & CInt(3.5) & CLng(""12"") & CStr(True)"
    E "Round(2.567, 2)"
    E "Hex(255) & Oct(8) & Chr(65) & Asc(""B"") & ChrW(66) & AscW(""C"")"
    E "IsNumeric(""12"") & IsNumeric(""x"") & IsEmpty(q) & IsNull(Null) & IsArray(Array()) & IsObject(Nothing) & IsDate(""2020-01-02"")"
    E "Year(DateSerial(2020, 2, 29)) & ""-"" & Month(DateSerial(2020, 2, 29) + 1) & ""-"" & Day(DateSerial(2020, 2, 29) + 1)"
    E "Weekday(DateSerial(2024, 1, 1)) & Hour(TimeSerial(13, 5, 7)) & Minute(TimeSerial(13, 5, 7)) & Second(TimeSerial(13, 5, 7))"
    E "DateDiff(""d"", DateSerial(2020, 1, 1), DateSerial(2020, 3, 1)) & ""|"" & Month(DateAdd(""m"", 1, DateSerial(2020, 1, 31)))"
    E "StrComp(""a"", ""B"", 1) & StrComp(""a"", ""B"") & StrComp(""b"", ""b"")"
    E "String(3, ""z"") & Space(2) & ""|"" & StrReverse(""abc"")"
    E "1 = 1 And 2 > 1 Or False"
    E "Not 0"
    E "5 Xor 3"
    E "Abs(-3) & Sgn(-2) & Int(-1.5) & Fix(-1.5) & Sqr(16)"
    E "ScriptEngine"
    E "LBound(Array(5, 6, 7)) & UBound(Array(5, 6, 7)) & Array(5, 6, 7)(1)"
    E "Filter(Array(""ab"", ""cd"", ""abc""), ""ab"")(1)"
    E "FormatNumber(1234.5, 2) = FormatNumber(1234.5, 2)"
    E "x = 5"
    E "1 / 0"
    E "Foo(1)"
    E "Mid(""abc"")"
    E "1 +"
    E "Nothing Is Nothing"
    E """abc"" < ""abd"""
    E "&HFF + &O10"
    E "#2020-03-04# + 1 = DateSerial(2020, 3, 5)"
    E "Eval(""2 * 3"")"

    Out "== statements"
    X "y = 5"
    E "y * 2"
    X "Dim a(3): a(1) = ""one"": z = a(1) & UBound(a)"
    E "z"
    X "Set w = Nothing"
    E "IsObject(w)"
    X "Err.Raise 1234, ""mysrc"", ""my error"""
    X "On Error Resume Next: Err.Raise 77: e2 = Err.Number"
    E "e2"
    X "undefined_thing.Member = 1"
    X "Option Explicit"
    X "If 1 Then"

    Out "== AddCode"
    A "Function Fact(n)" & nl & "  If n <= 1 Then Fact = 1 Else Fact = n * Fact(n - 1)" & nl & "End Function"
    E "Fact(10)"
    A "Function Loops()" & nl & _
      "  Dim s, i, j, k" & nl & _
      "  For i = 1 To 10 Step 3: s = s & i & "","": Next" & nl & _
      "  For i = 3 To 1 Step -1" & nl & "    s = s & i" & nl & "    If i = 2 Then Exit For" & nl & "  Next" & nl & _
      "  j = 0" & nl & "  Do While j < 3: j = j + 1: Loop" & nl & _
      "  Do: j = j + 10: Loop Until j > 40" & nl & _
      "  k = 0: While k < 2: k = k + 1: Wend" & nl & _
      "  For Each i In Array(""x"", ""y"")" & nl & "    s = s & i" & nl & "  Next" & nl & _
      "  Select Case j" & nl & "    Case 1, 2: s = s & ""small""" & nl & "    Case 40 To 50: s = s & ""mid""" & nl & _
      "    Case Else: s = s & ""big""" & nl & "  End Select" & nl & _
      "  Loops = s & ""|"" & j & ""|"" & k" & nl & _
      "End Function"
    E "Loops()"
    A Replace(Replace("Function LoopsOk()~  Dim s, i, j, k~  For i = 1 To 10 Step 3: s = s & i & ``,``: Next~" & _
      "  For i = 3 To 1 Step -1~    s = s & i~    If i = 2 Then Exit For~  Next~  j = 0~  Do While j < 3: j = j + 1: Loop~" & _
      "  Do: j = j + 10: Loop Until j > 40~  k = 0: While k < 2: k = k + 1: Wend~  For Each i In Array(``x``, ``y``)~" & _
      "    s = s & i~  Next~  Select Case j~    Case 1, 2: s = s & ``small``~    Case 43: s = s & ``mid``~" & _
      "    Case Else: s = s & ``big``~  End Select~  Do~    k = k + 1~    If k > 5 Then Exit Do~  Loop~" & _
      "  LoopsOk = s & ``|`` & j & ``|`` & k~End Function", "~", vbCrLf), "``", """")
    E "LoopsOk()"
    A "Function Arr()" & nl & "  Dim a()" & nl & "  ReDim a(2)" & nl & "  a(0) = 1: a(2) = 3" & nl & _
      "  ReDim Preserve a(4)" & nl & "  a(4) = 5" & nl & "  Dim m(1, 2)" & nl & "  m(1, 2) = ""m""" & nl & _
      "  Arr = a(0) & a(1) & a(2) & a(4) & UBound(a) & m(1, 2) & UBound(m, 2)" & nl & "End Function"
    E "Arr()"
    A "Sub Inc(v)" & nl & "  v = v + 1" & nl & "End Sub" & nl & "Sub IncV(ByVal v)" & nl & "  v = v + 1" & nl & "End Sub" & nl & _
      "Function ByRefs()" & nl & "  Dim x: x = 1" & nl & "  Inc x" & nl & "  Inc (x)" & nl & "  Call Inc(x)" & nl & "  IncV x" & nl & _
      "  ByRefs = x" & nl & "End Function"
    E "ByRefs()"
    A "Class Pt" & nl & "  Public X, Y" & nl & "  Private mName" & nl & _
      "  Private Sub Class_Initialize()" & nl & "    X = 1: Y = 2: mName = ""p""" & nl & "  End Sub" & nl & _
      "  Public Property Get Name()" & nl & "    Name = mName" & nl & "  End Property" & nl & _
      "  Public Property Let Name(v)" & nl & "    mName = UCase(v)" & nl & "  End Property" & nl & _
      "  Public Default Function Sum()" & nl & "    Sum = X + Y" & nl & "  End Function" & nl & _
      "End Class" & nl & _
      "Function UsePt()" & nl & "  Dim p: Set p = New Pt" & nl & "  p.X = 10" & nl & "  p.Name = ""abc""" & nl & _
      "  UsePt = TypeName(p) & p.Sum() & p.Name & p" & nl & "End Function"
    E "UsePt()"
    A "Function WithIt()" & nl & "  Dim p: Set p = New Pt" & nl & "  With p" & nl & "    .X = 5: .Y = 6" & nl & "    WithIt = .Sum" & nl & "  End With" & nl & "End Function"
    E "WithIt()"
    A "Function Broken()" & nl & "  Dim q" & nl & "  q = 1" & nl & "  Broken = q / 0" & nl & "End Function"
    E "Broken()"
    A "Function Recover()" & nl & "  On Error Resume Next" & nl & "  Dim q: q = 1 / 0" & nl & "  Recover = Err.Number & Err.Description" & nl & "  Err.Clear" & nl & "End Function"
    E "Recover()"
    A "Function Bad(" & nl & "End Function"
    A "Sub NoEnd()" & nl & "  x = 1"
    A "Function Twice(a, b)" & nl & "  Twice = a * 2 + b" & nl & "End Function" & nl & "Sub NoRet()" & nl & "End Sub"
    On Error Resume Next
    Out "run " & V(sc.Run("Twice", 4, 1))
    ShowErr "run"
    Out "run sub " & V(sc.Run("NoRet"))
    ShowErr "run sub"
    sc.Run "Nope"
    ShowErr "run nope"
    sc.Run "Twice", 1
    ShowErr "run few args"
    On Error GoTo 0
    Out "procedures " & sc.Procedures.Count
    For Each p In sc.Procedures
        Out "  " & p.Name & " " & p.NumArgs & " " & p.HasReturnValue
    Next
    Out "proc by name " & sc.Procedures("Twice").NumArgs & " by index " & sc.Procedures(1).Name

    Out "== objects"
    h.Name = "vb"
    sc.AddObject "host", h
    X "host.Name = host.Name & ""+s"""
    Out "host name " & h.Name
    E "host.Hello(""a"", 2)"
    E "TypeName(host)"
    X "host.Fail 3"
    sc.AddObject "H2", h, True
    E "Hello(""direct"", 1)"
    E "Name"
    On Error Resume Next
    sc.AddObject "host", h
    Out "add again: " & Err.Number & " " & Err.Description
    Err.Clear
    On Error GoTo 0
    Out "codeobject " & sc.CodeObject.Fact(5) & " " & TypeName(sc.CodeObject)
    E "Fact"

    Out "== modules"
    Set m = sc.Modules.Add("Second")
    m.AddCode "Function Hidden(): Hidden = ""in second"": End Function" & nl & "Public Function Shown(): Shown = Fact(3): End Function"
    Out "modules " & sc.Modules.Count & " " & sc.Modules(2).Name & " " & sc.Modules("Second").Procedures.Count
    Out "m.run " & m.Run("Hidden") & " m.eval " & m.Eval("Shown() + 1")
    E "Hidden()"
    On Error Resume Next
    Set m = sc.Modules.Add("Second")
    Out "add module again: " & Err.Number & " " & Err.Description
    Err.Clear
    Out "module 9: " & sc.Modules(9).Name
    Out "  err " & Err.Number & " " & Err.Description
    Err.Clear
    On Error GoTo 0

    Out "== reset"
    sc.Reset
    Out "after reset: state " & sc.State & " procs " & sc.Procedures.Count & " modules " & sc.Modules.Count & " lang " & sc.Language
    E "y"
    E "Fact(3)"
    E "host.Name"

    Out "== timeout"
    sc.Timeout = 300
    sc.AllowUI = False
    X "Do: Loop"
    Out "timeout " & sc.Timeout
    Close #f
End Sub
