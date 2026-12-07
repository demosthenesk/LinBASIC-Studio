VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "cT"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private m_b() As Byte

Public Function Recv(Buffer() As Byte, Optional ByVal NeedLen As Long, Optional ByVal Timeout As Long, _
        Optional HostAddress As String = "h", Optional HostPort As Long) As Boolean
    Log "Recv " & NeedLen & " " & Timeout & " " & HostAddress & " " & HostPort
    Recv = True
End Function

Public Property Get LastError() As VBA.ErrObject
    Set LastError = Err
End Property

Public Property Get Contents() As Byte()
    Contents = m_b
End Property

Public Function ToJ() As Byte()
    ToJ = m_b
End Function

Private Sub Class_Initialize()
    m_b = StrConv("abc", vbFromUnicode)
End Sub
