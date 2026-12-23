Attribute VB_Name = "modDHTML"
'PutProperty / GetProperty: values that the pages of a DHTML Application keep for each other
'in the cookies of the browser (LinBASIC Studio's own module, with the behaviour of VB6's).
'
'PutProperty objDocument, strName, vntValue [, Expires]
'    keeps vntValue under the name strName; with Expires the browser keeps it until then,
'    without it while the browser runs.

Public Sub PutProperty(objDocument As HTMLDocument, strName As String, vntValue As Variant, Optional Expires As Date)
    Dim strCookie As String
    strCookie = strName & "=" & CStr(vntValue)
    If CLng(Expires) <> 0 Then strCookie = strCookie & "; expires=" & Format(CStr(Expires), "ddd, dd-mmm-yy hh:mm:ss") & " GMT"
    objDocument.cookie = strCookie
End Sub

'GetProperty(objDocument, strName)
'    the value kept under the name strName, or Empty when there is none (or it has expired).
'
Public Function GetProperty(objDocument As HTMLDocument, strName As String) As Variant
    Dim aryCookies() As String
    Dim i As Long, lngEq As Long
    aryCookies = Split(objDocument.cookie, ";")
    For i = 0 To UBound(aryCookies)
        lngEq = InStr(aryCookies(i), "=")
        If lngEq > 0 Then
            If Trim$(Left$(aryCookies(i), lngEq - 1)) = Trim$(strName) Then
                GetProperty = Trim$(Mid$(aryCookies(i), lngEq + 1))
                Exit Function
            End If
        End If
    Next
End Function
