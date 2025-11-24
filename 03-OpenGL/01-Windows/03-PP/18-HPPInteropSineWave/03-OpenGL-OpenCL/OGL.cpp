// OPENGL PP
// C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0\include
// C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0\lib\x64
// C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0\include\CL

#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// OpenGL Header Files
#include <gl/glew.h>	// must be included before gl.h
#include <gl/GL.h>

// OpenCL Related Headers
#include <CL/opencl.h>

// Custom Header Files
#include "OGL.h"
#include "vmath.h"

// Namespaces
using namespace vmath;

// OpenGL related libraries
#pragma comment(lib, "glew32.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "OpenCL.lib")

#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// global functions
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// global variables
HWND ghwnd = NULL;
WINDOWPLACEMENT wpPrev = {sizeof(wpPrev)};
BOOL gbFullScreen = FALSE;
DWORD dwStyle;
char LogFileName[] = "Log.txt";
FILE *gpFile = NULL;
BOOL gbActiveWindow = FALSE;  // active window variable
BOOL gbEscKeyPressed = FALSE; // exit key press related

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// shader related variables
GLuint shaderProgramObject = 0;

enum
{
	AMC_ATTRIBUTE_POSITION = 0,
	AMC_ATTRIBUTE_COLOR
};

GLuint vao = 0;
GLuint vbo_position_cpu = 0;
GLuint vbo_color_cpu = 0;

GLuint vbo_gpu;

GLuint mvpMatrixUniform = 0;	// mvp = model view position
GLuint colorUniform = 0;	// color uniform for wave color

mat4 perspectiveProjectionMatrix;

// Color variables
float waveColor[3] = {1.0f, 0.5f, 0.0f};  // Default: Orange
float bgColor[3] = {0.0f, 0.0f, 0.0f};    // Background color (default: black)

// Sine Wave Related variables
// start with 64
// remove const
unsigned int gMeshWidth = 64;
unsigned int gMeshHeight = 64;
const unsigned int gMeshDepth = 4;
const unsigned int MIN_MESH_SIZE = 64;
const unsigned int MAX_MESH_SIZE = 1024;
const unsigned int MESH_SIZE_STEP = 64;  // Increment/decrement by 64 

#define BLOCK_WIDTH 8
#define BLOCK_HEIGHT 8

float animationTime = 0.0f;
BOOL bOnGPU = FALSE;

// OpenCL Variables
cl_int oclResult;
cl_mem oclGraphicsResource = NULL;  // Already a pointer

cl_device_id oclDeviceID;

cl_context oclContext;
cl_command_queue oclCommandQueue;

cl_program oclProgram = NULL;
cl_kernel oclKernel = NULL;

// Position array for mesh (dynamically allocated)
float *position = NULL;

// Macro for mesh array size
#define MESH_ARRAY_SIZE (gMeshWidth * gMeshHeight * gMeshDepth)

	
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
	// local functions
	int initialize(void);
	void display(void);
	void uninitialize(void);
	void update(void);
	
    // local variables
    static TCHAR szAppName[] = TEXT("Yashraj Gaikwad");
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
    wndclass.cbSize = sizeof(WNDCLASSEXW);               //  Use WNDCLASSEXW
    wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC; // own device context for opengl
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

    ghwnd = CreateWindowW(szAppName, TEXT("Yashraj Gaikwad"),
                         WS_OVERLAPPEDWINDOW,
                         posX, posY, windowWidth, windowHeight,
                         NULL, NULL, hInstance, NULL);

    ShowWindow(ghwnd, SW_SHOW);
    UpdateWindow(ghwnd);

    // initialize
    int result = initialize();
    if (result != 0)
    {
        fprintf(gpFile, "initialize(): Fail\n");
        DestroyWindow(ghwnd);
        ghwnd = NULL;
    }
    else
    {
        fprintf(gpFile, "initialize():completed successfully\n");
    }

    // Set this window as foregroung and active window
    SetForegroundWindow(ghwnd);
    SetFocus(ghwnd);

    // Game loop
    while (!bDone)
    {
        if (PeekMessage(&message, NULL, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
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
            if (gbActiveWindow)
            {
                if (gbEscKeyPressed)
                {
                    bDone = TRUE;
                }
                else
                {
                    display();
                    update();
                }
            }
        }
    }

    // Close the log file
    if (gpFile)
    {
        fprintf(gpFile, "Program Exited Successfully \n");
        fclose(gpFile);
        gpFile = NULL;
    }

    return message.wParam;
}

