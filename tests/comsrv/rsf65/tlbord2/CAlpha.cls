VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CAlpha"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Attribute VB_Description = "The first class"
Option Explicit
Public Enum EAlpha
    eaOne = 1
    eaTwo = 2
End Enum
Public Type TMod
    Count As Long
    Label As String
    Ratio As Double
End Type
Public Event EvA(ByVal x As Long, ByRef Label As String)
Private m_o As Object

Public Function F1(Optional ByVal a As Long = 5, Optional b As Variant) As Long
Attribute F1.VB_Description = "F1 with optional arguments"
Attribute F1.VB_HelpID = 101
    F1 = a
End Function

Public Function GetMod() As TMod
    GetMod.Count = 3
End Function

Public Sub PA(ParamArray Items() As Variant)
End Sub

Public Property Set Obj(ByVal o As Object)
    Set m_o = o
End Property

Public Property Get Obj() As Object
    Set Obj = m_o
End Property

Public Function F2() As Long
    F2 = 2
End Function

Public Function Kind(ByVal k As EAlpha) As EAlpha
    Kind = eaOne
End Function
