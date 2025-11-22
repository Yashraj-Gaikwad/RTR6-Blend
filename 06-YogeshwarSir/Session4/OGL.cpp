// OPENGL PP

#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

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
#pragma comment(lib, "winmm.lib")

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
BOOL gbLightingEnabled = FALSE; // lighting toggle
BOOL gbWireframeMode = FALSE; // wireframe mode toggle

// Rotation variables
float gRotationY = 0.0f; // Horizontal rotation (Y-axis)
float gRotationSpeedY = 0.02f; // Auto-rotate speed around Y-axis

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// shader related variables
GLuint shaderProgramObject = 0;

enum
{
	AMC_ATTRIBUTE_POSITION = 0,
	AMC_ATTRIBUTE_NORMAL = 1,
	AMC_ATTRIBUTE_TEXCOORD = 2
};

GLuint vao = 0;
GLuint vbo_position = 0;
GLuint vbo_normal = 0;
GLuint vbo_texcoord = 0;
GLuint elementBuffer = 0;
GLuint texture_marble;

GLuint mvpMatrixUniform = 0;	// mvp = model view position
GLuint modelMatrixUniform = 0;
GLuint viewMatrixUniform = 0;
GLuint normalMatrixUniform = 0;
GLuint textureSamplerUniform = 0;

// Light 0 uniforms
GLuint lightPos0Uniform = 0;
GLuint lightColor0Uniform = 0;

// Light 1 uniforms
GLuint lightPos1Uniform = 0;
GLuint lightColor1Uniform = 0;

// Light 2 uniforms
GLuint lightPos2Uniform = 0;
GLuint lightColor2Uniform = 0;

GLuint viewPosUniform = 0;
GLuint lightingEnabledUniform = 0;

// Light animation variables
float lightAngle0 = 0.0f;
float lightAngle1 = 120.0f;
float lightAngle2 = 240.0f;
float lightRadius = 6.0f;
float lightHeight = 3.0f;

// Material properties
float materialShininess = 64.0f;  // 0-256 (higher = more reflective)
float materialMetallic = 0.5f;    // 0.0 = non-metallic, 1.0 = fully metallic
float materialRoughness = 0.3f;   // 0.0 = smooth, 1.0 = rough

// Material color
float materialR = 0.8f;
float materialG = 0.8f;
float materialB = 0.8f;

// Starfield variables
GLuint starVao = 0;
GLuint starVbo = 0;
GLuint starShaderProgram = 0;
GLuint starMvpUniform = 0;
int numStars = 500;
float starfieldRotation = 0.0f;

mat4 perspectiveProjectionMatrix;

struct vec_int
{
    int *p;
    int size;
};

struct vec_float
{
    float *pf;
    int size;
};
 
// Mesh File related global variables
#define BUFFER_SIZE 1024
char buffer[BUFFER_SIZE];

