VERSION 5.00
Begin {17016CEE-E118-11D0-94B8-00A0C91110ED} WebClass2 
   ClientHeight    =   9210
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   22335
   _ExtentX        =   39396
   _ExtentY        =   16245
   MajorVersion    =   0
   MinorVersion    =   8
   StateManagementType=   2
   ASPFileName     =   ""
   DIID_WebClass   =   "{0DF054A2-4CA8-4D8C-8F3D-12D8DD28F8AE}"
   DIID_WebClassEvents=   "{584ADCA9-7F42-4787-8B71-C2E85D0FDDAD}"
   TypeInfoCookie  =   0
   BeginProperty WebItems {193556CD-4486-11D1-9C70-00C04FB987DF} 
      WebItemCount    =   1
      BeginProperty WebItem1 {FA6A55FE-458A-11D1-9C71-00C04FB987DF} 
         MajorVersion    =   0
         MinorVersion    =   8
         Name            =   "Counter"
         DISPID          =   1280
         Template        =   ""
         Token           =   "WC@"
         DIID_WebItemEvents=   "{58C28876-4870-425F-A8E6-468740F10B29}"
         ParseReplacements=   0   'False
         AppendedParams  =   ""
         HasTempTemplate =   0   'False
         UsesRelativePath=   0   'False
         OriginalTemplate=   ""
         TagPrefixInfo   =   2
         BeginProperty Events {193556D1-4486-11D1-9C70-00C04FB987DF} 
            EventCount      =   0
         EndProperty
         BeginProperty BoundTags {FA6A55FA-458A-11D1-9C71-00C04FB987DF} 
            AttribCount     =   0
         EndProperty
      EndProperty
   EndProperty
   NameInURL       =   "WebClass2"
End
Attribute VB_Name = "WebClass2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit

' Phase 57 oracle: a WebClass that keeps its instance (wcRetainInstance)
Private mCount As Long

Private Sub Log(ByVal s As String)
    On Error Resume Next
    Application.Lock
    Application("log2") = Application("log2") & s & ";"
    Application.UnLock
End Sub

Private Sub FLog(ByVal s As String)
    Dim f As Integer
    On Error Resume Next
    f = FreeFile
    Open App.Path & "\ev\ev.txt" For Append As #f
    Print #f, "2:" & s;
    Print #f, ";";
    Close #f
End Sub

Private Sub WebClass_Initialize()
    FLog "Initialize"
End Sub

Private Sub WebClass_Terminate()
    FLog "Terminate"
End Sub

Private Sub WebClass_BeginRequest()
    Log "BeginRequest"
    FLog "BeginRequest"
End Sub

Private Sub WebClass_EndRequest()
    Log "EndRequest"
    FLog "EndRequest"
End Sub

Private Sub WebClass_Start()
    Log "Start"
    Set NextItem = Counter
End Sub

Private Sub Counter_Respond()
    mCount = mCount + 1
    Log "Counter_Respond " & mCount
    Response.Write "<html><body>Count=" & mCount & " State=" & StateManagement & " URL=" & URLFor(Counter)
    If Request.QueryString("release") = "1" Then
        ReleaseInstance
        FLog "Released"
        Response.Write " released"
    End If
    If Request.QueryString("log") = "1" Then
        Response.Write " LOG:" & Application("log2")
        Application("log2") = ""
    End If
    Response.Write "</body></html>"
End Sub

Private Sub Counter_UserEvent(ByVal EventName As String)
    mCount = mCount + 10
    Log "Counter_UserEvent " & EventName
    Set NextItem = Counter
End Sub
