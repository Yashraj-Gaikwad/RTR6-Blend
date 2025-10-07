// OPENGL PP

#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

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

// Window dimensions
int giWindowWidth = WIN_WIDTH;
int giWindowHeight = WIN_HEIGHT;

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

// Rotation angles
GLfloat angleCube = 0.0f;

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

float Angle = 0.0f;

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
        giWindowWidth = LOWORD(lParam);
        giWindowHeight = HIWORD(lParam);
        resize(giWindowWidth, giWindowHeight); // width, height

        break;

    case WM_KEYDOWN:
        switch (wParam)
        {
            case VK_ESCAPE:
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

    case WM_CHAR:
        switch (wParam)
        {
            case 'F':
            case 'f':
                if (bPerFragment_sphere == FALSE)
                {
                    bPerFragment_sphere = TRUE;
                    bPerVertex_sphere = FALSE;
                }
                else
                {
                    bPerFragment_sphere = FALSE;
                    bPerVertex_sphere = FALSE;
                    // bLight = FALSE;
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

            case 'Q':
            case 'q':
            gbEscKeyPressed = TRUE;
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
	
    glEnable(GL_TEXTURE_2D);

	// glLoadIdentity in resize
	perspectiveProjectionMatrix = mat4::identity();
	
	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    // create FBO and if successful call initialize sphere
    if(createAndPrepareFboForDrawing(FBO_WIDTH, FBO_HEIGHT) == TRUE)
    {
        fprintf(gpFile, "FBO creation successful\n");
        fboResult = initialize_sphere();
        if(fboResult != 0)
        {
            fprintf(gpFile, "initialize_sphere Failed\n");
            return(-1);
        }else{
            fprintf(gpFile, "initialize_sphere Successful\n");
        }
    }
    else{
        fprintf(gpFile, "FBO creation failed\n");
        return(-2);
    }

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
    glBindRenderbuffer(GL_RENDERBUFFER, RBO);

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
    // function declarations
    void resize_sphere(int, int);
    void uninitialize_sphere(void);

    // variable declarations
    
    // PER VERTEX
    // VERTEX SHADER
    const GLchar *vertexShaderSourceCode_pv =
        "#version 460 core\n"\
        
        "in vec4 aPosition;\n"\
        "in vec3 aNormal;\n"\
        
        "out vec3 out_Phong_ADS_Light;\n"\
        
        "uniform mat4 uModelMatrix;\n"\
        "uniform mat4 uViewMatrix;\n"\
        "uniform mat4 uProjectionMatrix;\n"\
        "uniform vec3 uLa[3];\n"\
        "uniform vec3 uLd[3];\n"\
        "uniform vec3 uLs[3];\n"\
        "uniform vec3 uKa;\n"\
        "uniform vec3 uKd;\n"\
        "uniform vec3 uKs;\n"\
        "uniform float uMaterialShininess;\n"\
        "uniform int uLKeyIsPressed;\n"\
        "uniform vec4 uLightPosition[3];\n"\
        
        "void main(void)\n"\
        "{\n"\
            "gl_Position=uProjectionMatrix*uViewMatrix*uModelMatrix*aPosition;\n"\
            
            "if(uLKeyIsPressed == 1)\n"\
            "{\n"\
                "vec4 eyeCoordinate = uViewMatrix * uModelMatrix * aPosition;\n"\
                "mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n"\
                "vec3 transformedNormal = normalize(normalMatrix * aNormal);\n"\
                "vec3 viewerVector = normalize(-eyeCoordinate.xyz);\n"\
                "vec3 lightDirection[3];\n"\
                "vec3 ambientLight[3];\n"\
                "vec3 diffuseLight[3];\n"\
                "vec3 reflectionVector[3];\n"\
                "vec3 specularLight[3];\n"\
                "out_Phong_ADS_Light = vec3(0.0f, 0.0f, 0.0f);\n"\
                
                "for(int i=0; i<3; i++)\n"\
                "{\n"\
                    "lightDirection[i] = normalize(vec3(uLightPosition[i] - eyeCoordinate));\n"\
                    "ambientLight[i] = uLa[i] * uKa;\n"\
                    "diffuseLight[i] = uLd[i] * uKd * max(dot(lightDirection[i], transformedNormal), 0.0);\n"\
                    "reflectionVector[i] = reflect(-lightDirection[i], transformedNormal);\n"\
                    "specularLight[i] = uLs[i] * uKs * pow(max(dot(reflectionVector[i], viewerVector), 0.0f), uMaterialShininess);\n"\
                    "out_Phong_ADS_Light = out_Phong_ADS_Light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n"\
                    "}\n"\
                "}\n"\
                
            "else\n"\
            "{\n"\
                "out_Phong_ADS_Light = vec3(1.0f, 1.0f, 1.0f);\n"\
            "}\n"\
        "}\n";

        // step 2 (Create the shader object)
    GLuint vertexShaderObject_pv = glCreateShader(GL_VERTEX_SHADER); // parameter of what type of object of shader

    // step 3 (Give shader source code to shader object)
    glShaderSource(vertexShaderObject_pv, 1, (const GLchar **)&vertexShaderSourceCode_pv, NULL); // 1st para - kunala dyaycha aahe,  2nd Parameter - how many shader you are giving, 3rd para - array of source codes, 4th para - if you give multiple shaders in third parameter then we have to give base address of array of length of every shader in that array, here we are giving 1 hence it is NULL

    // step 4 (Compile the shader)
    glCompileShader(vertexShaderObject_pv);

    // step 5 shader compilation error checking
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;

    glGetShaderiv(vertexShaderObject_pv, GL_COMPILE_STATUS, &status);

    if (status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject_pv, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject_pv, infoLogLength, NULL, szInfoLog); // 3rd parameter - actual written length
                fprintf(gpFile, "Vertex shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // FRAGMENT SHADER
    const GLchar *fragmentShaderSourceCode_pv =
        "#version 460 core\n"\
        "out vec4 FragColor;\n"\
        "in vec3 out_Phong_ADS_Light;\n"\
        "void main(void)\n"\
        "{\n"\
        "FragColor=vec4(out_Phong_ADS_Light, 1.0f);\n"\
        "}\n";

    GLuint fragmentShaderObject_pv = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragmentShaderObject_pv, 1, (const GLchar **)&fragmentShaderSourceCode_pv, NULL);

    glCompileShader(fragmentShaderObject_pv);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetShaderiv(fragmentShaderObject_pv, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject_pv, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject_pv, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "Fragment shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // Create, attach, link shader program object
    shaderProgramObject_pv_sphere = glCreateProgram();

    glAttachShader(shaderProgramObject_pv_sphere, vertexShaderObject_pv);
    glAttachShader(shaderProgramObject_pv_sphere, fragmentShaderObject_pv);

    // bind shader attribute at a certain index in shader to same index in host program
    glBindAttribLocation(shaderProgramObject_pv_sphere, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_pv_sphere, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_pv_sphere);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetProgramiv(shaderProgramObject_pv_sphere, GL_LINK_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject_pv_sphere, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject_pv_sphere, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "shader Program Link Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // get the required uniformed location from the shader
    modelMatrixUniform_pv_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uModelMatrix");
    viewMatrixUniform_pv_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uViewMatrix");
    projectionMatrixUniform_pv_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uProjectionMatrix");

    // for light 1
    laUniform_pv_sphere[0] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLa[0]");
    ldUniform_pv_sphere[0] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLd[0]");
    lsUniform_pv_sphere[0] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLs[0]");
    lightPositionUniform_sphere[0] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLightPosition[0]");

    // for light 2
    laUniform_pv_sphere[1] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLa[1]");
    ldUniform_pv_sphere[1] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLd[1]");
    lsUniform_pv_sphere[1] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLs[1]");
    lightPositionUniform_sphere[1] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLightPosition[1]");

    // for light 3
    laUniform_pv_sphere[2] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLa[2]");
    ldUniform_pv_sphere[2] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLd[2]");
    lsUniform_pv_sphere[2] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLs[2]");
    lightPositionUniform_sphere[2] = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLightPosition[2]");

    kaUniform_pv_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uKa");
    kdUniform_pv_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uKd");
    ksUniform_pv_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uKs");
    materialShininessUniform_pv_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uMaterialShininess");

    LKeyPressUniform_sphere = glGetUniformLocation(shaderProgramObject_pv_sphere, "uLKeyIsPressed");


    // PER FRAGMENT
    // step 1 (Write the shaders source code)
    const GLchar *vertexShaderSourceCode_pf =
        "#version 460 core\n"\
        
        "in vec4 aPosition;\n"\
        "in vec3 aNormal;\n"\
        
        "uniform mat4 uModelMatrix;\n"\
        "uniform mat4 uViewMatrix;\n"\
        "uniform mat4 uProjectionMatrix;\n"\
        "uniform vec4 uLightPosition[3];\n"\
        "uniform int uLKeyIsPressed;\n"\
        
        "out vec3 out_transformedNormals;\n"\
        "out vec3 out_lightDirection[3];\n"\
        "out vec3 out_viewerVector;\n"\
        
        "void main(void)\n"\
        "{\n"\
            "gl_Position=uProjectionMatrix*uViewMatrix*uModelMatrix*aPosition;\n"\
            "if(uLKeyIsPressed == 1)\n"\
            "{\n"\
                "vec4 eyeCoordinate = uViewMatrix * uModelMatrix * aPosition;\n"\
                "mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n"\
                "out_transformedNormals = normalMatrix * aNormal;\n"\
                "for(int i = 0; i < 3; i++)\n"\
                "{\n"\
                    "out_lightDirection[i] = normalize(vec3(uLightPosition[i] - eyeCoordinate));\n"\
                "}\n"\
                    "out_viewerVector = -eyeCoordinate.xyz;\n"\
            "}\n"\
        "}\n";

        // step 2 (Create the shader object)
    GLuint vertexShaderObject_pf = glCreateShader(GL_VERTEX_SHADER); // parameter of what type of object of shader

    // step 3 (Give shader source code to shader object)
    glShaderSource(vertexShaderObject_pf, 1, (const GLchar **)&vertexShaderSourceCode_pf, NULL); // 1st para - kunala dyaycha aahe,  2nd Parameter - how many shader you are giving, 3rd para - array of source codes, 4th para - if you give multiple shaders in third parameter then we have to give base address of array of length of every shader in that array, here we are giving 1 hence it is NULL

    // step 4 (Compile the shader)
    glCompileShader(vertexShaderObject_pf);

    // step 5 shader compilation error checking
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetShaderiv(vertexShaderObject_pf, GL_COMPILE_STATUS, &status);

    if (status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject_pf, infoLogLength, NULL, szInfoLog); // 3rd parameter - actual written length
                fprintf(gpFile, "Vertex shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // FRAGMENT SHADER
    const GLchar *fragmentShaderSourceCode_pf =
        "#version 460 core\n"\
        
        "in vec3 out_transformedNormals;\n"\
        "in vec3 out_lightDirection[3];\n"\
        "in vec3 out_viewerVector;\n"\
        
        "uniform vec3 uLa[3];\n"\
        "uniform vec3 uLd[3];\n"\
        "uniform vec3 uLs[3];\n"\
        "uniform vec3 uKa;\n"\
        "uniform vec3 uKd;\n"\
        "uniform vec3 uKs;\n"\
        "uniform float uMaterialShininess;\n"\
        "uniform int uLKeyIsPressed;\n"\
        
        "out vec4 FragColor;\n"\
        
        "void main(void)\n"\
        "{\n"\
            "vec3 phong_ADS_Light;\n"\
            "if(uLKeyIsPressed == 1)\n"\
            "{\n"\
                "vec3 normalizedTransformedNormals = normalize(out_transformedNormals);\n"\
                "vec3 normalizedLightDirection[3];\n"\
                "for(int i = 0; i < 3; i++)\n"\
                "{\n"
                "normalizedLightDirection[i] = normalize(out_lightDirection[i]);\n"\
                "}\n"\
            
                "vec3 normalizedViewerVector = normalize(out_viewerVector);\n"\
                "vec3 ambientLight[3];\n"\
                "vec3 lightDirection[3];\n"\
                "vec3 diffuseLight[3];\n"\
                "vec3 reflectionVector[3];\n"\
                "vec3 specularLight[3];\n"\
                
                "for(int i = 0; i<3;i++)\n"\
                "{\n"\
                    "ambientLight[i] = uLa[i] * uKa;\n"\
                    "diffuseLight[i] = uLd[i] * uKd * max(dot(normalizedLightDirection[i], normalizedTransformedNormals), 0.0);\n"\
                    "reflectionVector[i] = reflect(-normalizedLightDirection[i], normalizedTransformedNormals);\n"\
                    "specularLight[i] = uLs[i] * uKs * pow(max(dot(reflectionVector[i], normalizedViewerVector), 0.0f), uMaterialShininess);\n"\
                    "phong_ADS_Light =  phong_ADS_Light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n"\
                "}\n"\
            "}\n"\
            "else\n"\
            "{\n"\
                "phong_ADS_Light = vec3(1.0f, 1.0f, 1.0f);\n"\
            "}\n"\
            "FragColor=vec4(phong_ADS_Light, 1.0f);\n"\
        "}\n";

    GLuint fragmentShaderObject_pf = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragmentShaderObject_pf, 1, (const GLchar **)&fragmentShaderSourceCode_pf, NULL);

    glCompileShader(fragmentShaderObject_pf);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetShaderiv(fragmentShaderObject_pf, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject_pf, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "Fragment shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // Create, attach, link shader program object
    shaderProgramObject_pf_sphere = glCreateProgram();

    glAttachShader(shaderProgramObject_pf_sphere, vertexShaderObject_pf);
    glAttachShader(shaderProgramObject_pf_sphere, fragmentShaderObject_pf);

    // bind shader attribute at a certain index in shader to same index in host program
    glBindAttribLocation(shaderProgramObject_pf_sphere, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_pf_sphere, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_pf_sphere);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetProgramiv(shaderProgramObject_pf_sphere, GL_LINK_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject_pf_sphere, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "shader Program Link Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // get the required uniformed location from the shader
    modelMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uModelMatrix");
    viewMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uViewMatrix");
    projectionMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uProjectionMatrix");
    laUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[0]");
    ldUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[0]");
    lsUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[0]");
    lightPositionUniform_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[0]");

    laUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[1]");
    ldUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[1]");
    lsUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[1]");
    lightPositionUniform_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[1]");

    laUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[2]");
    ldUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[2]");
    lsUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[2]");
    lightPositionUniform_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[2]");

    kaUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKa");
    kdUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKd");
    ksUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKs");
    materialShininessUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uMaterialShininess");

    LKeyPressUniform_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLKeyIsPressed");
    
    getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices = getNumberOfSphereVertices();
    gNumElements = getNumberOfSphereElements();

    // Vertex array object for arrays of vertex attributes
    glGenVertexArrays(1, &gVao_sphere);
    glBindVertexArray(gVao_sphere);

    // position
    // step 1 : this array is in cpu memory and to put this in gpu memory create buffer in gpu memory
    glGenBuffers(1, &gVbo_sphere_position); // 1st para - how many array, 2nd para - vbo - vertex buffer object (ID of buffer in gpu)

    // step 2
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);

    // step 3
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_vertices), sphere_vertices, GL_STATIC_DRAW); // 1st - buffer kutha bind jhala aahe , 2nd - size of buffer, 3rd - data, 4th - type of data(static or dynamic)

    // step 4
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);

    // step 5
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);

    // step 6
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // normal vbo
    glGenBuffers(1, &gVbo_sphere_normal);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // element vbo
    glGenBuffers(1, &gVbo_sphere_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    glBindVertexArray(0);
    //  From here onwards OpenGL code starts
    // tell openGL to choose the color to clear the screen
    glClearDepth(1.0f);      // depth buffer madhe jaa and saglya value change karayche 1 la
    glEnable(GL_DEPTH_TEST); // depth test enable
    glDepthFunc(GL_LEQUAL);  // lequal mhanje tay tay fragments la pass kar jyachyi value clearDepth value peksha less asel.....lEqual mhanje less than or equal to
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    perspectiveProjectionMatrix_sphere = vmath::mat4::identity(); // this is analogous to glLoadIdentity in FFP

    // initialization of three lights
    light_sphere[0].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].diffused = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].specular = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);


    light_sphere[1].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[1].diffused = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    light_sphere[1].specular = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    

    light_sphere[2].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[2].diffused = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    light_sphere[2].specular = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);


    // warm up resize
    resize_sphere(FBO_WIDTH, FBO_HEIGHT);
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

