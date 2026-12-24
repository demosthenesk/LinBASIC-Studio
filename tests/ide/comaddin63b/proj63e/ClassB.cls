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
Option Explicit
Public Value As Long
Attribute Value.VB_VarDescription = "The value"
Private mCap As String

Public Property Get Caption() As String
Attribute Caption.VB_Description = "Title"
Attribute Caption.VB_UserMemId = 0
    Caption = mCap
End Property

Public Property Let Caption(ByVal v As String)
    mCap = v
End Property

' comment before Foo
Public Function Foo(ByVal i As Long) As Long
Attribute Foo.VB_Description = "Foo it"
Attribute Foo.VB_HelpID = 7
    Foo = i * 2
End Function

Public Sub Bar()
Attribute Bar.VB_MemberFlags = "40"
    Debug.Print "VB_Description"
End Sub
