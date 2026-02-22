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

// OpenCL interop headers (mandatory)
#include <CL/cl.h>
#include <CL/cl_d3d11.h>
#include "SineWave.h"

// Forward declaration for OpenCL kernel wrapper
void sineWaveOnGPU(float* pos, unsigned int width, unsigned int height, float time);

// Window dimensions
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// Link against DirectX libraries
#pragma comment(lib, "dxgi.lib")    // Direct Graphics Interface
#pragma comment(lib, "d3d11.lib")    // DirectX11 core
#pragma comment(lib, "d3dcompiler.lib")  // Shader compiler
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "OpenCL.lib")  // OpenCL runtime (mandatory)

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void toggleFullscreen(void);
HRESULT reinitializeBuffers(void);
void sineWave(unsigned int meshWidth, unsigned int meshHeight, float time);

// DirectX11 GPU resources
IDXGISwapChain* gpIDXGISwapChain = NULL;  // Manages front/back buffers
ID3D11Device* gpID3D11Device = NULL;  // GPU device for resource creation
ID3D11DeviceContext* gpID3D11DeviceContext = NULL;  // GPU command queue
ID3D11RenderTargetView* gpID3D11RenderTargetView = NULL;  // Render target
ID3D11DepthStencilView *gpID3D11DepthStencilView = NULL;

// Shader objects
ID3D11VertexShader *gpID3D11VertexShader = NULL;  // Vertex shader
ID3D11PixelShader *gpID3D11PixelShader = NULL;  // Pixel/fragment shader

// GPU buffers
ID3D11Buffer *gpID3D11Buffer_positionBuffer = NULL;  // Vertex position data
ID3D11Buffer *gpID3D11Buffer_constantBuffer = NULL;  // Constant buffer (uniforms)
ID3D11InputLayout *gpID3D11InputLayout = NULL;  // Vertex input layout

// Constant buffer structure matching shader cbuffer
struct cbuffer
{
    XMMATRIX worldViewProjectionMatrix;  // World-View-Projection matrix
    XMVECTOR waveColor;
};

// Transformation matrices
XMMATRIX perspectiveProjectionMatrix;  // Perspective projection matrix

// Rendering state
float clearColor[4] = {0.0f, 0.0f, 1.0f, 1.0f};  // Clear color (RGBA)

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

// Rotation angles
float animationTime = 0.0f;

// Color variables
float waveColorData[3] = {1.0f, 0.5f, 0.0f};
float bgColorData[3] = {0.0f, 0.0f, 0.0f};

// Sine wave mesh variables
unsigned int gMeshWidth = 64;
unsigned int gMeshHeight = 64;
const unsigned int gMeshDepth = 4;
const unsigned int MIN_MESH_SIZE = 64;
const unsigned int MAX_MESH_SIZE = 1024;
const unsigned int MESH_SIZE_STEP = 64;

float* position = NULL;

// OpenCL interop state
cl_int clResult;
cl_mem clMemObject = NULL;
cl_platform_id clPlatform = NULL;
cl_device_id clDevice = NULL;
cl_context clContext = NULL;
cl_command_queue clCommandQueue = NULL;
cl_program clProgram = NULL;
cl_kernel clKernel = NULL;
BOOL bOnGPU = TRUE;
BOOL bD3D11InteropSupported = FALSE;

// OpenCL D3D11 extension function pointers
static cl_mem (*clCreateFromD3D11BufferKHR_func)(cl_context, cl_mem_flags, ID3D11Buffer*, cl_int*) = NULL;
static cl_int (*clEnqueueAcquireD3D11ObjectsKHR_func)(cl_command_queue, cl_uint, const cl_mem*, cl_uint, const cl_event*, cl_event*) = NULL;
static cl_int (*clEnqueueReleaseD3D11ObjectsKHR_func)(cl_command_queue, cl_uint, const cl_mem*, cl_uint, const cl_event*, cl_event*) = NULL;

