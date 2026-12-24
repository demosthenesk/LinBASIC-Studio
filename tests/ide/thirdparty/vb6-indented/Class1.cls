VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Class1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mName As String
Public Property Get Name() As String
Attribute Name.VB_Description = "The name"
    Name = mName
End Property
Public Property Let Name(ByVal v As String)
    If Len(v) > 0 Then
        mName = v
    End If
End Property
Public Function Describe() As String
    Dim i As Integer
    For i = 1 To 2
        Describe = Describe & mName
    Next
End Function
