Attribute VB_Name = "mdD3DTest"
' Phase 58: the tests of Direct3D 11 (tests/dx/d11_*): wqweto's VBD3D11 tutorials made by mkd3d11.py run a fixed
' number of frames on a clock of their own (TimerEx: 1/60 s a frame), with keys held from the start; at frame 30 the
' back buffer (resolved when it has samples) is read back - CopyResource into a staging texture, Map - and written to
' <name>.bmp, its description and the calls' results to out.txt; frame 30 is the last one presented, then the form
' unloads. With D3T_HOLD in the environment (tests/dx/run_tests.py) the program waits first, its last picture on the
' screen, until go.txt is there (ready.txt: the picture of the window taken then, against the readback).
' On Windows (VB6, the oracle in the VM) the device is WARP; on Linux LinBASIC gives D3D_DRIVER_TYPE_WARP to the
' software rasterizer of Vulkan (lavapipe).
Option Explicit

Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)

Public Const D3T_SHOT As Long = 30
Public g_d3tClock As Long
Public g_d3tFrame As Long
Public g_d3tDone As Boolean
Public g_d3tWaitInput As Boolean        ' (d11_t07i: the clock stands until a click and the key X came)
Private m_gotKey As Boolean, m_gotMouse As Boolean, m_waitT As Single, m_waiting As Boolean
Private m_f As Integer

Public Sub D3T_Out(ByVal s As String)
    If m_f = 0 Then
        m_f = FreeFile
        Open App.Path & "\out.txt" For Output As #m_f
    End If
    Print #m_f, s
End Sub

' a MsgBox of the tutorial (an error of its own): a line of out.txt
Public Sub D3T_Msg(ByVal Prompt As String, Optional ByVal Buttons As Long, Optional ByVal Title As String)
    D3T_Out "msgbox " & Title & ": " & Replace(Prompt, vbCrLf, " / ")
End Sub

Public Sub D3T_Close()
    If m_f <> 0 Then Close #m_f: m_f = 0
End Sub

' the clock of the tutorials (their TimerEx): 1/60 s a call, from 2 s on
Public Function D3T_Time() As Double
    If Not g_d3tWaitInput Then g_d3tClock = g_d3tClock + 1
    D3T_Time = 2# + g_d3tClock / 60#
End Function

' before each Present: the picture of frame D3T_SHOT; True when the test is over
Public Function D3T_Frame(ByVal dev As ID3D11Device, ByVal ctx As ID3D11DeviceContext, ByVal sc As IDXGISwapChain, ByVal sName As String) As Boolean
    Dim f As Integer
    If g_d3tWaitInput Then              ' (waiting.txt: tests/dx/run_tests.py clicks into the window, presses X)
        If Not m_waiting Then
            m_waiting = True
            m_waitT = Timer
            f = FreeFile
            Open App.Path & "\waiting.txt" For Output As #f
            Close #f
        End If
        If (m_gotKey And m_gotMouse) Or Abs(Timer - m_waitT) > 60 Then
            If Not (m_gotKey And m_gotMouse) Then D3T_Out "no input"
            g_d3tWaitInput = False
        End If
        Exit Function
    End If
    g_d3tFrame = g_d3tFrame + 1
    If g_d3tFrame = D3T_SHOT Then
        On Error Resume Next
        D3T_Dump dev, ctx, sc, sName
        If Err.Number <> 0 Then D3T_Out "dump error " & Err.Number & " " & Err.Description
        On Error GoTo 0
    End If
    If g_d3tFrame >= D3T_SHOT Then
        D3T_Out "frames " & g_d3tFrame & " clock " & g_d3tClock
        D3T_Close
        g_d3tDone = True
        D3T_Frame = True
    End If
End Function

