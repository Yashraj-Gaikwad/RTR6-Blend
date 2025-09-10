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
#include "Sphere.h"

// Namespaces
using namespace vmath;

// OpenGL related libraries
#pragma comment(lib, "glew32.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib,"Sphere.lib")

#define WIN_WIDTH 800
#define WIN_HEIGHT 600

#define FBO_WIDTH 512
#define FBO_HEIGHT 512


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
    AMC_ATTRIBUTE_COLOR,
	AMC_ATTRIBUTE_TEXCOORD,
    AMC_ATTRIBUTE_NORMAL
};

GLuint vao_cube = 0;
GLuint vbo_position_cube = 0;
GLuint vbo_texture_cube = 0;

GLuint vao_pyramid = 0;
GLuint vbo_position_pyramid = 0;
GLuint vbo_texture_pyramid = 0;

GLuint mvpMatrixUniform = 0;	// mvp = model view position

GLuint textureSamplerUniform = 0;

mat4 perspectiveProjectionMatrix;

// Texture related global variables
GLuint texture_stone;
GLuint texture_kundali;

// Rotation angles
GLfloat CubeAngle = 0.0f;

GLuint FBO; // Frame buffer object
GLuint RBO; // Render buffer object
GLuint fboTexture;
int fboResult = -1;

// Sphere variables
GLuint shaderProgramObject_pf_sphere = 0;
GLuint shaderProgramObject_pv_sphere = 0;

float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[746];
unsigned short sphere_elements[2280];
unsigned int gNumVertices, gNumElements;

GLuint gVao_sphere = 0;
GLuint gVbo_sphere_position = 0;
GLuint gVbo_sphere_normal = 0;
GLuint gVbo_sphere_element = 0;

GLuint modelMatrixUniform_pv_sphere = 0;
GLuint viewMatrixUniform_pv_sphere = 0;
GLuint projectionMatrixUniform_pv_sphere = 0;

GLuint modelMatrixUniform_pf_sphere = 0;
GLuint viewMatrixUniform_pf_sphere = 0;
GLuint projectionMatrixUniform_pf_sphere = 0;

GLuint laUniform_pv_sphere[3]; // light ambient
GLuint ldUniform_pv_sphere[3]; // light diffuse
GLuint lsUniform_pv_sphere[3]; // light specular

GLuint laUniform_pf_sphere[3]; // light ambient
GLuint ldUniform_pf_sphere[3]; // light diffuse
GLuint lsUniform_pf_sphere[3]; // light specular

GLuint lightPositionUniform_sphere[3];

GLuint kaUniform_pv_sphere = 0; // material ambient
GLuint kdUniform_pv_sphere = 0; // material diffuse
GLuint ksUniform_pv_sphere = 0; // material specular
GLuint materialShininessUniform_pv_sphere = 0;

GLuint kaUniform_pf_sphere = 0; // material ambient
GLuint kdUniform_pf_sphere = 0; // material diffuse
GLuint ksUniform_pf_sphere = 0; // material specular
GLuint materialShininessUniform_pf_sphere = 0;

GLuint LKeyPressUniform_sphere = 0;

vmath::mat4 perspectiveProjectionMatrix_sphere;

struct Light
{
    vmath::vec4 ambient;
    vmath::vec4 diffused;
    vmath::vec4 specular;
    vmath::vec4 position;
};

struct Light light_sphere[3];