void resize_sphere(int width, int height)
{
    // code
    // if height becomes less than 0 it make it 1
    if (height <= 0)
    {
        height = 1;
    }

    // set the viewport
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

    perspectiveProjectionMatrix_sphere = vmath::perspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
}

void display(void)
{
    void resize(int width, int height);
    void display_sphere(void);
    // code

    // call sphere related code
    if(fboResult == 0) // means initialize_sphere executed successfully in initilize()
    {
        display_sphere();
    }
    // call cube's resize to compensate sphere's resize
    resize(giWindowWidth, giWindowHeight);
    
    
    // clear color again to compensate clear color of sphere
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // use shader program object
    glUseProgram(shaderProgramObject);

    // PYRAMID
    // trasnformation
    vmath::mat4 modelViewMatrix = vmath::mat4::identity(); // this is analogous to glLoadIdentity in display for model view matrix
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    vmath::mat4 rotationMatrix = vmath::mat4::identity();
    vmath::mat4 modelViewPorjectionMatrix = vmath::mat4::identity();

    // CUBE
    // trasnformation
    vmath::mat4 rotationMatrixX = vmath::mat4::identity();
    vmath::mat4 rotationMatrixY = vmath::mat4::identity();
    vmath::mat4 rotationMatrixZ = vmath::mat4::identity();

    modelViewMatrix = vmath::mat4::identity(); // this is analogous to glLoadIdentity in display for model view matrix
    translationMatrix = vmath::mat4::identity();
    rotationMatrix = vmath::mat4::identity();
    rotationMatrixX = vmath::rotate(angleCube, 1.0f, 0.0f, 0.0f);
    rotationMatrixY = vmath::rotate(angleCube, 0.0f, 1.0f, 0.0f);
    rotationMatrixZ = vmath::rotate(angleCube, 0.0f, 0.0f, 1.0f);
    rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ;
    translationMatrix = vmath::translate(0.0f, 0.0f, -6.0f);
    vmath::mat4 scaleMatrix = vmath::mat4::identity();
    scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);
    modelViewMatrix = translationMatrix * scaleMatrix * rotationMatrix; // order is important
    modelViewPorjectionMatrix = vmath::mat4::identity();
    modelViewPorjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix; // order is important

    // send above matrix to the shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewPorjectionMatrix);

    // for texture
    // konta texture active aahe
    glActiveTexture(GL_TEXTURE0);

    glBindTexture(GL_TEXTURE_2D, fboTexture);

    glUniform1i(textureSamplerUniform, 0); // 2nd parameter - index of sampler i.e 0,

    // bind with vao
    glBindVertexArray(vao_cube);

    // draw the vertex arrays
    glDrawArrays(GL_TRIANGLES, 0, 6);   // Front face
    glDrawArrays(GL_TRIANGLES, 6, 6);   // Right face
    glDrawArrays(GL_TRIANGLES, 12, 6);  // Back face
    glDrawArrays(GL_TRIANGLES, 18, 6);  // Left face
    glDrawArrays(GL_TRIANGLES, 24, 6);  // Top face
    glDrawArrays(GL_TRIANGLES, 30, 6);  // Bottom face

    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(0);

    // unuseded shader program object
    glUseProgram(0);

    // Swap buffers
    SwapBuffers(ghdc);
}

