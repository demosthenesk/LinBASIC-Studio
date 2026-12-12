Attribute VB_Name = "MLog"
Option Explicit
' Phase 40 oracle: the context of COM+ as the objects of an ActiveX DLL see it
Public gN As Long

Public Sub LogLine(ByVal s As String)
    Dim f As Integer, n As Integer
    On Error GoTo busy
again:
    f = FreeFile
    Open App.Path & "\log.txt" For Append As #f
    Print #f, s
    Close #f
    Exit Sub
busy:
    n = n + 1
    If n > 200 Then Exit Sub
    Dim t As Single
    t = Timer
    Do While Timer - t < 0.02 And Timer >= t
    Loop
    Resume again
End Sub

Public Function CtxDesc() As String
    Dim c As ObjectContext, s As String
    Set c = GetObjectContext()
    If c Is Nothing Then
        CtxDesc = "ctx=Nothing"
        Exit Function
    End If
    s = "tx=" & c.IsInTransaction & " sec=" & c.IsSecurityEnabled
    s = s & " role=" & Role(c) & " count=" & c.Count & " item=" & Itm(c)
    s = s & " ctx=" & CInfo(c, 1) & " act=" & CInfo(c, 2) & " txid=" & CInfo(c, 3)
    CtxDesc = s
End Function

Private Function Role(c As ObjectContext) As String
    On Error Resume Next
    Dim b As Boolean
    b = c.IsCallerInRole("Managers")
    If Err.Number Then Role = "err " & Err.Number Else Role = CStr(b)
    Err.Clear
    b = c.IsCallerInRole("Nope")
    If Err.Number Then Role = Role & "/err " & Err.Number Else Role = Role & "/" & CStr(b)
    Err.Clear
End Function

Private Function Itm(c As ObjectContext) As String
    On Error Resume Next
    Dim v As Variant
    v = c.Item("Request")
    If Err.Number Then Itm = "err " & Err.Number Else Itm = TypeName(v)
    Err.Clear
End Function

Private Function CInfo(c As ObjectContext, ByVal k As Integer) As String
    On Error Resume Next
    Dim s As String
    Select Case k
    Case 1: s = c.ContextInfo.GetContextId
    Case 2: s = c.ContextInfo.GetActivityId
    Case 3: s = c.ContextInfo.GetTransactionId
    End Select
    If Err.Number Then CInfo = "err " & Err.Number Else CInfo = s
    Err.Clear
End Function

Public Function SecDesc() As String
    On Error Resume Next
    Dim c As ObjectContext, sp As SecurityProperty
    Set c = GetObjectContext()
    If c Is Nothing Then
        SecDesc = "ctx=Nothing"
        Exit Function
    End If
    Set sp = c.Security
    If Err.Number Then
        SecDesc = "security err " & Err.Number
        Exit Function
    End If
    Dim a As String, b As String, c2 As String, d As String
    a = SName(sp, 1): b = SName(sp, 2): c2 = SName(sp, 3): d = SName(sp, 4)
    If a = b And b = c2 And c2 = d And InStr(a, "\") > 1 And InStr(a, "\") < Len(a) Then
        SecDesc = "names: the same DOMAIN\user"
    Else
        SecDesc = "dcaller=" & a & " dcreator=" & b & " ocaller=" & c2 & " ocreator=" & d
    End If
End Function

Private Function SName(sp As SecurityProperty, ByVal k As Integer) As String
    On Error Resume Next
    Dim s As String
    Select Case k
    Case 1: s = sp.GetDirectCallerName
    Case 2: s = sp.GetDirectCreatorName
    Case 3: s = sp.GetOriginalCallerName
    Case 4: s = sp.GetOriginalCreatorName
    End Select
    If Err.Number Then SName = "err " & Err.Number Else SName = s
    Err.Clear
End Function

Public Function DoChild(ByVal progid As String, ByVal how As Integer, ByVal act As Integer) As String
    On Error GoTo bad
    Dim o As Object, s As String
    Select Case how
    Case 0: Set o = GetObjectContext.CreateInstance(progid)
    Case 1: Set o = CreateObject(progid)
    Case 2: Set o = New CHelper
    End Select
    s = o.Info
    Select Case act
    Case 1: o.Abort
    Case 2: o.Done
    Case 3: o.DisableC
    End Select
    DoChild = s
    Exit Function
bad:
    DoChild = "err " & Err.Number
End Function

Public Function SafeDesc(o As Object) As String
    On Error Resume Next
    Dim r As Object
    Set r = SafeRef(o)
    If Err.Number Then
        SafeDesc = "err " & Err.Number
        Exit Function
    End If
    SafeDesc = "same=" & (r Is o) & " type=" & TypeName(r)
End Function

Public Function SpmInc() As String
    On Error GoTo bad
    Dim m As SharedPropertyGroupManager, g As SharedPropertyGroup, p As SharedProperty
    Dim ex1 As Boolean, ex2 As Boolean
    Set m = New SharedPropertyGroupManager
    Set g = m.CreatePropertyGroup("G40", LockSetGet, Process, ex1)
    Set p = g.CreateProperty("Count", ex2)
    p.Value = p.Value + 1
    SpmInc = "g=" & ex1 & " p=" & ex2 & " v=" & p.Value & " byname=" & m.Group("G40").Property("Count").Value
    Exit Function
bad:
    SpmInc = "err " & Err.Number
End Function

Public Function Ctl() As String
    ' the interface of ObjectControl of an object from outside: Activate as a method
    On Error Resume Next
    Dim c As ObjectContext
    Set c = GetObjectContext()
    If c Is Nothing Then Ctl = "Nothing" Else Ctl = TypeName(c)
End Function

' an error handled inside a call, left in Err when the call returns (k 1: of VB, 2: of COM+, 3: of COM+ cleared)
Public Function ErrLeft(ByVal k As Integer) As String
    LeaveErr k
    ErrLeft = "returned"
End Function

Private Sub LeaveErr(ByVal k As Integer)
    On Error Resume Next
    Dim c As ObjectContext, s As String
    Select Case k
    Case 1: Err.Raise 5
    Case 2, 3
        Set c = GetObjectContext()
        If c Is Nothing Then
            Err.Raise 5
        Else
            s = c.ContextInfo.GetTransactionId
        End If
        If k = 3 Then Err.Clear
    End Select
End Sub