LRESULT CALLBACK WndProc(HWND ghwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    // local variables declarations
	void resize(int, int);
	void toggleFullscreen(void);
	void uninitialize(void);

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

    case WM_ERASEBKGND:

        return (0);

    case WM_SIZE:
        resize(LOWORD(lParam), HIWORD(lParam)); // width, height

        break;

    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_ESCAPE:
            gbEscKeyPressed = TRUE;
            break;
        
        case VK_UP:
            // Increase mesh size
            if (gMeshWidth < MAX_MESH_SIZE)
            {
                gMeshWidth += MESH_SIZE_STEP;
                gMeshHeight += MESH_SIZE_STEP;
                if (gMeshWidth > MAX_MESH_SIZE) gMeshWidth = MAX_MESH_SIZE;
                if (gMeshHeight > MAX_MESH_SIZE) gMeshHeight = MAX_MESH_SIZE;
                fprintf(gpFile, "Mesh size increased to: %u x %u\n", gMeshWidth, gMeshHeight);
                
                // Reallocate position array and GPU buffers
                void reinitializeBuffers(void);
                reinitializeBuffers();
            }
            break;
        
        case VK_DOWN:
            // Decrease mesh size
            if (gMeshWidth > MIN_MESH_SIZE)
            {
                gMeshWidth -= MESH_SIZE_STEP;
                gMeshHeight -= MESH_SIZE_STEP;
                if (gMeshWidth < MIN_MESH_SIZE) gMeshWidth = MIN_MESH_SIZE;
                if (gMeshHeight < MIN_MESH_SIZE) gMeshHeight = MIN_MESH_SIZE;
                fprintf(gpFile, "Mesh size decreased to: %u x %u\n", gMeshWidth, gMeshHeight);
                
                // Reallocate position array and GPU buffers
                void reinitializeBuffers(void);
                reinitializeBuffers();
            }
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
        
        // Processor
        case 'P':
        case 'p':
            bOnGPU = FALSE;
        break;
        
        // HPP
        case 'H':
        case 'h':
            bOnGPU = TRUE;
        break;
        
        // Colors
        case 'R':
        case 'r':
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 0.0f;  // Red
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: RED\n");
        break;
        
        case 'G':
        case 'g':
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;  // Green
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: GREEN\n");
        break;
        
        case 'B':
        case 'b':
            waveColor[0] = 0.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;  // Blue
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: BLUE\n");
        break;
        
        case 'Y':
        case 'y':
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;  // Yellow
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: YELLOW\n");
        break;
        
        case 'I':
        case 'i':
            waveColor[0] = 0.29f; waveColor[1] = 0.0f; waveColor[2] = 0.51f;  // Indigo
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: INDIGO\n");
        break;
        
        case 'V':
        case 'v':
            waveColor[0] = 0.93f; waveColor[1] = 0.51f; waveColor[2] = 0.93f;  // Violet
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: VIOLET\n");
        break;
        
        case 'O':
        case 'o':
            waveColor[0] = 1.0f; waveColor[1] = 0.5f; waveColor[2] = 0.0f;  // Orange
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: ORANGE\n");
        break;
        
        case 'K':
        case 'k':
            waveColor[0] = 0.0f; waveColor[1] = 0.0f; waveColor[2] = 0.0f;  // Black
            bgColor[0] = 0.8f; bgColor[1] = 0.8f; bgColor[2] = 0.8f;  // Light gray background
            fprintf(gpFile, "Color: BLACK (with gray background)\n");
        break;
        
        case 'W':
        case 'w':
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;  // White
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: WHITE\n");
        break;
        
        case 'C':
        case 'c':
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;  // Cyan
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: CYAN\n");
        break;
        
        case 'M':
        case 'm':
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;  // Magenta
            bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;  // Black background
            fprintf(gpFile, "Color: MAGENTA\n");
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

    return DefWindowProc(ghwnd, message, wParam, lParam);
}

