// Fullscreen window

#define UNICODE

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>   // for ceil() last used in hpp
#include "D3D.h"

// directx11 headers
#include <d3d11.h>
//#include <dxgi.h> // add if error

#define WIN_WIDTH 800
#define WIN_HEIGHT 600

#pragma comment(lib, "dxgi.lib")    // Direct Graphics Interface
#pragma comment(lib, "d3d11.lib")

// global functions
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void toggleFullscreen(void);

// directx11 variables
IDXGISwapChain* gpIDXGISwapChain = NULL;
ID3D11Device* gpID3D11Device = NULL;    // Physical Device
ID3D11DeviceContext* gpID3D11DeviceContext = NULL;  // Virtual Device
ID3D11RenderTargetView* gpID3D11RenderTargetView = NULL;

float clearColor[4] = {0.0f, 0.0f, 1.0f, 1.0f}; // RGBA

// global variables
HWND hwnd = NULL;
WINDOWPLACEMENT wpPrev = {sizeof(wpPrev)};
BOOL gbFullScreen = FALSE;
DWORD dwStyle;
const char LogFileName[] = "Log.txt";
FILE *gpFile = NULL;
BOOL gbActiveWindow = FALSE;  // active window variable
BOOL gbEscKeyPressed = FALSE; // exit key press related

