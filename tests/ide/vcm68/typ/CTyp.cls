VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CTyp"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements IShape

Public Type TRec
    A As Long
    S As String
End Type

Private m_v As Variant
Private m_o As Object

Public Event Ev2(ByVal S As String, X As Long)

Public Function F1(ByVal a As Byte, ByVal b As Integer, ByVal c As Single, ByVal d As Currency, ByVal e As Date, ByVal f As Boolean, ByVal g As Object, h As TRec, ByVal i As StdFont, ByVal j As Variant, ByVal k As IUnknown) As Integer
End Function

Public Function F2() As Long()
End Function

Public Function F3(k() As String, Optional ByVal o As Variant, Optional ByVal s As String = "x", Optional ByVal dd As Double = 1.5, Optional ByVal bb As Boolean = True) As Boolean
End Function

Public Property Get Value() As Variant
Attribute Value.VB_UserMemId = 0
    Value = m_v
End Property

Public Property Let Value(ByVal v As Variant)
    m_v = v
End Property

Public Property Get Obj() As Object
    Set Obj = m_o
End Property

Public Property Set Obj(ByVal v As Object)
    Set m_o = v
End Property

Public Property Get RO() As Long
End Property

Public Property Let WO(ByVal v As Long)
End Property

Public Sub Secret()
Attribute Secret.VB_MemberFlags = "40"
End Sub

Public Function GetRec() As TRec
End Function

Public Function Shape() As IShape
End Function

Private Sub IShape_Draw(ByVal Size As Single)
End Sub
