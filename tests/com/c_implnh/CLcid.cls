VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "CLcid"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Implements ILbLcid
Private n As Long
Private Function ILbLcid_Locale() As Long
    ILbLcid_Locale = 1
End Function
Private Sub ILbLcid_Add(ByVal Value As Long)
    n = n + Value
End Sub