void toggleFullscreen(void)
{
    // variable declarations
    MONITORINFO monitorInfo = {sizeof(MONITORINFO)};

    if (gbFullScreen == FALSE)
    {
        dwStyle = GetWindowLong(ghwnd, GWL_STYLE);

        if (dwStyle & WS_OVERLAPPEDWINDOW)
        {
            if (GetWindowPlacement(ghwnd, &wpPrev) &&
                GetMonitorInfo(MonitorFromWindow(ghwnd, MONITORINFOF_PRIMARY), &monitorInfo))
            {

                SetWindowLong(ghwnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(ghwnd, HWND_TOP,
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
        SetWindowLong(ghwnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(ghwnd, &wpPrev);
        SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
        ShowCursor(TRUE);
    }
}

int initialize(void)
{
    // function declarations
    void printGLInfo(void);
    void resize(int, int);
    void uninitialize(void);

    // variable declarations
    PIXELFORMATDESCRIPTOR pFd;
    int iPixelFormatIndex = 0;
    GLenum glewResult;

    // code
    // pixel format descriptor initialization
    ZeroMemory((void *)&pFd, sizeof(PIXELFORMATDESCRIPTOR));
    pFd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pFd.nVersion = 1;
    pFd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pFd.iPixelType = PFD_TYPE_RGBA;
    pFd.cColorBits = 32;
    pFd.cRedBits = 8;
    pFd.cGreenBits = 8;
    pFd.cBlueBits = 8;
    pFd.cAlphaBits = 8;
    pFd.cDepthBits = 32;

    // Get DC
    ghdc = GetDC(ghwnd);
    if (ghdc == NULL)
    {
        fprintf(gpFile, "GetDC Function Failed\n");
        return (-1);
    }

    // Get Matching pixel format index 
    iPixelFormatIndex = ChoosePixelFormat(ghdc, &pFd);
    if (iPixelFormatIndex == 0)
    {
        fprintf(gpFile, "ChoosePixelFormat failed\n");
        return (-2);
    }

    // Select the pixel formats 
    if (SetPixelFormat(ghdc, iPixelFormatIndex, &pFd) == FALSE)
    {
        fprintf(gpFile, "SetPixelFormat function failed\n");
        return (-3);
    }
    
    // create rendering context 
    ghrc = wglCreateContext(ghdc); // bridging API
    if (ghrc == NULL)
    {
        fprintf(gpFile, "wglCreateContext function failed\n");
        return (-4);
    }

    // make this rendering context as current context
    if (wglMakeCurrent(ghdc, ghrc) == FALSE)
    {
        fprintf(gpFile, "MakeCurrentFunction Failed\n");
        return (-5);
    }

    // initialize glew
    glewResult = glewInit(); 
    if (glewResult != GLEW_OK)
    {
        fprintf(gpFile, "glewInit Failed\n");
        return (-6);
    }

    printGLInfo();

    // OpenCL Initialization
    cl_platform_id oclPlatformID;
    cl_device_id* oclDeviceIDs = NULL;
    cl_uint devCount;

    // Get Platform ID
    oclResult = clGetPlatformIDs(1, &oclPlatformID, NULL);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clGetPlatformIDs() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Get OpenCL Related Device Count
    oclResult = clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_GPU, 0, NULL, &devCount);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "First call to clGetDeviceIDs() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }
    else if(devCount == 0)
    {
        fprintf(gpFile, "clGetDeviceIDs() Succeded with no OpenCL Devices.\n");
    }

    // Allocate memory to device ID Array
    oclDeviceIDs = (cl_device_id*)malloc(sizeof(cl_device_id) * devCount);

    // Fill our device id array
    oclResult = clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_GPU, devCount, oclDeviceIDs, NULL);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "Second call to clGetDeviceIDs() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // From array select 0th device
    oclDeviceID = oclDeviceIDs[0];

    // Free the array memory
    free(oclDeviceIDs);

    // Initialize OpenCL Context Properties Array
    // Key-Value Pair
    // OpenGL-OpenCL Interop
    cl_context_properties oclContextProperties[] = 
    {
        CL_GL_CONTEXT_KHR, (cl_context_properties)wglGetCurrentContext(),   // Linux - glXGetCurrentContext()
        CL_WGL_HDC_KHR, (cl_context_properties)wglGetCurrentDC(),   // Linux - CL_GLX_DISPLAY_KHR, glXGetCurrentDisplay()
        CL_CONTEXT_PLATFORM, (cl_context_properties)oclPlatformID,
        0
    };

    // Create opencl context using above array
    oclContext = clCreateContext(oclContextProperties, 1, &oclDeviceID, NULL, NULL, &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateContext() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Create OpenCL Command Queue
    oclCommandQueue = clCreateCommandQueueWithProperties(oclContext, oclDeviceID, 0, &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateCommandQueueWithProperties() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // OpenCL Kernel Source Code
    const char* oclKernelSourceCode = 
    "\n" \
    "__kernel void sineWaveKernel(__global float4 *pos, unsigned int width, unsigned int height, float time)\n" \
    "{\n" \
    "    // code\n" \
    "    unsigned int i = get_global_id(0);  // x\n" \
    "    unsigned int j = get_global_id(1);  // y\n" \
        
    "    float u = (float)i / (float)width;\n" \
    "    float v = (float)j / (float)height;\n" \
                    
    "    u = u * 2.0f - 1.0f;\n" \
    "    v = v * 2.0f - 1.0f;\n" \

    "    float frequency = 4.0f;\n" \
    "    float w = sin(u * frequency + time) * cos(v * frequency + time) * 0.5f;\n" \
        
    "    pos[j * width + i] = (float4)(u, w, v, 1.0f);\n" \
    "}\n";
    
    // Create opencl program using above code
    oclProgram = clCreateProgramWithSource(oclContext, 1, &oclKernelSourceCode, NULL, &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateProgramWithSource() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Build OpenCL program
    oclResult = clBuildProgram(oclProgram, 0, NULL, "-cl-fast-relaxed-math", NULL, NULL);   // prefare performance over maths precision
    if(oclResult != CL_SUCCESS)
    {
        cl_int oclBuildResult;
        char szBuffer[512];

        oclBuildResult = clGetProgramBuildInfo(oclProgram, oclDeviceID, CL_PROGRAM_BUILD_LOG, sizeof(szBuffer), szBuffer, NULL);
        if(oclBuildResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clGetProgramBuildInfo() failed. \n");
            uninitialize();
            exit(EXIT_FAILURE);    
        }
        else 
        {
            fprintf(gpFile, "Program Build Log: \n %s . \n", szBuffer);    
        }

        fprintf(gpFile, "clBuildProgram() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Create OpenCL kernel
    oclKernel = clCreateKernel(oclProgram, "sineWaveKernel", &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateKernel() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // VERTEX SHADER

    // step 1 
    const GLchar *vertexShaderSourceCode =
        "#version 460 core\n" \
        "in vec4 aPosition;\n" \
        "in vec4 aColor;\n" \
        "out vec4 out_color;\n" \
        "uniform mat4 uMVPMatrix;\n" \
        "void main(void)\n" \
        "{\n" \
        "gl_Position=uMVPMatrix*aPosition;\n" \
        "out_color = aColor;\n" \
        "}\n";

    // step 2 
    GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); // parameter of what type of object of shader

    // step 3 (Give shader source code to shader object)
    glShaderSource(vertexShaderObject, 1, (const GLchar **)&vertexShaderSourceCode, NULL); 

    // step 4 (Compile the shader)
    glCompileShader(vertexShaderObject);

    // step 5 shader compilation error checking
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;

    glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status);

    if (status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); // 3rd parameter - actual written length
                fprintf(gpFile, "Vertex shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize();
    }

    // FRAGMENT SHADER
    const GLchar *fragmentShaderSourceCode =
        "#version 460 core\n" \
        "out vec4 FragColor;\n" \
        "in vec4 out_color;\n" \
        "uniform vec3 uWaveColor;\n" \
        "void main(void)\n" \
        "{\n" \
        "FragColor=vec4(uWaveColor, 1.0f);\n" \
        "}\n";

    GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragmentShaderObject, 1, (const GLchar **)&fragmentShaderSourceCode, NULL);

    glCompileShader(fragmentShaderObject);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "Fragment shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize();
    }

    // Create, attach, link shader program object
    shaderProgramObject = glCreateProgram();

    glAttachShader(shaderProgramObject, vertexShaderObject);
    glAttachShader(shaderProgramObject, fragmentShaderObject);

    // bind shader attribute at a certain index in shader to same index in host program
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor");
    glLinkProgram(shaderProgramObject);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "shader Program Link Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize();
    }

    // get the required uniformed location from the shader
    mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
    colorUniform = glGetUniformLocation(shaderProgramObject, "uWaveColor");

    // Allocate position array dynamically
    unsigned int totalSize = gMeshWidth * gMeshHeight * gMeshDepth;
    if (position != NULL)
    {
        free(position);
        position = NULL;
    }
    position = (float *)malloc(totalSize * sizeof(float));
    if (position == NULL)
    {
        fprintf(gpFile, "Failed to allocate position array\n");
        return (-7);
    }
    fprintf(gpFile, "Allocated position array: %u x %u x %u = %u floats\n", gMeshWidth, gMeshHeight, gMeshDepth, totalSize);

    // Initialize position array to 0
    for(unsigned int i = 0; i < totalSize; i++)
    {
        position[i] = 0.0f;
    }
    
    // Vertex array object for arrays of vertex attributes
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // position
    // step 1 :
    glGenBuffers(1, &vbo_position_cpu); 

    // step 2
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);

    // step 3
    unsigned int meshArraySize_cpu = gMeshWidth * gMeshHeight * gMeshDepth;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize_cpu * sizeof(float), NULL, GL_DYNAMIC_DRAW); 

    // step 6
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // GPU
    glGenBuffers(1, &vbo_gpu); 

    // step 2
    glBindBuffer(GL_ARRAY_BUFFER, vbo_gpu);

    // step 3
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * gMeshDepth;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), NULL, GL_DYNAMIC_DRAW); 

    // step 6
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);

    //  From here onwards OpenGL code starts
    // tell openGL to choose the color to clear the screen
    glClearDepth(1.0f);      // depth buffer madhe jaa and saglya value change karayche 1 la
    glEnable(GL_DEPTH_TEST); // depth test enable
    glDepthFunc(GL_LEQUAL);  
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // Create opencl graphics resource
    oclGraphicsResource = clCreateFromGLBuffer(oclContext, CL_MEM_WRITE_ONLY, vbo_gpu, &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateFromGLBuffer() failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Initialize projection matrix
    perspectiveProjectionMatrix = vmath::mat4::identity();
    // warm up resize
    resize(WIN_WIDTH, WIN_HEIGHT);
    return (0);
}

