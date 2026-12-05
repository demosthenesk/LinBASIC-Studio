Attribute VB_Name = "M"
' w_vt6 - the vtable of VB6 of a form (Phase 20.17, win32 only): what the self-subclassers of Paul Caton / LaVolpe
' (ssc_Subclass, GetAddressOfEx) do - the vtable at ObjPtr, its user methods from &H6F8 (the public ones first, the
' last private method ordinal 1), each method called with the object, its arguments (ByRef: an address) and the
' address of the result of a Function.
Option Explicit

Public Function LogPath() As String
    LogPath = App.Path & "\expected\w_vt6.txt"
End Function

Public Sub WriteLog(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open LogPath For Append As #f
    Print #f, s
    Close #f
End Sub

Sub Main()
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(LogPath) <> "" Then Kill LogPath
    WriteLog "== start"
    Load Form1
    Unload Form1
    WriteLog "== end"
End Sub
