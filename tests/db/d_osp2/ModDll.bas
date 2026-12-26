Attribute VB_Name = "ModDll"
Option Explicit
' Phase 66: the ActiveX DLL of the providers (MSDAOSP makes its data source class by its ProgID)
Public gOspN As Long, gSrcN As Long
Public gOsps As New Collection
Public gFail As String

Public Function LogPath() As String
    LogPath = App.Path & "\expected\d_osp2.txt"
End Function

Public Sub WriteLog(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open LogPath For Append As #f
    Print #f, s
    Close #f
End Sub