#define clCreateFromD3D11BufferKHR clCreateFromD3D11BufferKHR_func
#define clEnqueueAcquireD3D11ObjectsKHR clEnqueueAcquireD3D11ObjectsKHR_func
#define clEnqueueReleaseD3D11ObjectsKHR clEnqueueReleaseD3D11ObjectsKHR_func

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
                if(gMeshWidth < MAX_MESH_SIZE)
                {
                    gMeshWidth += MESH_SIZE_STEP;
                    gMeshHeight += MESH_SIZE_STEP;
                    if(gMeshWidth > MAX_MESH_SIZE) gMeshWidth = MAX_MESH_SIZE;
                    if(gMeshHeight > MAX_MESH_SIZE) gMeshHeight = MAX_MESH_SIZE;
                    reinitializeBuffers();
                }
                break;

            case VK_DOWN:
                if(gMeshWidth > MIN_MESH_SIZE)
                {
                    gMeshWidth -= MESH_SIZE_STEP;
                    gMeshHeight -= MESH_SIZE_STEP;
                    if(gMeshWidth < MIN_MESH_SIZE) gMeshWidth = MIN_MESH_SIZE;
                    if(gMeshHeight < MIN_MESH_SIZE) gMeshHeight = MIN_MESH_SIZE;
                    reinitializeBuffers();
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

        case 'P':
        case 'p':
            bOnGPU = FALSE;
            break;

        case 'H':
        case 'h':
            bOnGPU = TRUE;
            break;

        case 'R':
        case 'r':
            waveColorData[0] = 1.0f; waveColorData[1] = 0.0f; waveColorData[2] = 0.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'G':
        case 'g':
            waveColorData[0] = 0.0f; waveColorData[1] = 1.0f; waveColorData[2] = 0.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'B':
        case 'b':
            waveColorData[0] = 0.0f; waveColorData[1] = 0.0f; waveColorData[2] = 1.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'Y':
        case 'y':
            waveColorData[0] = 1.0f; waveColorData[1] = 1.0f; waveColorData[2] = 0.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'I':
        case 'i':
            waveColorData[0] = 0.29f; waveColorData[1] = 0.0f; waveColorData[2] = 0.51f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'V':
        case 'v':
            waveColorData[0] = 0.93f; waveColorData[1] = 0.51f; waveColorData[2] = 0.93f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'O':
        case 'o':
            waveColorData[0] = 1.0f; waveColorData[1] = 0.5f; waveColorData[2] = 0.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'K':
        case 'k':
            waveColorData[0] = 0.0f; waveColorData[1] = 0.0f; waveColorData[2] = 0.0f;
            bgColorData[0] = 0.8f; bgColorData[1] = 0.8f; bgColorData[2] = 0.8f;
            break;

        case 'W':
        case 'w':
            waveColorData[0] = 1.0f; waveColorData[1] = 1.0f; waveColorData[2] = 1.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'C':
        case 'c':
            waveColorData[0] = 0.0f; waveColorData[1] = 1.0f; waveColorData[2] = 1.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
            break;

        case 'M':
        case 'm':
            waveColorData[0] = 1.0f; waveColorData[1] = 0.0f; waveColorData[2] = 1.0f;
            bgColorData[0] = 0.0f; bgColorData[1] = 0.0f; bgColorData[2] = 0.0f;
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
    // Applies world-view-projection transformation to vertex positions
    const char* vertexShaderSourceCode = 
    "cbuffer ConstBuffer\n"\
    "{\n"\
    "    float4x4 worldViewProjectionMatrix;\n"\
    "    float4 waveColor;\n"\
    "};\n"\
    
    "float4 main(float4 pos : POSITION) : SV_POSITION\n"\
    "{\n"\
    "    float4 position = mul(worldViewProjectionMatrix, pos);\n"\
    "    return position;\n"\
    "}\n";

    // Shader compilation blobs (binary large objects)
    ID3DBlob* pID3DBlob_VertexShaderCode = NULL;  // Compiled shader bytecode
    ID3DBlob* pID3DBlob_error = NULL;  // Compilation error messages

    // Compile vertex shader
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

    // Set vertex shader in pipeline
    gpID3D11DeviceContext->VSSetShader(gpID3D11VertexShader, NULL, 0);

    // Define pixel/fragment shader source code
    // Returns wave color for all pixels
    const char* pixelShaderSourceCode = 
    "cbuffer ConstBuffer\n"\
    "{\n"\
    "    float4x4 worldViewProjectionMatrix;\n"\
    "    float4 waveColor;\n"\
    "};\n"\
    "float4 main(void) : SV_TARGET\n"\
    "{\n"\
    "    return waveColor;\n"\
    "}\n";

    // Shader compilation blobs (binary large objects)
    ID3DBlob* pID3DBlob_PixelShaderCode = NULL;
    pID3DBlob_error = NULL;

    // Compile pixel shader
    hr = D3DCompile(pixelShaderSourceCode, lstrlenA(pixelShaderSourceCode)+1, "PS", NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "main", "ps_5_0", 0, 0, &pID3DBlob_PixelShaderCode, &pID3DBlob_error);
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

    // Set pixel shader in pipeline
    gpID3D11DeviceContext->PSSetShader(gpID3D11PixelShader, NULL, 0);

    // Define input layout (how vertex data is structured)
    D3D11_INPUT_ELEMENT_DESC D3D11InputElementDescLayout;
    ZeroMemory(&D3D11InputElementDescLayout, sizeof(D3D11_INPUT_ELEMENT_DESC));

    D3D11InputElementDescLayout.SemanticName = "POSITION";  // Matches shader input
    D3D11InputElementDescLayout.SemanticIndex = 0;  // First POSITION element
    D3D11InputElementDescLayout.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;  // 4 floats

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
    
    // Create dynamic position vertex buffer for sine-wave points
    D3D11_BUFFER_DESC D3D11BufferDesc;
    ZeroMemory(&D3D11BufferDesc, sizeof(D3D11_BUFFER_DESC));
    D3D11BufferDesc.Usage = D3D11_USAGE_DEFAULT;
    D3D11BufferDesc.ByteWidth = gMeshWidth * gMeshHeight * gMeshDepth * sizeof(float);
    D3D11BufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11BufferDesc.CPUAccessFlags = 0;
    D3D11BufferDesc.MiscFlags = D3D11_RESOURCE_MISC_SHARED;

    hr = gpID3D11Device->CreateBuffer(&D3D11BufferDesc, NULL, &gpID3D11Buffer_positionBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "ID3D11Device::CreateBuffer(): Failed For Position Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    unsigned int totalSize = gMeshWidth * gMeshHeight * gMeshDepth;
    position = (float*)malloc(totalSize * sizeof(float));
    if(position == NULL)
    {
        return E_OUTOFMEMORY;
    }
    ZeroMemory(position, totalSize * sizeof(float));

    // Create constant buffer descriptor (for shader uniforms)
    ZeroMemory((void*)&D3D11BufferDesc, sizeof(D3D11_BUFFER_DESC));
    D3D11BufferDesc.Usage = D3D11_USAGE_DEFAULT;  // GPU read-only
    D3D11BufferDesc.ByteWidth = sizeof(cbuffer);  // Size of constant buffer struct
    D3D11BufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;  // Use as constant buffer

    // Create GPU constant buffer
    hr = gpID3D11Device->CreateBuffer(&D3D11BufferDesc, NULL, &gpID3D11Buffer_constantBuffer);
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
    gpID3D11DeviceContext->PSSetConstantBuffers(0, 1, &gpID3D11Buffer_constantBuffer);

    // Initialize OpenCL platform and device
    cl_uint numPlatforms = 0;
    clResult = clGetPlatformIDs(0, NULL, &numPlatforms);
    if(clResult != CL_SUCCESS || numPlatforms == 0)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: No OpenCL platforms found\n");
        fclose(gpFile);
        return E_FAIL;
    }
    
    // Get all platforms
    cl_platform_id* platforms = (cl_platform_id*)malloc(numPlatforms * sizeof(cl_platform_id));
    clResult = clGetPlatformIDs(numPlatforms, platforms, NULL);
    if(clResult != CL_SUCCESS)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to get platforms\n");
        fclose(gpFile);
        free(platforms);
        return E_FAIL;
    }
    
    clPlatform = NULL;
    clDevice = NULL;
    BOOL bUseNVExtension = FALSE;
    
    // Try each platform to find one that supports D3D11 interop
    for(cl_uint i = 0; i < numPlatforms; i++)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "Checking OpenCL Platform %u for D3D11 interop support\n", i);
        fclose(gpFile);
        
        // Load clGetDeviceIDsFromD3D11KHR for this platform (Khronos standard)
        typedef cl_int (CL_API_CALL *clGetDeviceIDsFromD3D11KHR_fn)(
            cl_platform_id platform,
            cl_uint d3d_device_source,
            void* d3d_object,
            cl_uint d3d_device_set,
            cl_uint num_entries,
            cl_device_id* devices,
            cl_uint* num_devices);
        
        clGetDeviceIDsFromD3D11KHR_fn clGetDeviceIDsFromD3D11KHR_func = 
            (clGetDeviceIDsFromD3D11KHR_fn)clGetExtensionFunctionAddressForPlatform(platforms[i], "clGetDeviceIDsFromD3D11KHR");
        
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "  clGetDeviceIDsFromD3D11KHR address: %p\n", (void*)clGetDeviceIDsFromD3D11KHR_func);
        fclose(gpFile);
        
        if(clGetDeviceIDsFromD3D11KHR_func)
        {
            // Try to get D3D11 compatible device from this platform
            cl_uint numDevices = 0;
            clResult = clGetDeviceIDsFromD3D11KHR_func(
                platforms[i],
                0x4019,  // CL_D3D11_DEVICE_KHR
                gpID3D11Device,
                0x401B,  // CL_PREFERRED_DEVICES_FOR_D3D11_KHR
                0,
                NULL,
                &numDevices);
            
            gpFile = fopen(LogFileName, "a+");
            fprintf(gpFile, "  clGetDeviceIDsFromD3D11KHR query returned: %d, numDevices: %u\n", clResult, numDevices);
            fclose(gpFile);
            
            if(clResult == CL_SUCCESS && numDevices > 0)
            {
                cl_device_id* devices = (cl_device_id*)malloc(numDevices * sizeof(cl_device_id));
                clResult = clGetDeviceIDsFromD3D11KHR_func(
                    platforms[i],
                    0x4019,  // CL_D3D11_DEVICE_KHR
                    gpID3D11Device,
                    0x401B,  // CL_PREFERRED_DEVICES_FOR_D3D11_KHR
                    numDevices,
                    devices,
                    NULL);
                
                if(clResult == CL_SUCCESS)
                {
                    clPlatform = platforms[i];
                    clDevice = devices[0];
                    bUseNVExtension = FALSE;
                    free(devices);
                    gpFile = fopen(LogFileName, "a+");
                    fprintf(gpFile, "Found D3D11-compatible OpenCL device on platform %u (KHR)\n", i);
                    fclose(gpFile);
                    break;
                }
                free(devices);
            }
        }
        
        // Try NVIDIA-specific extension as fallback
        typedef cl_int (CL_API_CALL *clGetDeviceIDsFromD3D11NV_fn)(
            cl_platform_id platform,
            cl_uint d3d_device_source,
            void* d3d_object,
            cl_uint d3d_device_set,
            cl_uint num_entries,
            cl_device_id* devices,
            cl_uint* num_devices);
        
        clGetDeviceIDsFromD3D11NV_fn clGetDeviceIDsFromD3D11NV_func = 
            (clGetDeviceIDsFromD3D11NV_fn)clGetExtensionFunctionAddressForPlatform(platforms[i], "clGetDeviceIDsFromD3D11NV");
        
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "  clGetDeviceIDsFromD3D11NV address: %p\n", (void*)clGetDeviceIDsFromD3D11NV_func);
        fclose(gpFile);
        
        if(clGetDeviceIDsFromD3D11NV_func)
        {
            cl_uint numDevices = 0;
            clResult = clGetDeviceIDsFromD3D11NV_func(
                platforms[i],
                0x4019,  // CL_D3D11_DEVICE_NV
                gpID3D11Device,
                0x401B,  // CL_PREFERRED_DEVICES_FOR_D3D11_NV
                0,
                NULL,
                &numDevices);
            
            gpFile = fopen(LogFileName, "a+");
            fprintf(gpFile, "  clGetDeviceIDsFromD3D11NV query returned: %d, numDevices: %u\n", clResult, numDevices);
            fclose(gpFile);
            
            if(clResult == CL_SUCCESS && numDevices > 0)
            {
                cl_device_id* devices = (cl_device_id*)malloc(numDevices * sizeof(cl_device_id));
                clResult = clGetDeviceIDsFromD3D11NV_func(
                    platforms[i],
                    0x4019,  // CL_D3D11_DEVICE_NV
                    gpID3D11Device,
                    0x401B,  // CL_PREFERRED_DEVICES_FOR_D3D11_NV
                    numDevices,
                    devices,
                    NULL);
                
                if(clResult == CL_SUCCESS)
                {
                    clPlatform = platforms[i];
                    clDevice = devices[0];
                    bUseNVExtension = TRUE;
                    free(devices);
                    gpFile = fopen(LogFileName, "a+");
                    fprintf(gpFile, "Found D3D11-compatible OpenCL device on platform %u (NV)\n", i);
                    fclose(gpFile);
                    break;
                }
                free(devices);
            }
        }
    }
    
    free(platforms);
    
    if(!clPlatform || !clDevice)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: No D3D11-compatible OpenCL device found\n");
        fclose(gpFile);
        return E_FAIL;
    }
    
    cl_context_properties props[6];
    int propIndex = 0;
    
    props[propIndex++] = CL_CONTEXT_PLATFORM;
    props[propIndex++] = (cl_context_properties)clPlatform;
    
    if(bUseNVExtension)
    {
        // Use NVIDIA-specific properties
        props[propIndex++] = 0x401D;  // CL_CONTEXT_D3D11_DEVICE_NV
        props[propIndex++] = (cl_context_properties)gpID3D11Device;
    }
    else
    {
        // Use Khronos standard properties
        props[propIndex++] = 0x401D;  // CL_CONTEXT_D3D11_DEVICE_KHR
        props[propIndex++] = (cl_context_properties)gpID3D11Device;
        props[propIndex++] = 0x402D;  // CL_CONTEXT_D3D11_PREFER_SHARED_RESOURCES_KHR
        props[propIndex++] = (cl_context_properties)CL_TRUE;
    }
    
    props[propIndex] = 0;
    
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Creating OpenCL context with D3D11 device: %p\n", (void*)gpID3D11Device);
    fprintf(gpFile, "OpenCL Platform: %p\n", (void*)clPlatform);
    fprintf(gpFile, "OpenCL Device: %p\n", (void*)clDevice);
    fprintf(gpFile, "Using %s extension\n", bUseNVExtension ? "NVIDIA (NV)" : "Khronos (KHR)");
    fclose(gpFile);
    
    clContext = clCreateContext(props, 1, &clDevice, NULL, NULL, &clResult);
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "clCreateContext with D3D11 interop returned: %d\n", clResult);
    fclose(gpFile);
    
    if(clResult != CL_SUCCESS)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to create context with D3D11 interop\n");
        fprintf(gpFile, "  Error Code: %d\n", clResult);
        fprintf(gpFile, "  D3D11 interop is mandatory - cannot continue\n");
        fclose(gpFile);
        return E_FAIL;
    }
    
    gpFile = fopen(LogFileName, "a+");
    fprintf(gpFile, "Successfully created context with D3D11 interop\n");
    fclose(gpFile);
    bD3D11InteropSupported = TRUE;
    
    clCommandQueue = clCreateCommandQueue(clContext, clDevice, 0, &clResult);
    if(clResult != CL_SUCCESS)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to create command queue\n");
        fclose(gpFile);
        return E_FAIL;
    }
    
    // Load OpenCL D3D11 extension functions
    if(bUseNVExtension)
    {
        // Load NVIDIA-specific function names
        clCreateFromD3D11BufferKHR_func = (decltype(clCreateFromD3D11BufferKHR_func))clGetExtensionFunctionAddressForPlatform(clPlatform, "clCreateFromD3D11BufferNV");
        clEnqueueAcquireD3D11ObjectsKHR_func = (decltype(clEnqueueAcquireD3D11ObjectsKHR_func))clGetExtensionFunctionAddressForPlatform(clPlatform, "clEnqueueAcquireD3D11ObjectsNV");
        clEnqueueReleaseD3D11ObjectsKHR_func = (decltype(clEnqueueReleaseD3D11ObjectsKHR_func))clGetExtensionFunctionAddressForPlatform(clPlatform, "clEnqueueReleaseD3D11ObjectsNV");
        
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Extension Functions Loaded (NV):\n");
        fprintf(gpFile, "  clCreateFromD3D11BufferNV: %p\n", (void*)clCreateFromD3D11BufferKHR_func);
        fprintf(gpFile, "  clEnqueueAcquireD3D11ObjectsNV: %p\n", (void*)clEnqueueAcquireD3D11ObjectsKHR_func);
        fprintf(gpFile, "  clEnqueueReleaseD3D11ObjectsNV: %p\n", (void*)clEnqueueReleaseD3D11ObjectsKHR_func);
        fclose(gpFile);
    }
    else
    {
        // Load Khronos standard function names
        clCreateFromD3D11BufferKHR_func = (decltype(clCreateFromD3D11BufferKHR_func))clGetExtensionFunctionAddressForPlatform(clPlatform, "clCreateFromD3D11BufferKHR");
        clEnqueueAcquireD3D11ObjectsKHR_func = (decltype(clEnqueueAcquireD3D11ObjectsKHR_func))clGetExtensionFunctionAddressForPlatform(clPlatform, "clEnqueueAcquireD3D11ObjectsKHR");
        clEnqueueReleaseD3D11ObjectsKHR_func = (decltype(clEnqueueReleaseD3D11ObjectsKHR_func))clGetExtensionFunctionAddressForPlatform(clPlatform, "clEnqueueReleaseD3D11ObjectsKHR");
        
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Extension Functions Loaded (KHR):\n");
        fprintf(gpFile, "  clCreateFromD3D11BufferKHR: %p\n", (void*)clCreateFromD3D11BufferKHR_func);
        fprintf(gpFile, "  clEnqueueAcquireD3D11ObjectsKHR: %p\n", (void*)clEnqueueAcquireD3D11ObjectsKHR_func);
        fprintf(gpFile, "  clEnqueueReleaseD3D11ObjectsKHR: %p\n", (void*)clEnqueueReleaseD3D11ObjectsKHR_func);
        fclose(gpFile);
    }
    
    if(bD3D11InteropSupported)
    {
        if(!clCreateFromD3D11BufferKHR_func || !clEnqueueAcquireD3D11ObjectsKHR_func || !clEnqueueReleaseD3D11ObjectsKHR_func)
        {
            gpFile = fopen(LogFileName, "a+");
            fprintf(gpFile, "OpenCL Error: Failed to load D3D11 interop extension functions\n");
            fclose(gpFile);
            return E_FAIL;
        }
        
        clMemObject = clCreateFromD3D11BufferKHR_func(clContext, CL_MEM_READ_WRITE, gpID3D11Buffer_positionBuffer, &clResult);
        if(clResult != CL_SUCCESS)
        {
            gpFile = fopen(LogFileName, "a+");
            fprintf(gpFile, "OpenCL Error: Failed to create D3D11 buffer interop\n");
            fprintf(gpFile, "  Error Code: %d\n", clResult);
            fprintf(gpFile, "  clMemObject: %p\n", (void*)clMemObject);
            fclose(gpFile);
            return E_FAIL;
        }
    }
    else
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL D3D11 interop not supported - skipping D3D11 buffer creation\n");
        fclose(gpFile);
    }

    // Compile OpenCL kernel from source file
    FILE *kernelFile = fopen("SineWave.cl", "rb");
    if(!kernelFile)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to open SineWave.cl kernel file\n");
        fclose(gpFile);
        return E_FAIL;
    }

    fseek(kernelFile, 0, SEEK_END);
    size_t kernelSize = ftell(kernelFile);
    fseek(kernelFile, 0, SEEK_SET);

    char *kernelSource = (char*)malloc(kernelSize + 1);
    if(!kernelSource)
    {
        fclose(kernelFile);
        return E_OUTOFMEMORY;
    }

    fread(kernelSource, 1, kernelSize, kernelFile);
    kernelSource[kernelSize] = '\0';
    fclose(kernelFile);

    clProgram = clCreateProgramWithSource(clContext, 1, (const char**)&kernelSource, &kernelSize, &clResult);
    free(kernelSource);

    if(clResult != CL_SUCCESS)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to create program from source\n");
        fclose(gpFile);
        return E_FAIL;
    }

    clResult = clBuildProgram(clProgram, 1, &clDevice, NULL, NULL, NULL);
    if(clResult != CL_SUCCESS)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to build program\n");
        
        size_t logSize;
        clGetProgramBuildInfo(clProgram, clDevice, CL_PROGRAM_BUILD_LOG, 0, NULL, &logSize);
        char *log = (char*)malloc(logSize);
        clGetProgramBuildInfo(clProgram, clDevice, CL_PROGRAM_BUILD_LOG, logSize, log, NULL);
        fprintf(gpFile, "Build Log: %s\n", log);
        free(log);
        fclose(gpFile);
        return E_FAIL;
    }

    // Create OpenCL kernel
    clKernel = clCreateKernel(clProgram, "sineWaveKernel", &clResult);
    if(clResult != CL_SUCCESS)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to create kernel\n");
        fclose(gpFile);
        return E_FAIL;
    }

    // Initialize projection matrix
    perspectiveProjectionMatrix = XMMatrixIdentity();

    // Set clear color to blue (RGBA)
    clearColor[0] = bgColorData[0];
    clearColor[1] = bgColorData[1];
    clearColor[2] = bgColorData[2];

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
        fprintf(gpFile, "CreateDXGIFactory() Failed For %ld \n", hr);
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

