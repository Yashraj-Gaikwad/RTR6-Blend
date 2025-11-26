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

// Custom Header Files
#include "OGL.h"
#include "vmath.h"

// Namespaces
using namespace vmath;

// OpenGL related libraries
#pragma comment(lib, "glew32.lib")
#pragma comment(lib, "opengl32.lib")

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
// Dynamic mesh size (starts at 64x64, can go up to 1024x1024)
unsigned int gMeshWidth = 64;
unsigned int gMeshHeight = 64;
const unsigned int gMeshDepth = 4;
const unsigned int MIN_MESH_SIZE = 64;
const unsigned int MAX_MESH_SIZE = 1024;
const unsigned int MESH_SIZE_STEP = 64;  // Increment/decrement by 64

// Macro for calculating total array size
#define MESH_ARRAY_SIZE (gMeshWidth * gMeshHeight * gMeshDepth)

// Position array - allocated dynamically
float *position = NULL;  // Will be allocated based on mesh size

float animationTime = 0.0f;


// global funtions
	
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
    void reallocateMeshArray(void);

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
        
        // Mesh size controls
        case VK_UP:        
            if (gMeshWidth < MAX_MESH_SIZE && gMeshHeight < MAX_MESH_SIZE)
            {
                gMeshWidth += MESH_SIZE_STEP;
                gMeshHeight += MESH_SIZE_STEP;
                if (gMeshWidth > MAX_MESH_SIZE) gMeshWidth = MAX_MESH_SIZE;
                if (gMeshHeight > MAX_MESH_SIZE) gMeshHeight = MAX_MESH_SIZE;
                fprintf(gpFile, "Mesh size increased to: %u x %u\n", gMeshWidth, gMeshHeight);
                reallocateMeshArray();
            }
            break;

        case VK_DOWN:
            if (gMeshWidth > MIN_MESH_SIZE && gMeshHeight > MIN_MESH_SIZE)
            {
                gMeshWidth -= MESH_SIZE_STEP;
                gMeshHeight -= MESH_SIZE_STEP;
                if (gMeshWidth < MIN_MESH_SIZE) gMeshWidth = MIN_MESH_SIZE;
                if (gMeshHeight < MIN_MESH_SIZE) gMeshHeight = MIN_MESH_SIZE;
                fprintf(gpFile, "Mesh size decreased to: %u x %u\n", gMeshWidth, gMeshHeight);
                reallocateMeshArray();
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

        // Color controls
        case 'R':
        case 'r':
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Wave color: RED\n");
            break;

        case 'G':
        case 'g':
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Wave color: GREEN\n");
            break;

        case 'B':
        case 'b':
            waveColor[0] = 0.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Wave color: BLUE\n");
            break;

        case 'Y':
        case 'y':
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Wave color: YELLOW\n");
            break;

        case 'C':
        case 'c':
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Wave color: CYAN\n");
            break;

        case 'M':
        case 'm':
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Wave color: MAGENTA\n");
            break;

        case 'W':
        case 'w':
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Wave color: WHITE\n");
            break;

        case 'K':
        case 'k':
            waveColor[0] = 0.0f; waveColor[1] = 0.0f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Wave color: BLACK\n");
            break;

        case 'O':
        case 'o':
            waveColor[0] = 1.0f; waveColor[1] = 0.5f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Wave color: ORANGE (default)\n");
            break;

        case 'I':
        case 'i':
            waveColor[0] = 0.5f; waveColor[1] = 0.0f; waveColor[2] = 0.5f;
            fprintf(gpFile, "Wave color: INDIGO\n");
            break;

        case 'V':
        case 'v':
            waveColor[0] = 0.9f; waveColor[1] = 0.5f; waveColor[2] = 0.9f;
            fprintf(gpFile, "Wave color: VIOLET\n");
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
        "uniform vec3 uColor;\n" \
        "void main(void)\n" \
        "{\n" \
        "FragColor=vec4(uColor, 1.0f);\n" \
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
    colorUniform = glGetUniformLocation(shaderProgramObject, "uColor");

    // Allocate position array dynamically based on mesh size
    unsigned int totalElements = gMeshWidth * gMeshHeight * gMeshDepth;
    if(position != NULL)
    {
        free(position);
        position = NULL;
    }
    position = (float *)malloc(totalElements * sizeof(float));
    if(position == NULL)
    {
        fprintf(gpFile, "Memory allocation for position array failed\n");
        return (-7);
    }

    // Initialize position array
    for(unsigned int i = 0; i < totalElements; i++)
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
    glBufferData(GL_ARRAY_BUFFER, MESH_ARRAY_SIZE * sizeof(float), NULL, GL_DYNAMIC_DRAW); 


    // step 6
    glBindBuffer(GL_ARRAY_BUFFER, 0);

     // Color
    // // step 1 : this array is in cpu memory and to put this in gpu memory create buffer in gpu memory
    // glGenBuffers(1, &vbo_color_cpu); // 1st para - how many array, 2nd para - vbo - vertex buffer object (ID of buffer in gpu)

    // // step 2
    // glBindBuffer(GL_ARRAY_BUFFER, vbo_color_cpu);

    // // step 3
    // glBufferData(GL_ARRAY_BUFFER, sizeof(triangle_color), triangle_color, GL_STATIC_DRAW); 

    // // step 4
    // glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL);

    // // step 5
    // glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR);

    // // step 6
    // glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);

    //  From here onwards OpenGL code starts
    // tell openGL to choose the color to clear the screen
    glClearDepth(1.0f);      // depth buffer madhe jaa and saglya value change karayche 1 la
    glEnable(GL_DEPTH_TEST); // depth test enable
    glDepthFunc(GL_LEQUAL);  
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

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
}

