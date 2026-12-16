VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "C1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Public Log As String
Public Function A(Optional ByVal K As String = "") As C1
   Log = Log & "A(" & K & ") "
   Set A = Me
End Function
Public Property Get P() As C1
   Log = Log & "P "
   Set P = Me
End Property
Public Function D() As C1
   Dim n As New C1
   Set P = n
   Log = Log & "D-end "
End Function
Public Function B() As C1
   Dim n As New C1
   Set A = n
   Log = Log & "B-end "
End Function
