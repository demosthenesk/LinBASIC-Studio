VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   6924
   ClientLeft      =   108
   ClientTop       =   456
   ClientWidth     =   9924
   LinkTopic       =   "Form1"
   ScaleHeight     =   6924
   ScaleWidth      =   9924
   StartUpPosition =   1  'CenterOwner
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
DefObj A-Z
Private Const MODULE_NAME As String = "Form1"

#Const DebugBuild = False

'=========================================================================
' API
'=========================================================================

Private Const ERROR_FILE_NOT_FOUND                      As Long = 2
Private Const LNG_FACILITY_WIN32                        As Long = &H80070000

Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function lstrlen Lib "kernel32" Alias "lstrlenA" (ByVal lpString As Long) As Long
Private Declare Function GetClientRect Lib "user32" (ByVal hWnd As Long, lpRect As D3D11_RECT) As Long
Private Declare Function QueryPerformanceCounter Lib "kernel32" (lpPerformanceCount As Currency) As Long
Private Declare Function QueryPerformanceFrequency Lib "kernel32" (lpFrequency As Currency) As Long

'=========================================================================
' Enums
'=========================================================================

Private Enum UcsGameActionEnum
    GameActionMoveCamFwd
    GameActionMoveCamBack
    GameActionMoveCamLeft
    GameActionMoveCamRight
    GameActionTurnCamLeft
    GameActionTurnCamRight
    GameActionLookUp
    GameActionLookDown
    GameActionRaiseCam
    GameActionLowerCam
    GameActionCount
End Enum

'=========================================================================
' Constants and member variables
'=========================================================================

Private Const sizeof_Single         As Long = 4
Private Const sizeof_Integer        As Long = 2

Private m_d3d11Device           As ID3D11Device1
Private m_d3d11DeviceContext    As ID3D11DeviceContext1
Private m_d3d11SwapChain        As IDXGISwapChain1
Private m_d3d11FrameBufferView  As ID3D11RenderTargetView
Private m_depthBufferView       As ID3D11DepthStencilView
Private m_lightVertexShader     As ID3D11VertexShader
Private m_lightPixelShader      As ID3D11PixelShader
Private m_lightInputLayout      As ID3D11InputLayout
Private m_blinnPhongVertexShader As ID3D11VertexShader
Private m_blinnPhongPixelShader As ID3D11PixelShader
Private m_blinnPhongInputLayout As ID3D11InputLayout
Private m_cubeVertexBuffer      As ID3D11Buffer
Private m_cubeIndexBuffer       As ID3D11Buffer
'Private m_cubeNumVerts          As Long
Private m_cubeNumIndices        As Long
Private m_stride                As Long
Private m_offset                As Long
Private m_samplerState          As ID3D11SamplerState
Private m_textureView           As ID3D11ShaderResourceView
Private m_lightVSConstantBuffer As ID3D11Buffer
Private m_blinnPhongVSConstantBuffer As ID3D11Buffer
Private m_blinnPhongPSConstantBuffer As ID3D11Buffer
Private m_rasterizerState       As ID3D11RasterizerState
Private m_depthStencilState     As ID3D11DepthStencilState
Private m_perspectiveMat        As XMMATRIX
Private m_cameraPos             As XMFLOAT3
Private m_cameraFwd             As XMFLOAT3
Private m_cameraPitch           As Single
Private m_cameraYaw             As Single
Private m_currentTimeInSeconds  As Double
Private m_isRunning             As Boolean
Private m_windowDidResize       As Boolean
Private m_keyIsDown(0 To GameActionCount - 1) As Boolean

Private Type UcsBufferType
    Data()              As Byte
End Type

Private Type UcsLightVSConstants
    modelViewProj       As XMMATRIX
    color               As XMFLOAT4
End Type
Private Const sizeof_UcsLightVSConstants = (16 + 4) * sizeof_Single

Private Type UcsBlinnPhongVSConstants
    modelViewProj       As XMMATRIX
    modelView           As XMMATRIX
    normalMatrix        As XMFLOAT3X3
End Type
Private Const sizeof_UcsBlinnPhongVSConstants = (16 + 16 + 9) * sizeof_Single

Private Type UcsDirectionalLight
    dirEye              As XMFLOAT4
    color               As XMFLOAT4
End Type

Private Type UcsPointLight
    posEye              As XMFLOAT4
    color               As XMFLOAT4
End Type

Private Type UcsBlinnPhongPSConstants
    dirLight            As UcsDirectionalLight
    pointLights(0 To 1) As UcsPointLight
End Type
Private Const sizeof_UcsBlinnPhongPSConstants = (8 + 16) * sizeof_Single

'=========================================================================
' Error handling
'=========================================================================

Private Sub RaiseError(sFunction As String)
    Err.Raise Err.Number, Err.Source & vbCrLf & MODULE_NAME & "." & sFunction & "(" & Erl & ")", Err.Description
End Sub

Private Sub ShowError(sFunction As String)
    D3T_Out "error " & Err.Number & " in " & sFunction & "(" & Erl & "): " & Err.Description & " [" & Replace(Err.Source, vbCrLf, " < ") & "]"
    D3T_Close
    g_d3tDone = True
    Unload Me
End Sub

'=========================================================================
' Methods
'=========================================================================

