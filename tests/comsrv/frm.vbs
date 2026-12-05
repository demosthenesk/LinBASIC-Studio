Set d = CreateObject("LbFrm1.CDlg")
WScript.Echo d.AutoModal()
WScript.Echo "nonmodal " & d.NonModal()
On Error Resume Next
WScript.Echo d.ShowModeless("T1")
WScript.Echo "err " & Err.Number & " " & Err.Source & ": " & Err.Description
Err.Clear
On Error GoTo 0
WScript.Echo d.CloseAll()
WScript.Echo "end"
