// DirectX11 Triangle Rendering Application
#define UNICODE

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>   // for ceil() last used in hpp
#include "D3D.h"
#include "Sphere.h"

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
#pragma comment(lib,"Sphere.lib")

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void toggleFullscreen(void);

// DirectX11 GPU resources
IDXGISwapChain* gpIDXGISwapChain = NULL;  // Manages front/back buffers
ID3D11Device* gpID3D11Device = NULL;  // GPU device for resource creation
ID3D11DeviceContext* gpID3D11DeviceContext = NULL;  // GPU command queue
ID3D11RenderTargetView* gpID3D11RenderTargetView = NULL;  // Render target
ID3D11DepthStencilView *gpID3D11DepthStencilView = NULL;

// Shader objects - Per Vertex
ID3D11VertexShader *gpID3D11VertexShader_PV = NULL;  // Per-vertex vertex shader
ID3D11PixelShader *gpID3D11PixelShader_PV = NULL;  // Per-vertex pixel shader

// Shader objects - Per Fragment
ID3D11VertexShader *gpID3D11VertexShader_PF = NULL;  // Per-fragment vertex shader
ID3D11PixelShader *gpID3D11PixelShader_PF = NULL;  // Per-fragment pixel shader

// Current active shaders
ID3D11VertexShader *gpID3D11VertexShader = NULL;  // Current vertex shader
ID3D11PixelShader *gpID3D11PixelShader = NULL;  // Current pixel shader

// GPU buffers
ID3D11Buffer *gpID3D11Buffer_positionBuffer = NULL;  // Vertex position data
ID3D11Buffer *gpID3D11Buffer_normalBuffer = NULL;  // Vertex color data
ID3D11Buffer *gpID3D11Buffer_constantBuffer = NULL;  // Constant buffer (uniforms)
ID3D11InputLayout *gpID3D11InputLayout = NULL;  // Vertex input layout

// Rasterizer state
ID3D11RasterizerState *gpID3D11RasterizerState = NULL;  // Rasterizer state

// Sphere Buffers
ID3D11Buffer *gpID3D11Buffer_IndexBuffer = NULL;

float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];
unsigned int gNumElements;
unsigned int gNumVertices;

// Constant buffer structure matching shader cbuffer
struct cbuffer
{
    XMMATRIX uMMatrix;
    XMMATRIX uVMatrix;
    XMMATRIX uPMatrix;
    XMVECTOR uLA;
    XMVECTOR uLD;
    XMVECTOR uLS;
    XMVECTOR uKA;
    XMVECTOR uKD;
    XMVECTOR uKS;
    XMVECTOR uLightPosition;
    float uMaterialShininess;
    unsigned int uLightKeyPressed;
};

// Transformation matrices
XMMATRIX perspectiveProjectionMatrix;  // Perspective projection matrix

// Rendering state
float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};  // Clear color (RGBA)

float lightAmbient[] = { 0.0f, 0.0f, 0.0f, 1.0f };
float lightDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
float lightSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
float lightPosition[] = { 100.0f, 100.0f, -100.0f, 1.0f };

float materialAmbient[] = { 0.0f, 0.0f, 0.0f, 1.0f };
float materialDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
float materialSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
float materialShininess = 50.0f;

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

