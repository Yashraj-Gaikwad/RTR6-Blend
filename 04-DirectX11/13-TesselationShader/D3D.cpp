// DirectX11 Triangle Rendering Application
#define UNICODE

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>   // for ceil() last used in hpp
#include "D3D.h"

// Suppress XNAMath narrowing conversion warnings
#pragma warning(disable:4838)

#include "XNAMath/xnamath.h"

// DirectX11 headers for graphics rendering
#include <d3d11.h>
#include <d3dcompiler.h>  // For shader compilation
//#include <dxgi.h> // add if error

// Window dimensions
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// Link against DirectX libraries
#pragma comment(lib, "dxgi.lib")    // Direct Graphics Interface
#pragma comment(lib, "d3d11.lib")    // DirectX11 core
#pragma comment(lib, "d3dcompiler.lib")  // Shader compiler

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void toggleFullscreen(void);

// DirectX11 GPU resources
IDXGISwapChain* gpIDXGISwapChain = NULL;  // Manages front/back buffers
ID3D11Device* gpID3D11Device = NULL;  // GPU device for resource creation
ID3D11DeviceContext* gpID3D11DeviceContext = NULL;  // GPU command queue
ID3D11RenderTargetView* gpID3D11RenderTargetView = NULL;  // Render target
ID3D11DepthStencilView *gpID3D11DepthStencilView = NULL;

// Shader objects
ID3D11VertexShader *gpID3D11VertexShader = NULL;  // Vertex shader
ID3D11PixelShader *gpID3D11PixelShader = NULL;  // Pixel/fragment shader
ID3D11HullShader *gpID3D11HullShader = NULL;  // Hull shader (tessellation control)
ID3D11DomainShader *gpID3D11DomainShader = NULL;  // Domain shader (tessellation evaluation)

// GPU buffers
ID3D11Buffer *gpID3D11Buffer_positionBuffer = NULL;  // Vertex position data
ID3D11Buffer *gpID3D11Buffer_constantBuffer_HullShader = NULL;  // Constant buffer (uniforms)
ID3D11Buffer *gpID3D11Buffer_constantBuffer_DomainShader = NULL;  // Constant buffer (uniforms)
ID3D11Buffer *gpID3D11Buffer_constantBuffer_PixelShader = NULL;  // Constant buffer (uniforms)
ID3D11InputLayout *gpID3D11InputLayout = NULL;  // Vertex input layout

// struct of const buffer should be in multiple of 16 and >= 16

// Constant buffer structure for Hull Shader
struct CBuffer_Hull_Shader
{
    XMVECTOR hull_Constant_Function_Param;  // x=1, y=numberOfLineSegments
};

// Constant buffer structure for Domain Shader
struct CBuffer_Domain_Shader
{
    XMMATRIX worldViewProjectionMatrix;  // World-View-Projection matrix
};

// Constant buffer structure for Pixel Shader
struct CBuffer_Pixel_Shader
{
    XMVECTOR lineColor;  // Line color (RGBA) 
};

// Transformation matrices
XMMATRIX perspectiveProjectionMatrix;  // Perspective projection matrix

// Rendering state
float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};  // Clear color (RGBA)

// Tessellation related variables
unsigned int uiNoOfLineSegments = 1;  // Tessellation level (min 1, max 30)
char colorKey = ' ';  // Color key for line color

// Window management
HWND hwnd = NULL;  // Window handle
WINDOWPLACEMENT wpPrev = {sizeof(wpPrev)};  // Previous window placement for fullscreen toggle
BOOL gbFullScreen = FALSE;  // Fullscreen state
DWORD dwStyle;  // Window style

// File I/O and state
const char LogFileName[] = "Log.txt";
FILE *gpFile = NULL;  // Log file handle
BOOL gbActiveWindow = FALSE;  // Window focus state
BOOL gbEscKeyPressed = FALSE;  // ESC key pressed flag

HRESULT hr = S_OK;  // HRESULT for error checking

// Main entry point for Windows application
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // Forward function declarations
    HRESULT initialize(void);
    HRESULT resize(int, int);
    void display(void);
    void update(void);
    void uninitialize(void);

    // Local variables
    static TCHAR szAppName[] = TEXT("DirectX11 Yashraj Gaikwad");  // Window title
    MSG message;  // Windows message structure
    WNDCLASSEXW wndclass;  // Window class (wide-character version)
    BOOL bDone = FALSE;  // Main loop exit flag

    // Initialize logging
    gpFile = fopen(LogFileName, "w");
    if (gpFile == NULL)
    {
        MessageBox(NULL, TEXT("Log File Creation Failed"), TEXT("Error"), MB_OK);
        exit(0);
    }
    else
    {
        fprintf(gpFile, "Program Started Successfully \n");
    }

    // Configure window class properties
    wndclass.cbSize = sizeof(WNDCLASSEXW);
    wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;  // Redraw on resize, own device context
    wndclass.lpfnWndProc = WndProc;  // Message handler callback
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.hInstance = hInstance;
    wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON));
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wndclass.lpszMenuName = NULL;
    wndclass.lpszClassName = szAppName;
    wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON));

    // Register window class
    if (!RegisterClassExW(&wndclass))
    {
        MessageBox(NULL, TEXT("This program requires Windows NT!"), szAppName, MB_ICONERROR);
        return 0;
    }

    // Get screen dimensions for centering window
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Define window dimensions
    int windowWidth = 800;
    int windowHeight = 600;

    // Calculate centered position
    int posX = (screenWidth - windowWidth) / 2;
    int posY = (screenHeight - windowHeight) / 2;

    // Create window
    hwnd = CreateWindowW(szAppName, TEXT("DirectX11 Yashraj Gaikwad"),
                         WS_OVERLAPPEDWINDOW,
                         posX, posY, windowWidth, windowHeight,
                         NULL, NULL, hInstance, NULL);

    // Display window
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
	
	// Initialize DirectX11 resources
    hr = initialize();
    if (FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "initialize(): Fail\n");
        fclose(gpFile);
        
        DestroyWindow(hwnd);
        hwnd = NULL;
    }
    else
    {
        fprintf(gpFile, "initialize():completed successfully\n");
    }
	
    // Set window as active
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    // Main message loop
    while(!bDone)
    {
        // Process pending messages
        if(PeekMessage(&message, NULL, 0, 0, PM_REMOVE))
        {
            if(message.message == WM_QUIT)
            {
                bDone = TRUE;
            }
            else
            {
                TranslateMessage(&message);
                DispatchMessage(&message);
            }
        }
        else
        {
            // Render when window is active
            if(gbActiveWindow)
            {
                if(gbEscKeyPressed)
                {
                    bDone = TRUE;
                }
                else
                {
                    display();  // Render frame
                    update();
                }
            }
        }
    }

    // Cleanup resources
    uninitialize();
    return message.wParam;
}

