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
   ServerName      =   "srv1"
   PromptBehaviour =   0
   QueryTimeout    =   40
   LoginTimeout    =   20
   CursorDriver    =   4
   UseCustom       =   -1  'True
   DesignPersist   =   -1  'True
   RunModePersist  =   -1  'True
   TypeLibGuid     =   "{58345BEF-3F78-4175-860C-E5A6C182CF47}"
   TypeInfoGuid    =   "{76F421D0-D974-49D6-B867-DAFE2E574AC7}"
   TypeInfoCookie  =   0
   QueryCount      =   2
   BeginProperty Query1 
      MaxRows         =   10
      QueryTimeout    =   40
      Statement       =   "SELECT Au_ID, Author, YearBorn FROM Authors WHERE YearBorn > ? ORDER BY Au_ID"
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
      Statement       =   "SELECT Title, Yr FROM Titles WHERE Au_ID = ? AND Yr >= ? ORDER BY Yr"
      KeysetSize      =   5
      RowsetSize      =   100
      BindThreshold   =   2048
      StoredProcedure =   0   'False
      ParameterCount  =   2
      Name            =   "qTitles"
      BeginProperty Parameter0 
         RealName        =   "Param1"
         UserName        =   "Param1"
         Direction       =   1
         ODBCDataType    =   -10
         OLEDataType     =   8
      EndProperty
      BeginProperty Parameter1 
         RealName        =   "Param2"
         UserName        =   "Param2"
         Direction       =   2
         ODBCDataType    =   -10
         OLEDataType     =   3
      EndProperty
   EndProperty
End
Attribute VB_Name = "UserConnection1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Private Sub UserConnection_BeforeConnect(ConnectString As String, Prompt As Variant)

End Sub

Private Sub UserConnection_Connect(ByVal ErrorOccurred As Boolean)

End Sub

Private Sub UserConnection_Disconnect()

End Sub

Private Sub UserConnection_Initialize()

End Sub

Private Sub UserConnection_QueryComplete(ByVal Query As RDO.rdoQuery, ByVal ErrorOccurred As Boolean)

End Sub

Private Sub UserConnection_QueryTimeout(ByVal Query As RDO.rdoQuery, Cancel As Boolean)

End Sub

Private Sub UserConnection_Terminate()

End Sub

Private Sub UserConnection_WillExecute(ByVal Query As RDO.rdoQuery, Cancel As Boolean)

End Sub
