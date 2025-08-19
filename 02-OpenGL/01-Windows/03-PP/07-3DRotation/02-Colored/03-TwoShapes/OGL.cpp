// OPENGL PP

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
	AMC_ATTRIBUTE_POSITION = 0,
	AMC_ATTRIBUTE_COLOR = 1,
};

// For the Triangle
GLuint vao_pyramid = 0;
GLuint vbo_pyramid_position = 0;

// For the Rectangle
GLuint vao_cube = 0;
GLuint vbo_cube_position = 0;

GLuint vbo_cube_color = 0;
GLuint vbo_pyramid_color = 0;

GLuint mvpMatrixUniform = 0;	// mvp = model view position

mat4 perspectiveProjectionMatrix;

// Rotation angles
GLfloat CubeAngle = 0.0f;
GLfloat anglePyramid = 0.0f;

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
	"in vec4 aColor; \n"\
	
	"uniform mat4 uMVPMatrix; \n"\
	
	"out vec4 fs_in_color; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
	
		"gl_Position = uMVPMatrix * aPosition; \n"\
		
		"fs_in_color = aColor; \n"\
	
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
	
	"in vec4 fs_in_color; \n"\
	
	"out vec4 Fragcolor; \n"\
	
	"void main(void) \n" \

	"{ \n" \

		"Fragcolor = fs_in_color; \n" \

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
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor"); // New: Bind color attribute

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
	
	// provide vertex position, color, normal, texcoord, ...etc
	// no glbegin, glend, glvertex3f, 
	const GLfloat pyramid_position[] = {
										
										// Front Face
										0.0f, 1.0f, 0.0f,	
										-1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, 1.0f,
										
										// Right Face
										0.0f, 1.0f, 0.0f,
										1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, -1.0f,
										
										// Back Face
										0.0f, 1.0f, 0.0f,
										1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, -1.0f,
										
										// Left Face
										0.0f, 1.0f, 0.0f,
										-1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, 1.0f

};

	const GLfloat pyramid_colors[] = {
    
	// Front Face 
    // Apex 
    1.0f, 0.0f, 0.0f, 
    // Left Bottom 
    0.0f, 1.0f, 0.0f, 
    // Right Bottom 
    0.0f, 0.0f, 1.0f, 

    // Right Face 
    // Apex 
    1.0f, 0.0f, 0.0f, 
    // Left Bottom 
    0.0f, 0.0f, 1.0f, 
    // Right Bottom 
    0.0f, 1.0f, 0.0f, 

    // Back Face 
    // Apex 
    1.0f, 0.0f, 0.0f, 
    // Left Face 
    0.0f, 1.0f, 0.0f, 
    // Right Face 
    0.0f, 0.0f, 1.0f, 

    // Left Face 
    // Apex 
    1.0f, 0.0f, 0.0f, 
    // Left Bottom 
    0.0f, 0.0f, 1.0f, 
    // Right Bottom 
    0.0f, 1.0f, 0.0f, 
	
	};
	
	//const GLfloat triangle_normals[];
	//const GLfloat triangle_texcoords[];
	
	// gl begins
	// 1 step
	// vertex array object for arrays of vertex attributes
	// vao can be created anywhere in gpu memory
	glGenVertexArrays(1, &vao_pyramid);
	
	// 2 step
	glBindVertexArray(vao_pyramid);
	
	// 3 step
	// position
	// create a buffer in gpu memory for my array
	glGenBuffers(1, &vbo_pyramid_position);
	
	// array specific buffer
	// data will go in buffer
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, vbo_pyramid_position);

	// Upload data to the bound buffer
	glBufferData(GL_ARRAY_BUFFER,                   // Target
				 sizeof(pyramid_position),         // Size of data array in bytes
				 pyramid_position,                 // Pointer to the data array
				 GL_STATIC_DRAW);                   // Usage hint

	// 4 step
	// how to use the buffer data
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	
	// 5 step
	// Enable binding point
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	
	glGenBuffers(1, &vbo_pyramid_color); // Declare vbo_pyramid_color globally/as member
    glBindBuffer(GL_ARRAY_BUFFER, vbo_pyramid_color); // Bind the color VBO
    glBufferData(GL_ARRAY_BUFFER,
                 sizeof(pyramid_colors),
                 pyramid_colors,
                 GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); // 3 components (RGB)
    glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); // Enable the color attribute
	
	// 6 step
	// unbind
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	
	// vao related step
	glBindVertexArray(0);
	
	const GLfloat cube_position[] = {
										
										// Front Face										
										1.0f, 1.0f, 1.0f,
										-1.0f, 1.0f, 1.0f,
										-1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, 1.0f,
										
										// Right Face										
										1.0f, 1.0f, -1.0f,
										1.0f, 1.0f, 1.0f,
										1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, -1.0f,
										
										// Back Face										
										-1.0f, 1.0f, -1.0f,
										1.0f, 1.0f, -1.0f,
										1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, -1.0f,
										
										// Left Face										
										-1.0f, 1.0f, 1.0f,
										-1.0f, 1.0f, -1.0f,
										-1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, 1.0f,
										
										// Top Face										
										1.0f, 1.0f, -1.0f,
										-1.0f, 1.0f, -1.0f,
										-1.0f, 1.0f, 1.0f,
										1.0f, 1.0f, 1.0f,
										
										// Bottom Face										
										1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, 1.0f,

};
	
	GLfloat cube_colors[] =
{
	// front
	1.0f, 0.0f, 0.0f, // top-right of front
	1.0f, 0.0f, 0.0f, // top-left of front
	1.0f, 0.0f, 0.0f, // bottom-left of front
	1.0f, 0.0f, 0.0f, // bottom-right of front

	// right
	0.0f, 0.0f, 1.0f, // top-right of right
	0.0f, 0.0f, 1.0f, // top-left of right
	0.0f, 0.0f, 1.0f, // bottom-left of right
	0.0f, 0.0f, 1.0f, // bottom-right of right

	// back
	1.0f, 1.0f, 0.0f, // top-right of back
	1.0f, 1.0f, 0.0f, // top-left of back
	1.0f, 1.0f, 0.0f, // bottom-left of back
	1.0f, 1.0f, 0.0f, // bottom-right of back

	// left
	1.0f, 0.0f, 1.0f, // top-right of left
	1.0f, 0.0f, 1.0f, // top-left of left
	1.0f, 0.0f, 1.0f, // bottom-left of left
	1.0f, 0.0f, 1.0f, // bottom-right of left

	// top
	0.0f, 1.0f, 0.0f, // top-right of top
	0.0f, 1.0f, 0.0f, // top-left of top
	0.0f, 1.0f, 0.0f, // bottom-left of top
	0.0f, 1.0f, 0.0f, // bottom-right of top

	// bottom
	1.0f, 0.5f, 0.0f, // top-right of bottom
	1.0f, 0.5f, 0.0f, // top-left of bottom
	1.0f, 0.5f, 0.0f, // bottom-left of bottom
	1.0f, 0.5f, 0.0f, // bottom-right of bottom
};
	
	// gl begins
	// 1 step
	glGenVertexArrays(1, &vao_cube);
	
	// 2 step
	glBindVertexArray(vao_cube);
	
	// 3 step
	glGenBuffers(1, &vbo_cube_position);
	
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, vbo_cube_position);

	// Upload data to the bound buffer
	glBufferData(GL_ARRAY_BUFFER,                   // Target
				 sizeof(cube_position),         // Size of data array in bytes
				 cube_position,                 // Pointer to the data array
				 GL_STATIC_DRAW);                   // Usage hint

	// 4 step
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	
	// 5 step
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	
	glGenBuffers(1, &vbo_cube_color); // Declare vbo_cube_color globally/as member
    glBindBuffer(GL_ARRAY_BUFFER, vbo_cube_color); // Bind the color VBO
    glBufferData(GL_ARRAY_BUFFER,
                 sizeof(cube_colors),
                 cube_colors,
                 GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); // 3 components (RGB)
    glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); // Enable the color attribute
	
	// 6 step
	// unbind
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	
	// vao related step
	glBindVertexArray(0);
	
	
	// gl ends
	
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
	
	// Load
	// Use shaderProgramObject
	glUseProgram(shaderProgramObject);
	
	// code
	// matrices
	mat4 modelViewMatrix;
	mat4 modelViewProjectionMatrix;
	mat4 translateMatrix;
	mat4 rotateMatrix;
	mat4 scaleMatrix;
	
	// transformations
	
	// Draw Triangle
	// 1. Create the Model-View Matrix
	modelViewMatrix = mat4::identity();
	
	// 2. Create the Translation Matrix
	rotateMatrix = vmath::rotate(anglePyramid, 0.0f, 1.0f, 0.0f); // Rotate
	
    // The vmath::translate function creates a translation matrix
    translateMatrix = vmath::translate(-1.5f, 0.0f, -6.0f); // Translate on the Z-axis
	
	// 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix * rotateMatrix;	// rotate about itself
	
	// NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
	modelViewProjectionMatrix = mat4::identity();
	
	// order is imp in matrix multiplication
	// 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
	
	// send this matrix to the vertex shader in uniform
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
	
	// Bind the VAO before drawing
	glBindVertexArray(vao_pyramid);
	
	// Draw the vertex arrays
	glDrawArrays(GL_TRIANGLES, 0, 12);
	
	// Draw Rectangle
	// glloadidentity in display
	// 1. Create the Model-View Matrix
	modelViewMatrix = mat4::identity();
	
	// 2. Create the rotation Matrix
	// mat4 rotateMatrixX = vmath::rotate(CubeAngle, 1.0f, 1.0f, 1.0f);	// Sir said dont do this, it doesnt work for vmath
	
	mat4 rotateMatrixX = vmath::rotate(CubeAngle, 1.0f, 0.0f, 0.0f);
    mat4 rotateMatrixY = vmath::rotate(CubeAngle, 0.0f, 1.0f, 0.0f);
    mat4 rotateMatrixZ = vmath::rotate(CubeAngle, 0.0f, 0.0f, 1.0f);
	
	mat4 cube_rotationMatrix = rotateMatrixX * rotateMatrixY * rotateMatrixZ;

    // The vmath::translate function creates a translation matrix
    translateMatrix = vmath::translate(1.5f, 0.0f, -6.0f); // Translate on the Z-axis
	
	scaleMatrix = mat4::identity();

	scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);

	// 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix * scaleMatrix * cube_rotationMatrix;	// rotate about itself
	
	// NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
	
	modelViewProjectionMatrix = mat4::identity();
	
	// order is imp in matrix multiplication
	// 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
	
	// send this matrix to the vertex shader in uniform
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
	
	// Bind the VAO before drawing
	glBindVertexArray(vao_cube);
	
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 4, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 8, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 12, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 16, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 20, 4);

	// Unload
	// Un-use shaderProgramObject
	glUseProgram(0);
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	CubeAngle += 0.1f; // Speed for X rotation
    if (CubeAngle >= 360.0f) {
        CubeAngle -= 360.0f;
    }

	anglePyramid = anglePyramid + 0.1f;
	if(anglePyramid >= 360.0f)
	{
		anglePyramid -= 360.0f;
	}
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
	
	// free vbo_pyramid_position
	if(vbo_pyramid_position)
	{
		glDeleteBuffers(1, &vbo_pyramid_position);
		vbo_pyramid_position = 0;
	}
	
	if (vbo_pyramid_color) { // New: Delete color VBO
        glDeleteBuffers(1, &vbo_pyramid_color);
        vbo_pyramid_color = 0;
    }
	
	// free vao_pyramid
	if(vao_pyramid)
	{
		glDeleteVertexArrays(1, &vao_pyramid);
		vao_pyramid = 0;
	}
	
	// free vbo_cube_position
	if(vbo_cube_position)
	{
		glDeleteBuffers(1, &vbo_cube_position);
		vbo_cube_position = 0;
	}
	
	if (vbo_cube_color) { // New: Delete color VBO
        glDeleteBuffers(1, &vbo_cube_color);
        vbo_cube_color = 0;
    }
	
	// free vao_pyramid
	if(vao_cube)
	{
		glDeleteVertexArrays(1, &vao_cube);
		vao_cube = 0;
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
