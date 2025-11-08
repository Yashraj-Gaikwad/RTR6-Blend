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
	AMC_ATTRIBUTE_COLOR,
    AMC_ATTRIBUTE_TEXCOORD,
    AMC_ATTRIBUTE_NORMAL,
};

GLuint vao = 0;
GLuint vbo_position = 0;
GLuint vbo_cube_color = 0;
GLuint vbo_texture = 0;
GLuint vbo_normal = 0;


GLuint textureSamplerUniform = 0;

// Matrices
GLuint modelMatrixUniform = 0;
GLuint viewMatrixUniform = 0;
GLuint projectionMatrixUniform = 0;

mat4 perspectiveProjectionMatrix;

GLuint texture_marble;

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

BOOL bLight = FALSE;

// Lights
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};	// x,y,z,w

// Materials
GLfloat materialAmbient[] = {0.25f, 0.25f, 0.25f, 1.0f};
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white color of object
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white
GLfloat materialShininess = 128.0f;


// Rotation angles
GLfloat CubeAngle = 0.0f;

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
                
            if (bLight == FALSE)
            {
                bLight = TRUE;
            }
            else
            {              
                bLight = FALSE;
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
    BOOL LoadGLTexture(GLuint *texture, TCHAR imageResourceId[]);
	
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
    "in vec2 aTexCoord; \n"\
    "in vec3 aNormal; \n"\
	
	"uniform mat4 uMMatrix; \n"\
	"uniform mat4 uVMatrix; \n"\
	"uniform mat4 uPMatrix; \n"\
    
    "uniform vec4 uLightPosition; \n"\
	"uniform int uLightKeyPressed; \n"\

    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection; \n"\
    "out vec3 out_viewerVector; \n"\

	"out vec4 fs_in_color; \n"\
    "out vec2 TexCoord; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
        
        "TexCoord = aTexCoord; \n"\

        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
		
		"fs_in_color = aColor; \n"\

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
	
	"in vec4 fs_in_color; \n"\
    "in vec2 TexCoord; \n"\
	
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
	
    "uniform sampler2D uTextureSampler; \n"\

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
            
            "vec3 viewerVector = normalize(-normalized_transformedNormal); \n"\
            
            "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
            
            "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\

            "Fragcolor = vec4(phong_ads_light * fs_in_color.rgb * texture(uTextureSampler, TexCoord).rgb, 1.0f); \n" \
        
        "}"\

        "else\n"\
        "{"\
            "Fragcolor = fs_in_color * texture(uTextureSampler, TexCoord); \n" \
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
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor"); // New: Bind color attribute
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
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
	
    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");

	// provide vertex position, color, normal, texcoord, ...etc
	// no glbegin, glend, glvertex3f, 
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
	
	const GLfloat cube_colors[] = {
        
		// Front Face red
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		
		// Right Face blue
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		
		// Back Face green
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		
		// Left Face cyan
		0.0f, 1.0f, 1.0f,
		0.0f, 1.0f, 1.0f,
		0.0f, 1.0f, 1.0f,
		0.0f, 1.0f, 1.0f,
		
		// Top Face magenta
		1.0f, 0.0f, 1.0f,
		1.0f, 0.0f, 1.0f,
		1.0f, 0.0f, 1.0f,
		1.0f, 0.0f, 1.0f,
		
		// Bottom Face yellow
		1.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 0.0f, 
		1.0f, 1.0f, 0.0f, 
		1.0f, 1.0f, 0.0f, 
		
		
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

    const GLfloat cube_normal_coordinates[] = {
    // Front Face (6 vertices)
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f,
    
    // Right Face (6 vertices)
    1.0f, 0.0f, 0.0f,
    1.0f, 0.0f, 0.0f,
    1.0f, 0.0f, 0.0f,
    1.0f, 0.0f, 0.0f,
    1.0f, 0.0f, 0.0f,
    1.0f, 0.0f, 0.0f,
    
    // Back Face (6 vertices)
    0.0f, 0.0f, -1.0f,
    0.0f, 0.0f, -1.0f,
    0.0f, 0.0f, -1.0f,
    0.0f, 0.0f, -1.0f,
    0.0f, 0.0f, -1.0f,
    0.0f, 0.0f, -1.0f,
    
    // Left Face (6 vertices)
    -1.0f, 0.0f, 0.0f,
    -1.0f, 0.0f, 0.0f,
    -1.0f, 0.0f, 0.0f,
    -1.0f, 0.0f, 0.0f,
    -1.0f, 0.0f, 0.0f,
    -1.0f, 0.0f, 0.0f,
    
    // Top Face (6 vertices)
    0.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    
    // Bottom Face (6 vertices)
    0.0f, -1.0f, 0.0f,
    0.0f, -1.0f, 0.0f,
    0.0f, -1.0f, 0.0f,
    0.0f, -1.0f, 0.0f,
    0.0f, -1.0f, 0.0f,
    0.0f, -1.0f, 0.0f
};


	// gl begins
	// 1 step
	// vertex array object for arrays of vertex attributes
	// vao can be created anywhere in gpu memory
	glGenVertexArrays(1, &vao);
	
	// 2 step
	glBindVertexArray(vao);
	
	// 3 step
	// position
	// create a buffer in gpu memory for my array
	glGenBuffers(1, &vbo_position);
	
	// array specific buffer
	// data will go in buffer
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position);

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
	
	glGenBuffers(1, &vbo_cube_color); // Declare vbo_cube_color globally/as member
    glBindBuffer(GL_ARRAY_BUFFER, vbo_cube_color); // Bind the color VBO
    glBufferData(GL_ARRAY_BUFFER,
                 sizeof(cube_colors),
                 cube_colors,
                 GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); // 3 components (RGB)
    glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); // Enable the color attribute

    // Texture Coordinate VBO
	glGenBuffers(1, &vbo_texture);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texture);
	glBufferData(GL_ARRAY_BUFFER, sizeof(cube_texture_coordinates), cube_texture_coordinates, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

    // normal vbo
    glGenBuffers(1, &vbo_normal);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_normal_coordinates), cube_normal_coordinates, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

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
	
    if(LoadGLTexture(&texture_marble, MAKEINTRESOURCE(IDBITMAP_MARBLE)) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for Marble \n");
        return (-7);
    }

	// glLoadIdentity in resize
	perspectiveProjectionMatrix = mat4::identity();
	
	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    return (0); 
}

