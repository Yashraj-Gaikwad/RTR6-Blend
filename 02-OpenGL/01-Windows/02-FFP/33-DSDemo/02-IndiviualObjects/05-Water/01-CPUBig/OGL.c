// Perspective
#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>    // For sin/cos in camera movement
#include <time.h>    // For seeding random number generator

// OpenGL Header Files
#include <gl/GL.h>
#include <gl/GLU.h>

// Custom Header Files
#include "OGL.h"

// OpenGL related libraries
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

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

// --- Constants ---
#define GRID_SIZE_X 200             // Increased grid size for more detail
#define GRID_SIZE_Z 200             // Increased grid size for more detail
#define MESH_SPACING 0.5f           // Reduced spacing for more vertices per area

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define GL_CLAMP_TO_EDGE 0x812F

// Global texture IDs
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;

#define NUM_STARS 100

float starPositions[NUM_STARS][2];

// Wave parameters (adjust these for different wave effects)
#define NUM_WAVE_COMPONENTS 5       // Number of sine waves to combine for complexity

// Structure to define a single wave component
typedef struct {
    float amplitude;
    float frequencyX;
    float frequencyZ;
    float speed;
    float directionAngle; // Angle in radians for wave direction
} WaveComponent;

// Array of wave components
WaveComponent waves[NUM_WAVE_COMPONENTS];

// Camera parameters
float cameraAngleX = 0.0f;          // Horizontal rotation angle for camera (yaw)
int lastMouseX, lastMouseY;


// Global variables to track mouse
static BOOL isFirstMouseMove = TRUE;
float mouseSensitivity = 0.1f;

GLfloat yaw = 0.0f;    // 0 means looking along -Z axis
GLfloat pitch = 0.0f;  // 0 means horizon level


// Time variable for wave animation
float waveAnimationTime = 0.0f;

// --- Structure to hold vertex data (position and normal) ---
typedef struct {
    float x, y, z;
    float nx, ny, nz; // Normal vector components
	float tx, ty; // Texture coordinates
} OceanVertex;

// --- Global Variables ---
OceanVertex oceanMesh[GRID_SIZE_X][GRID_SIZE_Z];

// Camera position and orientation
float cameraX = GRID_SIZE_X * MESH_SPACING / 2.0f;
float cameraY = 5.0f;
float cameraZ = GRID_SIZE_Z * MESH_SPACING / 2.0f + 10.0f;
float lookAtX = GRID_SIZE_X * MESH_SPACING / 2.0f;
float lookAtY = 5.0f / 2.0f;
float lookAtZ = GRID_SIZE_Z * MESH_SPACING / 2.0f;

float waterLevel = 50.0f;    // Replace with your water height if differen

GLuint moonTextureID;   // OpenGL texture ID for moon texture
GLuint waterTextureID;   // OpenGL texture ID for water texture
float moonX = 0.0f, moonY = 50.0f, moonZ = -80.0f; // Moon position in scene
float moonRadius = 15.0f; // Radius of moon sphere

// --- Global declarations ---

#define MAX_RAINDROPS 1000

typedef struct RainDrop {
    float x;
    float y;
    float z;
    float speed;  // vertical speed
    float vx;     // horizontal x velocity (for wind)
    float vz;     // horizontal z velocity (for wind)
} RainDrop;

RainDrop rainDrops[MAX_RAINDROPS];

// Water surface y coordinate (set according to your mesh location)
float ocean_surface_y = 0.0f;

// External time variable for animation (seconds)
float currentTime = 0.0f;

// Raindrop properties
float dropLength = 0.5f;