Private Sub pvHandleKey(KeyCode As Integer, Shift As Integer, ByVal bDown As Boolean)
    Const FUNC_NAME     As String = "pvHandleKey"
    
    On Error GoTo EH
    #If Shift Then
    #End If
    Select Case KeyCode
    Case vbKeyEscape
        m_isRunning = False
    Case vbKeyW
        m_keyIsDown(GameActionMoveCamFwd) = bDown
    Case vbKeyA
        m_keyIsDown(GameActionMoveCamLeft) = bDown
    Case vbKeyS
        m_keyIsDown(GameActionMoveCamBack) = bDown
    Case vbKeyD
        m_keyIsDown(GameActionMoveCamRight) = bDown
    Case vbKeyE
        m_keyIsDown(GameActionRaiseCam) = bDown
    Case vbKeyQ
        m_keyIsDown(GameActionLowerCam) = bDown
    Case vbKeyUp
        m_keyIsDown(GameActionLookUp) = bDown
    Case vbKeyLeft
        m_keyIsDown(GameActionTurnCamLeft) = bDown
    Case vbKeyDown
        m_keyIsDown(GameActionLookDown) = bDown
    Case vbKeyRight
        m_keyIsDown(GameActionTurnCamRight) = bDown
    End Select
    Exit Sub
EH:
    RaiseError FUNC_NAME
End Sub

Private Sub pvCreateD3D11RenderTargets( _
            d3d11Device As ID3D11Device1, _
            swapChain As IDXGISwapChain1, _
            d3d11FrameBufferView As ID3D11RenderTargetView, _
            depthBufferView As ID3D11DepthStencilView)
    Const FUNC_NAME     As String = "pvCreateD3D11RenderTargets"
    
    On Error GoTo EH
    Dim d3d11FrameBuffer As ID3D11Texture2D
    Dim depthBufferDesc As D3D11_TEXTURE2D_DESC
    Dim depthBuffer     As ID3D11Texture2D
    
    Set d3d11FrameBuffer = swapChain.GetBuffer(0, IIDFromString(szIID_ID3D11Texture2D))
    Set d3d11FrameBufferView = m_d3d11Device.CreateRenderTargetView(d3d11FrameBuffer, ByVal 0)
    d3d11FrameBuffer.GetDesc depthBufferDesc
    Set d3d11FrameBuffer = Nothing

    depthBufferDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT
    depthBufferDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL
    Set depthBuffer = d3d11Device.CreateTexture2D(depthBufferDesc, ByVal 0)
    Set depthBufferView = d3d11Device.CreateDepthStencilView(depthBuffer, ByVal 0)
    Exit Sub
EH:
    RaiseError FUNC_NAME
End Sub

Private Sub pvMainLoop()
    Const FUNC_NAME     As String = "pvMainLoop"
    Dim hResult         As VBHRESULT
    Dim lIdx            As Long
    
10 On Error GoTo EH
    '--- Create D3D11 Device and Context
    Dim featureLevels() As Long
    Dim creationFlags   As Long
20 pvArrayLong featureLevels, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
30 creationFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT
    #If DebugBuild Then
40 creationFlags = creationFlags Or D3D11_CREATE_DEVICE_DEBUG
    #End If
RetryCreateDevice:
50 hResult = D3D11CreateDevice(Nothing, D3D_DRIVER_TYPE_WARP, 0, creationFlags, _
                                featureLevels(0), UBound(featureLevels) + 1, D3D11_SDK_VERSION, _
                                m_d3d11Device, 0, m_d3d11DeviceContext)
60 If hResult = DXGI_ERROR_SDK_COMPONENT_MISSING And (creationFlags And D3D11_CREATE_DEVICE_DEBUG) <> 0 Then
70 creationFlags = creationFlags And Not D3D11_CREATE_DEVICE_DEBUG
80 GoTo RetryCreateDevice
    End If
90 If hResult < 0 Then
100 Err.Raise hResult, "D3D11CreateDevice"
    End If
    
#If DebugBuild And False Then
    '--- Set up debug layer to break on D3D11 errors
    Dim d3dDebug        As ID3D11Debug
    Dim d3dInfoQueue    As ID3D11InfoQueue
110 Set d3dDebug = m_d3d11Device
120 If Not d3dDebug Is Nothing Then
130 Set d3dInfoQueue = d3dDebug
140 d3dInfoQueue.SetBreakOnSeverity D3D11_MESSAGE_SEVERITY_CORRUPTION, 1
150 d3dInfoQueue.SetBreakOnSeverity D3D11_MESSAGE_SEVERITY_ERROR, 1
160 Set d3dInfoQueue = Nothing
    End If
170 Set d3dDebug = Nothing
#End If

    '--- Create Swap Chain
    Dim dxgiFactory     As IDXGIFactory2
    Dim dxgiDevice      As IDXGIDevice1
    Dim dxgiAdapter     As IDXGIAdapter
    Dim adapterDesc     As DXGI_ADAPTER_DESC
    Dim d3d11SwapChainDesc As DXGI_SWAP_CHAIN_DESC1
180 Set dxgiDevice = m_d3d11Device
190 Set dxgiAdapter = dxgiDevice.GetAdapter()
200 Set dxgiDevice = Nothing
210 dxgiAdapter.GetDesc adapterDesc
220 Debug.Print "Graphics Device: " & Replace(adapterDesc.Description, vbNullChar, vbNullString)
230 Set dxgiFactory = dxgiAdapter.GetParent(IIDFromString(szIID_IDXGIFactory2))
240 Set dxgiAdapter = Nothing
    With d3d11SwapChainDesc
        .Width = 0 '--- use window width
        .Height = 0 '--- use window height
        .Format = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB
        .SampleDesc.Count = 2
        .SampleDesc.Quality = 0
        .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT
        .BufferCount = 2
        .Scaling = DXGI_SCALING_STRETCH
        .SwapEffect = DXGI_SWAP_EFFECT_DISCARD
        .AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED
        .Flags = 0
    End With
