VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "ClassB"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
' top2
Option Explicit
Public Value As Long
Attribute Value.VB_VarDescription = "The value"
Private mCap As String
Public Sub Added()
Attribute Added.VB_Description = "Via insert"
End Sub

Public Property Let Caption(ByVal v As String)
Attribute Caption.VB_Description = "Title"
Attribute Caption.VB_UserMemId = 0
    mCap = v
End Property

' comment before Foo
Public Function Foo(ByVal j As Long) As Long
    ' ins1
    Foo = i * 2
End Function

Public Sub Baz()
    Debug.Print "VB_Description"