// Lighting modes
BOOL bLight = FALSE;
BOOL bPerVertexLight = FALSE;
BOOL bPerFragmentLight = FALSE;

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

        case 'L':
        case 'l':
            bLight = !bLight;
            break;

        case 'V':
        case 'v':
            bPerVertexLight = !bPerVertexLight;
            bPerFragmentLight = FALSE;
            break;

        case 'P':
        case 'p':
            bPerFragmentLight = !bPerFragmentLight;
            bPerVertexLight = FALSE;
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
    
    fprintf(gpFile, "initialize(): Starting\n");
    fflush(gpFile);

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
    
    fprintf(gpFile, "initialize(): D3D11CreateDeviceAndSwapChain() succeeded\n");
    fflush(gpFile);
    
    // print DX Info
    fprintf(gpFile, "initialize(): Calling printDXInfo()\n");
    fflush(gpFile);
	printDXInfo();
    fprintf(gpFile, "initialize(): printDXInfo() returned\n");
    fflush(gpFile);
    
    fprintf(gpFile, "initialize(): Starting shader compilation\n");
    fflush(gpFile);

    // Per-Vertex Lighting Vertex Shader
    const char* PV_vertexShaderSourceCode = 
    "cbuffer ConstBuffer\n"\
    "{\n"\
    "   float4x4 uMMatrix;" \
    "   float4x4 uVMatrix;" \
    "   float4x4 uPMatrix;" \
    "   float4 uLA;" \
    "   float4 uLD;" \
    "   float4 uLS;" \
    "   float4 uKA;" \
    "   float4 uKD;" \
    "   float4 uKS;" \
    "   float4 uLightPosition;" \
    "   float uMaterialShininess;" \
    "   uint uLightKeyPressed;" \
    "}\n"\
    
    "struct Vertex_Output\n"\
    "{\n"\
    "    float4 position : SV_POSITION;\n"\
    "    float3 out_phong_ads_light : COLOR;\n"\
    "};\n"\
    
    "Vertex_Output main(float4 aPosition : POSITION, float3 aNormal : NORMAL)\n"\
    "{\n"\
    "    Vertex_Output vertex_output;\n"\
    "    vertex_output.position = mul(uPMatrix, mul(uVMatrix, mul(uMMatrix, aPosition)));\n"\
    
    "    if(uLightKeyPressed == 1)" \
    "    {" \
    "        float4 eyeCoordinates = mul(uVMatrix, mul(uMMatrix, aPosition));" \
    "        float4x4 normalMatrix = mul(uVMatrix, uMMatrix);" \
    "        float3 transformedNormal = normalize(mul((float3x3)normalMatrix, aNormal));" \
    "        float3 lightDirection = normalize((uLightPosition - eyeCoordinates).xyz);" \
    "        float3 ambientLight = uLA.xyz * uKA.xyz;" \
    "        float3 diffuseLight = uLD.xyz * uKD.xyz * max(dot(lightDirection, transformedNormal), 0.0);" \
    "        float3 reflectionVector = reflect(-lightDirection, transformedNormal);" \
    "        float3 viewerVector = normalize(-eyeCoordinates.xyz);" \
    "        float3 specularLight = uLS.xyz * uKS.xyz * pow(max(dot(reflectionVector, viewerVector), 0.0), uMaterialShininess);" \
    "        vertex_output.out_phong_ads_light = ambientLight + diffuseLight + specularLight;" \
    "    }" \
    "    else" \
    "    {" \
    "        vertex_output.out_phong_ads_light = float3(1.0, 1.0, 1.0);" \
    "    }" \
    
    "    return vertex_output;\n"\
    "}\n";

    // Shader compilation blobs (binary large objects)
    ID3DBlob* pID3DBlob_VertexShaderCode = NULL;  // Compiled shader bytecode
    ID3DBlob* pID3DBlob_error = NULL;  // Compilation error messages

    // Compile per-vertex vertex shader
    hr = D3DCompile(PV_vertexShaderSourceCode, lstrlenA(PV_vertexShaderSourceCode)+1, "VS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "vs_5_0", 0, 0, &pID3DBlob_VertexShaderCode, &pID3DBlob_error);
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
    fprintf(gpFile, "initialize(): PV Vertex Shader compiled successfully\n");
    fflush(gpFile);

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
    fprintf(gpFile, "initialize(): PV Vertex Shader created successfully\n");
    fflush(gpFile);

    // Set vertex shader in pipeline
    gpID3D11DeviceContext->VSSetShader(gpID3D11VertexShader, NULL, 0);

    // Per-Vertex Lighting Pixel Shader
    // Simply outputs the pre-calculated lighting from vertex shader
    const char* PV_pixelShaderSourceCode = 
    "struct Vertex_Output\n"\
    "{\n"\
    "    float4 position : SV_POSITION;\n"\
    "    float3 out_phong_ads_light : COLOR;\n"\
    "};\n"\
    
    "float4 main(Vertex_Output input) : SV_TARGET\n"\
    "{\n"\
    "    return float4(input.out_phong_ads_light, 1.0f);\n"\
    "}\n";
    // Shader compilation blobs (binary large objects)
    ID3DBlob* pID3DBlob_PixelShaderCode = NULL;
    pID3DBlob_error = NULL;

    // Compile per-vertex pixel shader
    hr = D3DCompile(PV_pixelShaderSourceCode, lstrlenA(PV_pixelShaderSourceCode)+1, "PS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "ps_5_0", 0, 0, &pID3DBlob_PixelShaderCode, &pID3DBlob_error);
    if(FAILED(hr))
    {
        if(pID3DBlob_error)
        {
            fopen_s(&gpFile, LogFileName, "a+");
            fprintf(gpFile, "D3DCompile(): Failed For Pixel Shader: %s\n", (char*)pID3DBlob_error->GetBufferPointer());
            fclose(gpFile);
            
            gpFile = NULL;
            pID3DBlob_error -> Release();
            pID3DBlob_error = NULL;

            return hr;
        }
    }
    fprintf(gpFile, "initialize(): PV Pixel Shader compiled successfully\n");
    fflush(gpFile);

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
        fprintf(gpFile, "ID3D11Device::CreatePixelShader(): Failed\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }
    fprintf(gpFile, "initialize(): PV Pixel Shader created successfully\n");
    fflush(gpFile);

    // Set pixel shader in pipeline
    gpID3D11DeviceContext->PSSetShader(gpID3D11PixelShader, NULL, 0);

    // Store PV shaders
    gpID3D11VertexShader_PV = gpID3D11VertexShader;
    gpID3D11PixelShader_PV = gpID3D11PixelShader;

    // Per-Fragment Lighting Vertex Shader
    const char* PF_vertexShaderSourceCode = 
    "cbuffer ConstBuffer\n"\
    "{\n"\
    "   float4x4 uMMatrix;" \
    "   float4x4 uVMatrix;" \
    "   float4x4 uPMatrix;" \
    "   float4 uLA;" \
    "   float4 uLD;" \
    "   float4 uLS;" \
    "   float4 uKA;" \
    "   float4 uKD;" \
    "   float4 uKS;" \
    "   float4 uLightPosition;" \
    "   float uMaterialShininess;" \
    "   uint uLightKeyPressed;" \
    "}\n"\
    
    "struct Vertex_Output\n"\
    "{\n"\
    "    float4 position : SV_POSITION;\n"\
    "    float3 out_transformedNormal : NORMAL0;\n"\
    "    float3 out_lightDirection : NORMAL1;\n"\
    "    float3 out_viewerVector : NORMAL2;\n"\
    "};\n"\
    
    "Vertex_Output main(float4 aPosition : POSITION, float3 aNormal : NORMAL)\n"\
    "{\n"\
    "    Vertex_Output vertex_output;\n"\
    "    vertex_output.position = mul(uPMatrix, mul(uVMatrix, mul(uMMatrix, aPosition)));\n"\
    
    "    if(uLightKeyPressed == 2)" \
    "    {" \
    "        float4 eyeCoordinates = mul(uVMatrix, mul(uMMatrix, aPosition));" \
    "        float4x4 normalMatrix = mul(uVMatrix, uMMatrix);" \
    "        vertex_output.out_transformedNormal = mul((float3x3)normalMatrix, aNormal);" \
    "        vertex_output.out_lightDirection = uLightPosition.xyz - eyeCoordinates.xyz;" \
    "        vertex_output.out_viewerVector = -eyeCoordinates.xyz;" \
    "    }" \
    
    "    return vertex_output;\n"\
    "}\n";

    // Compile per-fragment vertex shader
    hr = D3DCompile(PF_vertexShaderSourceCode, lstrlenA(PF_vertexShaderSourceCode)+1, "VS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "vs_5_0", 0, 0, &pID3DBlob_VertexShaderCode, &pID3DBlob_error);
    if(FAILED(hr))
    {
        if(pID3DBlob_error)
        {
            fopen_s(&gpFile, LogFileName, "a+");
            fprintf(gpFile, "D3DCompile(): Failed For PF Vertex Shader: %s\n", (char*)pID3DBlob_error->GetBufferPointer());
            fclose(gpFile);
            gpFile = NULL;
            pID3DBlob_error -> Release();
            pID3DBlob_error = NULL;
            return hr;
        }
    }
    fprintf(gpFile, "initialize(): PF Vertex Shader compiled successfully\n");
    fflush(gpFile);

    // Create PF vertex shader object
    hr = gpID3D11Device->CreateVertexShader(
        pID3DBlob_VertexShaderCode->GetBufferPointer(),
        pID3DBlob_VertexShaderCode->GetBufferSize(),
        NULL,
        &gpID3D11VertexShader_PF
    );
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateVertexShader() PF: Failed\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }
    fprintf(gpFile, "initialize(): PF Vertex Shader created successfully\n");
    fflush(gpFile);

    // Store PF vertex shader code for input layout creation (before releasing)
    ID3DBlob* pID3DBlob_VertexShaderCode_PF = pID3DBlob_VertexShaderCode;

    pID3DBlob_VertexShaderCode->Release();
    pID3DBlob_VertexShaderCode = NULL;

    // Per-Fragment Lighting Pixel Shader
    const char* PF_pixelShaderSourceCode = 
    "cbuffer ConstBuffer\n"\
    "{\n"\
    "   float4x4 uMMatrix;" \
    "   float4x4 uVMatrix;" \
    "   float4x4 uPMatrix;" \
    "   float4 uLA;" \
    "   float4 uLD;" \
    "   float4 uLS;" \
    "   float4 uKA;" \
    "   float4 uKD;" \
    "   float4 uKS;" \
    "   float4 uLightPosition;" \
    "   float uMaterialShininess;" \
    "   uint uLightKeyPressed;" \
    "}\n"\
    
    "struct Vertex_Output\n"\
    "{\n"\
    "    float4 position : SV_POSITION;\n"\
    "    float3 out_transformedNormal : NORMAL0;\n"\
    "    float3 out_lightDirection : NORMAL1;\n"\
    "    float3 out_viewerVector : NORMAL2;\n"\
    "};\n"\
    
    "float4 main(Vertex_Output input) : SV_TARGET\n"\
    "{\n"\
    "    float3 phong_ads_light = float3(1.0, 1.0, 1.0);" \
    
    "    if(uLightKeyPressed == 2)" \
    "    {" \
    "        float3 normalized_transformedNormal = normalize(input.out_transformedNormal);" \
    "        float3 normalized_lightDirection = normalize(input.out_lightDirection);" \
    "        float3 normalized_viewerVector = normalize(input.out_viewerVector);" \
    
    "        float3 ambientLight = uLA.xyz * uKA.xyz;" \
    "        float3 diffuseLight = uLD.xyz * uKD.xyz * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0);" \
    "        float3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal);" \
    "        float3 specularLight = uLS.xyz * uKS.xyz * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess);" \
    
    "        phong_ads_light = ambientLight + diffuseLight + specularLight;" \
    "    }" \
    
    "    return float4(phong_ads_light, 1.0f);\n"\
    "}\n";

    // Compile per-fragment pixel shader
    hr = D3DCompile(PF_pixelShaderSourceCode, lstrlenA(PF_pixelShaderSourceCode)+1, "PS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "ps_5_0", 0, 0, &pID3DBlob_PixelShaderCode, &pID3DBlob_error);
    if(FAILED(hr))
    {
        if(pID3DBlob_error)
        {
            fopen_s(&gpFile, LogFileName, "a+");
            fprintf(gpFile, "D3DCompile(): Failed For PF Pixel Shader: %s\n", (char*)pID3DBlob_error->GetBufferPointer());
            fclose(gpFile);
            gpFile = NULL;
            pID3DBlob_error -> Release();
            pID3DBlob_error = NULL;
            return hr;
        }
    }
    fprintf(gpFile, "initialize(): PF Pixel Shader compiled successfully\n");
    fflush(gpFile);

    // Create PF pixel shader object
    hr = gpID3D11Device->CreatePixelShader(
        pID3DBlob_PixelShaderCode->GetBufferPointer(),
        pID3DBlob_PixelShaderCode->GetBufferSize(),
        NULL,
        &gpID3D11PixelShader_PF
    );
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreatePixelShader() PF: Failed\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }
    fprintf(gpFile, "initialize(): PF Pixel Shader created successfully\n");
    fflush(gpFile);

    pID3DBlob_PixelShaderCode->Release();
    pID3DBlob_PixelShaderCode = NULL;

    // Set pixel shader in pipeline
    gpID3D11DeviceContext->PSSetShader(gpID3D11PixelShader_PF, NULL, 0);

    fprintf(gpFile, "initialize(): All shaders compiled and created successfully\n");
    fflush(gpFile);

    // Define input layout (how vertex data is structured)
    fprintf(gpFile, "initialize(): Creating input layout\n");
    fflush(gpFile);

    D3D11_INPUT_ELEMENT_DESC D3D11InputElementDescLayout[2];
    ZeroMemory((void*)D3D11InputElementDescLayout, sizeof(D3D11_INPUT_ELEMENT_DESC)*_ARRAYSIZE(D3D11InputElementDescLayout));

    // Position
    D3D11InputElementDescLayout[0].SemanticName = "POSITION";
    D3D11InputElementDescLayout[0].SemanticIndex = 0;
    D3D11InputElementDescLayout[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    D3D11InputElementDescLayout[0].InputSlot = 0;
    D3D11InputElementDescLayout[0].AlignedByteOffset = 0;
    D3D11InputElementDescLayout[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    D3D11InputElementDescLayout[0].InstanceDataStepRate = 0;

    // Normal
    D3D11InputElementDescLayout[1].SemanticName = "NORMAL";
    D3D11InputElementDescLayout[1].SemanticIndex = 0;
    D3D11InputElementDescLayout[1].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    D3D11InputElementDescLayout[1].InputSlot = 1;
    D3D11InputElementDescLayout[1].AlignedByteOffset = 0;
    D3D11InputElementDescLayout[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    D3D11InputElementDescLayout[1].InstanceDataStepRate = 0;

    // Create input layout object
    hr = gpID3D11Device->CreateInputLayout(
        D3D11InputElementDescLayout,
        _ARRAYSIZE(D3D11InputElementDescLayout),
        pID3DBlob_VertexShaderCode_PF->GetBufferPointer(),
        pID3DBlob_VertexShaderCode_PF->GetBufferSize(),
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

    fprintf(gpFile, "initialize(): Input layout created and set successfully\n");
    fflush(gpFile);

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
    getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices = getNumberOfSphereVertices();
    gNumElements = getNumberOfSphereElements();
    
    // Create vertex buffer descriptor
    D3D11_BUFFER_DESC D3D11BufferDesc_Position;
    ZeroMemory(&D3D11BufferDesc_Position, sizeof(D3D11_BUFFER_DESC));
    D3D11BufferDesc_Position.Usage = D3D11_USAGE_DEFAULT;  // GPU read-only, CPU write-once
    D3D11BufferDesc_Position.ByteWidth = gNumVertices * 3 * sizeof(float);
    D3D11BufferDesc_Position.BindFlags = D3D11_BIND_VERTEX_BUFFER;  // Use as vertex buffer
    D3D11BufferDesc_Position.CPUAccessFlags = 0;  // No CPU access after creation
    D3D11BufferDesc_Position.MiscFlags = 0;
    
    // Initialize buffer with vertex data
    D3D11_SUBRESOURCE_DATA D3D11SubresourceData_Position;
    ZeroMemory(&D3D11SubresourceData_Position, sizeof(D3D11_SUBRESOURCE_DATA));
    D3D11SubresourceData_Position.pSysMem = sphere_vertices;  // Pointer to vertex data
    
    // Create GPU vertex buffer
    hr = gpID3D11Device -> CreateBuffer(&D3D11BufferDesc_Position, &D3D11SubresourceData_Position, &gpID3D11Buffer_positionBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Position Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // Color Buffer
    // Create vertex buffer descriptor
    D3D11_BUFFER_DESC D3D11BufferDesc_Color;
    ZeroMemory(&D3D11BufferDesc_Color, sizeof(D3D11_BUFFER_DESC));
    D3D11BufferDesc_Color.Usage = D3D11_USAGE_DEFAULT;  // GPU read-only, CPU write-once
    D3D11BufferDesc_Color.ByteWidth = gNumVertices * 3 * sizeof(float);
    D3D11BufferDesc_Color.BindFlags = D3D11_BIND_VERTEX_BUFFER;  // Use as vertex buffer

    // Initialize buffer with vertex data
    D3D11_SUBRESOURCE_DATA D3D11SubresourceData_Color;
    ZeroMemory(&D3D11SubresourceData_Color, sizeof(D3D11_SUBRESOURCE_DATA));
    D3D11SubresourceData_Color.pSysMem = sphere_normals;  // Pointer to vertex data
    
    // Create GPU vertex buffer
    hr = gpID3D11Device -> CreateBuffer(&D3D11BufferDesc_Color, &D3D11SubresourceData_Color, &gpID3D11Buffer_normalBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Color Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // create index buffer
    D3D11_BUFFER_DESC D3D11BufferDesc_Index;
	ZeroMemory(&D3D11BufferDesc_Index, sizeof(D3D11_BUFFER_DESC));
	D3D11BufferDesc_Index.Usage = D3D11_USAGE_DEFAULT;
	D3D11BufferDesc_Index.ByteWidth = gNumElements * sizeof(short);
	D3D11BufferDesc_Index.BindFlags = D3D11_BIND_INDEX_BUFFER;
	
    D3D11_SUBRESOURCE_DATA D3D11SubresourceData_Index;
	ZeroMemory((void*)&D3D11SubresourceData_Index, sizeof(D3D11_SUBRESOURCE_DATA));
	D3D11SubresourceData_Index.pSysMem = sphere_elements;
	hr = gpID3D11Device->CreateBuffer(&D3D11BufferDesc_Index, &D3D11SubresourceData_Index, &gpID3D11Buffer_IndexBuffer);
	if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Constant Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // Create constant buffer descriptor (for shader uniforms)
    ZeroMemory((void*)&D3D11BufferDesc_Position, sizeof(D3D11BufferDesc_Position));
    D3D11BufferDesc_Position.Usage = D3D11_USAGE_DEFAULT;  // GPU read-only
    D3D11BufferDesc_Position.ByteWidth = sizeof(cbuffer);  // Size of constant buffer struct
    D3D11BufferDesc_Position.BindFlags = D3D11_BIND_CONSTANT_BUFFER;  // Use as constant buffer

    // Create GPU constant buffer
    hr = gpID3D11Device->CreateBuffer(&D3D11BufferDesc_Position, NULL, &gpID3D11Buffer_constantBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Constant Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // Bind constant buffer to vertex shader slot 0
    gpID3D11DeviceContext->VSSetConstantBuffers(0, 1, &gpID3D11Buffer_constantBuffer);

    // Bind constant buffer to pixel shader slot 0
    gpID3D11DeviceContext->PSSetConstantBuffers(0, 1, &gpID3D11Buffer_constantBuffer);

    // Set Rasterizer state to disable backface culling
    gpID3D11DeviceContext->RSSetState(gpID3D11RasterizerState);

    D3D11_RASTERIZER_DESC d3d11RasterizerDesc;
    ZeroMemory(&d3d11RasterizerDesc, sizeof(D3D11_RASTERIZER_DESC));
    d3d11RasterizerDesc.AntialiasedLineEnable = FALSE;
    d3d11RasterizerDesc.CullMode = D3D11_CULL_NONE;
    d3d11RasterizerDesc.FillMode = D3D11_FILL_SOLID;
    d3d11RasterizerDesc.DepthBias = FALSE;  // eg. render the shadow before the ground
    d3d11RasterizerDesc.DepthBiasClamp = 0.0f;  // animation of shadow
    d3d11RasterizerDesc.DepthClipEnable = TRUE;
    d3d11RasterizerDesc.FrontCounterClockwise = FALSE;  // because direct3d is clockwise
    d3d11RasterizerDesc.MultisampleEnable = FALSE;
    d3d11RasterizerDesc.ScissorEnable = FALSE;
    d3d11RasterizerDesc.SlopeScaledDepthBias = 0.0f;

    hr = gpID3D11Device -> CreateRasterizerState(&d3d11RasterizerDesc, &gpID3D11RasterizerState);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateRasterizerState(): Failed\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }
    
    // set above rasterizer state to pipeline
    gpID3D11DeviceContext -> RSSetState(gpID3D11RasterizerState);
    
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
    
    fprintf(gpFile, "initialize(): resize() succeeded\n");
    fprintf(gpFile, "initialize(): Completed successfully\n");
    fflush(gpFile);
    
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
        fprintf(gpFile, "  Dedicated Video Memory  : %.2f GB\n", (float)dxgiAdapterDesc.DedicatedVideoMemory / 1024.0f / 1024.0f / 1024.0f);
        
        fprintf(gpFile, "  Dedicated System Memory : %I64d Bytes\n", (__int64)dxgiAdapterDesc.DedicatedSystemMemory);
        fprintf(gpFile, "  Dedicated System Memory : %.2f GB\n", (float)dxgiAdapterDesc.DedicatedSystemMemory / 1024.0f / 1024.0f / 1024.0f);
        
        fprintf(gpFile, "  Shared System Memory    : %I64d Bytes\n", (__int64)dxgiAdapterDesc.SharedSystemMemory);
        fprintf(gpFile, "  Shared System Memory    : %.2f GB\n", (float)dxgiAdapterDesc.SharedSystemMemory / 1024.0f / 1024.0f / 1024.0f);
        fprintf(gpFile, "------------------------------------------------------------\n\n");
        fflush(gpFile);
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

    D3D11_TEXTURE2D_DESC d3d11Texture2DDesc = {};
    ZeroMemory((void *)&d3d11Texture2DDesc, sizeof(D3D11_TEXTURE2D_DESC));

    d3d11Texture2DDesc.Width = width;
    d3d11Texture2DDesc.Height = height;

    // As we are using it for depth, so there is no texture data, hence using 1.
    d3d11Texture2DDesc.ArraySize = 1;

    // As we are using it for depth, hence using 1.
    d3d11Texture2DDesc.MipLevels = 1;

    // Try between 1 to 4
    d3d11Texture2DDesc.SampleDesc.Count = 1;
    d3d11Texture2DDesc.SampleDesc.Quality = 0;

    d3d11Texture2DDesc.Format = DXGI_FORMAT_D32_FLOAT;
    d3d11Texture2DDesc.Usage = D3D11_USAGE_DEFAULT;
    d3d11Texture2DDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    d3d11Texture2DDesc.CPUAccessFlags = 0;
    d3d11Texture2DDesc.MiscFlags = 0;

    ID3D11Texture2D *pID3D11Texture2D_depthStencilBuffer = NULL;
    hr =  gpID3D11Device->CreateTexture2D(&d3d11Texture2DDesc, NULL, &pID3D11Texture2D_depthStencilBuffer);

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

    hr = gpID3D11Device->CreateDepthStencilView(pID3D11Texture2D_depthStencilBuffer, &depthStencilViewDescriptor, &gpID3D11DepthStencilView);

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
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "display() called\n");
    fclose(gpFile);

    // Clear render target to background color
    gpID3D11DeviceContext -> ClearRenderTargetView(gpID3D11RenderTargetView, (FLOAT*)clearColor);
    gpID3D11DeviceContext->ClearDepthStencilView(gpID3D11DepthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Cleared render target\n");
    fclose(gpFile);

    // Set vertex buffer for input assembler for position
    UINT stride = sizeof(float) * 3;  // 3 floats per vertex (X,Y,Z)
    UINT offset = 0;  // Start at beginning of buffer
    gpID3D11DeviceContext -> IASetVertexBuffers(0, 1, &gpID3D11Buffer_positionBuffer, &stride, &offset);

    // Set vertex buffer for input assembler for color
    stride = sizeof(float) * 3;  // 3 floats per vertex (R,G,B)
    offset = 0;  // Start at beginning of buffer
    gpID3D11DeviceContext -> IASetVertexBuffers(1, 1, &gpID3D11Buffer_normalBuffer, &stride, &offset);

    // Set primitive topology (how vertices are connected)
    gpID3D11DeviceContext -> IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Set vertex buffers and topology\n");
    fclose(gpFile);

    // Build transformation matrices
    XMMATRIX worldMatrix = XMMatrixIdentity();  // Object-to-world transformation
    XMMATRIX viewMatrix = XMMatrixIdentity();  // World-to-camera transformation
    XMMATRIX worldViewMatrix = XMMatrixIdentity();  // World-View transformation

    // Translate sphere 2.5 units away from camera (z = -2.5 in OpenGL, z = 2.5 in DirectX)
    worldMatrix = XMMatrixTranslation(0.0f, 0.0f, 2.5f);

    // Combine transformations: World * View
    worldViewMatrix = worldMatrix * viewMatrix;

    // Toggle between per-vertex and per-fragment lighting
    if(bPerFragmentLight)
    {
        gpID3D11DeviceContext->VSSetShader(gpID3D11VertexShader_PF, NULL, 0);
        gpID3D11DeviceContext->PSSetShader(gpID3D11PixelShader_PF, NULL, 0);
    }
    else
    {
        gpID3D11DeviceContext->VSSetShader(gpID3D11VertexShader_PV, NULL, 0);
        gpID3D11DeviceContext->PSSetShader(gpID3D11PixelShader_PV, NULL, 0);
    }

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Set shaders\n");
    fclose(gpFile);

    // Update constant buffer with transformation matrix and lighting properties
    cbuffer constBuffer;
    ZeroMemory((void*)&constBuffer, sizeof(cbuffer));

    constBuffer.uMMatrix = worldMatrix;
    constBuffer.uVMatrix = viewMatrix;
    constBuffer.uPMatrix = perspectiveProjectionMatrix;
    constBuffer.uLightPosition = XMVectorSet(lightPosition[0], lightPosition[1], lightPosition[2], lightPosition[3]);
    constBuffer.uLA = XMVectorSet(lightAmbient[0], lightAmbient[1], lightAmbient[2], lightAmbient[3]);
    constBuffer.uLD = XMVectorSet(lightDiffuse[0], lightDiffuse[1], lightDiffuse[2], lightDiffuse[3]);
    constBuffer.uLS = XMVectorSet(lightSpecular[0], lightSpecular[1], lightSpecular[2], lightSpecular[3]);
    constBuffer.uKA = XMVectorSet(materialAmbient[0], materialAmbient[1], materialAmbient[2], materialAmbient[3]);
    constBuffer.uKD = XMVectorSet(materialDiffuse[0], materialDiffuse[1], materialDiffuse[2], materialDiffuse[3]);
    constBuffer.uKS = XMVectorSet(materialSpecular[0], materialSpecular[1], materialSpecular[2], materialSpecular[3]);
    constBuffer.uMaterialShininess = materialShininess;
    
    if(bLight)
    {
        if(bPerFragmentLight)
            constBuffer.uLightKeyPressed = 2;
        else
            constBuffer.uLightKeyPressed = 1;
    }
    else
        constBuffer.uLightKeyPressed = 0;

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Built constant buffer\n");
    fclose(gpFile);

    // Send constant buffer to GPU
    gpID3D11DeviceContext -> UpdateSubresource(gpID3D11Buffer_constantBuffer, 0, NULL, &constBuffer, 0, 0);

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Updated constant buffer\n");
    fclose(gpFile);

    // set index buffer
    gpID3D11DeviceContext->IASetIndexBuffer(gpID3D11Buffer_IndexBuffer, DXGI_FORMAT_R16_UINT, 0); // R16 maps with 'short'

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Set index buffer, gNumElements=%u\n", gNumElements);
    fclose(gpFile);

    // draw
    gpID3D11DeviceContext->DrawIndexed(gNumElements, 0, 0);

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Drew indexed\n");
    fclose(gpFile);

    // Present rendered frame to screen
    gpIDXGISwapChain -> Present(0, 0);

    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Presented frame\n");
    fclose(gpFile);
}

void update(void)
{
}

// Cleanup and release all DirectX resources
void uninitialize(void)
{
    // Release rasterizer state
    if(gpID3D11RasterizerState)
    {
        gpID3D11RasterizerState -> Release();
        gpID3D11RasterizerState = NULL;
    }
    
    // Release constant buffer
    if(gpID3D11Buffer_constantBuffer)
    {
        gpID3D11Buffer_constantBuffer -> Release();
        gpID3D11Buffer_constantBuffer = NULL;
    }

    // Release vertex position buffer
    if(gpID3D11Buffer_normalBuffer)
    {
        gpID3D11Buffer_normalBuffer -> Release();
        gpID3D11Buffer_normalBuffer = NULL;
    }

    // Release vertex position buffer
    if(gpID3D11Buffer_positionBuffer)
    {
        gpID3D11Buffer_positionBuffer -> Release();
        gpID3D11Buffer_positionBuffer = NULL;
    }

    // Release index buffer
    if(gpID3D11Buffer_IndexBuffer)
    {
        gpID3D11Buffer_IndexBuffer -> Release();
        gpID3D11Buffer_IndexBuffer = NULL;
    }
    
    if(gpID3D11DepthStencilView)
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
    gpFile = fopen(LogFileName, "a+");
    if (gpFile)
    {
        fprintf(gpFile, "Program Exited Successfully \n");
        fflush(gpFile);
        fclose(gpFile);
        gpFile = NULL;
    }

}