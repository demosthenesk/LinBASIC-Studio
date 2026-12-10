Attribute VB_Name = "ModMain"
Option Explicit
' f_modal: Show vbModal (Discord, MR 2026-12-10; VB6 oracle VB-TESTS/DEV-MODAL)
Public Declare Function IsWindowEnabled Lib "user32" (ByVal hWnd As Long) As Long
Public Declare Function GetWindow Lib "user32" (ByVal hWnd As Long, ByVal wCmd As Long) As Long
Public Const GW_OWNER = 4

Public Sub WriteLog(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_modal.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Public Function IsLoaded(ByVal n As String) As Boolean
    Dim f As Form
    For Each f In Forms
        If f.Name = n Then IsLoaded = True
    Next
End Function

Public Function En(ByVal h As Long) As Boolean
    En = IsWindowEnabled(h) <> 0
End Function

Sub Main()
    On Error Resume Next
    MkDir App.Path & "\expected"
    Kill App.Path & "\expected\f_modal.txt"
    On Error GoTo 0
    Form1.Show
    WriteLog "1 Form1 shown"
    On Error Resume Next
    Form1.Show vbModal
    WriteLog "2 Show vbModal of a visible form: " & Err.Number & " " & Err.Description
    Err.Clear
    On Error GoTo 0
    Form2.Mode = 0
    Form2.Show vbModal, Form1
    WriteLog "8 after Form2: loaded " & IsLoaded("Form2") & ", Form1 enabled " & En(Form1.hWnd) & ", forms " & Forms.Count
    Form2.Mode = 1
    Form2.Show vbModal
    WriteLog "10 after Form2 without owner: Form1 enabled " & En(Form1.hWnd)
    Form5.Show vbModal, Form1
    WriteLog "12 after Form5.Hide: loaded " & IsLoaded("Form5") & ", visible " & Form5.Visible & ", Form1 enabled " & En(Form1.hWnd)
    Unload Form5
    Form3.Show 0, Form1
    WriteLog "13 Show 0, Form1 goes on: owner is Form1 " & (GetWindow(Form3.hWnd, GW_OWNER) = Form1.hWnd) & ", Form1 enabled " & En(Form1.hWnd) & ", Form3 enabled " & En(Form3.hWnd)
    Unload Form3
    WriteLog "14 forms " & Forms.Count
    Unload Form1
End Sub
