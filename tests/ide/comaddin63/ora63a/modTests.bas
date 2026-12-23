Attribute VB_Name = "modTests"
Option Explicit

Private Sub Try(ByVal what As String)
    L "  ERROR " & Err.Number & " " & Err.Description & " (" & what & ")"
    Err.Clear
End Sub

Public Sub RunTests(VBI As VBIDE.VBE, Inst As Object)
    Dim p As VBIDE.VBProject, c As VBIDE.VBComponent, cm As VBIDE.CodeModule
    Dim r As VBIDE.Reference, cp As VBIDE.CodePane, w As VBIDE.Window
    Dim sl As Long, sc As Long, el As Long, ec As Long, k As VBIDE.vbext_ProcKind, ok As Boolean
    Dim o As Object, i As Long
    On Error Resume Next
    L "RunTests"
    L "  VBE.Version=" & VBI.Version & " Name=" & VBI.Name
    If Err Then Try "VBE"
    L "  ActiveVBProject=" & VBI.ActiveVBProject.Name & " VBProjects.Count=" & VBI.VBProjects.Count
    If Err Then Try "ActiveVBProject"
    For Each p In VBI.VBProjects
        L "  project " & p.Name & " Type=" & p.Type & " File=" & FileOf(p.FileName) & " Components=" & p.VBComponents.Count & " Description='" & p.Description & "'"
        For Each c In p.VBComponents
            L "    component " & c.Name & " Type=" & c.Type & " Lines=" & c.CodeModule.CountOfLines & " Decl=" & c.CodeModule.CountOfDeclarationLines & " File=" & FileOf(c.FileNames(1))
        Next
        If Err Then Try "components"
        L "    References.Count=" & p.References.Count
        For Each r In p.References
            L "    reference " & r.Name & " " & r.Guid & " " & r.Major & "." & r.Minor & " BuiltIn=" & B(r.BuiltIn) & " IsBroken=" & B(r.IsBroken) & " Type=" & r.Type
        Next
        If Err Then Try "references"
    Next
    If Err Then Try "projects"
    Set p = VBI.ActiveVBProject
    Set cm = p.VBComponents("Module1").CodeModule
    If Err Then Try "Module1"
    L "  Module1 Lines(1,2)=" & Replace(cm.Lines(1, 2), vbCrLf, "|")
    L "  ProcStartLine(Foo)=" & cm.ProcStartLine("Foo", vbext_pk_Proc) & " ProcBodyLine=" & cm.ProcBodyLine("Foo", vbext_pk_Proc) & " ProcCountLines=" & cm.ProcCountLines("Foo", vbext_pk_Proc)
    If Err Then Try "Proc*"
    L "  ProcOfLine(9)=" & cm.ProcOfLine(9, k) & " kind=" & k
    If Err Then Try "ProcOfLine"
    sl = 1: sc = 1: el = -1: ec = -1
    ok = cm.Find("Bar", sl, sc, el, ec)
    L "  Find(Bar)=" & B(ok) & " " & sl & "," & sc & "," & el & "," & ec
    If Err Then Try "Find"
    L "  Members(Module1).Count=" & cm.Members.Count
    If Err Then Try "Members"
    Set c = p.VBComponents.Add(vbext_ct_StdModule)
    If Err Then Try "Add"
    L "  added " & c.Name & " Type=" & c.Type
    c.Name = "LbMod"
    If Err Then Try "Name"
    L "  renamed " & c.Name
    Set cm = c.CodeModule
    cm.AddFromString "Public Sub Hello()" & vbCrLf & "    Debug.Print 1" & vbCrLf & "End Sub"
    If Err Then Try "AddFromString"
    cm.InsertLines 1, "' first"
    cm.ReplaceLine 1, "' replaced"
    L "  LbMod Lines=" & cm.CountOfLines & " Line1=" & cm.Lines(1, 1) & " Decl=" & cm.CountOfDeclarationLines
    cm.DeleteLines 1
    L "  after DeleteLines " & cm.CountOfLines & " Line1=" & cm.Lines(1, 1)
    If Err Then Try "edit"
    Set cp = cm.CodePane
    cp.Show
    If Err Then Try "CodePane.Show"
    cp.SetSelection 2, 5, 2, 10
    cp.GetSelection sl, sc, el, ec
    L "  GetSelection " & sl & "," & sc & "," & el & "," & ec
    If Err Then Try "Selection"
    L "  ActiveCodePane=" & VBI.ActiveCodePane.CodeModule.Parent.Name & " CodePane.Window.Type=" & cp.Window.Type
    If Err Then Try "ActiveCodePane"
    L "  SelectedVBComponent=" & VBI.SelectedVBComponent.Name
    If Err Then Try "SelectedVBComponent"
    L "  MainWindow.Type=" & VBI.MainWindow.Type & " CodePanes.Count>0=" & B(VBI.CodePanes.Count > 0)
    If Err Then Try "MainWindow"
    L "  Add-Ins bar: " & VBI.CommandBars("Add-Ins").Name & " Menu Bar(1)=" & VBI.CommandBars("Menu Bar").Controls(1).Caption
    If Err Then Try "CommandBars"
    L "  Addins(me).ProgId=" & VBI.Addins(Inst.ProgId).ProgId & " Connect=" & B(VBI.Addins(Inst.ProgId).Connect)
    If Err Then Try "Addins"
    Set o = VBI
    L "  late: " & o.ActiveVBProject.Name & " | " & o.VBProjects(1).VBComponents("Module1").CodeModule.Lines(1, 1) & " | " & o.ActiveVBProject.VBComponents.Count
    If Err Then Try "late"
    Set o = VBI.VBProjects(99)
    L "  VBProjects(99) err=" & Err.Number
    Err.Clear
    Set c = p.VBComponents("NoSuch")
    L "  VBComponents(NoSuch) err=" & Err.Number
    Err.Clear
    p.VBComponents.Remove p.VBComponents("LbMod")
    If Err Then Try "Remove"
    L "  after Remove Components=" & p.VBComponents.Count
    frmOra.Show
    L "  modeless Show err=" & Err.Number
    Err.Clear
    frmModal.Show vbModal
    L "  modal returned err=" & Err.Number
    L "RunTests end"
End Sub
