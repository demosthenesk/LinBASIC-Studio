VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 1  'NoTransactions
END
Attribute VB_Name = "CSec"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' roles: what an object of a COM+ application with role-based security sees of its caller

Public Function Roles() As String
    Dim c As ObjectContext, s As String, r As Variant
    Set c = GetObjectContext()
    s = "sec=" & c.IsSecurityEnabled
    For Each r In Array("Managers", "Readers", "Nobody", "Nope")
        s = s & " " & r & "=" & InRole(c, CStr(r))
    Next
    Roles = s
End Function

Private Function InRole(c As ObjectContext, ByVal r As String) As String
    On Error Resume Next
    Dim b As Boolean
    b = c.IsCallerInRole(r)
    If Err.Number Then InRole = "err " & Err.Number Else InRole = CStr(b)
End Function

Public Function Names() As String
    On Error Resume Next
    Dim sp As SecurityProperty, a As String, b As String, c2 As String, d As String
    Set sp = GetObjectContext.Security
    If Err.Number Then
        Names = "Security " & ErrText()
        Exit Function
    End If
    a = SName(sp, 1): b = SName(sp, 2): c2 = SName(sp, 3): d = SName(sp, 4)
    If a = b And b = c2 And c2 = d And InStr(a, "\") > 1 And InStr(a, "\") < Len(a) Then
        Names = "the same DOMAIN\user"
    Else
        Names = "dcaller=" & a & " dcreator=" & b & " ocaller=" & c2 & " ocreator=" & d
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

' the security call context (GetSecurityCallContext)
Public Function CallCtx() As String
    On Error Resume Next
    Dim sc As SecurityCallContext, s As String, v As Variant, idn As Variant, k As Variant
    Set sc = GetSecurityCallContext()
    If Err.Number Then
        CallCtx = "GetSecurityCallContext " & ErrText()
        Exit Function
    End If
    If sc Is Nothing Then
        CallCtx = "Nothing"
        Exit Function
    End If
    s = "count=" & sc.Count & " sec=" & sc.IsSecurityEnabled
    s = s & " Managers=" & sc.IsCallerInRole("Managers") & " Nobody=" & sc.IsCallerInRole("Nobody")
    If Err.Number Then s = s & " " & ErrText()
    Err.Clear
    For Each k In Array("NumCallers", "MinAuthenticationLevel")
        v = sc.Item(k)
        If Err.Number Then s = s & " " & k & "=" & ErrText() Else s = s & " " & k & "=" & v
        Err.Clear
    Next
    Set idn = sc.Item("DirectCaller")
    If Err.Number Then
        s = s & " DirectCaller=" & ErrText()
    Else
        For Each k In Array("AccountName", "AuthenticationService", "ImpersonationLevel", "AuthenticationLevel")
            v = idn.Item(k)
            If Err.Number Then
                s = s & " " & k & "=" & ErrText()
            ElseIf k = "AccountName" Then
                If InStr(v, "\") > 1 Then s = s & " " & k & "=DOMAIN\user" Else s = s & " " & k & "=" & v
            Else
                s = s & " " & k & "=" & v
            End If
            Err.Clear
        Next
    End If
    Err.Clear
    s = s & " Callers=" & sc.Item("Callers").Count
    If Err.Number Then s = s & ErrText()
    Err.Clear
    s = s & " IsUserInRole=" & sc.IsUserInRole(sc.Item("DirectCaller").Item("AccountName"), "Managers")
    If Err.Number Then s = s & ErrText()
    Err.Clear
    CallCtx = s
End Function
