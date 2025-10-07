// OPENGL PP

#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// OpenGL Header Files
#include <gl/glew.h>	// must be included before gl.h
#include <gl/GL.h>
#include <math.h>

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
HWND hwnd = NULL;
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
	AMC_ATTRIBUTE_POSITION = 0
};

// VAOs and VBOs for different shapes
GLuint vao_graph = 0, vbo_graph = 0;
GLuint vao_axes = 0, vbo_axes = 0;
GLuint vao_circle = 0, vbo_circle = 0;
GLuint vao_square = 0, vbo_square = 0;
GLuint vao_triangle = 0, vbo_triangle = 0;

GLuint mvpMatrixUniform = 0;	// mvp = model view position
GLuint colorUniform = 0;

mat4 perspectiveProjectionMatrix;

// Vertex counts
int graphVertexCount = 0;
int circleVertexCount = 0;

BOOL gbCircleKeyPressed = FALSE; // circle toggle
BOOL gbSquareKeyPressed = FALSE; // square toggle
BOOL gbTriangleKeyPressed = FALSE; // triangle toggle
BOOL gbGraphKeyPressed = FALSE; // graph toggle
BOOL gbZeroKeyPressed = FALSE; // Zero toggle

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

    hwnd = CreateWindowW(szAppName, TEXT("Yashraj Gaikwad"),
                         WS_OVERLAPPEDWINDOW,
                         posX, posY, windowWidth, windowHeight,
                         NULL, NULL, hInstance, NULL);

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    // initialize
    int result = initialize();
    if (result != 0)
    {
        fprintf(gpFile, "initialize(): Fail\n");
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

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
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
        
            case 'C':
        case 'c':
            if (gbCircleKeyPressed == FALSE)
            {
                gbCircleKeyPressed = TRUE;
            }
            else
            {
                gbCircleKeyPressed = FALSE;
            }
			
			if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            
            break;
		
		case 'S':
        case 's':
            if (gbSquareKeyPressed == FALSE)
            {
                gbSquareKeyPressed = TRUE;
            }
            else
            {
                gbSquareKeyPressed = FALSE;
            }
			
			if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            
            break;
		
		case 'T':
        case 't':
            if (gbTriangleKeyPressed == FALSE)
            {
                gbTriangleKeyPressed = TRUE;
            }
            else
            {
                gbTriangleKeyPressed = FALSE;
            }
			
			if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
           
            break;
		
		case 'G':
        case 'g':
            if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            else
            {
                gbGraphKeyPressed = FALSE;
            }
            break;
		
		case 'Z':
        case 'z':
            if (gbZeroKeyPressed == FALSE)
            {
                gbZeroKeyPressed = TRUE;
            }
            else
            {
                gbZeroKeyPressed = FALSE;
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

int initialize(void)
{
	// function declarations
	void printGLInfo(void);
	void resize(int, int);
	void uninitialize(void);
	
	
	GLenum glewResult;
	GLint status = 0;
	GLint infoLogLength = 0;
	GLchar *szInfoLog = NULL;
	
    PIXELFORMATDESCRIPTOR pfd;
    int iPixelFormatIndex = 0;

    // Pixelformat descriptor initialization
    ZeroMemory((void *)&pfd, sizeof(PIXELFORMATDESCRIPTOR));

    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cRedBits = 8;
    pfd.cGreenBits = 8;
    pfd.cBlueBits = 8;
    pfd.cAlphaBits = 8;
	pfd.cDepthBits = 32;	// 24 in mobile

    // Get DC
    ghdc = GetDC(hwnd);
    if (ghdc == NULL)
    {
        fprintf(gpFile, "GetDC Function Failed \n");
        return (-1);
    }

    // Get matching pixel format index using hdc and pfd
    iPixelFormatIndex = ChoosePixelFormat(ghdc, &pfd);
    if (iPixelFormatIndex == 0)
    {
        fprintf(gpFile, "ChoosePixelFormat Failed \n");
        return (-2);
    }

    // Select the pixelformat of found index
    if (SetPixelFormat(ghdc, iPixelFormatIndex, &pfd) == FALSE)
    {
        fprintf(gpFile, "SetPixelFormat Failed \n");
        return (-3);
    }

    // Create rendering context using hdc, pfd, and iPixelFormatIndex
    ghrc = wglCreateContext(ghdc);
    if (ghrc == NULL)
    {
        fprintf(gpFile, "wglCreateContext Failed \n");
        return (-4);
    }

    if (wglMakeCurrent(ghdc, ghrc) == FALSE)
    {
        fprintf(gpFile, "wglMakeCurrent Failed \n");
        return (-5);
    }
	
	// Initialize GLEW
	glewResult = glewInit();
	
	if(glewResult != GLEW_OK)
	{
		fprintf(gpFile, "glewInit() Failed. \n");
		return (-6);
	}
	
	printGLInfo();
	
	// Long Code
	
	// Vertex Shader
	
	// 1. Write shader source code
	// positions,vertex, normal, texcoord
	const GLchar *vertexShaderSourceCode = 
	"#version 460 core\n " \
	
	"in vec4 aPosition; \n"\
	
	"uniform mat4 uMVPMatrix; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
	
	"gl_Position = uMVPMatrix * aPosition; \n"\
	
	"}\n"; 
	
	// 2. create shader object
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
	
	// 3. give the shader source code to shader object
	glShaderSource(vertexShaderObject, 1, (const GLchar **)&vertexShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(vertexShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Vertex Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Fragment Shader
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	// 1. write shader source code
	// lighting, textures, colors
	const GLchar* fragmentShaderSourceCode = 
	"#version 460 core \n" \
	
	"uniform vec3 uColor; \n"\
	"out vec4 FragColor; \n"\
	
	"void main(void) \n" \
	"{ \n" \
	"    FragColor = vec4(uColor, 1.0); \n" \
	"} \n" ;

	// 2. create shader object
	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
	
	// 3. give shader source code to shader object
	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(fragmentShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Fragment Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Link
	
	// 1. create shaderProgramObject
	shaderProgramObject = glCreateProgram();
	
	// 2. Attach shader objects to shaderProgramObject
	glAttachShader(shaderProgramObject, vertexShaderObject);
	glAttachShader(shaderProgramObject, fragmentShaderObject);
	
	// Bind shader attribute at a certain index in shader to same index in host program
	// memory mapped
	// cpu 0 = gpu 0
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");

	// 3. Link shader objects to shaderProgramObject
	glLinkProgram(shaderProgramObject);
	
	// 4. check for link error log
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Shader Program Link Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Get the required uniformed location from shader
	// 0th index of uniform position in gpu
	// attributes = data does not change on runtime
	mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
	colorUniform = glGetUniformLocation(shaderProgramObject, "uColor");
	
	// ========== SETUP GRAPH PAPER GRID ==========
	// Generate graph grid lines (horizontal + vertical)
	GLfloat graphVertices[320 * 3]; // 40 lines * 2 vertices * 2 (h+v) * 3 coords = 480 floats
	int idx = 0;
	int totalLines = 20;
	float spacing = 0.05f;
	
	// Horizontal lines (above and below X-axis)
	for (int i = 1; i <= totalLines; i++)
	{
		float yPosUp = i * spacing;
		float yPosDown = -i * spacing;
		
		// Line above X-axis
		graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;
		graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;
		
		// Line below X-axis
		graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
		graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
	}
	
	// Vertical lines (left and right of Y-axis)
	for (int i = 1; i <= totalLines; i++)
	{
		float xPosRight = i * spacing;
		float xPosLeft = -i * spacing;
		
		// Line right of Y-axis
		graphVertices[idx++] = xPosRight; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
		graphVertices[idx++] = xPosRight; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;
		
		// Line left of Y-axis
		graphVertices[idx++] = xPosLeft; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
		graphVertices[idx++] = xPosLeft; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;
	}
	
	graphVertexCount = idx / 3;
	
	glGenVertexArrays(1, &vao_graph);
	glBindVertexArray(vao_graph);
	glGenBuffers(1, &vbo_graph);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_graph);
	glBufferData(GL_ARRAY_BUFFER, sizeof(graphVertices), graphVertices, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	
	// ========== SETUP AXES (X and Y) ==========
	GLfloat axesVertices[] = {
		-1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,  // X-axis (red)
		 0.0f, -1.0f, 0.0f,  0.0f, 1.0f, 0.0f   // Y-axis (green)
	};
	
	glGenVertexArrays(1, &vao_axes);
	glBindVertexArray(vao_axes);
	glGenBuffers(1, &vbo_axes);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_axes);
	glBufferData(GL_ARRAY_BUFFER, sizeof(axesVertices), axesVertices, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	
	// ========== SETUP CIRCLE ==========
	int numSegments = 100;
	GLfloat circleVertices[100 * 3];
	float radius = 0.2f;
	for(int i = 0; i < numSegments; i++)
	{
		float theta = 2.0f * M_PI * ((float)i / (float)numSegments);
		circleVertices[i * 3 + 0] = radius * cosf(theta);
		circleVertices[i * 3 + 1] = radius * sinf(theta);
		circleVertices[i * 3 + 2] = 0.0f;
	}
	circleVertexCount = numSegments;
	
	glGenVertexArrays(1, &vao_circle);
	glBindVertexArray(vao_circle);
	glGenBuffers(1, &vbo_circle);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_circle);
	glBufferData(GL_ARRAY_BUFFER, sizeof(circleVertices), circleVertices, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	
	// ========== SETUP SQUARE ==========
	GLfloat squareVertices[] = {
		-0.2f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,  // Left edge
		-0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f,  // Bottom edge
		 0.2f, -0.2f, 0.0f,   0.2f,  0.2f, 0.0f,  // Right edge
		-0.2f,  0.2f, 0.0f,   0.2f,  0.2f, 0.0f   // Top edge
	};
	
	glGenVertexArrays(1, &vao_square);
	glBindVertexArray(vao_square);
	glGenBuffers(1, &vbo_square);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_square);
	glBufferData(GL_ARRAY_BUFFER, sizeof(squareVertices), squareVertices, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	
	// ========== SETUP TRIANGLE ==========
	GLfloat triangleVertices[] = {
		 0.0f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,  // Left edge
		 0.0f,  0.2f, 0.0f,   0.2f, -0.2f, 0.0f,  // Right edge
		-0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f   // Bottom edge
	};
	
	glGenVertexArrays(1, &vao_triangle);
	glBindVertexArray(vao_triangle);
	glGenBuffers(1, &vbo_triangle);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_triangle);
	glBufferData(GL_ARRAY_BUFFER, sizeof(triangleVertices), triangleVertices, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	
	// Depth Related Code
	glClearDepth(1.0f);			// 
	glEnable(GL_DEPTH_TEST);	//
	glDepthFunc(GL_LEQUAL);		// 
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	
	// glLoadIdentity in resize
	perspectiveProjectionMatrix = mat4::identity();
	
	// warmup resize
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
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Use shaderProgramObject
	glUseProgram(shaderProgramObject);
	
	// Setup matrices
	mat4 modelMatrix = mat4::identity();
	mat4 viewMatrix = vmath::translate(0.0f, 0.0f, -2.5f);
	mat4 mvpMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix;
	
	// Send MVP matrix to shader
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, mvpMatrix);
	
	// ========== DRAW GRAPH PAPER ==========
    if(gbGraphKeyPressed)
	{	
		// Draw blue grid lines
		glUniform3f(colorUniform, 0.0f, 0.0f, 1.0f); // Blue
		glLineWidth(2.0f);
		glBindVertexArray(vao_graph);
		glDrawArrays(GL_LINES, 0, graphVertexCount);
		
		// Draw red X-axis
		glUniform3f(colorUniform, 1.0f, 0.0f, 0.0f); // Red
		glLineWidth(8.0f);
		glBindVertexArray(vao_axes);
		glDrawArrays(GL_LINES, 0, 2);
		
		// Draw green Y-axis
		glUniform3f(colorUniform, 0.0f, 1.0f, 0.0f); // Green
		glDrawArrays(GL_LINES, 2, 2);
	}
	
	// ========== DRAW CIRCLE ==========
	if(gbCircleKeyPressed)
	{
		glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
		glLineWidth(4.0f);
		glBindVertexArray(vao_circle);
		glDrawArrays(GL_LINE_LOOP, 0, circleVertexCount);
	}
	
	// ========== DRAW SQUARE ==========
	if(gbSquareKeyPressed)
	{
		glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
		glLineWidth(4.0f);
		glBindVertexArray(vao_square);
		glDrawArrays(GL_LINES, 0, 8);
	}
	
	// ========== DRAW TRIANGLE ==========
	if(gbTriangleKeyPressed)
	{
		glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
		glLineWidth(4.0f);
		glBindVertexArray(vao_triangle);
		glDrawArrays(GL_LINES, 0, 6);
	}
	
	// ========== CLEAR SCREEN ==========
	if(gbZeroKeyPressed)
	{
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

	// Unbind and cleanup
	glBindVertexArray(0);
	glUseProgram(0);
	
    // Swap buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	// No animation needed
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
	
	// Free all VBOs
	if(vbo_graph)
	{
		glDeleteBuffers(1, &vbo_graph);
		vbo_graph = 0;
	}
	if(vbo_axes)
	{
		glDeleteBuffers(1, &vbo_axes);
		vbo_axes = 0;
	}
	if(vbo_circle)
	{
		glDeleteBuffers(1, &vbo_circle);
		vbo_circle = 0;
	}
	if(vbo_square)
	{
		glDeleteBuffers(1, &vbo_square);
		vbo_square = 0;
	}
	if(vbo_triangle)
	{
		glDeleteBuffers(1, &vbo_triangle);
		vbo_triangle = 0;
	}
	
	// Free all VAOs
	if(vao_graph)
	{
		glDeleteVertexArrays(1, &vao_graph);
		vao_graph = 0;
	}
	if(vao_axes)
	{
		glDeleteVertexArrays(1, &vao_axes);
		vao_axes = 0;
	}
	if(vao_circle)
	{
		glDeleteVertexArrays(1, &vao_circle);
		vao_circle = 0;
	}
	if(vao_square)
	{
		glDeleteVertexArrays(1, &vao_square);
		vao_square = 0;
	}
	if(vao_triangle)
	{
		glDeleteVertexArrays(1, &vao_triangle);
		vao_triangle = 0;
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
        ReleaseDC(hwnd, ghdc);
        ghdc = NULL;
    }

    if (hwnd)
    {
        DestroyWindow(hwnd);
    }
}
