Attribute VB_Name = "M1"
Option Explicit
' c_case: the names a late-bound call gives to IDispatch::GetIDsOfNames, as VB6 gives them (Win7-32,
' VB-TESTS/DEV-COM438/c_case): VB6 keeps one spelling of a name for the whole project. The object is
' LbDispErr.Probe (..\c_hrerr\probe): each member returns the name it was called by.
Public f As Integer
Public o As Object
Public Type TRec
    EtaSeven As Long
End Type

Public Sub Out(ByVal s As String)
    Print #f, s
End Sub

Sub Main()
    Dim c As New C1, x As Variant
    Dim rhoOne As Long
    ' ChiComment
    x = Mid$("abc", 2)
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Set o = CreateObject("LbDispErr.Probe")
    o.ResetLog
    Out "a1 m1 " & o.AlphaOne
    Out "a2 m1 " & o.betaTwo
    Out "a4 m1 first " & o.Delta4
    Out "a4 m1 second " & o.DELTA4
    Out "a5 m1 " & o.epsilon5
    Out "a6 m1 " & o.zetasix
    Out "a8 m1 " & o.Theta8
    Out "a9 m1 " & o.IOTANINE
    Out "a10 m1 " & o.kappa10
    Out "a11 m1 " & o.lambda11
    Out "a12 m1 " & o.MU12
    Out "a14 m1 " & o.xiFourteen
    Dim gammaThree As Long
    gammaThree = 1
    Out "b left " & o.left
    Out "b LEN " & o.LEN
    Out "b text " & o.text
    Out "b CAPTION " & o.CAPTION
    Out "b name " & o.name
    Out "b ITEM " & o.ITEM
    Out "b count " & o.count
    Out "b VALUE " & o.VALUE
    Out "b hwnd " & o.hwnd
    Out "b TAG " & o.TAG
    Out "b fullname " & o.fullname
    Out "b length " & o.length
    Out "b PATH " & o.PATH
    Out "b visible " & o.visible
    Out "b SHOW " & o.SHOW
    Out "r rho m1 " & o.rhoone
    Out "r number " & o.NUMBER
    Out "r description " & o.description
    Out "r psiform " & o.PsiForm
    Out "r label1 " & o.label1
    Out "r clientheight " & o.clientheight
    Out "r chicomment " & o.chicomment
    Out "r phistring " & o.phistring & " PhiString"
    Out "r omegaparam " & o.omegaparam
    Out "r zlabel " & o.zlabel
    Out "r ping " & o.PING
    Out "r arg9 " & o.arg9
    Out "r trec " & o.trec
    Out "r ekappa " & o.ekappa
    Out "r m2 " & o.m2
    Out "r casenames " & o.casenames
    Out "r form1 " & o.FORM1
    With o
        Out "r with " & .wWith
    End With
    Part2
    c.Part3
    Out "bang " & o!sigmaBang
    Out "cbn " & CallByName(o, "tauCbn", VbGet)
    o.upsilonLet = 1
    Out "let ok"
    Out "a14 m1 last " & o.XIFOURTEEN
    Out "log " & Distinct(o.NameLog)
    Close #f
End Sub

' the names of the log once each, in the order they came (VB6 asks GetIDsOfNames at each call, LinBASIC once for
' each name of an object: it keeps the DISPID)
Private Function Distinct(ByVal s As String) As String
    Dim parts() As String, k As Long, r As String
    parts = Split(s, ",")
    r = ","
    For k = 0 To UBound(parts)
        If InStr(r, "," & parts(k) & ",") = 0 Then r = r & parts(k) & ","
    Next
    Distinct = r
End Function
