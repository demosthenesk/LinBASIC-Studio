VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 1  'Persistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CPoint"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Public X As Long
Public Y As Double
Public Name As String
Public Log As String

Private Sub Class_InitProperties()
    Log = Log & "init;"
End Sub

Private Sub Class_ReadProperties(PropBag As PropertyBag)
    X = PropBag.ReadProperty("X", -1)
    Y = PropBag.ReadProperty("Y", 0)
    Name = PropBag.ReadProperty("Name", "")
    Log = Log & "read;"
End Sub

Private Sub Class_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "X", X, -1
    PropBag.WriteProperty "Y", Y
    PropBag.WriteProperty "Name", Name
    Log = Log & "write;"
End Sub
