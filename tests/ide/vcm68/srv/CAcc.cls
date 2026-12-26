VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CAcc"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Attribute VB_Description = "An accumulator"
Option Explicit

Public Enum AccMode
    amAdd = 0
    amSub = 1
End Enum

Public Event Changed(ByVal NewValue As Long)

Private m_Name As String
Public Total As Double

Public Function Add(ByVal A As Long, Optional ByVal B As Long = 5) As Long
Attribute Add.VB_Description = "Adds two numbers"
    Add = A + B
    RaiseEvent Changed(Add)
End Function

Public Property Get Name() As String
    Name = m_Name
End Property

Public Property Let Name(ByVal v As String)
    m_Name = v
End Property

Public Sub DoIt(X As Variant, Mode As AccMode, ParamArray Rest() As Variant)
End Sub

Public Function Child() As CNoCreate
    Set Child = New CNoCreate
End Function
