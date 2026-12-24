VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "ClassC1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Count As Long
Attribute Count.VB_VarDescription = "the count"
Public Event Changed()
Attribute Changed.VB_Description = "it changed"

Public Function Foo(ByVal i As Long) As Long
Attribute Foo.VB_Description = "foo desc"
    Foo = i * 2
End Function

Public Sub Bar()
Attribute Bar.VB_Description = "bar desc"
Attribute Bar.VB_HelpID = 7
    Count = Count + 1
End Sub

Public Property Get Caption() As String
Attribute Caption.VB_Description = "cap desc"
Attribute Caption.VB_UserMemId = 0
    Caption = "x"
End Property

Public Property Let Caption(ByVal v As String)
End Property

' c1
