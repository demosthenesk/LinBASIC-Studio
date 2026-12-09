VERSION 5.00
Object = "{67397AA1-7FB1-11D0-B148-00A0C922E820}#6.0#0"; "MSADODC.OCX"
Object = "{CDE57A40-8B86-11D0-B3C6-00A0C90AEA82}#1.0#0"; "MSDATGRD.OCX"
Object = "{5E9E78A0-531B-11CF-91F6-C2863C385E30}#1.0#0"; "MSFLXGRD.OCX"
Begin VB.Form Form1 
   Caption         =   "Crosstab"
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   7200
   LinkTopic       =   "Form1"
   ScaleHeight     =   6000
   ScaleWidth      =   7200
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   300
      Left            =   6600
      Top             =   5400
   End
   Begin VB.TextBox Text1 
      DataField       =   "Region"
      DataSource      =   "Data1"
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2175
   End
   Begin MSFlexGridLib.MSFlexGrid MSFlexGrid1 
      Bindings        =   "Form1.frx":0000
      Height          =   1935
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   6855
      _ExtentX        =   12091
      _ExtentY        =   3413
      _Version        =   393216
   End
   Begin MSDataGridLib.DataGrid DataGrid1 
      Height          =   1935
      Left            =   120
      TabIndex        =   2
      Top             =   2640
      Width           =   6855
      _ExtentX        =   12091
      _ExtentY        =   3413
      _Version        =   393216
      HeadLines       =   1
      RowHeight       =   15
   End
   Begin VB.Data Data1 
      Caption         =   "Sales"
      Connect         =   "Access"
      DatabaseName    =   ""
      DefaultCursorType=   0  'DefaultCursor
      DefaultType     =   2  'UseODBC
      Exclusive       =   0   'False
      Height          =   345
      Left            =   120
      Options         =   0
      ReadOnly        =   0   'False
      RecordsetType   =   1  'Dynaset
      RecordSource    =   ""
      Top             =   4800
      Width           =   3135
   End
   Begin MSAdodcLib.Adodc Adodc1 
      Height          =   330
      Left            =   3360
      Top             =   4800
      Width           =   3015
      _ExtentX        =   5318
      _ExtentY        =   582
      ConnectMode     =   0
      CursorLocation  =   3
      IsolationLevel  =   -1
      ConnectionTimeout=   15
      CommandTimeout  =   30
      CursorType      =   3
      LockType        =   3
      CommandType     =   8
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
      Caption         =   "Adodc"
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
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private mStep As Integer

Private Function V(x As Variant) As String
    If IsNull(x) Then V = "Null" Else V = "'" & x & "'"
End Function

Private Function Flex() As String
    Dim s As String, r As Integer, c As Integer
    s = "flex " & MSFlexGrid1.Rows & "x" & MSFlexGrid1.Cols & " fixed " & MSFlexGrid1.FixedRows & "/" & MSFlexGrid1.FixedCols & ":"
    For r = 0 To MSFlexGrid1.Rows - 1
        s = s & vbCrLf & "   "
        For c = 0 To MSFlexGrid1.Cols - 1
            s = s & " [" & MSFlexGrid1.TextMatrix(r, c) & "]"
        Next
    Next
    Flex = s
End Function

Private Function Grid() As String
    Dim s As String, i As Integer
    On Error Resume Next
    s = "datagrid cols=" & DataGrid1.Columns.Count
    For i = 0 To DataGrid1.Columns.Count - 1
        s = s & " " & DataGrid1.Columns(i).Caption & "=" & DataGrid1.Columns(i).Text
    Next
    s = s & " row=" & DataGrid1.Row
    If Err.Number <> 0 Then s = s & " ! " & Err.Number & " " & Err.Description
    Grid = s
End Function

Private Function RsText(rs As Object) As String
    Dim s As String, i As Integer
    s = "fields"
    For i = 0 To rs.Fields.Count - 1
        s = s & " " & rs.Fields(i).Name & "/" & rs.Fields(i).Type
    Next
    Do While Not rs.EOF
        s = s & vbCrLf & "   "
        For i = 0 To rs.Fields.Count - 1
            s = s & " " & V(rs.Fields(i).Value)
        Next
        rs.MoveNext
    Loop
    RsText = s
End Function

Private Sub Chk(ByVal what As String)
    If Err.Number <> 0 Then WriteLog "  ! " & what & ": " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Sub Form_Load()
    Data1.DatabaseName = DbPath
    Data1.RecordSource = "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    WriteLog "form load"
    Timer1.Enabled = True
End Sub

Private Sub Data1_Error(DataErr As Integer, Response As Integer)
    WriteLog "  data1 error " & DataErr & " " & Error$(DataErr)
    Response = 0
End Sub

Private Sub Adodc1_Error(ByVal ErrorNumber As Long, Description As String, ByVal Scode As Long, ByVal Source As String, ByVal HelpFile As String, ByVal HelpContext As Long, fCancelDisplay As Boolean)
    WriteLog "  adodc error " & ErrorNumber & " " & Description & " scode=" & Scode & " src=" & Source
    fCancelDisplay = True
End Sub

