Attribute VB_Name = "Module1"
Option Explicit
' w_lasterr (oracle VB-TESTS/DEV-LDE, VB6 native code on Windows 7): Err.LastDllError after Declare calls. Native code
' starts each call from error 0 (a procedure that sets none leaves 0); P-code keeps what the call before left
' (t_declare2, a P-code oracle). lde.c there: the APIs themselves leave 77 (CryptImportKey, CryptSetKeyParam ...).
Private Declare Sub SetLastError Lib "kernel32" (ByVal e As Long)
Private Declare Function GetTickCount Lib "kernel32" () As Long
Private Declare Function MulDiv Lib "kernel32" (ByVal a As Long, ByVal b As Long, ByVal c As Long) As Long
Private Declare Function lstrlenA Lib "kernel32" (ByVal s As String) As Long
Private Declare Function lstrlenP Lib "kernel32" Alias "lstrlenA" (ByVal p As Long) As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function CryptAcquireContext Lib "advapi32" Alias "CryptAcquireContextA" (phProv As Long, ByVal pszContainer As String, ByVal pszProvider As String, ByVal dwProvType As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptReleaseContext Lib "advapi32" (ByVal hProv As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptGenRandom Lib "advapi32" (ByVal hProv As Long, ByVal dwLen As Long, pbBuffer As Any) As Long
Private Declare Function CryptCreateHash Lib "advapi32" (ByVal hProv As Long, ByVal Algid As Long, ByVal hKey As Long, ByVal dwFlags As Long, phHash As Long) As Long
Private Declare Function CryptHashData Lib "advapi32" (ByVal hHash As Long, pbData As Any, ByVal dwDataLen As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptDestroyHash Lib "advapi32" (ByVal hHash As Long) As Long
Private Declare Function CryptImportKey Lib "advapi32" (ByVal hProv As Long, pbData As Any, ByVal dwDataLen As Long, ByVal hPubKey As Long, ByVal dwFlags As Long, phKey As Long) As Long
Private Declare Function CryptSetKeyParam Lib "advapi32" (ByVal hKey As Long, ByVal dwParam As Long, pbData As Any, ByVal dwFlags As Long) As Long
Private Declare Function CryptGetKeyParam Lib "advapi32" (ByVal hKey As Long, ByVal dwParam As Long, pbData As Any, pdwDataLen As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptDestroyKey Lib "advapi32" (ByVal hKey As Long) As Long

Private f As Integer

Private Sub L(ByVal s As String)
    Print #f, s
End Sub

Private Function E() As String
    E = CStr(Err.LastDllError)
End Function

Private Function FromHex(ByVal h As String) As Byte()
    Dim b() As Byte, i As Long
    ReDim b(0 To Len(h) \ 2 - 1)
    For i = 0 To UBound(b)
        b(i) = CByte("&H" & Mid$(h, i * 2 + 1, 2))
    Next
    FromHex = b
End Function

Sub Main()
    Dim r As Long, n As Long, hp As Long, hp2 As Long, hh As Long, hk As Long, hk2 As Long, i As Long, x As Long
    Dim b() As Byte, v(63) As Byte, s As String
    f = FreeFile
    Open App.Path & "\expected\w_lasterr.txt" For Output As #f
    ' -- the calls of lde.c, each after SetLastError 77
    SetLastError 77: r = GetTickCount: L "tick " & Err.LastDllError
    SetLastError 77: r = MulDiv(1, 2, 3): L "muldiv " & Err.LastDllError
    SetLastError 77: r = lstrlenP(0): L "lstrlen 0& " & Err.LastDllError
    SetLastError 77: r = lstrlenA(vbNullString): L "lstrlen vbNullString " & Err.LastDllError
    SetLastError 77: r = lstrlenA("abc"): L "lstrlen abc " & Err.LastDllError
    SetLastError 77: CopyMemory x, v(0), 0: L "copy " & Err.LastDllError
    SetLastError 77: r = CryptAcquireContext(hp, vbNullString, "Microsoft Enhanced RSA and AES Cryptographic Provider", 24, &HF0000000): L "acquire " & r & " " & Err.LastDllError
    SetLastError 77: r = CryptGenRandom(hp, 16, v(0)): L "random " & r & " " & Err.LastDllError
    SetLastError 77: r = CryptCreateHash(hp, &H800C&, 0, 0, hh): L "create hash " & r & " " & Err.LastDllError
    SetLastError 77: r = CryptHashData(hh, v(0), 16, 0): L "hash data " & r & " " & Err.LastDllError
    SetLastError 77: r = CryptDestroyHash(hh): L "destroy hash " & r & " " & Err.LastDllError
    b = FromHex("080200000E660000" & "10000000" & "000102030405060708090A0B0C0D0E0F")
    SetLastError 77: r = CryptImportKey(hp, b(0), 4, 0, 0, hk2): L "import bad " & r & " " & Err.LastDllError
    SetLastError 77: r = CryptImportKey(hp, b(0), UBound(b) + 1, 0, 0, hk): L "import " & r & " " & Err.LastDllError
    i = 99: SetLastError 77: r = CryptSetKeyParam(hk, 4, i, 0): L "set mode bad " & r & " " & Err.LastDllError
    i = 2: SetLastError 77: r = CryptSetKeyParam(hk, 4, i, 0): L "set mode " & r & " " & Err.LastDllError
    SetLastError 77: r = CryptSetKeyParam(hk, 4, i, 0): L "set mode again " & r & " " & Err.LastDllError
    ' -- as w_crypt1: a failed call, then a successful one, the error read through a Function
    i = 99: r = CryptSetKeyParam(hk, 4, i, 0): L "w bad " & r & " err " & E()
    i = 2: r = CryptSetKeyParam(hk, 4, i, 0): L "w good " & r & " err " & E()
    i = 99: r = CryptSetKeyParam(hk, 4, i, 0)
    i = 2: r = CryptSetKeyParam(hk, 4, i, 0): L "w good direct " & r & " " & Err.LastDllError
    i = 99: r = CryptSetKeyParam(hk, 4, i, 0)
    n = 4: r = CryptGetKeyParam(hk, 9, x, n, 0): L "w getkey " & r & " " & Err.LastDllError
    i = 99: r = CryptSetKeyParam(hk, 4, i, 0)
    r = CryptImportKey(hp, b(0), UBound(b) + 1, 0, 0, hk2): L "w import " & r & " " & Err.LastDllError
    ' -- what is between two calls: string work, an error trapped
    SetLastError 77: s = "a" & CStr(5) & Space$(3): r = GetTickCount: L "string work then tick " & Err.LastDllError
    SetLastError 77: b = FromHex("0102"): r = GetTickCount: L "fromhex then tick " & Err.LastDllError
    SetLastError 77: L "print": r = GetTickCount: L "print then tick " & Err.LastDllError
    SetLastError 77
    On Error Resume Next
    Err.Raise 5
    On Error GoTo 0
    r = GetTickCount: L "raise then tick " & Err.LastDllError
    SetLastError 77: r = CryptDestroyKey(hk2): L "destroy key " & r & " " & Err.LastDllError
    SetLastError 77: r = CryptReleaseContext(hp, 0): L "release " & r & " " & Err.LastDllError
    Close #f
End Sub