FILE *gp_mesh_file = NULL;
struct vec_float *gp_vertex, *gp_texture, *gp_normal;
struct vec_float *gp_vertex_sorted, *gp_texture_sorted, *gp_normal_sorted;
struct vec_int *gp_vertex_indices, *gp_texture_indices, *gp_normal_indices;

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

		PlaySound(TEXT("MonkeyHead.wav"), NULL, SND_ASYNC);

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
            gbLightingEnabled = !gbLightingEnabled;
            fprintf(gpFile, "Lighting: %s\n", gbLightingEnabled ? "ON" : "OFF");
            break;

        case 'W':
        case 'w':
            gbWireframeMode = !gbWireframeMode;
            fprintf(gpFile, "Wireframe Mode: %s\n", gbWireframeMode ? "ON" : "OFF");
            break;

        case 'M':
        case 'm':
        {
            // Cycle through material presets
            static int materialMode = 0;
            materialMode = (materialMode + 1) % 5;
            
            switch(materialMode)
            {
            case 0: // Plastic
                materialShininess = 32.0f;
                materialMetallic = 0.0f;
                materialR = 0.8f; materialG = 0.8f; materialB = 0.8f;
                fprintf(gpFile, "Material: Plastic\n");
                break;
            case 1: // Gold
                materialShininess = 128.0f;
                materialMetallic = 0.9f;
                materialR = 1.0f; materialG = 0.84f; materialB = 0.0f;
                fprintf(gpFile, "Material: Gold\n");
                break;
            case 2: // Copper
                materialShininess = 96.0f;
                materialMetallic = 0.8f;
                materialR = 0.72f; materialG = 0.45f; materialB = 0.2f;
                fprintf(gpFile, "Material: Copper\n");
                break;
            case 3: // Silver
                materialShininess = 200.0f;
                materialMetallic = 1.0f;
                materialR = 0.95f; materialG = 0.93f; materialB = 0.88f;
                fprintf(gpFile, "Material: Silver\n");
                break;
            case 4: // Rubber
                materialShininess = 16.0f;
                materialMetallic = 0.0f;
                materialR = 0.2f; materialG = 0.2f; materialB = 0.2f;
                fprintf(gpFile, "Material: Rubber\n");
                break;
            }
            break;
        }

        case '+':
        case '=':
            materialShininess += 10.0f;
            if(materialShininess > 256.0f) materialShininess = 256.0f;
            {
                fprintf(gpFile, "Shininess: %.1f\n", materialShininess);
            }
            break;

        case '-':
        case '_':
            materialShininess -= 10.0f;
            if(materialShininess < 1.0f) materialShininess = 1.0f;
            fprintf(gpFile, "Shininess: %.1f\n", materialShininess);
            break;

        case 'X':
        case 'x':
            materialMetallic += 0.1f;
            if(materialMetallic > 1.0f) materialMetallic = 1.0f;
            fprintf(gpFile, "Metallic: %.1f\n", materialMetallic);
            break;

        case 'Z':
        case 'z':
            materialMetallic -= 0.1f;
            if(materialMetallic < 0.0f) materialMetallic = 0.0f;
            fprintf(gpFile, "Metallic: %.1f\n", materialMetallic);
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

