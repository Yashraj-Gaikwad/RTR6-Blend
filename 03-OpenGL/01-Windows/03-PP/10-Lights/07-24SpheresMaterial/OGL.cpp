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
	AMC_ATTRIBUTE_NORMAL = 1,
};

// Spheres
GLuint gVao_sphere = 0;
GLuint gVbo_sphere_position = 0;
GLuint gVbo_sphere_normal = 0;
GLuint gVbo_sphere_element = 0;

// Matrices
GLuint modelMatrixUniform = 0;
GLuint viewMatrixUniform = 0;
GLuint projectionMatrixUniform = 0;

// Lights
GLuint laUniform = 0;   // light ambient
GLuint ldUniform = 0;   // light diffused
GLuint lsUniform = 0;   // light specular
GLuint lightPositionUniform = 0;

// Materials
GLuint kaUniform = 0;   // material ambient
GLuint kdUniform = 0;   // material diffused
GLuint ksUniform = 0;   // material specular
GLuint materialShininessUniform = 0;

// Other
GLuint lightKeyPressedUniform = 0;

mat4 perspectiveProjectionMatrix;

// Sphere related variables
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];

GLfloat gNumVertices;
GLfloat gNumElements;

BOOL bLight = FALSE;

// variables for 24 spheres
// Lights 0 
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightPosition[] = {0.0f, 0.0f, 0.0f, 1.0f};	// x,y,z,w	

GLfloat lightModelAmbient[] = {0.2f, 0.2f, 0.2f, 1.0f};
GLfloat lightModelLocalViewer[] = {0.0f};

GLfloat angleForXRotation = 0.0f;
GLfloat angleForYRotation = 0.0f;
GLfloat angleForZRotation = 0.0f;

GLint keyPressed = 0;

// Window dimensions for viewport
GLfloat gWidth = 800.0f;
GLfloat gHeight = 600.0f;

// Calculate light position based on rotation
float radius = 100.0f; // Distance of light from scene center
float angleRad;

// Material structure
struct Material {
    vec3 Ka;  // ambient
    vec3 Kd;  // diffuse
    vec3 Ks;  // specular
    float shininess;
};