void printGLInfo(void)
{
	// variable declarations
	GLint numExtensions, i;
	
	// code
    fprintf(gpFile, "OpenGL Information \n");
    
    fprintf(gpFile, "****************** \n");
    
    fprintf(gpFile, "OpenGL Vendor : %s \n", glGetString(GL_VENDOR));
    fprintf(gpFile, "OpenGL Renderer : %s \n", glGetString(GL_RENDERER));
    fprintf(gpFile, "OpenGL Version : %s \n", glGetString(GL_VERSION));
	
	fprintf(gpFile, "GLSL Version : %s \n", glGetString(GL_SHADING_LANGUAGE_VERSION));
    
	// Get no. of extensions
	glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);
	
	fprintf(gpFile, "Number of Extensions = %d \n", numExtensions);
	
	// print opengl extensions
	for(i = 0; i < numExtensions; i++)
	{
		//fprintf(gpFile, "%s \n", glGetStringi(GL_EXTENSIONS, i));
	}
	
    fprintf(gpFile, "****************** \n");
}

void resize(int width, int height)
{
    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }
	
	// Do prespective Projection
	// Projection transformation					
	perspectiveProjectionMatrix = vmath::perspective(45.0f, 	// FOV-Y = field of view
													(GLfloat)width/ (GLfloat)height, 	// aspect ration
													0.1f,	// near
													100.0f);	// far
    // Set the viewport
	// viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
	
}