void display(void)
{
    TCHAR windowTitle[256];
    wsprintf(windowTitle, TEXT("DirectX11-OpenCL Interop Sine Wave - Mode: %s | Mesh: %u x %u"), bOnGPU ? TEXT("GPU") : TEXT("CPU"), gMeshWidth, gMeshHeight);
    SetWindowText(hwnd, windowTitle);

    clearColor[0] = bgColorData[0];
    clearColor[1] = bgColorData[1];
    clearColor[2] = bgColorData[2];

    gpID3D11DeviceContext -> ClearRenderTargetView(gpID3D11RenderTargetView, (FLOAT*)clearColor);
    gpID3D11DeviceContext->ClearDepthStencilView(gpID3D11DepthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);

    UINT stride = sizeof(float) * 4;
    UINT offset = 0;
    gpID3D11DeviceContext -> IASetVertexBuffers(0, 1, &gpID3D11Buffer_positionBuffer, &stride, &offset);
    gpID3D11DeviceContext -> IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    if(bOnGPU)
    {
        clResult = clEnqueueAcquireD3D11ObjectsKHR(clCommandQueue, 1, &clMemObject, 0, NULL, NULL);
        if(clResult == CL_SUCCESS)
        {
            clResult = clSetKernelArg(clKernel, 0, sizeof(cl_mem), &clMemObject);
            clResult = clSetKernelArg(clKernel, 1, sizeof(unsigned int), &gMeshWidth);
            clResult = clSetKernelArg(clKernel, 2, sizeof(unsigned int), &gMeshHeight);
            clResult = clSetKernelArg(clKernel, 3, sizeof(float), &animationTime);
            
            size_t globalWorkSize[2] = {gMeshWidth, gMeshHeight};
            size_t localWorkSize[2] = {8, 8};
            
            clResult = clEnqueueNDRangeKernel(clCommandQueue, clKernel, 2, NULL, globalWorkSize, localWorkSize, 0, NULL, NULL);
            clEnqueueReleaseD3D11ObjectsKHR(clCommandQueue, 1, &clMemObject, 0, NULL, NULL);
            clFinish(clCommandQueue);
        }
    }
    else
    {
        sineWave(gMeshWidth, gMeshHeight, animationTime);
        gpID3D11DeviceContext->UpdateSubresource(gpID3D11Buffer_positionBuffer, 0, NULL, position, 0, 0);
    }

    XMMATRIX worldMatrix = XMMatrixIdentity();
    XMMATRIX viewMatrix = XMMatrixIdentity();
    XMMATRIX wvpMatrix = XMMatrixIdentity();

    worldMatrix = XMMatrixTranslation(0.0f, 0.0f, 1.0f);
    wvpMatrix = worldMatrix * viewMatrix * perspectiveProjectionMatrix;

    cbuffer constBuffer;
    ZeroMemory((void*)&constBuffer, sizeof(cbuffer));
    constBuffer.worldViewProjectionMatrix = wvpMatrix;
    constBuffer.waveColor = XMVectorSet(waveColorData[0], waveColorData[1], waveColorData[2], 1.0f);

    gpID3D11DeviceContext -> UpdateSubresource(gpID3D11Buffer_constantBuffer, 0, NULL, &constBuffer, 0, 0);
    gpID3D11DeviceContext -> Draw(gMeshWidth * gMeshHeight, 0);
    gpIDXGISwapChain -> Present(0, 0);
}

