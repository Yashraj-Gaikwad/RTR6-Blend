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
	AMC_ATTRIBUTE_TEXCOORD = 2
};

GLuint vao = 0;
GLuint vbo_position = 0;
GLuint vbo_normal = 0;
GLuint vbo_texcoord = 0;
GLuint elementBuffer = 0;

GLuint mvpMatrixUniform = 0;	// mvp = model view position
GLuint modelMatrixUniform = 0;
GLuint viewMatrixUniform = 0;
GLuint normalMatrixUniform = 0;
GLuint lightPosUniform = 0;
GLuint viewPosUniform = 0;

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
	void load_mesh(void);
	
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
	
	"uniform vec3 uLightPos; \n"\
	"uniform vec3 uViewPos; \n"\
	
	"out vec4 Fragcolor; \n"\

	"void main(void) \n" \

	"{ \n" \
	"vec3 norm = normalize(vNormal); \n"\
	"vec3 lightDir = normalize(uLightPos - vFragPos); \n"\
	"vec3 viewDir = normalize(uViewPos - vFragPos); \n"\
	"vec3 reflectDir = reflect(-lightDir, norm); \n"\

	"float ambientStrength = 0.3f; \n"\
	"vec3 ambient = ambientStrength * vec3(1.0f, 1.0f, 1.0f); \n"\

	"float diff = max(dot(norm, lightDir), 0.0f); \n"\
	"vec3 diffuse = diff * vec3(1.0f, 1.0f, 1.0f); \n"\

	"float specularStrength = 0.5f; \n"\
	"float spec = pow(max(dot(viewDir, reflectDir), 0.0f), 32.0f); \n"\
	"vec3 specular = specularStrength * spec * vec3(1.0f, 1.0f, 1.0f); \n"\

	"vec3 result = (ambient + diffuse + specular) * vec3(0.8f, 0.8f, 0.8f); \n"\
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
	lightPosUniform = glGetUniformLocation(shaderProgramObject, "uLightPos");
	viewPosUniform = glGetUniformLocation(shaderProgramObject, "uViewPos");
	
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

    gp_mesh_file = fopen("Suzanne/Suzanne/Suzanne.obj", "r");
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
	// transformations
	
	// glloadidentity in display
	// 1. Create the Model-View Matrix
	mat4 modelViewMatrix = mat4::identity();
	
	// 2. Create the Translation Matrix
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -4.0f); // Translate on the Z-axis
	
	// NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
	
	// 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix;
	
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
	
	// Send lighting uniforms
	glUniform3f(lightPosUniform, 5.0f, 5.0f, 5.0f);
	glUniform3f(viewPosUniform, 0.0f, 0.0f, 4.0f);
	
	// Bind the VAO before drawing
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


