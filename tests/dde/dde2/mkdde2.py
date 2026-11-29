import os
D = "/mnt/STORE/VMShared/VB-TESTS/DEV-16/dde2"
os.makedirs(D, exist_ok=True)


def W(name, text):
    open(os.path.join(D, name), 'w', newline='').write(text.replace('\n', '\r\n'))


VBP = '''Type=Exe
{forms}Startup="{form}"
ExeName32="{exe}.exe"
Name="{exe}"
Title="{title}"
CompilationType=0
OptimizationType=0
'''
W('Srv2.vbp', VBP.format(forms='Form=frmS2.frm\nForm=frmB.frm\n', form='frmS2', exe='Srv2', title='SrvTitle'))
W('Cli2.vbp', VBP.format(forms='Form=frmC2.frm\n', form='frmC2', exe='Cli2', title='Cli2'))
W('Cli3.vbp', VBP.format(forms='Form=frmC3.frm\n', form='frmC3', exe='Cli3', title='Cli3'))

LOG = '''Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\\{f}" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub W(ByVal ms As Long)
    Dim t As Single
    t = Timer
    Do While Timer - t < ms / 1000 And Timer >= t
        DoEvents
    Loop
End Sub
'''


def tb(name, left, top, text='', index=None, tab=0, w=1500):
    s = f'   Begin VB.TextBox {name}\n      Height          =   315\n'
    if index is not None:
        s += f'      Index           =   {index}\n'
    s += f'      Left            =   {left}\n      TabIndex        =   {tab}\n'
    s += f'      Text            =   "{text}"\n      Top             =   {top}\n      Width           =   {w}\n   End\n'
    return s


W('frmS2.frm', '''VERSION 5.00
Begin VB.Form frmS2
   Caption         =   "Srv2"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   LinkMode        =   1  'Source
   LinkTopic       =   "T2"
   ScaleHeight     =   2400
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   300
      Left            =   3400
      Top             =   1800
   End
   Begin VB.Timer tmrOn
      Enabled         =   0   'False
      Interval        =   600
      Left            =   2900
      Top             =   1800
   End
   Begin VB.PictureBox picData
      AutoRedraw      =   -1  'True
      Height          =   600
      Left            =   2400
      ScaleHeight     =   540
      ScaleWidth      =   540
      TabIndex        =   4
      Top             =   120
      Width           =   600
   End
''' + tb('txtData', 120, 120, 'hello', tab=0) + tb('txtArr', 120, 1080, 'a0', 0, 2) + tb('txtArr', 1700, 1080, 'a1', 1, 3) + '''   Begin VB.Label lblData
      Caption         =   "label"
      Height          =   315
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   1500
   End
End
Attribute VB_Name = "frmS2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde2, the server: items of a control array, a PictureBox, a Label; LinkOpen Cancel, LinkTopic and
' LinkMode changed at run time, LinkSend, a second form with LinkMode 0
Dim cancelNext As Boolean

''' + LOG.format(f='srv.txt') + '''
Private Sub Form_Load()
    On Error Resume Next
    picData.Line (0, 0)-(300, 300), vbBlue, BF
    picData.Picture = picData.Image
    Load frmB
    frmB.LinkMode = 1
    L "frmB mode " & Err.Number & " " & frmB.LinkMode
    Err.Clear
    LinkMode = 2
    L "mode2 " & Err.Number & " " & LinkMode
    Err.Clear
    L "load " & LinkMode & " [" & LinkTopic & "] " & App.EXEName & " " & App.Title
End Sub

Private Sub Form_LinkOpen(Cancel As Integer)
    L "linkopen " & Cancel & " " & cancelNext
    If cancelNext Then
        Cancel = True
        cancelNext = False
    End If
End Sub

Private Sub Form_LinkClose()
    L "linkclose"
End Sub

Private Sub Form_LinkError(LinkErr As Integer)
    L "linkerror " & LinkErr
End Sub

Private Sub Form_LinkExecute(CmdStr As String, Cancel As Integer)
    On Error Resume Next
    L "execute [" & CmdStr & "] " & Cancel
    Cancel = False
    Select Case CmdStr
    Case "[cancelopen]"
        cancelNext = True
    Case "[topic]"
        LinkTopic = "T3"
        L "topic " & Err.Number & " " & LinkTopic
    Case "[topicback]"
        LinkTopic = "T2"
        L "topicback " & Err.Number & " " & LinkTopic
    Case "[mode0]"
        LinkMode = 0
        L "mode0 " & Err.Number & " " & LinkMode
        tmrOn.Enabled = True
    Case "[send]"
        picData.Line (0, 0)-(500, 500), vbGreen, BF
        picData.Picture = picData.Image
        picData.LinkSend
        L "send " & Err.Number
    Case "[crlf]"
        lblData.Caption = "a" & vbCrLf & "b"
    Case "[arr]"
        txtArr(1).Text = "a1x"
    Case "[quit]"
        tmr.Enabled = True
    Case Else
        Cancel = True
    End Select
End Sub

Private Sub txtData_Change()
    L "change [" & txtData.Text & "]"
End Sub

Private Sub lblData_Change()
    L "lblchange [" & lblData.Caption & "]"
End Sub

Private Sub txtArr_Change(Index As Integer)
    L "arrchange " & Index & " [" & txtArr(Index).Text & "]"
End Sub

Private Sub picData_Change()
    L "picchange"
End Sub

Private Sub tmrOn_Timer()
    On Error Resume Next
    tmrOn.Enabled = False
    LinkMode = 1
    L "mode1 " & Err.Number & " " & LinkMode
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    Unload frmB
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    L "unload [" & txtData.Text & "]"
End Sub
''')