void display_sphere(void)
{
    void resize_sphere(int, int);
    // do FBO related changes
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    }

    // call sphere's resize to compensate the cube's resize
    resize_sphere(FBO_WIDTH, FBO_HEIGHT);

    // call clearcolor of sphere to compensate the effect of clearcolor of cube
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    // code
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (bPerFragment_sphere)
    {
        glUseProgram(shaderProgramObject_pf_sphere);
    }
    else
    {
        glUseProgram(shaderProgramObject_pv_sphere);
    }
    // glUseProgram(shaderProgramObject_pv);
    

    float theta = (Angle * (M_PI / 180.0f));
    float x = 5.0f + 5.0f * sin(theta);
    float z = 0.0f + 5.0f * cos(theta);
    light_sphere[0].position = vmath::vec4(x, 0.0f, z, 1.0f);

    float z1 = 5.0f + 5.0f * sin(theta);
    float y = 0.0f + 5.0f * cos(theta);
    light_sphere[1].position = vmath::vec4(0.0f, y, z1, 1.0f);

    float y1 = 5.0f + 5.0f * sin(theta);
    float x1 = 0.0f + 5.0f * cos(theta);
    light_sphere[2].position = vmath::vec4(x1, y1, 0.0f, 1.0f);

    vmath::mat4 modelMatrix = vmath::mat4::identity(); // this is analogous to glLoadIdentity in display for model view matrix
    vmath::mat4 ViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();

    translationMatrix = vmath::mat4::identity();
    translationMatrix = vmath::translate(0.0f, 0.0f, -2.0f);
    modelMatrix = translationMatrix; // order is important
    
    // Set uniforms based on active shader
    if (bPerFragment_sphere)
    {
        glUniformMatrix4fv(modelMatrixUniform_pf_sphere, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(viewMatrixUniform_pf_sphere, 1, GL_FALSE, ViewMatrix);
        glUniformMatrix4fv(projectionMatrixUniform_pf_sphere, 1, GL_FALSE, perspectiveProjectionMatrix_sphere);
    }
    else
    {
        glUniformMatrix4fv(modelMatrixUniform_pv_sphere, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(viewMatrixUniform_pv_sphere, 1, GL_FALSE, ViewMatrix);
        glUniformMatrix4fv(projectionMatrixUniform_pv_sphere, 1, GL_FALSE, perspectiveProjectionMatrix_sphere);
    }

    if ((bLight_sphere && bPerVertex_sphere) || (bLight_sphere && bPerFragment_sphere))
    {
        if (bPerVertex_sphere == TRUE)
        {
            glUniform3fv(laUniform_pv_sphere[0], 1, light_sphere[0].ambient);
            glUniform3fv(ldUniform_pv_sphere[0], 1, light_sphere[0].diffused);
            glUniform3fv(lsUniform_pv_sphere[0], 1, light_sphere[0].specular);
            glUniform4fv(lightPositionUniform_sphere[0], 1, light_sphere[0].position);

            glUniform3fv(laUniform_pv_sphere[1], 1, light_sphere[1].ambient);
            glUniform3fv(ldUniform_pv_sphere[1], 1, light_sphere[1].diffused);
            glUniform3fv(lsUniform_pv_sphere[1], 1, light_sphere[1].specular);
            glUniform4fv(lightPositionUniform_sphere[1], 1, light_sphere[1].position);

            glUniform3fv(laUniform_pv_sphere[2], 1, light_sphere[2].ambient);
            glUniform3fv(ldUniform_pv_sphere[2], 1, light_sphere[2].diffused);
            glUniform3fv(lsUniform_pv_sphere[2], 1, light_sphere[2].specular);
            glUniform4fv(lightPositionUniform_sphere[2], 1, light_sphere[2].position);

            glUniform3fv(kaUniform_pv_sphere, 1, materialAmbient_sphere);
            glUniform3fv(kdUniform_pv_sphere, 1, materialDiffuse_sphere);
            glUniform3fv(ksUniform_pv_sphere, 1, materialSpecular_sphere);

            glUniform1f(materialShininessUniform_pv_sphere, materialShininess_sphere);
            glUniform1i(LKeyPressUniform_sphere, 1);
        }
        else if (bPerFragment_sphere)
        {
            glUniform3fv(laUniform_pf_sphere[0], 1, light_sphere[0].ambient);
            glUniform3fv(ldUniform_pf_sphere[0], 1, light_sphere[0].diffused);
            glUniform3fv(lsUniform_pf_sphere[0], 1, light_sphere[0].specular);
            glUniform4fv(lightPositionUniform_sphere[0], 1, light_sphere[0].position);

            glUniform3fv(laUniform_pf_sphere[1], 1, light_sphere[1].ambient);
            glUniform3fv(ldUniform_pf_sphere[1], 1, light_sphere[1].diffused);
            glUniform3fv(lsUniform_pf_sphere[1], 1, light_sphere[1].specular);
            glUniform4fv(lightPositionUniform_sphere[1], 1, light_sphere[1].position);

            glUniform3fv(laUniform_pf_sphere[2], 1, light_sphere[2].ambient);
            glUniform3fv(ldUniform_pf_sphere[2], 1, light_sphere[2].diffused);
            glUniform3fv(lsUniform_pf_sphere[2], 1, light_sphere[2].specular);
            glUniform4fv(lightPositionUniform_sphere[2], 1, light_sphere[2].position);

            glUniform3fv(kaUniform_pf_sphere, 1, materialAmbient_sphere);
            glUniform3fv(kdUniform_pf_sphere, 1, materialDiffuse_sphere);
            glUniform3fv(ksUniform_pf_sphere, 1, materialSpecular_sphere);

            glUniform1f(materialShininessUniform_pf_sphere, materialShininess_sphere);
            glUniform1i(LKeyPressUniform_sphere, 1);
        }
    }
    else
    {
        glUniform1i(LKeyPressUniform_sphere, 0);
    }

    // bind with vao
    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    // draw the vertex arrays
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);

    glBindVertexArray(0);

    // unuseded shader program object
    glUseProgram(0);

    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

void update(void)
{
    angleCube += 0.05f; // Speed for X rotation
    if (angleCube >= 360.0f) {
        angleCube -= 360.0f;
    }
    
    // Update sphere light angle
    Angle += 0.05f;
    if (Angle >= 360.0f) {
        Angle -= 360.0f;
    }
}

void uninitialize(void)
{   
    // function delcarations
    void toggleFullScreen(void);
    void uninitialize_sphere(void);
    
    // code
    // if fullscreen then restore to normal
    if (gbFullScreen == TRUE)
    {
        toggleFullscreen();
        gbFullScreen = FALSE;
    }

    if(fboResult == 0)
    {
        uninitialize_sphere();
    }

    if(RBO)
    {
        glDeleteRenderbuffers(1, &RBO);
        RBO = 0;
    }

    if(FBO)
    {
        glDeleteFramebuffers(1, &FBO);
        FBO = 0;
    }

    if(fboTexture)
    {
        glDeleteTextures(1, &fboTexture);
        fboTexture = 0;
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
	
    if(vao_pyramid)
	{
		glDeleteVertexArrays(1, &vao_pyramid);
		vao_pyramid = 0;
	}
	
    if(vbo_texture_pyramid)
	{
	    glDeleteBuffers(1, &vbo_texture_pyramid);
	    vbo_texture_pyramid = 0;
	}
	
	// free vbo_position_cube
	if(vbo_position_pyramid)
	{
		glDeleteBuffers(1, &vbo_position_pyramid);
		vbo_position_pyramid = 0;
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

void uninitialize_sphere(void)
{
    
    // code
    // free vbo of position
    if (gVbo_sphere_position)
    {
        glDeleteBuffers(1, &gVbo_sphere_position);
        gVbo_sphere_position = 0;
    }

    if (gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }

    if (gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }

    // free vao of position
    if (gVao_sphere)
    {
        glDeleteVertexArrays(1, &gVao_sphere);
        gVao_sphere = 0;
    }

    // detach, delete shaderobject and delete shader program objects
    if (shaderProgramObject_pf_sphere)
    {
        glUseProgram(shaderProgramObject_pf_sphere);
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_ATTACHED_SHADERS, &numShaders);
        if (numShaders > 0)
        {
            GLuint *pShaders = (GLuint *)malloc(numShaders * sizeof(GLuint));
            if (pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_pf_sphere, numShaders, NULL, pShaders);
                for (GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_pf_sphere, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            free(pShaders);
            pShaders = NULL;
        }
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_pf_sphere);
        shaderProgramObject_pf_sphere = 0;
    }

    if (shaderProgramObject_pv_sphere)
    {
        glUseProgram(shaderProgramObject_pv_sphere);
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_pv_sphere, GL_ATTACHED_SHADERS, &numShaders);
        if (numShaders > 0)
        {
            GLuint *pShaders = (GLuint *)malloc(numShaders * sizeof(GLuint));
            if (pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_pv_sphere, numShaders, NULL, pShaders);
                for (GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_pv_sphere, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            free(pShaders);
            pShaders = NULL;
        }
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_pv_sphere);
        shaderProgramObject_pv_sphere = 0;
    }

    
}
