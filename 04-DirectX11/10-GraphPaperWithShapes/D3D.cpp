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
HRESULT createVertexBuffer(const float* vertexData, UINT dataSize, ID3D11Buffer** ppBuffer);
void drawShape(ID3D11Buffer* pBuffer, UINT vertexCount, D3D11_PRIMITIVE_TOPOLOGY topology, const XMMATRIX& wvpMatrix, const XMVECTOR& color);

// DirectX11 GPU resources
IDXGISwapChain* gpIDXGISwapChain = NULL;  // Manages front/back buffers
ID3D11Device* gpID3D11Device = NULL;  // GPU device for resource creation
ID3D11DeviceContext* gpID3D11DeviceContext = NULL;  // GPU command queue
ID3D11RenderTargetView* gpID3D11RenderTargetView = NULL;  // Render target

// Shader objects
ID3D11VertexShader *gpID3D11VertexShader = NULL;  // Vertex shader
ID3D11PixelShader *gpID3D11PixelShader = NULL;  // Pixel/fragment shader

// GPU buffers
ID3D11Buffer *gpID3D11Buffer_graphBuffer = NULL;
ID3D11Buffer *gpID3D11Buffer_axesBuffer = NULL;
ID3D11Buffer *gpID3D11Buffer_circleBuffer = NULL;
ID3D11Buffer *gpID3D11Buffer_squareBuffer = NULL;
ID3D11Buffer *gpID3D11Buffer_triangleBuffer = NULL;
ID3D11Buffer *gpID3D11Buffer_constantBuffer = NULL;  // Constant buffer (uniforms)
ID3D11InputLayout *gpID3D11InputLayout = NULL;  // Vertex input layout

// Vertex counts
int graphVertexCount = 0;
int circleVertexCount = 0;

// Shape toggles
BOOL gbCircleKeyPressed = FALSE;
BOOL gbSquareKeyPressed = FALSE;
BOOL gbTriangleKeyPressed = FALSE;
BOOL gbGraphKeyPressed = FALSE;
BOOL gbZeroKeyPressed = FALSE;

// Constant buffer structure matching shader cbuffer
struct cbuffer
{
    XMMATRIX worldViewProjectionMatrix;  // World-View-Projection matrix
    XMVECTOR lineColor;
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

// Main entry point for Windows application
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // Forward function declarations
    HRESULT initialize(void);
    HRESULT resize(int, int);
    void display(void);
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

