' tests/ide/dhtml61/f5ie.vbs CLICKS PAGE - t_dhtml61w (Phase 61, the IDE of Windows): the program F5 starts with the
' page (LBSTUDIO_DHTML_BROWSER): Internet Explorer opens it, the elements CLICKS (a+b) are clicked, then IE goes to
' about:blank (the page's Unload / Terminate) and quits
Dim ie, t, c
Set ie = CreateObject("InternetExplorer.Application")
ie.Visible = True
ie.Navigate WScript.Arguments(1)
t = 0
Do While (ie.Busy Or ie.ReadyState <> 4) And t < 300: WScript.Sleep 100: t = t + 1: Loop
WScript.Sleep 1500
For Each c In Split(WScript.Arguments(0), "+")
    ie.Document.getElementById(c).click
    WScript.Sleep 1000
Next
ie.Navigate "about:blank"
t = 0
Do While (ie.Busy Or ie.ReadyState <> 4) And t < 100: WScript.Sleep 100: t = t + 1: Loop
WScript.Sleep 1500
ie.Quit
WScript.Sleep 1500
