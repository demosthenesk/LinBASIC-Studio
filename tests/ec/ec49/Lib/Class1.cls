VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Class1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Public Prop1 As Long
'@TOP

Public Sub Work(ByVal n As Long)
    Dim i As Long, s As String
    i = 1
    s = "a"
    Stop
    'CUR
    Debug.Print "work n=" & n & " i=" & i & " s=" & s & " p=" & Prop1
End Sub

Public Sub Other(ByVal n As Long)
    'OTH
    Debug.Print "other n=" & n
End Sub