void display(void)
{
    void sineWave(unsigned int , unsigned int , float);
    void uninitialize();

    // code
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Update window title with current mode and mesh size
    TCHAR windowTitle[256];
    const TCHAR *modeStr = bOnGPU ? TEXT("GPU") : TEXT("CPU");
    wsprintf(windowTitle, TEXT("OpenGL-OpenCL Interop Sine Wave Visualization - Mode: %s | Mesh: %u x %u"), modeStr, gMeshWidth, gMeshHeight);
    SetWindowText(ghwnd, windowTitle);

    // use shader program object
    glUseProgram(shaderProgramObject);

    // trasnformation
    vmath::mat4 modelViewMatrix = vmath::mat4::identity(); // this is analogous to glLoadIdentity in display for model view matrix
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    translationMatrix = vmath::translate(0.0f, 0.0f, -1.0f);
    modelViewMatrix = translationMatrix;
    vmath::mat4 modelViewPorjectionMatrix = vmath::mat4::identity(); 
    modelViewPorjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix; // order is important 

    // send above matrix to the shader in uniform 
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewPorjectionMatrix); 

    // send color uniform
    glUniform3fv(colorUniform, 1, waveColor); 

    // bind with vao
    glBindVertexArray(vao);

    if(bOnGPU == TRUE && oclKernel != NULL && oclGraphicsResource != NULL)
    {
        // Set 0th kernel argument
        oclResult = clSetKernelArg(oclKernel, 0, sizeof(cl_mem), &oclGraphicsResource);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 0th Arg \n");
            uninitialize();
            exit(0);
        }

        // Set 1st kernel argument
        oclResult = clSetKernelArg(oclKernel, 1, sizeof(unsigned int), &gMeshWidth);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 1st Arg\n");
            uninitialize();
            exit(0);
        }

        // Set 2nd kernel argument
        oclResult = clSetKernelArg(oclKernel, 2, sizeof(unsigned int), &gMeshHeight);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 2nd Arg\n");
            uninitialize();
            exit(0);
        }

        // Set 3rd kernel argument
        oclResult = clSetKernelArg(oclKernel, 3, sizeof(float), &animationTime);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 3rd Arg\n");
            uninitialize();
            exit(0);
        }

        // step 1
        oclResult = clEnqueueAcquireGLObjects(oclCommandQueue, 1, &oclGraphicsResource, 0, NULL, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clEnqueueAcquireGLObjects() failed \n");
            uninitialize();
            exit(0);
        }

        // Step 2 - Call opencl Kernel
        size_t globalWorkSize[2];
        globalWorkSize[0] = gMeshWidth;
        globalWorkSize[1] = gMeshHeight;

        size_t localWorkSize[8];    
        localWorkSize[0] = 8;
        localWorkSize[1] = 8;

        // Step 4 - Enqueue kernel
        oclResult = clEnqueueNDRangeKernel(oclCommandQueue, oclKernel, 2, NULL, globalWorkSize, localWorkSize, 0, NULL, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clEnqueueNDRangeKernel() failed \n");
            uninitialize();
            exit(0);
        }
        
        // step 5
        oclResult = clEnqueueReleaseGLObjects(oclCommandQueue, 1, &oclGraphicsResource, 0, NULL, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clEnqueueReleaseGLObjects() failed \n");
            uninitialize();
            exit(0);
        }

        // Finish the command queue
        clFinish(oclCommandQueue);

        // Step 5 - Bind GPU buffer (data already in GPU, no glBufferData needed)
        glBindBuffer(GL_ARRAY_BUFFER, vbo_gpu);
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    }   
    else 
    {
        // CPU path: generate sine wave and upload to GPU
        sineWave(gMeshWidth, gMeshHeight, animationTime);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);
        unsigned int meshArraySize = gMeshWidth * gMeshHeight * gMeshDepth;
        glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), position, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    }

    glDrawArrays(GL_POINTS, 0, gMeshWidth * gMeshHeight);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // unuseded shader program object
    glUseProgram(0);

    // Swap buffers
    SwapBuffers(ghdc);
}

