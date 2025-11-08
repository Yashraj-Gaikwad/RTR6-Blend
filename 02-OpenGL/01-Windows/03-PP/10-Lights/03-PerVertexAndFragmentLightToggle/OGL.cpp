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
GLuint shaderProgramObject_PV = 0;
GLuint shaderProgramObject_PF = 0;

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

// Matrices - PV
GLuint PV_modelMatrixUniform = 0;
GLuint PV_viewMatrixUniform = 0;
GLuint PV_projectionMatrixUniform = 0;

// Matrices - PF
GLuint PF_modelMatrixUniform = 0;
GLuint PF_viewMatrixUniform = 0;
GLuint PF_projectionMatrixUniform = 0;

// PV
// Lights
GLuint PV_laUniform = 0;   // light ambient
GLuint PV_ldUniform = 0;   // light diffused
GLuint PV_lsUniform = 0;   // light specular
GLuint PV_lightPositionUniform = 0;

// Materials
GLuint PV_kaUniform = 0;   // material ambient
GLuint PV_kdUniform = 0;   // material diffused
GLuint PV_ksUniform = 0;   // material specular
GLuint PV_materialShininessUniform = 0;

// Other
GLuint PV_lightKeyPressedUniform = 0;

// PF
// Lights
GLuint PF_laUniform = 0;   // light ambient
GLuint PF_ldUniform = 0;   // light diffused
GLuint PF_lsUniform = 0;   // light specular
GLuint PF_lightPositionUniform = 0;

// Materials
GLuint PF_kaUniform = 0;   // material ambient
GLuint PF_kdUniform = 0;   // material diffused
GLuint PF_ksUniform = 0;   // material specular
GLuint PF_materialShininessUniform = 0;

// Other
GLuint PF_lightKeyPressedUniform = 0;


mat4 perspectiveProjectionMatrix;

// Sphere related variables
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];

GLfloat gNumVertices;
GLfloat gNumElements;

BOOL bPerVertexLight = FALSE;
BOOL bPerFragmentLight = FALSE;

// Light and Materials
// Lights
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};  // no light
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};  // white light
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white light
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};   // x,y,z,w