void updateOceanWaves();
void generateOceanMesh();
void generateRandomStars(float spread);
void setupWaveComponents(); // New function for wave setup
void drawMoon();
void drawStars(const float starPositions[][3], int count);
float computeRippleAlpha(float startTime, float now);
float computeRippleRadius(float startTime, float now);
void drawRain();
void initRain();
void updateRain(float deltaTime);
void setupFog();
void drawSkybox(float size, float camX, float camY, float camZ);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // local funtions
    int initialize(void);
    void display(void);
    void uninitialize(void);
    void toggleFullscreen(void);
    void update(void);
	void resize(int, int);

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
	float radX = cameraAngleX * M_PI / 180.0f; // Convert camera yaw to radians
    float cosRadX = cos(radX);
    float sinRadX = sin(radX);
    float move_speed = 5.0f;
    // Calculate view direction vector
    float viewDirX = lookAtX - cameraX;
    float viewDirY = lookAtY - cameraY;
    float viewDirZ = lookAtZ - cameraZ;

    // Normalize viewDir
    float length = sqrt(viewDirX*viewDirX + viewDirY*viewDirY + viewDirZ*viewDirZ);
    viewDirX /= length; 
    viewDirY /= length;
    viewDirZ /= length;

    // Compute right vector via cross product of viewDir and up vector (0,1,0)
    float upX = 0.0f, upY = 1.0f, upZ = 0.0f;
    float rightX = viewDirZ * upY - viewDirY * upZ; // = viewDirZ * 1 - viewDirY * 0 = viewDirZ
    float rightY = viewDirX * upZ - viewDirZ * upX; // = viewDirX * 0 - viewDirZ * 0 = 0
    float rightZ = viewDirY * upX - viewDirX * upY; // = viewDirY*0 - viewDirX*1 = -viewDirX

    // Right vector = (viewDirZ, 0, -viewDirX)
    // Normalize right vector
    float rightLength = sqrt(rightX*rightX + rightY*rightY + rightZ*rightZ);
    rightX /= rightLength;
    rightY /= rightLength;
    rightZ /= rightLength;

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
    
        case WM_MOUSEMOVE:
        {
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);

            if (isFirstMouseMove)
            {
                lastMouseX = mouseX;
                lastMouseY = mouseY;
                isFirstMouseMove = FALSE;
            }

            int deltaX = mouseX - lastMouseX;
            int deltaY = mouseY - lastMouseY;

            lastMouseX = mouseX;
            lastMouseY = mouseY;

            // Update yaw and pitch with sensitivity, invert Y for natural look
            yaw += deltaX * mouseSensitivity;
            pitch -= deltaY * mouseSensitivity;

            // Clamp pitch to avoid flipping
            if (pitch > 89.0f) pitch = 89.0f;
            if (pitch < -89.0f) pitch = -89.0f;

            // Keep yaw in [0, 360)
            if (yaw >= 360.0f) yaw -= 360.0f;
            else if (yaw < 0.0f) yaw += 360.0f;

            break;
        }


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
		
            case 'w': // Move camera forward
            cameraZ -= move_speed;
            lookAtZ -= move_speed;
            break;
            case 's': // Move camera backward
            cameraZ += move_speed;
            lookAtZ += move_speed;
            break;
            case 'a': // Move camera left
            cameraX -= move_speed;
            lookAtX -= move_speed;
            break;
            case 'd': // Move camera right
            cameraX += move_speed;
            lookAtX += move_speed;
            break;
            case '=': // Move camera up
            cameraY += move_speed;
            break;
            case '-': // For keyboards where '+' is shift+=
            cameraY -= move_speed;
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
    BOOL loadPNGTexture(const char* filename, GLuint* out_textureID);
	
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
	
	// Depth Related Code
	glShadeModel(GL_SMOOTH);		// Smooth rendering
	glClearDepth(1.0f);			// 
	glEnable(GL_DEPTH_TEST);	//
	glDepthFunc(GL_LEQUAL);		// 
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);	// Nicest appreance for coorection
	
	// Seed the random number generator
    srand((unsigned int)time(NULL));
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		
	// Enable blending for particle transparency
    glEnable(GL_BLEND);
    // Set blend function for additive blending (good for fire/light effects)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

	// Enable FFP Lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE); // Recalculate normals to unit length after scaling/transforms

    glEnable(GL_LIGHT0); // Enable light source 0
    glEnable(GL_COLOR_MATERIAL); // Allow glColor to set material properties

    // Set up Light0 properties
    GLfloat lightPos[] = { moonX, moonY - 30.0f, moonZ, 1.0f }; // Positional light
    // Set light properties (white-ish moonlight)
    GLfloat lightAmbient[]  = { 0.1f, 0.1f, 0.15f, 1.0f };
    GLfloat lightDiffuse[]  = {0.4f, 0.4f, 0.6f, 1.0f};    // Soft bluish diffuse light
    GLfloat lightSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);

    // Define water material properties
	GLfloat water_ambient[] = { 0.02f, 0.05f, 0.1f, 1.0f }; // Dark, slightly blue ambient
	GLfloat water_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // White diffuse for texture, 70% opaque
	GLfloat water_specular[] = { 0.9f, 0.9f, 1.0f, 1.0f }; // Bright, slightly blueish specular
	GLfloat water_shininess[] = { 60.0f }; // Moderate shininess
	GLfloat water_emission[] = { 0.0f, 0.0f, 0.0f, 1.0f}; // No emission

	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, water_ambient);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, water_diffuse);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, water_specular);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, water_shininess);
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, water_emission);

	// Setup the properties for multiple wave components
    setupWaveComponents();
    
	// Generate the initial flat ocean mesh
    generateOceanMesh();

	// Load Textures
	if (loadPNGTexture("skybox_front.png", &g_skybox_texture_front) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for front \n");
        return (-6);
	}
	
	if(loadPNGTexture("skybox_back.png", &g_skybox_texture_back) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	if(loadPNGTexture("skybox_left.png", &g_skybox_texture_left) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for left \n");
        return (-7);
	}
	
	if(loadPNGTexture("skybox_right.png", &g_skybox_texture_right) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for right \n");
        return (-7);
	}
	
	if(loadPNGTexture("skybox_top.png", &g_skybox_texture_top) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for top \n");
        return (-7);
	}
	
    if(loadPNGTexture("skybox_bottom.png", &g_skybox_texture_bottom) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for bottom \n");
        return (-7);
	}

    loadPNGTexture("moon.png", &moonTextureID);

    loadPNGTexture("water.png", &waterTextureID);

	// Enable Texturing
	//glEnable(GL_TEXTURE_2D);
	
    generateRandomStars(100.0f);
    
    //initRainAndRipples();

    initRain();
    //setupFog();

	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    return (0); 
}