void reinitializeBuffers(void)
{
    // Release old OpenCL graphics resource
    if (oclGraphicsResource != NULL)
    {
        clReleaseMemObject(oclGraphicsResource);
        oclGraphicsResource = NULL;
    }
    
    // Delete old GPU buffer
    if (vbo_gpu)
    {
        glDeleteBuffers(1, &vbo_gpu);
        vbo_gpu = 0;
    }
    
    // Reallocate position array
    unsigned int totalSize = gMeshWidth * gMeshHeight * gMeshDepth;
    if (position != NULL)
    {
        free(position);
        position = NULL;
    }
    position = (float *)malloc(totalSize * sizeof(float));
    if (position == NULL)
    {
        fprintf(gpFile, "Failed to reallocate position array\n");
        return;
    }
    fprintf(gpFile, "Reallocated position array: %u x %u x %u = %u floats\n", gMeshWidth, gMeshHeight, gMeshDepth, totalSize);
    
    // Initialize position array to 0
    for(unsigned int i = 0; i < totalSize; i++)
    {
        position[i] = 0.0f;
    }
    
    // Create new GPU buffer
    glGenBuffers(1, &vbo_gpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_gpu);
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * gMeshDepth;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    // Re-register OpenCL graphics resource
    oclGraphicsResource = clCreateFromGLBuffer(oclContext, CL_MEM_WRITE_ONLY, vbo_gpu, &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateFromGLBuffer() failed after resize: Error code %d\n", oclResult);
        oclGraphicsResource = NULL;
    }
    else
    {
        fprintf(gpFile, "OpenCL-OpenGL interop re-initialized successfully for new mesh size.\n");
    }
}

