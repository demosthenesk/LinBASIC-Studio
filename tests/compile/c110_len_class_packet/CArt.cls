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
  id As String * 8
  op As Integer
  ver As Integer
  ip(3) As Byte
  port As Integer
  nm As String * 18
  st(1) As Byte
End Type
Private ArtPollReply As TArt
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Public Sub Reply()
  Dim buf As String
  Dim byBuffer(Len(ArtPollReply)) As Byte
  ArtPollReply.id = "Art-Net"
  ArtPollReply.op = &H2100
  ArtPollReply.ip(0) = 192: ArtPollReply.ip(3) = 7
  ArtPollReply.nm = "Node"
  CopyMemory byBuffer(0), ArtPollReply, Len(ArtPollReply)
  buf = Left$(StrConv(byBuffer, 64), Len(ArtPollReply))
  P UBound(byBuffer), Len(buf), LenB(ArtPollReply)
  Dim i As Long, h As String
  For i = 1 To Len(buf): h = h & Right$("0" & Hex$(Asc(Mid$(buf, i, 1))), 2): Next
  P h
End Sub
Private Sub P(ParamArray a())
  Dim i As Long, s As String
  For i = 0 To UBound(a): s = s & " " & a(i): Next
  Print #1, Trim$(s)
End Sub
