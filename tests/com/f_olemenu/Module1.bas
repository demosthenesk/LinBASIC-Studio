Attribute VB_Name = "Module1"
Option Explicit
' Phase 62b oracle: the menus of the form while Word 2000 is in place in an OLE container (NegotiateMenus of the form,
' NegotiatePosition of its top menus), the form's menu commands while merged, the keys of the in-place object.
' Command$: "<scenario> [seconds]"; scenarios: merge (Form1: NegotiatePosition 1 2 3 0 + a hidden one), merge0 (Form2:
' all 0), nonego (Form3: NegotiateMenus False), nonego0 (Form4: no menus, NegotiateMenus False), keys (Form1; the host
' types Ctrl+A, Ctrl+B, Ctrl+F1 while Word is in place)
Public Declare Function GetMenu Lib "user32" (ByVal hwnd As Long) As Long
Public Declare Function GetMenuItemCount Lib "user32" (ByVal hMenu As Long) As Long
Public Declare Function GetSubMenu Lib "user32" (ByVal hMenu As Long, ByVal nPos As Long) As Long
Public Declare Function GetMenuString Lib "user32" Alias "GetMenuStringA" (ByVal hMenu As Long, ByVal wIDItem As Long, ByVal lpString As String, ByVal nMaxCount As Long, ByVal wFlag As Long) As Long
Public Declare Function GetMenuItemID Lib "user32" (ByVal hMenu As Long, ByVal nPos As Long) As Long
Public Declare Function GetMenuState Lib "user32" (ByVal hMenu As Long, ByVal wID As Long, ByVal wFlags As Long) As Long
Public Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Public Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Const MF_BYPOSITION = &H400
Private Const WM_COMMAND = &H111
Private Const WM_INITMENUPOPUP = &H117

Public mScen As String, mLeft As Integer, mOpen As Boolean

Public Sub Out(ByVal s As String)
    If mOpen Then Print #1, s
End Sub

Private Function MText(ByVal h As Long, ByVal i As Long) As String
    Dim b As String, n As Long
    b = String$(128, 0)
    n = GetMenuString(h, i, b, 127, MF_BYPOSITION)
    MText = Replace(Left$(b, n), vbTab, "<TAB>")
End Function

' the menu bar of the form: each top menu, its number of items and its first three items (text and state)
Public Sub DumpMenu(f As Form, ByVal label As String)
    Dim h As Long, n As Long, i As Long, j As Long, s As Long, k As Long, t As String
    h = GetMenu(f.hwnd)
    If h = 0 Then Out "menu " & label & ": none": Exit Sub
    n = GetMenuItemCount(h)
    t = "menu " & label & ": " & n
    For i = 0 To n - 1
        s = GetSubMenu(h, i)
        t = t & " [" & MText(h, i) & "]"
        If s Then
            k = GetMenuItemCount(s)
            t = t & k & "{"
            For j = 0 To k - 1
                If j = 3 Then t = t & "...": Exit For
                t = t & MText(s, j) & "/" & (GetMenuState(s, j, MF_BYPOSITION) And &H80B) & IIf(j < k - 1, "|", "")
            Next
            t = t & "}"
        End If
    Next
    Out t
End Sub

' a command of the merged menu bar by the text of its item: WM_COMMAND to the form, as the click on it
Public Sub PostCmd(f As Form, ByVal txt As String)
    Dim h As Long, n As Long, i As Long, j As Long, s As Long
    h = GetMenu(f.hwnd)
    If h = 0 Then Out "post " & txt & ": no menu": Exit Sub
    n = GetMenuItemCount(h)
    For i = 0 To n - 1
        s = GetSubMenu(h, i)
        If s Then
            For j = 0 To GetMenuItemCount(s) - 1
                If MText(s, j) Like txt & "*" Then
                    PostMessage f.hwnd, WM_COMMAND, GetMenuItemID(s, j), 0
                    Out "post " & txt & ": posted"
                    Exit Sub
                End If
            Next
        End If
    Next
    Out "post " & txt & ": not found"
End Sub

' WM_INITMENUPOPUP of the first top menu of that text, as when it opens
Public Sub PopCmd(f As Form, ByVal txt As String)
    Dim h As Long, i As Long
    h = GetMenu(f.hwnd)
    For i = 0 To GetMenuItemCount(h) - 1
        If MText(h, i) = txt Then
            SendMessage f.hwnd, WM_INITMENUPOPUP, GetSubMenu(h, i), i
            Out "popup " & txt & ": sent"
            Exit Sub
        End If
    Next
    Out "popup " & txt & ": not found"
End Sub

Private Sub Rep(f As Form, ByVal what As String)
    Out what & " " & Err.Number & " " & Err.Description & " | " & f.Controls("OLE1").OLEType & " " & f.Controls("OLE1").AppIsRunning
    Err.Clear
End Sub

Public Sub Start(f As Form)
    Dim a() As String
    a = Split(Command$ & " ", " ")
    mScen = a(0): mLeft = Val(a(1)): If mLeft <= 0 Then mLeft = 8
    Open App.Path & "\out-" & mScen & ".txt" For Output As #1
    mOpen = True
    Out "scenario " & mScen & " " & f.Name
    f.Show
    DoEvents
    DumpMenu f, "before"
    Out "scaleheight " & f.ScaleHeight
    On Error Resume Next
    f.Controls("OLE1").CreateEmbed App.Path & "\doc.doc"
    Rep f, "embed"
    f.Controls("OLE1").DoVerb vbOLEShow
    Rep f, "show"
    On Error GoTo 0
    f.Controls("Timer1").Enabled = True
End Sub

Public Sub Tick(f As Form)
    Dim o As Object
    mLeft = mLeft - 1
    On Error Resume Next
    If mScen = "keys" Then
        If mLeft = 2 Then
            Set o = f.Controls("OLE1").object
            Out "text [" & Replace(o.Content.Text, vbCr, "|") & "] bold " & o.Content.Bold & " " & Err.Number
            Err.Clear
            DumpMenu f, "keys"
        End If
    Else
        If mLeft = 6 Then
            DumpMenu f, "active"
            Out "scaleheight " & f.ScaleHeight
            If mScen = "merge" Then PostCmd f, "&Options": PostCmd f, "&New": PopCmd f, "&Tools": DumpMenu f, "active2"
            If mScen = "merge0" Then PostCmd f, "&Zoom"
        End If
        If mLeft = 5 And mScen = "merge" Then DumpMenu f, "active3"
        If mLeft = 4 Then f.Controls("Text1").SetFocus: Out "focus text1"
        If mLeft = 3 Then DumpMenu f, "after": Out "scaleheight " & f.ScaleHeight
    End If
    If mLeft > 0 Then Exit Sub
    f.Controls("Timer1").Enabled = False
    f.Controls("OLE1").Close
    Out "end " & Err.Number
    mOpen = False
    Close #1
    Unload f
End Sub

Sub Main()
    Select Case Split(Command$ & " ", " ")(0)
    Case "merge0": Load Form2: Start Form2
    Case "nonego": Load Form3: Start Form3
    Case "nonego0": Load Form4: Start Form4
    Case Else: Load Form1: Start Form1
    End Select
End Sub