        case 'C':
        case 'c':
            gbCircleKeyPressed = !gbCircleKeyPressed;
            if(gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            break;

        case 'S':
        case 's':
            gbSquareKeyPressed = !gbSquareKeyPressed;
            if(gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            break;

        case 'T':
        case 't':
            gbTriangleKeyPressed = !gbTriangleKeyPressed;
            if(gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            break;

        case 'G':
        case 'g':
            gbGraphKeyPressed = !gbGraphKeyPressed;
            break;

        case 'Z':
        case 'z':
            gbZeroKeyPressed = !gbZeroKeyPressed;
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
    "    float4 lineColor;\n"\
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
    // Returns white color for all pixels
    const char* pixelShaderSourceCode = 
    "cbuffer ConstBuffer\n"\
    "{\n"\
    "    float4x4 worldViewProjectionMatrix;\n"\
    "    float4 lineColor;\n"\
    "};\n"\
    "float4 main(void) : SV_TARGET\n"\
    "{\n"\
    "    return lineColor;\n"\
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
    D3D11InputElementDescLayout.Format = DXGI_FORMAT_R32G32B32_FLOAT;  // 3 floats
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
    
    // ========== SETUP GRAPH PAPER GRID ==========
    float graphVertices[480];
    int idx = 0;
    int totalLines = 20;
    float spacing = 0.05f;

    for(int i = 1; i <= totalLines; i++)
    {
        float yPosUp = i * spacing;
        float yPosDown = -i * spacing;

        graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;

        graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
    }

    for(int i = 1; i <= totalLines; i++)
    {
        float xPosRight = i * spacing;
        float xPosLeft = -i * spacing;

        graphVertices[idx++] = xPosRight; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = xPosRight; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;

        graphVertices[idx++] = xPosLeft; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = xPosLeft; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;
    }

    graphVertexCount = idx / 3;
    hr = createVertexBuffer(graphVertices, sizeof(float) * idx, &gpID3D11Buffer_graphBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "createVertexBuffer(): Failed For Graph Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // ========== SETUP AXES ==========
    const float axesVertices[] = {
        -1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,
         0.0f, -1.0f, 0.0f,  0.0f, 1.0f, 0.0f
    };

    hr = createVertexBuffer(axesVertices, sizeof(axesVertices), &gpID3D11Buffer_axesBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "createVertexBuffer(): Failed For Axes Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // ========== SETUP CIRCLE ==========
    const int numSegments = 100;
    float circleVertices[(numSegments + 1) * 3];
    const float radius = 0.2f;
    const float PI_F = 3.1415926535f;

    for(int i = 0; i <= numSegments; i++)
    {
        float theta = 2.0f * PI_F * ((float)i / (float)numSegments);
        circleVertices[i * 3 + 0] = radius * cosf(theta);
        circleVertices[i * 3 + 1] = radius * sinf(theta);
        circleVertices[i * 3 + 2] = 0.0f;
    }
    circleVertexCount = numSegments + 1;

    hr = createVertexBuffer(circleVertices, sizeof(circleVertices), &gpID3D11Buffer_circleBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "createVertexBuffer(): Failed For Circle Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // ========== SETUP SQUARE ==========
    const float squareVertices[] = {
        -0.2f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,
        -0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f,
         0.2f, -0.2f, 0.0f,   0.2f,  0.2f, 0.0f,
        -0.2f,  0.2f, 0.0f,   0.2f,  0.2f, 0.0f
    };

    hr = createVertexBuffer(squareVertices, sizeof(squareVertices), &gpID3D11Buffer_squareBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "createVertexBuffer(): Failed For Square Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    // ========== SETUP TRIANGLE ==========
    const float triangleVertices[] = {
         0.0f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,
         0.0f,  0.2f, 0.0f,   0.2f, -0.2f, 0.0f,
        -0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f
    };

    hr = createVertexBuffer(triangleVertices, sizeof(triangleVertices), &gpID3D11Buffer_triangleBuffer);
    if(FAILED(hr))
    {
        fopen_s(&gpFile, LogFileName, "a+");
        fprintf(gpFile, "createVertexBuffer(): Failed For Triangle Buffer\n");
        fclose(gpFile);
        gpFile = NULL;
        return hr;
    }

    D3D11_BUFFER_DESC D3D11BufferDesc;

    // Create constant buffer descriptor (for shader uniforms)
    ZeroMemory((void*)&D3D11BufferDesc, sizeof(D3D11BufferDesc));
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

    // Initialize projection matrix
    perspectiveProjectionMatrix = XMMatrixIdentity();

    // Set clear color to black (RGBA)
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
    gpID3D11DeviceContext -> OMSetRenderTargets(1, &gpID3D11RenderTargetView, NULL);
    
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

// Create vertex buffer
HRESULT createVertexBuffer(const float* vertexData, UINT dataSize, ID3D11Buffer** ppBuffer)
{
    D3D11_BUFFER_DESC d3d11BufferDesc;
    ZeroMemory(&d3d11BufferDesc, sizeof(D3D11_BUFFER_DESC));
    d3d11BufferDesc.Usage = D3D11_USAGE_DEFAULT;
    d3d11BufferDesc.ByteWidth = dataSize;
    d3d11BufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    d3d11BufferDesc.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA d3d11SubresourceData;
    ZeroMemory(&d3d11SubresourceData, sizeof(D3D11_SUBRESOURCE_DATA));
    d3d11SubresourceData.pSysMem = vertexData;

    return gpID3D11Device->CreateBuffer(&d3d11BufferDesc, &d3d11SubresourceData, ppBuffer);
}

// Draw shape
void drawShape(ID3D11Buffer* pBuffer, UINT vertexCount, D3D11_PRIMITIVE_TOPOLOGY topology, const XMMATRIX& wvpMatrix, const XMVECTOR& color)
{
    if(pBuffer == NULL || vertexCount == 0)
    {
        return;
    }

    UINT stride = sizeof(float) * 3;
    UINT offset = 0;
    gpID3D11DeviceContext->IASetVertexBuffers(0, 1, &pBuffer, &stride, &offset);
    gpID3D11DeviceContext->IASetPrimitiveTopology(topology);

    cbuffer constBuffer;
    ZeroMemory((void*)&constBuffer, sizeof(cbuffer));
    constBuffer.worldViewProjectionMatrix = wvpMatrix;
    constBuffer.lineColor = color;

    gpID3D11DeviceContext->UpdateSubresource(gpID3D11Buffer_constantBuffer, 0, NULL, &constBuffer, 0, 0);
    gpID3D11DeviceContext->Draw(vertexCount, 0);
}

// Render a frame
void display(void)
{
    // Clear render target to background color
    gpID3D11DeviceContext -> ClearRenderTargetView(gpID3D11RenderTargetView, (FLOAT*)clearColor);

    // Build transformation matrices
    XMMATRIX worldMatrix = XMMatrixIdentity();  // Object-to-world transformation
    XMMATRIX viewMatrix = XMMatrixTranslation(0.0f, 0.0f, 2.5f);  // Match OGL scene depth
    XMMATRIX wvpMatrix = XMMatrixIdentity();  // Combined transformation
    
    // Combine transformations: World * View * Projection
    wvpMatrix = worldMatrix * viewMatrix * perspectiveProjectionMatrix;

    if(gbZeroKeyPressed == FALSE)
    {
        if(gbGraphKeyPressed)
        {
            drawShape(gpID3D11Buffer_graphBuffer, (UINT)graphVertexCount, D3D11_PRIMITIVE_TOPOLOGY_LINELIST, wvpMatrix, XMVectorSet(0.0f, 0.0f, 1.0f, 1.0f));

            drawShape(gpID3D11Buffer_axesBuffer, 2, D3D11_PRIMITIVE_TOPOLOGY_LINELIST, wvpMatrix, XMVectorSet(1.0f, 0.0f, 0.0f, 1.0f));

            UINT stride = sizeof(float) * 3;
            UINT offset = sizeof(float) * 3 * 2;
            gpID3D11DeviceContext->IASetVertexBuffers(0, 1, &gpID3D11Buffer_axesBuffer, &stride, &offset);
            gpID3D11DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

            cbuffer constBuffer;
            ZeroMemory((void*)&constBuffer, sizeof(cbuffer));
            constBuffer.worldViewProjectionMatrix = wvpMatrix;
            constBuffer.lineColor = XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f);
            gpID3D11DeviceContext->UpdateSubresource(gpID3D11Buffer_constantBuffer, 0, NULL, &constBuffer, 0, 0);
            gpID3D11DeviceContext->Draw(2, 0);
        }

        if(gbCircleKeyPressed)
        {
            drawShape(gpID3D11Buffer_circleBuffer, (UINT)circleVertexCount, D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP, wvpMatrix, XMVectorSet(1.0f, 1.0f, 0.0f, 1.0f));
        }

        if(gbSquareKeyPressed)
        {
            drawShape(gpID3D11Buffer_squareBuffer, 8, D3D11_PRIMITIVE_TOPOLOGY_LINELIST, wvpMatrix, XMVectorSet(1.0f, 1.0f, 0.0f, 1.0f));
        }

        if(gbTriangleKeyPressed)
        {
            drawShape(gpID3D11Buffer_triangleBuffer, 6, D3D11_PRIMITIVE_TOPOLOGY_LINELIST, wvpMatrix, XMVectorSet(1.0f, 1.0f, 0.0f, 1.0f));
        }
    }
	
    // Present rendered frame to screen
    gpIDXGISwapChain -> Present(0, 0);
}

// Cleanup and release all DirectX resources
void uninitialize(void)
{
    // Release constant buffer
    if(gpID3D11Buffer_constantBuffer)
    {
        gpID3D11Buffer_constantBuffer -> Release();
        gpID3D11Buffer_constantBuffer = NULL;
    }

    // Release vertex position buffer
    if(gpID3D11Buffer_triangleBuffer)
    {
        gpID3D11Buffer_triangleBuffer->Release();
        gpID3D11Buffer_triangleBuffer = NULL;
    }

    if(gpID3D11Buffer_squareBuffer)
    {
        gpID3D11Buffer_squareBuffer->Release();
        gpID3D11Buffer_squareBuffer = NULL;
    }

    if(gpID3D11Buffer_circleBuffer)
    {
        gpID3D11Buffer_circleBuffer->Release();
        gpID3D11Buffer_circleBuffer = NULL;
    }

    if(gpID3D11Buffer_axesBuffer)
    {
        gpID3D11Buffer_axesBuffer->Release();
        gpID3D11Buffer_axesBuffer = NULL;
    }

    if(gpID3D11Buffer_graphBuffer)
    {
        gpID3D11Buffer_graphBuffer->Release();
        gpID3D11Buffer_graphBuffer = NULL;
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