W('frmB.frm', '''VERSION 5.00
Begin VB.Form frmB
   Caption         =   "B"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   3000
   LinkTopic       =   "B"
   ScaleHeight     =   1000
   ScaleWidth      =   3000
''' + tb('txtB', 120, 120, 'bee') + '''End
Attribute VB_Name = "frmB"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_LinkOpen(Cancel As Integer)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\\srv.txt" For Append As #f
    Print #f, "B linkopen " & Cancel
    Close #f
End Sub
''')

W('frmC2.frm', '''VERSION 5.00
Begin VB.Form frmC2
   Caption         =   "Cli2"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   5000
   LinkMode        =   1  'Source
   LinkTopic       =   "CT"
   ScaleHeight     =   3000
   ScaleWidth      =   5000
   Begin VB.Timer tmr
      Interval        =   500
      Left            =   4400
      Top             =   2400
   End
   Begin VB.PictureBox picC
      Height          =   600
      Left            =   3400
      ScaleHeight     =   540
      ScaleWidth      =   540
      TabIndex        =   7
      Top             =   120
      Width           =   600
   End
   Begin VB.Label lblC
      Caption         =   "lbl"
      Height          =   315
      Left            =   1700
      TabIndex        =   6
      Top             =   1560
      Width           =   1500
   End
''' + tb('txtA', 120, 120, '', tab=0) + tb('txtM', 120, 600, '', tab=1) + tb('txtN', 120, 1080, '', tab=2) + \
    tb('txtX', 1700, 120, '', tab=3) + tb('txtSelf', 1700, 600, '', tab=4) + tb('txtSrc', 1700, 1080, 'self', tab=5) + '''End
Attribute VB_Name = "frmC2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde2, the client: errors without a link, names of the application (EXEName, Title, case), items of a
' control array, LinkTopic / LinkItem / LinkMode changed on a link, a Label and a PictureBox, LinkOpen Cancel
' of the server, LinkTopic and LinkMode of the server changed, a link to its own form

''' + LOG.format(f='cli.txt') + '''
Private Sub tmr_Timer()
    tmr.Enabled = False
    RunTests
    Unload Me
End Sub

Private Sub Lnk(ByVal what As String, ByVal topic As String, ByVal item As String, ByVal mode As Integer)
    On Error Resume Next
    Dim e As Long
    Err.Clear
    txtX.LinkMode = 0
    txtX.Text = ""
    txtX.LinkTopic = topic
    txtX.LinkItem = item
    txtX.LinkMode = mode
    e = Err.Number
    Err.Clear
    If mode = 2 And e = 0 Then txtX.LinkRequest
    L what & " " & e & " " & Err.Number & " [" & txtX.Text & "] " & txtX.LinkMode
    Err.Clear
End Sub

Private Sub RunTests()
    On Error Resume Next
    txtX.LinkExecute "[x]"
    L "exec0 " & Err.Number & " " & Err.Description
    Err.Clear
    txtX.LinkPoke
    L "poke0 " & Err.Number
    Err.Clear
    txtX.LinkRequest
    L "request0 " & Err.Number
    Err.Clear
    txtX.LinkMode = 4
    L "mode4 " & Err.Number & " " & txtX.LinkMode
    Err.Clear
    txtX.LinkTimeout = 0
    L "timeout0 " & Err.Number & " " & txtX.LinkTimeout
    Err.Clear
    txtX.LinkTimeout = -1
    L "timeout-1 " & Err.Number & " " & txtX.LinkTimeout
    Err.Clear
    txtX.LinkTimeout = 50
    Lnk "title", "SrvTitle|T2", "txtData", 2
    Lnk "exename", "Srv2|T2", "txtData", 2
    Lnk "case", "srvtitle|t2", "TXTDATA", 2
    Lnk "formB", "SrvTitle|B", "txtB", 2
    Lnk "arr", "SrvTitle|T2", "txtArr(1)", 1
    txtM.LinkTopic = "SrvTitle|T2"
    txtM.LinkItem = "txtArr"
    txtM.LinkMode = 2
    L "arrnoidx " & Err.Number & " [" & txtM.Text & "] " & txtM.LinkMode
    Err.Clear
    txtM.LinkMode = 0
    Err.Clear
    txtM.LinkItem = "txtData"
    txtM.LinkMode = 2
    L "manual " & Err.Number & " [" & txtM.Text & "]"
    Err.Clear
    txtM.LinkExecute "[arr]"
    W 300
    L "arrhot [" & txtX.Text & "]"
    Err.Clear
    txtX.LinkMode = 0
    txtA.LinkTopic = "SrvTitle|T2"
    txtA.LinkItem = "txtData"
    txtA.LinkMode = 1
    L "auto " & Err.Number & " [" & txtA.Text & "]"
    Err.Clear
    txtA.Text = ""
    txtA.LinkRequest
    L "autoreq " & Err.Number & " [" & txtA.Text & "]"
    Err.Clear
    txtA.LinkTopic = "SrvTitle|T2"
    L "settopic " & Err.Number & " " & txtA.LinkMode
    Err.Clear
    txtA.LinkItem = "lblData"
    L "setitem " & Err.Number & " " & txtA.LinkMode & " [" & txtA.Text & "]"
    Err.Clear
    W 300
    L "setitem2 [" & txtA.Text & "]"
    txtA.LinkMode = 2
    L "switch " & Err.Number & " " & txtA.LinkMode
    Err.Clear
    txtA.LinkMode = 0
    Err.Clear
    lblC.LinkTopic = "SrvTitle|T2"
    lblC.LinkItem = "lblData"
    lblC.LinkMode = 2
    L "lbl " & Err.Number & " [" & lblC.Caption & "]"
    Err.Clear
    lblC.LinkRequest
    L "lblreq " & Err.Number & " [" & lblC.Caption & "]"
    Err.Clear
    lblC.Caption = "lpoked"
    lblC.LinkPoke
    L "lblpoke " & Err.Number
    Err.Clear
    W 300
    picC.LinkTopic = "SrvTitle|T2"
    picC.LinkItem = "picData"
    picC.LinkMode = 1
    L "pic " & Err.Number & " " & (picC.Picture.Handle <> 0) & " " & picC.Picture.Type & " " & picC.Picture.Width
    Err.Clear
    txtN.LinkTopic = "SrvTitle|T2"
    txtN.LinkItem = "txtData"
    txtN.LinkMode = 3
    L "notify " & Err.Number & " [" & txtN.Text & "]"
    Err.Clear
    txtM.LinkExecute "[crlf]"
    lblC.LinkRequest
    L "crlf " & Err.Number & " " & Len(lblC.Caption) & " " & Asc(Mid$(lblC.Caption, 2, 1))
    Err.Clear
    txtM.LinkExecute "[nosuch]"
    L "badexec " & Err.Number
    Err.Clear
    txtM.LinkExecute "[send]"
    L "send " & Err.Number
    Err.Clear
    W 500
    L "sent " & (picC.Picture.Handle <> 0) & " " & picC.Picture.Width
    txtM.LinkExecute "[cancelopen]"
    Lnk "cancelled", "SrvTitle|T2", "txtData", 2
    txtX.LinkMode = 0
    txtM.LinkExecute "[topic]"
    W 200
    txtM.Text = ""
    txtM.LinkRequest
    L "oldconv " & Err.Number & " [" & txtM.Text & "]"
    Err.Clear
    Lnk "t2", "SrvTitle|T2", "txtData", 2
    Lnk "t3", "SrvTitle|T3", "txtData", 2
    txtX.LinkExecute "[topicback]"
    L "topicback " & Err.Number
    Err.Clear
    W 200
    txtX.LinkRequest
    L "t3after " & Err.Number & " " & txtX.LinkMode
    Err.Clear
    txtX.LinkMode = 0
    Err.Clear
    txtM.LinkMode = 0
    txtM.LinkMode = 2
    L "relink " & Err.Number
    Err.Clear
    txtM.LinkExecute "[mode0]"
    L "mode0 " & Err.Number
    Err.Clear
    W 200
    txtM.LinkRequest
    L "aftermode0 " & Err.Number & " " & txtM.LinkMode
    Err.Clear
    Lnk "newmode0", "SrvTitle|T2", "txtData", 2
    W 1200
    Lnk "restored", "SrvTitle|T2", "txtData", 2
    Lnk "baditem2", "SrvTitle|T2", "nosuch", 2
    txtX.LinkPoke
    L "badpoke " & Err.Number
    Err.Clear
    txtX.LinkRequest
    L "badreq " & Err.Number
    Err.Clear
    txtX.LinkMode = 0
    Err.Clear
    txtSelf.LinkTopic = "Cli2|CT"
    txtSelf.LinkItem = "txtSrc"
    txtSelf.LinkMode = 1
    L "self " & Err.Number & " [" & txtSelf.Text & "]"
    Err.Clear
    txtSrc.Text = "self2"
    W 300
    L "selfhot [" & txtSelf.Text & "]"
    txtSelf.LinkMode = 0
    Err.Clear
    txtM.LinkMode = 0
    txtM.LinkTopic = "SrvTitle|T2"
    txtM.LinkItem = "txtData"
    txtM.LinkMode = 2
    txtM.LinkExecute "[quit]"
    L "quit " & Err.Number
    Err.Clear
    W 1000
    L "end " & txtN.LinkMode & " " & picC.LinkMode & " " & lblC.LinkMode
End Sub

Private Sub Form_LinkOpen(Cancel As Integer)
    L "  form linkopen " & Cancel
End Sub

Private Sub Form_LinkClose()
    L "  form linkclose"
End Sub

Private Sub txtA_Change()
    L "  txtA change [" & txtA.Text & "]"
End Sub

Private Sub txtA_LinkClose()
    L "  txtA linkclose"
End Sub

Private Sub txtA_LinkError(LinkErr As Integer)
    L "  txtA linkerror " & LinkErr
End Sub

Private Sub txtM_LinkClose()
    L "  txtM linkclose"
End Sub

Private Sub txtM_LinkError(LinkErr As Integer)
    L "  txtM linkerror " & LinkErr
End Sub

Private Sub txtN_LinkNotify()
    L "  txtN linknotify [" & txtN.Text & "]"
End Sub

Private Sub txtN_LinkClose()
    L "  txtN linkclose"
End Sub

Private Sub txtX_LinkOpen(Cancel As Integer)
    L "  txtX linkopen " & Cancel
End Sub

Private Sub txtX_LinkClose()
    L "  txtX linkclose"
End Sub

Private Sub txtX_LinkError(LinkErr As Integer)
    L "  txtX linkerror " & LinkErr
End Sub

Private Sub txtX_Change()
    L "  txtX change [" & txtX.Text & "]"
End Sub

Private Sub lblC_Change()
    L "  lblC change [" & lblC.Caption & "]"
End Sub

Private Sub lblC_LinkClose()
    L "  lblC linkclose"
End Sub

Private Sub picC_Change()
    L "  picC change " & picC.Picture.Width
End Sub

Private Sub picC_LinkClose()
    L "  picC linkclose"
End Sub

Private Sub txtSelf_Change()
    L "  txtSelf change [" & txtSelf.Text & "]"
End Sub
''')