250 Set m_d3d11SwapChain = dxgiFactory.CreateSwapChainForHwnd(m_d3d11Device, hWnd, d3d11SwapChainDesc, ByVal 0, Nothing)
260 Set dxgiFactory = Nothing

    '--- Create Render Target and Depth Buffer
270 pvCreateD3D11RenderTargets m_d3d11Device, m_d3d11SwapChain, m_d3d11FrameBufferView, m_depthBufferView
    
    '--- Compiling with this flag allows debugging shaders with Visual Studio
    Dim shaderCompileFlags As Long
    #If DebugBuild Then
280 shaderCompileFlags = shaderCompileFlags Or D3DCOMPILE_DEBUG
    #End If
    
    '--- Create Vertex Shader for rendering our lights
    Dim shaderCompileErrorsBlob As ID3DBlob
    Dim errorString     As String
    Dim lightVsCode     As ID3DBlob
290 hResult = D3DCompileFromFile(PathCombine(App.Path, "Lights.hlsl"), ByVal 0, ByVal 0, "vs_main", "vs_4_0", shaderCompileFlags, 0, lightVsCode, shaderCompileErrorsBlob)
300 If hResult < 0 Then
310 If hResult = LNG_FACILITY_WIN32 Or ERROR_FILE_NOT_FOUND Then
320 errorString = "Could not compile shader; file not found"
        ElseIf Not shaderCompileErrorsBlob Is Nothing Then
330 errorString = pvToString(shaderCompileErrorsBlob.GetBufferPointer())
        End If
340 D3T_Msg errorString, vbCritical, "Shader Compiler Error"
350 Unload Me
360 GoTo QH
    End If
370 Set m_lightVertexShader = m_d3d11Device.CreateVertexShader(lightVsCode.GetBufferPointer(), lightVsCode.GetBufferSize(), Nothing)
    
    '--- Create Pixel Shader for rendering our lights
    Dim psBlob As ID3DBlob
380 hResult = D3DCompileFromFile(PathCombine(App.Path, "Lights.hlsl"), ByVal 0, ByVal 0, "ps_main", "ps_4_0", shaderCompileFlags, 0, psBlob, shaderCompileErrorsBlob)
390 If hResult < 0 Then
400 If hResult = LNG_FACILITY_WIN32 Or ERROR_FILE_NOT_FOUND Then
410 errorString = "Could not compile shader; file not found"
        ElseIf Not shaderCompileErrorsBlob Is Nothing Then
420 errorString = pvToString(shaderCompileErrorsBlob.GetBufferPointer())
        End If
430 D3T_Msg errorString, vbCritical, "Shader Compiler Error"
440 Unload Me
450 GoTo QH
    End If
460 Set m_lightPixelShader = m_d3d11Device.CreatePixelShader(psBlob.GetBufferPointer(), psBlob.GetBufferSize(), Nothing)
470 Set psBlob = Nothing
    
    '--- Create Input Layout for our light vertex shader
    Dim lightInputElementDesc(0 To 0)  As D3D11_INPUT_ELEMENT_DESC
    Dim lightNameBuffer(0 To 0) As UcsBufferType
480 pvInitInputElementDesc lightInputElementDesc(0), lightNameBuffer(0), "POS", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
490 Set m_lightInputLayout = m_d3d11Device.CreateInputLayout(lightInputElementDesc(0), UBound(lightInputElementDesc) + 1, lightVsCode.GetBufferPointer(), lightVsCode.GetBufferSize())
500 Set lightVsCode = Nothing
    
    '--- Create Vertex Shader for rendering our lit objects
    Dim blinnPhongVsCode     As ID3DBlob
510 hResult = D3DCompileFromFile(PathCombine(App.Path, "BlinnPhong.hlsl"), ByVal 0, ByVal 0, "vs_main", "vs_4_0", shaderCompileFlags, 0, blinnPhongVsCode, shaderCompileErrorsBlob)
520 If hResult < 0 Then
530 If hResult = LNG_FACILITY_WIN32 Or ERROR_FILE_NOT_FOUND Then
540 errorString = "Could not compile shader; file not found"
        ElseIf Not shaderCompileErrorsBlob Is Nothing Then
550 errorString = pvToString(shaderCompileErrorsBlob.GetBufferPointer())
        End If
560 D3T_Msg errorString, vbCritical, "Shader Compiler Error"
570 Unload Me
580 GoTo QH
    End If
590 Set m_blinnPhongVertexShader = m_d3d11Device.CreateVertexShader(blinnPhongVsCode.GetBufferPointer(), blinnPhongVsCode.GetBufferSize(), Nothing)
    
    '--- Create Pixel Shader for rendering our lit objects
600 hResult = D3DCompileFromFile(PathCombine(App.Path, "BlinnPhong.hlsl"), ByVal 0, ByVal 0, "ps_main", "ps_4_0", shaderCompileFlags, 0, psBlob, shaderCompileErrorsBlob)
610 If hResult < 0 Then
620 If hResult = LNG_FACILITY_WIN32 Or ERROR_FILE_NOT_FOUND Then
630 errorString = "Could not compile shader; file not found"
        ElseIf Not shaderCompileErrorsBlob Is Nothing Then
640 errorString = pvToString(shaderCompileErrorsBlob.GetBufferPointer())
        End If
650 D3T_Msg errorString, vbCritical, "Shader Compiler Error"
660 Unload Me
670 GoTo QH
    End If
