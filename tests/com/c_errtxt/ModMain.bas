Attribute VB_Name = "ModMain"
Option Explicit
' Phase 15 oracle: the text of an HRESULT VB has no number for and no IErrorInfo ("Automation error" + the system's)
Sub Main()
    Dim f As Integer, ie As Object, x As Variant
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    Set ie = CreateObject("InternetExplorer.Application")
    Print #f, "create", Err.Number
    Err.Clear
    ie.Quit
    Print #f, "quit", Err.Number
    Err.Clear
    Dim t As Single
    t = Timer
    Do While Timer - t < 4 And Timer >= t
        DoEvents
    Loop
    x = ie.Visible
    Print #f, "after", Hex$(Err.Number), Err.Number, "[" & Replace(Err.Description, vbCrLf, "|") & "]", Err.Source
    Err.Clear
    Close #f
End Sub