// Window message handler callback
LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    // Forward declarations
    HRESULT resize(int, int);
    void uninitialize();

    // Local variables
    HRESULT hr = S_OK;
    
    // Process window messages
    switch (message)
    {
    case WM_CREATE:
        // Initialize window placement for fullscreen toggle
        ZeroMemory((void *)&wpPrev, sizeof(WINDOWPLACEMENT));
        wpPrev.length = sizeof(WINDOWPLACEMENT);
        break;

    case WM_SETFOCUS:
        // Window gained focus
        gbActiveWindow = TRUE;
        break;

    case WM_KILLFOCUS:
        // Window lost focus
        gbActiveWindow = FALSE;
        break;

    case WM_SIZE:
        // Handle window resize
        if(gpID3D11DeviceContext != NULL)
        {
            hr = resize(LOWORD(lParam), HIWORD(lParam));
            if(FAILED(hr))
            {
                gpFile = fopen(LogFileName, "a+");
                fprintf(gpFile, "resize(): Failed\n");
                fclose(gpFile);
                return hr;
            }   
        }
        break;

    case WM_KEYDOWN:
        // Handle key press
        switch(wParam)
        {
            case VK_ESCAPE:
                gbEscKeyPressed = TRUE;  // Exit on ESC
                break;
            case VK_UP:
                uiNoOfLineSegments++;
                if(uiNoOfLineSegments >= 30)
                {
                    uiNoOfLineSegments = 30;
                }
                break;
            case VK_DOWN:
                uiNoOfLineSegments--;
                if(uiNoOfLineSegments <= 0)
                {
                    uiNoOfLineSegments = 1;
                }
                break;
            default:
                break;
        }
        break;

    case WM_CHAR:
        // Handle character input
        switch (wParam)
        {
        case 'F':
        case 'f':
            // Toggle fullscreen on F key
            if (gbFullScreen == FALSE)
            {
                toggleFullscreen();
                gbFullScreen = TRUE;
            }
            else
            {
                toggleFullscreen();
                gbFullScreen = FALSE;
            }
            break;
        case 'R':
        case 'r':
            colorKey = 'R';
            break;
        case 'G':
        case 'g':
            colorKey = 'G';
            break;
        case 'B':
        case 'b':
            colorKey = 'B';
            break;
        case 'Y':
        case 'y':
            colorKey = 'Y';
            break;
        case 'C':
        case 'c':
            colorKey = 'C';
            break;
        case 'M':
        case 'm':
            colorKey = 'M';
            break;
        default:
            break;
        }
        break;

    case WM_CLOSE:
        // Handle close button
        uninitialize();
        break;

    case WM_DESTROY:
        // Cleanup and exit
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

// Toggle between windowed and fullscreen modes
void toggleFullscreen(void)
{
    // Get monitor info
    MONITORINFO monitorInfo = {sizeof(MONITORINFO)};

    if (gbFullScreen == FALSE)
    {
        // Enter fullscreen mode
        dwStyle = GetWindowLong(hwnd, GWL_STYLE);

        if (dwStyle & WS_OVERLAPPEDWINDOW)
        {
            // Save current window placement and get monitor dimensions
            if (GetWindowPlacement(hwnd, &wpPrev) &&
                GetMonitorInfo(MonitorFromWindow(hwnd, MONITORINFOF_PRIMARY), &monitorInfo))
            {
                // Remove window decorations and maximize to monitor size
                SetWindowLong(hwnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(hwnd, HWND_TOP,
                             monitorInfo.rcMonitor.left,
                             monitorInfo.rcMonitor.top,
                             monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                             monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
                             SWP_NOZORDER | SWP_FRAMECHANGED);
            }
        }
        ShowCursor(FALSE);  // Hide cursor in fullscreen
    }
    else
    {
        // Exit fullscreen mode
        SetWindowLong(hwnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd, &wpPrev);  // Restore previous window placement
        SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
        ShowCursor(TRUE);  // Show cursor in windowed mode
    }
}

// Initialize DirectX11 graphics pipeline
HRESULT initialize(void)
{
    // Forward declarations
    void printDXInfo(void);
    HRESULT resize(int, int);

    // Local variables
    HRESULT hr = S_OK;
    DXGI_SWAP_CHAIN_DESC dxgiSwapChainDesc;

    // Configure swap chain (front/back buffer management)
    // Swap chain handles the presentation of rendered frames
    ZeroMemory(&dxgiSwapChainDesc, sizeof(DXGI_SWAP_CHAIN_DESC));
    
    dxgiSwapChainDesc.BufferDesc.Width = WIN_WIDTH;
    dxgiSwapChainDesc.BufferDesc.Height = WIN_HEIGHT;
    dxgiSwapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;   // UNORM - Unsigned Normalized
    dxgiSwapChainDesc.BufferDesc.RefreshRate.Numerator = 60;            // 60 Hz
    dxgiSwapChainDesc.BufferDesc.RefreshRate.Denominator = 1;           // 60/1 = 60
    
    dxgiSwapChainDesc.BufferCount = 1; //  for fullscreen
    dxgiSwapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    
    dxgiSwapChainDesc.SampleDesc.Count = 1; // MSAA - default
    dxgiSwapChainDesc.SampleDesc.Quality = 0; // MSAA - default

    dxgiSwapChainDesc.OutputWindow = hwnd;
    dxgiSwapChainDesc.Windowed = TRUE;

    // Get dxgiSwapChain, D3D11 device, D3D11 Device Context, Driver, Feature Level at once
    D3D_DRIVER_TYPE d3dDriverType;
    D3D_DRIVER_TYPE d3dDriverTypes[4] = {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP, D3D_DRIVER_TYPE_SOFTWARE, D3D_DRIVER_TYPE_REFERENCE};  // WARP = Windows Advanced Rasterization Platform = Software Driver
    
    D3D_FEATURE_LEVEL d3dFeatureLevel_Required = D3D_FEATURE_LEVEL_11_0;     // 11.0
    D3D_FEATURE_LEVEL d3dFeatureLevel_Acquired = D3D_FEATURE_LEVEL_10_0;    // 10.0

    UINT numDriverTypes = sizeof(d3dDriverTypes) / sizeof(d3dDriverTypes[0]);   // 4
    
    for(UINT i = 0; i < numDriverTypes; i++)
    {
        d3dDriverType = d3dDriverTypes[i];

        hr = D3D11CreateDeviceAndSwapChain(NULL, d3dDriverType, NULL, 0, &d3dFeatureLevel_Required, 1, D3D11_SDK_VERSION, &dxgiSwapChainDesc, &gpIDXGISwapChain, &gpID3D11Device, &d3dFeatureLevel_Acquired, &gpID3D11DeviceContext);
        if(SUCCEEDED(hr))
        {
            if(d3dDriverType == D3D_DRIVER_TYPE_HARDWARE )
            {
                fprintf(gpFile, "Choosen Driver is Hardware Driver\n");
            }
            else if(d3dDriverType == D3D_DRIVER_TYPE_WARP)
            {
                fprintf(gpFile, "Choosen Driver is WARP Driver\n");
            }
            else if(d3dDriverType == D3D_DRIVER_TYPE_SOFTWARE)
            {
                fprintf(gpFile, "Choosen Driver is Software Driver\n");
            }
            else if(d3dDriverType == D3D_DRIVER_TYPE_REFERENCE)
            {
                fprintf(gpFile, "Choosen Driver is Reference Driver\n");
            }
            else 
            {
                fprintf(gpFile, "Choosen Driver is Unknown Driver\n");
            }

            if(d3dFeatureLevel_Acquired == D3D_FEATURE_LEVEL_11_0)
            {
                fprintf(gpFile, "Acquired Feature Level is 11.0\n");
            }
            else if(d3dFeatureLevel_Acquired == D3D_FEATURE_LEVEL_10_1)
            {
                fprintf(gpFile, "Acquired Feature Level is 10.1\n");
            }
            else if(d3dFeatureLevel_Acquired == D3D_FEATURE_LEVEL_10_0)
            {
                fprintf(gpFile, "Acquired Feature Level is 10.0\n");
            }
            else 
            {
                fprintf(gpFile, "Acquired Feature Level is Very Low\n");
            }

            break; // stop after first successful creation
        }
    }

    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "D3D11CreateDeviceAndSwapChain(): Failed\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }
    
    // print DX Info
	printDXInfo();
    
    // Define vertex shader source code
    const char* vertexShaderSourceCode = 
    "struct vertex_shader_output\n"\
    "{\n"\
    "    float4 position: POSITION;\n"\
    "};\n"\
    
    "vertex_shader_output main(float2 inPosition: POSITION)\n"\
    "{\n"\
    "    vertex_shader_output vsOutput;\n"\
    "    vsOutput.position = float4(inPosition, 0.0, 1.0);\n"\
    "    return vsOutput;\n"\
    "}\n";

    // Shader compilation blobs (binary large objects)
    ID3DBlob* pID3DBlob_VertexShaderCode = NULL;  // Compiled shader bytecode
    ID3DBlob* pID3DBlob_error = NULL;  // Compilation error messages

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "\n=== VERTEX SHADER COMPILATION ===\n");
    fclose(gpFile);
    
    hr = D3DCompile(vertexShaderSourceCode, lstrlenA(vertexShaderSourceCode)+1, "VS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "vs_5_0", 0, 0, &pID3DBlob_VertexShaderCode, &pID3DBlob_error);
    if(FAILED(hr))
    {
        if(pID3DBlob_error)
        {
            fopen_s(&gpFile, LogFileName, "a+");
            fprintf(gpFile, "D3DCompile(): Failed For Vertex Shader: %s\n", (char*)pID3DBlob_error->GetBufferPointer());
            fclose(gpFile);
            
            gpFile = NULL;
            pID3DBlob_error -> Release();
            pID3DBlob_error = NULL;

            return hr;
        }
    }
    
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Vertex shader compiled successfully\n");
    fclose(gpFile);

    // Create vertex shader object
    hr = gpID3D11Device->CreateVertexShader(
        pID3DBlob_VertexShaderCode->GetBufferPointer(),
        pID3DBlob_VertexShaderCode->GetBufferSize(),
        NULL,
        &gpID3D11VertexShader
    );
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateVertexShader(): Failed\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }
    
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Vertex shader object created successfully\n");
    fclose(gpFile);

    // Set vertex shader in pipeline
    gpID3D11DeviceContext->VSSetShader(gpID3D11VertexShader, NULL, 0);
    
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Vertex shader set in pipeline\n");
    fclose(gpFile);

    // Define hull shader (tessellation control) source code
    const char* hullShaderSourceCode = 
    "cbuffer ConstantBufferHullShader\n"\
    "{\n"\
    "    float4 hull_Constant_Function_Param;\n"\
    "}\n"\
    
    "struct vertex_shader_output\n"\
    "{\n"\
    "    float4 position: POSITION;\n"\
    "};\n"\
    
    "struct hull_constant_output\n"\
    "{\n"\
    "    float edgs[2]: SV_TESSFACTOR;\n"\
    "};\n"\
    
    "struct hull_shader_output\n"\
    "{\n"\
    "    float4 position: POSITION;\n"\
    "};\n"\
    
    "hull_constant_output hull_constant_function(void)\n"\
    "{\n"\
    "    float numberOfStrips = hull_Constant_Function_Param[0];\n"\
    "    float numberOfSegments = hull_Constant_Function_Param[1];\n"\
    
    "    hull_constant_output hcOutput;\n"\
    "    hcOutput.edgs[0] = numberOfStrips;\n"\
    "    hcOutput.edgs[1] = numberOfSegments;\n"\
    
    "    return hcOutput;\n"\
    "}\n"\
    
    "[domain(\"isoline\")]\n"\
    "[partitioning(\"integer\")]\n"\
    "[outputtopology(\"line\")]\n"\
    "[outputcontrolpoints(4)]\n"\
    "[patchconstantfunc(\"hull_constant_function\")]\n"\
    "hull_shader_output main(InputPatch<vertex_shader_output, 4> inputPatch, uint index: SV_OUTPUTCONTROLPOINTID)\n"\
    "{\n"\
    "    hull_shader_output hsOutput;\n"\
    "    hsOutput.position = inputPatch[index].position;\n"\
    "    return hsOutput;\n"\
    "}\n";

    // Compile hull shader
    ID3DBlob* pID3DBlob_HullShaderCode = NULL;
    pID3DBlob_error = NULL;

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "\n=== HULL SHADER COMPILATION ===\n");
    fclose(gpFile);

    hr = D3DCompile(hullShaderSourceCode, lstrlenA(hullShaderSourceCode)+1, "HS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "hs_5_0", 0, 0, &pID3DBlob_HullShaderCode, &pID3DBlob_error);
    if(FAILED(hr))
    {
        if(pID3DBlob_error)
        {
            fopen_s(&gpFile, LogFileName, "a+");
            fprintf(gpFile, "D3DCompile(): Failed For Hull Shader: %s\n", (char*)pID3DBlob_error->GetBufferPointer());
            fclose(gpFile);
            
            gpFile = NULL;
            pID3DBlob_error -> Release();
            pID3DBlob_error = NULL;

            return hr;
        }
    }

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Hull shader compiled successfully\n");
    fclose(gpFile);

    // Create hull shader object
    hr = gpID3D11Device->CreateHullShader(
        pID3DBlob_HullShaderCode->GetBufferPointer(),
        pID3DBlob_HullShaderCode->GetBufferSize(),
        NULL,
        &gpID3D11HullShader
    );
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateHullShader(): Failed\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Hull shader object created successfully\n");
    fclose(gpFile);

    // Set hull shader in pipeline
    gpID3D11DeviceContext->HSSetShader(gpID3D11HullShader, NULL, 0);

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Hull shader set in pipeline\n");
    fclose(gpFile);

    if(pID3DBlob_HullShaderCode)
    {
        pID3DBlob_HullShaderCode->Release();
        pID3DBlob_HullShaderCode = NULL;
    }

    // Define domain shader (tessellation evaluation) source code
    const char* domainShaderSourceCode = 
    "cbuffer ConstantBufferDomainShader\n"\
    "{\n"\
    "    float4x4 worldViewProjectionMatrix;\n"\
    "};\n"\
    
    "struct hull_constant_output\n"\
    "{\n"\
    "    float edgs[2]: SV_TESSFACTOR;\n"\
    "};\n"\
    
    "struct hull_shader_output\n"\
    "{\n"\
    "    float4 position: POSITION;\n"\
    "};\n"\
    
    "struct domain_shader_output\n"\
    "{\n"\
    "    float4 position: SV_POSITION;\n"\
    "};\n"\
    
    "[domain(\"isoline\")]\n"\
    "domain_shader_output main(hull_constant_output inHCOutput, OutputPatch<hull_shader_output, 4> outputPatch, float2 TessCoord: SV_DOMAINLOCATION)\n"\
    "{\n"\
    "    float3 p0 = outputPatch[0].position.xyz;\n"\
    "    float3 p1 = outputPatch[1].position.xyz;\n"\
    "    float3 p2 = outputPatch[2].position.xyz;\n"\
    "    float3 p3 = outputPatch[3].position.xyz;\n"\
    
    "   float3 p = p0 * (1 - TessCoord.x) * (1 - TessCoord.x) * (1 - TessCoord.x) + p1 * 3 * (TessCoord.x) * (1 - TessCoord.x) * (1 - TessCoord.x) + p2 * 3 * (TessCoord.x) * (TessCoord.x) * (1 - TessCoord.x) + p3 * (TessCoord.x) * (TessCoord.x) * (TessCoord.x); \n"\

    "    domain_shader_output dsOutput;\n"\
    "    dsOutput.position = mul(worldViewProjectionMatrix, float4(p, 1.0));\n"\
    "    return dsOutput;\n"\
    "}\n";

    // Compile domain shader
    ID3DBlob* pID3DBlob_DomainShaderCode = NULL;
    pID3DBlob_error = NULL;

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "\n=== DOMAIN SHADER COMPILATION ===\n");
    fclose(gpFile);

    hr = D3DCompile(domainShaderSourceCode, lstrlenA(domainShaderSourceCode)+1, "DS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "ds_5_0", 0, 0, &pID3DBlob_DomainShaderCode, &pID3DBlob_error);
    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "D3DCompile(): Failed For Domain Shader with HRESULT: 0x%lX\n", hr);
        fclose(gpFile);
        
        if(pID3DBlob_error)
        {
            fopen_s(&gpFile, LogFileName, "a+");
            fprintf(gpFile, "Error message: %s\n", (char*)pID3DBlob_error->GetBufferPointer());
            fclose(gpFile);
            
            gpFile = NULL;
            pID3DBlob_error -> Release();
            pID3DBlob_error = NULL;
        }
        return hr;
    }

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Domain shader compiled successfully\n");
    fclose(gpFile);

    // Create domain shader object
    hr = gpID3D11Device->CreateDomainShader(
        pID3DBlob_DomainShaderCode->GetBufferPointer(),
        pID3DBlob_DomainShaderCode->GetBufferSize(),
        NULL,
        &gpID3D11DomainShader
    );
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateDomainShader(): Failed with HRESULT: 0x%lX\n", hr);
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Domain shader object created successfully\n");
    fclose(gpFile);

    // Set domain shader in pipeline
    gpID3D11DeviceContext->DSSetShader(gpID3D11DomainShader, NULL, 0);
    
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Domain shader set in pipeline\n");
    fclose(gpFile);

    // Release domain shader blob
    if(pID3DBlob_DomainShaderCode)
    {
        pID3DBlob_DomainShaderCode->Release();
        pID3DBlob_DomainShaderCode = NULL;
    }

    // Define pixel/fragment shader source code
    // Returns white color for all pixels
    const char* pixelShaderSourceCode = 
    "cbuffer ConstantBufferPixelShader\n"\
    "{\n"\
    "    float4 lineColor;\n"\
    "}\n"\
    
    "float4 main(void) : SV_TARGET\n"\
    "{\n"\
    "    float4 color = lineColor;\n"\
    "    return color;\n"\
    "}\n";

    // Shader compilation blobs (binary large objects)
    ID3DBlob* pID3DBlob_PixelShaderCode = NULL;
    pID3DBlob_error = NULL;

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "\n=== PIXEL SHADER COMPILATION ===\n");
    fclose(gpFile);

    // Compile pixel shader
    hr = D3DCompile(pixelShaderSourceCode, lstrlenA(pixelShaderSourceCode)+1, "PS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "ps_5_0", 0, 0, &pID3DBlob_PixelShaderCode, &pID3DBlob_error);
    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "D3DCompile(): Failed For Pixel Shader with HRESULT: 0x%lX\n", hr);
        fclose(gpFile);
        
        if(pID3DBlob_error)
        {
            fopen_s(&gpFile, LogFileName, "a+");
            fprintf(gpFile, "Error message: %s\n", (char*)pID3DBlob_error->GetBufferPointer());
            fclose(gpFile);
            
            gpFile = NULL;
            pID3DBlob_error -> Release();
            pID3DBlob_error = NULL;
        }
        return hr;
    }

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Pixel shader compiled successfully\n");
    fclose(gpFile);

    // Create pixel shader object
    hr = gpID3D11Device->CreatePixelShader(
        pID3DBlob_PixelShaderCode->GetBufferPointer(),
        pID3DBlob_PixelShaderCode->GetBufferSize(),
        NULL,
        &gpID3D11PixelShader
    );
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreatePixelShader(): Failed with HRESULT: 0x%lX\n", hr);
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Pixel shader object created successfully\n");
    fclose(gpFile);

    // Set pixel shader in pipeline
    gpID3D11DeviceContext->PSSetShader(gpID3D11PixelShader, NULL, 0);
    
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Pixel shader set in pipeline\n");
    fclose(gpFile);

    // Define input layout (how vertex data is structured)
    D3D11_INPUT_ELEMENT_DESC D3D11InputElementDescLayout;
    ZeroMemory(&D3D11InputElementDescLayout, sizeof(D3D11_INPUT_ELEMENT_DESC));

    D3D11InputElementDescLayout.SemanticName = "POSITION";  // Matches shader input
    D3D11InputElementDescLayout.SemanticIndex = 0;  // First POSITION element
    D3D11InputElementDescLayout.Format = DXGI_FORMAT_R32G32_FLOAT;  // 2 floats
    D3D11InputElementDescLayout.InputSlot = 0;  // Vertex buffer slot
    D3D11InputElementDescLayout.AlignedByteOffset = 0;  // Start of vertex data
    D3D11InputElementDescLayout.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;  // Per-vertex data
    D3D11InputElementDescLayout.InstanceDataStepRate = 0;  // Not used for instancing

    // Create input layout object
    hr = gpID3D11Device->CreateInputLayout(
        &D3D11InputElementDescLayout,
        1,
        pID3DBlob_VertexShaderCode->GetBufferPointer(),
        pID3DBlob_VertexShaderCode->GetBufferSize(),
        &gpID3D11InputLayout
    );
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateInputLayout(): Failed\n");
        fclose(gpFile);
        gpFile = NULL;

        pID3DBlob_VertexShaderCode->Release();
        pID3DBlob_VertexShaderCode = NULL;

        pID3DBlob_PixelShaderCode->Release();
        pID3DBlob_PixelShaderCode = NULL;

        return hr;
    }

    // Set input layout in pipeline
    gpID3D11DeviceContext->IASetInputLayout(gpID3D11InputLayout);

    // Release shader compilation blobs (no longer needed)
    if(pID3DBlob_VertexShaderCode)
    {
        pID3DBlob_VertexShaderCode->Release();
        pID3DBlob_VertexShaderCode = NULL;
    }

    if(pID3DBlob_PixelShaderCode)
    {
        pID3DBlob_PixelShaderCode->Release();
        pID3DBlob_PixelShaderCode = NULL;
    }
    
    // Define triangle vertex positions (3 vertices, 3 floats each for X,Y,Z)
    // Arranged in clockwise order when viewed from front
    const float line_position[] = {-1.0f, -1.0f,
                                    -0.5f, 1.0f,
                                    0.5f, -1.0f,
                                    1.0f, 1.0f};
	    
    // Create vertex buffer descriptor
    D3D11_BUFFER_DESC D3D11BufferDesc;
    ZeroMemory(&D3D11BufferDesc, sizeof(D3D11_BUFFER_DESC));
    D3D11BufferDesc.Usage = D3D11_USAGE_DEFAULT;  // GPU read-only, CPU write-once
    D3D11BufferDesc.ByteWidth = sizeof(float)*_ARRAYSIZE(line_position);
    D3D11BufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;  // Use as vertex buffer
    D3D11BufferDesc.CPUAccessFlags = 0;  // No CPU access after creation
    D3D11BufferDesc.MiscFlags = 0;
    
    // Initialize buffer with vertex data
    D3D11_SUBRESOURCE_DATA D3D11SubresourceData;
    ZeroMemory(&D3D11SubresourceData, sizeof(D3D11_SUBRESOURCE_DATA));
    D3D11SubresourceData.pSysMem = line_position;  // Pointer to vertex data
    
    // Create GPU vertex buffer
    hr = gpID3D11Device -> CreateBuffer(&D3D11BufferDesc, &D3D11SubresourceData, &gpID3D11Buffer_positionBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Position Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // Create constant buffer for hull shader
    ZeroMemory((void*)&D3D11BufferDesc, sizeof(D3D11BufferDesc));
    D3D11BufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    D3D11BufferDesc.ByteWidth = sizeof(CBuffer_Hull_Shader);
    D3D11BufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    D3D11BufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    hr = gpID3D11Device->CreateBuffer(&D3D11BufferDesc, NULL, &gpID3D11Buffer_constantBuffer_HullShader);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Hull Shader Constant Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    gpID3D11DeviceContext->HSSetConstantBuffers(0, 1, &gpID3D11Buffer_constantBuffer_HullShader);

    // Create constant buffer for domain shader
    ZeroMemory((void*)&D3D11BufferDesc, sizeof(D3D11BufferDesc));
    D3D11BufferDesc.Usage = D3D11_USAGE_DEFAULT;
    D3D11BufferDesc.ByteWidth = sizeof(CBuffer_Domain_Shader);
    D3D11BufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    hr = gpID3D11Device->CreateBuffer(&D3D11BufferDesc, NULL, &gpID3D11Buffer_constantBuffer_DomainShader);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Domain Shader Constant Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    gpID3D11DeviceContext->DSSetConstantBuffers(0, 1, &gpID3D11Buffer_constantBuffer_DomainShader);

    // Create constant buffer for pixel shader
    ZeroMemory((void*)&D3D11BufferDesc, sizeof(D3D11BufferDesc));
    D3D11BufferDesc.Usage = D3D11_USAGE_DEFAULT;
    D3D11BufferDesc.ByteWidth = sizeof(CBuffer_Pixel_Shader);
    D3D11BufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    hr = gpID3D11Device->CreateBuffer(&D3D11BufferDesc, NULL, &gpID3D11Buffer_constantBuffer_PixelShader);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Pixel Shader Constant Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    gpID3D11DeviceContext->PSSetConstantBuffers(0, 1, &gpID3D11Buffer_constantBuffer_PixelShader);

    // Initialize projection matrix
    perspectiveProjectionMatrix = XMMatrixIdentity();

    // Set clear color to blue (RGBA)
    clearColor[0] = 0.0f;
    clearColor[1] = 0.0f;
    clearColor[2] = 0.0f;
    clearColor[3] = 1.0f;   

    // Initialize viewport and projection matrix
    hr = resize(WIN_WIDTH, WIN_HEIGHT);
    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "resize(): Failed\n");
        fclose(gpFile);
        return hr;
    }
    
	return 0;
}

