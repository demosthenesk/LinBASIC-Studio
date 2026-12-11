Attribute VB_Name = "Module1"
Option Explicit
' Phase 37 test w_crypt2 (oracle c1b): CryptoAPI of advapi32 (CSP), VB6 on Windows 7
Private Declare Function CryptAcquireContext Lib "advapi32" Alias "CryptAcquireContextA" (phProv As Long, ByVal pszContainer As String, ByVal pszProvider As String, ByVal dwProvType As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptReleaseContext Lib "advapi32" (ByVal hProv As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptCreateHash Lib "advapi32" (ByVal hProv As Long, ByVal Algid As Long, ByVal hKey As Long, ByVal dwFlags As Long, phHash As Long) As Long
Private Declare Function CryptHashData Lib "advapi32" (ByVal hHash As Long, pbData As Any, ByVal dwDataLen As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptGetHashParam Lib "advapi32" (ByVal hHash As Long, ByVal dwParam As Long, pbData As Any, pdwDataLen As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptSetHashParam Lib "advapi32" (ByVal hHash As Long, ByVal dwParam As Long, pbData As Any, ByVal dwFlags As Long) As Long
Private Declare Function CryptDestroyHash Lib "advapi32" (ByVal hHash As Long) As Long
Private Declare Function CryptDeriveKey Lib "advapi32" (ByVal hProv As Long, ByVal Algid As Long, ByVal hBaseData As Long, ByVal dwFlags As Long, phKey As Long) As Long
Private Declare Function CryptGenKey Lib "advapi32" (ByVal hProv As Long, ByVal Algid As Long, ByVal dwFlags As Long, phKey As Long) As Long
Private Declare Function CryptImportKey Lib "advapi32" (ByVal hProv As Long, pbData As Any, ByVal dwDataLen As Long, ByVal hPubKey As Long, ByVal dwFlags As Long, phKey As Long) As Long
Private Declare Function CryptExportKey Lib "advapi32" (ByVal hKey As Long, ByVal hExpKey As Long, ByVal dwBlobType As Long, ByVal dwFlags As Long, pbData As Any, pdwDataLen As Long) As Long
Private Declare Function CryptDestroyKey Lib "advapi32" (ByVal hKey As Long) As Long
Private Declare Function CryptEncrypt Lib "advapi32" (ByVal hKey As Long, ByVal hHash As Long, ByVal Final As Long, ByVal dwFlags As Long, pbData As Any, pdwDataLen As Long, ByVal dwBufLen As Long) As Long
Private Declare Function CryptDecrypt Lib "advapi32" (ByVal hKey As Long, ByVal hHash As Long, ByVal Final As Long, ByVal dwFlags As Long, pbData As Any, pdwDataLen As Long) As Long
Private Declare Function CryptGetKeyParam Lib "advapi32" (ByVal hKey As Long, ByVal dwParam As Long, pbData As Any, pdwDataLen As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptSetKeyParam Lib "advapi32" (ByVal hKey As Long, ByVal dwParam As Long, pbData As Any, ByVal dwFlags As Long) As Long
Private Declare Function CryptSignHash Lib "advapi32" Alias "CryptSignHashA" (ByVal hHash As Long, ByVal dwKeySpec As Long, ByVal sDescription As String, ByVal dwFlags As Long, pbSignature As Any, pdwSigLen As Long) As Long
Private Declare Function CryptVerifySignature Lib "advapi32" Alias "CryptVerifySignatureA" (ByVal hHash As Long, pbSignature As Any, ByVal dwSigLen As Long, ByVal hPubKey As Long, ByVal sDescription As String, ByVal dwFlags As Long) As Long
Private Declare Function CryptGetUserKey Lib "advapi32" (ByVal hProv As Long, ByVal dwKeySpec As Long, phUserKey As Long) As Long
Private Declare Function CryptGenRandom Lib "advapi32" (ByVal hProv As Long, ByVal dwLen As Long, pbBuffer As Any) As Long
Private Declare Function CryptEnumProviders Lib "advapi32" Alias "CryptEnumProvidersA" (ByVal dwIndex As Long, ByVal pdwReserved As Long, ByVal dwFlags As Long, pdwProvType As Long, ByVal pszProvName As String, pcbProvName As Long) As Long
Private Declare Function CryptGetProvParam Lib "advapi32" (ByVal hProv As Long, ByVal dwParam As Long, pbData As Any, pdwDataLen As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptDuplicateHash Lib "advapi32" (ByVal hHash As Long, ByVal pdwReserved As Long, ByVal dwFlags As Long, phHash As Long) As Long

Private Const MS_DEF_PROV = "Microsoft Base Cryptographic Provider v1.0"
Private Const MS_ENHANCED_PROV = "Microsoft Enhanced Cryptographic Provider v1.0"
Private Const MS_ENH_RSA_AES_PROV = "Microsoft Enhanced RSA and AES Cryptographic Provider"
Private Const VERIFY = &HF0000000

Private fo As Integer

Private Sub L(ByVal s As String)
    Print #fo, s
End Sub

Private Function E() As String
    E = Hex$(Err.LastDllError)
End Function

Private Function HB(b() As Byte, ByVal n As Long) As String
    Dim i As Long, s As String
    For i = 0 To n - 1
        s = s & Right$("0" & Hex$(b(i)), 2)
    Next
    HB = s
End Function

Private Function FromHex(ByVal h As String) As Byte()
    Dim b() As Byte, i As Long
    ReDim b(0 To Len(h) \ 2 - 1)
    For i = 0 To UBound(b)
        b(i) = CByte("&H" & Mid$(h, i * 2 + 1, 2))
    Next
    FromHex = b
End Function

Private Function AB(ByVal s As String) As Byte()
    AB = StrConv(s, vbFromUnicode)
End Function

Private Function Prov(ByVal p As String, ByVal t As Long) As Long
    Dim h As Long
    If CryptAcquireContext(h, vbNullString, p, t, VERIFY) = 0 Then L "acquire " & p & " " & t & " err " & E() Else Prov = h
End Function

Private Function HashHex(ByVal hp As Long, ByVal alg As Long, ByVal s As String) As String
    Dim hh As Long, b() As Byte, v(0 To 63) As Byte, n As Long, r As Long
    If CryptCreateHash(hp, alg, 0, 0, hh) = 0 Then HashHex = "create err " & E(): Exit Function
    If Len(s) Then b = AB(s): r = CryptHashData(hh, b(0), Len(s), 0) Else r = CryptHashData(hh, ByVal 0&, 0, 0)
    If r = 0 Then HashHex = "data err " & E(): CryptDestroyHash hh: Exit Function
    n = 64
    If CryptGetHashParam(hh, 2, v(0), n, 0) = 0 Then HashHex = "get err " & E() Else HashHex = HB(v, n)
    CryptDestroyHash hh
End Function

Private Function KP(ByVal hk As Long, ByVal p As Long) As String
    Dim v As Long, n As Long
    n = 4
    If CryptGetKeyParam(hk, p, v, n, 0) = 0 Then KP = "err " & E() Else KP = CStr(v)
End Function

Private Function EncHex(ByVal hk As Long, ByVal s As String) As String
    Dim b(0 To 127) As Byte, t() As Byte, n As Long, i As Long, d(0 To 127) As Byte
    t = AB(s)
    For i = 0 To UBound(t): b(i) = t(i): Next
    n = Len(s)
    If CryptEncrypt(hk, 0, 1, 0, b(0), n, 128) = 0 Then EncHex = "enc err " & E(): Exit Function
    EncHex = HB(b, n)
    For i = 0 To n - 1: d(i) = b(i): Next
    If CryptDecrypt(hk, 0, 1, 0, d(0), n) = 0 Then EncHex = EncHex & " dec err " & E(): Exit Function
    EncHex = EncHex & " dec " & StrConv(LeftB$(d, n), vbUnicode)
End Function

Private Sub Main()
    fo = FreeFile
    Open App.Path & "\expected\w_crypt2.txt" For Output As #fo
    Dim hp As Long, hh As Long, hk As Long, r As Long, n As Long, b() As Byte, ex(0 To 255) As Byte, v(0 To 63) As Byte
    Dim ha, ca, fl, s As String, i As Long
    Dim pv, pn
    pv = Array(MS_DEF_PROV, MS_ENHANCED_PROV, "Microsoft Strong Cryptographic Provider")
    For i = 0 To 2
        If CryptAcquireContext(hp, vbNullString, pv(i), 1, VERIFY) = 0 Then L "acquire err " & E()
        For Each ha In Array(&H8003&, &H8004&)
            For Each ca In Array(&H6801&, &H6602&, &H6601&, &H6603&)
                For Each fl In Array(0, 1, &H11, &H280001, &H380001, &H400001, &H800001, &H280011, &H380000)
                    CryptCreateHash hp, ha, 0, 0, hh
                    b = AB("password"): CryptHashData hh, b(0), 8, 0
                    s = "derive " & i & " " & Hex$(ha) & " " & Hex$(ca) & " fl " & Hex$(fl) & ": "
                    If CryptDeriveKey(hp, ca, hh, fl, hk) = 0 Then
                        L s & "err " & E()
                    Else
                        n = 256
                        If CryptExportKey(hk, 0, 8, 0, ex(0), n) Then s = s & "blob " & HB(ex, n) Else s = s & "export err " & E()
                        s = s & " keylen " & KP(hk, 9) & " eff " & KP(hk, 19)
                        n = 64: If CryptGetKeyParam(hk, 2, v(0), n, 0) Then s = s & " salt " & HB(v, n) Else s = s & " salt err " & E()
                        s = s & " enc " & EncHex(hk, "The quick brown fox")
                        L s
                        CryptDestroyKey hk
                    End If
                    CryptDestroyHash hh
                Next
            Next
        Next
        For Each ca In Array(&H6801&, &H6602&, &H6601&)
            r = CryptGenKey(hp, ca, 1, hk): s = "genkey " & i & " " & Hex$(ca) & " " & r & " keylen " & KP(hk, 9)
            n = 64: If CryptGetKeyParam(hk, 2, v(0), n, 0) Then s = s & " salt " & n Else s = s & " salt err " & E()
            L s: CryptDestroyKey hk
        Next
        r = CryptGenKey(hp, 1, 0, hk): L "genkey rsa " & i & " " & r & " keylen " & KP(hk, 9): CryptDestroyKey hk
        For Each ha In Array(&H8001&, &H8002&, &H8003&, &H8004&, &H800C&)
            r = CryptCreateHash(hp, ha, 0, 0, hh): L "hash " & i & " " & Hex$(ha) & " " & r & " err " & E(): If r Then CryptDestroyHash hh
        Next
        CryptReleaseContext hp, 0
    Next
    L "end"
    Close #fo
End Sub