W('frmC3.frm', '''VERSION 5.00
Begin VB.Form frmC3
   Caption         =   "Cli3"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Interval        =   1500
      Left            =   3400
      Top             =   900
   End
   Begin VB.TextBox txtOk
      Height          =   315
      Left            =   120
      LinkItem        =   "txtData"
      LinkMode        =   1  'Automatic
      LinkTopic       =   "SrvTitle|T2"
      TabIndex        =   0
      Top             =   120
      Width           =   1500
   End
   Begin VB.TextBox txtBad
      Height          =   315
      Left            =   120
      LinkItem        =   "x"
      LinkMode        =   1  'Automatic
      LinkTopic       =   "NoApp|NoTopic"
      TabIndex        =   1
      Top             =   600
      Width           =   1500
   End
End
Attribute VB_Name = "frmC3"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' DEV-16/dde2, links of the .frm: one to the server, one to no application

''' + LOG.format(f='cli3.txt') + '''
Private Sub Form_Initialize()
    L "init"
End Sub

Private Sub Form_Load()
    L "load [" & txtOk.Text & "] " & txtOk.LinkMode & " [" & txtBad.Text & "] " & txtBad.LinkMode
End Sub

Private Sub Form_Activate()
    L "activate [" & txtOk.Text & "] " & txtOk.LinkMode & " " & txtBad.LinkMode
End Sub

Private Sub txtOk_LinkOpen(Cancel As Integer)
    L "  txtOk linkopen"
End Sub

Private Sub txtBad_LinkOpen(Cancel As Integer)
    L "  txtBad linkopen"
End Sub

Private Sub txtBad_LinkError(LinkErr As Integer)
    L "  txtBad linkerror " & LinkErr
End Sub

Private Sub txtOk_Change()
    L "  txtOk change [" & txtOk.Text & "]"
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    L "timer [" & txtOk.Text & "] " & txtOk.LinkMode & " " & txtBad.LinkMode
    Unload Me
End Sub
''')

W('make.bat', r'''@echo off
cd /d Z:\VB-TESTS\DEV-16\dde2
taskkill /im Srv2.exe /f >nul 2>nul
taskkill /im Cli3.exe /f >nul 2>nul
ping -n 2 127.0.0.1 > nul
del make.log srv.txt cli.txt cli3.txt run.txt Srv2.exe Cli2.exe Cli3.exe 2>nul
"C:\Program Files\Microsoft Visual Studio\VB98\VB6.EXE" /make Srv2.vbp /out make.log
start "" Srv2.exe
ping -n 3 127.0.0.1 > nul
"C:\Program Files\Microsoft Visual Studio\VB98\VB6.EXE" /make Cli2.vbp /out make.log
"C:\Program Files\Microsoft Visual Studio\VB98\VB6.EXE" /make Cli3.vbp /out make.log
echo built >> srv.txt
start "" Cli3.exe
ping -n 5 127.0.0.1 > nul
Cli2.exe
ping -n 3 127.0.0.1 > nul
echo done > run.txt
''')
print("ok")
