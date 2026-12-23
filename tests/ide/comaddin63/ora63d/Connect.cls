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

Private Function G(o As Object, ByVal what As String) As String
    Dim v As Variant
    On Error GoTo bad
    v = CallByName(o, what, VbGet)
    G = what & "=" & CStr(v)
    Exit Function
bad:
    G = what & "=err " & Err.Number
End Function

Private Function RP(c As Object, ByVal key As String) As String
    Dim v As Variant
    On Error GoTo bad
    v = c.ReadProperty(key)
    RP = "ReadProperty(" & key & ")='" & CStr(v) & "'"
    Exit Function
bad:
    RP = "ReadProperty(" & key & ")=err " & Err.Number & " " & Err.Description
End Function

Private Sub DumpComp(c As Object)
    Dim m As Object, s As String, p As Variant
    On Error Resume Next
    L "comp " & c.Name & " " & G(c, "Type") & " " & G(c, "Description") & " " & G(c, "HelpContextID") & " " & G(c, "FileCount") & " " & G(c, "IconState") & " " & G(c, "DesignerID")
    L "  " & RP(c, "SavedWithClassBuilder6") & " " & RP(c, "Top_Level") & " " & RP(c, "Nothing")
    L "  CountOfLines=" & c.CodeModule.CountOfLines & " CountOfDeclarationLines=" & c.CodeModule.CountOfDeclarationLines
    L "  line1=" & c.CodeModule.Lines(1, 1)
    For Each m In c.CodeModule.Members
        s = "  member " & m.Name
        For Each p In Array("Type", "Scope", "Static", "CodeLocation", "Description", "HelpContextID", "Hidden", "Browsable", "UIDefault", "StandardMethod", "Bindable", "DefaultBind", "DisplayBind", "RequestEdit", "Category", "PropertyPage")
            s = s & " " & G(m, CStr(p))
        Next
        L s
    Next
End Sub

Private Sub SetM(c As Object, ByVal mn As String, ByVal what As String, v As Variant)
    On Error GoTo bad
    CallByName c.CodeModule.Members(mn), what, VbLet, v
    L "  let " & mn & "." & what & "=" & CStr(v) & " ok"
    Exit Sub
bad:
    L "  let " & mn & "." & what & "=" & CStr(v) & " err " & Err.Number & " " & Err.Description
End Sub

Private Sub Writes(c As Object)
    On Error Resume Next
    L "== writes on " & c.Name
    c.WriteProperty "SavedWithClassBuilder6", "Yes"
    L "  WriteProperty err=" & Err.Number: Err.Clear
    c.WriteProperty "Top_Level", "No"
    c.Description = "Class two"
    L "  Description err=" & Err.Number: Err.Clear
    c.HelpContextID = 9
    L "  HelpContextID err=" & Err.Number: Err.Clear
    SetM c, "Value", "Description", "A value"
    SetM c, "Value", "HelpContextID", 3
    SetM c, "Value", "StandardMethod", 0
    SetM c, "Value", "Category", "Data"
    SetM c, "Plain", "Description", "Plain sub"
    SetM c, "Plain", "Hidden", True
    SetM c, "Plain", "StandardMethod", -552
    SetM c, "Caption", "Description", "New caption"
    SetM c, "Caption", "StandardMethod", -1
    SetM c, "Caption", "UIDefault", False
    SetM c, "Caption", "PropertyPage", "Page1"
    SetM c, "Item", "StandardMethod", 0
    SetM c, "Changed", "Description", "Fired"
    L "  IsDirty=" & c.IsDirty
    c.SaveAs "C:\p63\proj63d\out\Class2.cls"
    L "  SaveAs err=" & Err.Number & " " & Err.Description: Err.Clear
    DumpComp c
End Sub

Private Sub IDTExtensibility2_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    Set VBI = Application
End Sub

Private Sub IDTExtensibility2_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    Set VBI = Nothing
End Sub

Private Sub IDTExtensibility2_OnStartupComplete(custom() As Variant)
    Dim c As Object
    On Error Resume Next
    L "== OnStartupComplete " & VBI.ActiveVBProject.Name
    For Each c In VBI.ActiveVBProject.VBComponents
        DumpComp c
    Next
    Writes VBI.ActiveVBProject.VBComponents("Class2")
    L "end err=" & Err.Number
End Sub

Private Sub IDTExtensibility2_OnAddInsUpdate(custom() As Variant)
End Sub

Private Sub IDTExtensibility2_OnBeginShutdown(custom() As Variant)
End Sub
