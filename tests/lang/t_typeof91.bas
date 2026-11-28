Attribute VB_Name = "ModTypeOf91"
Option Explicit
' Phase 15: TypeOf Nothing Is <any type> is error 91 (VB6 oracle DEV-15/c_typeof: a class, Collection, Object,
' an interface of a type library); the Boolean it was to go into keeps its value.

Public Sub T_TypeOf91(f As Integer)
    Dim n As Object, c As Collection, b As Boolean
    On Error Resume Next
    b = True
    b = TypeOf n Is Collection
    Print #f, "1 " & b & " " & Err.Number
    Err.Clear
    b = False
    b = TypeOf n Is Object
    Print #f, "2 " & b & " " & Err.Number
    Err.Clear
    b = True
    b = TypeOf c Is Collection
    Print #f, "3 " & b & " " & Err.Number
    Err.Clear
    Set c = New Collection
    b = TypeOf c Is Collection
    Print #f, "4 " & b & " " & Err.Number
    Err.Clear
End Sub
