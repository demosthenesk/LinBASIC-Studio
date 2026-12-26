VERSION 5.00
Object = "{67397AA1-7FB1-11D0-B148-00A0C922E820}#6.0#0"; "MSADODC.OCX"
Object = "{CDE57A40-8B86-11D0-B3C6-00A0C90AEA82}#1.0#0"; "MSDATGRD.OCX"
Object = "{F0D2F211-CCB0-11D0-A316-00AA00688B10}#1.0#0"; "MSDATLST.OCX"
Object = "{0ECD9B60-23AA-11D0-B351-00A0C9055D8E}#6.0#0"; "MSHFLXGD.OCX"
Begin VB.Form Form1
   Caption         =   "OLE DB Simple Provider"
   ClientHeight    =   6600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   9000
   LinkTopic       =   "Form1"
   ScaleHeight     =   6600
   ScaleWidth      =   9000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1
      Enabled         =   0   'False
      Interval        =   300
      Left            =   8400
      Top             =   120
   End
   Begin VB.TextBox Text3
      Height          =   285
      Left            =   120
      TabIndex        =   7
      Top             =   1320
      Width           =   2415
   End
   Begin MSHierarchicalFlexGridLib.MSHFlexGrid MSHFlexGrid1
      Height          =   1335
      Left            =   4560
      TabIndex        =   6
      Top             =   2280
      Width           =   4215
      _ExtentX        =   7435
      _ExtentY        =   2355
      _Version        =   393216
      _NumberOfBands  =   1
      _Band(0).Cols   =   2
   End
   Begin MSDataGridLib.DataGrid DataGrid2
      Height          =   1455
      Left            =   120
      TabIndex        =   5
      Top             =   4560
      Width           =   4215
      _ExtentX        =   7435
      _ExtentY        =   2566
      _Version        =   393216
      HeadLines       =   1
      RowHeight       =   15
   End
   Begin MSDataListLib.DataList DataList1
      Height          =   1035
      Left            =   4560
      TabIndex        =   4
      Top             =   120
      Width           =   2400
      _ExtentX        =   4233
      _ExtentY        =   1826
      _Version        =   393216
   End
   Begin MSDataGridLib.DataGrid DataGrid1
      Height          =   1935
      Left            =   120
      TabIndex        =   3
      Top             =   2280
      Width           =   4215
      _ExtentX        =   7435
      _ExtentY        =   3413
      _Version        =   393216
      HeadLines       =   1
      RowHeight       =   15
   End
   Begin VB.TextBox Text2
      DataField       =   "Born"
      DataSource      =   "Adodc1"
      Height          =   285
      Left            =   120
      TabIndex        =   1
      Top             =   540
      Width           =   2415
   End
   Begin VB.TextBox Text1
      DataField       =   "Name"
      DataSource      =   "Adodc1"
      Height          =   285
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2415
   End
   Begin MSAdodcLib.Adodc Adodc1
      Height          =   330
      Left            =   4560
      Top             =   6120
      Width           =   3015
      _ExtentX        =   5318
      _ExtentY        =   582
      ConnectMode     =   0
      CursorLocation  =   2
      IsolationLevel  =   -1
      ConnectionTimeout=   15
      CommandTimeout  =   30
      CursorType      =   1
      LockType        =   3
      CommandType     =   2
      CursorOptions   =   0
      CacheSize       =   50
      MaxRecords      =   0
      BOFAction       =   0
      EOFAction       =   0
      ConnectStringType=   1
      Appearance      =   1
      BackColor       =   -2147483643
      ForeColor       =   -2147483640
      Orientation     =   0
      Enabled         =   -1
      Connect         =   ""
      OLEDBString     =   ""
      OLEDBFile       =   ""
      DataSourceName  =   ""
      OtherAttributes =   ""
      UserName        =   ""
      Password        =   ""
      RecordSource    =   ""
      Caption         =   "Provider"
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851}
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      _Version        =   393216
   End
   Begin VB.Label Label1
      DataField       =   "ID"
      DataSource      =   "Adodc1"
      Height          =   255
      Left            =   2640
      TabIndex        =   2
      Top             =   120
      Width           =   615
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 66: bound controls over an OLE DB Simple Provider of an ActiveX DLL - an ADO Data control with
' Provider=MSDAOSP, a Recordset of MSDAOSP, the data source class itself

