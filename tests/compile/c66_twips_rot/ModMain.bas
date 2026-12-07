Attribute VB_Name = "ModMain"
Option Explicit
Private Declare Function CLSIDFromString Lib "ole32" (ByVal szPtr As Long, clsid As Any) As Long
Private Declare Function RegisterActiveObject Lib "oleaut32" (ByVal pUnk As IUnknown, rclsid As Any, ByVal dwFlags As Long, pdwRegister As Long) As Long
Private Declare Function GetActiveObject Lib "oleaut32" (lpRclsid As Any, ByVal pvReserved As Long, pUnk As IUnknown) As Long
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
Public Function RegPrivate() As String
    Dim g(0 To 3) As Long, o As CPriv, u As IUnknown, hr As Long, c As Long, hr2 As Long
    Set o = New CPriv
    Call CLSIDFromString(StrPtr("{5D2C1E7A-3B44-4C1F-9E2A-6A1B2C3D4E60}"), g(0))
    hr = RegisterActiveObject(o, g(0), 1, c)
    hr2 = GetActiveObject(g(0), 0, u)
    RegPrivate = Hex(hr) & " " & c & " " & Hex(hr2) & " " & (u Is Nothing)
End Function