// Print DirectX adapter information to log file
void printDXInfo(void)
{
    // Local variables
    IDXGIFactory *pIDXGIFactory = NULL;  // DXGI factory for GPU enumeration
    IDXGIAdapter *pIDXGIAdapter = NULL;  // GPU adapter
    DXGI_ADAPTER_DESC dxgiAdapterDesc;  // GPU information
    HRESULT hr = S_OK;
    char str[255];  // GPU name buffer
    UINT adapterIndex = 0;  // GPU index

    // Create DXGI factory
    hr = CreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&pIDXGIFactory);

    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "CreateDXGIFactory() Failed For %d \n", hr);
        fclose(gpFile);
        goto cleanup;
    }
    
    // Enumerate first GPU adapter
    if(pIDXGIFactory -> EnumAdapters(adapterIndex, &pIDXGIAdapter) != DXGI_ERROR_NOT_FOUND)
    {
        ZeroMemory(&dxgiAdapterDesc, sizeof(DXGI_ADAPTER_DESC));
        pIDXGIAdapter -> GetDesc(&dxgiAdapterDesc);

        // Convert GPU name
        WideCharToMultiByte(CP_ACP, 0, dxgiAdapterDesc.Description, 255, str, 255, NULL, NULL);

        fprintf(gpFile, "\nADAPTER [%u]\n", adapterIndex);
        fprintf(gpFile, "------------------------------------------------------------\n");
        fprintf(gpFile, "  GPU Name           : %s\n", str);
        fprintf(gpFile, "  Vendor ID          : 0x%04x\n", dxgiAdapterDesc.VendorId);
        fprintf(gpFile, "  Device ID          : 0x%04x\n", dxgiAdapterDesc.DeviceId);
        fprintf(gpFile, "  Subsystem ID       : 0x%04x\n", dxgiAdapterDesc.SubSysId);
        fprintf(gpFile, "  Revision           : %u\n", dxgiAdapterDesc.Revision);
        
        fprintf(gpFile, "\n  --- VRAM Details ---\n");
        fprintf(gpFile, "  Dedicated Video Memory  : %I64d Bytes\n", (__int64)dxgiAdapterDesc.DedicatedVideoMemory);
        fprintf(gpFile, "  Dedicated Video Memory  : %d GB\n", (int)ceil(dxgiAdapterDesc.DedicatedVideoMemory / 1024.0f / 1024.0f / 1024.0f));
        
        fprintf(gpFile, "  Dedicated System Memory : %I64d Bytes\n", (__int64)dxgiAdapterDesc.DedicatedSystemMemory);
        fprintf(gpFile, "  Dedicated System Memory : %d GB\n", (int)ceil(dxgiAdapterDesc.DedicatedSystemMemory / 1024.0f / 1024.0f / 1024.0f));
        
        fprintf(gpFile, "  Shared System Memory    : %I64d Bytes\n", (__int64)dxgiAdapterDesc.SharedSystemMemory);
        fprintf(gpFile, "  Shared System Memory    : %d GB\n", (int)ceil(dxgiAdapterDesc.SharedSystemMemory / 1024.0f / 1024.0f / 1024.0f));
        fprintf(gpFile, "------------------------------------------------------------\n\n");
        fclose(gpFile);
    }
    else {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "IDXGIFactory->EnumAdapters() Failed For %d \n", adapterIndex);
        fclose(gpFile);
        goto cleanup;
    }

