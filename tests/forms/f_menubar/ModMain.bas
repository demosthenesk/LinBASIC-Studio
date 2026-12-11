Attribute VB_Name = "ModMain"
' f_menubar: the frame of a form with menus (VB6 oracle VB-TESTS/AXIS-TB2/menu, axisdj's FixtureList.frm):
' BorderStyle 0 with menus is a Fixed Single window; no visible menu of the top - no menu bar; a top menu made
' visible or hidden - Height stays, ScaleHeight changes. F0i.frm has an empty line after VERSION, as that .frm
Sub Main()
    Dim f As Form, ff As Integer
    ff = FreeFile
    Open App.Path & "\expected\f_menubar.txt" For Output As #ff
    Set f = F0i
    f.Show
    DoEvents
    Print #ff, "F0i"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight; " BS="; f.BorderStyle
    f.mnuTop.Visible = True
    DoEvents
    Print #ff, "F0i+vis"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight
    Unload f
    Set f = F0v
    f.Show
    DoEvents
    Print #ff, "F0v"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight; " BS="; f.BorderStyle
    f.mnuTop.Visible = False
    DoEvents
    Print #ff, "F0v-vis"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight
    Unload f
    Set f = F1i
    f.Show
    DoEvents
    Print #ff, "F1i"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight; " BS="; f.BorderStyle
    f.mnuTop.Visible = True
    DoEvents
    Print #ff, "F1i+vis"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight
    Unload f
    Set f = F1v
    f.Show
    DoEvents
    Print #ff, "F1v"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight; " BS="; f.BorderStyle
    f.mnuTop.Visible = False
    DoEvents
    Print #ff, "F1v-vis"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight
    Unload f
    Set f = F2i
    f.Show
    DoEvents
    Print #ff, "F2i"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight; " BS="; f.BorderStyle
    f.mnuTop.Visible = True
    DoEvents
    Print #ff, "F2i+vis"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight
    Unload f
    Set f = F2v
    f.Show
    DoEvents
    Print #ff, "F2v"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight; " BS="; f.BorderStyle
    f.mnuTop.Visible = False
    DoEvents
    Print #ff, "F2v-vis"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight
    Unload f
    Set f = F4i
    f.Show
    DoEvents
    Print #ff, "F4i"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight; " BS="; f.BorderStyle
    f.mnuTop.Visible = True
    DoEvents
    Print #ff, "F4i+vis"; " W="; f.Width; " H="; f.Height; " SW="; f.ScaleWidth; " SH="; f.ScaleHeight
    Unload f
    Close #ff
End Sub