680 Set m_blinnPhongPixelShader = m_d3d11Device.CreatePixelShader(psBlob.GetBufferPointer(), psBlob.GetBufferSize(), Nothing)
690 Set psBlob = Nothing
    
    '--- Create Input Layout for our Blinn-Phong vertex shader
    Dim inputElementDesc(0 To 2)  As D3D11_INPUT_ELEMENT_DESC
    Dim nameBuffer(0 To 2) As UcsBufferType
700 pvInitInputElementDesc inputElementDesc(0), nameBuffer(0), "POS", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
710 pvInitInputElementDesc inputElementDesc(1), nameBuffer(1), "TEX", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0
720 pvInitInputElementDesc inputElementDesc(2), nameBuffer(2), "NORM", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0
730 Set m_blinnPhongInputLayout = m_d3d11Device.CreateInputLayout(inputElementDesc(0), UBound(inputElementDesc) + 1, blinnPhongVsCode.GetBufferPointer(), blinnPhongVsCode.GetBufferSize())
740 Set blinnPhongVsCode = Nothing
    
    '--- Create Vertex and Index Buffer
    Dim obj As UcsLoadedObjType
750 obj = LoadObj(PathCombine(App.Path, "cube.obj"))
760 m_stride = sizeof_UcsVertexDataType
    'm_cubeNumVerts = obj.numVertexes
770 m_offset = 0
780 m_cubeNumIndices = obj.numIndices
    
    Dim vertexBufferDesc As D3D11_BUFFER_DESC
    With vertexBufferDesc
        .ByteWidth = obj.numVertexes * sizeof_UcsVertexDataType
        .Usage = D3D11_USAGE_IMMUTABLE
        .BindFlags = D3D11_BIND_VERTEX_BUFFER
    End With
    Dim vertexSubresourceData As D3D11_SUBRESOURCE_DATA
790 vertexSubresourceData.pSysMem = VarPtr(obj.vertexBuffer(0))
800 Set m_cubeVertexBuffer = m_d3d11Device.CreateBuffer(vertexBufferDesc, vertexSubresourceData)
    
    Dim indexBufferDesc  As D3D11_BUFFER_DESC
    With indexBufferDesc
        .ByteWidth = obj.numIndices * sizeof_Integer
        .Usage = D3D11_USAGE_IMMUTABLE
        .BindFlags = D3D11_BIND_INDEX_BUFFER
    End With
    Dim indexSubresourceData As D3D11_SUBRESOURCE_DATA
810 indexSubresourceData.pSysMem = VarPtr(obj.indexBuffer(0))
820 Set m_cubeIndexBuffer = m_d3d11Device.CreateBuffer(indexBufferDesc, indexSubresourceData)
    
    '--- Create Sampler State
    Dim samplerDesc As D3D11_SAMPLER_DESC
    With samplerDesc
        .Filter = D3D11_FILTER_MIN_MAG_MIP_POINT
        .AddressU = D3D11_TEXTURE_ADDRESS_BORDER
        .AddressV = D3D11_TEXTURE_ADDRESS_BORDER
        .AddressW = D3D11_TEXTURE_ADDRESS_BORDER
        .BorderColor(0) = 1!
        .BorderColor(1) = 1!
        .BorderColor(2) = 1!
        .BorderColor(3) = 1!
        .ComparisonFunc = D3D11_COMPARISON_NEVER
    End With
830 Set m_samplerState = m_d3d11Device.CreateSamplerState(samplerDesc)
    
    '--- Load Image
    Dim texWidth         As Long
    Dim texHeight        As Long
    Dim texNumChannels   As Long
    Dim testTextureBytes() As Byte
    Dim texBytesPerRow   As Long
840 If Not LoadPng(PathCombine(App.Path, "test.png"), texWidth, texHeight, texNumChannels, testTextureBytes) Then
850 D3T_Msg "Error loading test.png", vbExclamation, "Load Image"
860 Unload Me
870 GoTo QH
    End If
880 texBytesPerRow = texWidth * texNumChannels
    
    '--- Create Texture
    Dim textureDesc     As D3D11_TEXTURE2D_DESC
    Dim textureSubresourceData As D3D11_SUBRESOURCE_DATA
    Dim texture         As ID3D11Texture2D
    With textureDesc
        .Width = texWidth
        .Height = texHeight
        .MipLevels = 1
        .ArraySize = 1
        .Format = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB
        .SampleDesc.Count = 1
        .Usage = D3D11_USAGE_IMMUTABLE
        .BindFlags = D3D11_BIND_SHADER_RESOURCE
    End With
    With textureSubresourceData
        .pSysMem = VarPtr(testTextureBytes(0))
        .SysMemPitch = texBytesPerRow
    End With
890 Set texture = m_d3d11Device.CreateTexture2D(textureDesc, textureSubresourceData)
900 Set m_textureView = m_d3d11Device.CreateShaderResourceView(texture, ByVal 0)
    
    '--- Create Constant Buffer for our light vertex shader
    Dim constantBufferDesc As D3D11_BUFFER_DESC
    With constantBufferDesc
        .ByteWidth = (sizeof_UcsLightVSConstants + &HF&) And &HFFFFFFF0 '--- ByteWidth must be a multiple of 16, per the docs
        .Usage = D3D11_USAGE_DYNAMIC
        .BindFlags = D3D11_BIND_CONSTANT_BUFFER
        .CPUAccessFlags = D3D11_CPU_ACCESS_WRITE
    End With
