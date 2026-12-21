VERSION 5.00
Begin {17016CEE-E118-11D0-94B8-00A0C91110ED} WebClass1 
   ClientHeight    =   9210
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   22335
   _ExtentX        =   39396
   _ExtentY        =   16245
   MajorVersion    =   0
   MinorVersion    =   8
   StateManagementType=   1
   ASPFileName     =   ""
   DIID_WebClass   =   "{40964D0E-5540-43AE-9860-E8C4AED3A13D}"
   DIID_WebClassEvents=   "{F184B875-7463-458F-8703-81648EBD802B}"
   TypeInfoCookie  =   0
   BeginProperty WebItems {193556CD-4486-11D1-9C70-00C04FB987DF} 
      WebItemCount    =   0
   EndProperty
   NameInURL       =   "WebClass1"
End
Attribute VB_Name = "WebClass1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit

' Phase 57b oracle: requests at once on IIS's threads - each thread has its own module data (Mod1), the Application is shared
Private Sub WebClass_Start()
    Dim ms As Long, t0 As Double, n As Long
    Count = Count + 1
    If FirstId = "" Then FirstId = Request.QueryString("id")
    Application.Lock
    Application("n") = Application("n") + 1
    n = Application("n")
    Application.UnLock
    ms = Val(Request.QueryString("sleep"))
    t0 = Timer
    If ms > 0 Then Sleep ms
    Response.Write "id=" & Request.QueryString("id") & ";thread=" & App.ThreadID & ";count=" & Count & ";first=" & FirstId & ";app=" & n & ";t0=" & Format(t0, "0.000") & ";t1=" & Format(Timer, "0.000")
End Sub
