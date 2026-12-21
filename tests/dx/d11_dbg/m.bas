Attribute VB_Name = "M"
' Phase 58b: the debug layer of Direct3D 11 as Windows 7 without the SDK has it (VB6 oracle: VB-TESTS/DEV-58b/dbg) -
' D3D11CreateDevice with D3D11_CREATE_DEVICE_DEBUG and the other flags for each driver type, ID3D11Debug and
' ID3D11InfoQueue of a device, DXGIGetDebugInterface1 and the other entries Windows 7's DLLs have not
Option Explicit

Private Declare Function DXGIGetDebugInterface1 Lib "dxgi" (ByVal Flags As Long, riid As Any, pDebug As Long) As Long
Private Declare Function DXGIGetDebugInterface Lib "dxgidebug" (riid As Any, pDebug As Long) As Long
Private Declare Function CreateDXGIFactory2 Lib "dxgi" (ByVal Flags As Long, riid As Any, ppFactory As Long) As Long
Private Declare Function D3D11On12CreateDevice Lib "d3d11" (ByVal pDevice As Long, ByVal Flags As Long, _
    ByVal pFeatureLevels As Long, ByVal FeatureLevels As Long, ByVal ppCommandQueues As Long, ByVal NumQueues As Long, _
    ByVal NodeMask As Long, ppDevice As Long, ppImmediateContext As Long, pChosenFeatureLevel As Long) As Long
Private Declare Function D3D11CreateDeviceAndSwapChain Lib "d3d11" (ByVal pAdapter As Long, ByVal DriverType As Long, _
    ByVal Software As Long, ByVal Flags As Long, ByVal pFeatureLevels As Long, ByVal FeatureLevels As Long, _
    ByVal SDKVersion As Long, ByVal pSwapChainDesc As Long, ByVal ppSwapChain As Long, ppDevice As ID3D11Device, _
    pFeatureLevel As Long, ppImmediateContext As ID3D11DeviceContext) As Long

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Sub TryCreate(ByVal lType As Long, ByVal lFlags As Long)
    Dim dev As ID3D11Device, ctx As ID3D11DeviceContext, fl As Long, hr As Long, lv(0 To 1) As Long
    lv(0) = D3D_FEATURE_LEVEL_11_0: lv(1) = D3D_FEATURE_LEVEL_10_0
    fl = -1
    hr = D3D11CreateDevice(Nothing, lType, 0, lFlags, lv(0), 2, D3D11_SDK_VERSION, dev, fl, ctx)
    Out "create type " & lType & " flags " & Hex$(lFlags) & ": " & Hex$(hr) & " device " & (Not dev Is Nothing) & _
        " context " & (Not ctx Is Nothing) & " level " & Hex$(fl)
    If dev Is Nothing Then Exit Sub
    Out "  flags " & Hex$(dev.GetCreationFlags()) & " level " & Hex$(dev.GetFeatureLevel())
    Dim dbg As ID3D11Debug, iq As ID3D11InfoQueue
    Out "  typeof debug " & (TypeOf dev Is ID3D11Debug) & " infoqueue " & (TypeOf dev Is ID3D11InfoQueue) & _
        " context infoqueue " & (TypeOf ctx Is ID3D11InfoQueue)
    On Error Resume Next
    Set dbg = dev
    Out "  set debug " & Err.Number & " " & Err.Description & " " & (dbg Is Nothing)
    Err.Clear
    Set iq = dev
    Out "  set infoqueue " & Err.Number & " " & Err.Description & " " & (iq Is Nothing)
    Err.Clear
    On Error GoTo 0
End Sub

Private Sub TryEntry(ByVal sWhat As String)
    Dim hr As Long, p As Long, g(0 To 3) As Long
    On Error Resume Next
    p = 7
    Select Case sWhat
    Case "DXGIGetDebugInterface1": hr = DXGIGetDebugInterface1(0, g(0), p)
    Case "DXGIGetDebugInterface": hr = DXGIGetDebugInterface(g(0), p)
    Case "CreateDXGIFactory2": hr = CreateDXGIFactory2(0, g(0), p)
    Case "D3D11On12CreateDevice": hr = D3D11On12CreateDevice(0, 0, 0, 0, 0, 0, 0, p, p, p)
    End Select
    Out sWhat & ": error " & Err.Number & " " & Err.Description & " hr " & Hex$(hr) & " " & p
    On Error GoTo 0
End Sub

Sub Main()
    Dim t As Variant, f As Variant, hr As Long, dev As ID3D11Device, ctx As ID3D11DeviceContext, fl As Long
    Open App.Path & "\out.txt" For Output As #1
    ' (not D3D_DRIVER_TYPE_HARDWARE: the VMs have no Direct3D 11 of their own - 887A0004 there)
    For Each t In Array(5, 2, 3, 4, 0)
        For Each f In Array(0, 2, &H22, &H21, &H40, &H42, &H800, &H802)
            TryCreate CLng(t), CLng(f)
        Next
    Next
    ' (AndSwapChain without a swap chain)
    fl = -1
    hr = D3D11CreateDeviceAndSwapChain(0, 5, 0, 2, 0, 0, 7, 0, 0, dev, fl, ctx)
    Out "andswapchain debug: " & Hex$(hr) & " " & (Not dev Is Nothing) & " " & Hex$(fl)
    fl = -1
    hr = D3D11CreateDeviceAndSwapChain(0, 5, 0, 0, 0, 0, 7, 0, 0, dev, fl, ctx)
    Out "andswapchain: " & Hex$(hr) & " " & (Not dev Is Nothing) & " " & Hex$(fl)
    Set dev = Nothing: Set ctx = Nothing
    TryEntry "DXGIGetDebugInterface1"
    TryEntry "DXGIGetDebugInterface"
    TryEntry "CreateDXGIFactory2"
    TryEntry "D3D11On12CreateDevice"
    Close #1
End Sub
