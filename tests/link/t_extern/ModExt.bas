Attribute VB_Name = "ModExt"
Option Explicit
' issue #13 (Erol-2022): AddressOf a Declare of an object file gives the address of its symbol - here the data block
' of bin2coff's Text.obj (_pString: "This is a test." and a NUL, _pString_size: 16), as EXTERN of MASM / POASM gives
' it. Text.obj is an x86 object of data alone: win64 and Linux programs get it made for them (coff.py coff_retarget).
Private Declare Sub pString CDecl Lib "Text.obj" ()
Private Declare Sub pString_size CDecl Lib "Text.obj" ()
Private Declare Function lstrcpynA Lib "kernel32" (ByVal lpString1 As String, ByVal lpString2 As Long, _
    ByVal iMaxLength As Long) As Long
Private Declare Function lstrlenA Lib "kernel32" (ByVal lpString As Long) As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, ByVal Source As Long, _
    ByVal Length As Long)
Private f As Integer

Private Sub W(ByVal s As String)
    Print #f, s
End Sub

Private Function Addr(ByVal a As Long) As Long
    Addr = a
End Function

Sub Main()
    Dim p As Long, s As String, n As Long, b() As Byte, i As Long, t As String, c As Byte
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    p = Addr(AddressOf pString)
    W "address " & (p <> 0)
    s = String$(64, vbNullChar)
    lstrcpynA s, p, 63
    s = Left$(s, InStr(s, vbNullChar) - 1)
    W "lstrcpyn [" & s & "]"
    W "lstrlen " & lstrlenA(p)
    CopyMemory n, AddressOf pString_size, 4
    W "size " & n
    ReDim b(n - 1)
    CopyMemory b(0), p, n
    For i = 0 To n - 1
        t = t & Hex$(b(i)) & " "
    Next
    W "bytes " & t
    CopyMemory c, p + 10, 1
    W "offset 10 " & Chr$(c)
    W "same " & (Addr(AddressOf pString) = p)
    W "strconv [" & Left$(StrConv(b, vbUnicode), n - 1) & "]"
    Close #f
End Sub