GLfloat lightAmbient_sphere[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDefused_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightSpecular_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightPosition_sphere[] = {100.0f, 100.0f, 100.0f, 1.0f};

GLfloat materialAmbient_sphere[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDiffuse_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialSpecular_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialShininess_sphere = 50.0f;

BOOL bPerVertex_sphere = FALSE;
BOOL bPerFragment_sphere = FALSE;
BOOL bLight_sphere = FALSE;

float angle = 0.0f;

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

            case 'L':
            case 'l':
                if (bLight_sphere == FALSE)
                {
                    bLight_sphere = TRUE;
                    bPerVertex_sphere = TRUE;
                }
                else
                {
                    bLight_sphere = FALSE;
                    bPerVertex_sphere = FALSE;
                    bPerFragment_sphere = FALSE;
                }
                break;
            case 'V':
            case 'v':
                if (bPerVertex_sphere == FALSE)
                {
                    bPerVertex_sphere = TRUE;
                    bPerFragment_sphere = FALSE;
                }
                else
                {
                    bPerVertex_sphere = FALSE;
                    bPerFragment_sphere = FALSE;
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
    BOOL createAndPrepareFboForDrawing(unsigned int, unsigned int);
    int initialize_sphere(void);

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
	"in vec2 aTexCoord; \n"\
	
	"uniform mat4 uMVPMatrix; \n"\

	"out vec2 TexCoord; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
		
		"TexCoord = aTexCoord; \n"\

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
	
	"in vec2 TexCoord; \n"\

	"out vec4 FragColor; \n"\

	"uniform sampler2D uTextureSampler; \n"\
	
	"void main(void) \n" \

	"{ \n" \

		"FragColor = texture(uTextureSampler, TexCoord); // Sample the texture \n" \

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
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");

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

    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");
	
	// --- CUBE VERTEX DATA WITH TEXTURE COORDINATES ---
	const GLfloat cube_position[] = {
        // Front Face
        -1.0f, 1.0f, 1.0f,   // top-left
        -1.0f, -1.0f, 1.0f,  // bottom-left
        1.0f, -1.0f, 1.0f,   // bottom-right
        1.0f, -1.0f, 1.0f,   // bottom-right
        1.0f, 1.0f, 1.0f,    // top-right
        -1.0f, 1.0f, 1.0f,   // top-left

        // Right Face
        1.0f, 1.0f, 1.0f,    // top-left
        1.0f, -1.0f, 1.0f,   // bottom-left
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, 1.0f, -1.0f,   // top-right
        1.0f, 1.0f, 1.0f,    // top-left

        // Back Face
        1.0f, 1.0f, -1.0f,   // top-left
        1.0f, -1.0f, -1.0f,  // bottom-left
        -1.0f, -1.0f, -1.0f, // bottom-right
        -1.0f, -1.0f, -1.0f, // bottom-right
        -1.0f, 1.0f, -1.0f,  // top-right
        1.0f, 1.0f, -1.0f,   // top-left

        // Left Face
        -1.0f, 1.0f, -1.0f,  // top-left
        -1.0f, -1.0f, -1.0f, // bottom-left
        -1.0f, -1.0f, 1.0f,  // bottom-right
        -1.0f, -1.0f, 1.0f,  // bottom-right
        -1.0f, 1.0f, 1.0f,   // top-right
        -1.0f, 1.0f, -1.0f,  // top-left

        // Top Face
        -1.0f, 1.0f, -1.0f,  // top-left
        -1.0f, 1.0f, 1.0f,   // bottom-left
        1.0f, 1.0f, 1.0f,    // bottom-right
        1.0f, 1.0f, 1.0f,    // bottom-right
        1.0f, 1.0f, -1.0f,   // top-right
        -1.0f, 1.0f, -1.0f,  // top-left

        // Bottom Face
        -1.0f, -1.0f, 1.0f,  // top-left
        -1.0f, -1.0f, -1.0f, // bottom-left
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, 1.0f,   // top-right
        -1.0f, -1.0f, 1.0f   // top-left
    };

    const GLfloat cube_texture_coordinates[] = {
        // Front Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Right Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Back Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Left Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Top Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Bottom Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f
    };

	// gl begins
	// 1 step
	// vertex array object for arrays of vertex attributes
	// vao_cube can be created anywhere in gpu memory
	glGenVertexArrays(1, &vao_cube);
	
	// 2 step
	glBindVertexArray(vao_cube);
	
	// 3 step
	// position
	// create a buffer in gpu memory for my array
	glGenBuffers(1, &vbo_position_cube);
	
	// array specific buffer
	// data will go in buffer
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cube);

	// Upload data to the bound buffer
	glBufferData(GL_ARRAY_BUFFER,                   // Target
				 sizeof(cube_position),         // Size of data array in bytes
				 cube_position,                 // Pointer to the data array
				 GL_STATIC_DRAW);                   // Usage hint

	// 4 step
	// how to use the buffer data
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	
	// 5 step
	// Enable binding point
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	
	// 6 step
	// unbind
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	
	// Texture Coordinate VBO
	glGenBuffers(1, &vbo_texture_cube);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texture_cube);
	glBufferData(GL_ARRAY_BUFFER, sizeof(cube_texture_coordinates), cube_texture_coordinates, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	
	// vao_cube related step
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

BOOL createAndPrepareFboForDrawing(unsigned int textureWidth, unsigned int textureHeight)
{
    // variable declarations
    GLint maxRenderBufferSize;

    // step 1: check whether textureWidth and textureHeight params are compatible
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize);

    if(maxRenderBufferSize <= textureWidth || maxRenderBufferSize <= textureHeight)
    {
        fprintf(gpFile, "Max Render Buffer Size is less than texture size\n");
        return FALSE;
    }

    // Step 2: Create new Framebuffer for incoming sphere on cube 
    glGenFramebuffers(1, &FBO);

    // Step 3: Bind with newly created framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);

    // Step 4: Create render buffer as placeholder for our depth buffer and frame buffer
    glGenRenderbuffers(1, &RBO);
    
    // Step 5: Bind with RBO
    glGenRenderbuffers(GL_RENDERBUFFER, RBO);

    // Step 6: Give storage to RBO so depth for sphere
    // GL_DEPTH_COMPONENT16 is 16 bits depth for mobiles
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight);

    // Step 7: Create texture object for texture
    glGenTextures(1, &fboTexture);

    // Step 8: Bind with texture object
    glBindTexture(GL_TEXTURE_2D, fboTexture);

    // Step 9: Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Step 10: Give storage to texture object
    // last NULL is empty texture, GL_UNSIGNED_SHORT_5_6_5 is 5+6+5=16 for 16 bits and bit for RGB RED 5, GREEN 6, for BLUE 5, why green have one bit extra for green? beacuse green light is senitive for human eyes
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL);
    
    // Step 11: generate texture mipmaps
    glGenerateMipmap(GL_TEXTURE_2D);

    // Step 12: give above empty texture to framebuffer
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTexture, 0);

    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, RBO);
    
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        fprintf(gpFile, "Frame Buffer Object Incomplete\n");
        return FALSE;
    }
    // Step 13: Unbind FBO
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return TRUE;
}

