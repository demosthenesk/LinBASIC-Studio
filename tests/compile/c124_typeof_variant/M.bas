Attribute VB_Name = "M"
Option Explicit
Dim f As Integer

Function T1(v As Variant) As String
    On Error GoTo e
    If TypeOf v Is cString Then T1 = "T" Else T1 = "F"
    Exit Function
e:  T1 = "E" & Err.Number
End Function

Function T2(v As Variant) As String
    On Error GoTo e
    If TypeOf v Is cOther Then T2 = "T" Else T2 = "F"
    Exit Function
e:  T2 = "E" & Err.Number
End Function

Function T3(v As Variant) As String
    On Error GoTo e
    If TypeOf v Is Object Then T3 = "T" Else T3 = "F"
    Exit Function
e:  T3 = "E" & Err.Number
End Function

Function T4(v As Variant) As String
    On Error GoTo e
    If TypeOf v Is Collection Then T4 = "T" Else T4 = "F"
    Exit Function
e:  T4 = "E" & Err.Number
End Function

Function T5(v As Variant) As String
    On Error GoTo e
    If Not TypeOf v Is cString Then T5 = "T" Else T5 = "F"
    Exit Function
e:  T5 = "E" & Err.Number
End Function

Function T6(ByVal v As Variant) As String
    Dim b As Boolean
    On Error GoTo e
    b = TypeOf v Is cString
    T6 = IIf(b, "T", "F")
    Exit Function
e:  T6 = "E" & Err.Number
End Function

Function T7(ByVal v As Variant) As String
    On Error GoTo e
    Select Case True
    Case TypeOf v Is cOther: T7 = "T"
    Case Else: T7 = "F"
    End Select
    Exit Function
e:  T7 = "E" & Err.Number
End Function

Sub P(ByVal nm As String, v As Variant)
    Print #f, nm & ": cls=" & T1(v) & " other=" & T2(v) & " obj=" & T3(v) & " col=" & T4(v) & " not=" & T5(v) & " byval=" & T6(v) & " case=" & T7(v)
End Sub

Sub Main()
    Dim v As Variant, la() As Long, va(1) As Variant
    Dim o As Object, c As cString, s As cString, r As String
    f = FreeFile
    Open "out.txt" For Output As #f
    v = "abc": P "String", v
    v = "": P "EmptyString", v
    v = CInt(5): P "Integer", v
    v = CLng(7): P "Long", v
    v = 1.5: P "Double", v
    v = True: P "Boolean", v
    v = CCur(2): P "Currency", v
    v = #1/2/2003#: P "Date", v
    v = CByte(3): P "Byte", v
    v = Empty: P "Empty", v
    v = Null: P "Null", v
    Set v = Nothing: P "Nothing", v
    v = CVErr(5): P "Error", v
    v = Array(1, 2): P "VarArray", v
    ReDim la(2): v = la: P "LongArray", v
    Set v = New cString: P "cString", v
    Set v = New cOther: P "cOther", v
    Set v = New Collection: P "Collection", v
    Set v = CreateObject("Scripting.Dictionary"): P "Dictionary", v
    P "LiteralStr", "xyz"
    P "Literal5", 5
    va(0) = "x": P "ArrElemStr", va(0)
    Set va(1) = New cString: P "ArrElemObj", va(1)
    Set o = Nothing
    On Error Resume Next
    Err.Clear: r = IIf(TypeOf o Is cString, "T", "F"): If Err Then r = "E" & Err.Number
    Print #f, "ObjNothing: cls=" & r
    Err.Clear: r = IIf(TypeOf o Is Object, "T", "F"): If Err Then r = "E" & Err.Number
    Print #f, "ObjNothing: obj=" & r
    Set o = New cOther
    Err.Clear: r = IIf(TypeOf o Is cString, "T", "F") & IIf(TypeOf o Is cOther, "T", "F"): If Err Then r = "E" & Err.Number
    Print #f, "ObjOther: cls,other=" & r
    Set c = Nothing
    Err.Clear: r = IIf(TypeOf c Is cString, "T", "F"): If Err Then r = "E" & Err.Number
    Print #f, "cStringNothing: cls=" & r
    On Error GoTo 0
    Set s = New cString
    Set c = New cString
    c.Append "Q"
    s.Append("abc").Append(5).Append(c).Append 1.5
    Print #f, "Append: " & s.Value & " len=" & s.Length
    Close #f
End Sub
