VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "CEv"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Implements DirectXEvent
Public n As Long
Private Sub DirectXEvent_DXCallback(ByVal eventid As Long)
    n = n + 1
End Sub