int initialize_sphere(void)
{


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
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(shaderProgramObject);

    // 1. Create the Model-View Matrix (start as identity)
    mat4 modelViewMatrix = mat4::identity();

    // 2. Create the Translation Matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -6.0f);

    // 3. Apply Translation FIRST (to move the object to its position)
    // This ensures subsequent rotations are around the object's own center
    modelViewMatrix = modelViewMatrix * translateMatrix;

    // 4. Create and Apply Individual Rotation Matrices
    mat4 rotateMatrixX = vmath::rotate(CubeAngle, 1.0f, 0.0f, 0.0f);
    mat4 rotateMatrixY = vmath::rotate(CubeAngle, 0.0f, 1.0f, 0.0f);
    mat4 rotateMatrixZ = vmath::rotate(CubeAngle, 0.0f, 0.0f, 1.0f);
    
    mat4 cube_rotationMatrix = rotateMatrixX * rotateMatrixY * rotateMatrixZ;

    mat4 scaleMatrix = mat4::identity();

    scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);

    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * scaleMatrix * cube_rotationMatrix;    // rotate about itself
    
    mat4 modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;

    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);

    // Activate texture unit 0
    glActiveTexture(GL_TEXTURE0);
    
    // Bind the texture (texture_kundali) to texture unit 0
    glBindTexture(GL_TEXTURE_2D, texture_kundali);
    
    glUniform1i(textureSamplerUniform, 0);

    glBindVertexArray(vao_cube);

    glDrawArrays(GL_TRIANGLES, 0, 36); // 36 vertices for the entire cube (6 faces * 2 triangles/face * 3 vertices/triangle)

    glUseProgram(0);
    SwapBuffers(ghdc);
}

void update(void)
{
    CubeAngle += 0.05f; // Speed for X rotation
    if (CubeAngle >= 360.0f) {
        CubeAngle -= 360.0f;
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

    if(vbo_texture_cube)
	{
	    glDeleteBuffers(1, &vbo_texture_cube);
	    vbo_texture_cube = 0;
	}
	
	// free vbo_position_cube
	if(vbo_position_cube)
	{
		glDeleteBuffers(1, &vbo_position_cube);
		vbo_position_cube = 0;
	}
	
	// free vao_cube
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