910 Set m_lightVSConstantBuffer = m_d3d11Device.CreateBuffer(constantBufferDesc, ByVal 0)
    
    '--- Create Constant Buffer for our Blinn-Phong vertex shader
    With constantBufferDesc
        .ByteWidth = (sizeof_UcsBlinnPhongVSConstants + &HF&) And &HFFFFFFF0 '--- ByteWidth must be a multiple of 16, per the docs
        .Usage = D3D11_USAGE_DYNAMIC
        .BindFlags = D3D11_BIND_CONSTANT_BUFFER
        .CPUAccessFlags = D3D11_CPU_ACCESS_WRITE
    End With
920 Set m_blinnPhongVSConstantBuffer = m_d3d11Device.CreateBuffer(constantBufferDesc, ByVal 0)
    
    '--- Create Constant Buffer for our Blinn-Phong pixel shader
    With constantBufferDesc
        .ByteWidth = (sizeof_UcsBlinnPhongPSConstants + &HF&) And &HFFFFFFF0 '--- ByteWidth must be a multiple of 16, per the docs
        .Usage = D3D11_USAGE_DYNAMIC
        .BindFlags = D3D11_BIND_CONSTANT_BUFFER
        .CPUAccessFlags = D3D11_CPU_ACCESS_WRITE
    End With
930 Set m_blinnPhongPSConstantBuffer = m_d3d11Device.CreateBuffer(constantBufferDesc, ByVal 0)
    
    Dim rasterizerDesc As D3D11_RASTERIZER_DESC
    With rasterizerDesc
        .FillMode = D3D11_FILL_SOLID
        .CullMode = D3D11_CULL_NONE
        .FrontCounterClockwise = 1
        .MultisampleEnable = 1
    End With
940 Set m_rasterizerState = m_d3d11Device.CreateRasterizerState(rasterizerDesc)
    
    Dim depthStencilDesc  As D3D11_DEPTH_STENCIL_DESC
    With depthStencilDesc
        .DepthEnable = 1
        .DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL
        .DepthFunc = D3D11_COMPARISON_LESS
    End With
950 Set m_depthStencilState = m_d3d11Device.CreateDepthStencilState(depthStencilDesc)
    
    '--- Camera
960 m_cameraPos = XmMake(0, 0, 2)
970 m_cameraFwd = XmMake(0, 0, -1)
980 m_cameraPitch = 0!
990 m_cameraYaw = 0!
    
    '--- Timing
    Dim startTime As Double
1000 startTime = TimerEx
    
    '--- Main Loop
1010 Show
1020 m_isRunning = True
    Do While m_isRunning
        Dim dt              As Single
        Dim previousTimeInSeconds As Double
1030 previousTimeInSeconds = m_currentTimeInSeconds
1040 m_currentTimeInSeconds = TimerEx - startTime
1050 dt = m_currentTimeInSeconds - previousTimeInSeconds
1060 If dt > 1! / 60! Then
1070 dt = 1! / 60!
        End If
1080 Caption = "[" & Format$(m_currentTimeInSeconds, "0.000") & " - " & Format$(dt, "0.000") & "]"
        
        '--- Get window dimensions
        Dim windowWidth As Long
        Dim windowHeight As Long
        Dim windowAspectRatio As Single
        Dim clientRect As D3D11_RECT
1090 Call GetClientRect(hWnd, clientRect)
1100 windowWidth = clientRect.Right - clientRect.Left
1110 windowHeight = clientRect.Bottom - clientRect.Top
1120 windowAspectRatio = CSng(windowWidth) / CSng(windowHeight)
        
1130 If m_windowDidResize Then
1140 m_d3d11DeviceContext.OMSetRenderTargets 0, Nothing, Nothing
1150 Set m_d3d11FrameBufferView = Nothing
1160 Set m_depthBufferView = Nothing
1170 m_d3d11SwapChain.ResizeBuffers 0, 0, 0, DXGI_FORMAT_UNKNOWN, 0
            
1180 pvCreateD3D11RenderTargets m_d3d11Device, m_d3d11SwapChain, m_d3d11FrameBufferView, m_depthBufferView
1190 m_perspectiveMat = XmMakePerspectiveMat(windowAspectRatio, DegreesToRadians(84), 0.1!, 1000!)
            
1200 m_windowDidResize = False
        End If
        
        '--- Update camera
        Dim camFwdXZ        As XMFLOAT3
        Dim cameraRightXZ   As XMFLOAT3
1210 camFwdXZ = XmNormalize(XmMake(m_cameraFwd.x, 0, m_cameraFwd.z))
1220 cameraRightXZ = XmCross(camFwdXZ, XmMake(0, 1, 0))

        Const CAM_MOVE_SPEED As Single = 5!  '--- in metres per second
        Dim CAM_MOVE_AMOUNT As Single
1230 CAM_MOVE_AMOUNT = CAM_MOVE_SPEED * dt
1240 If m_keyIsDown(GameActionMoveCamFwd) Then
1250 m_cameraPos = XmAdd(m_cameraPos, XmScalarMul(camFwdXZ, CAM_MOVE_AMOUNT))
        End If
1260 If m_keyIsDown(GameActionMoveCamBack) Then
1270 m_cameraPos = XmSub(m_cameraPos, XmScalarMul(camFwdXZ, CAM_MOVE_AMOUNT))
        End If
1280 If m_keyIsDown(GameActionMoveCamLeft) Then
1290 m_cameraPos = XmSub(m_cameraPos, XmScalarMul(cameraRightXZ, CAM_MOVE_AMOUNT))
        End If
1300 If m_keyIsDown(GameActionMoveCamRight) Then
1310 m_cameraPos = XmAdd(m_cameraPos, XmScalarMul(cameraRightXZ, CAM_MOVE_AMOUNT))
        End If
