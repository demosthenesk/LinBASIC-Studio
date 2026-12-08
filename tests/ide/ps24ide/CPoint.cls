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
Public Name As String
Public Child As CPoint

Private Sub Class_ReadProperties(PropBag As PropertyBag)
    X = PropBag.ReadProperty("X", 0)
    Name = PropBag.ReadProperty("Name", "")
    Set Child = PropBag.ReadProperty("Child", Nothing)
End Sub

Private Sub Class_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "X", X, 0
    PropBag.WriteProperty "Name", Name, ""
    PropBag.WriteProperty "Child", Child, Nothing
End Sub
