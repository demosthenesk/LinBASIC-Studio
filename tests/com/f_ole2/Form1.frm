VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Ole2"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   500
      Left            =   4320
      Top             =   120
   End
   Begin VB.OLE OLE1 
      Height          =   2295
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   3375
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Function G(ByVal n As String) As String
    On Error Resume Next
    G = CStr(CallByName(OLE1, n, VbGet))
    If Err.Number Then G = "E" & Err.Number
End Function

Private Function Desc() As String
    Desc = G("OLEType") & " [" & G("Class") & "] [" & Mid$(G("SourceDoc"), InStrRev(G("SourceDoc"), "\") + 1) & "] " & G("AppIsRunning") & " " & G("ObjectVerbsCount")
End Function

Private Sub Verbs()
    Dim i As Integer
    For i = 0 To OLE1.ObjectVerbsCount - 1
        Out "  verb " & i & " [" & OLE1.ObjectVerbs(i) & "] " & OLE1.ObjectVerbFlags(i)
    Next
End Sub

Private Sub OLE1_Updated(Code As Integer)
    Out "  ev Updated " & Code
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Out "end " & Desc()
    Close #1
    If Command$ <> "hold" Then Unload Me
End Sub

Private Sub Form_Load()
    Dim f As Integer, e As Long, d As String
    Open App.Path & "\out.txt" For Output As #1
    Out "Empty " & Desc() & " " & G("OLETypeAllowed") & " " & G("AutoActivate") & " " & G("DisplayType") & " " & G("SizeMode") & " " & G("UpdateOptions") & " " & G("Verb") & " " & G("Action") & " [" & G("HostName") & "] " & G("MiscFlags") & " " & G("PasteOK")
    On Error Resume Next
    OLE1.CreateEmbed App.Path & "\nosuch.bmp"
    e = Err.Number: d = Err.Description: Out "BadFile " & e & " " & d & " | " & Desc()
    Err.Clear
    OLE1.CreateEmbed App.Path & "\pic.bmp"
    e = Err.Number: d = Err.Description: Out "Embed " & e & " " & d & " | " & Desc()
    Err.Clear
    Verbs
    Out "Object " & TypeName(OLE1.object) & " " & Err.Number
    Err.Clear
    f = FreeFile
    Open App.Path & "\ole.bin" For Binary As #f
    OLE1.SaveToFile f
    Out "Saved " & Err.Number & " " & Seek(f) & " " & (LOF(f) > 1000)
    Err.Clear
    Close #f
    OLE1.Delete
    e = Err.Number: Out "Deleted " & e & " " & Desc()
    Err.Clear
    OLE1.SaveToFile 1
    Out "SaveNone " & Err.Number & " " & Err.Description
    Err.Clear
    f = FreeFile
    Open App.Path & "\ole.bin" For Binary As #f
    OLE1.ReadFromFile f
    e = Err.Number: d = Err.Description: Out "Read " & e & " " & d & " | " & Desc() & " " & Seek(f)
    Err.Clear
    Close #f
    OLE1.Close
    e = Err.Number: d = Err.Description: Out "Closed " & e & " " & d & " | " & Desc()
    Err.Clear
    OLE1.SourceDoc = App.Path & "\pic.bmp"
    OLE1.Action = 1
    e = Err.Number: d = Err.Description: Out "Action1 " & e & " " & d & " | " & Desc()
    Err.Clear
    OLE1.Delete
    OLE1.SizeMode = 2
    OLE1.CreateLink App.Path & "\pic.bmp"
    e = Err.Number: d = Err.Description: Out "Link " & e & " " & d & " | " & Desc() & " " & OLE1.SizeMode
    Err.Clear
    On Error GoTo 0
End Sub