HRESULT hr = S_OK;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // local funtions
    HRESULT initialize(void);
    HRESULT resize(int, int);
    void display(void);
    void uninitialize(void);

    // local variables
    static TCHAR szAppName[] = TEXT("DirectX11 Yashraj Gaikwad");
    MSG message;
    WNDCLASSEXW wndclass; //  Use WNDCLASSEXW (wide-character version)
    BOOL bDone = FALSE;

    // Create log file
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

    // Window class properties
    wndclass.cbSize = sizeof(WNDCLASSEXW); //  Use WNDCLASSEXW
    wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;    // own device context for opengl
    wndclass.lpfnWndProc = WndProc;
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.hInstance = hInstance;
    wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON)); //  Large icon
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wndclass.lpszMenuName = NULL;
    wndclass.lpszClassName = szAppName;
    wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON)); //  Small icon (for title bar)

    if (!RegisterClassExW(&wndclass)) //  Use RegisterClassExW
    {
        MessageBox(NULL, TEXT("This program requires Windows NT!"), szAppName, MB_ICONERROR);
        return 0;
    }

    // Get screen dimensions
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Define window dimensions
    int windowWidth = 800;
    int windowHeight = 600;

    // Calculate the centered position
    int posX = (screenWidth - windowWidth) / 2;
    int posY = (screenHeight - windowHeight) / 2;

    hwnd = CreateWindowW(szAppName, TEXT("DirectX11 Yashraj Gaikwad"),
                         WS_OVERLAPPEDWINDOW,
                         posX, posY, windowWidth, windowHeight,
                         NULL, NULL, hInstance, NULL);

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
	
	// initialize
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
	
    // Set this window as foregroung and active window
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    // Game loop
    while(!bDone)
    {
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
            if(gbActiveWindow)
            {
                if(gbEscKeyPressed)
                {
                    bDone = TRUE;
                }
                else
                {
                    display();
                }
            }
        }
    }

    uninitialize();
    return message.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    // function declarations
    HRESULT resize(int, int);
    void uninitialize();

    // variable declarations
    HRESULT hr = S_OK;
    
    // code
    switch (message)
    {

    case WM_CREATE:
        ZeroMemory((void *)&wpPrev, sizeof(WINDOWPLACEMENT));
        wpPrev.length = sizeof(WINDOWPLACEMENT);

        break;

    case WM_SETFOCUS:
        gbActiveWindow = TRUE;
    break;

    case WM_KILLFOCUS:
        gbActiveWindow = FALSE;
    break;

    case WM_SIZE:
        if(gpID3D11DeviceContext != NULL)
        {
            hr = resize(LOWORD(lParam), HIWORD(lParam)); // width, height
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
        switch(wParam)
        {
            case VK_ESCAPE:
                gbEscKeyPressed = TRUE;
            break;

            default:
            break;
        }
    break;

    case WM_CHAR:
        switch (wParam)
        {
        case 'F':
        case 'f':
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

        default:
            break;
        }

        break;

    case WM_CLOSE:
    uninitialize();

    break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

void toggleFullscreen(void)
{
    // variable declarations
    MONITORINFO monitorInfo = {sizeof(MONITORINFO)};

    if (gbFullScreen == FALSE)
    {
        dwStyle = GetWindowLong(hwnd, GWL_STYLE);

        if (dwStyle & WS_OVERLAPPEDWINDOW)
        {
            if (GetWindowPlacement(hwnd, &wpPrev) &&
                GetMonitorInfo(MonitorFromWindow(hwnd, MONITORINFOF_PRIMARY), &monitorInfo))
            {

                SetWindowLong(hwnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(hwnd, HWND_TOP,
                             monitorInfo.rcMonitor.left,
                             monitorInfo.rcMonitor.top,
                             monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                             monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
                             SWP_NOZORDER | SWP_FRAMECHANGED);
            }
        }
        ShowCursor(FALSE);
    }
    else
    {
        SetWindowLong(hwnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd, &wpPrev);
        SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
        ShowCursor(TRUE);
    }
}

HRESULT initialize(void)
{
    // function declarations
	void printDXInfo(void);
    HRESULT resize(int, int);

    // variables
    HRESULT hr = S_OK;
    DXGI_SWAP_CHAIN_DESC dxgiSwapChainDesc;

    // code
    
    // SwapChainDesc Initialization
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

    // get dxgiSwapChain, D3D11 device, D3D11 Device Context, Driver, Feature Level at once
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

    // set clear color
    clearColor[0] = 0.0f;
    clearColor[1] = 0.0f;
    clearColor[2] = 1.0f;
    clearColor[3] = 1.0f;   

    // warmup resize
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

void printDXInfo(void)
{
    // variable declarations
    IDXGIFactory *pIDXGIFactory = NULL;
    IDXGIAdapter *pIDXGIAdapter = NULL;
    DXGI_ADAPTER_DESC dxgiAdapterDesc;
    HRESULT hr = S_OK;
    char str[255];
    UINT adapterIndex = 0;

    // code
    hr = CreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&pIDXGIFactory);

    if(FAILED(hr))
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "CreateDXGIFactory() Failed For %d \n", hr);
        fclose(gpFile);
        goto cleanup;
    }
    
    // available adapter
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

HRESULT resize(int width, int height)
{
    // release the render target view if present
    if(gpID3D11RenderTargetView)
    {
        gpID3D11RenderTargetView -> Release();
        gpID3D11RenderTargetView = NULL;
    }

    // resize the swap chain
    gpIDXGISwapChain -> ResizeBuffers(1, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
    
    // get the buffer from swap chain for render target view
    ID3D11Texture2D *pID3D11Texture2D_backBuffer = NULL;
    gpIDXGISwapChain -> GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pID3D11Texture2D_backBuffer);

    // create render target view from above textured swapchain buffer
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
    
    // release the back buffer pointer
    pID3D11Texture2D_backBuffer -> Release();
    pID3D11Texture2D_backBuffer = NULL;

    // set render target
    // OM - Output Merger
    gpID3D11DeviceContext -> OMSetRenderTargets(1, &gpID3D11RenderTargetView, NULL);
    
    // initialize viewport structure
    D3D11_VIEWPORT d3d11Viewport;
    ZeroMemory((void*) &d3d11Viewport, sizeof(D3D11_VIEWPORT));
    
    d3d11Viewport.TopLeftX = 0.0f;
    d3d11Viewport.TopLeftY = 0.0f;
    d3d11Viewport.Width = (FLOAT)width;
    d3d11Viewport.Height = (FLOAT)height;
    d3d11Viewport.MinDepth = 0.0f;
    d3d11Viewport.MaxDepth = 1.0f;

    // set the viewport
    gpID3D11DeviceContext -> RSSetViewports(1, &d3d11Viewport);

    return S_OK;
}

void display(void)
{
    // code

    // Clear Color
    // clear render target view to clear the color
    gpID3D11DeviceContext -> ClearRenderTargetView(gpID3D11RenderTargetView, (FLOAT*)clearColor);

    // Swap Buffers
    gpIDXGISwapChain -> Present(0, 0);
}

void uninitialize(void)
{
	if(gpID3D11RenderTargetView)
    {
        gpID3D11RenderTargetView -> Release();
        gpID3D11RenderTargetView = NULL;
    }

    if(gpID3D11DeviceContext)
    {
        gpID3D11DeviceContext -> Release();
        gpID3D11DeviceContext = NULL;
    }

    if(gpIDXGISwapChain)
    {
        gpIDXGISwapChain -> Release();
        gpIDXGISwapChain = NULL;
    }
    
    if(gpID3D11Device)
    {
        gpID3D11Device -> Release();
        gpID3D11Device = NULL;
    }
    
    // Close the log file
    if (gpFile)
    {
        gpFile = fopen(LogFileName, "a+");
        fprintf(gpFile, "Program Exited Successfully \n");
        fclose(gpFile);
        gpFile = NULL;
    }

}