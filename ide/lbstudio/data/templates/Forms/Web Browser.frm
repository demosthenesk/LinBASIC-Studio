VERSION 5.00
Object = "{EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}#1.1#0"; "ieframe.dll"
Begin VB.Form frmBrowser 
   Caption         =   "frmBrowser"
   ClientHeight    =   5175
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   7575
   LinkTopic       =   "Form1"
   ScaleHeight     =   5175
   ScaleWidth      =   7575
   ShowInTaskbar   =   0   'False
   StartUpPosition =   3  'Windows Default
   Begin VB.CommandButton cmdBack 
      Caption         =   "<"
      Height          =   375
      Left            =   60
      TabIndex        =   0
      Top             =   60
      Width           =   705
   End
   Begin VB.CommandButton cmdForward 
      Caption         =   ">"
      Height          =   375
      Left            =   795
      TabIndex        =   1
      Top             =   60
      Width           =   705
   End
   Begin VB.CommandButton cmdStop 
      Caption         =   "Stop"
      Height          =   375
      Left            =   1530
      TabIndex        =   2
      Top             =   60
      Width           =   705
   End
   Begin VB.CommandButton cmdRefresh 
      Caption         =   "Reload"
      Height          =   375
      Left            =   2265
      TabIndex        =   3
      Top             =   60
      Width           =   705
   End
   Begin VB.CommandButton cmdHome 
      Caption         =   "Home"
      Height          =   375
      Left            =   3000
      TabIndex        =   4
      Top             =   60
      Width           =   705
   End
   Begin VB.ComboBox cboAddress 
      Height          =   315
      Left            =   3780
      TabIndex        =   5
      Top             =   90
      Width           =   3675
   End
   Begin SHDocVwCtl.WebBrowser brwWebBrowser 
      Height          =   4575
      Left            =   60
      TabIndex        =   6
      Top             =   540
      Width           =   7455
      ExtentX         =   13150
      ExtentY         =   8070
      ViewMode        =   0
      Offline         =   0
      Silent          =   0
      RegisterAsBrowser=   0
      RegisterAsDropTarget=   1
      AutoArrange     =   0   'False
      NoClientEdge    =   0   'False
      AlignLeft       =   0   'False
      NoWebView       =   0   'False
      HideFileNames   =   0   'False
      SingleClick     =   0   'False
      SingleSelection =   0   'False
      NoFolders       =   0   'False
      Transparent     =   0   'False
      ViewID          =   "{0057D0E0-3573-11CF-AE69-08002B2E1262}"
      Location        =   ""
   End
End
Attribute VB_Name = "frmBrowser"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' A small web browser: the buttons, the address (Enter goes there), the page.

Public StartingAddress As String

Private Sub Form_Load()
    If Len(StartingAddress) = 0 Then StartingAddress = "about:blank"
    cboAddress.Text = StartingAddress
    brwWebBrowser.Navigate StartingAddress
End Sub

Private Sub Form_Resize()
    On Error Resume Next
    cboAddress.Width = Me.ScaleWidth - cboAddress.Left - 60
    brwWebBrowser.Move 60, 540, Me.ScaleWidth - 120, Me.ScaleHeight - 600
End Sub

Private Sub cboAddress_KeyPress(KeyAscii As Integer)
    If KeyAscii = vbKeyReturn Then
        KeyAscii = 0
        brwWebBrowser.Navigate cboAddress.Text
    End If
End Sub

Private Sub cboAddress_Click()
    brwWebBrowser.Navigate cboAddress.Text
End Sub

Private Sub brwWebBrowser_NavigateComplete2(ByVal pDisp As Object, URL As Variant)
    Dim i As Integer
    On Error Resume Next
    Me.Caption = brwWebBrowser.LocationName
    For i = 0 To cboAddress.ListCount - 1
        If cboAddress.List(i) = brwWebBrowser.LocationURL Then Exit Sub
    Next
    cboAddress.AddItem brwWebBrowser.LocationURL, 0
    cboAddress.Text = brwWebBrowser.LocationURL
End Sub

Private Sub cmdBack_Click()
    On Error Resume Next
    brwWebBrowser.GoBack
End Sub

Private Sub cmdForward_Click()
    On Error Resume Next
    brwWebBrowser.GoForward
End Sub

Private Sub cmdStop_Click()
    On Error Resume Next
    brwWebBrowser.Stop
End Sub

Private Sub cmdRefresh_Click()
    On Error Resume Next
    brwWebBrowser.Refresh
End Sub

Private Sub cmdHome_Click()
    On Error Resume Next
    brwWebBrowser.GoHome
End Sub