void reallocateMeshArray(void)
{
	// Free old position array
	if(position != NULL)
	{
		free(position);
		position = NULL;
	}
	
	// Allocate new position array based on current mesh size
	unsigned int totalElements = gMeshWidth * gMeshHeight * gMeshDepth;
	position = (float *)malloc(totalElements * sizeof(float));
	if(position == NULL)
	{
		fprintf(gpFile, "Memory reallocation for position array failed\n");
		return;
	}
	
	// Initialize position array
	for(unsigned int i = 0; i < totalElements; i++)
	{
		position[i] = 0.0f;
	}
	
	fprintf(gpFile, "Position array reallocated for mesh size: %u x %u\n", gMeshWidth, gMeshHeight);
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
    perspectiveProjectionMatrix = vmath::perspective(45.0f,  // FOV-Y = field of view
                                                (GLfloat)width/ (GLfloat)height,  // aspect ration
                                                0.1f,    // near
                                                100.0f);    // far
    // Set the viewport
    // viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    
}

void display(void)
{
    void sineWave(unsigned int , unsigned int , float);
    // code
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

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
    
    // Set color uniform
    glUniform3f(colorUniform, waveColor[0], waveColor[1], waveColor[2]);

    // bind with vao
    glBindVertexArray(vao);

    // draw sine wave
    sineWave(gMeshWidth, gMeshHeight, animationTime);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);
    glBufferData(GL_ARRAY_BUFFER, MESH_ARRAY_SIZE * sizeof(float), position, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);

    glDrawArrays(GL_POINTS, 0, gMeshWidth * gMeshHeight);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // unuseded shader program object
    glUseProgram(0);

    // Swap buffers
    SwapBuffers(ghdc);
}

void sineWave(unsigned int mesh_width, unsigned int mesh_height, float time)
{
    for(unsigned int i = 0; i < gMeshWidth; i++)
    {
        for(unsigned int j = 0; j < gMeshHeight; j++)
        {
            float u = (float)i / (float)mesh_width;
            float v = (float)j / (float)mesh_height;
            
            u = u * 2.0f - 1.0f;
            v = v * 2.0f - 1.0f;

            float frequency = 4.0f;
            float w = sin(u * frequency + time) * cos(v * frequency + time) * 0.5f;
            
            // Calculate linear index for dynamic array
            unsigned int index = (i * gMeshHeight + j) * gMeshDepth;
            
            position[index + 0] = u;      // X
            position[index + 1] = w;      // Y (height)
            position[index + 2] = v;      // Z
            position[index + 3] = 1.0f;   // W (homogeneous coordinate)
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
	
	// Free dynamically allocated position array
	if(position != NULL)
	{
		free(position);
		position = NULL;
	}
	
    // if fullscreen then restore to normal
    if (gbFullScreen == TRUE)
    {
        toggleFullscreen();
        gbFullScreen = FALSE;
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
