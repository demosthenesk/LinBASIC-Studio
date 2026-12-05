VERSION 5.00
Begin VB.Form Form1
   Caption         =   "vtable"
   ClientHeight    =   1800
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3600
   LinkTopic       =   "Form1"
   ScaleHeight     =   1800
   ScaleWidth      =   3600
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function CallWindowProc Lib "user32" Alias "CallWindowProcA" (ByVal lpPrevWndFunc As Long, ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long

Private m_seen As Long

Public Function PubF(ByVal a As Long, ByVal b As Long) As Long
    PubF = a * 100 + b
End Function

Private Sub Form_Load()
    Dim vt As Long, i As Long, fn As Long, b As Byte, sig As Byte, first As Long, n As Long, r As Long, hr As Long
    Dim y As Long, z As Boolean
    CopyMemory vt, ByVal ObjPtr(Me), 4
    i = vt + &H6F8
    Do
        CopyMemory fn, ByVal i, 4
        If fn <> 0 Then
            CopyMemory b, ByVal fn, 1
            If b = &H33 Or b = &HE9 Then Exit Do
        End If
        i = i + 4
    Loop While i < vt + &H6F8 + 64
    first = i: sig = b
    WriteLog "signature " & (sig = &H33 Or sig = &HE9) & " first at +&H" & Hex$(first - vt)
    Do
        i = i + 4
        CopyMemory fn, ByVal i, 4
        If fn = 0 Then Exit Do
        CopyMemory b, ByVal fn, 1
    Loop While b = sig
    n = (i - first) \ 4
    WriteLog "methods " & n
    CopyMemory fn, ByVal i - 4, 4                   ' ordinal 1: Last
    hr = CallWindowProc(fn, ObjPtr(Me), 20, 22, VarPtr(r))
    WriteLog "ordinal 1: hr " & hr & " result " & r
    y = 5
    CopyMemory fn, ByVal i - 8, 4                   ' ordinal 2: Second
    hr = CallWindowProc(fn, ObjPtr(Me), 7, VarPtr(y), VarPtr(z))
    WriteLog "ordinal 2: hr " & hr & " y " & y & " z " & z & " seen " & m_seen
    CopyMemory fn, ByVal first, 4                   ' the first: PubF (public)
    r = 0
    hr = CallWindowProc(fn, ObjPtr(Me), 3, 4, VarPtr(r))
    WriteLog "first: hr " & hr & " result " & r
End Sub

Private Sub Second(ByVal x As Long, ByRef y As Long, ByRef z As Boolean)
    y = y + x
    z = True
    m_seen = x
End Sub

Private Function Last(ByVal a As Long, ByVal b As Long) As Long
    Last = a + b + m_seen
End Function