cleanup:
    if(pIDXGIAdapter)
    {
        pIDXGIAdapter -> Release();
        pIDXGIAdapter = NULL;
    }

    if(pIDXGIFactory)
    {
        pIDXGIFactory -> Release();
        pIDXGIFactory = NULL;
    }

    return;
}

// Handle window resize and update projection matrix
HRESULT resize(int width, int height)
{
    // Release old render target
    if(gpID3D11RenderTargetView)
    {
        gpID3D11RenderTargetView -> Release();
        gpID3D11RenderTargetView = NULL;
    }

    if(gpID3D11DepthStencilView)
    {
        gpID3D11DepthStencilView->Release();
        gpID3D11DepthStencilView = NULL;
    }

    D3D11_TEXTURE2D_DESC textureDescriptor = {};
    ZeroMemory((void *)&textureDescriptor, sizeof(D3D11_TEXTURE2D_DESC));

    textureDescriptor.Width = width;
    textureDescriptor.Height = height;

    // As we are using it for depth, so there is no texture data, hence using 1.
    textureDescriptor.ArraySize = 1;

    // As we are using it for depth, hence using 1.
    textureDescriptor.MipLevels = 1;

    // Try between 1 to 4
    textureDescriptor.SampleDesc.Count = 1;

    // As we have SampleDesc.Count = 4. If its 1, then use 0.
    textureDescriptor.SampleDesc.Quality = 0;

    textureDescriptor.Format = DXGI_FORMAT_D32_FLOAT;
    textureDescriptor.Usage = D3D11_USAGE_DEFAULT;
    textureDescriptor.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    textureDescriptor.CPUAccessFlags = 0;
    textureDescriptor.MiscFlags = 0;

    ID3D11Texture2D *depthTextureBuffer = NULL;
    hr =  gpID3D11Device->CreateTexture2D(&textureDescriptor, NULL, &depthTextureBuffer);

    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "CreateTexture2D(): Failed\n");
        fclose(gpFile);
        return hr;
    }

    D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDescriptor = {};
    ZeroMemory((void *)&depthStencilViewDescriptor, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));

    depthStencilViewDescriptor.Format = DXGI_FORMAT_D32_FLOAT;
    depthStencilViewDescriptor.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMS;

    hr = gpID3D11Device->CreateDepthStencilView(depthTextureBuffer, &depthStencilViewDescriptor, &gpID3D11DepthStencilView);

    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "CreateDepthStencilView(): Failed\n");
        fclose(gpFile);
        return hr;
    }

    // Resize swap chain buffers to new dimensions
    gpIDXGISwapChain -> ResizeBuffers(1, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
    
    // Get back buffer from swap chain
    ID3D11Texture2D *pID3D11Texture2D_backBuffer = NULL;
    gpIDXGISwapChain -> GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pID3D11Texture2D_backBuffer);

    // Create render target view from back buffer
    hr = gpID3D11Device -> CreateRenderTargetView(pID3D11Texture2D_backBuffer, NULL, &gpID3D11RenderTargetView);

    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "CreateRenderTargetView(): Failed\n");
        fclose(gpFile);
        
        pID3D11Texture2D_backBuffer -> Release();
        pID3D11Texture2D_backBuffer = NULL;
        
        return hr;
    }
    
    // Release back buffer reference (render target view holds reference)
    pID3D11Texture2D_backBuffer -> Release();
    pID3D11Texture2D_backBuffer = NULL;

    // Set render target for output merger stage
    gpID3D11DeviceContext -> OMSetRenderTargets(1, &gpID3D11RenderTargetView, gpID3D11DepthStencilView);
    
    // Configure viewport (maps normalized device coordinates to screen)
    D3D11_VIEWPORT d3d11Viewport;
    ZeroMemory((void*) &d3d11Viewport, sizeof(D3D11_VIEWPORT));
    
    d3d11Viewport.TopLeftX = 0.0f;
    d3d11Viewport.TopLeftY = 0.0f;
    d3d11Viewport.Width = (FLOAT)width;
    d3d11Viewport.Height = (FLOAT)height;
    d3d11Viewport.MinDepth = 0.0f;  // Near plane
    d3d11Viewport.MaxDepth = 1.0f;  // Far plane

    // Set viewport in rasterizer stage
    gpID3D11DeviceContext -> RSSetViewports(1, &d3d11Viewport);

    // Update perspective projection matrix based on new aspect ratio
    perspectiveProjectionMatrix = XMMatrixPerspectiveFovLH(
        XMConvertToRadians(45.0f),  // 45 degree field of view
        (FLOAT)width / (FLOAT)height,  // Aspect ratio
        0.1f,  // Near plane
        100.0f  // Far plane
    );

    return S_OK;
}

