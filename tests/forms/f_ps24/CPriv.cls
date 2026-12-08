VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 1  'Persistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CPriv"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' a Private class with Persistable = 1 in its header: VB6 keeps it (oracle DEV-24/ps3)
Public S As String

Private Sub Class_InitProperties()
    P "  CPriv InitProperties"
    S = "init"
End Sub
Private Sub Class_ReadProperties(PropBag As PropertyBag)
    S = PropBag.ReadProperty("S", "?")
    P "  CPriv ReadProperties S=" & S
End Sub
Private Sub Class_WriteProperties(PropBag As PropertyBag)
    P "  CPriv WriteProperties"
    PropBag.WriteProperty "S", S, "?"
End Sub
