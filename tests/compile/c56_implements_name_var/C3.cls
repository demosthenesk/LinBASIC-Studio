VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "C3"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Implements I1
Private Sub I1_Foo()
End Sub
Public Function R() As String
    R = TypeName(I1) & " " & (I1 Is Nothing)
End Function