void initializeStarfield(void)
{
	// Simple vertex shader for stars (no lighting)
	const GLchar* starVertexShader = 
	"#version 460 core\n"
	"in vec3 aPosition;\n"
	"uniform mat4 uMVPMatrix;\n"
	"void main(void)\n"
	"{\n"
	"gl_Position = uMVPMatrix * vec4(aPosition, 1.0f);\n"
	"}\n";
	
	// Simple fragment shader for stars (white color)
	const GLchar* starFragmentShader = 
	"#version 460 core\n"
	"out vec4 FragColor;\n"
	"void main(void)\n"
	"{\n"
	"FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);\n"
	"}\n";
	
	// Compile star shaders
	GLuint starVS = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(starVS, 1, &starVertexShader, NULL);
	glCompileShader(starVS);
	
	GLuint starFS = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(starFS, 1, &starFragmentShader, NULL);
	glCompileShader(starFS);
	
	// Link star shader program
	starShaderProgram = glCreateProgram();
	glAttachShader(starShaderProgram, starVS);
	glAttachShader(starShaderProgram, starFS);
	glBindAttribLocation(starShaderProgram, 0, "aPosition");
	glLinkProgram(starShaderProgram);
	
	glDeleteShader(starVS);
	glDeleteShader(starFS);
	
	starMvpUniform = glGetUniformLocation(starShaderProgram, "uMVPMatrix");
	
	// Generate random star positions
	float* starPositions = new float[numStars * 3];
	
	srand(12345); // Fixed seed for consistent starfield
	
	for(int i = 0; i < numStars; i++)
	{
		// Random position on sphere (radius 50)
		float theta = (rand() % 360) * 3.14159f / 180.0f;
		float phi = (rand() % 180) * 3.14159f / 180.0f;
		float radius = 50.0f;
		
		starPositions[i * 3 + 0] = radius * sinf(phi) * cosf(theta);
		starPositions[i * 3 + 1] = radius * cosf(phi);
		starPositions[i * 3 + 2] = radius * sinf(phi) * sinf(theta);
	}
	
	// Create VAO and VBO
	glGenVertexArrays(1, &starVao);
	glBindVertexArray(starVao);
	
	glGenBuffers(1, &starVbo);
	glBindBuffer(GL_ARRAY_BUFFER, starVbo);
	glBufferData(GL_ARRAY_BUFFER, numStars * 3 * sizeof(float), starPositions, GL_STATIC_DRAW);
	
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	
	delete[] starPositions;
	fprintf(gpFile, "Starfield initialized with %d stars\n", numStars);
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
	void load_mesh(void);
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
	"in vec3 aNormal; \n"\
	"in vec2 aTexCoord; \n"\
	
	"uniform mat4 uMVPMatrix; \n"\
	"uniform mat4 uModelMatrix; \n"\
	"uniform mat4 uViewMatrix; \n"\
	"uniform mat4 uNormalMatrix; \n"\
	
	"out vec3 vNormal; \n"\
	"out vec3 vFragPos; \n"\
	"out vec2 vTexCoord; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
	"vFragPos = vec3(uModelMatrix * aPosition); \n"\
	"vNormal = normalize(vec3(uNormalMatrix * vec4(aNormal, 0.0f))); \n"\
	"vTexCoord = aTexCoord; \n"\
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
	"in vec3 vNormal; \n"\
	"in vec3 vFragPos; \n"\
	"in vec2 vTexCoord; \n"\
	
	"uniform vec3 uLightPos0; \n"\
	"uniform vec3 uLightColor0; \n"\
	"uniform vec3 uLightPos1; \n"\
	"uniform vec3 uLightColor1; \n"\
	"uniform vec3 uLightPos2; \n"\
	"uniform vec3 uLightColor2; \n"\
	"uniform vec3 uViewPos; \n"\
	"uniform int uLightingEnabled; \n"\
	"uniform float uShininess; \n"\
	"uniform float uMetallic; \n"\
	"uniform float uRoughness; \n"\
	"uniform vec3 uMaterialColor; \n"\
	"uniform sampler2D uTextureSampler; \n"\
	
	"out vec4 Fragcolor; \n"\

	"vec3 calculateLight(vec3 lightPos, vec3 lightColor, vec3 norm, vec3 viewDir) \n"\
	"{ \n"\
	"vec3 lightDir = normalize(lightPos - vFragPos); \n"\
	"vec3 reflectDir = reflect(-lightDir, norm); \n"\
	"float diff = max(dot(norm, lightDir), 0.0f); \n"\
	"float spec = pow(max(dot(viewDir, reflectDir), 0.0f), uShininess); \n"\
	"vec3 diffuse = diff * lightColor * (1.0f - uMetallic); \n"\
	"vec3 specular = (0.5f + uMetallic) * spec * lightColor; \n"\
	"return diffuse + specular; \n"\
	"} \n"\

	"void main(void) \n" \

	"{ \n" \
	"if(uLightingEnabled == 0) \n"\
	"{ \n"\
	"Fragcolor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n"\
	"return; \n"\
	"} \n"\
	
	"vec3 norm = normalize(vNormal); \n"\
	"vec3 viewDir = normalize(uViewPos - vFragPos); \n"\
	"vec3 ambient = 0.2f * vec3(1.0f, 1.0f, 1.0f); \n"\
	
	"vec3 light0 = calculateLight(uLightPos0, uLightColor0, norm, viewDir); \n"\
	"vec3 light1 = calculateLight(uLightPos1, uLightColor1, norm, viewDir); \n"\
	"vec3 light2 = calculateLight(uLightPos2, uLightColor2, norm, viewDir); \n"\
	
	"vec4 texColor = texture(uTextureSampler, vTexCoord); \n"\

	"// For Image Texture Use this \n" \
	"//vec3 result = (ambient + light0 + light1 + light2) * texColor.rgb; \n"\
	
	"// For Procedural Texture Use this \n" \
	"vec3 result = (ambient + light0 + light1 + light2) * uMaterialColor; \n"\
	
	"Fragcolor = vec4(result, 1.0f); \n" \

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
	modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uModelMatrix");
	viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uViewMatrix");
	normalMatrixUniform = glGetUniformLocation(shaderProgramObject, "uNormalMatrix");

	textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");
	
	// Light 0 uniforms
	lightPos0Uniform = glGetUniformLocation(shaderProgramObject, "uLightPos0");
	lightColor0Uniform = glGetUniformLocation(shaderProgramObject, "uLightColor0");
	
	// Light 1 uniforms
	lightPos1Uniform = glGetUniformLocation(shaderProgramObject, "uLightPos1");
	lightColor1Uniform = glGetUniformLocation(shaderProgramObject, "uLightColor1");
	
	// Light 2 uniforms
	lightPos2Uniform = glGetUniformLocation(shaderProgramObject, "uLightPos2");
	lightColor2Uniform = glGetUniformLocation(shaderProgramObject, "uLightColor2");
	
	viewPosUniform = glGetUniformLocation(shaderProgramObject, "uViewPos");
	lightingEnabledUniform = glGetUniformLocation(shaderProgramObject, "uLightingEnabled");
	
	// Material property uniforms
	GLuint shininessUniform = glGetUniformLocation(shaderProgramObject, "uShininess");
	GLuint metallicUniform = glGetUniformLocation(shaderProgramObject, "uMetallic");
	GLuint roughnessUniform = glGetUniformLocation(shaderProgramObject, "uRoughness");
	GLuint materialColorUniform = glGetUniformLocation(shaderProgramObject, "uMaterialColor");
	
	// Set default material properties
	glUniform1f(shininessUniform, materialShininess);
	glUniform1f(metallicUniform, materialMetallic);
	glUniform1f(roughnessUniform, materialRoughness);
	glUniform3f(materialColorUniform, materialR, materialG, materialB);
	
	// Initialize starfield
	initializeStarfield();
	
	// provide vertex position, color, normal, texcoord, ...etc
	// no glbegin, glend, glvertex3f, 
	load_mesh();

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
				 (gp_vertex_sorted->size)* sizeof(GLfloat),         // Size of data array in bytes
				 gp_vertex_sorted->pf,                 // Pointer to the data array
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

	// Normal Buffer
	glGenBuffers(1, &vbo_normal);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_normal);
	glBufferData(GL_ARRAY_BUFFER,
				 (gp_normal_sorted->size) * sizeof(GLfloat),
				 gp_normal_sorted->pf,
				 GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	// Texture Coordinate Buffer
	glGenBuffers(1, &vbo_texcoord);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texcoord);
	glBufferData(GL_ARRAY_BUFFER,
				 (gp_texture_sorted->size) * sizeof(GLfloat),
				 gp_texture_sorted->pf,
				 GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

    glGenBuffers(1, &elementBuffer);
	
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementBuffer);

	// Upload data to the bound buffer
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,                   // Target
				 (gp_vertex_indices->size)* sizeof(int),         // Size of data array in bytes
				 gp_vertex_indices->p,                 // Pointer to the data array
				 GL_STATIC_DRAW);                   // Usage hint

	// 6 step
	// unbind
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	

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

