VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "cString"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private m As String

Public Property Get Value() As String
    Value = m
End Property

Public Property Get Length() As Long
    Length = Len(m)
End Property

Function Append(arg As Variant) As cString
    Dim argObj As cString
    Dim argLen As Long
    Set Append = Me
    If TypeOf arg Is cString Then
        Set argObj = arg
        argLen = argObj.Length
        m = m & argObj.Value
    Else
        argLen = Len(arg)
        m = m & arg
    End If
    m = m & "(" & argLen & ")"
End Function
