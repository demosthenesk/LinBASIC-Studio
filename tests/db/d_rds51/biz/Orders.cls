VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Orders"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 51 (d_rds51): a business object of RDS - its methods called by RDS.DataSpace.CreateObject over HTTP(S)
Private mCalls As Long

Public Function Echo(ByVal s As String) As String
    mCalls = mCalls + 1
    Echo = "echo:" & s & ":" & mCalls
End Function

Public Function Sum(ByVal a As Long, ByVal b As Double) As Double
    Sum = a + b
End Function

Public Function Kinds(ByVal v As Variant) As String
    Kinds = TypeName(v) & "/" & VarType(v)
End Function

Public Function GetList(ByVal cn As String, ByVal sql As String) As Object
    Dim rs As New ADODB.Recordset
    rs.CursorLocation = adUseClient
    rs.Open sql, cn, adOpenStatic, adLockBatchOptimistic
    Set rs.ActiveConnection = Nothing
    Set GetList = rs
End Function

Public Function CountRows(ByVal rs As Object) As Long
    CountRows = rs.RecordCount
End Function

Public Function SaveRows(ByVal cn As String, ByVal rs As Object) As Long
    Dim c As New ADODB.Connection
    c.Open cn
    rs.ActiveConnection = c
    rs.UpdateBatch
    SaveRows = rs.RecordCount
    c.Close
End Function

Public Sub Twice(n As Long)
    n = n * 2
End Sub

Public Function AddTo(n As Long, ByVal k As Long) As Long
    n = n + k
    AddTo = n * 10
End Function

Public Function Fail(ByVal n As Long) As Long
    Err.Raise vbObjectError + n, "LbRds51Biz.Orders", "failure " & n
End Function

Public Function Arr() As Variant
    Arr = Array(1, "two", 3.5, Null)
End Function

Public Function Nada() As Variant
End Function

Public Function NextDay(ByVal d As Date) As Date
    NextDay = d + 1
End Function

Public Function NoRs() As Object
    Set NoRs = Nothing
End Function

Public Property Get Title() As String
    Title = "orders"
End Property
