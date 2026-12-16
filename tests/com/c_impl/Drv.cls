VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Drv"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Implements IReportDriver
Private m_ch As Object
Private Function IReportDriver_Count() As Long
    IReportDriver_Count = 42
End Function
Private Function IReportDriver_GetCode() As Long
    IReportDriver_GetCode = 7
End Function
Private Function IReportDriver_GetName() As String
    IReportDriver_GetName = "Report One"
End Function
Private Function IReportDriver_GetTitle() As String
    IReportDriver_GetTitle = "Sample Ltd"
End Function
Private Function IReportDriver_Init(ByVal Conn As ADODB.Connection, ByVal Target As String, ByVal Header As String, ByVal Footer As String, ByVal Preview As Boolean, ByVal Caption As String, ByVal Ext As Variant) As Boolean
    On Error Resume Next
    OutLine "Init: conn Nothing=" & (Conn Is Nothing) & " target=" & Target & " header=" & Header & " footer=" & Footer & " preview=" & Preview & " caption=" & Caption & " ext=" & TypeName(Ext) & ":" & Ext
    OutLine "Init: TypeName(conn)=" & TypeName(Conn) & " err " & Err.Number: Err.Clear
    OutLine "Init: conn.State=" & Conn.State & " err " & Err.Number: Err.Clear
    Dim rs As ADODB.Recordset
    Set rs = Conn.Execute("SELECT 1+1 AS x")
    OutLine "Init: Execute err " & Err.Number & " " & Err.Description: Err.Clear
    OutLine "Init: rs(0)=" & rs(0) & " err " & Err.Number: Err.Clear
    IReportDriver_Init = True
End Function
Private Function IReportDriver_Render(ParamArray Params() As Variant) As Boolean
    Dim i As Long, s As String
    s = "Render: n=" & (UBound(Params) - LBound(Params) + 1)
    For i = LBound(Params) To UBound(Params): s = s & " [" & Params(i) & "]": Next
    OutLine s
    IReportDriver_Render = True
End Function
Private Sub IReportDriver_Save(ByVal Item As Object)
    OutLine "Save: Nothing=" & (Item Is Nothing)
End Sub
Private Sub IReportDriver_Term()
    OutLine "Term"
End Sub
Private Property Get IReportDriver_Items() As String()
    Dim a(2) As String
    a(0) = "a": a(1) = "b": a(2) = "c"
    IReportDriver_Items = a
End Property
Private Property Set IReportDriver_Channel(ByRef Value As Object)
    OutLine "Set Channel: Nothing=" & (Value Is Nothing)
    Set m_ch = Value
End Property
Private Property Get IReportDriver_Channel() As Object
    Set IReportDriver_Channel = m_ch
End Property
Private Function IReportDriver_Pages(Optional ByVal Copies As Long = 2, Optional ByVal Mode As String = "NO") As Long
    OutLine "Pages: " & Copies & " " & Mode
    IReportDriver_Pages = Copies * 10
End Function
