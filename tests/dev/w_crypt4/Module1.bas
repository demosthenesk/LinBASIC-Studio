Attribute VB_Name = "Module1"
Option Explicit
' Phase 37 test w_crypt4 (oracle c4): bcrypt (CNG) - hashes, HMAC, AES-CBC / GCM, PBKDF2, ECDH P-256 / P-384,
' ECDSA, RSA PKCS #1 and PSS signatures, a key blob round trip; VB6 on Windows 7
Private Declare Function BCryptOpenAlgorithmProvider Lib "bcrypt" (phAlgorithm As Long, ByVal pszAlgId As Long, ByVal pszImplementation As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptCloseAlgorithmProvider Lib "bcrypt" (ByVal hAlgorithm As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptGetProperty Lib "bcrypt" (ByVal hObject As Long, ByVal pszProperty As Long, pbOutput As Any, ByVal cbOutput As Long, pcbResult As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptSetProperty Lib "bcrypt" (ByVal hObject As Long, ByVal pszProperty As Long, ByVal pbInput As Long, ByVal cbInput As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptCreateHash Lib "bcrypt" (ByVal hAlgorithm As Long, phHash As Long, ByVal pbHashObject As Long, ByVal cbHashObject As Long, ByVal pbSecret As Long, ByVal cbSecret As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptHashData Lib "bcrypt" (ByVal hHash As Long, pbInput As Any, ByVal cbInput As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptFinishHash Lib "bcrypt" (ByVal hHash As Long, pbOutput As Any, ByVal cbOutput As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptDestroyHash Lib "bcrypt" (ByVal hHash As Long) As Long
Private Declare Function BCryptGenerateSymmetricKey Lib "bcrypt" (ByVal hAlgorithm As Long, phKey As Long, ByVal pbKeyObject As Long, ByVal cbKeyObject As Long, pbSecret As Any, ByVal cbSecret As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptEncrypt Lib "bcrypt" (ByVal hKey As Long, pbInput As Any, ByVal cbInput As Long, pPaddingInfo As Any, pbIV As Any, ByVal cbIV As Long, pbOutput As Any, ByVal cbOutput As Long, pcbResult As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptDecrypt Lib "bcrypt" (ByVal hKey As Long, pbInput As Any, ByVal cbInput As Long, pPaddingInfo As Any, pbIV As Any, ByVal cbIV As Long, pbOutput As Any, ByVal cbOutput As Long, pcbResult As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptDestroyKey Lib "bcrypt" (ByVal hKey As Long) As Long
Private Declare Function BCryptGenerateKeyPair Lib "bcrypt" (ByVal hAlgorithm As Long, phKey As Long, ByVal dwLength As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptFinalizeKeyPair Lib "bcrypt" (ByVal hKey As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptExportKey Lib "bcrypt" (ByVal hKey As Long, ByVal hExportKey As Long, ByVal pszBlobType As Long, pbOutput As Any, ByVal cbOutput As Long, pcbResult As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptImportKeyPair Lib "bcrypt" (ByVal hAlgorithm As Long, ByVal hImportKey As Long, ByVal pszBlobType As Long, phKey As Long, pbInput As Any, ByVal cbInput As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptSecretAgreement Lib "bcrypt" (ByVal hPrivKey As Long, ByVal hPubKey As Long, phAgreedSecret As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptDeriveKey Lib "bcrypt" (ByVal hSharedSecret As Long, ByVal pwszKDF As Long, ByVal pParameterList As Long, pbDerivedKey As Any, ByVal cbDerivedKey As Long, pcbResult As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptDestroySecret Lib "bcrypt" (ByVal hSecret As Long) As Long
Private Declare Function BCryptSignHash Lib "bcrypt" (ByVal hKey As Long, pPaddingInfo As Any, pbInput As Any, ByVal cbInput As Long, pbOutput As Any, ByVal cbOutput As Long, pcbResult As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptVerifySignature Lib "bcrypt" (ByVal hKey As Long, pPaddingInfo As Any, pbHash As Any, ByVal cbHash As Long, pbSignature As Any, ByVal cbSignature As Long, ByVal dwFlags As Long) As Long
Private Declare Function BCryptDeriveKeyPBKDF2 Lib "bcrypt" (ByVal hPrf As Long, pbPassword As Any, ByVal cbPassword As Long, pbSalt As Any, ByVal cbSalt As Long, ByVal cIterLo As Long, ByVal cIterHi As Long, pbDerivedKey As Any, ByVal cbDerivedKey As Long, ByVal dwFlags As Long) As Long

Private Type AUTH_INFO
    cbSize As Long
    dwInfoVersion As Long
    pbNonce As Long
    cbNonce As Long
    pbAuthData As Long
    cbAuthData As Long
    pbTag As Long
    cbTag As Long
    pbMacContext As Long
    cbMacContext As Long
    cbAAD As Long
    cbDataLo As Long
    cbDataHi As Long
    dwFlags As Long
    pad1 As Long
    pad2 As Long
End Type
Private Type PAD_INFO
    pszAlgId As Long
    cbSalt As Long
End Type

Private fo As Integer

Private Sub L(ByVal s As String)
    Print #fo, s
End Sub

Private Function HB(b() As Byte, ByVal n As Long) As String
    Dim i As Long, s As String
    For i = 0 To n - 1
        s = s & Right$("0" & Hex$(b(i)), 2)
    Next
    HB = s
End Function

Private Function St(ByVal r As Long) As String
    St = IIf(r = 0, "0", "&H" & Hex$(r))
End Function

Private Function Bytes(ByVal s As String) As Byte()
    Bytes = StrConv(s, vbFromUnicode)
End Function

Private Sub Hashes()
    Dim names, i As Long, hAlg As Long, hHash As Long, b() As Byte, out(63) As Byte, n As Long, r As Long, k() As Byte, nn As String
    names = Array("MD5", "SHA1", "SHA256", "SHA384", "SHA512")
    b = Bytes("The quick brown fox jumps over the lazy dog")
    k = Bytes("key")
    For i = 0 To UBound(names)
        nn = names(i)
        r = BCryptOpenAlgorithmProvider(hAlg, StrPtr(nn), 0, 0)
        BCryptGetProperty hAlg, StrPtr("HashDigestLength"), n, 4, 0, 0
        r = BCryptCreateHash(hAlg, hHash, 0, 0, 0, 0, 0)
        BCryptHashData hHash, b(0), UBound(b) + 1, 0
        r = BCryptFinishHash(hHash, out(0), n, 0)
        L "hash " & nn & " " & n & " " & St(r) & " " & HB(out, n)
        BCryptDestroyHash hHash
        BCryptCloseAlgorithmProvider hAlg, 0
        r = BCryptOpenAlgorithmProvider(hAlg, StrPtr(nn), 0, 8)
        r = BCryptCreateHash(hAlg, hHash, 0, 0, VarPtr(k(0)), 3, 0)
        BCryptHashData hHash, b(0), UBound(b) + 1, 0
        r = BCryptFinishHash(hHash, out(0), n, 0)
        L "hmac " & nn & " " & St(r) & " " & HB(out, n)
        BCryptDestroyHash hHash
        BCryptCloseAlgorithmProvider hAlg, 0
    Next
    r = BCryptOpenAlgorithmProvider(hAlg, StrPtr("NOSUCH"), 0, 0)
    L "open nosuch " & St(r)
End Sub

Private Sub Aes()
    Dim hAlg As Long, hKey As Long, key(31) As Byte, iv(15) As Byte, iv2(15) As Byte, pt() As Byte, ct(63) As Byte, back(63) As Byte, n As Long, r As Long, i As Long
    Dim ai As AUTH_INFO, nonce(11) As Byte, tag(15) As Byte, aad() As Byte, mode As String
    For i = 0 To 31: key(i) = i: Next
    For i = 0 To 15: iv(i) = 100 + i: Next
    pt = Bytes("AES in CBC mode, with padding!")
    r = BCryptOpenAlgorithmProvider(hAlg, StrPtr("AES"), 0, 0)
    mode = "ChainingModeCBC"
    r = BCryptSetProperty(hAlg, StrPtr("ChainingMode"), StrPtr(mode), LenB(mode) + 2, 0)
    BCryptGetProperty hAlg, StrPtr("BlockLength"), n, 4, 0, 0
    L "aes block " & n & " " & St(r)
    r = BCryptGenerateSymmetricKey(hAlg, hKey, 0, 0, key(0), 32, 0)
    iv2(0) = 0
    For i = 0 To 15: iv2(i) = iv(i): Next
    r = BCryptEncrypt(hKey, pt(0), UBound(pt) + 1, ByVal 0, iv2(0), 16, ct(0), 64, n, 1)
    L "cbc enc " & St(r) & " " & n & " " & HB(ct, n)
    L "cbc iv after " & HB(iv2, 16)
    For i = 0 To 15: iv2(i) = iv(i): Next
    r = BCryptDecrypt(hKey, ct(0), n, ByVal 0, iv2(0), 16, back(0), 64, n, 1)
    L "cbc dec " & St(r) & " " & n & " " & StrConv(LeftB$(back, n), vbUnicode)
    BCryptDestroyKey hKey
    mode = "ChainingModeGCM"
    r = BCryptSetProperty(hAlg, StrPtr("ChainingMode"), StrPtr(mode), LenB(mode) + 2, 0)
    r = BCryptGenerateSymmetricKey(hAlg, hKey, 0, 0, key(0), 16, 0)
    For i = 0 To 11: nonce(i) = 200 + i: Next
    aad = Bytes("header")
    pt = Bytes("GCM plain text")
    ai.cbSize = 64: ai.dwInfoVersion = 1
    ai.pbNonce = VarPtr(nonce(0)): ai.cbNonce = 12
    ai.pbAuthData = VarPtr(aad(0)): ai.cbAuthData = UBound(aad) + 1
    ai.pbTag = VarPtr(tag(0)): ai.cbTag = 16
    r = BCryptEncrypt(hKey, pt(0), UBound(pt) + 1, ai, ByVal 0, 0, ct(0), 64, n, 0)
    L "gcm enc " & St(r) & " " & n & " " & HB(ct, n) & " tag " & HB(tag, 16)
    r = BCryptDecrypt(hKey, ct(0), n, ai, ByVal 0, 0, back(0), 64, n, 0)
    L "gcm dec " & St(r) & " " & StrConv(LeftB$(back, n), vbUnicode)
    tag(0) = tag(0) Xor 1
    r = BCryptDecrypt(hKey, ct(0), UBound(pt) + 1, ai, ByVal 0, 0, back(0), 64, n, 0)
    L "gcm bad tag " & St(r)
    BCryptDestroyKey hKey
    BCryptCloseAlgorithmProvider hAlg, 0
End Sub

Private Sub Pbkdf2()
    Dim hAlg As Long, pw() As Byte, salt() As Byte, dk(31) As Byte, r As Long
    pw = Bytes("password"): salt = Bytes("salt")
    r = BCryptOpenAlgorithmProvider(hAlg, StrPtr("SHA256"), 0, 8)
    r = BCryptDeriveKeyPBKDF2(hAlg, pw(0), 8, salt(0), 4, 4096, 0, dk(0), 32, 0)
    L "pbkdf2 " & St(r) & " " & HB(dk, 32)
    BCryptCloseAlgorithmProvider hAlg, 0
End Sub

Private Sub Ecc(ByVal bits As Long)
    Dim hAlg As Long, hKA As Long, hKB As Long, hPubA As Long, hPubB As Long, hS1 As Long, hS2 As Long, r As Long, n As Long, n2 As Long
    Dim blob(511) As Byte, s1(127) As Byte, s2(127) As Byte, sig(255) As Byte, h(63) As Byte, hDsa As Long, hK As Long, hPub As Long, i As Long, nb As Long
    r = BCryptOpenAlgorithmProvider(hAlg, StrPtr("ECDH_P" & bits), 0, 0)
    r = BCryptGenerateKeyPair(hAlg, hKA, bits, 0): r = r Or BCryptFinalizeKeyPair(hKA, 0)
    r = r Or BCryptGenerateKeyPair(hAlg, hKB, bits, 0): r = r Or BCryptFinalizeKeyPair(hKB, 0)
    L "ecdh" & bits & " gen " & St(r)
    r = BCryptExportKey(hKA, 0, StrPtr("ECCPUBLICBLOB"), ByVal 0, 0, n, 0)
    L "ecdh" & bits & " pub size " & St(r) & " " & n
    r = BCryptExportKey(hKA, 0, StrPtr("ECCPUBLICBLOB"), blob(0), 512, n, 0)
    L "ecdh" & bits & " pub magic " & Hex$(blob(0)) & Hex$(blob(1)) & Hex$(blob(2)) & Hex$(blob(3)) & " cb " & blob(4)
    r = BCryptImportKeyPair(hAlg, 0, StrPtr("ECCPUBLICBLOB"), hPubA, blob(0), n, 0)
    r = BCryptExportKey(hKB, 0, StrPtr("ECCPUBLICBLOB"), blob(0), 512, n, 0)
    r = r Or BCryptImportKeyPair(hAlg, 0, StrPtr("ECCPUBLICBLOB"), hPubB, blob(0), n, 0)
    r = r Or BCryptSecretAgreement(hKA, hPubB, hS1, 0)
    r = r Or BCryptSecretAgreement(hKB, hPubA, hS2, 0)
    r = r Or BCryptDeriveKey(hS1, StrPtr("HASH"), 0, s1(0), 128, n, 0)
    r = r Or BCryptDeriveKey(hS2, StrPtr("HASH"), 0, s2(0), 128, n2, 0)
    L "ecdh" & bits & " agree " & St(r) & " " & n & " same " & (HB(s1, n) = HB(s2, n2))
    r = BCryptExportKey(hKA, 0, StrPtr("ECCPRIVATEBLOB"), blob(0), 512, n, 0)
    L "ecdh" & bits & " priv " & St(r) & " " & n & " magic " & Hex$(blob(0)) & Hex$(blob(1)) & Hex$(blob(2)) & Hex$(blob(3))
    BCryptDestroySecret hS1: BCryptDestroySecret hS2
    BCryptDestroyKey hKA: BCryptDestroyKey hKB: BCryptDestroyKey hPubA: BCryptDestroyKey hPubB
    BCryptCloseAlgorithmProvider hAlg, 0
    nb = bits \ 8
    r = BCryptOpenAlgorithmProvider(hDsa, StrPtr("ECDSA_P" & bits), 0, 0)
    r = BCryptGenerateKeyPair(hDsa, hK, bits, 0): r = r Or BCryptFinalizeKeyPair(hK, 0)
    For i = 0 To nb - 1: h(i) = i * 3: Next
    r = r Or BCryptSignHash(hK, ByVal 0, h(0), nb, ByVal 0, 0, n, 0)
    L "ecdsa" & bits & " sig size " & St(r) & " " & n
    r = BCryptSignHash(hK, ByVal 0, h(0), nb, sig(0), 256, n, 0)
    r = r Or BCryptExportKey(hK, 0, StrPtr("ECCPUBLICBLOB"), blob(0), 512, n2, 0)
    r = r Or BCryptImportKeyPair(hDsa, 0, StrPtr("ECCPUBLICBLOB"), hPub, blob(0), n2, 0)
    L "ecdsa" & bits & " sign " & St(r) & " verify " & St(BCryptVerifySignature(hPub, ByVal 0, h(0), nb, sig(0), n, 0))
    sig(3) = sig(3) Xor 1
    L "ecdsa" & bits & " bad " & St(BCryptVerifySignature(hPub, ByVal 0, h(0), nb, sig(0), n, 0))
    BCryptDestroyKey hK: BCryptDestroyKey hPub
    BCryptCloseAlgorithmProvider hDsa, 0
End Sub

Private Sub Rsa()
    Dim hAlg As Long, hK As Long, hPub As Long, r As Long, n As Long, n2 As Long, blob(2047) As Byte, sig(511) As Byte, h(31) As Byte, i As Long, pi As PAD_INFO, sAlg As String
    r = BCryptOpenAlgorithmProvider(hAlg, StrPtr("RSA"), 0, 0)
    r = BCryptGenerateKeyPair(hAlg, hK, 2048, 0): r = r Or BCryptFinalizeKeyPair(hK, 0)
    L "rsa gen " & St(r)
    r = BCryptExportKey(hK, 0, StrPtr("RSAPUBLICBLOB"), blob(0), 2048, n, 0)
    L "rsa pub " & St(r) & " " & n & " magic " & Hex$(blob(0)) & Hex$(blob(1)) & Hex$(blob(2)) & Hex$(blob(3)) & " bits " & (blob(4) + 256& * blob(5))
    r = BCryptImportKeyPair(hAlg, 0, StrPtr("RSAPUBLICBLOB"), hPub, blob(0), n, 0)
    For i = 0 To 31: h(i) = i + 7: Next
    sAlg = "SHA256"
    pi.pszAlgId = StrPtr(sAlg): pi.cbSalt = 32
    r = BCryptSignHash(hK, pi, h(0), 32, sig(0), 512, n, 2)
    L "rsa pkcs1 " & St(r) & " " & n & " verify " & St(BCryptVerifySignature(hPub, pi, h(0), 32, sig(0), n, 2))
    r = BCryptSignHash(hK, pi, h(0), 32, sig(0), 512, n, 8)
    L "rsa pss " & St(r) & " " & n & " verify " & St(BCryptVerifySignature(hPub, pi, h(0), 32, sig(0), n, 8))
    sig(10) = sig(10) Xor 1
    L "rsa pss bad " & St(BCryptVerifySignature(hPub, pi, h(0), 32, sig(0), n, 8))
    r = BCryptExportKey(hK, 0, StrPtr("CAPIPRIVATEBLOB"), ByVal 0, 0, n2, 0)
    L "rsa capi blob " & St(r) & " " & n2
    BCryptDestroyKey hK: BCryptDestroyKey hPub
    BCryptCloseAlgorithmProvider hAlg, 0
End Sub

Sub Main()
    fo = FreeFile
    Open App.Path & "\expected\w_crypt4.txt" For Output As #fo
    Hashes
    Aes
    Pbkdf2
    Ecc 256
    Ecc 384
    Rsa
    L "end"
    Close #fo
End Sub
