VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "C2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Id As Long
Private Sub Class_Initialize()
    N2 = N2 + 1
    Id = N2
    Log "C2 init " & Id
    If N2 < 4 Then G.Hello "C2 " & Id
End Sub