void load_mesh(void)
{
    void uninitialize(void);
    struct vec_int *create_vec_int();
    struct vec_float *create_vec_float();
    int push_back_vec_int(struct vec_int *p_vec_int, int data);
    int push_back_vec_float(struct vec_float *p_vec_float, float data);
    void show_vec_int(struct vec_int *p_vec_int);
    void show_vec_float(struct vec_float *p_vec_float);
    int destory_vec_float(struct vec_float *p_vec_float);
    int destory_vec_int(struct vec_int *p_vec_int);
    
    char *space = " ", *slash = "/", *first_token = NULL, *token;
    char *f_entries[3] = {NULL, NULL, NULL};
    int nr_pos_cords=0, nr_tex_cords = 0, nr_normal_cords = 0, nr_faces = 0;
    int i, vi;

    //gp_mesh_file = fopen("Suzanne/Suzanne/Suzanne.obj", "r");
	gp_mesh_file = fopen("Car.obj", "r");
    if(gp_mesh_file == NULL)
    {
        fprintf(gpFile, "Error: Could not open Suzanne.obj file\n");
        fprintf(stderr, "error in opening file\n");
        uninitialize();
        exit(EXIT_FAILURE);
    }
    
    fprintf(gpFile, "Mesh file loaded successfully\n");

    gp_vertex = create_vec_float();
    gp_texture = create_vec_float();
    gp_normal = create_vec_float();

    gp_vertex_indices = create_vec_int();
    gp_texture_indices = create_vec_int();
    gp_normal_indices = create_vec_int();

    while(fgets(buffer, BUFFER_SIZE, gp_mesh_file) != NULL)
    {
        first_token = strtok(buffer, space);

        if(strcmp(first_token, "v") == 0)
        {
            nr_pos_cords++;
            while((token = strtok(NULL, space)) != NULL)
            {
                push_back_vec_float((gp_vertex), atof(token));
            }
        }
        else if(strcmp(first_token, "vt") == 0)
        {
            nr_tex_cords++;
            while((token = strtok(NULL, space)) != NULL)
            {
                push_back_vec_float(gp_texture, atof(token));
            }
        }
        else if(strcmp(first_token, "vn") == 0)
        {
            nr_normal_cords++;
            while((token = strtok(NULL, space)) != NULL)
            {
                push_back_vec_float(gp_normal, atof(token));
            }
        }
        else if(strcmp(first_token, "f") == 0)
        {
            nr_faces++;
            for(i = 0; i < 3; i++)
            {
                f_entries[i] = strtok(NULL, space);
            }
            for(i = 0; i < 3; i++)
            {
                token = strtok(f_entries[i], slash);
                push_back_vec_int(gp_vertex_indices, atoi(token)-1);
                token = strtok(NULL, slash);
                push_back_vec_int(gp_texture_indices, atoi(token)-1);
                token = strtok(NULL, slash);
                push_back_vec_int(gp_normal_indices, atoi(token)-1);
            }
        }

    }   

    gp_vertex_sorted = create_vec_float();
    for(int i = 0; i < gp_vertex_indices->size; i++)
    {
        int vertex_index = gp_vertex_indices->p[i];
        push_back_vec_float(gp_vertex_sorted, gp_vertex->pf[vertex_index * 3]);
        push_back_vec_float(gp_vertex_sorted, gp_vertex->pf[vertex_index * 3 + 1]);
        push_back_vec_float(gp_vertex_sorted, gp_vertex->pf[vertex_index * 3 + 2]);
    }

    gp_texture_sorted = create_vec_float();
    for(int i = 0; i < gp_texture_indices->size; i++)
    {
        int texture_index = gp_texture_indices->p[i];
        push_back_vec_float(gp_texture_sorted, gp_texture->pf[texture_index * 2]);
        push_back_vec_float(gp_texture_sorted, gp_texture->pf[texture_index * 2 + 1]);
    }

    gp_normal_sorted = create_vec_float();
    for(int i = 0; i < gp_normal_indices->size; i++)
    {
        int normal_index = gp_normal_indices->p[i];
        push_back_vec_float(gp_normal_sorted, gp_normal->pf[normal_index * 3]);
        push_back_vec_float(gp_normal_sorted, gp_normal->pf[normal_index * 3 + 1]);
        push_back_vec_float(gp_normal_sorted, gp_normal->pf[normal_index * 3 + 2]);
    }
    
    fclose(gp_mesh_file);
    gp_mesh_file = NULL;
    
    fprintf(gpFile, "Mesh parsing completed successfully\n");
    fprintf(gpFile, "Vertex indices size: %d\n", gp_vertex_indices->size);

    // Print
    /*
    fprintf(gpFile, "vertices:%d\n", nr_pos_cords);
    fprintf(gpFile, "texture:%d\n", nr_tex_cords);
    fprintf(gpFile, "normal:%d\n", nr_normal_cords);
    fprintf(gpFile, "faces:%d\n", nr_faces);

    fprintf(gpFile, "vert size:%d\n", gp_vertex->size);
    fprintf(gpFile, "texture size:%d\n", gp_texture->size);
    fprintf(gpFile, "normal size:%d\n", gp_normal->size);

    fprintf(gpFile, "vert indices:%d\n", gp_vertex_indices->size);
    fprintf(gpFile, "texture indices:%d\n", gp_texture_indices->size);
    fprintf(gpFile, "normal indices:%d\n", gp_normal_indices->size);

    fprintf(gpFile, "Vertex Array\n");
    show_vec_float(gp_vertex);

    fprintf(gpFile, "Normal Array\n");
    show_vec_float(gp_normal);

    fprintf(gpFile, "Vertex Array Indices\n");
    show_vec_float(gp_vertex_indices);

    fprintf(gpFile, "Normal Array Indices\n");
    show_vec_float(gp_normal_indices);

    */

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

	if(!hBitmap)
	{
    	fprintf(gpFile, "Failed to load bitmap resource\n");
    	return FALSE;
	}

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

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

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
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, bmp.bmWidth, bmp.bmHeight, 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, bmp.bmBits);
		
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
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set wireframe mode if enabled
	if(gbWireframeMode)
	{
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	}
	else
	{
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	}
	
	// Load
	// Use shaderProgramObject
	glUseProgram(shaderProgramObject);
	
	// code
	// transformations
	
	// glloadidentity in display
	// 1. Create the Model-View Matrix
	mat4 modelViewMatrix = mat4::identity();
	
	// 2. Create Horizontal Rotation Matrix (Y-axis only)
	mat4 rotationMatrixY = vmath::rotate(gRotationY, 0.0f, 1.0f, 0.0f);
	
	// 3. Create the Translation Matrix
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -4.0f); // Translate on the Z-axis
	
	// 4. Apply transformations to the model-view matrix
    // Order: Translate * Rotate Y
    modelViewMatrix = modelViewMatrix * translateMatrix;
	modelViewMatrix = modelViewMatrix * rotationMatrixY;
	
	mat4 modelViewProjectionMatrix = mat4::identity();
	
	// order is imp in matrix multiplication
	// 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
	
	// send this matrix to the vertex shader in uniform
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
	
	// Send model matrix
	mat4 modelMatrix = mat4::identity();
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
	
	// Send view matrix
	mat4 viewMatrix = mat4::identity();
	glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
	
	// Send normal matrix (use model-view matrix as normal matrix)
	glUniformMatrix4fv(normalMatrixUniform, 1, GL_FALSE, modelViewMatrix);
	
	// Send lighting uniforms (conditional on lighting toggle)
	glUniform1i(lightingEnabledUniform, gbLightingEnabled ? 1 : 0);
	
	// Calculate light positions (circular orbit)
	float angle0Rad = lightAngle0 * 3.14159f / 180.0f;
	float angle1Rad = lightAngle1 * 3.14159f / 180.0f;
	float angle2Rad = lightAngle2 * 3.14159f / 180.0f;
	
	float light0X = lightRadius * cosf(angle0Rad);
	float light0Z = lightRadius * sinf(angle0Rad);
	
	float light1X = lightRadius * cosf(angle1Rad);
	float light1Z = lightRadius * sinf(angle1Rad);
	
	float light2X = lightRadius * cosf(angle2Rad);
	float light2Z = lightRadius * sinf(angle2Rad);
	
	// Light 0 - Red
	glUniform3f(lightPos0Uniform, light0X, lightHeight, light0Z);
	glUniform3f(lightColor0Uniform, 1.0f, 0.2f, 0.2f);
	
	// Light 1 - Green
	glUniform3f(lightPos1Uniform, light1X, lightHeight, light1Z);
	glUniform3f(lightColor1Uniform, 0.2f, 1.0f, 0.2f);
	
	// Light 2 - Blue
	glUniform3f(lightPos2Uniform, light2X, lightHeight, light2Z);
	glUniform3f(lightColor2Uniform, 0.2f, 0.2f, 1.0f);
	
	// View position
	glUniform3f(viewPosUniform, 0.0f, 0.0f, 4.0f);
	
	// Send material properties to shader
	GLuint shininessUniform = glGetUniformLocation(shaderProgramObject, "uShininess");
	GLuint metallicUniform = glGetUniformLocation(shaderProgramObject, "uMetallic");
	GLuint roughnessUniform = glGetUniformLocation(shaderProgramObject, "uRoughness");
	GLuint materialColorUniform = glGetUniformLocation(shaderProgramObject, "uMaterialColor");
	
	glUniform1f(shininessUniform, materialShininess);
	glUniform1f(metallicUniform, materialMetallic);
	glUniform1f(roughnessUniform, materialRoughness);
	glUniform3f(materialColorUniform, materialR, materialG, materialB);
	
	// Draw starfield first (background) with separate shader
	glDisable(GL_DEPTH_TEST);
	glPointSize(2.0f);
	
	// Use star shader (no lighting)
	glUseProgram(starShaderProgram);
	
	// Create MVP for starfield with rotation (same as model rotation)
	mat4 starRotationMatrix = vmath::rotate(gRotationY, 0.0f, 1.0f, 0.0f);
	mat4 starMVP = perspectiveProjectionMatrix * starRotationMatrix;
	glUniformMatrix4fv(starMvpUniform, 1, GL_FALSE, starMVP);
	
	glBindVertexArray(starVao);
	glDrawArrays(GL_POINTS, 0, numStars);
	
	glEnable(GL_DEPTH_TEST);
	glPointSize(1.0f);
	
	// Switch back to main shader for model
	glUseProgram(shaderProgramObject);
	
	// Activate texture unit 0
    glActiveTexture(GL_TEXTURE0);
    
    // Bind the texture (texture_marble) to texture unit 0
    glBindTexture(GL_TEXTURE_2D, texture_marble);
    
    glUniform1i(textureSamplerUniform, 0);

	// Bind the VAO before drawing model
	glBindVertexArray(vao);
	
	// Draw the vertex arrays
	glDrawArrays(GL_TRIANGLES, 0, gp_vertex_indices->size);
	
	// Unload
	// Un-use shaderProgramObject
	glUseProgram(0);
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	// Update horizontal rotation (Y-axis only)
	gRotationY += gRotationSpeedY;
	
	// Wrap angle to 0-360 range
	if(gRotationY > 360.0f) gRotationY -= 360.0f;
	if(gRotationY < 0.0f) gRotationY += 360.0f;
	
	// Update light positions (circular orbit around model)
	lightAngle0 += 0.1f;
	lightAngle1 += 0.1f;
	lightAngle2 += 0.1f;
	
	// Wrap angles to 0-360 range
	if(lightAngle0 > 360.0f) lightAngle0 -= 360.0f;
	if(lightAngle1 > 360.0f) lightAngle1 -= 360.0f;
	if(lightAngle2 > 360.0f) lightAngle2 -= 360.0f;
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
	
	if(texture_marble)
	{
		glDeleteTextures(1, &texture_marble);
		texture_marble = 0;
	}
	
	// free vbo_position
	if(vbo_position)
	{
		glDeleteBuffers(1, &vbo_position);
		vbo_position = 0;
	}
	
	// free vbo_normal
	if(vbo_normal)
	{
		glDeleteBuffers(1, &vbo_normal);
		vbo_normal = 0;
	}
	
	// free vbo_texcoord
	if(vbo_texcoord)
	{
		glDeleteBuffers(1, &vbo_texcoord);
		vbo_texcoord = 0;
	}
	
	// free element buffer
	if(elementBuffer)
	{
		glDeleteBuffers(1, &elementBuffer);
		elementBuffer = 0;
	}
	
	// free vao
	if(vao)
	{
		glDeleteVertexArrays(1, &vao);
		vao = 0;
	}
	
	// Free starfield
	if(starVbo)
	{
		glDeleteBuffers(1, &starVbo);
		starVbo = 0;
	}
	
	if(starVao)
	{
		glDeleteVertexArrays(1, &starVao);
		starVao = 0;
	}
	
	// Delete star shader program
	if(starShaderProgram)
	{
		glDeleteProgram(starShaderProgram);
		starShaderProgram = 0;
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

struct vec_int *create_vec_int()
{
    struct vec_int *p = (struct vec_int*)malloc(sizeof(struct vec_int));
    assert(p);
    memset(p, 0, sizeof(struct vec_int));

    return p;
}

struct vec_float *create_vec_float()
{
    struct vec_float *p = (struct vec_float*)malloc(sizeof(struct vec_float));
    memset(p, 0, sizeof(struct vec_float));

    return p;
}

// realloc(NULL, size) == malloc(size)

int push_back_vec_int(struct vec_int *push_vec_int, int data)
{
    push_vec_int -> p = (int*)realloc(push_vec_int -> p, (push_vec_int -> size + 1) * sizeof(int));

    // check validity of dynamic memory allocation
    push_vec_int -> size = push_vec_int -> size + 1;
    push_vec_int -> p[push_vec_int -> size-1] = data;

    return(0);
}

int push_back_vec_float(struct vec_float *push_vec_float, float data)
{
    push_vec_float -> pf = (float*)realloc(push_vec_float -> pf, (push_vec_float -> size + 1) * sizeof(float));

    // check validity of dynamic memory allocation
    push_vec_float -> size = push_vec_float -> size + 1;
    push_vec_float -> pf[push_vec_float -> size-1] = data;

    return(0);
}

int destory_vec_int(struct vec_int *p_vec_int)
{
    free(p_vec_int -> p);
    free(p_vec_int);

    return(0);
}

int destory_vec_float(struct vec_float *p_vec_float)
{
    free(p_vec_float -> pf);
    free(p_vec_float);

    return(0);
}

void show_vec_float(struct vec_float *p_vec_float)
{
    int i;
    for(i = 0; i < p_vec_float -> size; i++)
    {
        fprintf(gpFile, "%f\n", (double)p_vec_float -> pf[i]);
    }   
}

void show_vec_int(struct vec_int *p_vec_int)
{
    int i;
    for(i = 0; i < p_vec_int -> size; i++)
    {
        fprintf(gpFile, "%d\n", p_vec_int -> p[i]);
    }   
}