void drawStars(const float starPositions[][3], int count)
{
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glPointSize(2.0f);
    glDisable(GL_LIGHTING);

    glBegin(GL_POINTS);
    for(int i = 0; i < count; i++) {
        glColor4f(1, 1, 1, 0.8f);
        glVertex3f(starPositions[i][0], starPositions[i][1], starPositions[i][2]);
    }
    glEnd();

    glDisable(GL_POINT_SMOOTH);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

BOOL loadPNGTexture(const char* filename, GLuint* out_textureID)
{
    int width, height, channels;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* image = stbi_load(filename, &width, &height, &channels, 4); // force RGBA
    if (!image) {
        MessageBox(NULL, TEXT("Failed to load image"), TEXT("Error"), MB_OK);
        return FALSE;
    }

    glGenTextures(1, out_textureID);
    glBindTexture(GL_TEXTURE_2D, *out_textureID);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // robust against irregular row sizes

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, image);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(image);

    return TRUE;
}

void drawSkybox(float size, float camX, float camY, float camZ) {
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glDisable(GL_COLOR_MATERIAL);
    glEnable(GL_TEXTURE_2D);

    glDepthMask(GL_FALSE);  // Disable depth writes
    glEnable(GL_DEPTH_TEST);

    glPushMatrix();
    glTranslatef(camX, camY, camZ);

    // Front face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_front);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size, -size, -size);
        glTexCoord2f(1, 0); glVertex3f( size, -size, -size);
        glTexCoord2f(1, 1); glVertex3f( size,  size, -size);
        glTexCoord2f(0, 1); glVertex3f(-size,  size, -size);
    glEnd();

    // Back face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_back);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f( size, -size,  size);
        glTexCoord2f(1, 0); glVertex3f(-size, -size,  size);
        glTexCoord2f(1, 1); glVertex3f(-size,  size,  size);
        glTexCoord2f(0, 1); glVertex3f( size,  size,  size);
    glEnd();

    // Left face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_left);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size, -size,  size);
        glTexCoord2f(1, 0); glVertex3f(-size, -size, -size);
        glTexCoord2f(1, 1); glVertex3f(-size,  size, -size);
        glTexCoord2f(0, 1); glVertex3f(-size,  size,  size);
    glEnd();

    // Right face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_right);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f( size, -size, -size);
        glTexCoord2f(1, 0); glVertex3f( size, -size,  size);
        glTexCoord2f(1, 1); glVertex3f( size,  size,  size);
        glTexCoord2f(0, 1); glVertex3f( size,  size, -size);
    glEnd();

    // Top face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_top);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size,  size, -size);
        glTexCoord2f(1, 0); glVertex3f( size,  size, -size);
        glTexCoord2f(1, 1); glVertex3f( size,  size,  size);
        glTexCoord2f(0, 1); glVertex3f(-size,  size,  size);
    glEnd();

    // Bottom face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_bottom);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size, -size,  size);
        glTexCoord2f(1, 0); glVertex3f( size, -size,  size);
        glTexCoord2f(1, 1); glVertex3f( size, -size, -size);
        glTexCoord2f(0, 1); glVertex3f(-size, -size, -size);
    glEnd();

    glPopMatrix();

    glDepthMask(GL_TRUE);  // Re-enable depth writes
    glPopAttrib();
}