void update(void)
{
    animationTime += 0.01f;
}

HRESULT reinitializeBuffers(void)
{
    if(gpID3D11Buffer_positionBuffer)
    {
        if(clMemObject)
        {
            clReleaseMemObject(clMemObject);
            clMemObject = NULL;
        }
        gpID3D11Buffer_positionBuffer->Release();
        gpID3D11Buffer_positionBuffer = NULL;
    }

    if(position)
    {
        free(position);
        position = NULL;
    }

    unsigned int totalSize = gMeshWidth * gMeshHeight * gMeshDepth;
    position = (float*)malloc(totalSize * sizeof(float));
    if(position == NULL)
    {
        return E_OUTOFMEMORY;
    }
    ZeroMemory(position, totalSize * sizeof(float));

    D3D11_BUFFER_DESC bufferDesc;
    ZeroMemory(&bufferDesc, sizeof(D3D11_BUFFER_DESC));
    bufferDesc.Usage = D3D11_USAGE_DEFAULT;
    bufferDesc.ByteWidth = totalSize * sizeof(float);
    bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    HRESULT localHr = gpID3D11Device->CreateBuffer(&bufferDesc, NULL, &gpID3D11Buffer_positionBuffer);
    if(FAILED(localHr))
    {
        return localHr;
    }

    clMemObject = clCreateFromD3D11BufferKHR(clContext, CL_MEM_READ_WRITE, gpID3D11Buffer_positionBuffer, &clResult);
    if(clResult != CL_SUCCESS)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "OpenCL Error: Failed to re-register buffer after resize\n");
        fclose(gpFile);
        clMemObject = NULL;
        return E_FAIL;
    }

    return S_OK;
}

