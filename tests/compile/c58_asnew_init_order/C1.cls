VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "C1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Id As Long
Private mD As New C2
Private Sub Class_Initialize()
    N1 = N1 + 1
    Id = N1
    Log "C1 init " & Id
    Log "C1 sees D " & mD.Id
End Sub
Public Sub Hello(ByVal s As String)
    Log "C1.Hello " & Id & " from " & s
End Sub