void drawMoon()
{
    // Create a quadric object to draw sphere
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Enable texturing and bind the moon texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, moonTextureID);

    // Set emission to give the moon a glowing effect
    GLfloat emission[] = {0.8f, 0.8f, 0.7f, 0.5f}; // Soft yellow-white glow
    glMaterialfv(GL_FRONT, GL_EMISSION, emission);

    // Draw the textured sphere at the moon's position
    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        gluSphere(quad, moonRadius, 36, 36);
    glPopMatrix();

    // Reset emission to zero for other objects
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);

    // Disable texturing for following draws
    glDisable(GL_TEXTURE_2D);

    // Optional: Draw a soft glow halo around moon using blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        glColor4f(1.0f, 1.0f, 0.9f, 0.1f); // Soft yellow-white with transparency
        gluSphere(quad, moonRadius * 1.1f, 36, 36);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);  // Reset color
    glPopMatrix();

    glDisable(GL_BLEND);

    // Clean up quadric object
    gluDeleteQuadric(quad);
}

void resize(int width, int height)
{
    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }

    // Set the viewport
	// viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
	
	// Set Matrix Projection Mode
	glMatrixMode(GL_PROJECTION);
	
	// Set to Identity Matrix
	glLoadIdentity();
	
	// Do prespective Projection
	// Projection transformation
	gluPerspective(100.0f, 	// FOV-Y = field of view
					(GLfloat)width/ (GLfloat)height, 	// aspect ration
					1.0f,	// near
					1000.0f);	// far
	
}

void display(void)
{
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);
	
	// Set it to identity matrix
	glLoadIdentity();

    glPushMatrix();

	// --- Camera Control (WASD and Mouse combined) ---
    gluLookAt(cameraX, cameraY, cameraZ,
        lookAtX, lookAtY, lookAtZ,
        0.0f, 1.0f, 0.0f); // Up vector

        glColor3f(1.0f, 1.0f, 1.0f);
        // Draw skybox centered on camera
        drawSkybox(50.0f, cameraX, cameraY, cameraZ);
    
    glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, waterTextureID); // Bind your ocean texture
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	
    // --- Render Ocean Mesh ---
    // Set ocean color and transparency
    glColor4f(0.0f, 0.3f, 0.7f, 0.7f); // Blue, translucent

    // Iterate through the grid to draw quads (or triangle strips)
    for (int i = 0; i < GRID_SIZE_X - 1; i++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            // Vertex (i, j)
            glNormal3f(oceanMesh[i][j].nx, oceanMesh[i][j].ny, oceanMesh[i][j].nz);
            glTexCoord2f(oceanMesh[i][j].tx, oceanMesh[i][j].ty); // ADDED: Texture Coordinates for this vertex
            glVertex3f(oceanMesh[i][j].x, oceanMesh[i][j].y, oceanMesh[i][j].z);

            // Vertex (i+1, j)
            glNormal3f(oceanMesh[i+1][j].nx, oceanMesh[i+1][j].ny, oceanMesh[i+1][j].nz);
            glTexCoord2f(oceanMesh[i+1][j].tx, oceanMesh[i+1][j].ty); // ADDED: Texture Coordinates for this vertex
            glVertex3f(oceanMesh[i+1][j].x, oceanMesh[i+1][j].y, oceanMesh[i+1][j].z);
        }
        glEnd();
    }

    // --- Cleanup after Texturing ---
    glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture
    glDisable(GL_TEXTURE_2D);         // Disable 2D Texturing

    drawMoon();

    //drawStars(starPositions, NUM_STARS);
    
    drawRain();

    glPopMatrix();  // Balance glPushMatrix()

    // swap the buffers
    SwapBuffers(ghdc);
}

