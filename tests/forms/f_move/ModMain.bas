Attribute VB_Name = "ModMain"
Option Explicit
' f_move: the place of a form's window - Left / Top / Width / Height and GetWindowRect / GetClientRect for each
' BorderStyle, after Move in Form_Load, Left / Top, Move, MoveWindow, Hide / Show (VB6 oracle VB-TESTS/DEV-MODAL/vb6move)
Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Declare Function GetWindowRect Lib "user32" (ByVal hWnd As Long, r As RECT) As Long
Private Type POINTAPI
    x As Long
    y As Long
End Type
Private Declare Function GetClientRect Lib "user32" (ByVal hWnd As Long, r As RECT) As Long
Private Declare Function ClientToScreen Lib "user32" (ByVal hWnd As Long, p As POINTAPI) As Long
Private Declare Function MoveWindow Lib "user32" (ByVal hWnd As Long, ByVal x As Long, ByVal y As Long, _
    ByVal nWidth As Long, ByVal nHeight As Long, ByVal bRepaint As Long) As Long

Private Sub W(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_move.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub Pump()
    Dim t As Single
    t = Timer
    Do While Timer - t < 0.3
        DoEvents
    Loop
End Sub

Private Sub Rep(ByVal what As String, fm As Form)
    Dim r As RECT, c As RECT, p As POINTAPI
    Pump
    GetWindowRect fm.hWnd, r
    GetClientRect fm.hWnd, c
    ClientToScreen fm.hWnd, p
    W fm.Name & " " & what & ": Left " & fm.Left & " Top " & fm.Top & " Width " & fm.Width & " Height " & fm.Height & _
      " ScaleWidth " & fm.ScaleWidth & " | rect " & r.Left & "," & r.Top & "," & r.Right & "," & r.Bottom & _
      " client " & p.x & "," & p.y & " " & c.Right & "x" & c.Bottom
End Sub

Sub Main()
    Dim f As Form, r As RECT
    On Error Resume Next
    MkDir App.Path & "\expected"
    Kill App.Path & "\expected\f_move.txt"
    On Error GoTo 0
    W "twips " & Screen.TwipsPerPixelX
    ' the manual place of the .frm: ClientLeft / ClientTop are the client area's
    Load Form1
    W "Form1 loaded: Left " & Form1.Left & " Top " & Form1.Top
    Form1.Show
    Rep "shown (manual)", Form1
    Form1.Move 0, 0
    Rep "Move 0, 0", Form1
    Form1.Left = 300
    Form1.Top = 450
    Rep "Left 300 Top 450", Form1
    Form1.Move 600, 750, 5000, 3000
    Rep "Move 600, 750, 5000, 3000", Form1
    GetWindowRect Form1.hWnd, r
    MoveWindow Form1.hWnd, 100, 50, r.Right - r.Left, r.Bottom - r.Top, 1
    Rep "MoveWindow 100, 50", Form1
    Form1.Hide
    Form1.Show
    Rep "Hide, Show", Form1
    ' Me.Move 0, 0 in Form_Load, for each BorderStyle (0 none, 1 fixed single, 2 sizable, 3 fixed dialog,
    ' 4 fixed toolwindow, 5 sizable toolwindow)
    Form2.Show: Rep "Move 0, 0 in Load", Form2: Unload Form2
    Form3.Show: Rep "Move 0, 0 in Load", Form3: Unload Form3
    Form4.Show: Rep "Move 0, 0 in Load", Form4: Unload Form4
    Form5.Show: Rep "Move 0, 0 in Load", Form5: Unload Form5
    Form6.Show: Rep "Move 0, 0 in Load", Form6: Unload Form6
    Form7.Show: Rep "Move 0, 0 in Load", Form7: Unload Form7
    ' manual place, fixed toolwindow
    Form8.Show: Rep "shown (manual)", Form8: Unload Form8
    Unload Form1
End Sub