BOOL LoadGLTexture(GLuint *texture, TCHAR imageResourceId[])
{
	// variable declarations
	HBITMAP hBitmap = NULL;
	BITMAP bmp;
	BOOL bResult = FALSE;

	// code
	// Load the bitmap as image
	hBitmap = (HBITMAP)LoadImage(GetModuleHandle(NULL), imageResourceId, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);

	if(hBitmap)
	{
		bResult = TRUE;

		// Get bitmap struct from loaded bitmap image
		GetObject(hBitmap, sizeof(BITMAP), &bmp);

		// Generate opengl texture object
		glGenTextures(1, texture);

		// Bind to the new structure
		glBindTexture(GL_TEXTURE_2D, *texture);

		// Unpack the image into memory for faster loading
		// This ensures proper byte alignment for your image data
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

		// Mipmapping parameters
		// MAG_FILTER: how to sample when object is magnified (close up)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// MIN_FILTER: how to sample when object is minified (far away)
		// GL_LINEAR_MIPMAP_LINEAR for smoother transitions between mipmap levels
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

		// Specify the texture image data to OpenGL
		// Parameters:
		// target: GL_TEXTURE_2D
		// level: 0 (base mipmap level)
		// internalformat: GL_RGB (OpenGL will store it as 3 components)
		// width, height: dimensions of the image
		// border: Must be 0
		// format: GL_BGR_EXT (format of the pixel data you are providing)
		// type: GL_UNSIGNED_BYTE (data type of each color component)
		// data: pointer to the image data
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, bmp.bmWidth, bmp.bmHeight, 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, (void*)bmp.bmBits);

		// Generate mipmaps AFTER sending the base image
		glGenerateMipmap(GL_TEXTURE_2D);

		// Unbind texture
		glBindTexture(GL_TEXTURE_2D, 0);

		// Delete the GDI bitmap object
		DeleteObject(hBitmap);
		hBitmap = NULL;
	}

	return bResult;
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
    mat4 modelMatrix = mat4::identity();
	mat4 viewMatrix = mat4::identity();

    // 2. Create the Translation Matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -7.0f);

    // 3. Apply Translation FIRST (to move the object to its position)
    // This ensures subsequent rotations are around the object's own center
    modelMatrix = modelMatrix * translateMatrix;

    // 4. Create and Apply Individual Rotation Matrices
    mat4 rotateMatrixX = vmath::rotate(CubeAngle, 1.0f, 0.0f, 0.0f);
    mat4 rotateMatrixY = vmath::rotate(CubeAngle, 0.0f, 1.0f, 0.0f);
    mat4 rotateMatrixZ = vmath::rotate(CubeAngle, 0.0f, 0.0f, 1.0f);
	
	mat4 cube_rotationMatrix = rotateMatrixX * rotateMatrixY * rotateMatrixZ;

	mat4 scaleMatrix = mat4::identity();

	scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);

    // Apply rotations:
    // This order means Z-axis rotation happens first, then X-axis, then Y-axis.
    // The previous rotation affects the axis of the next rotation.
    modelMatrix = modelMatrix * scaleMatrix * cube_rotationMatrix;	// rotate about itself

    glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

    if(bLight == TRUE)
    {
        // if 1 in shader then light
        glUniform4fv(lightPositionUniform, 1, lightPosition);
        glUniform3fv(laUniform, 1, lightAmbient);
        glUniform3fv(ldUniform, 1, lightDiffuse);
        glUniform3fv(lsUniform, 1, lightSpecular);
        
        glUniform3fv(kdUniform, 1, materialDiffuse);
        glUniform3fv(kaUniform, 1, materialAmbient);
        glUniform3fv(ksUniform, 1, materialSpecular);
        glUniform1f(materialShininessUniform, materialShininess);
        
        glUniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        // no light in shader
        glUniform1i(lightKeyPressedUniform, 0);
    }


    // Activate texture unit 0
    glActiveTexture(GL_TEXTURE0);
    
    // Bind the texture (texture_kundali) to texture unit 0
    glBindTexture(GL_TEXTURE_2D, texture_marble);
    
    glUniform1i(textureSamplerUniform, 0);

    glBindVertexArray(vao);
    
	// Now draw using indices
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 4, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 8, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 12, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 16, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 20, 4);


    glUseProgram(0);
    SwapBuffers(ghdc);
}

void update(void)
{
    CubeAngle += 0.1f; // Speed for X rotation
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
	
    if(vbo_normal)
    {
        glDeleteBuffers(1, &vbo_normal);
        vbo_normal = 0;
    }
    
	// free vbo_position
	if(vbo_position)
	{
		glDeleteBuffers(1, &vbo_position);
		vbo_position = 0;
	}
	
	if (vbo_cube_color) { // New: Delete color VBO
        glDeleteBuffers(1, &vbo_cube_color);
        vbo_cube_color = 0;
    }
	
    if(vbo_texture)
	{
	    glDeleteBuffers(1, &vbo_texture);
	    vbo_texture = 0;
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
        ReleaseDC(hwnd, ghdc);
        ghdc = NULL;
    }

    if (hwnd)
    {
        DestroyWindow(hwnd);
    }
}
