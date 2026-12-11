Attribute VB_Name = "Module1"
Option Explicit
' Phase 37 test w_crypt3 (oracle c2): crypt32 (certificates, stores, PFX, encoding), VB6 on Windows 7
Private Type BLOB
    cb As Long
    pb As Long
End Type
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function lstrlenA Lib "kernel32" (ByVal p As Long) As Long
Private Declare Function lstrlenW Lib "kernel32" (ByVal p As Long) As Long
Private Declare Function LocalFree Lib "kernel32" (ByVal p As Long) As Long
Private Declare Function CryptAcquireContext Lib "advapi32" Alias "CryptAcquireContextA" (phProv As Long, ByVal pszContainer As String, ByVal pszProvider As String, ByVal dwProvType As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptReleaseContext Lib "advapi32" (ByVal hProv As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptGenKey Lib "advapi32" (ByVal hProv As Long, ByVal Algid As Long, ByVal dwFlags As Long, phKey As Long) As Long
Private Declare Function CryptExportKey Lib "advapi32" (ByVal hKey As Long, ByVal hExpKey As Long, ByVal dwBlobType As Long, ByVal dwFlags As Long, pbData As Any, pdwDataLen As Long) As Long
Private Declare Function CryptDestroyKey Lib "advapi32" (ByVal hKey As Long) As Long
Private Declare Function CryptCreateHash Lib "advapi32" (ByVal hProv As Long, ByVal Algid As Long, ByVal hKey As Long, ByVal dwFlags As Long, phHash As Long) As Long
Private Declare Function CryptHashData Lib "advapi32" (ByVal hHash As Long, pbData As Any, ByVal dwDataLen As Long, ByVal dwFlags As Long) As Long
Private Declare Function CryptDestroyHash Lib "advapi32" (ByVal hHash As Long) As Long
Private Declare Function CryptSignHash Lib "advapi32" Alias "CryptSignHashA" (ByVal hHash As Long, ByVal dwKeySpec As Long, ByVal sDescription As String, ByVal dwFlags As Long, pbSignature As Any, pdwSigLen As Long) As Long
Private Declare Function CryptVerifySignature Lib "advapi32" Alias "CryptVerifySignatureA" (ByVal hHash As Long, pbSignature As Any, ByVal dwSigLen As Long, ByVal hPubKey As Long, ByVal sDescription As String, ByVal dwFlags As Long) As Long
Private Declare Function CertStrToNameA Lib "crypt32" (ByVal dwCertEncodingType As Long, ByVal pszX500 As String, ByVal dwStrType As Long, ByVal pvReserved As Long, pbEncoded As Any, pcbEncoded As Long, ppszError As Long) As Long
Private Declare Function CertStrToNameW Lib "crypt32" (ByVal dwCertEncodingType As Long, ByVal pszX500 As Long, ByVal dwStrType As Long, ByVal pvReserved As Long, pbEncoded As Any, pcbEncoded As Long, ByVal ppszError As Long) As Long
Private Declare Function CertNameToStrA Lib "crypt32" (ByVal dwCertEncodingType As Long, pName As BLOB, ByVal dwStrType As Long, ByVal psz As String, ByVal csz As Long) As Long
Private Declare Function CertCreateCertificateContext Lib "crypt32" (ByVal dwCertEncodingType As Long, pbCertEncoded As Any, ByVal cbCertEncoded As Long) As Long
Private Declare Function CertFreeCertificateContext Lib "crypt32" (ByVal pCertContext As Long) As Long
Private Declare Function CertDuplicateCertificateContext Lib "crypt32" (ByVal pCertContext As Long) As Long
Private Declare Function CertGetNameStringA Lib "crypt32" (ByVal pCertContext As Long, ByVal dwType As Long, ByVal dwFlags As Long, pvTypePara As Any, ByVal pszNameString As String, ByVal cchNameString As Long) As Long
Private Declare Function CertGetCertificateContextProperty Lib "crypt32" (ByVal pCertContext As Long, ByVal dwPropId As Long, pvData As Any, pcbData As Long) As Long
Private Declare Function CertSetCertificateContextProperty Lib "crypt32" (ByVal pCertContext As Long, ByVal dwPropId As Long, ByVal dwFlags As Long, pvData As Any) As Long
Private Declare Function CertGetPublicKeyLength Lib "crypt32" (ByVal dwCertEncodingType As Long, ByVal pPublicKey As Long) As Long
Private Declare Function CryptImportPublicKeyInfo Lib "crypt32" (ByVal hCryptProv As Long, ByVal dwCertEncodingType As Long, ByVal pInfo As Long, phKey As Long) As Long
Private Declare Function CryptDecodeObjectEx Lib "crypt32" (ByVal dwCertEncodingType As Long, ByVal lpszStructType As Long, pbEncoded As Any, ByVal cbEncoded As Long, ByVal dwFlags As Long, ByVal pDecodePara As Long, pvStructInfo As Any, pcbStructInfo As Long) As Long
Private Declare Function CryptDecodeObjectExS Lib "crypt32" Alias "CryptDecodeObjectEx" (ByVal dwCertEncodingType As Long, ByVal lpszStructType As String, pbEncoded As Any, ByVal cbEncoded As Long, ByVal dwFlags As Long, ByVal pDecodePara As Long, pvStructInfo As Any, pcbStructInfo As Long) As Long
Private Declare Function CryptEncodeObjectEx Lib "crypt32" (ByVal dwCertEncodingType As Long, ByVal lpszStructType As Long, pvStructInfo As Any, ByVal dwFlags As Long, ByVal pEncodePara As Long, pvEncoded As Any, pcbEncoded As Long) As Long
Private Declare Function CryptVerifyCertificateSignature Lib "crypt32" (ByVal hCryptProv As Long, ByVal dwCertEncodingType As Long, pbEncoded As Any, ByVal cbEncoded As Long, ByVal pPublicKey As Long) As Long
Private Declare Function CertOpenStore Lib "crypt32" (ByVal lpszStoreProvider As Long, ByVal dwEncodingType As Long, ByVal hCryptProv As Long, ByVal dwFlags As Long, ByVal pvPara As Long) As Long
Private Declare Function CertCloseStore Lib "crypt32" (ByVal hCertStore As Long, ByVal dwFlags As Long) As Long
Private Declare Function CertAddCertificateContextToStore Lib "crypt32" (ByVal hCertStore As Long, ByVal pCertContext As Long, ByVal dwAddDisposition As Long, ppStoreContext As Long) As Long
Private Declare Function CertAddEncodedCertificateToStore Lib "crypt32" (ByVal hCertStore As Long, ByVal dwCertEncodingType As Long, pbCertEncoded As Any, ByVal cbCertEncoded As Long, ByVal dwAddDisposition As Long, ppCertContext As Long) As Long
Private Declare Function CertEnumCertificatesInStore Lib "crypt32" (ByVal hCertStore As Long, ByVal pPrevCertContext As Long) As Long
Private Declare Function CertFindCertificateInStore Lib "crypt32" (ByVal hCertStore As Long, ByVal dwCertEncodingType As Long, ByVal dwFindFlags As Long, ByVal dwFindType As Long, pvFindPara As Any, ByVal pPrevCertContext As Long) As Long
Private Declare Function CertDeleteCertificateFromStore Lib "crypt32" (ByVal pCertContext As Long) As Long
Private Declare Function CertCompareCertificate Lib "crypt32" (ByVal dwCertEncodingType As Long, ByVal pCertId1 As Long, ByVal pCertId2 As Long) As Long
Private Declare Function CertCreateSelfSignCertificate Lib "crypt32" (ByVal hCryptProv As Long, pSubjectIssuerBlob As BLOB, ByVal dwFlags As Long, pKeyProvInfo As Any, ByVal pSignatureAlgorithm As Long, pStartTime As Any, pEndTime As Any, ByVal pExtensions As Long) As Long
Private Declare Function CryptAcquireCertificatePrivateKey Lib "crypt32" (ByVal pCert As Long, ByVal dwFlags As Long, ByVal pvReserved As Long, phCryptProv As Long, pdwKeySpec As Long, pfCallerFreeProv As Long) As Long
Private Declare Function PFXExportCertStoreEx Lib "crypt32" (ByVal hStore As Long, pPFX As BLOB, ByVal szPassword As Long, ByVal pvReserved As Long, ByVal dwFlags As Long) As Long
Private Declare Function PFXImportCertStore Lib "crypt32" (pPFX As BLOB, ByVal szPassword As Long, ByVal dwFlags As Long) As Long
Private Declare Function PFXIsPFXBlob Lib "crypt32" (pPFX As BLOB) As Long
Private Declare Function PFXVerifyPassword Lib "crypt32" (pPFX As BLOB, ByVal szPassword As Long, ByVal dwFlags As Long) As Long
Private Declare Function CertGetCertificateChain Lib "crypt32" (ByVal hChainEngine As Long, ByVal pCertContext As Long, ByVal pTime As Long, ByVal hAdditionalStore As Long, pChainPara As Any, ByVal dwFlags As Long, ByVal pvReserved As Long, ppChainContext As Long) As Long
Private Declare Sub CertFreeCertificateChain Lib "crypt32" (ByVal pChainContext As Long)
Private Declare Function CertVerifyCertificateChainPolicy Lib "crypt32" (ByVal pszPolicyOID As Long, ByVal pChainContext As Long, pPolicyPara As Any, pPolicyStatus As Any) As Long
Private Declare Function CertFindExtension Lib "crypt32" (ByVal pszObjId As String, ByVal cExtensions As Long, ByVal rgExtensions As Long) As Long
Private Declare Function CryptQueryObject Lib "crypt32" (ByVal dwObjectType As Long, pvObject As Any, ByVal dwExpectedContentTypeFlags As Long, ByVal dwExpectedFormatTypeFlags As Long, ByVal dwFlags As Long, pdwMsgAndCertEncodingType As Long, pdwContentType As Long, pdwFormatType As Long, phCertStore As Long, phMsg As Long, ppvContext As Long) As Long

Private Const AES_PROV = "Microsoft Enhanced RSA and AES Cryptographic Provider"
Private fo As Integer
Private g_der As String, g_pfx As String, g_key As String, g_pk1 As String, g_pk8 As String, g_ec1 As String, g_ec8 As String, g_sig As String, g_enc8 As String

Private Sub L(ByVal s As String)
    Print #fo, s
End Sub
Private Function E() As String
    E = Hex$(Err.LastDllError)
End Function
Private Function HB(b() As Byte, ByVal n As Long) As String
    Dim i As Long, s As String
    For i = 0 To n - 1: s = s & Right$("0" & Hex$(b(i)), 2): Next
    HB = s
End Function
Private Function FromHex(ByVal h As String) As Byte()
    Dim b() As Byte, i As Long
    ReDim b(0 To Len(h) \ 2 - 1)
    For i = 0 To UBound(b): b(i) = CByte("&H" & Mid$(h, i * 2 + 1, 2)): Next
    FromHex = b
End Function
Private Function MH(ByVal p As Long, ByVal n As Long) As String
    Dim b() As Byte
    If (p >= 0 And p < 65536) Or n <= 0 Or n > 100000 Then MH = "": Exit Function
    ReDim b(0 To n - 1): CopyMemory b(0), ByVal p, n
    MH = HB(b, n)
End Function
Private Function LA(ByVal p As Long) As Long
    If p >= 65536 Or p < 0 Then CopyMemory LA, ByVal p, 4
End Function
Private Function SA(ByVal p As Long) As String
    Dim n As Long
    If p >= 0 And p < 65536 Then SA = "(null)": Exit Function
    n = lstrlenA(p): SA = String$(n, 0): If n Then CopyMemory ByVal SA, ByVal p, n
End Function
Private Function SW(ByVal p As Long) As String
    Dim n As Long
    If p >= 0 And p < 65536 Then SW = "(null)": Exit Function
    n = lstrlenW(p): SW = String$(n, 0): If n Then CopyMemory ByVal StrPtr(SW), ByVal p, n * 2
End Function
Private Function NameStr(ByVal cb As Long, ByVal pb As Long, ByVal t As Long) As String
    Dim b As BLOB, s As String, n As Long
    b.cb = cb: b.pb = pb
    n = CertNameToStrA(1, b, t, vbNullString, 0)
    s = String$(n, 0): n = CertNameToStrA(1, b, t, s, n)
    NameStr = Left$(s, n - 1)
End Function
Private Function GN(ByVal pc As Long, ByVal t As Long, ByVal fl As Long) As String
    Dim s As String, n As Long
    If pc = 0 Then GN = "(no cert)": Exit Function
    s = String$(256, 0): n = CertGetNameStringA(pc, t, fl, ByVal 0&, s, 256)
    GN = n & " [" & Left$(s, n - 1) & "]"
End Function
Private Function Prop(ByVal pc As Long, ByVal id As Long) As String
    Dim b(0 To 1023) As Byte, n As Long
    n = 0
    If CertGetCertificateContextProperty(pc, id, ByVal 0&, n) = 0 Then Prop = "err " & E(): Exit Function
    If CertGetCertificateContextProperty(pc, id, b(0), n) = 0 Then Prop = "err2 " & E(): Exit Function
    Prop = n & " " & HB(b, IIf(n > 40, 40, n))
End Function
Private Sub Ctx(ByVal t As String, ByVal pc As Long)
    Dim pi As Long, i As Long, n As Long, pe As Long
    L t & " encoding " & LA(pc) & " cb " & LA(pc + 8) & " same bytes " & (MH(LA(pc + 4), LA(pc + 8)) = g_der) & " store " & (LA(pc + 16) <> 0)
    pi = LA(pc + 12)
    L t & " version " & LA(pi) & " serial " & MH(LA(pi + 8), LA(pi + 4)) & " sigalg " & SA(LA(pi + 12)) & " params " & MH(LA(pi + 20), LA(pi + 16))
    L t & " issuer " & NameStr(LA(pi + 24), LA(pi + 28), 3) & " | " & NameStr(LA(pi + 24), LA(pi + 28), 1) & " | " & NameStr(LA(pi + 24), LA(pi + 28), 2)
    L t & " subject " & NameStr(LA(pi + 48), LA(pi + 52), &H2000003) & " | " & NameStr(LA(pi + 48), LA(pi + 52), &H40000003)
    L t & " notbefore " & Hex$(LA(pi + 36)) & ":" & Hex$(LA(pi + 32)) & " notafter " & Hex$(LA(pi + 44)) & ":" & Hex$(LA(pi + 40))
    L t & " keyalg " & SA(LA(pi + 56)) & " params " & MH(LA(pi + 64), LA(pi + 60)) & " key " & LA(pi + 68) & " unused " & LA(pi + 76) & " bits " & CertGetPublicKeyLength(1, pi + 56)
    n = LA(pi + 104): pe = LA(pi + 108)
    For i = 0 To n - 1
        L t & " ext " & SA(LA(pe + i * 16)) & " critical " & LA(pe + i * 16 + 4) & " " & MH(LA(pe + i * 16 + 12), LA(pe + i * 16 + 8))
    Next
    L t & " names simple " & GN(pc, 4, 0) & " rdn " & GN(pc, 2, 0) & " dns " & GN(pc, 6, 0) & " friendly " & GN(pc, 5, 0) & " email " & GN(pc, 1, 0) & " issuer " & GN(pc, 4, 1) & " url " & GN(pc, 7, 0) & " upn " & GN(pc, 8, 0)
    L t & " sha1 " & Prop(pc, 3) & " md5 " & Prop(pc, 4) & " keyid " & Prop(pc, 20) & " friendly " & Prop(pc, 11) & " provinfo " & Prop(pc, 2)
End Sub
Private Function Count(ByVal hs As Long) As Long
    Dim p As Long
    p = CertEnumCertificatesInStore(hs, 0)
    Do While p
        Count = Count + 1
        p = CertEnumCertificatesInStore(hs, p)
    Loop
End Function
Private Function SignVerify(ByVal hp As Long, ByVal spec As Long, ByVal pc As Long) As String
    Dim hh As Long, b() As Byte, sg(0 To 511) As Byte, n As Long, hk As Long, r As Long
    CryptCreateHash hp, &H8004&, 0, 0, hh
    b = StrConv("abc", vbFromUnicode): CryptHashData hh, b(0), 3, 0
    n = 512: r = CryptSignHash(hh, spec, vbNullString, 0, sg(0), n)
    If r = 0 Then SignVerify = "sign err " & E(): CryptDestroyHash hh: Exit Function
    SignVerify = "sig " & n
    If pc Then
        r = CryptImportPublicKeyInfo(hp, 1, LA(pc + 12) + 56, hk)
        r = CryptVerifySignature(hh, sg(0), n, hk, vbNullString, 0)
        SignVerify = SignVerify & " verify " & r & " " & E()
        CryptDestroyKey hk
    End If
    CryptDestroyHash hh
End Function

Private Sub Main()
    Dim i As Long, j As Long, n As Long, r As Long, p As Long, p2 As Long, s As String, b() As Byte, eb() As Byte
    Dim hp As Long, hk As Long, hs As Long, hs2 As Long, pc As Long, pc2 As Long, pc3 As Long, bl As BLOB, x As Long
    Dim v, w
    fo = FreeFile
    Open App.Path & "\expected\w_crypt3.txt" For Output As #fo
    g_der = ""
    g_der = g_der & "3082023E308201A7A003020102020A0123456789ABCDEF0011300D06092A864886F70D01010B05003034310B300906035504"
    g_der = g_der & "0613024752310C300A060355040A0C035245413117301506035504030C0E4C696E4241534943204669786564301E170D3236"
    g_der = g_der & "303130323033303430355A170D3336303130323033303430355A3034310B3009060355040613024752310C300A060355040A"
    g_der = g_der & "0C035245413117301506035504030C0E4C696E424153494320466978656430819F300D06092A864886F70D01010105000381"
    g_der = g_der & "8D0030818902818100B28077BDB04E1493E6787512984A88D8FF33784BB248F10E84A1BDE5E62E8E64B21F4224A6FA8D45A9"
    g_der = g_der & "27D41A904A2A4E049AE60496B1AABBB5A884004A65FED97BE7267BC53FBAA06038416D84D4CC1CA2445F43F9359167ADFABE"
    g_der = g_der & "E04379C4D75A383A3EFDDE856F485846FA19F3979F5C5DF87E3E71190421D89659CE65CB1B0203010001A3573055300C0603"
    g_der = g_der & "551D130101FF04023000300B0603551D0F0404030205A030130603551D25040C300A06082B0601050507030130230603551D"
    g_der = g_der & "11041C301A82096C6F63616C686F7374820D6C696E62617369632E74657374300D06092A864886F70D01010B050003818100"
    g_der = g_der & "3BF848B2A9BAAF6B66C407D274E3A3D88705FDFB1D8E175B96A0E65C870B1DF778FA715E310181DD4B6B91D157DD85C41B4E"
    g_der = g_der & "9ABAED37A0A9E5AEAE1528F7AB9EA1AD0BB3612E24F4D79E72E76DC6A8D719A49DC12E23C7129BDE1F79517736E6D06666FC"
    g_der = g_der & "A86BD0C02242F5AC86C817DDEFC4FCFAA1B30D7A11341F466E1FC260"
    g_pfx = ""
    g_pfx = g_pfx & "308206780201033082063E06092A864886F70D010701A082062F0482062B308206273082030706092A864886F70D010706A0"
    g_pfx = g_pfx & "8202F8308202F4020100308202ED06092A864886F70D010701301C060A2A864886F70D010C0103300E04084B8469B6A2D9A3"
    g_pfx = g_pfx & "DC02020800808202C0598D6D21BD1D1B6A60338C0DCF7569A162583B45C88A2E3C0408D3FAC9855B596A8FC805021EF4D82D"
    g_pfx = g_pfx & "45D65BA05DE6DE90FB190379B82861A8BC1C831B016F27DE5663BD28258A173811DD84E5215DC8BCCBB0DE6263ED17830995"
    g_pfx = g_pfx & "6EC235E8450DED210E8F12A174B94A68071692A4089FC4A1EBE112F9669C2A91DF4C7FCEE66DF0F7C66C5AF4839D74666315"
    g_pfx = g_pfx & "FFDDEDE92CAE04AB585F857F9C5096A1A3F0500418BC806E4BB9ACB92B44D20DEA1C16364AA066A7B108311839CF1CFF0AB1"
    g_pfx = g_pfx & "44CF1E214BC73DD7B8FFA3EB3F96F8E26F4FFA809F45794F8C559FBBBEA9B94ACED07574386EAE38A4DB243A7C9304A6508A"
    g_pfx = g_pfx & "9E144D27CA8AC52D81D22312711130D409DECBCE265C37E60EE9698C051DDB8B191B37238B508BD56CA3CA0F1B1084E01A02"
    g_pfx = g_pfx & "B6F2A687BE8FC682E172A5C3E5ADD15D5A1473CD77544FCECD3C420397C8DF5617C9CF5AFED89270FEC6264653B6696DAB44"
    g_pfx = g_pfx & "6F7040939A09CC2AFF40DE36E5ED7B08BA31300B81BA1930EE170C6D998168A22C8597DE73B930BD23746061D2BCB53D05D1"
    g_pfx = g_pfx & "AAE9A11D77572F9F2BFA83E84B17334F4EB717F75C3283D58FF6F0CAA18686233CFE446E0FADAD54296E1BC0297FD8229AD1"
    g_pfx = g_pfx & "A19A709C8E87B63023AFA8FF34F79718916B950DE57D999EB9D46194C974E1FD51A2D7BB5CD2524949CAC2578FBE6AA480D9"
    g_pfx = g_pfx & "C93C9B5B4AEF7CC6F72287914C59986DE4C6D0C35BF819416CA05CBE1F4947C32689ED0541D4757D65A88CBD9D3068EE7825"
    g_pfx = g_pfx & "9DD6C630D0CC060817702768274AF8EC7875F84EDF5EBBA8DA4DD5B13454C8FA5F31B8D2BD7069F3ECD332440F40503A5CFF"
    g_pfx = g_pfx & "A47D402FCE81CA195443A58A473B1190F42582BF854405E255D207442EE09D76DFA27E2163AF333D3A2EEBB3EF6D447D5715"
    g_pfx = g_pfx & "FA8AF7453878AEA1B8FD2FD7658F806BB756410A1CC1893E4505E7555813D2720E21F58553F878910530CD624FD098935D73"
    g_pfx = g_pfx & "F6E4DB195AB95C473E28F80A313082031806092A864886F70D010701A08203090482030530820301308202FD060B2A864886"
    g_pfx = g_pfx & "F70D010C0A0102A08202A6308202A2301C060A2A864886F70D010C0103300E0408972743E7F2B977B802020800048202800E"
    g_pfx = g_pfx & "BF5CBCA10405E426A6F7DCDC4383A476A7469E8D8C30415F47FAD65B692A921EFA752775B8959B3CBE0061FD98D62A9B16FD"
    g_pfx = g_pfx & "59F20A609D45801D7004F8BBE397C5F1DFEE82A57042B9EA7B423E86BC0C133B89F09E108BBB811DC12AEC338C08BCBA4CB2"
    g_pfx = g_pfx & "6E59BEDE3FCC890B794420EDCEF8F39E20BB0CA90AC2C9C19B9764CBA55B4518A19D3266D195585252EEA57BEEC66ED6B1F3"
    g_pfx = g_pfx & "09E150B3266F627AB70D8B96E440251E51A9777F13FE2010FB5EAA45B0630DD94DEB43445673CE81E79C04B48F45418E46B7"
    g_pfx = g_pfx & "6D5316D38EEF8C7817A9597B9277ECC5CFBE04DEB89351A38C565912CD0CBC44078891EB5ECAAC4C2638FE5C7A75B7F47F6B"
    g_pfx = g_pfx & "35F0C4B1406E7942479B15F06724D8A78CF7ABE33634DF4F7E471258563236B24E41875DF21152E558A84102AD34106E0D25"
    g_pfx = g_pfx & "8CB16C296C5B1B0276A79F069294D347C761C2C977E040A90DD5720033D1F8D910C31AB5B66BA2523EFA040414DABA487C25"
    g_pfx = g_pfx & "D1D92E2B6CDB3ECBB7997FE3DF3DEA505CFE959B01D1ADFA30EDE440C304963E3FB394A8C73C1E2C1ACA840986A2B7D2692B"
    g_pfx = g_pfx & "D95625C2247FE4C9A4A3F68D8C5D43AA3D30C4A4DAB833307DD49951D999B4D816FB14D7F6AEB5787D4AB0E8924DFF1364E7"
    g_pfx = g_pfx & "82D973F7FCBA46D26604F95F1D35DBEC8668DD944C31AF81BC22041D61EA020AAE1B6456364AB8EE5C83F9BC9B364B8BE3A2"
    g_pfx = g_pfx & "03C062B0471EFA6714D18335C4D3C17520A2696DC01D9C218AF885FA2F0282D27EEA639984441CD65667649E638DD1400B44"
    g_pfx = g_pfx & "78B843C633FFC006522FBF688F68B812D310D6891148FB067EF7F8FAB4A22092C19B2ECD515A430A8154F22DCD2B2A7CB35C"
    g_pfx = g_pfx & "1A198548E42D9434EABD95678997F45FD2DF459DB011942C3B7C4F363579B66A6E0CE640F83B633144301D06092A864886F7"
    g_pfx = g_pfx & "0D01091431101E0E0066006900780065006400330037302306092A864886F70D01091531160414E002890D1133E3D5C7BD9B"
    g_pfx = g_pfx & "B17FF2741495929E4130313021300906052B0E03021A0500041425907F696F5E960A5DDB76530CF7FCFE916B933204082344"
    g_pfx = g_pfx & "0FCBB3DA30AC02020800"
    g_key = ""
    g_key = g_key & "0702000000A400005253413200040000010001001BCB65CE5996D8210419713E7EF85D5C9F97F319FA4658486F85DEFD3E3A"
    g_key = g_key & "385AD7C47943E0BEFAAD679135F9435F44A21CCCD4846D413860A0BA3FC57B26E77BD9FE654A0084A8B5BBAAB19604E69A04"
    g_key = g_key & "4E2A4A901AD427A9458DFAA624421FB2648E2EE6E5BDA1840EF148B24B7833FFD8884A98127578E693144EB0BD7780B2B511"
    g_key = g_key & "7FB2DFB8C8C16C693ACC577D81AD98ED33ED19C3E4DD3B557E4DA40DB0A329996E16B059C7886DDB80FECD9AC50F3E36C722"
    g_key = g_key & "D8EB56BED73A16E6B3EFECE78FAB9B80E07F278F4ADB9414727F631E6CE4C9662837DD7C1596CF84C8F8467D704678698BA1"
    g_key = g_key & "B2649CD08AE5CB3E9CE76A55DF1E5D8C66EA37C0EB75F5E007C5C97F0107CB66BEFD1D20ABF83D85EE062378F897845F4BA0"
    g_key = g_key & "849AF65C2320A6A9D3666D3A7550651EE1C66201EBDBBFE5F1D459E9C16F0386D73EC541FBFA8286652460EB7FF7F669A470"
    g_key = g_key & "02D1A985F93B609FAE76395A0715940FFC02904BA6D156651FC0FBD20E7E358B2A014E0E8A6D27CAABA27279A03707A43F26"
    g_key = g_key & "DA9A59A3447C813AD0CC3DEAE6D5DAF748553C1184D12A3993A588747DF96DAC9080DFD062C2BFF0F02590E0AC558F4F83B6"
    g_key = g_key & "F855194F2BAF57075F586CA18FCF63D3D9D9F91720164E78610DEF62DC3333805625562984E05C1CE1229D5C483DBFEC7772"
    g_key = g_key & "35B5A1BC9C78D66DCBAD466FBC3B4B7EDA7B171AB3322ED01D5C6EC1D840880E61AE3B1941BF0397121A26A6F547ABE38C81"
    g_key = g_key & "F42D219D5F0097D2637C54D72E874011EB711967B59F0C3CD493EAA32B0DF546EAFEAF90D2302C5CE1DEAEB38A57"
    g_pk1 = ""
    g_pk1 = g_pk1 & "3082025E02010002818100B28077BDB04E1493E6787512984A88D8FF33784BB248F10E84A1BDE5E62E8E64B21F4224A6FA8D"
    g_pk1 = g_pk1 & "45A927D41A904A2A4E049AE60496B1AABBB5A884004A65FED97BE7267BC53FBAA06038416D84D4CC1CA2445F43F9359167AD"
    g_pk1 = g_pk1 & "FABEE04379C4D75A383A3EFDDE856F485846FA19F3979F5C5DF87E3E71190421D89659CE65CB1B0203010001028180578AB3"
    g_pk1 = g_pk1 & "AEDEE15C2C30D290AFFEEA46F50D2BA3EA93D43C0C9FB5671971EB1140872ED7547C63D297005F9D212DF4818CE3AB47F5A6"
    g_pk1 = g_pk1 & "261A129703BF41193BAE610E8840D8C16E5C1DD02E32B31A177BDA7E4B3BBC6F46ADCB6DD6789CBCA1B5357277ECBF3D485C"
    g_pk1 = g_pk1 & "9D22E11C5CE08429562556803333DC62EF0D61784E162017F9024100E7ECEFB3E6163AD7BE56EBD822C7363E0FC59ACDFE80"
    g_pk1 = g_pk1 & "DB6D88C759B0166E9929A3B00DA44D7E553BDDE4C319ED33ED98AD817D57CC3A696CC1C8B8DFB27F11B5024100C507E0F575"
    g_pk1 = g_pk1 & "EBC037EA668C5D1EDF556AE79C3ECBE58AD09C64B2A18B697846707D46F8C884CF96157CDD372866C9E46C1E637F721494DB"
    g_pk1 = g_pk1 & "4A8F277FE0809BAB8F0241008682FAFB41C53ED786036FC1E959D4F1E5BFDBEB0162C6E11E6550753A6D66D3A9A620235CF6"
    g_pk1 = g_pk1 & "9A84A04B5F8497F8782306EE853DF8AB201DFDBE66CB07017FC9024100A3599ADA263FA40737A07972A2ABCA276D8A0E4E01"
    g_pk1 = g_pk1 & "2A8B357E0ED2FBC01F6556D1A64B9002FC0F9415075A3976AE9F603BF985A9D10270A469F6F77FEB602465024100D9D9D363"
    g_pk1 = g_pk1 & "CF8FA16C585F0757AF2B4F1955F8B6834F8F55ACE09025F0F0BFC262D0DF8090AC6DF97D7488A593392AD184113C5548F7DA"
    g_pk1 = g_pk1 & "D5E6EA3DCCD03A817C44"
    g_pk8 = ""
    g_pk8 = g_pk8 & "30820278020100300D06092A864886F70D0101010500048202623082025E02010002818100B28077BDB04E1493E678751298"
    g_pk8 = g_pk8 & "4A88D8FF33784BB248F10E84A1BDE5E62E8E64B21F4224A6FA8D45A927D41A904A2A4E049AE60496B1AABBB5A884004A65FE"
    g_pk8 = g_pk8 & "D97BE7267BC53FBAA06038416D84D4CC1CA2445F43F9359167ADFABEE04379C4D75A383A3EFDDE856F485846FA19F3979F5C"
    g_pk8 = g_pk8 & "5DF87E3E71190421D89659CE65CB1B0203010001028180578AB3AEDEE15C2C30D290AFFEEA46F50D2BA3EA93D43C0C9FB567"
    g_pk8 = g_pk8 & "1971EB1140872ED7547C63D297005F9D212DF4818CE3AB47F5A6261A129703BF41193BAE610E8840D8C16E5C1DD02E32B31A"
    g_pk8 = g_pk8 & "177BDA7E4B3BBC6F46ADCB6DD6789CBCA1B5357277ECBF3D485C9D22E11C5CE08429562556803333DC62EF0D61784E162017"
    g_pk8 = g_pk8 & "F9024100E7ECEFB3E6163AD7BE56EBD822C7363E0FC59ACDFE80DB6D88C759B0166E9929A3B00DA44D7E553BDDE4C319ED33"
    g_pk8 = g_pk8 & "ED98AD817D57CC3A696CC1C8B8DFB27F11B5024100C507E0F575EBC037EA668C5D1EDF556AE79C3ECBE58AD09C64B2A18B69"
    g_pk8 = g_pk8 & "7846707D46F8C884CF96157CDD372866C9E46C1E637F721494DB4A8F277FE0809BAB8F0241008682FAFB41C53ED786036FC1"
    g_pk8 = g_pk8 & "E959D4F1E5BFDBEB0162C6E11E6550753A6D66D3A9A620235CF69A84A04B5F8497F8782306EE853DF8AB201DFDBE66CB0701"
    g_pk8 = g_pk8 & "7FC9024100A3599ADA263FA40737A07972A2ABCA276D8A0E4E012A8B357E0ED2FBC01F6556D1A64B9002FC0F9415075A3976"
    g_pk8 = g_pk8 & "AE9F603BF985A9D10270A469F6F77FEB602465024100D9D9D363CF8FA16C585F0757AF2B4F1955F8B6834F8F55ACE09025F0"
    g_pk8 = g_pk8 & "F0BFC262D0DF8090AC6DF97D7488A593392AD184113C5548F7DAD5E6EA3DCCD03A817C44"
    g_ec1 = ""
    g_ec1 = g_ec1 & "307702010104201234567890ABCDEF1234567890ABCDEF1234567890ABCDEF1234567890ABCDEFA00A06082A8648CE3D0301"
    g_ec1 = g_ec1 & "07A14403420004471C3E758C4904285BBA7E53118ED0F524ADEB0757D25BD2F8E7B0D76DFA714CDD520F7ACA8A8B917ACC37"
    g_ec1 = g_ec1 & "F51DE8F0C9BBE3AD858382E702DC25A12D09F7A858"
    g_ec8 = ""
    g_ec8 = g_ec8 & "308187020100301306072A8648CE3D020106082A8648CE3D030107046D306B02010104201234567890ABCDEF1234567890AB"
    g_ec8 = g_ec8 & "CDEF1234567890ABCDEF1234567890ABCDEFA14403420004471C3E758C4904285BBA7E53118ED0F524ADEB0757D25BD2F8E7"
    g_ec8 = g_ec8 & "B0D76DFA714CDD520F7ACA8A8B917ACC37F51DE8F0C9BBE3AD858382E702DC25A12D09F7A858"
    g_sig = ""
    g_sig = g_sig & "3044022000FF112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEE02200102030405060708090A0B0C"
    g_sig = g_sig & "0D0E0F101112131415161718191A1B1C1D1E1F20"
    g_enc8 = ""
    g_enc8 = g_enc8 & "308202E5305F06092A864886F70D01050D3052303106092A864886F70D01050C30240410FA0E51B2303A3F045A82CA4CDA9F"
    g_enc8 = g_enc8 & "A58302020800300C06082A864886F70D02090500301D060960864801650304012A041058664D7468B98F8D3CE37858BED4F0"
    g_enc8 = g_enc8 & "5A04820280D052226911106A59B076AE3FA309CC7C38F98040F2C2ABD1791CA509E957B00AE11E3DB1D2FCB5042B764833BB"
    g_enc8 = g_enc8 & "60BB74CE8E40148AEA78ECC8F04E99BA10DBADAA0A023CE9F6D313CFD54B75B266077A8830369877D4613258972A51104D1D"
    g_enc8 = g_enc8 & "9AEB6ED007402541F7F99FF9DC8CC4507E2DD05C3ABDA8BDE5B278BF3D8836F79E6FCA22E92F7A78D6C2E534737C82E693FA"
    g_enc8 = g_enc8 & "FEE9B5465990EA69463D03F4322D60DE3A9C8BF704144D1094F529887B9BDC7E5CE4FA2F333EFA57D8734EFAD60DB7345C31"
    g_enc8 = g_enc8 & "DD00A18841DEF5B2C816DE90E23B88EB057933CCA6EE136462EFDE37B3BDA8DF9E827018DEF8BAFA5A22206BCC029F64BEDF"
    g_enc8 = g_enc8 & "4A2B11B0A219E65635F20EBC6B7AC399373032AAF79A4FA90B96D1C3264DA9C0883C4F86920ADDE2F05AF42D80DB59E87490"
    g_enc8 = g_enc8 & "92F0EA4C627B3F6A501F05BBEE8DBEF41306161D2DF1714EFB40E9706445004776591EADC507650A25C553F72B778EE01940"
    g_enc8 = g_enc8 & "EC2D6BD9EDE1003A98D589CD10FBC9C9885A6573613B04EC19130B4385A55AA8D102D0677AB9C760687D5265C44423B3A919"
    g_enc8 = g_enc8 & "1329B377983A93E578E650B4BE8D27B8F4526BDF21EDC3C9FC797A88A3E4AFFC5C5437AFCA368338E39E98ADFDBE272CE6BC"
    g_enc8 = g_enc8 & "524F2F392ED3DDAA2DB529AFABCA61762AB4C317FEF6AD1CBB3A094EB74288720E25F4E423F4C196969610C0998E401264B8"
    g_enc8 = g_enc8 & "76FC559CEB4A9349771543729ACE228A88F740840A16FA7050DA670B7D3354086497D15568CF0C2412C8BC575EF165617CC3"
    g_enc8 = g_enc8 & "8FF7CCF8DC9755D46B3FF8B23DBA1B0ABC3E7843247F4C66C215B3A0785D2C1AC58AFE549A1A8150D2C13E33C4FFD0A1DBB5"
    g_enc8 = g_enc8 & "8ED52A0908C7B8226FE09BFE1D2454C7EF0014D154C1A1005A7309A0D354CF18D99F17A4D1F6DE013D91D12B02"
    CryptAcquireContext hp, vbNullString, AES_PROV, 24, &HF0000000
    ' CertStrToName
    For Each v In Array("CN=LinBASIC Test, O=REA, C=GR", "CN=""Quoted, Name"";OU=Unit+O=Org", "2.5.4.3=Oid Name, E=me@example.com", "CN=" & ChrW(&H394) & ChrW(&H3BF) & ChrW(&H3BA) & ChrW(&H3B9) & ChrW(&H3BC) & ChrW(&H3AE), "CN=a, XX=bad", "CN=")
        For Each w In Array(3, 2, &H40000003)
            s = v: x = w
            n = 0: p = 0: r = CertStrToNameA(1, s, x, 0, ByVal 0&, n, p)
            If r = 0 Then
                L "strtoname [" & s & "] " & Hex$(x) & " err " & E() & " at " & (p <> 0)
            Else
                ReDim eb(0 To n - 1): r = CertStrToNameA(1, s, x, 0, eb(0), n, p)
                L "strtoname [" & s & "] " & Hex$(x) & " " & n & " " & HB(eb, n) & " -> " & NameStr(n, VarPtr(eb(0)), 3) & " | " & NameStr(n, VarPtr(eb(0)), 2)
            End If
        Next
    Next
    s = "CN=Wide, O=W": n = 0: r = CertStrToNameW(1, StrPtr(s), 2, 0, ByVal 0&, n, 0): L "strtonameW " & r & " " & n
    ' a certificate of this test
    b = FromHex(g_der)
    pc = CertCreateCertificateContext(1, b(0), UBound(b) + 1): L "create " & (pc <> 0)
    Ctx "fixed", pc
    pc2 = CertCreateCertificateContext(1, b(0), 10): L "create bad " & pc2 & " err " & E()
    pc2 = CertDuplicateCertificateContext(pc): L "duplicate same " & (pc2 = pc): CertFreeCertificateContext pc2
    s = "Friendly 37"
    bl.cb = LenB(s) + 2: bl.pb = StrPtr(s)
    r = CertSetCertificateContextProperty(pc, 11, 0, bl): L "set friendly " & r & " -> " & Prop(pc, 11) & " name " & GN(pc, 5, 0)
    r = CryptImportPublicKeyInfo(hp, 1, LA(pc + 12) + 56, hk): L "import public " & r
    ReDim b(0 To 1023): n = 1024: r = CryptExportKey(hk, 0, 6, 0, b(0), n): L "public blob " & r & " " & HB(b, n)
    CryptDestroyKey hk
    b = FromHex(g_der): r = CryptVerifyCertificateSignature(hp, 1, b(0), UBound(b) + 1, LA(pc + 12) + 56): L "verify cert sig " & r & " err " & E()
    b(UBound(b) - 3) = b(UBound(b) - 3) Xor 1: r = CryptVerifyCertificateSignature(hp, 1, b(0), UBound(b) + 1, LA(pc + 12) + 56): L "verify bad sig " & r & " err " & E()
    p = CertFindExtension("2.5.29.17", LA(LA(pc + 12) + 104), LA(LA(pc + 12) + 108)): L "find ext SAN " & (p <> 0) & " cb " & LA(p + 8)
    p2 = CertFindExtension("1.2.3.4", LA(LA(pc + 12) + 104), LA(LA(pc + 12) + 108)): L "find ext missing " & p2 & " err " & E()
    ' decode / encode
    Dim pinfo As Long, sz As Long, q As Long
    pinfo = LA(pc + 12)
    n = 0: r = CryptDecodeObjectEx(1, 19, ByVal LA(pinfo + 72), LA(pinfo + 68), 0, 0, ByVal 0&, n): L "decode RSA_CSP size " & r & " " & n
    ReDim b(0 To n - 1): r = CryptDecodeObjectEx(1, 19, ByVal LA(pinfo + 72), LA(pinfo + 68), 0, 0, b(0), n): L "decode RSA_CSP " & r & " " & HB(b, n)
    n = 0: r = CryptEncodeObjectEx(1, 19, b(0), 0, 0, ByVal 0&, n): ReDim eb(0 To n - 1): r = CryptEncodeObjectEx(1, 19, b(0), 0, 0, eb(0), n)
    L "encode RSA_CSP " & r & " same " & (HB(eb, n) = MH(LA(pinfo + 72), LA(pinfo + 68)))
    n = 4: r = CryptDecodeObjectEx(1, 19, ByVal LA(pinfo + 72), LA(pinfo + 68), 0, 0, b(0), n): L "decode small " & r & " err " & E() & " n " & n
    b = FromHex(g_pk1): r = CryptDecodeObjectEx(65537, 43, b(0), UBound(b) + 1, &H8000& Or &H1, 0, q, sz)
    L "decode PKCS_RSA_PRIVATE_KEY " & r & " size " & sz & " same " & (MH(q, sz) = g_key)
    If q Then
        n = 0: r = CryptEncodeObjectEx(65537, 43, ByVal q, 0, 0, ByVal 0&, n): ReDim eb(0 To n - 1): r = CryptEncodeObjectEx(65537, 43, ByVal q, 0, 0, eb(0), n)
        L "encode PKCS_RSA_PRIVATE_KEY " & r & " " & n & " same " & (HB(eb, n) = g_pk1): LocalFree q
    End If
    b = FromHex(g_pk8): q = 0: r = CryptDecodeObjectEx(65537, 44, b(0), UBound(b) + 1, &H8000& Or &H1, 0, q, sz)
    L "decode PKCS_PRIVATE_KEY_INFO " & r & " size " & sz & " version " & LA(q) & " oid " & SA(LA(q + 4)) & " params " & MH(LA(q + 12), LA(q + 8)) & " key " & LA(q + 16) & " same " & (MH(LA(q + 20), LA(q + 16)) = g_pk1) & " attrs " & LA(q + 24)
    If q Then
        n = 0: r = CryptEncodeObjectEx(65537, 44, ByVal q, 0, 0, ByVal 0&, n): ReDim eb(0 To n - 1): r = CryptEncodeObjectEx(65537, 44, ByVal q, 0, 0, eb(0), n)
        L "encode PKCS_PRIVATE_KEY_INFO " & r & " same " & (HB(eb, n) = g_pk8): LocalFree q
    End If
    b = FromHex(g_ec8): q = 0: r = CryptDecodeObjectEx(65537, 44, b(0), UBound(b) + 1, &H8000& Or &H1, 0, q, sz)
    L "decode ec PKCS8 " & r & " oid " & SA(LA(q + 4)) & " params " & MH(LA(q + 12), LA(q + 8)) & " key " & MH(LA(q + 20), LA(q + 16))
    If q Then
        p = 0: r = CryptDecodeObjectEx(1, 73, ByVal LA(q + 12), LA(q + 8), &H8000& Or &H1, 0, p, sz)
        L "decode X509_OBJECT_IDENTIFIER " & r & " size " & sz & " " & SA(LA(p)): LocalFree p: LocalFree q
    End If
    b = FromHex(g_sig): q = 0: r = CryptDecodeObjectEx(1, 47, b(0), UBound(b) + 1, &H8000&, 0, q, sz)
    L "decode X509_ECC_SIGNATURE " & r & " size " & sz & " r " & MH(LA(q + 4), LA(q)) & " s " & MH(LA(q + 12), LA(q + 8))
    If q Then
        n = 0: r = CryptEncodeObjectEx(1, 47, ByVal q, 0, 0, ByVal 0&, n): ReDim eb(0 To n - 1): r = CryptEncodeObjectEx(1, 47, ByVal q, 0, 0, eb(0), n)
        L "encode X509_ECC_SIGNATURE " & r & " same " & (HB(eb, n) = g_sig): LocalFree q
    End If
    b = FromHex(g_enc8): q = 0: r = CryptDecodeObjectEx(65537, 45, b(0), UBound(b) + 1, &H8000& Or &H1, 0, q, sz)
    L "decode PKCS_ENCRYPTED_PRIVATE_KEY_INFO " & r & " err " & E() & " oid " & SA(LA(q)) & " params " & LA(q + 4) & " data " & LA(q + 12): If q Then LocalFree q
    p = CertFindExtension("2.5.29.17", LA(pinfo + 104), LA(pinfo + 108))
    q = 0: r = CryptDecodeObjectExS(65537, "2.5.29.17", ByVal LA(p + 12), LA(p + 8), &H8000& Or &H1, 0, q, sz)
    s = "decode SAN " & r & " entries " & LA(q)
    For i = 0 To LA(q) - 1
        s = s & " [" & LA(LA(q + 4) + i * 12) & " " & SW(LA(LA(q + 4) + i * 12 + 4)) & "]"
    Next
    L s: If q Then LocalFree q
    q = 0: r = CryptDecodeObjectEx(65537, 7, ByVal LA(pinfo + 52), LA(pinfo + 48), &H8000& Or &H1, 0, q, sz)
    s = "decode X509_NAME " & r & " rdns " & LA(q)
    For i = 0 To LA(q) - 1
        p2 = LA(q + 4) + i * 8
        For j = 0 To LA(p2) - 1
            x = LA(p2 + 4) + j * 16
            s = s & " [" & SA(LA(x)) & " type " & LA(x + 4) & " " & MH(LA(x + 12), LA(x + 8)) & "]"
        Next
    Next
    L s: If q Then LocalFree q
    b = FromHex("3006020105020107"): q = 0: r = CryptDecodeObjectEx(1, 34, b(0), 8, &H8000& Or &H1, 0, q, sz)
    s = "decode SEQUENCE_OF_ANY " & r & " n " & LA(q)
    For i = 0 To LA(q) - 1: s = s & " " & MH(LA(LA(q + 4) + i * 8 + 4), LA(LA(q + 4) + i * 8)): Next
    L s: If q Then LocalFree q
    b = FromHex("0403AABBCC"): q = 0: r = CryptDecodeObjectEx(1, 25, b(0), 5, &H8000& Or &H1, 0, q, sz): L "decode OCTET_STRING " & r & " " & MH(LA(q + 4), LA(q)): If q Then LocalFree q
    b = FromHex("020203E8"): x = 0: n = 4: r = CryptDecodeObjectEx(1, 27, b(0), 4, 0, 0, x, n): L "decode INTEGER " & r & " " & x & " n " & n
    b = FromHex("020203E8"): x = 0: n = 2: r = CryptDecodeObjectEx(1, 27, b(0), 4, 0, 0, x, n): L "decode INTEGER small " & r & " err " & E() & " n " & n
    b = FromHex("3003020105"): q = 0: r = CryptDecodeObjectEx(1, 19, b(0), 5, &H8000&, 0, q, sz): L "decode wrong " & r & " err " & E()
    ' memory store
    hs = CertOpenStore(2, 0, 0, &H2000&, 0): L "open memory " & (hs <> 0) & " count " & Count(hs)
    r = CertAddCertificateContextToStore(hs, pc, 1, pc2): L "add new " & r & " other ctx " & (pc2 <> pc) & " store " & (LA(pc2 + 16) = hs)
    r = CertAddCertificateContextToStore(hs, pc, 1, 0): L "add new again " & r & " err " & E()
    r = CertAddCertificateContextToStore(hs, pc, 2, 0): L "add use existing " & r & " count " & Count(hs)
    r = CertAddCertificateContextToStore(hs, pc, 3, 0): L "add replace " & r & " count " & Count(hs)
    r = CertAddCertificateContextToStore(hs, pc, 4, 0): L "add always " & r & " count " & Count(hs)
    L "store ctx friendly " & Prop(pc2, 11)
    b = FromHex(g_der): r = CertAddEncodedCertificateToStore(hs, 1, b(0), UBound(b) + 1, 3, pc3): L "add encoded " & r & " count " & Count(hs)
    L "compare " & CertCompareCertificate(1, LA(pc + 12), LA(pc3 + 12))
    CertFreeCertificateContext pc3
    s = "Fixed": p = CertFindCertificateInStore(hs, 1, 0, &H70007, ByVal StrPtr(s), 0): L "find subject W " & (p <> 0) & " " & GN(p, 4, 0)
    p = CertFindCertificateInStore(hs, 1, 0, &H70007, ByVal StrPtr(s), p): L "find next " & (p <> 0)
    If p Then CertFreeCertificateContext p
    s = "nobody": p = CertFindCertificateInStore(hs, 1, 0, &H70007, ByVal StrPtr(s), 0): L "find none " & (p <> 0) & " err " & E()
    s = "linbasic": p = CertFindCertificateInStore(hs, 1, 0, &H70004, ByVal s, 0): L "find subject A " & (p <> 0): If p Then CertFreeCertificateContext p
    n = 20: ReDim b(0 To 19): CertGetCertificateContextProperty pc, 3, b(0), n
    bl.cb = 20: bl.pb = VarPtr(b(0)): p = CertFindCertificateInStore(hs, 1, 0, &H10000, bl, 0): L "find sha1 " & (p <> 0): If p Then CertFreeCertificateContext p
    p = CertFindCertificateInStore(hs, 1, 0, 0, ByVal 0&, 0): L "find any " & (p <> 0): If p Then CertFreeCertificateContext p
    p = CertFindCertificateInStore(hs, 1, 0, &HD0000, ByVal pc, 0): L "find existing " & (p <> 0)
    r = CertDeleteCertificateFromStore(p): L "delete " & r & " count " & Count(hs)
    r = CertCloseStore(hs, 0): L "close " & r
    ' self-signed with a key container
    CryptAcquireContext x, "LinBASIC37c", AES_PROV, 24, &H10
    Dim hpc As Long
    r = CryptAcquireContext(hpc, "LinBASIC37c", AES_PROV, 24, 8): L "container " & r
    r = CryptGenKey(hpc, 1, (1024 * 65536) Or 1, hk): CryptDestroyKey hk
    s = "CN=""Self 37"",O=""VbAsyncSocket Self-Signed Certificate""": n = 0
    r = CertStrToNameA(1, s, 2, 0, ByVal 0&, n, p): ReDim eb(0 To n - 1): r = CertStrToNameA(1, s, 2, 0, eb(0), n, p)
    bl.cb = n: bl.pb = VarPtr(eb(0))
    Dim kpi(0 To 6) As Long, cn As String, pn As String
    cn = "LinBASIC37c": pn = AES_PROV
    kpi(0) = StrPtr(cn): kpi(1) = StrPtr(pn): kpi(2) = 24: kpi(3) = 0: kpi(6) = 1
    pc3 = CertCreateSelfSignCertificate(hpc, bl, 0, kpi(0), 0, ByVal 0&, ByVal 0&, 0): L "self signed " & (pc3 <> 0) & " err " & E()
    Dim hpk As Long, spec As Long, fr As Long
    If pc3 Then
        pinfo = LA(pc3 + 12)
        L "self version " & LA(pinfo) & " serial len " & LA(pinfo + 4) & " sigalg " & SA(LA(pinfo + 12)) & " params " & MH(LA(pinfo + 20), LA(pinfo + 16)) & " same issuer " & (MH(LA(pinfo + 28), LA(pinfo + 24)) = MH(LA(pinfo + 52), LA(pinfo + 48)))
        L "self subject " & NameStr(LA(pinfo + 48), LA(pinfo + 52), 3) & " bits " & CertGetPublicKeyLength(1, pinfo + 56) & " keyalg " & SA(LA(pinfo + 56)) & " ext " & LA(pinfo + 104)
        For i = 0 To LA(pinfo + 104) - 1: L "self ext " & SA(LA(LA(pinfo + 108) + i * 16)) & " " & MH(LA(LA(pinfo + 108) + i * 16 + 12), LA(LA(pinfo + 108) + i * 16 + 8)): Next
        L "self days " & Int((CDbl(LA(pinfo + 44)) - CDbl(LA(pinfo + 36))) * 4294967296# / 864000000000# + 0.5) & " unique " & LA(pinfo + 80) & " " & LA(pinfo + 92)
        n = 0: r = CertGetCertificateContextProperty(pc3, 2, ByVal 0&, n): ReDim b(0 To n - 1): r = CertGetCertificateContextProperty(pc3, 2, b(0), n)
        CopyMemory kpi(0), b(0), 28: L "self provinfo " & r & " container " & SW(kpi(0)) & " prov " & SW(kpi(1)) & " type " & kpi(2) & " flags " & kpi(3) & " params " & kpi(4) & " spec " & kpi(6)
        L "self names " & GN(pc3, 4, 0) & " " & GN(pc3, 3, 0)
        r = CryptAcquireCertificatePrivateKey(pc3, 0, 0, hpk, spec, fr): L "acquire private " & r & " spec " & spec & " free " & fr & " " & SignVerify(hpk, spec, pc3)
        If fr Then CryptReleaseContext hpk, 0
        ' PFX export / import
        hs = CertOpenStore(2, 0, 0, &H2000&, 0): CertAddCertificateContextToStore hs, pc3, 1, 0
        s = "pw37": bl.cb = 0: bl.pb = 0
        r = PFXExportCertStoreEx(hs, bl, StrPtr(s), 0, 4): L "pfx size " & r & " " & (bl.cb > 0)
        ReDim b(0 To bl.cb - 1): bl.pb = VarPtr(b(0)): r = PFXExportCertStoreEx(hs, bl, StrPtr(s), 0, 4): L "pfx export " & r
        L "is pfx " & PFXIsPFXBlob(bl) & " verify pw " & PFXVerifyPassword(bl, StrPtr(s), 0) & " wrong " & PFXVerifyPassword(bl, StrPtr("x"), 0)
        hs2 = PFXImportCertStore(bl, StrPtr(s), 1): L "pfx import " & (hs2 <> 0) & " count " & Count(hs2)
        p = CertEnumCertificatesInStore(hs2, 0)
        L "pfx cert " & GN(p, 4, 0) & " provinfo " & (Left$(Prop(p, 2), 3) <> "err")
        r = CryptAcquireCertificatePrivateKey(p, 0, 0, hpk, spec, fr): L "pfx private " & r & " spec " & spec & " " & SignVerify(hpk, spec, p)
        r = PFXImportCertStore(bl, StrPtr("wrong"), 1): L "pfx wrong pw " & (r <> 0) & " err " & E()
        CertFreeCertificateContext p: CertCloseStore hs2, 0: CertCloseStore hs, 0
        r = CryptAcquireCertificatePrivateKey(pc, 0, 0, hpk, spec, fr): L "private of fixed " & r & " err " & E()
        CertFreeCertificateContext pc3
    End If
    CryptReleaseContext hpc, 0
    CryptAcquireContext x, "LinBASIC37c", AES_PROV, 24, &H10
    ' the PFX of this test (3DES)
    b = FromHex(g_pfx): bl.cb = UBound(b) + 1: bl.pb = VarPtr(b(0))
    s = "secret37": hs = PFXImportCertStore(bl, StrPtr(s), 0): L "fixed pfx " & (hs <> 0) & " err " & E() & " count " & Count(hs)
    If hs Then
        p = CertEnumCertificatesInStore(hs, 0)
        L "fixed pfx cert " & GN(p, 4, 0) & " friendly " & GN(p, 5, 0)
        r = CryptAcquireCertificatePrivateKey(p, 0, 0, hpk, spec, fr): L "fixed pfx private " & r & " spec " & spec & " " & SignVerify(hpk, spec, p)
        n = 0: r = CertGetCertificateContextProperty(p, 2, ByVal 0&, n): ReDim b(0 To n - 1): r = CertGetCertificateContextProperty(p, 2, b(0), n)
        CopyMemory kpi(0), b(0), 28: L "fixed pfx provinfo prov " & SW(kpi(1)) & " type " & kpi(2) & " spec " & kpi(6) & " container set " & (kpi(0) <> 0)
        CertFreeCertificateContext p: CertCloseStore hs, 0
    End If
    b = FromHex(g_pfx): bl.cb = UBound(b) + 1: bl.pb = VarPtr(b(0))
    s = "": hs = PFXImportCertStore(bl, StrPtr(s), 0): L "fixed pfx no pw " & hs & " err " & E()
    ' CryptQueryObject
    Dim et As Long, ct As Long, ft As Long, qs As Long, qm As Long, qc As Long
    b = FromHex(g_der): bl.cb = UBound(b) + 1: bl.pb = VarPtr(b(0))
    r = CryptQueryObject(2, bl, &H3FFE&, &HE&, 0, et, ct, ft, qs, qm, qc): L "query der " & r & " enc " & et & " content " & ct & " format " & ft & " store " & (qs <> 0) & " msg " & qm & " ctx " & (qc <> 0)
    If qc Then CertFreeCertificateContext qc
    If qs Then CertCloseStore qs, 0
    b = FromHex(g_pfx): bl.cb = UBound(b) + 1: bl.pb = VarPtr(b(0))
    r = CryptQueryObject(2, bl, &H3FFE&, &HE&, 0, et, ct, ft, qs, qm, qc): L "query pfx " & r & " err " & E() & " content " & ct & " format " & ft
    b = StrConv("hello", vbFromUnicode): bl.cb = 5: bl.pb = VarPtr(b(0))
    r = CryptQueryObject(2, bl, &H3FFE&, &HE&, 0, et, ct, ft, qs, qm, qc): L "query text " & r & " err " & E()
    ' chain
    Dim para(0 To 3) As Long, pch As Long, pol(0 To 2) As Long, st(0 To 4) As Long
    para(0) = 16
    r = CertGetCertificateChain(0, pc, 0, 0, para(0), 0, 0, pch): L "chain " & r & " error " & Hex$(LA(pch + 4)) & " info " & Hex$(LA(pch + 8)) & " chains " & LA(pch + 12)
    If pch Then
        p = LA(LA(pch + 16))
        L "chain elements " & LA(p + 12) & " simple error " & Hex$(LA(p + 4)) & " info " & Hex$(LA(p + 8))
        pol(0) = 12: st(0) = 20
        r = CertVerifyCertificateChainPolicy(4, pch, pol(0), st(0)): L "policy ssl " & r & " error " & Hex$(st(1)) & " chain " & st(2) & " elem " & st(3)
        r = CertVerifyCertificateChainPolicy(1, pch, pol(0), st(0)): L "policy base " & r & " error " & Hex$(st(1))
        CertFreeCertificateChain pch
    End If
    ' the system store MY
    s = "MY": hs = CertOpenStore(10, 0, 0, &H10000, StrPtr(s)): L "open MY " & (hs <> 0)
    r = CertAddCertificateContextToStore(hs, pc, 3, 0): L "MY add " & r
    s = "LinBASIC Fixed": p = CertFindCertificateInStore(hs, 1, 0, &H70007, ByVal StrPtr(s), 0): L "MY find " & (p <> 0)
    If p Then r = CertDeleteCertificateFromStore(p): L "MY delete " & r
    p = CertFindCertificateInStore(hs, 1, 0, &H70007, ByVal StrPtr(s), 0): L "MY find after delete " & p
    CertCloseStore hs, 0
    s = "NOSUCHSTORE37": hs = CertOpenStore(10, 0, 0, &H10000 Or &H4000&, StrPtr(s)): L "open missing store " & hs & " err " & E()
    CertFreeCertificateContext pc
    CryptReleaseContext hp, 0
    L "end"
    Close #fo
End Sub
