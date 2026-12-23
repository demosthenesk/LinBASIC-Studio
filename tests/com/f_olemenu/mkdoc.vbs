Set w = CreateObject("Word.Application")
Set d = w.Documents.Add
d.Content.Text = "Hello from Word"
d.SaveAs WScript.Arguments(0), 0
d.Close
w.Quit
WScript.Echo "doc ok"
