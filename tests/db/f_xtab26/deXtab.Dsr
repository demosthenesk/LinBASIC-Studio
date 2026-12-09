VERSION 5.00
Begin {C0E45035-5775-11D0-B388-00A0C9055D8E} deXtab 
   ClientHeight    =   5070
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   5160
   _ExtentX        =   9102
   _ExtentY        =   8943
   FolderFlags     =   7
   TypeLibGuid     =   "{6B2E1F42-26A0-4C3B-9D1E-2A6F3B7C8D26}"
   TypeInfoGuid    =   "{9E4D3C21-58B7-4A16-8F2E-1C3D5B7A9E26}"
   TypeInfoCookie  =   0
   Version         =   4
   NumConnections  =   1
   BeginProperty Connection1 
      ConnectionName  =   "Conn1"
      ConnDispId      =   1001
      SourceOfData    =   3
      ConnectionSource=   "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=C:\NoSuchFolder\xtabf.mdb"
      Expanded        =   -1  'True
      QuoteChar       =   96
      SeparatorChar   =   46
   EndProperty
   NumRecordsets   =   1
   BeginProperty Recordset1 
      CommandName     =   "cmdXtab"
      CommDispId      =   1002
      RsDispId        =   1003
      CommandText     =   "TRANSFORM Count(*) SELECT Region FROM Sales GROUP BY Region PIVOT Product IN ('Pear', 'Apple')"
      ActiveConnectionName=   "Conn1"
      CommandType     =   1
      Expanded        =   -1  'True
      IsRSReturning   =   -1  'True
      NumFields       =   0
      NumGroups       =   0
      ParamCount      =   0
      RelationCount   =   0
      AggregateCount  =   0
   EndProperty
End
Attribute VB_Name = "deXtab"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub DataEnvironment_Initialize()
    Conn1.ConnectionString = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & DbPath
End Sub
