VERSION 5.00
Begin {FB079AE3-551B-11CF-A0BE-00AA0062BE57} UserConnection1 
   ClientHeight    =   5640
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   19095
   _ExtentX        =   33681
   _ExtentY        =   9948
   _Version        =   393216
   UserName        =   "tester"
   Attributes      =   "Database=Z:\VB-TESTS\DEV-31\uc.db"
   DriverName      =   "SQLite3 ODBC Driver"
   PromptBehaviour =   1
   QueryTimeout    =   40
   LoginTimeout    =   20
   CursorDriver    =   3
   UseCustom       =   -1  'True
   DesignPersist   =   -1  'True
   RunModePersist  =   -1  'True
   TypeLibGuid     =   "{58345BEF-3F78-4175-860C-E5A6C182CF47}"
   TypeInfoGuid    =   "{76F421D0-D974-49D6-B867-DAFE2E574AC7}"
   TypeInfoCookie  =   0
   QueryCount      =   4
   BeginProperty Query1 
      MaxRows         =   3
      QueryTimeout    =   40
      Statement       =   "SELECT Au_ID, YearBorn FROM Authors WHERE YearBorn > ? ORDER BY Au_ID"
      RowsetSize      =   50
      PrepareBeforeExecution=   -1  'True
      StoredProcedure =   0   'False
      ParameterCount  =   1
      Name            =   "qByYear"
      BeginProperty Parameter0 
         RealName        =   "Param1"
         UserName        =   "pYear"
         ODBCDataType    =   4
         OLEDataType     =   3
      EndProperty
   EndProperty
   BeginProperty Query2 
      QueryTimeout    =   40
      Statement       =   "SELECT Yr, Au_ID FROM Titles WHERE Au_ID = ? AND Yr >= ? ORDER BY Yr"
      RowsetSize      =   100
      PrepareBeforeExecution=   -1  'True
      StoredProcedure =   0   'False
      ParameterCount  =   2
      Name            =   "qTitles"
      BeginProperty Parameter0 
         RealName        =   "Param1"
         UserName        =   "Param1"
         ODBCDataType    =   -10
         OLEDataType     =   8
      EndProperty
      BeginProperty Parameter1 
         RealName        =   "Param2"
         UserName        =   "Param2"
         ODBCDataType    =   -10
         OLEDataType     =   3
      EndProperty
   EndProperty
   BeginProperty Query3 
      QueryTimeout    =   40
      Statement       =   "SELECT COUNT(*) AS N FROM Authors"
      KeysetSize      =   5
      RowsetSize      =   100
      BindThreshold   =   2048
      StoredProcedure =   0   'False
      ParameterCount  =   0
      Name            =   "qCount"
   EndProperty
   BeginProperty Query4 
      QueryTimeout    =   40
      Statement       =   "INSERT INTO Titles (Title, Au_ID, Yr) VALUES (?, ?, ?)"
      RowsetSize      =   100
      PrepareBeforeExecution=   -1  'True
      StoredProcedure =   0   'False
      ParameterCount  =   3
      Name            =   "qAdd"
      BeginProperty Parameter0 
         RealName        =   "Param1"
         UserName        =   "sTitle"
         ODBCDataType    =   12
         OLEDataType     =   8
      EndProperty
      BeginProperty Parameter1 
         RealName        =   "Param2"
         UserName        =   "nAu"
         ODBCDataType    =   4
         OLEDataType     =   3
      EndProperty
      BeginProperty Parameter2 
         RealName        =   "Param3"
         UserName        =   "nYr"
         ODBCDataType    =   4
         OLEDataType     =   3
      EndProperty
   EndProperty
End
Attribute VB_Name = "UserConnection1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Private Sub UserConnection_BeforeConnect(ConnectString As String, Prompt As Variant)
    L "ev BeforeConnect cs=[" & Cut(Mask(ConnectString)) & "] prompt=" & Prompt & " type=" & TypeName(Prompt)
    ConnectString = Replace(ConnectString, "WRONG", "")
End Sub

Private Sub UserConnection_Connect(ByVal ErrorOccurred As Boolean)
    L "ev Connect error=" & ErrorOccurred & " cs=[" & Cut(Mask(Me.Connect)) & "]"
End Sub

Private Sub UserConnection_Disconnect()
    L "ev Disconnect"
End Sub

Private Sub UserConnection_Initialize()
    L "ev Initialize name=[" & Me.Name & "]"
End Sub

Private Sub UserConnection_QueryComplete(ByVal Query As RDO.rdoQuery, ByVal ErrorOccurred As Boolean)
    L "ev QueryComplete " & Query.Name & " error=" & ErrorOccurred
End Sub

Private Sub UserConnection_QueryTimeout(ByVal Query As RDO.rdoQuery, Cancel As Boolean)
    L "ev QueryTimeout " & Query.Name
End Sub

Private Sub UserConnection_Terminate()
    L "ev Terminate"
End Sub

Private Sub UserConnection_WillExecute(ByVal Query As RDO.rdoQuery, Cancel As Boolean)
    Dim s As String, i As Integer
    On Error Resume Next
    For i = 0 To Query.rdoParameters.Count - 1
        s = s & " " & Query.rdoParameters(i).Value
        If Err.Number Then s = s & "!" & Err.Number: Err.Clear
    Next
    L "ev WillExecute " & Query.Name & " cancel=" & Cancel & " sql=[" & Query.SQL & "] params:" & s
    If gCancel Then Cancel = True
End Sub

Public Function Hello(ByVal s As String) As String
    Hello = "hello " & s & " from " & Me.Name
End Function
