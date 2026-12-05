Attribute VB_Name = "M"
' w_ssc - Paul Caton / LaVolpe's self-subclassing (ssc_Subclass, GetAddressOfEx) of a user control, as ucShellBrowse
' of fafalone's ShellControls has it (Phase 20.17, win32 only): its thunk of machine code as GWL_WNDPROC, the callback
' by its ordinal in the vtable of VB6, the messages before / after the original procedure, the user parameter,
' unsubclassing.
Option Explicit

Public Function LogPath() As String
    LogPath = App.Path & "\expected\w_ssc.txt"
End Function

Public Sub LogIt(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open LogPath For Append As #f
    Print #f, s
    Close #f
End Sub

Sub Main()
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(LogPath) <> "" Then Kill LogPath
    LogIt "== start"
    Load Form1
    Form1.ucSub1.RunTest
    Unload Form1
    LogIt "== end"
End Sub
