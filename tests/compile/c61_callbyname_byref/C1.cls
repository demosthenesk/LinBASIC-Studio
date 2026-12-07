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
Public Function Measure(ByVal a As Single, w As Single, h As Single) As Long
    w = a * 2
    h = a + 1
    Measure = 9
End Function
Public Property Get Twice(ByVal n As Long) As Long
    Twice = n * 2
End Property