void drawRain() {
    glPushMatrix();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);

    glBegin(GL_LINES);
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        float alpha = 0.3f + ((float)rand() / RAND_MAX) * 0.4f;
        float dropLength = 1.0f + ((float)rand() / RAND_MAX) * 1.5f;
        glColor4f(0.4f, 0.4f, 0.7f, alpha);
        glVertex3f(rainDrops[i].x, rainDrops[i].y, rainDrops[i].z);
        glVertex3f(rainDrops[i].x + 0.1f, rainDrops[i].y - dropLength, rainDrops[i].z + 0.1f);
    }
    glEnd();

    // Optional small raindrops with points
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < MAX_RAINDROPS / 2; i++) {
        glColor4f(0.4f, 0.4f, 0.7f, 0.2f);
        glVertex3f(rainDrops[i].x, rainDrops[i].y, rainDrops[i].z);
    }
    glEnd();

    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glPopMatrix();
}

void updateRain(float deltaTime) {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        rainDrops[i].x += rainDrops[i].vx * deltaTime;
        rainDrops[i].z += rainDrops[i].vz * deltaTime;
        rainDrops[i].y -= rainDrops[i].speed * deltaTime;

        if (rainDrops[i].y <= 0) {
            rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;
            rainDrops[i].y = 40.0f + ((float)rand() / RAND_MAX) * 20.0f;
            rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;
            rainDrops[i].speed = 10.0f + ((float)rand() / RAND_MAX) * 10.0f;
            rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
            rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
        }
    }
}

void initRain() {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;   // -100 to +100
        rainDrops[i].y = 40.0f + ((float)rand() / RAND_MAX) * 20.0f;      // 40 to 60
        rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;   // -100 to +100
        rainDrops[i].speed = 10.0f + ((float)rand() / RAND_MAX) * 10.0f; // 10 to 20
        rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;    // small horizontal drift
        rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
    }
}

void generateRandomStars(float spread)
{
    srand((unsigned int)time(NULL));

    float minStarHeight = waterLevel + 20.0f;  // Stars at least 20 units above water

    for (int i = 0; i < NUM_STARS; i++) {
        starPositions[i][0] = ((float)rand() / RAND_MAX) * 2.0f * spread - spread;
        starPositions[i][1] = minStarHeight + ((float)rand() / RAND_MAX) * spread; // y above water
        starPositions[i][2] = ((float)rand() / RAND_MAX) * 2.0f * spread - spread;
    }
}

// --- setupWaveComponents Function ---
// Defines the properties of the multiple sine waves
void setupWaveComponents() {
    // Wave 1: Main swells
    waves[0].amplitude = 0.8f;
    waves[0].frequencyX = 0.1f;
    waves[0].frequencyZ = 0.0f; // Pure X direction
    waves[0].speed = 0.05f;
    waves[0].directionAngle = 0.0f; // Moving along X

    // Wave 2: Secondary swells, slightly different direction
    waves[1].amplitude = 0.5f;
    waves[1].frequencyX = 0.08f;
    waves[1].frequencyZ = 0.09f;
    waves[1].speed = 0.06f;
    waves[1].directionAngle = M_PI / 4.0f; // 45 degrees

    // Wave 3: Smaller chop
    waves[2].amplitude = 0.2f;
    waves[2].frequencyX = 0.3f;
    waves[2].frequencyZ = 0.25f;
    waves[2].speed = 0.1f;
    waves[2].directionAngle = M_PI / 2.0f; // 90 degrees

    // Wave 4: Even smaller, faster ripples
    waves[3].amplitude = 0.1f;
    waves[3].frequencyX = 0.4f;
    waves[3].frequencyZ = 0.38f;
    waves[3].speed = 0.15f;
    waves[3].directionAngle = M_PI / 3.0f; // 60 degrees

    // Wave 5: Very small, fast, random direction
    waves[4].amplitude = 0.05f;
    waves[4].frequencyX = 0.5f + (float)rand() / RAND_MAX * 0.2f;
    waves[4].frequencyZ = 0.5f + (float)rand() / RAND_MAX * 0.2f;
    waves[4].speed = 0.2f + (float)rand() / RAND_MAX * 0.1f;
    waves[4].directionAngle = (float)rand() / RAND_MAX * M_PI * 2.0f; // Random angle
}

void setupFog()
{
    GLfloat fogColor[4] = {0.05f, 0.05f, 0.05f, 1.0f};
    glEnable(GL_FOG);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 10.0f);
    glFogf(GL_FOG_END, 150.0f);
    glHint(GL_FOG_HINT, GL_NICEST);
}