1320 If m_keyIsDown(GameActionRaiseCam) Then
1330 m_cameraPos.y = m_cameraPos.y + CAM_MOVE_AMOUNT
        End If
1340 If m_keyIsDown(GameActionLowerCam) Then
1350 m_cameraPos.y = m_cameraPos.y - CAM_MOVE_AMOUNT
        End If
        
        Const CAM_TURN_SPEED As Single = M_PI '--- in radians per second
        Dim CAM_TURN_AMOUNT As Single
1360 CAM_TURN_AMOUNT = CAM_TURN_SPEED * dt
1370 If m_keyIsDown(GameActionTurnCamLeft) Then
1380 m_cameraYaw = m_cameraYaw + CAM_TURN_AMOUNT
        End If
1390 If m_keyIsDown(GameActionTurnCamRight) Then
1400 m_cameraYaw = m_cameraYaw - CAM_TURN_AMOUNT
        End If
1410 If m_keyIsDown(GameActionLookUp) Then
1420 m_cameraPitch = m_cameraPitch + CAM_TURN_AMOUNT
        End If
1430 If m_keyIsDown(GameActionLookDown) Then
1440 m_cameraPitch = m_cameraPitch - CAM_TURN_AMOUNT
        End If

        '--- Wrap yaw to avoid floating-point errors if we turn too far
        Do While m_cameraYaw >= 2 * M_PI
1450 m_cameraYaw = m_cameraYaw - 2 * M_PI
        Loop
        Do While m_cameraYaw <= -2 * M_PI
1460 m_cameraYaw = m_cameraYaw + 2 * M_PI
        Loop

        '--- Clamp pitch to stop camera flipping upside down
1470 If m_cameraPitch > DegreesToRadians(85) Then
1480 m_cameraPitch = DegreesToRadians(85)
        End If
1490 If m_cameraPitch < -DegreesToRadians(85) Then
1500 m_cameraPitch = -DegreesToRadians(85)
        End If
        
        '--- Calculate view matrix from camera data
        '
        ' float4x4 viewMat = inverse(rotateXMat(cameraPitch) * rotateYMat(cameraYaw) * translationMat(cameraPos));
        ' NOTE: We can simplify this calculation to avoid inverse()!
        ' Applying the rule inverse(A*B) = inverse(B) * inverse(A) gives:
        ' float4x4 viewMat = inverse(translationMat(cameraPos)) * inverse(rotateYMat(cameraYaw)) * inverse(rotateXMat(cameraPitch));
        ' The inverse of a rotation/translation is a negated rotation/translation:
        Dim viewMat As XMMATRIX
1510 viewMat = XmMulMat(XmMulMat( _
            XmTranslationMat(XmNeg(m_cameraPos)), _
            XmRotateYMat(-m_cameraYaw)), _
            XmRotateXMat(-m_cameraPitch))
        Dim inverseViewMat As XMMATRIX
1520 inverseViewMat = XmMulMat(XmMulMat( _
            XmRotateXMat(m_cameraPitch), _
            XmRotateYMat(m_cameraYaw)), _
            XmTranslationMat(m_cameraPos))
        
        '--- Update the forward vector we use for camera movement:
1530 m_cameraFwd = XmMake(viewMat.m(2, 0), viewMat.m(2, 1), -viewMat.m(2, 2))

        '--- Calculate matrices for cubes
        Const NUM_CUBES As Long = 3
        Dim cubeModelViewMats(0 To NUM_CUBES - 1) As XMMATRIX
        Dim cubeNormalMats(0 To NUM_CUBES - 1) As XMFLOAT3X3
        Dim cubePositions(0 To NUM_CUBES - 1) As XMFLOAT3
1540 cubePositions(0) = XmMake(0!, 0!, 0!)
1550 cubePositions(1) = XmMake(-3!, 0!, -1.5!)
1560 cubePositions(2) = XmMake(4.5!, 0.2!, -3!)
        Dim modelXRotation As Single
        Dim modelYRotation As Single
1570 modelXRotation = 0.2! * (M_PI * m_currentTimeInSeconds)
1580 modelYRotation = 0.1! * (M_PI * m_currentTimeInSeconds)
1590 For lIdx = 0 To NUM_CUBES - 1
1600 modelXRotation = modelXRotation + 0.6! * lIdx '--- Add an offset so cubes have different phases
1610 modelYRotation = modelYRotation + 0.6! * lIdx
            Dim modelMat  As XMMATRIX
            Dim inverseModelMat As XMMATRIX
            Dim inverseModelViewMat As XMMATRIX
1620 modelMat = XmMulMat(XmMulMat( _
                XmRotateXMat(modelXRotation), _
                XmRotateYMat(modelYRotation)), _
                XmTranslationMat(cubePositions(lIdx)))
1630 inverseModelMat = XmMulMat(XmMulMat( _
                XmTranslationMat(XmNeg(cubePositions(lIdx))), _
                XmRotateYMat(-modelYRotation)), _
                XmRotateXMat(-modelXRotation))
1640 cubeModelViewMats(lIdx) = XmMulMat(modelMat, viewMat)
1650 inverseModelViewMat = XmMulMat(inverseViewMat, inverseModelMat)
1660 cubeNormalMats(lIdx) = XmMatToFloat3x3(XmTransposeMat(inverseModelViewMat))
        Next
        
        '--- Move the point lights
        Const NUM_LIGHTS As Long = 2
        Dim lightColor(0 To NUM_LIGHTS - 1) As XMFLOAT4
