VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Connect"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements IDTExtensibility2

Private VBI As VBIDE.VBE
Private Inst As Object
Private WithEvents BldEv As VBIDE.VBBuildEvents
Attribute BldEv.VB_VarHelpID = -1
Private mWin As VBIDE.Window
Private mDoc As Object
Private mShared As CShared

Private Sub BldEv_BeginCompile(ByVal VBProject As VBIDE.VBProject)
    L "E BeginCompile " & VBProject.Name
End Sub

Private Sub BldEv_EnterBreakMode()
    L "E EnterBreakMode"
End Sub

Private Sub BldEv_EnterDesignMode()
    L "E EnterDesignMode"
End Sub

Private Sub BldEv_EnterRunMode()
    L "E EnterRunMode"
End Sub

Private Sub ProcInfo(ByVal tag As String, cm As VBIDE.CodeModule, ByVal nm As String, ByVal k As Long)
    On Error GoTo bad
    L tag & " proc " & nm & "/" & k & " start=" & cm.ProcStartLine(nm, k) & " body=" & cm.ProcBodyLine(nm, k) & " count=" & cm.ProcCountLines(nm, k)
    Exit Sub
bad:
    L tag & " proc " & nm & "/" & k & " err " & Err.Number
End Sub

Private Sub FindT(ByVal tag As String, cm As VBIDE.CodeModule, ByVal t As String)
    Dim sl As Long, sc As Long, el As Long, ec As Long, r As Boolean
    On Error GoTo bad
    sl = 1: sc = 1: el = -1: ec = -1
    r = cm.Find(t, sl, sc, el, ec)
    L tag & " Find(" & t & ")=" & r & " " & sl & "," & sc & "-" & el & "," & ec
    Exit Sub
bad:
    L tag & " Find(" & t & ") err " & Err.Number
End Sub

Private Sub DumpCM(ByVal tag As String, cm As VBIDE.CodeModule)
    Dim i As Long, n As Long, k As vbext_ProcKind, nm As String, m As Object, all As String
    On Error Resume Next
    n = cm.CountOfLines
    L tag & " CountOfLines=" & n & " CountOfDeclarationLines=" & cm.CountOfDeclarationLines
    For i = 1 To n
        k = 0: nm = ""
        nm = cm.ProcOfLine(i, k)
        L tag & " " & i & " [" & nm & "/" & k & "] " & cm.Lines(i, 1)
    Next
    For Each m In cm.Members
        L tag & " member " & m.Name & " Type=" & m.Type & " CodeLocation=" & m.CodeLocation & " Description=" & m.Description
    Next
    ProcInfo tag, cm, "Caption", vbext_pk_Get
    ProcInfo tag, cm, "Caption", vbext_pk_Let
    ProcInfo tag, cm, "Foo", vbext_pk_Proc
    ProcInfo tag, cm, "Bar", vbext_pk_Proc
    ProcInfo tag, cm, "Baz", vbext_pk_Proc
    ProcInfo tag, cm, "Added", vbext_pk_Proc
    all = cm.Lines(1, n)
    L tag & " Lines(1,n) len=" & Len(all) & " Attribute at " & InStr(all, "Attribute ")
    FindT tag, cm, "VB_Description"
    FindT tag, cm, "Foo = i"
    FindT tag, cm, "Attribute"
    Err.Clear
End Sub

Private Sub Step(ByVal what As String)
    L "E step " & what & " err=" & Err.Number & IIf(Err.Number, " " & Err.Description, "")
    Err.Clear
End Sub

Private Sub CodeTests()
    Dim cm As VBIDE.CodeModule, sl As Long, sc As Long, el As Long, ec As Long, c As Object
    On Error Resume Next
    Set cm = VBI.ActiveVBProject.VBComponents("ClassA").CodeModule
    DumpCM "A", cm
    cm.CodePane.Show
    Step "CodePane.Show"
    cm.CodePane.SetSelection cm.ProcBodyLine("Foo", vbext_pk_Proc) + 1, 5, cm.ProcBodyLine("Foo", vbext_pk_Proc) + 1, 8
    Step "SetSelection"
    cm.CodePane.GetSelection sl, sc, el, ec
    L "A GetSelection " & sl & "," & sc & "-" & el & "," & ec & " TopLine=" & cm.CodePane.TopLine & " CountOfVisibleLines>0=" & (cm.CodePane.CountOfVisibleLines > 0)
    Set c = VBI.ActiveVBProject.VBComponents("ClassB")
    Set cm = c.CodeModule
    cm.InsertLines cm.ProcBodyLine("Foo", vbext_pk_Proc) + 1, "    ' ins1"
    Step "InsertLines body(Foo)+1"
    DumpCM "B1", cm
    cm.ReplaceLine cm.ProcBodyLine("Foo", vbext_pk_Proc), "Public Function Foo(ByVal j As Long) As Long"
    Step "ReplaceLine header Foo"
    DumpCM "B2", cm
    cm.ReplaceLine cm.ProcBodyLine("Bar", vbext_pk_Proc), "Public Sub Baz()"
    Step "ReplaceLine header Bar -> Baz"
    DumpCM "B3", cm
    cm.DeleteLines cm.ProcStartLine("Caption", vbext_pk_Get), cm.ProcCountLines("Caption", vbext_pk_Get)
    Step "DeleteLines Caption Get"
    DumpCM "B4", cm
    cm.AddFromString "Public Sub Added()" & vbCrLf & "End Sub"
    Step "AddFromString Added"
    DumpCM "B5", cm
    cm.InsertLines 1, "' top"
    Step "InsertLines 1"
    cm.InsertLines cm.ProcBodyLine("Added", vbext_pk_Proc) + 1, "Attribute Added.VB_Description = " & Chr$(34) & "Via insert" & Chr$(34)
    Step "InsertLines Attribute"
    DumpCM "B6", cm
    cm.DeleteLines cm.CountOfLines, 1
    Step "DeleteLines last"
    cm.ReplaceLine 1, "' top2"
    Step "ReplaceLine 1"
    DumpCM "B7", cm
    c.SaveAs "C:\p63b\proj63e\out\ClassB.cls"
    Step "SaveAs"