// --- generateOceanMesh Function ---
// Initializes the grid of vertices (flat initially)
void generateOceanMesh() {
    float startX = -(GRID_SIZE_X - 1) * MESH_SPACING / 2.0f;
    float startZ = -(GRID_SIZE_Z - 1) * MESH_SPACING / 2.0f;
	float textureRepeatX = 5.0f;
	float textureRepeatZ = 5.0f; // Note: 'ty' often corresponds to Z in world space for a ground plane

    for (int i = 0; i < GRID_SIZE_X; i++) {
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            oceanMesh[i][j].x = startX + i * MESH_SPACING;
            oceanMesh[i][j].y = 0.0f; // Start flat
            oceanMesh[i][j].z = startZ + j * MESH_SPACING;
			// Example: Make the texture repeat 5 times across the width and 5 times across the depth
		
			oceanMesh[i][j].tx = (float)i / (GRID_SIZE_X - 1) * textureRepeatX;
			oceanMesh[i][j].ty = (float)j / (GRID_SIZE_Z - 1) * textureRepeatZ;
					// Normals will be calculated dynamically in updateOceanWaves
        }
    }
}

// --- updateOceanWaves Function ---
// Deforms the ocean mesh to create waves and recalculates normals
void updateOceanWaves() {
    for (int i = 0; i < GRID_SIZE_X; i++) {
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            float x_coord = oceanMesh[i][j].x;
            float z_coord = oceanMesh[i][j].z;

            float y_total = 0.0f;
            float dy_dx_total = 0.0f;
            float dy_dz_total = 0.0f;

            // Combine multiple sine waves for more complex motion
            for (int k = 0; k < NUM_WAVE_COMPONENTS; k++) {
                float wave_x = x_coord * cos(waves[k].directionAngle) - z_coord * sin(waves[k].directionAngle);
                float wave_z = x_coord * sin(waves[k].directionAngle) + z_coord * cos(waves[k].directionAngle);

                // Wave height calculation for current component
                y_total += waves[k].amplitude * sin(
                    wave_x * waves[k].frequencyX +
                    wave_z * waves[k].frequencyZ +
                    waveAnimationTime * waves[k].speed
                );

                // Approximate derivatives for normal calculation
                // dy/dx for a single sine wave A*sin(kx + kz + wt)
                // d(sin(u))/dx = cos(u) * du/dx
                // du/dx = kx * cos(direction) + kz * sin(direction)

                float term = wave_x * waves[k].frequencyX + wave_z * waves[k].frequencyZ + waveAnimationTime * waves[k].speed;
                float cos_term = cos(term);

                // Contribution to dy/dx
                dy_dx_total += waves[k].amplitude * cos_term * (waves[k].frequencyX * cos(waves[k].directionAngle) + waves[k].frequencyZ * sin(waves[k].directionAngle));

                // Contribution to dy/dz
                dy_dz_total += waves[k].amplitude * cos_term * (waves[k].frequencyZ * cos(waves[k].directionAngle) - waves[k].frequencyX * sin(waves[k].directionAngle)); // Corrected for rotation
            }

            oceanMesh[i][j].y = y_total;

            // --- Calculate Normals (sum of normals from each component, then normalize) ---
            // The normal vector N for a surface y = f(x,z) is proportional to (-dy/dx, 1, -dy/dz)
            float nx = -dy_dx_total;
            float ny = 1.0f;
            float nz = -dy_dz_total;

            // Normalize the normal vector
            float length = sqrtf(nx*nx + ny*ny + nz*nz);
            if (length > 0.00001f) { // Avoid division by zero
                oceanMesh[i][j].nx = nx / length;
                oceanMesh[i][j].ny = ny / length;
                oceanMesh[i][j].nz = nz / length;
            } else { // Fallback for flat regions
                oceanMesh[i][j].nx = 0.0f;
                oceanMesh[i][j].ny = 1.0f;
                oceanMesh[i][j].nz = 0.0f;
            }
        }
    }
}

void update(void)
{
	updateOceanWaves(); // Update wave positions and normals
	
	// Update animation time for next frame
    waveAnimationTime += 2.0f; // Adjust this value to change wave speed
	
    updateRain(0.16f);
}

void uninitialize(void)
{
    // function declarations
    

    // code
		
    // if fullscreen then restore to normal
    if (gbFullScreen == TRUE)
    {
        toggleFullscreen();
        gbFullScreen = FALSE;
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