// 24 materials array
Material materials[24] = {
    // Column 1: Emerald, Jade, Obsidian, Pearl, Ruby, Turquoise
    {vec3(0.0215f, 0.1745f, 0.0215f), vec3(0.07568f, 0.61424f, 0.07568f), vec3(0.633f, 0.727811f, 0.633f), 0.6f * 128},
    {vec3(0.135f, 0.2225f, 0.1575f), vec3(0.54f, 0.89f, 0.63f), vec3(0.316228f, 0.316228f, 0.316228f), 0.1f * 128},
    {vec3(0.05375f, 0.05f, 0.06625f), vec3(0.18275f, 0.17f, 0.22525f), vec3(0.332741f, 0.328634f, 0.346435f), 0.3f * 128},
    {vec3(0.25f, 0.20725f, 0.20725f), vec3(1.0f, 0.829f, 0.829f), vec3(0.296648f, 0.296648f, 0.296648f), 0.088f * 128},
    {vec3(0.1745f, 0.01175f, 0.01175f), vec3(0.61424f, 0.04136f, 0.04136f), vec3(0.727811f, 0.626959f, 0.626959f), 0.6f * 128},
    {vec3(0.1f, 0.18725f, 0.1745f), vec3(0.396f, 0.74151f, 0.69102f), vec3(0.297254f, 0.30829f, 0.306678f), 0.1f * 128},
    
    // Column 2: Brass, Bronze, Chrome, Copper, Gold, Silver
    {vec3(0.329412f, 0.223529f, 0.027451f), vec3(0.780392f, 0.568627f, 0.113725f), vec3(0.992157f, 0.941176f, 0.807843f), 0.21794872f * 128},
    {vec3(0.2125f, 0.1275f, 0.054f), vec3(0.714f, 0.4284f, 0.18144f), vec3(0.393548f, 0.271906f, 0.166721f), 0.2f * 128},
    {vec3(0.25f, 0.25f, 0.25f), vec3(0.4f, 0.4f, 0.4f), vec3(0.774597f, 0.774597f, 0.774597f), 0.6f * 128},
    {vec3(0.19125f, 0.0735f, 0.0225f), vec3(0.7038f, 0.27048f, 0.0828f), vec3(0.256777f, 0.137622f, 0.086014f), 0.1f * 128},
    {vec3(0.24725f, 0.1995f, 0.0745f), vec3(0.75164f, 0.60648f, 0.22648f), vec3(0.628281f, 0.555802f, 0.366065f), 0.4f * 128},
    {vec3(0.19225f, 0.19225f, 0.19225f), vec3(0.50754f, 0.50754f, 0.50754f), vec3(0.508273f, 0.508273f, 0.508273f), 0.4f * 128},
    
    // Column 3: Black plastic, Cyan plastic, Green plastic, Red plastic, White plastic, Yellow plastic
    {vec3(0.0f, 0.0f, 0.0f), vec3(0.01f, 0.01f, 0.01f), vec3(0.50f, 0.50f, 0.50f), 0.25f * 128},
    {vec3(0.0f, 0.1f, 0.06f), vec3(0.0f, 0.50980392f, 0.50980392f), vec3(0.50196078f, 0.50196078f, 0.50196078f), 0.25f * 128},
    {vec3(0.0f, 0.0f, 0.0f), vec3(0.1f, 0.35f, 0.1f), vec3(0.45f, 0.55f, 0.45f), 0.25f * 128},
    {vec3(0.0f, 0.0f, 0.0f), vec3(0.5f, 0.0f, 0.0f), vec3(0.7f, 0.6f, 0.6f), 0.25f * 128},
    {vec3(0.0f, 0.0f, 0.0f), vec3(0.55f, 0.55f, 0.55f), vec3(0.70f, 0.70f, 0.70f), 0.25f * 128},
    {vec3(0.0f, 0.0f, 0.0f), vec3(0.5f, 0.5f, 0.0f), vec3(0.60f, 0.60f, 0.50f), 0.25f * 128},
    
    // Column 4: Black rubber, Cyan rubber, Green rubber, Red rubber, White rubber, Yellow rubber
    {vec3(0.02f, 0.02f, 0.02f), vec3(0.01f, 0.01f, 0.01f), vec3(0.4f, 0.4f, 0.4f), 0.078125f * 128},
    {vec3(0.0f, 0.05f, 0.05f), vec3(0.4f, 0.5f, 0.5f), vec3(0.04f, 0.7f, 0.7f), 0.078125f * 128},
    {vec3(0.0f, 0.05f, 0.0f), vec3(0.4f, 0.5f, 0.4f), vec3(0.04f, 0.7f, 0.04f), 0.078125f * 128},
    {vec3(0.05f, 0.0f, 0.0f), vec3(0.5f, 0.4f, 0.4f), vec3(0.7f, 0.04f, 0.04f), 0.078125f * 128},
    {vec3(0.05f, 0.05f, 0.05f), vec3(0.5f, 0.5f, 0.5f), vec3(0.7f, 0.7f, 0.7f), 0.078125f * 128},
    {vec3(0.05f, 0.05f, 0.0f), vec3(0.5f, 0.5f, 0.4f), vec3(0.7f, 0.7f, 0.04f), 0.078125f * 128}
};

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
        
        case 'L':
        case 'l':
                
            if (bLight == FALSE)
            {
                bLight = TRUE;
            }
            else
            {              
                bLight = FALSE;
            }
            break;

        case 'X':
        case 'x':
            keyPressed = 1;  // Rotate light around X axis
            angleForYRotation = 0.0f;
            angleForZRotation = 0.0f;
            break;

        case 'Y':
        case 'y':
            keyPressed = 2;  // Rotate light around Y axis
            angleForXRotation = 0.0f;
            angleForZRotation = 0.0f;
            break;

        case 'Z':
        case 'z':
            keyPressed = 3;  // Rotate light around Z axis
            angleForXRotation = 0.0f;
            angleForYRotation = 0.0f;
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
    "in vec3 aNormal; \n"\
	
	"uniform mat4 uMMatrix; \n"\
	"uniform mat4 uVMatrix; \n"\
	"uniform mat4 uPMatrix; \n"\
    
    "uniform vec4 uLightPosition; \n"\
	"uniform int uLightKeyPressed; \n"\

    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection; \n"\
    "out vec3 out_viewerVector; \n"\

	"void main(void)\n"\
	
	"{\n"\
	
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
        
        "if (uLightKeyPressed == 1)\n"\
        "{"\
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
            
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
            
            "out_transformedNormal = (normalMatrix * aNormal); \n"\
            
            "out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"\
            
            "out_viewerVector = (-eyeCoordinates.xyz); \n"\
            
        "}"\
        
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
	
    "out vec4 Fragcolor; \n"\
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection; \n"\
    "in vec3 out_viewerVector; \n"\

    "uniform vec3 uLA; \n"\
    "uniform vec3 uLD; \n"\
    "uniform vec3 uLS; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\

    "uniform float uMaterialShininess; \n"\
    "uniform int uLightKeyPressed; \n"\

	"void main(void) \n" \

	"{ \n" \

        "vec3 phong_ads_light; \n"\
        
        "if (uLightKeyPressed == 1)\n"\
        "{"\
    
            "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
            "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"\
            "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\

            "vec3 ambientLight = uLA * uKA; \n"\
            
            "vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
            
            "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
            
            "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
            
            "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\

            "Fragcolor = vec4(phong_ads_light, 1.0f); \n" \
        
        "}"\

        "else\n"\
        "{"\
            "Fragcolor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n" \
        "}"\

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
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");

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
	modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMMatrix");
	viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uVMatrix");
    projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uPMatrix");
    
    lightPositionUniform = glGetUniformLocation(shaderProgramObject, "uLightPosition");
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    laUniform = glGetUniformLocation(shaderProgramObject, "uLA");
    ldUniform = glGetUniformLocation(shaderProgramObject, "uLD");
    lsUniform = glGetUniformLocation(shaderProgramObject, "uLS");
    
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");

    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
	
    
    // provide vertex position, color, normal, texcoord, ...etc
	// no glbegin, glend, glvertex3f, 
    getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices = getNumberOfSphereVertices();
    gNumElements = getNumberOfSphereElements();

	// gl begins
	// 1 step
	// vertex array object for arrays of vertex attributes
	// gVao_sphere can be created anywhere in gpu memory
	glGenVertexArrays(1, &gVao_sphere);
	
	// 2 step
	glBindVertexArray(gVao_sphere);
	
	// 3 step
	// position
	// create a buffer in gpu memory for my array
	glGenBuffers(1, &gVbo_sphere_position);
	
	// array specific buffer
	// data will go in buffer
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);

	// Upload data to the bound buffer
	glBufferData(GL_ARRAY_BUFFER,                   // Target
				 sizeof(sphere_vertices),         // Size of data array in bytes
				 sphere_vertices,                 // Pointer to the data array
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

	// Unbind gVao_sphere related step
	glBindVertexArray(0);
	
	// gl ends
	
	// Depth Related Code
	glClearDepth(1.0f);			// 
	glEnable(GL_DEPTH_TEST);	//
	glDepthFunc(GL_LEQUAL);		// 
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.25f, 0.25f, 0.25f, 1.0f);
	
    // Default light position (centered at origin, along Z)
    lightPosition[0] = 0.0f;
    lightPosition[1] = 0.0f;
    lightPosition[2] = radius;
    lightPosition[3] = 1.0f; // Positional light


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
	
	// Adjust width
	if (width <= 0)
	{
		width = 1;
	}
	
	// Store window dimensions
	gWidth = (GLfloat)width;
	gHeight = (GLfloat)height;
	
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

	// Do prespective Projection
	// Projection transformation
	// Calculate aspect ratio 
	GLfloat aspectRatio = (GLfloat)width / (GLfloat)height;
	perspectiveProjectionMatrix = vmath::perspective(45.0f, 	// FOV-Y = field of view
								aspectRatio, 	// aspect ratio
								0.1f,	// near
								100.0f);	// far
    // Set the viewport (will be changed per sphere in display)
	// viewport transformation
	
}

