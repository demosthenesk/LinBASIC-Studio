VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Connector"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Private gApp As Object
Private gMenu As Object
Private gLine As Object
Private gSub As Object
Private mCookie As Long

Public Sub ConnectAddIn(VBInst As Object)
    On Error Resume Next
    L "G ConnectAddIn TypeName=" & TN(VBInst)
    Set gApp = VBInst
    L "G Name=" & VBInst.Name & " Version=" & VBInst.Version & " err=" & Err.Number
    Err.Clear
    Set gMenu = VBInst.AddInMenu
    L "G AddInMenu err=" & Err.Number & " " & TN(gMenu)
    Err.Clear
    L "G MenuItems.Count=" & gMenu.MenuItems.Count & " err=" & Err.Number & " Caption=" & gMenu.Caption
    Err.Clear
    Set gLine = gMenu.MenuItems.Add("LbOra63G &Item")
    L "G Add err=" & Err.Number & " " & TN(gLine) & " Caption=" & gLine.Caption
    Err.Clear
    mCookie = gLine.ConnectEvents(Me)
    L "G ConnectEvents=" & mCookie & " err=" & Err.Number
    Err.Clear
    Set gSub = gMenu.MenuItems.AddMenu("LbOra63G &Sub")
    L "G AddMenu err=" & Err.Number & " " & TN(gSub)
    Err.Clear
    L "G MenuItems.Count=" & gMenu.MenuItems.Count & " ActiveProject=" & TN(VBInst.ActiveProject) & " err=" & Err.Number
End Sub

Public Sub DisconnectAddIn(Mode As Integer)
    On Error Resume Next
    L "G DisconnectAddIn " & Mode
    gLine.DisconnectEvents mCookie
    L "G Remove=" & gMenu.MenuItems.Remove(gLine) & " err=" & Err.Number
End Sub

Public Sub AfterClick()
    Dim p As Object
    On Error Resume Next
    L "G AfterClick"
    Set p = gApp.ActiveProject
    L "G ActiveProject=" & TN(p) & " err=" & Err.Number
    Err.Clear
    L "G FileName=" & FileOf(p.FileName) & " err=" & Err.Number
    Err.Clear
    L "G Components.Count=" & p.Components.Count & " err=" & Err.Number
    Err.Clear
    L "G FileControl=" & TN(gApp.FileControl) & " LastUsedPath>''=" & (gApp.LastUsedPath <> "") & " ReadOnlyMode=" & gApp.ReadOnlyMode & " err=" & Err.Number
    Err.Clear
    L "G Line Enabled=" & gLine.Enabled & " Checked=" & gLine.Checked & " Parent=" & TN(gLine.Parent) & " App=" & TN(gLine.Application)
    gLine.Checked = True
    gLine.Caption = "LbOra63G &Clicked"
    L "G after Caption=" & gLine.Caption & " Checked=" & gLine.Checked & " err=" & Err.Number
    Err.Clear
    L "G MenuItems(1)=" & TN(gMenu.MenuItems.Item(1)) & " err=" & Err.Number
    Err.Clear
    L "G MenuItems(""LbOra63G &Sub"")=" & TN(gMenu.MenuItems.Item("LbOra63G &Sub")) & " err=" & Err.Number
    Err.Clear
End Sub