void sineWave(unsigned int mesh_width, unsigned int mesh_height, float time)
{
    for(int i = 0; i < (int)gMeshWidth; i++)
    {
        for(int j = 0; j < (int)gMeshHeight; j++)
        {
            for(int k = 0; k < (int)gMeshDepth; k++)
            {
                float u = (float)i / (float)mesh_width;
                float v = (float)j / (float)mesh_height;
                
                u = u * 2.0f - 1.0f;
                v = v * 2.0f - 1.0f;

                float frequency = 4.0f;
                float w = sin(u * frequency + time) * cos(v * frequency + time) * 0.5f;
                unsigned int index = (i * gMeshHeight * gMeshDepth) + (j * gMeshDepth) + k;
                if(k == 0)
                {
                    position[index] = u;
                }
                if(k == 1)
                {
                    position[index] = w;
                }
                if(k == 2)
                {
                    position[index] = v;
                }
                if(k == 3)
                {
                    position[index] = 1.0f;
                }
            }
        }
    }
}

void update(void)
{
	animationTime += 0.01f; 
}

void uninitialize(void)
{   
    // code
	
    // if fullscreen then restore to normal
    if (gbFullScreen == TRUE)
    {
        toggleFullscreen();
        gbFullScreen = FALSE;
    }
	
    if(vbo_gpu)
    {
        if(oclGraphicsResource)
        {
            clReleaseMemObject(oclGraphicsResource);
            oclGraphicsResource = NULL;
        }    

        glDeleteBuffers(1, &vbo_gpu);
        vbo_gpu = NULL;
    }

    // Free OpenCL
    if (oclKernel) {
      clReleaseKernel(oclKernel);
      oclKernel = NULL;
    }

    if (oclProgram) {
      clReleaseProgram(oclProgram);
      oclProgram = NULL;
    }

    if (oclCommandQueue) {
      clReleaseCommandQueue(oclCommandQueue);
      oclCommandQueue = NULL;
    }

    if (oclContext) {
      clReleaseContext(oclContext);
      oclContext = NULL;
    }

	// free vbo_position_cpu
	if(vbo_position_cpu)
	{
		glDeleteBuffers(1, &vbo_position_cpu);
		vbo_position_cpu = 0;
	}
	
	// free vao
	if(vao)
	{
		glDeleteVertexArrays(1, &vao);
		vao = 0;
	}
	
	// Detach and Delete shaderProgramObject and shaderobjects
	// Generic for all shaders any no. and type
	if(shaderProgramObject)
	{
		glUseProgram(shaderProgramObject);
		
		GLint numShaders = 0;
		
		// Get number of shaders
		glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
		
		if(numShaders > 0)
		{
			// create an array to hold shader objects
			GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
			
			if(pShaders != NULL)
			{
				// get shader objects
				glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
				
				// loop for shaders, detach, delete
				for(GLint i = 0; i < numShaders; i++)
				{
					glDetachShader(shaderProgramObject, pShaders[i]);
					glDeleteShader(pShaders[i]);
					pShaders[i] = 0;
				}
			}
			
			// free
			free(pShaders);
			pShaders = 0;
		}
		
		// delete
		glUseProgram(0);
		glDeleteProgram(shaderProgramObject);
		shaderProgramObject = 0;
	}

    // Make HDC as current context by releasing rendering context and current context
    if (wglGetCurrentContext() == ghrc)
    {
        wglMakeCurrent(NULL, NULL);
    }

    // Delete rendering Context
    if (ghrc)
    {
        wglDeleteContext(ghrc);
        ghrc = NULL;
    }

    // Release DC
    if (ghdc)
    {
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    if (ghwnd)
    {
        DestroyWindow(ghwnd);
    }
}