1670 lightColor(0) = XmMake4(0.1!, 0.4!, 0.9!, 1!)
1680 lightColor(1) = XmMake4(0.9!, 0.1!, 0.6!, 1!)
        
        Dim lightModelViewMats(0 To NUM_LIGHTS - 1) As XMMATRIX
        Dim pointLightPosEye(0 To NUM_LIGHTS - 1) As XMFLOAT4
        
        Dim initialPointLightPositions(0 To NUM_LIGHTS - 1) As XMFLOAT4
1690 initialPointLightPositions(0) = XmMake4(1, 0.5!, 0, 1)
1700 initialPointLightPositions(1) = XmMake4(-1, 0.7!, -1.2!, 1)
        
        Dim lightRotation As Single
1710 lightRotation = -0.3! * (M_PI * m_currentTimeInSeconds)
1720 For lIdx = 0 To NUM_LIGHTS - 1
1730 lightRotation = lightRotation + 0.5! * lIdx '--- Add an offset so lights have different phases
1740 lightModelViewMats(lIdx) = XmMulMat(XmMulMat(XmMulMat( _
                XmScaleMat(0.2!), _
                XmTranslationMat(XmToFloat3(initialPointLightPositions(lIdx)))), _
                XmRotateYMat(lightRotation)), _
                viewMat)
1750 pointLightPosEye(lIdx) = XmColMat(lightModelViewMats(lIdx), 3)
        Next
        
        Dim backgroundColor() As Single
1760 pvArraySingle backgroundColor, 0.1!, 0.2!, 0.6!, 1!
1770 m_d3d11DeviceContext.ClearRenderTargetView m_d3d11FrameBufferView, backgroundColor(0)
1780 m_d3d11DeviceContext.ClearDepthStencilView m_depthBufferView, D3D11_CLEAR_DEPTH, 1!, 0
        
        Dim viewport    As D3D11_VIEWPORT
1790 pvInitViewport viewport, 0, 0, windowWidth, windowHeight, 0, 1
1800 m_d3d11DeviceContext.RSSetViewports 1, viewport
1810 m_d3d11DeviceContext.RSSetState m_rasterizerState
        
1820 m_d3d11DeviceContext.OMSetDepthStencilState m_depthStencilState, 0
1830 m_d3d11DeviceContext.OMSetRenderTargets 1, m_d3d11FrameBufferView, m_depthBufferView
        
1840 m_d3d11DeviceContext.IASetPrimitiveTopology D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
        
1850 m_d3d11DeviceContext.IASetVertexBuffers 0, 1, m_cubeVertexBuffer, m_stride, m_offset
1860 m_d3d11DeviceContext.IASetIndexBuffer m_cubeIndexBuffer, DXGI_FORMAT_R16_UINT, 0
                
        '--- Draw lights
        Dim mappedSubresource As D3D11_MAPPED_SUBRESOURCE
        Dim lightConstants As UcsLightVSConstants
1870 m_d3d11DeviceContext.IASetInputLayout m_lightInputLayout
1880 m_d3d11DeviceContext.VSSetShader m_lightVertexShader, Nothing, 0
1890 m_d3d11DeviceContext.PSSetShader m_lightPixelShader, Nothing, 0
        
1900 m_d3d11DeviceContext.VSSetConstantBuffers 0, 1, m_lightVSConstantBuffer
        
1910 For lIdx = 0 To NUM_LIGHTS - 1
1920 m_d3d11DeviceContext.Map m_lightVSConstantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, mappedSubresource
1930 Call CopyMemory(lightConstants, ByVal mappedSubresource.pData, Len(lightConstants))
            With lightConstants
                .modelViewProj = XmMulMat(lightModelViewMats(lIdx), m_perspectiveMat)
                .color = lightColor(lIdx)
            End With
1940 Call CopyMemory(ByVal mappedSubresource.pData, lightConstants, Len(lightConstants))
1950 m_d3d11DeviceContext.Unmap m_lightVSConstantBuffer, 0

1960 m_d3d11DeviceContext.DrawIndexed m_cubeNumIndices, 0, 0
        Next
        
        '--- Draw cubes
1970 m_d3d11DeviceContext.IASetInputLayout m_blinnPhongInputLayout
1980 m_d3d11DeviceContext.VSSetShader m_blinnPhongVertexShader, Nothing, 0
1990 m_d3d11DeviceContext.PSSetShader m_blinnPhongPixelShader, Nothing, 0
        
2000 m_d3d11DeviceContext.PSSetShaderResources 0, 1, m_textureView
2010 m_d3d11DeviceContext.PSSetSamplers 0, 1, m_samplerState
        
2020 m_d3d11DeviceContext.VSSetConstantBuffers 0, 1, m_blinnPhongVSConstantBuffer
2030 m_d3d11DeviceContext.PSSetConstantBuffers 0, 1, m_blinnPhongPSConstantBuffer
        
        '--- Update pixel shader constant buffer
        Dim blinnPhongPSConstants As UcsBlinnPhongPSConstants
2040 m_d3d11DeviceContext.Map m_blinnPhongPSConstantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, mappedSubresource
2050 Call CopyMemory(blinnPhongPSConstants, ByVal mappedSubresource.pData, Len(blinnPhongPSConstants))
        With blinnPhongPSConstants
            .dirLight.dirEye = XmNormalize4(XmMake4(1!, 1!, 1!, 0!))
            .dirLight.color = XmMake4(0.7!, 0.8!, 0.2!, 1!)
