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
Public Sub Argument(ByVal s As String)
    Err.Raise ErrorCode.Argument, , s
End Sub
Public Function Codes() As String
    Codes = ErrorCode.Argument & " " & ErrorCode.NoError & " " & ErrorCode.IndexOutOfRange
End Function