End Sub

Private Sub ObjTests()
    Dim o As Object, am As Object, f As Object
    On Error Resume Next
    Set o = VBI
    Set am = o.AddInMenu
    L "E AddInMenu err=" & Err.Number & " " & Err.Description & " TypeName=" & TN(am)
    Err.Clear
    Set am = CallByName(VBI, "AddInMenu", VbGet)
    L "E CallByName AddInMenu err=" & Err.Number & " " & Err.Description
    Err.Clear
    Set f = VBI.Addins("LbOra63F.Connect").Object
    L "E sees F's Object err=" & Err.Number & " TypeName=" & TN(f)
    Err.Clear
    L "E F's Object(1)=" & f(1) & " Count=" & f.Count & " err=" & Err.Number
    Err.Clear
    L "E own Object Is mShared=" & (VBI.Addins("LbOra63E.Connect").Object Is mShared) & " err=" & Err.Number
    Err.Clear
    L "E WizMan6 Object TypeName=" & TN(VBI.Addins("WizMan6.Connect").Object) & " Connect=" & VBI.Addins("WizMan6.Connect").Connect & " err=" & Err.Number
    Err.Clear
    L "E mShared.Value=" & mShared.Value & " Calls=" & mShared.Calls
End Sub

Private Sub BuildEvTests()
    Dim e2 As VBIDE.Events2, eo As Object, x As Object
    On Error Resume Next
    Set x = VBI.Events.VBBuildEvents
    L "E VBBuildEvents (startup) err=" & Err.Number & " " & TN(x)
    Err.Clear
    Set e2 = VBI.Events
    L "E Events2 QI err=" & Err.Number
    Err.Clear
    Set x = e2.VBBuildEvents
    L "E Events2.VBBuildEvents err=" & Err.Number & " " & TN(x)
    Err.Clear
    Set BldEv = e2.VBBuildEvents
    L "E BldEv set err=" & Err.Number & " " & (Not BldEv Is Nothing)
    Err.Clear
    Set x = Nothing
    Set eo = VBI.Events
    Set x = eo.VBBuildEvents
    L "E late VBBuildEvents err=" & Err.Number & " TypeName(Events)=" & TN(eo)
    Err.Clear
    If BldEv Is Nothing Then Set BldEv = x
End Sub

Private Sub WinInfo(ByVal tag As String)
    On Error Resume Next
    L "E " & tag & " Visible=" & mWin.Visible & " Left=" & mWin.Left & " Top=" & mWin.Top & " Width=" & mWin.Width & " Height=" & mWin.Height & " Type=" & mWin.Type & " Caption=" & mWin.Caption & " err=" & Err.Number
    Err.Clear
End Sub

Private Sub ToolWin()
    On Error Resume Next
    Set mWin = VBI.Windows.CreateToolWindow(Inst, "LbOra63E.docE", "LbOra63E Tool", "{6C62A63A-0063-4C42-B0E0-0000000063B0}", mDoc)
    L "E CreateToolWindow err=" & Err.Number & " " & Err.Description & " doc=" & TN(mDoc)
    Err.Clear
    WinInfo "toolwin created"
    If Dir$("C:\p63b\hide.txt") = "" Then mWin.Visible = True
    WinInfo "toolwin shown"
End Sub

Private Sub IDTExtensibility2_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    On Error Resume Next
    Set VBI = Application
    Set Inst = AddInInst
    L "E OnConnection " & ConnectMode
    Set BldEv = VBI.Events.VBBuildEvents
    L "E VBBuildEvents err=" & Err.Number
    Err.Clear
    Set mShared = New CShared
    mShared.Value = 1
    AddInInst.Object = mShared
    L "E Object set err=" & Err.Number
End Sub

Private Sub IDTExtensibility2_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    L "E OnDisconnection " & RemoveMode
    Set BldEv = Nothing
    Set mWin = Nothing
    Set mDoc = Nothing
    Set VBI = Nothing
End Sub

Private Sub IDTExtensibility2_OnStartupComplete(custom() As Variant)
    On Error Resume Next
    L "E OnStartupComplete " & VBI.ActiveVBProject.Name
    BuildEvTests
    ObjTests
    ToolWin
    If Dir$("C:\p63b\nocode.txt") = "" Then CodeTests
    L "E end err=" & Err.Number
End Sub

Private Sub IDTExtensibility2_OnAddInsUpdate(custom() As Variant)
    L "E OnAddInsUpdate"
End Sub

Private Sub IDTExtensibility2_OnBeginShutdown(custom() As Variant)
    On Error Resume Next
    L "E OnBeginShutdown mShared.Value=" & mShared.Value & " Calls=" & mShared.Calls
    WinInfo "toolwin at shutdown"
End Sub
