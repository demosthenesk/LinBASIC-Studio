VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "CArt"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Private Type TArt
  a As Long
  b As Integer
End Type
Private R As TArt
Private gb(Len(R)) As Byte
Public Sub Reply()
  Open App.Path & "\out.txt" For Output As #1
  Print #1, UBound(gb)
  Close #1
End Sub
