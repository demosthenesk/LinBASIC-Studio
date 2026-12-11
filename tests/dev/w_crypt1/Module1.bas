Attribute VB_Name = "Module1"
Option Explicit
' Phase 37 test w_crypt1 (oracle c1): CryptoAPI of advapi32 (CSP), VB6 on Windows 7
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
    Open App.Path & "\expected\w_crypt1.txt" For Output As #fo
    Dim hp As Long, hp2 As Long, hp3 As Long, r As Long, i As Long, j As Long, k As Long
    ' providers
    Dim pt As Long, nm As String, n As Long
    i = 0
    Do
        nm = String$(200, 0): n = 200
        If CryptEnumProviders(i, 0, 0, pt, nm, n) = 0 Then L "enum end err " & E(): Exit Do
        L "prov " & i & " type " & pt & " " & Left$(nm, n - 1)
        i = i + 1
    Loop
    ' contexts
    hp = Prov(vbNullString, 1): L "default full " & (hp <> 0)
    hp2 = Prov(MS_ENHANCED_PROV, 1): L "enhanced " & (hp2 <> 0)
    hp3 = Prov(MS_ENH_RSA_AES_PROV, 24): L "aes " & (hp3 <> 0)
    Dim hx As Long
    hx = Prov("No such provider", 1)
    hx = Prov(MS_ENH_RSA_AES_PROV, 1)
    hx = Prov(MS_DEF_PROV, 24)
    hx = Prov(vbNullString, 24): L "default aes " & (hx <> 0): If hx Then CryptReleaseContext hx, 0
    Dim bn(0 To 255) As Byte
    n = 256
    If CryptGetProvParam(hp3, 4, bn(0), n, 0) Then L "provparam name " & StrConv(LeftB$(bn, n - 1), vbUnicode) Else L "provparam err " & E()
    n = 4
    If CryptGetProvParam(hp3, 16, i, n, 0) Then L "provparam type " & i Else L "provparam type err " & E()
    ' hashes
    Dim algs, an, s
    algs = Array(&H8003&, &H8004&, &H800C&, &H800D&, &H800E&, &H8001&, &H8002&)
    an = Array("MD5", "SHA1", "SHA256", "SHA384", "SHA512", "MD2", "MD4")
    For i = 0 To UBound(algs)
        For Each s In Array("", "abc")
            L "hash full " & an(i) & " [" & s & "] " & HashHex(hp, algs(i), s)
            L "hash aes " & an(i) & " [" & s & "] " & HashHex(hp3, algs(i), s)
        Next
    Next
    ' hash params and states
    Dim hh As Long, hh2 As Long, v(0 To 63) As Byte, b() As Byte
    CryptCreateHash hp3, &H800C&, 0, 0, hh
    n = 4: r = CryptGetHashParam(hh, 1, i, n, 0): L "HP_ALGID " & r & " " & Hex$(i) & " n " & n
    n = 4: r = CryptGetHashParam(hh, 4, i, n, 0): L "HP_HASHSIZE " & r & " " & i
    n = 2: r = CryptGetHashParam(hh, 4, i, n, 0): L "HP_HASHSIZE small " & r & " err " & E() & " n " & n
    b = AB("ab"): CryptHashData hh, b(0), 2, 0
    r = CryptDuplicateHash(hh, 0, 0, hh2): L "duplicate " & r
    b = AB("c"): CryptHashData hh, b(0), 1, 0
    n = 10: r = CryptGetHashParam(hh, 2, v(0), n, 0): L "HASHVAL small " & r & " err " & E() & " n " & n
    n = 64: r = CryptGetHashParam(hh, 2, ByVal 0&, n, 0): L "HASHVAL null " & r & " n " & n
    n = 64: r = CryptGetHashParam(hh, 2, v(0), n, 0): L "HASHVAL " & r & " " & HB(v, n)
    r = CryptHashData(hh, b(0), 1, 0): L "data after final " & r & " err " & E()
    n = 64: r = CryptGetHashParam(hh, 2, v(0), n, 0): L "HASHVAL again " & r & " " & HB(v, n)
    n = 64: r = CryptGetHashParam(hh2, 2, v(0), n, 0): L "dup HASHVAL " & r & " " & HB(v, n)
    CryptDestroyHash hh: CryptDestroyHash hh2
    r = CryptHashData(hh, b(0), 1, 0): L "data destroyed " & r & " err " & E()
    r = CryptCreateHash(hp3, &H6610, 0, 0, hh): L "create hash with AES " & r & " err " & E()
    r = CryptCreateHash(0, &H8003&, 0, 0, hh): L "create hash prov 0 " & r & " err " & E()
    ' HMAC with a plaintext key (RC2 + CRYPT_IPSEC_HMAC_KEY)
    Dim kb() As Byte, hk As Long, hi(0 To 19) As Byte, ka As Variant
    For Each ka In Array(&H8004&, &H800C&, &H8003&)
        b = FromHex("080200000266000014000000" & HB(AB("key-of-twenty-bytes!"), 20))
        r = CryptImportKey(hp3, b(0), UBound(b) + 1, 0, &H100, hk): If r = 0 Then L "hmac import err " & E()
        r = CryptCreateHash(hp3, &H8009&, hk, 0, hh): If r = 0 Then L "hmac create err " & E()
        Erase hi: hi(0) = ka And &HFF: hi(1) = (ka \ 256) And &HFF
        r = CryptSetHashParam(hh, 5, hi(0), 0): If r = 0 Then L "hmac info err " & E()
        b = AB("The quick brown fox jumps over the lazy dog"): CryptHashData hh, b(0), UBound(b) + 1, 0
        n = 64: r = CryptGetHashParam(hh, 2, v(0), n, 0): L "hmac " & Hex$(ka) & " " & r & " " & HB(v, n)
        CryptDestroyHash hh: CryptDestroyKey hk
    Next
    ' CryptDeriveKey from a password
    Dim pv, pn, ha, ca, cn, hk2 As Long, ex(0 To 255) As Byte, fl
    pv = Array(hp, hp2, hp3): pn = Array("base", "enh", "aes")
    ca = Array(&H6801, &H6602, &H6601, &H6603, &H6609, &H660E, &H660F, &H6610)
    cn = Array("RC4", "RC2", "DES", "3DES", "3DES112", "AES128", "AES192", "AES256")
    For i = 0 To 2
        For Each ha In Array(&H8003&, &H8004&, &H800C&)
            For j = 0 To UBound(ca)
                For Each fl In Array(1, &H800001)
                    If CryptCreateHash(pv(i), ha, 0, 0, hh) = 0 Then L "derive " & pn(i) & " hash " & Hex$(ha) & " err " & E(): Exit For
                    b = AB("password"): CryptHashData hh, b(0), 8, 0
                    s = "derive " & pn(i) & " " & Hex$(ha) & " " & cn(j) & " fl " & Hex$(fl) & ": "
                    If CryptDeriveKey(pv(i), ca(j), hh, fl, hk) = 0 Then
                        L s & "err " & E()
                    Else
                        n = 256
                        If CryptExportKey(hk, 0, 8, 0, ex(0), n) Then s = s & "blob " & HB(ex, n) Else s = s & "export err " & E()
                        s = s & " keylen " & KP(hk, 9) & " block " & KP(hk, 8) & " mode " & KP(hk, 4) & " pad " & KP(hk, 3)
                        n = 64: If CryptGetKeyParam(hk, 2, v(0), n, 0) Then s = s & " salt " & HB(v, n) Else s = s & " salt err " & E()
                        s = s & " enc " & EncHex(hk, "The quick brown fox jumps over the lazy dog")
                        L s
                        CryptDestroyKey hk
                    End If
                    CryptDestroyHash hh
                Next
            Next
        Next
    Next
    ' plaintext AES key, modes, IV, chunks, buffer too small
    b = FromHex("080200000E660000" & "10000000" & "000102030405060708090A0B0C0D0E0F")
    r = CryptImportKey(hp3, b(0), UBound(b) + 1, 0, 0, hk): L "import aes128 " & r & " err " & E()
    L "aes keylen " & KP(hk, 9) & " block " & KP(hk, 8) & " mode " & KP(hk, 4) & " pad " & KP(hk, 3) & " algid " & Hex$(KP(hk, 7))
    n = 64: r = CryptGetKeyParam(hk, 1, v(0), n, 0): L "aes iv " & r & " " & HB(v, n)
    L "aes cbc " & EncHex(hk, "0123456789abcdef0123456789abcdef")
    i = 2: r = CryptSetKeyParam(hk, 4, i, 0): L "set ECB " & r
    L "aes ecb " & EncHex(hk, "0123456789abcdef0123456789abcdef")
    i = 1: CryptSetKeyParam hk, 4, i, 0
    b = FromHex("F0F1F2F3F4F5F6F7F8F9FAFBFCFDFEFF"): r = CryptSetKeyParam(hk, 1, b(0), 0): L "set IV " & r
    L "aes cbc iv " & EncHex(hk, "0123456789abcdef0123456789abcdef")
    i = 3: r = CryptSetKeyParam(hk, 4, i, 0): L "set OFB " & r & " err " & E()
    i = 4: r = CryptSetKeyParam(hk, 4, i, 0): L "set CFB " & r & " err " & E()
    L "aes cfb " & EncHex(hk, "0123456789abcdef0123456789abcdef")
    i = 1: CryptSetKeyParam hk, 4, i, 0
    Dim bb(0 To 63) As Byte
    n = 20: r = CryptEncrypt(hk, 0, 1, 0, bb(0), n, 20): L "enc small buf " & r & " err " & E() & " n " & n
    n = 20: r = CryptEncrypt(hk, 0, 1, 0, ByVal 0&, n, 0): L "enc null " & r & " n " & n
    n = 17: r = CryptEncrypt(hk, 0, 0, 0, bb(0), n, 64): L "enc not final 17 " & r & " err " & E()
    n = 16: r = CryptEncrypt(hk, 0, 0, 0, bb(0), n, 64): L "enc not final 16 " & r & " n " & n & " " & HB(bb, n)
    n = 16: r = CryptEncrypt(hk, 0, 1, 0, bb(16), n, 48): L "enc final " & r & " n " & n & " " & HB(bb, 48)
    n = 15: r = CryptDecrypt(hk, 0, 1, 0, bb(0), n): L "dec 15 " & r & " err " & E()
    For i = 0 To 47: bb(i) = i: Next
    n = 48: r = CryptDecrypt(hk, 0, 1, 0, bb(0), n): L "dec garbage " & r & " err " & E() & " n " & n
    ' encrypt with a hash at the same time
    CryptCreateHash hp3, &H8004&, 0, 0, hh
    For i = 0 To 63: bb(i) = 0: Next
    b = AB("hash me too"): For i = 0 To 10: bb(i) = b(i): Next
    n = 11: r = CryptEncrypt(hk, hh, 1, 0, bb(0), n, 64): n = 64: CryptGetHashParam hh, 2, v(0), n, 0
    L "enc+hash " & r & " " & HB(v, n)
    CryptDestroyHash hh: CryptDestroyKey hk
    ' RSA: a key of this test (PRIVATEKEYBLOB)
    Dim ks As String, cs As String
    ks = ""
    ks = ks & "0702000000A400005253413200040000010001001BCB65CE5996D8210419713E7EF85D5C9F97F319FA4658486F85DEFD3E3A"
    ks = ks & "385AD7C47943E0BEFAAD679135F9435F44A21CCCD4846D413860A0BA3FC57B26E77BD9FE654A0084A8B5BBAAB19604E69A04"
    ks = ks & "4E2A4A901AD427A9458DFAA624421FB2648E2EE6E5BDA1840EF148B24B7833FFD8884A98127578E693144EB0BD7780B2B511"
    ks = ks & "7FB2DFB8C8C16C693ACC577D81AD98ED33ED19C3E4DD3B557E4DA40DB0A329996E16B059C7886DDB80FECD9AC50F3E36C722"
    ks = ks & "D8EB56BED73A16E6B3EFECE78FAB9B80E07F278F4ADB9414727F631E6CE4C9662837DD7C1596CF84C8F8467D704678698BA1"
    ks = ks & "B2649CD08AE5CB3E9CE76A55DF1E5D8C66EA37C0EB75F5E007C5C97F0107CB66BEFD1D20ABF83D85EE062378F897845F4BA0"
    ks = ks & "849AF65C2320A6A9D3666D3A7550651EE1C66201EBDBBFE5F1D459E9C16F0386D73EC541FBFA8286652460EB7FF7F669A470"
    ks = ks & "02D1A985F93B609FAE76395A0715940FFC02904BA6D156651FC0FBD20E7E358B2A014E0E8A6D27CAABA27279A03707A43F26"
    ks = ks & "DA9A59A3447C813AD0CC3DEAE6D5DAF748553C1184D12A3993A588747DF96DAC9080DFD062C2BFF0F02590E0AC558F4F83B6"
    ks = ks & "F855194F2BAF57075F586CA18FCF63D3D9D9F91720164E78610DEF62DC3333805625562984E05C1CE1229D5C483DBFEC7772"
    ks = ks & "35B5A1BC9C78D66DCBAD466FBC3B4B7EDA7B171AB3322ED01D5C6EC1D840880E61AE3B1941BF0397121A26A6F547ABE38C81"
    ks = ks & "F42D219D5F0097D2637C54D72E874011EB711967B59F0C3CD493EAA32B0DF546EAFEAF90D2302C5CE1DEAEB38A57"
    cs = ""
    cs = cs & "477A9584FEB1F30291431860DCF87A660ECFF87690A31A09C1BF05BEBC6B95BC791E0D6E244533EF284DE9BDF52AD42A90E5"
    cs = cs & "60307A0AABD681B7671A18E223510F72EC656134B9219EAF3FC2C37A0D54C2741F2B275B3186AA895612F027D860CEFA32BC"
    cs = cs & "F3E8B57A5DB3CD02ED18AFEF9A5862FB79463D012875727A7CD8D02B"
    b = FromHex(ks)
    r = CryptImportKey(hp3, b(0), UBound(b) + 1, 0, 1, hk): L "import rsa " & r & " err " & E()
    L "rsa keylen " & KP(hk, 9) & " algid " & Hex$(KP(hk, 7)) & " block " & KP(hk, 8)
    n = 1024: ReDim kb(0 To 1023)
    r = CryptExportKey(hk, 0, 6, 0, kb(0), n): L "export public " & r & " " & n & " " & HB(kb, n)
    n = 1024: r = CryptExportKey(hk, 0, 7, 0, kb(0), n): L "export private " & r & " same " & (HB(kb, n) = ks)
    For Each ha In Array(&H8003&, &H8004&, &H800C&, &H800D&)
        CryptCreateHash hp3, ha, 0, 0, hh
        b = AB("abc"): CryptHashData hh, b(0), 3, 0
        n = 0: r = CryptSignHash(hh, 1, vbNullString, 0, ByVal 0&, n): L "sign size " & Hex$(ha) & " " & r & " " & n
        n = 128: r = CryptSignHash(hh, 1, vbNullString, 0, kb(0), n): L "sign " & Hex$(ha) & " " & r & " " & HB(kb, n)
        r = CryptVerifySignature(hh, kb(0), n, hk, vbNullString, 0): L "verify " & r & " err " & E()
        kb(5) = kb(5) Xor 1
        r = CryptVerifySignature(hh, kb(0), n, hk, vbNullString, 0): L "verify bad " & r & " err " & E()
        n = 128: r = CryptSignHash(hh, 2, vbNullString, 0, kb(0), n): L "sign AT_SIGNATURE " & r & " err " & E()
        n = 128: r = CryptSignHash(hh, 1, vbNullString, 1, kb(0), n): L "sign NOHASHOID " & r & " " & HB(kb, n)
        CryptDestroyHash hh
    Next
    b = FromHex(cs): n = 128
    r = CryptDecrypt(hk, 0, 1, 0, b(0), n): L "rsa decrypt " & r & " n " & n & " [" & StrConv(LeftB$(b, n), vbUnicode) & "]"
    ReDim b(0 To 127): kb = AB("round trip"): For i = 0 To 9: b(i) = kb(i): Next
    n = 10: r = CryptEncrypt(hk, 0, 1, 0, b(0), n, 128): L "rsa encrypt " & r & " n " & n
    r = CryptDecrypt(hk, 0, 1, 0, b(0), n): L "rsa decrypt rt " & r & " n " & n & " [" & StrConv(LeftB$(b, n), vbUnicode) & "]"
    ReDim b(0 To 127): kb = AB("round trip"): For i = 0 To 9: b(i) = kb(i): Next
    n = 10: r = CryptEncrypt(hk, 0, 1, &H40, b(0), n, 128): L "rsa encrypt oaep " & r & " n " & n
    r = CryptDecrypt(hk, 0, 1, &H40, b(0), n): L "rsa decrypt oaep " & r & " n " & n & " [" & StrConv(LeftB$(b, n), vbUnicode) & "]"
    n = 10: r = CryptEncrypt(hk, 0, 1, 0, b(0), n, 64): L "rsa encrypt small buf " & r & " err " & E() & " n " & n
    r = CryptGetUserKey(hp3, 1, hk2): L "user key exchange " & r & " err " & E(): If r Then CryptDestroyKey hk2
    r = CryptGetUserKey(hp3, 2, hk2): L "user key signature " & r & " err " & E()
    CryptDestroyKey hk
    ' a public key alone
    n = 1024: ReDim kb(0 To 1023)
    b = FromHex(ks): CryptImportKey hp3, b(0), UBound(b) + 1, 0, 1, hk: CryptExportKey hk, 0, 6, 0, kb(0), n: CryptDestroyKey hk
    r = CryptImportKey(hp2, kb(0), n, 0, 0, hk): L "import public " & r & " keylen " & KP(hk, 9)
    n = 1024: r = CryptExportKey(hk, 0, 7, 0, kb(0), n): L "export private of public " & r & " err " & E()
    CryptDestroyKey hk
    ' new RSA keys
    r = CryptGenKey(hp3, 2, (1024 * 65536) Or 1, hk): L "genkey sign " & r & " keylen " & KP(hk, 9) & " algid " & Hex$(KP(hk, 7))
    n = 1024: r = CryptExportKey(hk, 0, 6, 0, kb(0), n): L "export gen " & r & " " & n & " " & HB(kb, 20)
    r = CryptGetUserKey(hp3, 2, hk2): L "user key signature after gen " & r: If r Then CryptDestroyKey hk2
    CryptDestroyKey hk
    r = CryptGenKey(hp3, 1, 0, hk): L "genkey exch default " & r & " keylen " & KP(hk, 9): CryptDestroyKey hk
    r = CryptGenKey(hp, 1, 0, hk): L "genkey exch base " & r & " keylen " & KP(hk, 9): CryptDestroyKey hk
    r = CryptGenKey(hp3, &H660E, 1, hk): L "genkey aes128 " & r & " keylen " & KP(hk, 9)
    n = 256: r = CryptExportKey(hk, 0, 8, 0, ex(0), n): L "export gen aes " & r & " " & n & " " & HB(ex, 12): CryptDestroyKey hk
    r = CryptGenKey(hp3, &H660E, 0, hk): n = 256: r = CryptExportKey(hk, 0, 8, 0, ex(0), n): L "export not exportable " & r & " err " & E(): CryptDestroyKey hk
    r = CryptGenKey(hp, &H6801, &H800001, hk): L "genkey rc4 128 base " & r & " err " & E()
    r = CryptGenKey(hp, &H6801, &H280001, hk): L "genkey rc4 40 base " & r & " keylen " & KP(hk, 9): CryptDestroyKey hk
    ' random
    For i = 0 To 63: bb(i) = 0: Next
    r = CryptGenRandom(hp3, 16, bb(0)): j = 0: For i = 0 To 15: If bb(i) Then j = j + 1
    Next: L "random " & r & " nonzero " & (j > 8) & " rest " & bb(16)
    ' a named key container
    r = CryptAcquireContext(hx, "LinBASIC37", MS_ENH_RSA_AES_PROV, 24, &H10): L "delete first " & r
    r = CryptAcquireContext(hx, "LinBASIC37", MS_ENH_RSA_AES_PROV, 24, 0): L "open missing " & r & " err " & E()
    r = CryptAcquireContext(hx, "LinBASIC37", MS_ENH_RSA_AES_PROV, 24, 8): L "new " & r
    r = CryptGetUserKey(hx, 1, hk): L "no key yet " & r & " err " & E()
    r = CryptGenKey(hx, 1, 1, hk): L "gen in container " & r: CryptDestroyKey hk
    n = 256: r = CryptGetProvParam(hx, 6, bn(0), n, 0): L "container name " & r & " " & StrConv(LeftB$(bn, n - 1), vbUnicode)
    CryptReleaseContext hx, 0
    r = CryptAcquireContext(hx, "LinBASIC37", MS_ENH_RSA_AES_PROV, 24, 8): L "new again " & r & " err " & E()
    r = CryptAcquireContext(hx, "LinBASIC37", MS_ENH_RSA_AES_PROV, 24, 0): L "open " & r
    r = CryptGetUserKey(hx, 1, hk): L "key kept " & r & " keylen " & KP(hk, 9): CryptDestroyKey hk
    CryptReleaseContext hx, 0
    r = CryptAcquireContext(hx, "LinBASIC37", MS_ENH_RSA_AES_PROV, 24, &H10): L "delete " & r & " h " & hx
    r = CryptAcquireContext(hx, "LinBASIC37", MS_ENH_RSA_AES_PROV, 24, 0): L "open deleted " & r & " err " & E()
    r = CryptAcquireContext(hx, vbNullString, MS_ENH_RSA_AES_PROV, 24, &H12345): L "bad flags " & r & " err " & E()
    r = CryptReleaseContext(hp, 0): L "release " & r
    r = CryptReleaseContext(hp, 0): L "release again " & r & " err " & E()
    CryptReleaseContext hp2, 0: CryptReleaseContext hp3, 0
    L "end"
    Close #fo
End Sub