Public Sub D3T_Dump(ByVal dev As ID3D11Device, ByVal ctx As ID3D11DeviceContext, ByVal sc As IDXGISwapChain, ByVal sName As String)
    Dim bb As ID3D11Texture2D, bb2 As ID3D11Texture2D, d As D3D11_TEXTURE2D_DESC, rd As D3D11_TEXTURE2D_DESC
    Dim res As ID3D11Texture2D, st As ID3D11Texture2D, src As ID3D11Resource, dst As ID3D11Resource
    Dim m As D3D11_MAPPED_SUBRESOURCE, hr As Long, y As Long, x As Long, row() As Byte, bmp() As Byte
    Dim stride As Long, f As Integer, hdr(0 To 53) As Byte
    Set bb = sc.GetBuffer(0, IIDFromString(szIID_ID3D11Texture2D))
    Set bb2 = sc.GetBuffer(0, IIDFromString(szIID_ID3D11Texture2D))
    D3T_Out "typename " & TypeName(bb) & " same " & (bb Is bb2) & " " & (TypeOf bb Is ID3D11Resource)
    bb.GetDesc d
    D3T_Out "backbuffer " & d.Width & "x" & d.Height & " mips " & d.MipLevels & " array " & d.ArraySize & " format " & d.Format & _
            " samples " & d.SampleDesc.Count & " " & d.SampleDesc.Quality & " usage " & d.Usage & " bind " & d.BindFlags & _
            " cpu " & d.CPUAccessFlags & " misc " & d.MiscFlags
    Set src = bb
    If d.SampleDesc.Count > 1 Then              ' (a multisampled back buffer: resolved first)
        rd = d
        rd.SampleDesc.Count = 1: rd.SampleDesc.Quality = 0
        rd.BindFlags = 0: rd.MiscFlags = 0
        Set res = dev.CreateTexture2D(rd, ByVal 0)
        Set dst = res
        ctx.ResolveSubresource dst, 0, src, 0, d.Format
        Set src = res
    End If
    rd = d
    rd.SampleDesc.Count = 1: rd.SampleDesc.Quality = 0
    rd.Usage = D3D11_USAGE_STAGING: rd.BindFlags = 0: rd.CPUAccessFlags = D3D11_CPU_ACCESS_READ: rd.MiscFlags = 0
    Set st = dev.CreateTexture2D(rd, ByVal 0)
    Set dst = st
    ctx.CopyResource dst, src
    hr = ctx.Map(dst, 0, D3D11_MAP_READ, 0, m)
    D3T_Out "map " & Hex$(hr) & " " & (m.pData <> 0) & " pitch " & (m.RowPitch >= d.Width * 4)
    If hr < 0 Then Exit Sub
    ' a BMP of 24 bits, bottom-up
    stride = (d.Width * 3 + 3) And Not 3
    ReDim bmp(0 To stride * d.Height - 1)
    ReDim row(0 To d.Width * 4 - 1)
    For y = 0 To d.Height - 1
        CopyMemory row(0), ByVal m.pData + y * m.RowPitch, d.Width * 4
        For x = 0 To d.Width - 1
            bmp((d.Height - 1 - y) * stride + x * 3) = row(x * 4)
            bmp((d.Height - 1 - y) * stride + x * 3 + 1) = row(x * 4 + 1)
            bmp((d.Height - 1 - y) * stride + x * 3 + 2) = row(x * 4 + 2)
        Next
    Next
    ctx.Unmap dst, 0
    hdr(0) = 66: hdr(1) = 77
    PutL hdr, 2, 54 + stride * d.Height
    PutL hdr, 10, 54: PutL hdr, 14, 40: PutL hdr, 18, d.Width: PutL hdr, 22, d.Height
    hdr(26) = 1: hdr(28) = 24
    PutL hdr, 34, stride * d.Height: PutL hdr, 38, 3780: PutL hdr, 42, 3780
    f = FreeFile
    If Dir(App.Path & "\" & sName & ".bmp") <> "" Then Kill App.Path & "\" & sName & ".bmp"
    Open App.Path & "\" & sName & ".bmp" For Binary As #f
    Put #f, , hdr
    Put #f, , bmp
    Close #f
    D3T_Out "picture " & sName & ".bmp " & d.Width & "x" & d.Height
End Sub

' the input the form gets through the picture of Direct3D over its client area (d11_t07i)
Public Sub D3T_Key(ByVal sWhat As String, ByVal KeyCode As Integer, ByVal Shift As Integer)
    If KeyCode <> vbKeyX Then Exit Sub
    D3T_Out "key " & sWhat & " " & KeyCode & " " & Shift
    If sWhat = "up" Then m_gotKey = True
End Sub

Public Sub D3T_Mouse(ByVal sWhat As String, ByVal Button As Integer, ByVal Shift As Integer, ByVal X As Single, ByVal Y As Single)
    D3T_Out "mouse " & sWhat & " " & Button & " " & Shift & " " & X & " " & Y
    If sWhat = "up" Then m_gotMouse = True
End Sub

' after the last Present: run_tests.py takes the picture of the window (D3T_HOLD)
Public Sub D3T_Hold()
    Dim t As Single, f As Integer
    If Environ$("D3T_HOLD") = "" Then Exit Sub
    f = FreeFile
    Open App.Path & "\ready.txt" For Output As #f
    Close #f
    t = Timer
    Do While Dir$(App.Path & "\go.txt") = "" And Abs(Timer - t) < 30
        DoEvents
    Loop
End Sub

Private Sub PutL(b() As Byte, ByVal i As Long, ByVal v As Long)
    CopyMemory b(i), v, 4
End Sub