// Materials
GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};   // white color of object
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};  // white
GLfloat materialShininess = 50.0f;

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
    wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC | CS_DBLCLKS; // own device context for opengl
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
        
        case 'Q':
        case 'q':
            gbEscKeyPressed = TRUE;
        break;

        case 'L':
        case 'l':
            // Toggle all lights on/off
            if (bPerVertexLight == TRUE || bPerFragmentLight == TRUE)
            {
                // Turn off all lights
                bPerVertexLight = FALSE;
                bPerFragmentLight = FALSE;
            }
            else
            {
                // Turn on per-vertex light by default
                bPerVertexLight = TRUE;
                bPerFragmentLight = FALSE;
            }
        break;

        case 'V':
        case 'v':
            // Toggle per-vertex light on/off
            if (bPerVertexLight == FALSE)
            {
                bPerVertexLight = TRUE;
                bPerFragmentLight = FALSE;  // Turn off per-fragment
            }
            else
            {
                bPerVertexLight = FALSE;
            }
        break;

        case 'F':
        case 'f':
            // Toggle per-fragment light on/off
            if (bPerFragmentLight == FALSE)
            {
                bPerFragmentLight = TRUE;
                bPerVertexLight = FALSE;  // Turn off per-vertex
            }
            else
            {
                bPerFragmentLight = FALSE;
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
	
	// PV Vertex Shader
	
	// 1. Write shader source code
	// positions,vertex, normal, texcoord
	const GLchar *PV_vertexShaderSourceCode = 
	"#version 460 core\n " \
	
	"in vec4 aPosition; \n"\
    "in vec3 aNormal; \n"\
	
	"uniform mat4 uMMatrix; \n"\
	"uniform mat4 uVMatrix; \n"\
	"uniform mat4 uPMatrix; \n"\
	
    "uniform vec3 uLA; \n"\
    "uniform vec3 uLD; \n"\
    "uniform vec3 uLS; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    "uniform float uMaterialShininess; \n"\
    
    "uniform vec4 uLightPosition; \n"\
	"uniform int uLightKeyPressed; \n"\
	
	"out vec3 out_phong_ads_light; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
	
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
        
        "if (uLightKeyPressed == 1)\n"\
        "{"\
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
            "vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"\
            "vec3 lightDirection = normalize(vec3(uLightPosition - eyeCoordinates)); \n"\
            
            "vec3 ambientLight = uLA * uKA; \n"\
            "vec3 diffuseLight = uLD * uKD * max(dot(lightDirection, transformedNormal), 0.0); \n"\
            "vec3 reflectionVector = reflect(-lightDirection, transformedNormal); \n"\
            "vec3 viewerVector = normalize(-eyeCoordinates.xyz); \n"\
            "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, viewerVector), 0.0), uMaterialShininess); \n"\

            "out_phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
        "}"\
        
        "else\n"\
        "{"\
            "out_phong_ads_light = vec3(1.0, 1.0, 1.0); \n"\
        "}"\
        
	"}\n"; 
	
	// 2. create shader object
	GLuint PV_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
	
	// 3. give the shader source code to shader object
	glShaderSource(PV_vertexShaderObject, 1, (const GLchar **)&PV_vertexShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PV_vertexShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PV_vertexShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PV_vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PV_vertexShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Vertex Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}

    // re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	
    // Per Fragment Vertex Shader
    const GLchar *PF_vertexShaderSourceCode = 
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
        
        "if (uLightKeyPressed == 2)\n"\
        "{"\
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
            
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
            
            "out_transformedNormal = (normalMatrix * aNormal); \n"\
            
            "out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"\
            
            "out_viewerVector = (-eyeCoordinates.xyz); \n"\
            
        "}"\
        
	"}\n"; 
	
	// 2. create shader object
	GLuint PF_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
	
	// 3. give the shader source code to shader object
	glShaderSource(PF_vertexShaderObject, 1, (const GLchar **)&PF_vertexShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PF_vertexShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PF_vertexShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PF_vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PF_vertexShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Vertex Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	

	// Per Vertex Fragment Shader
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	// 1. write shader source code
	// lighting, textures, colors
	const GLchar* PV_fragmentShaderSourceCode = 
	"#version 460 core \n" \
	
    "out vec4 Fragcolor; \n"\
    "in vec3 out_phong_ads_light; \n"\
	
	"void main(void) \n" \

	"{ \n" \

	    "Fragcolor = vec4(out_phong_ads_light, 1.0f); \n" \

	"} \n" ;

	// 2. create shader object
	GLuint PV_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
	
	// 3. give shader source code to shader object
	glShaderSource(PV_fragmentShaderObject, 1, (const GLchar**)&PV_fragmentShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PV_fragmentShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PV_fragmentShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PV_fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PV_fragmentShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Fragment Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
    // re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
    // Per Fragment, Fragment Shader
    const GLchar* PF_fragmentShaderSourceCode = 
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
        
        "if (uLightKeyPressed == 2)\n"\
        "{"\
    
            "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
            "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"\
            "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\

            "vec3 ambientLight = uLA * uKA; \n"\
            
            "vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
            
            "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
            
            "vec3 viewerVector = normalize(-normalized_transformedNormal); \n"\
            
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
	GLuint PF_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
	
	// 3. give shader source code to shader object
	glShaderSource(PF_fragmentShaderObject, 1, (const GLchar**)&PF_fragmentShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PF_fragmentShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PF_fragmentShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PF_fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PF_fragmentShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Fragment Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Link Per Vertex Shader
	
	// 1. create shaderProgramObject
	shaderProgramObject_PV = glCreateProgram();
	
	// 2. Attach shader objects to shaderProgramObject
	glAttachShader(shaderProgramObject_PV, PV_vertexShaderObject);
	glAttachShader(shaderProgramObject_PV, PV_fragmentShaderObject);
	
	// Bind shader attribute at a certain index in shader to same index in host program
	// memory mapped
	// cpu 0 = gpu 0
	glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_NORMAL, "aNormal");

	// 3. Link shader objects to shaderProgramObject
	glLinkProgram(shaderProgramObject_PV);
	
	// 4. check for link error log
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	glGetProgramiv(shaderProgramObject_PV, GL_LINK_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetProgramiv(shaderProgramObject_PV, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetProgramInfoLog(shaderProgramObject_PV, infoLogLength, NULL, szInfoLog);
				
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
	PV_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uMMatrix");
	PV_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uVMatrix");
    PV_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uPMatrix");
    
    PV_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightPosition");
    PV_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightKeyPressed");
    
    PV_laUniform = glGetUniformLocation(shaderProgramObject_PV, "uLA");
    PV_ldUniform = glGetUniformLocation(shaderProgramObject_PV, "uLD");
    PV_lsUniform = glGetUniformLocation(shaderProgramObject_PV, "uLS");
    
    PV_kdUniform = glGetUniformLocation(shaderProgramObject_PV, "uKD");
    PV_kaUniform = glGetUniformLocation(shaderProgramObject_PV, "uKA");
    PV_ksUniform = glGetUniformLocation(shaderProgramObject_PV, "uKS");

    PV_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PV, "uMaterialShininess");
	
    
    // Link Per Fragment Shaders
	
	// 1. create shaderProgramObject
	shaderProgramObject_PF = glCreateProgram();
	
	// 2. Attach shader objects to shaderProgramObject
	glAttachShader(shaderProgramObject_PF, PF_vertexShaderObject);
	glAttachShader(shaderProgramObject_PF, PF_fragmentShaderObject);
	
	// Bind shader attribute at a certain index in shader to same index in host program
	// memory mapped
	// cpu 0 = gpu 0
	glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_NORMAL, "aNormal");

	// 3. Link shader objects to shaderProgramObject
	glLinkProgram(shaderProgramObject_PF);
	
	// 4. check for link error log
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	glGetProgramiv(shaderProgramObject_PF, GL_LINK_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetProgramiv(shaderProgramObject_PF, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetProgramInfoLog(shaderProgramObject_PF, infoLogLength, NULL, szInfoLog);
				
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
	PF_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uMMatrix");
	PF_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uVMatrix");
    PF_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uPMatrix");
    
    PF_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightPosition");
    PF_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightKeyPressed");
    
    PF_laUniform = glGetUniformLocation(shaderProgramObject_PF, "uLA");
    PF_ldUniform = glGetUniformLocation(shaderProgramObject_PF, "uLD");
    PF_lsUniform = glGetUniformLocation(shaderProgramObject_PF, "uLS");
    
    PF_kdUniform = glGetUniformLocation(shaderProgramObject_PF, "uKD");
    PF_kaUniform = glGetUniformLocation(shaderProgramObject_PF, "uKA");
    PF_ksUniform = glGetUniformLocation(shaderProgramObject_PF, "uKS");

    PF_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PF, "uMaterialShininess");
	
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
	
	// code
	// transformations
	
	// glloadidentity in display
	// 1. Create the Model-View Matrix
	mat4 modelMatrix = mat4::identity();
	mat4 viewMatrix = mat4::identity();

	// 2. Create the Translation Matrix
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -2.5f); // Translate on the Z-axis
	
	// NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
	
	// 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelMatrix = modelMatrix * translateMatrix;
	
    // Select shader and set uniforms based on lighting mode
    if(bPerVertexLight == TRUE)
    {
        // Use Per-Vertex lighting shader
        glUseProgram(shaderProgramObject_PV);

        // Set matrix uniforms
        glUniformMatrix4fv(PV_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PV_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PV_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

        // Set light uniforms
        glUniform4fv(PV_lightPositionUniform, 1, lightPosition);
        glUniform3fv(PV_laUniform, 1, lightAmbient);
        glUniform3fv(PV_ldUniform, 1, lightDiffuse);
        glUniform3fv(PV_lsUniform, 1, lightSpecular);
        
        // Set material uniforms
        glUniform3fv(PV_kdUniform, 1, materialDiffuse);
        glUniform3fv(PV_kaUniform, 1, materialAmbient);
        glUniform3fv(PV_ksUniform, 1, materialSpecular);
        glUniform1f(PV_materialShininessUniform, materialShininess);
        
        // Enable lighting
        glUniform1i(PV_lightKeyPressedUniform, 1);
    }
    else if(bPerFragmentLight == TRUE)
    {
        // Use Per-Fragment lighting shader
        glUseProgram(shaderProgramObject_PF);

        // Set matrix uniforms
        glUniformMatrix4fv(PF_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PF_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PF_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

        // Set light uniforms
        glUniform4fv(PF_lightPositionUniform, 1, lightPosition);
        glUniform3fv(PF_laUniform, 1, lightAmbient);
        glUniform3fv(PF_ldUniform, 1, lightDiffuse);
        glUniform3fv(PF_lsUniform, 1, lightSpecular);
        
        // Set material uniforms
        glUniform3fv(PF_kdUniform, 1, materialDiffuse);
        glUniform3fv(PF_kaUniform, 1, materialAmbient);
        glUniform3fv(PF_ksUniform, 1, materialSpecular);
        glUniform1f(PF_materialShininessUniform, materialShininess);
        
        // Enable lighting
        glUniform1i(PF_lightKeyPressedUniform, 2);
    }
    else
    {
        // No lighting - use default PV shader
        glUseProgram(shaderProgramObject_PV);
        
        // Set matrix uniforms
        glUniformMatrix4fv(PV_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PV_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PV_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);
        
        // Disable lighting
        glUniform1i(PV_lightKeyPressedUniform, 0);
    }

	// Bind the gVao_sphere before drawing
	glBindVertexArray(gVao_sphere);
	
	// *** draw, either by glDrawTriangles() or glDrawArrays() or glDrawElements()
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);

	// Unload
	// Un-use shaderProgramObject
	glUseProgram(0);
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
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
	if(shaderProgramObject_PV)
	{
		glUseProgram(shaderProgramObject_PV);
		
		GLint numShaders = 0;
		
		// Get number of shaders
		glGetProgramiv(shaderProgramObject_PV, GL_ATTACHED_SHADERS, &numShaders);
		
		if(numShaders > 0)
		{
			// create an array to hold shader objects
			GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
			
			if(pShaders != NULL)
			{
				// get shader objects
				glGetAttachedShaders(shaderProgramObject_PV, numShaders, NULL, pShaders);
				
				// loop for shaders, detach, delete
				for(GLint i = 0; i < numShaders; i++)
				{
					glDetachShader(shaderProgramObject_PV, pShaders[i]);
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
		glDeleteProgram(shaderProgramObject_PV);
		shaderProgramObject_PV = 0;
	}

    if(shaderProgramObject_PF)
	{
		glUseProgram(shaderProgramObject_PF);
		
		GLint numShaders = 0;
		
		// Get number of shaders
		glGetProgramiv(shaderProgramObject_PF, GL_ATTACHED_SHADERS, &numShaders);
		
		if(numShaders > 0)
		{
			// create an array to hold shader objects
			GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
			
			if(pShaders != NULL)
			{
				// get shader objects
				glGetAttachedShaders(shaderProgramObject_PF, numShaders, NULL, pShaders);
				
				// loop for shaders, detach, delete
				for(GLint i = 0; i < numShaders; i++)
				{
					glDetachShader(shaderProgramObject_PF, pShaders[i]);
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
		glDeleteProgram(shaderProgramObject_PF);
		shaderProgramObject_PF = 0;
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