Private mStep As Integer
Private Ctl As Object, Src As Object
Private rs As ADODB.Recordset
Private Const CS As String = "Provider=MSDAOSP;Data Source=OspLib66.CSrc;OLE DB Services=-2"

Private Function Cur() As String
    Cur = "[" & Text1.Text & "|" & Text2.Text & "|" & Label1.Caption & "]"
End Function

Private Function Grid(g As DataGrid) As String
    Dim s As String, i As Integer
    On Error Resume Next
    s = g.Name & " cols=" & g.Columns.Count
    For i = 0 To g.Columns.Count - 1
        s = s & " " & g.Columns(i).Caption & "=" & g.Columns(i).Text
    Next
    s = s & " row=" & g.Row & " approx=" & g.ApproxCount
    If Err.Number <> 0 Then s = s & " ! " & Err.Number & " " & Err.Description
    Grid = s
End Function

Private Function Flex() As String
    Dim s As String, r As Integer, c As Integer
    On Error Resume Next
    s = "flex " & MSHFlexGrid1.Rows & "x" & MSHFlexGrid1.Cols & ":"
    For r = 0 To MSHFlexGrid1.Rows - 1
        s = s & " ["
        For c = 1 To MSHFlexGrid1.Cols - 1
            s = s & IIf(c > 1, "|", "") & MSHFlexGrid1.TextMatrix(r, c)
        Next
        s = s & "]"
    Next
    If Err.Number <> 0 Then s = s & " ! " & Err.Number & " " & Err.Description
    Flex = s
End Function

Private Function List() As String
    Dim s As String, i As Integer
    On Error Resume Next
    s = "list text=[" & DataList1.Text & "] bound=[" & DataList1.BoundText & "]"
    If Err.Number <> 0 Then s = s & " ! " & Err.Number & " " & Err.Description
    List = s
End Function

Private Sub Form_Load()
    WriteLog "form load"
    Set Ctl = CreateObject("OspLib66.CCtl")
    Ctl.Quiet = True
    Adodc1.ConnectionString = CS
    Adodc1.RecordSource = "main"
    Adodc1.Refresh
    WriteLog "refreshed " & Cur() & " rs=" & TypeName(Adodc1.Recordset) & " count=" & Adodc1.Recordset.RecordCount & " cursor=" & Adodc1.Recordset.CursorType
    Set DataGrid1.DataSource = Adodc1
    WriteLog Grid(DataGrid1)
    Set MSHFlexGrid1.DataSource = Adodc1
    WriteLog Flex()
    Set DataList1.RowSource = Adodc1
    DataList1.ListField = "Name"
    WriteLog List()
    Timer1.Enabled = True
End Sub

Private Sub Adodc1_WillMove(ByVal adReason As ADODB.EventReasonEnum, adStatus As ADODB.EventStatusEnum, ByVal pRecordset As ADODB.Recordset)
    WriteLog "  willmove " & adReason & " " & Cur() & " changed=" & Text1.DataChanged & "/" & Text2.DataChanged
End Sub

Private Sub Adodc1_MoveComplete(ByVal adReason As ADODB.EventReasonEnum, ByVal pError As ADODB.Error, adStatus As ADODB.EventStatusEnum, ByVal pRecordset As ADODB.Recordset)
    WriteLog "  movecomplete " & adReason & " " & Cur()
End Sub