void display(void)
{
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Use shaderProgramObject
	glUseProgram(shaderProgramObject);
	
	// Create view matrix - simple translation for viewport approach
	mat4 viewMatrix = vmath::translate(0.0f, 0.0f, -2.0f);

    if(keyPressed == 1) // Rotate around X axis
    {
        angleRad = angleForXRotation * M_PI / 180.0f;
    }
    else if(keyPressed == 2) // Rotate around Y axis
    {
        angleRad = angleForYRotation * M_PI / 180.0f;
    }
    else if(keyPressed == 3) // Rotate around Z axis
    {
        angleRad = angleForZRotation * M_PI / 180.0f;
    }

    // Set light uniforms (same for all spheres)
    if(bLight == TRUE)
    {
        glUniform4fv(lightPositionUniform, 1, lightPosition);
        glUniform3fv(laUniform, 1, lightAmbient);
        glUniform3fv(ldUniform, 1, lightDiffuse);
        glUniform3fv(lsUniform, 1, lightSpecular);
        glUniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        glUniform1i(lightKeyPressedUniform, 0);
    }

    // Bind VAO once for all spheres
	glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);

    // Draw 24 spheres using viewports (FFP style)
    for(int i = 0; i < 24; i++)
    {
        // Calculate position based on column and row
        int col = i / 6;  // 0, 1, 2, 3 (columns)
        int row = i % 6;  // 0, 1, 2, 3, 4, 5 (rows)
        
        // Calculate viewport position (like FFP)
        // 4 columns: width/4 spacing
        // 6 rows: height/6 spacing
        GLint vpX = (GLint)(col * gWidth / 4.0f);
        GLint vpY = (GLint)(gHeight - ((row + 1) * gHeight / 6.0f));
        GLsizei vpWidth = (GLsizei)(gWidth / 6.0f);
        GLsizei vpHeight = (GLsizei)(gHeight / 6.0f);
        
        // Set viewport for this sphere
        glViewport(vpX, vpY, vpWidth, vpHeight);
        
        // Simple model matrix - just at origin since viewport handles positioning
        mat4 modelMatrix = mat4::identity();
        
        // Set matrix uniforms
        glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);
        
        // Set material uniforms for this sphere
        glUniform3fv(kaUniform, 1, materials[i].Ka);
        glUniform3fv(kdUniform, 1, materials[i].Kd);
        glUniform3fv(ksUniform, 1, materials[i].Ks);
        glUniform1f(materialShininessUniform, materials[i].shininess);
        
        // Draw this sphere
        glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);
    }

    // Unbind VAO
    glBindVertexArray(0);

	// Un-use shaderProgramObject
	glUseProgram(0);
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	// Update only the active rotation based on keyPressed
	if(keyPressed == 1) // X rotation
	{
        lightPosition[0] = 0.0f;
        lightPosition[1] = radius * cos(angleRad); // Y
        lightPosition[2] = radius * sin(angleRad); // Z
        lightPosition[3] = 1.0f;

		angleForXRotation += 0.1f;
		if(angleForXRotation >= 360.0f)
		{
			angleForXRotation -= 360.0f;
		}
	}
	else if(keyPressed == 2) // Y rotation
	{
        lightPosition[0] = radius * sin(angleRad); // X
        lightPosition[1] = 0.0f;
        lightPosition[2] = radius * cos(angleRad); // Z
        lightPosition[3] = 1.0f;

		angleForYRotation += 0.1f;
		if(angleForYRotation >= 360.0f)
		{
			angleForYRotation -= 360.0f;
		}
	}
	else if(keyPressed == 3) // Z rotation
	{
        lightPosition[0] = radius * cos(angleRad); // X
        lightPosition[1] = radius * sin(angleRad); // Y
        lightPosition[2] = 0.0f;
        lightPosition[3] = 1.0f;

		angleForZRotation += 0.1f;
		if(angleForZRotation >= 360.0f)
		{
			angleForZRotation -= 360.0f;
		}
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
	
	// free gVbo_sphere_position
	if(gVbo_sphere_position)
	{
		glDeleteBuffers(1, &gVbo_sphere_position);
		gVbo_sphere_position = 0;
	}
	
    if(gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }
    
    if(gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }
	
	// free gVao_sphere
	if(gVao_sphere)
	{
		glDeleteVertexArrays(1, &gVao_sphere);
		gVao_sphere = 0;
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
