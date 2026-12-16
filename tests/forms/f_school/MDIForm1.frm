VERSION 5.00
Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0"; "mscomctl.ocx"
Begin VB.MDIForm MDIForm1 
   Caption         =   "MDIForm1"
   ClientHeight    =   3195
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4680
   Begin VB.PictureBox Picture1 
      Align           =   2  'Align Bottom
      Height          =   300
      Left            =   0
      ScaleHeight     =   240
      ScaleWidth      =   4620
      TabIndex        =   1
      Top             =   2895
      Width           =   4680
   End
   Begin MSComctlLib.Toolbar Toolbar1 
      Align           =   1  'Align Top
      Height          =   420
      Left            =   0
      TabIndex        =   0
      Top             =   0
      Width           =   4680
      _ExtentX        =   8255
      _ExtentY        =   741
      ButtonWidth     =   609
      ButtonHeight    =   582
      _Version        =   393216
   End
End
Attribute VB_Name = "MDIForm1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Private f As Integer
Private Sub P(ByVal s As String)
Dim g As Integer
g = FreeFile
Open App.Path & "\expected\f_school.txt" For Append As #g
Print #g, s
Close #g
End Sub
Private Sub MDIForm_Load()
Dim t As String
f = FreeFile
Open App.Path & "\expected\f_school.txt" For Output As #f
Close #f
On Error Resume Next
P "load vis " & Toolbar1.Visible & " " & Picture1.Visible
t = ""
Toolbar1.Visible = t
P "tb vis="""" err " & Err.Number & " " & Toolbar1.Visible
Err.Clear
Picture1.Visible = "abc"
P "pic vis=abc err " & Err.Number & " " & Picture1.Visible
Err.Clear
Picture1.Height = "x"
P "pic height=x err " & Err.Number & " " & Picture1.Height
Err.Clear
Picture1.Enabled = ""
P "pic enabled="""" err " & Err.Number & " " & Picture1.Enabled
Err.Clear
Picture1.BackColor = Null
P "pic backcolor=null err " & Err.Number & " " & Picture1.BackColor
Err.Clear
Toolbar1.Align = Val(t)
P "tb align=0 err " & Err.Number & " " & Toolbar1.Align
Err.Clear
Me.Show
P "shown vis " & Toolbar1.Visible & " " & Picture1.Visible & " align " & Toolbar1.Align
Err.Clear
Dim cn As New ADODB.Connection, rs As New ADODB.Recordset, i As Integer, s As String
Dim dbs As DAO.Database, fn As String
fn = App.Path & "\school.mdb"
If Dir(fn) <> "" Then Kill fn
Set dbs = DBEngine.Workspaces(0).CreateDatabase(fn, dbLangGeneral)
dbs.Execute "CREATE TABLE tS (ID INTEGER, LastName TEXT(30), FirstName TEXT(30), MiddleName TEXT(30), SchoolYear TEXT(10), Sex TEXT(1))"
dbs.Execute "CREATE TABLE tY (SchoolYear TEXT(10), Label TEXT(20))"
dbs.Execute "INSERT INTO tS VALUES (1, 'Smith', 'Anna', 'Beth', '2003-2004', 'F')"
dbs.Execute "INSERT INTO tS VALUES (2, 'Brown', 'Tom', 'Carl', '2003-2004', 'M')"
dbs.Execute "INSERT INTO tS VALUES (3, 'Adams', 'Joe', 'Dan', '2004-2005', 'M')"
dbs.Execute "INSERT INTO tY VALUES ('2003-2004', 'first')"
dbs.CreateQueryDef "qryS", "SELECT tS.*, [tS.LastName] & "", "" & [tS.FirstName] & "" "" & Left([tS.MiddleName],1) & ""."" AS CompleteName, [tY.Label] FROM tS LEFT JOIN tY ON tS.SchoolYear = tY.SchoolYear"
P "qdef err " & Err.Number & " " & Err.Description
Err.Clear
dbs.Close
P "db made " & Err.Number
Err.Clear
cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & fn
P "cn err " & Err.Number
rs.CursorLocation = adUseClient
rs.Open "Select qryS.* From qryS Where SchoolYear ='2003-2004' Order by Sex Desc,LastName Asc,FirstName Asc", cn, adOpenKeyset, adLockOptimistic
P "rs err " & Err.Number & " " & Err.Description
If rs.State <> 1 Then GoTo adhoc
P "rs count " & rs.RecordCount & " fields " & rs.Fields.Count
s = ""
For i = 0 To rs.Fields.Count - 1: s = s & rs.Fields(i).Name & "|": Next
P s
If rs.State = 1 Then
Do While Not rs.EOF: P rs!CompleteName & " / " & rs(7): rs.MoveNext: Loop
End If
rs.Close
adhoc:
Err.Clear
rs.Open "SELECT [tS.LastName], [tS].[FirstName] FROM tS WHERE [tS.SchoolYear] = '2003-2004' ORDER BY [tS.LastName]", cn, adOpenStatic, adLockReadOnly
P "adhoc err " & Err.Number & " " & Err.Description
If Err.Number = 0 Then P "adhoc " & rs.Fields(0).Name & " " & rs.Fields(1).Name & " " & rs.RecordCount & " " & rs(0)
rs.Close
cn.Close
Unload Me
End Sub
