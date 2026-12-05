VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CDlg"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 21: forms in an ActiveX DLL (a modeless form, a modal one closed by its Timer)

Public Function ShowModeless(ByVal title As String) As String
    Load FDlg
    FDlg.Caption = title
    FDlg.Text1.Text = "in " & title
    FDlg.Show
    ShowModeless = FDlg.Caption & " / " & FDlg.Text1.Text & " / " & Forms.Count & " / " & FDlg.Visible
End Function

Public Function AutoModal() As String
    FDlg.Tag = ""
    FDlg.Timer1.Enabled = True
    FDlg.Show vbModal
    AutoModal = "modal done: " & FDlg.Tag & " / " & Forms.Count
End Function

Public Function CloseAll() As Long
    Unload FDlg
    CloseAll = Forms.Count
End Function

Public Function NonModal() As Boolean
    NonModal = App.NonModalAllowed
End Function