void sineWave(unsigned int meshWidth, unsigned int meshHeight, float time)
{
    for(unsigned int i = 0; i < meshWidth; i++)
    {
        for(unsigned int j = 0; j < meshHeight; j++)
        {
            float u = (float)i / (float)meshWidth;
            float v = (float)j / (float)meshHeight;

            u = u * 2.0f - 1.0f;
            v = v * 2.0f - 1.0f;

            float frequency = 4.0f;
            float w = sinf(u * frequency + time) * cosf(v * frequency + time) * 0.5f;

            unsigned int baseIndex = (i * meshHeight + j) * gMeshDepth;
            position[baseIndex + 0] = u;
            position[baseIndex + 1] = w;
            position[baseIndex + 2] = v;
            position[baseIndex + 3] = 1.0f;
        }
    }
}

// Cleanup and release all DirectX and OpenCL resources
void uninitialize(void)
{
    if(position)
    {
        free(position);
        position = NULL;
    }

    // Release OpenCL resources
    if(clKernel)
    {
        clReleaseKernel(clKernel);
        clKernel = NULL;
    }

    if(clProgram)
    {
        clReleaseProgram(clProgram);
        clProgram = NULL;
    }

    if(clMemObject)
    {
        clReleaseMemObject(clMemObject);
        clMemObject = NULL;
    }

    if(clCommandQueue)
    {
        clReleaseCommandQueue(clCommandQueue);
        clCommandQueue = NULL;
    }

    if(clContext)
    {
        clReleaseContext(clContext);
        clContext = NULL;
    }

    // Release constant buffer
    if(gpID3D11Buffer_constantBuffer)
    {
        gpID3D11Buffer_constantBuffer -> Release();
        gpID3D11Buffer_constantBuffer = NULL;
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
        fprintf(gpFile, "Program Exited Successfully \n");
        fclose(gpFile);
        gpFile = NULL;
    }

}