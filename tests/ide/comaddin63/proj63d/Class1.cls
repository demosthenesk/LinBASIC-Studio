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
Attribute VB_Description = "Class one"
Attribute VB_HelpID = 4
Attribute VB_Ext_KEY = "SavedWithClassBuilder6" ,"Yes"
Attribute VB_Ext_KEY = "Top_Level" ,"Yes"
Option Explicit
Public Value As Long
Attribute Value.VB_VarDescription = "The value"
Attribute Value.VB_VarHelpID = 6
Attribute Value.VB_VarUserMemId = 0
Public Other As String
Private mCap As String
Public Event Changed(ByVal What As String)
Attribute Changed.VB_Description = "It changed"

Public Property Get Caption() As String
Attribute Caption.VB_Description = "Title Text"
Attribute Caption.VB_HelpID = 5
Attribute Caption.VB_ProcData.VB_Invoke_Property = ";Appearance"
Attribute Caption.VB_UserMemId = -518
Attribute Caption.VB_MemberFlags = "200"
    Caption = mCap
End Property

Public Property Let Caption(ByVal v As String)
    mCap = v
End Property

Public Function Item(ByVal i As Long) As Long
    Item = i
End Function

Public Sub Hidden1()
Attribute Hidden1.VB_MemberFlags = "40"
End Sub

Public Sub Plain()
End Sub

Friend Sub Fr()
End Sub