// Render a frame
void display(void)
{
    // Clear render target to background color
    gpID3D11DeviceContext -> ClearRenderTargetView(gpID3D11RenderTargetView, (FLOAT*)clearColor);
    gpID3D11DeviceContext->ClearDepthStencilView(gpID3D11DepthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);

    // Set vertex buffer for input assembler
    UINT stride = sizeof(float) * 2;  // 2 floats per vertex (X,Y)
    UINT offset = 0;  // Start at beginning of buffer
    gpID3D11DeviceContext -> IASetVertexBuffers(0, 1, &gpID3D11Buffer_positionBuffer, &stride, &offset);

    // Set input layout
    gpID3D11DeviceContext->IASetInputLayout(gpID3D11InputLayout);

    // Set primitive topology to patches with 4 control points
    gpID3D11DeviceContext -> IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_4_CONTROL_POINT_PATCHLIST);
    
    // Build transformation matrices
    XMMATRIX worldMatrix = XMMatrixIdentity();  // Object-to-world transformation
    XMMATRIX viewMatrix = XMMatrixIdentity();  // World-to-camera transformation
    XMMATRIX wvpMatrix = XMMatrixIdentity();  // Combined transformation

    // Translate 4 units away from camera
    worldMatrix = XMMatrixTranslation(0.0f, 0.0f, 4.0f);

    // Combine transformations: World * View * Projection
    wvpMatrix = worldMatrix * viewMatrix * perspectiveProjectionMatrix;

    // Determine line color based on colorKey
    XMVECTOR lineColor = XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f);  // Default green
    switch(colorKey)
    {
        case 'R':
            lineColor = XMVectorSet(1.0f, 0.0f, 0.0f, 1.0f);
            break;
        case 'G':
            lineColor = XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f);
            break;
        case 'B':
            lineColor = XMVectorSet(0.0f, 0.0f, 1.0f, 1.0f);
            break;
        case 'Y':
            lineColor = XMVectorSet(1.0f, 1.0f, 0.0f, 1.0f);
            break;
        case 'C':
            lineColor = XMVectorSet(0.0f, 1.0f, 1.0f, 1.0f);
            break;
        case 'M':
            lineColor = XMVectorSet(1.0f, 0.0f, 1.0f, 1.0f);
            break;
        default:
            lineColor = XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f);
            break;
    }

    // Update constant buffer for domain shader
    CBuffer_Domain_Shader cBufferDomainShader;
    ZeroMemory((void*)&cBufferDomainShader, sizeof(CBuffer_Domain_Shader));
    cBufferDomainShader.worldViewProjectionMatrix = wvpMatrix;
    gpID3D11DeviceContext->UpdateSubresource(gpID3D11Buffer_constantBuffer_DomainShader, 0, NULL, &cBufferDomainShader, 0, 0);

    // Update constant buffer for hull shader (using Map/Unmap for DYNAMIC buffer)
    CBuffer_Hull_Shader cBufferHullShader;
    ZeroMemory((void*)&cBufferHullShader, sizeof(CBuffer_Hull_Shader));
    cBufferHullShader.hull_Constant_Function_Param = XMVectorSet(1, (float)uiNoOfLineSegments, 0, 0);
    
    D3D11_MAPPED_SUBRESOURCE mappedResource;
    HRESULT hr;
    hr = gpID3D11DeviceContext->Map(gpID3D11Buffer_constantBuffer_HullShader, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
    if(SUCCEEDED(hr))
    {
        memcpy(mappedResource.pData, &cBufferHullShader, sizeof(CBuffer_Hull_Shader));
        gpID3D11DeviceContext->Unmap(gpID3D11Buffer_constantBuffer_HullShader, 0);
    }

    // Update constant buffer for pixel shader
    CBuffer_Pixel_Shader cBufferPixelShader;
    ZeroMemory((void*)&cBufferPixelShader, sizeof(CBuffer_Pixel_Shader));
    cBufferPixelShader.lineColor = lineColor;
    gpID3D11DeviceContext->UpdateSubresource(gpID3D11Buffer_constantBuffer_PixelShader, 0, NULL, &cBufferPixelShader, 0, 0);

    // Update window title with tessellation level
    TCHAR str[255];
    wsprintf(str, TEXT("DirectX11 Yashraj Gaikwad : [No. of Line Segments = %d]"), uiNoOfLineSegments);
    SetWindowText(hwnd, str);

    // Draw 4 vertices as patch
    gpID3D11DeviceContext -> Draw(4, 0);

    // Present rendered frame to screen
    gpIDXGISwapChain -> Present(0, 0);
}