2060 For lIdx = 0 To NUM_LIGHTS - 1
                .pointLights(lIdx).posEye = pointLightPosEye(lIdx)
                .pointLights(lIdx).color = lightColor(lIdx)
            Next
        End With
2070 Call CopyMemory(ByVal mappedSubresource.pData, blinnPhongPSConstants, Len(blinnPhongPSConstants))
2080 m_d3d11DeviceContext.Unmap m_blinnPhongPSConstantBuffer, 0
        
2090 For lIdx = 0 To NUM_CUBES - 1
            '--- Update vertex shader constant buffer
            Dim blinnPhongVSConstants As UcsBlinnPhongVSConstants
2100 m_d3d11DeviceContext.Map m_blinnPhongVSConstantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, mappedSubresource
2110 Call CopyMemory(blinnPhongVSConstants, ByVal mappedSubresource.pData, Len(blinnPhongVSConstants))
            With blinnPhongVSConstants
                .modelViewProj = XmMulMat(cubeModelViewMats(lIdx), m_perspectiveMat)
                .modelView = cubeModelViewMats(lIdx)
                .normalMatrix = cubeNormalMats(lIdx)
            End With
2120 Call CopyMemory(ByVal mappedSubresource.pData, blinnPhongVSConstants, Len(blinnPhongVSConstants))
2130 m_d3d11DeviceContext.Unmap m_blinnPhongVSConstantBuffer, 0
            
2140 m_d3d11DeviceContext.DrawIndexed m_cubeNumIndices, 0, 0
        Next
        
2150 If D3T_Frame(m_d3d11Device, m_d3d11DeviceContext, m_d3d11SwapChain, "d11_t10f") Then m_isRunning = False
2160 m_d3d11SwapChain.Present 1, 0
        
2170 DoEvents
    Loop
2180 If g_d3tDone Then D3T_Hold: Unload Me
QH:
2190 Unload Me
    Exit Sub
EH:
2200 RaiseError FUNC_NAME
End Sub

'=========================================================================
' Shared
'=========================================================================

Private Sub pvArrayLong(aDest() As Long, ParamArray a() As Variant)
    Dim lIdx            As Long
    
    ReDim aDest(0 To UBound(a)) As Long
    For lIdx = 0 To UBound(a)
        aDest(lIdx) = a(lIdx)
    Next
End Sub

Private Sub pvArraySingle(aDest() As Single, ParamArray a() As Variant)
    Dim lIdx            As Long
    
    ReDim aDest(0 To UBound(a)) As Single
    For lIdx = 0 To UBound(a)
        aDest(lIdx) = a(lIdx)
    Next
End Sub

Private Sub pvInitInputElementDesc(uEntry As D3D11_INPUT_ELEMENT_DESC, uBuffer As UcsBufferType, SemanticName As String, ByVal SemanticIndex As Long, ByVal Format As DXGI_FORMAT, ByVal InputSlot As Long, ByVal AlignedByteOffset As Long, ByVal InputSlotClass As D3D11_INPUT_CLASSIFICATION, ByVal InstanceDataStepRate As Long)
    uBuffer.Data = StrConv(SemanticName & vbNullChar, vbFromUnicode)
    With uEntry
        .SemanticName = VarPtr(uBuffer.Data(0))
        .SemanticIndex = SemanticIndex
        .Format = Format
        .InputSlot = InputSlot
        .AlignedByteOffset = AlignedByteOffset
        .InputSlotClass = InputSlotClass
        .InstanceDataStepRate = InstanceDataStepRate
    End With
End Sub

Private Sub pvInitViewport(uEntry As D3D11_VIEWPORT, ByVal TopLeftX As Single, ByVal TopLeftY As Single, ByVal Width As Single, ByVal Height As Single, ByVal MinDepth As Single, ByVal MaxDepth As Single)
    With uEntry
        .TopLeftX = TopLeftX
        .TopLeftY = TopLeftY
        .Width = Width
        .Height = Height
        .MinDepth = MinDepth
        .MaxDepth = MaxDepth
    End With
End Sub

Private Function pvToString(ByVal lPtr As Long) As String
    If lPtr <> 0 Then
        pvToString = String$(lstrlen(lPtr), 0)
        Call CopyMemory(ByVal pvToString, ByVal lPtr, Len(pvToString))
    End If
End Function

Private Function PathCombine(sPath As String, sFile As String) As String
    PathCombine = sPath & IIf(LenB(sPath) <> 0 And Right$(sPath, 1) <> "\" And LenB(sFile) <> 0, "\", vbNullString) & sFile
End Function

Private Property Get TimerEx() As Double
    TimerEx = D3T_Time()
End Property

'=========================================================================
' Control events
'=========================================================================

Private Sub Form_Load()
    Const FUNC_NAME     As String = "Form_Load"
    
    On Error GoTo EH
    pvMainLoop
    Exit Sub
EH:
    ShowError FUNC_NAME
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    m_isRunning = False
End Sub

Private Sub Form_Resize()
    m_windowDidResize = True
End Sub

Private Sub Form_KeyDown(KeyCode As Integer, Shift As Integer)
    Const FUNC_NAME     As String = "Form_KeyUp"
        
    On Error GoTo EH
    pvHandleKey KeyCode, Shift, True
    Exit Sub
EH:
    ShowError FUNC_NAME
End Sub

Private Sub Form_KeyUp(KeyCode As Integer, Shift As Integer)
    Const FUNC_NAME     As String = "Form_KeyUp"
    
    On Error GoTo EH
    pvHandleKey KeyCode, Shift, False
    Exit Sub
EH:
    ShowError FUNC_NAME
End Sub
