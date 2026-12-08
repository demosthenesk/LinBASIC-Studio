Attribute VB_Name = "M"
Option Explicit
Dim f As Integer

Sub Show(ByVal t As String, v As Variant)
    Print #f, t; " err"; Err.Number; " vt"; VarType(v); " "; IIf(IsObject(v), "obj", "")
    Err.Clear
End Sub

Function GetObj() As Object
    Set GetObj = New CNoDef
End Function
Function GetVar() As Variant
    Set GetVar = New CNoDef
End Function
Function Coll() As Collection
    Static c As Collection
    If c Is Nothing Then Set c = New Collection: c.Add New CNoDef
    Set Coll = c
End Function

Sub Main()
    Dim v As Variant, o As Object, n As CNoDef, d As CDef, vo As Variant, s As String, w As Variant
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    Set n = New CNoDef: Set o = n: Set vo = n: Set d = New CDef
    v = 5: v = o: Show "obj 438", v
    v = 5: v = n: Show "early 438", v
    v = 5: v = vo: Show "variant 438", v
    v = "abc": v = o: Show "str before", v
    Set w = n: v = 7: Set v = n: v = o: Show "v was obj", v
    v = 5: Set o = Nothing: v = o: Show "nothing 91", v
    v = 5: v = d: Show "default raises 5", v
    v = 5: Set vo = d: v = vo: Show "variant default 5", v
    s = "keep": s = n: Print #f, "string err"; Err.Number; " s="; s: Err.Clear
    v = 5: v = GetObj(): Show "func obj 438", v
    v = 5: v = GetVar(): Show "func var 438", v
    v = 5: v = Coll(1): Show "coll item 438", v
    v = 5: v = Coll.Item(1): Show "coll item2 438", v
    Dim a(1) As Variant
    a(0) = 5: a(0) = n: Show "elem 438", a(0)
    Close #f
End Sub