void update(void)
{
}

// Cleanup and release all DirectX resources
void uninitialize(void)
{
    // Release constant buffers
    if(gpID3D11Buffer_constantBuffer_DomainShader)
    {
        gpID3D11Buffer_constantBuffer_DomainShader -> Release();
        gpID3D11Buffer_constantBuffer_DomainShader = NULL;
    }

    if(gpID3D11Buffer_constantBuffer_HullShader)
    {
        gpID3D11Buffer_constantBuffer_HullShader -> Release();
        gpID3D11Buffer_constantBuffer_HullShader = NULL;
    }

    if(gpID3D11Buffer_constantBuffer_PixelShader)
    {
        gpID3D11Buffer_constantBuffer_PixelShader -> Release();
        gpID3D11Buffer_constantBuffer_PixelShader = NULL;
    }

    // Release vertex position buffer
    if(gpID3D11Buffer_positionBuffer)
    {
        gpID3D11Buffer_positionBuffer -> Release();
        gpID3D11Buffer_positionBuffer = NULL;
    }
    
    if(gpID3D11DepthStencilView != NULL)
    {
        gpID3D11DepthStencilView->Release();
        gpID3D11DepthStencilView = NULL;
    }

    // Release render target view
    if(gpID3D11RenderTargetView)
    {
        gpID3D11RenderTargetView -> Release();
        gpID3D11RenderTargetView = NULL;
    }

    // Release input layout
    if(gpID3D11InputLayout)
    {
        gpID3D11InputLayout -> Release();
        gpID3D11InputLayout = NULL;
    }

    // Release domain shader
    if(gpID3D11DomainShader)
    {
        gpID3D11DomainShader -> Release();
        gpID3D11DomainShader = NULL;
    }

    // Release hull shader
    if(gpID3D11HullShader)
    {
        gpID3D11HullShader -> Release();
        gpID3D11HullShader = NULL;
    }

    // Release pixel shader
    if(gpID3D11PixelShader)
    {
        gpID3D11PixelShader -> Release();
        gpID3D11PixelShader = NULL;
    }

    // Release vertex shader
    if(gpID3D11VertexShader)
    {
        gpID3D11VertexShader -> Release();
        gpID3D11VertexShader = NULL;
    }

    // Release device context (GPU command queue)
    if(gpID3D11DeviceContext)
    {
        gpID3D11DeviceContext -> Release();
        gpID3D11DeviceContext = NULL;
    }

    // Release swap chain (front/back buffers)
    if(gpIDXGISwapChain)
    {
        gpIDXGISwapChain -> Release();
        gpIDXGISwapChain = NULL;
    }
    
    // Release GPU device
    if(gpID3D11Device)
    {
        gpID3D11Device -> Release();
        gpID3D11Device = NULL;
    }
    
    // Close log file
    if (gpFile)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "\nProgram Exited Successfully \n");
        fclose(gpFile);
        gpFile = NULL;
    }

}