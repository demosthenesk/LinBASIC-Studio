VERSION 5.00
Begin VB.Form frmODBCLogon 
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "ODBC Logon"
   ClientHeight    =   3075
   ClientLeft      =   45
   ClientTop       =   330
   ClientWidth     =   5475
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   3075
   ScaleWidth      =   5475
   ShowInTaskbar   =   0   'False
   StartUpPosition =   2  'CenterScreen
   Begin VB.Frame fraConnection 
      Caption         =   "Connection Values"
      Height          =   2295
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   5235
      Begin VB.Label lblDSN 
         Caption         =   "&DSN:"
         Height          =   255
         Left            =   135
         TabIndex        =   1
         Top             =   330
         Width           =   1125
      End
      Begin VB.Label lblUID 
         Caption         =   "&UID:"
         Height          =   255
         Left            =   135
         TabIndex        =   3
         Top             =   690
         Width           =   1125
      End
      Begin VB.Label lblPWD 
         Caption         =   "&Password:"
         Height          =   255
         Left            =   135
         TabIndex        =   5
         Top             =   1050
         Width           =   1125
      End
      Begin VB.Label lblDatabase 
         Caption         =   "Data&base:"
         Height          =   255
         Left            =   135
         TabIndex        =   7
         Top             =   1410
         Width           =   1125
      End
      Begin VB.Label lblServer 
         Caption         =   "&Server:"
         Height          =   255
         Left            =   135
         TabIndex        =   9
         Top             =   1770
         Width           =   1125
      End
      Begin VB.Label lblDriver 
         Caption         =   "Dri&ver:"
         Height          =   255
         Left            =   135
         TabIndex        =   11
         Top             =   2130
         Width           =   1125
      End
      Begin VB.ComboBox cboDSNList 
         Height          =   315
         Left            =   1320
         TabIndex        =   2
         Top             =   300
         Width           =   3735
         Text            =   ""
      End
      Begin VB.TextBox txtUID 
         Height          =   315
         Left            =   1320
         TabIndex        =   4
         Top             =   660
         Width           =   3735
      End
      Begin VB.TextBox txtPWD 
         Height          =   315
         Left            =   1320
         TabIndex        =   6
         Top             =   1020
         Width           =   3735
         PasswordChar    =   "*"
      End
      Begin VB.TextBox txtDatabase 
         Height          =   315
         Left            =   1320
         TabIndex        =   8
         Top             =   1380
         Width           =   3735
      End
      Begin VB.TextBox txtServer 
         Height          =   315
         Left            =   1320
         TabIndex        =   10
         Top             =   1740
         Width           =   3735
      End
      Begin VB.ComboBox cboDrivers 
         Height          =   315
         Left            =   1320
         TabIndex        =   12
         Top             =   2100
         Width           =   3735
         Text            =   ""
      End
   End
   Begin VB.CommandButton cmdConnect 
      Caption         =   "&Connect"
      Default         =   -1  'True
      Height          =   375
      Left            =   1440
      TabIndex        =   13
      Top             =   2580
      Width           =   1440
   End
   Begin VB.CommandButton cmdCancel 
      Caption         =   "&Cancel"
      Cancel          =   -1  'True
      Height          =   375
      Left            =   3120
      TabIndex        =   14
      Top             =   2580
      Width           =   1440
   End
End
Attribute VB_Name = "frmODBCLogon"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' A connection to an ODBC data source: DSN, user, password, database, server, driver. Connect builds the
' connection string and opens it with ADO (CreateObject: no reference needed).

Public ConnectString As String

Private Sub Form_Load()
    cboDSNList.AddItem "(None)"
    cboDSNList.ListIndex = 0
    cboDrivers.AddItem "SQL Server"
    cboDrivers.AddItem "Microsoft Access Driver (*.mdb)"
    cboDrivers.AddItem "SQLite3 ODBC Driver"
End Sub

Private Function BuildConnectString() As String
    Dim s As String
    If cboDSNList.ListIndex > 0 Or (Len(cboDSNList.Text) > 0 And cboDSNList.Text <> "(None)") Then
        s = "DSN=" & cboDSNList.Text & ";"
    ElseIf Len(cboDrivers.Text) > 0 Then
        s = "DRIVER={" & cboDrivers.Text & "};"
    End If
    If Len(txtServer.Text) > 0 Then s = s & "SERVER=" & txtServer.Text & ";"
    If Len(txtDatabase.Text) > 0 Then s = s & "DATABASE=" & txtDatabase.Text & ";"
    If Len(txtUID.Text) > 0 Then s = s & "UID=" & txtUID.Text & ";"
    If Len(txtPWD.Text) > 0 Then s = s & "PWD=" & txtPWD.Text & ";"
    BuildConnectString = s
End Function

Private Sub cmdConnect_Click()
    Dim cn As Object
    ConnectString = BuildConnectString()
    On Error GoTo Failed
    Set cn = CreateObject("ADODB.Connection")
    cn.Open ConnectString
    cn.Close
    Me.Hide
    Exit Sub
Failed:
    MsgBox "Can't connect: " & Err.Description, vbExclamation, "ODBC Logon"
End Sub

Private Sub cmdCancel_Click()
    ConnectString = ""
    Me.Hide
End Sub