Private Sub Adodc1_WillChangeRecord(ByVal adReason As ADODB.EventReasonEnum, ByVal cRecords As Long, adStatus As ADODB.EventStatusEnum, ByVal pRecordset As ADODB.Recordset)
    WriteLog "  willchangerecord " & adReason & " " & Cur()
End Sub

Private Sub Adodc1_RecordChangeComplete(ByVal adReason As ADODB.EventReasonEnum, ByVal cRecords As Long, ByVal pError As ADODB.Error, adStatus As ADODB.EventStatusEnum, ByVal pRecordset As ADODB.Recordset)
    WriteLog "  recordchangecomplete " & adReason & " " & Cur()
End Sub

Private Sub Adodc1_Error(ByVal ErrorNumber As Long, Description As String, ByVal Scode As Long, ByVal Source As String, ByVal HelpFile As String, ByVal HelpContext As Long, fCancelDisplay As Boolean)
    WriteLog "  adodc error " & ErrorNumber & " " & Description & " scode=" & Scode & " src=" & Source
    fCancelDisplay = True
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    mStep = mStep + 1
    WriteLog "step " & mStep & " " & Cur()
    On Error Resume Next
    Select Case mStep
    Case 1
        Adodc1.Recordset.MoveNext
        WriteLog "after movenext " & Cur() & " " & Grid(DataGrid1)
        WriteLog Flex()
    Case 2
        Text1.Text = "Billy"
        WriteLog "edited changed=" & Text1.DataChanged & " editmode=" & Adodc1.Recordset.EditMode
        Adodc1.Recordset.MoveNext
        WriteLog "after movenext " & Cur()
        Adodc1.Recordset.MovePrevious
        WriteLog "back " & Cur() & " osp=" & Ctl.Last.Dump
        WriteLog Grid(DataGrid1)
    Case 3
        Adodc1.Recordset.AddNew
        WriteLog "addnew " & Cur() & " editmode=" & Adodc1.Recordset.EditMode
        Text1.Text = "Dora"
        Adodc1.Recordset.Update
        WriteLog "update " & Cur() & " count=" & Adodc1.Recordset.RecordCount & " osp=" & Ctl.Last.Dump
        WriteLog Grid(DataGrid1)
    Case 4
        Adodc1.Recordset.MoveFirst
        Adodc1.Recordset.Delete
        WriteLog "deleted " & Cur()
        Adodc1.Recordset.MoveNext
        WriteLog "next " & Cur() & " osp=" & Ctl.Last.Dump
        WriteLog Grid(DataGrid1)
    Case 5
        Ctl.Last.Poke 1, 2, "Zed"
        WriteLog "poked " & Cur() & " " & Grid(DataGrid1)
        Adodc1.Recordset.MoveFirst
        WriteLog "first " & Cur() & " " & Grid(DataGrid1)
        WriteLog Flex()
        WriteLog List()
    Case 6
        Set Src = CreateObject("OspLib66.CSrc")
        DataGrid2.DataMember = "main"
        Set DataGrid2.DataSource = Src
        WriteLog "class bound " & Grid(DataGrid2)
    Case 7
        Set rs = New ADODB.Recordset
        rs.Open "main", CS, adOpenKeyset, adLockOptimistic
        Set Text3.DataSource = rs
        Text3.DataField = "Name"
        WriteLog "text3 [" & Text3.Text & "]"
        rs.MoveNext
        WriteLog "text3 moved [" & Text3.Text & "]"
        Text3.Text = "Bob"
        rs.MovePrevious
        WriteLog "text3 back [" & Text3.Text & "] osp=" & Ctl.Last.Dump
    Case 8
        Unload Me
        Exit Sub
    End Select
    If Err.Number <> 0 Then WriteLog "  ! " & Err.Number & " " & Err.Description: Err.Clear
    Timer1.Enabled = True
End Sub

Private Sub Form_Unload(Cancel As Integer)
    WriteLog "form unload " & Cur()
End Sub
