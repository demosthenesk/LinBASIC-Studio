VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Class2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Attribute VB_HelpID = 9
Attribute VB_Description = "Class two"
Attribute VB_Ext_KEY = "SavedWithClassBuilder6" ,"Yes"
Attribute VB_Ext_KEY = "Top_Level" ,"No"
Option Explicit
Public Value As Long
Attribute Value.VB_VarUserMemId = 0
Attribute Value.VB_VarProcData = ";Data"
Attribute Value.VB_VarHelpID = 3
Attribute Value.VB_VarDescription = "A value"
Public Other As String
Private mCap As String
Public Event Changed(ByVal What As String)
Attribute Changed.VB_Description = "Fired"

Public Property Get Caption() As String
Attribute Caption.VB_Description = "New caption"
Attribute Caption.VB_ProcData.VB_Invoke_Property = "Page1"
    Caption = mCap
End Property

Public Property Let Caption(ByVal v As String)
    mCap = v
End Property

Public Function Item(ByVal i As Long) As Long
Attribute Item.VB_UserMemId = 0
    Item = i
End Function

Public Sub Hidden1()
Attribute Hidden1.VB_MemberFlags = "40"
End Sub

Public Sub Plain()
Attribute Plain.VB_Description = "Plain sub"
Attribute Plain.VB_UserMemId = -552
Attribute Plain.VB_MemberFlags = "40"
End Sub

Friend Sub Fr()
End Sub
