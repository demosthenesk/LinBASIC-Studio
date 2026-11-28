VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "CNoHr"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Implements ILbNoHr
Private n As Long
Private Function ILbNoHr_Count() As Long
    ILbNoHr_Count = n
End Function
Private Sub ILbNoHr_Reset()
    n = 0
End Sub
Private Sub ILbNoHr_Add(ByVal Value As Long)
    n = n + Value
End Sub