Private Sub Timer1_Timer()
    Dim rs As Object, i As Integer, e As Object, db As Object
    Timer1.Enabled = False
    mStep = mStep + 1
    WriteLog "step " & mStep
    On Error Resume Next
    Select Case mStep
    Case 1
        Set rs = Data1.Recordset
        WriteLog "data1 type=" & rs.Type & " updatable=" & rs.Updatable & " text=[" & Text1.Text & "]"
        rs.MoveLast
        WriteLog "  count " & rs.RecordCount & " text=[" & Text1.Text & "]"
        rs.MoveFirst
        rs.MoveNext
        WriteLog "  next text=[" & Text1.Text & "] apple=" & V(rs!Apple)
        rs.Edit
        Chk "edit"
        Text1.Text = "X"
        WriteLog "  changed " & Text1.DataChanged
        Data1.UpdateRecord
        Chk "updaterecord"
        WriteLog "  after updaterecord text=[" & Text1.Text & "] changed=" & Text1.DataChanged & " region=" & V(rs!Region)
        Text1.Text = "Y"
        rs.MoveNext
        Chk "move changed"
        WriteLog "  moved text=[" & Text1.Text & "] changed=" & Text1.DataChanged
        rs.MovePrevious
        WriteLog "  back text=[" & Text1.Text & "]"
        WriteLog Flex()
    Case 2
        Data1.RecordSource = "qXtab"
        Data1.Refresh
        Chk "refresh qXtab"
        WriteLog "data1 qXtab fields " & Data1.Recordset.Fields.Count & " text=[" & Text1.Text & "]"
        WriteLog Flex()
        Data1.RecordSource = "TRANSFORM Sum(Nope) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
        Data1.Refresh
        Chk "refresh bad"
    Case 3
        Adodc1.ConnectionString = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & DbPath
        Adodc1.RecordSource = "TRANSFORM Avg(Qty) SELECT Product, Count(*) AS N FROM Sales GROUP BY Product PIVOT Region IN ('West', 'East')"
        Adodc1.Refresh
        Chk "adodc refresh"
        Set DataGrid1.DataSource = Adodc1
        Chk "datagrid source"
        WriteLog "adodc count=" & Adodc1.Recordset.RecordCount
        WriteLog Grid()
        Adodc1.Recordset.MoveNext
        WriteLog Grid()
        Adodc1.Recordset.Fields(2).Value = 1
        Chk "adodc assign"
        WriteLog "  value " & V(Adodc1.Recordset.Fields(2).Value) & " editmode=" & Adodc1.Recordset.EditMode
        Adodc1.Recordset.Update
        Chk "adodc update"
        WriteLog "  after update " & V(Adodc1.Recordset.Fields(2).Value) & " editmode=" & Adodc1.Recordset.EditMode
        Adodc1.Recordset.CancelUpdate
        Chk "adodc cancel"
        WriteLog "  after cancel " & V(Adodc1.Recordset.Fields(2).Value) & " editmode=" & Adodc1.Recordset.EditMode
        Adodc1.Recordset.MoveNext
        Adodc1.Recordset.MovePrevious
        WriteLog "  moved back " & V(Adodc1.Recordset.Fields(2).Value) & " editmode=" & Adodc1.Recordset.EditMode
        Chk "adodc move"
    Case 4
        deXtab.cmdXtab
        Chk "de command"
        WriteLog "de " & RsText(deXtab.rscmdXtab)
        deXtab.rscmdXtab.Close
        Chk "de close"
    Case 5
        ' the texts of the Data control's DAO (3.51) and of the program's (3.6)
        Data1.RecordSource = "Req"
        Data1.Refresh
        Chk "refresh req"
        Set rs = Data1.Recordset
        rs.AddNew
        rs!N = 1
        rs.Update
        Chk "update null"
        rs!M = ""
        rs.Update
        Chk "update zero"
        rs.CancelUpdate
        Chk "cancel"
        rs.CancelUpdate
        Chk "cancel again"
        rs.AddNew
        rs!ID = 5
        Chk "counter"
        rs!M = "y"
        rs.Update
        Chk "insert counter"
        rs.Bookmark = rs.LastModified
        WriteLog "  id " & V(rs!ID) & " count " & rs.RecordCount
        Set e = CreateObject("DAO.DBEngine.36")
        Set db = e.OpenDatabase(DbPath)
        Set rs = db.OpenRecordset("Req")
        rs.AddNew
        rs!N = 1
        rs.Update
        Chk "dao36 update null"
        rs.CancelUpdate
        rs.CancelUpdate
        Chk "dao36 cancel again"
        rs.AddNew
        rs!ID = 7
        Chk "dao36 counter"
        rs!M = "z"
        rs.Update
        Chk "dao36 insert counter"
        rs.Bookmark = rs.LastModified
        WriteLog "  dao36 id " & V(rs!ID)
        rs.Close
        db.Close
    Case 6
        Unload Me
        Exit Sub
    End Select
    Timer1.Enabled = True
End Sub

Private Sub Form_Unload(Cancel As Integer)
    WriteLog "unload"
    Unload deXtab
    End
End Sub
