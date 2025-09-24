// Perspective

#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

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

#define TERRAIN_SIZE 256 // Number of vertices in one dimension
#define CELL_SIZE 1.5f   // Size of each grid cell
#define MAX_HEIGHT 50.0f // Maximum height for the terrain

#define NUM_BUSHES 50
#define NUM_ROCKS 50
#define NUM_PINE_TREES 50

typedef struct {
    float x, y, z;
} Vec3;

Vec3 bushPositions[NUM_BUSHES];
Vec3 rockPositions[NUM_ROCKS];
Vec3 pinePositions[NUM_PINE_TREES];

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define GL_CLAMP_TO_EDGE 0x812F

#define WATER_LEVEL 20.0f  // Height below which is water surface
#define WAVE_AMPLITUDE 0.3f
#define WAVE_FREQUENCY 2.0f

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

// Perlin Noise related includes/defines
#define P_SIZE 256
int p[P_SIZE * 2]; // Permutation table
float gradients[P_SIZE][2]; // 2D gradients for Perlin Noise

float terrainHeights[TERRAIN_SIZE][TERRAIN_SIZE];
float vertexNormals[TERRAIN_SIZE][TERRAIN_SIZE][3]; // [x][z][R,G,B] for normal components

float waterAnimationTime = 0.0f;

// Camera position and orientation
float cameraX = TERRAIN_SIZE * CELL_SIZE / 2.0f;
float cameraY = MAX_HEIGHT + 10.0f;
float cameraZ = TERRAIN_SIZE * CELL_SIZE / 2.0f + 80.0f;
float lookAtX = TERRAIN_SIZE * CELL_SIZE / 2.0f;
float lookAtY = MAX_HEIGHT / 2.0f;
float lookAtZ = TERRAIN_SIZE * CELL_SIZE / 2.0f;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

#define MAX_RAINDROPS 1000

typedef struct {
    float x, y, z;   // position
    float speed;     // falling speed
} RainDrop;

RainDrop rainDrops[MAX_RAINDROPS];

float terrainHalfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;


GLfloat yaw = 0.0f;    // 0 means looking along -Z axis
GLfloat pitch = 0.0f;  // 0 means horizon level

// Global variables to track mouse
static int lastMouseX = -1;
static int lastMouseY = -1;
static BOOL isFirstMouseMove = TRUE;
float mouseSensitivity = 0.1f;

GLuint moonTextureID;   // OpenGL texture ID for moon texture
float moonX = 0.0f, moonY = 50.0f, moonZ = -200.0f; // Moon position in scene
float moonRadius = 10.0f; // Radius of moon sphere


// Global texture IDs
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;

#define NUM_LANTERNS 3

typedef struct {
    float x, y, z;
} Lantern;

#define NUM_GRASS 1

Vec3 grassPositions[NUM_GRASS];

Lantern lanterns[NUM_LANTERNS];

void generateTerrain();
void calculateAveragedNormals();
static float fade(float t);
static float lerp(float t, float a, float b);
static float grad(int hash, float x, float y);
void initPerlinNoise();
float perlinNoise2D(float x, float y);
void generateTerrain();
BOOL loadPNGTexture(const char* filename, GLuint* out_textureID);
void setupFog();
void initRain();
void updateRain(float deltaTime);
void drawRain();
void drawTree(float x, float y, float z);
void drawTrees();
void drawRock(float x, float y, float z, float scale);
void drawVegetation(float cameraAngleY);
void generateGrassPositions();
void generateBushPositions();
void generateRockPositions();
void drawLantern(float x, float y, float z);
void drawBush(float x, float y, float z, float radius);
void drawGrassTuft(float x, float y, float z, float size, float cameraAngleY);
void initializeLanternPositions();
void generateLanterns(int numLanterns, Lantern positions[]);
void setupLanternLights();
void drawLanterns(Lantern positions[], int count);
void drawCylinder(float radius, float height);
void drawCube(float s);
void drawCone(float baseRadius, float height);
void drawPineTree(float x, float y, float z);
void drawMoon();


// Set emissive material color for lantern glow
GLfloat lantern_emission[] = {0.8f, 0.6f, 0.2f, 1.0f}; // Warm yellow glow

// No actual light sources needed, only emission material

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
    float move_speed = 5.0f;
    float rotate_speed = 0.05f; // For adjusting lookAt (not implemented in this simple example)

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
        case '+': // Move camera up
        case '=': // For keyboards where '+' is shift+=
            cameraY += move_speed;
            break;
        case '-': // Move camera down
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
	
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL); // Enable color material for lighting to work with glColor3f or vertex colors
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    // Enable normal normalization (helps if scaling is non-uniform)
    glEnable(GL_NORMALIZE);
    glEnable(GL_AUTO_NORMAL);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.529f, 0.808f, 0.922f, 1.0f); // Sky Blue
	
	// Enable Texturing
	//glEnable(GL_TEXTURE_2D);
	
    generateTerrain(); // Generate terrain heights using Perlin Noise
    calculateAveragedNormals();

    initRain();
    setupFog();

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

    initializeLanternPositions();

    generateGrassPositions();
    generateBushPositions();
    generateRockPositions();

	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    return (0); 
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
	gluPerspective(60.0f, 	// FOV-Y = field of view
					(GLfloat)width/ (GLfloat)height, 	// aspect ration
					0.1f,	// near
					1000.0f);	// far
	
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

void drawMoon()
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, moonTextureID);

    GLfloat emission[] = {0.8f, 0.8f, 0.7f, 0.5f};
    glMaterialfv(GL_FRONT, GL_EMISSION, emission);

    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        gluSphere(quad, moonRadius, 36, 36);
    glPopMatrix();

    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);

    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        glColor4f(1.0f, 1.0f, 0.9f, 0.1f);
        gluSphere(quad, moonRadius * 1.1f, 36, 36);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glPopMatrix();

    glDisable(GL_BLEND);

    gluDeleteQuadric(quad);

    // Reset OpenGL states just in case
    glColor3f(1.0f, 1.0f, 1.0f);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);

    glPopAttrib();
}


// Perlin Noise Helper Functions
static float fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

static float lerp(float t, float a, float b) {
    return a + t * (b - a);
}

static float grad(int hash, float x, float y) {
    int h = hash & 15;
    float u = h < 8 ? x : y;
    float v = h < 4 ? y : h == 12 || h == 14 ? x : 0;
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

// Initialize permutation table and gradients for Perlin Noise
void initPerlinNoise() {
    srand(1); // Seed for reproducible noise

    for (int i = 0; i < P_SIZE; ++i) {
        p[i] = i;
        gradients[i][0] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        gradients[i][1] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        float len = sqrtf(gradients[i][0]*gradients[i][0] + gradients[i][1]*gradients[i][1]);
        if (len > 0) {
            gradients[i][0] /= len;
            gradients[i][1] /= len;
        }
    }

    // Shuffle permutation table
    for (int i = 0; i < P_SIZE; ++i) {
        int r = rand() % P_SIZE;
        int temp = p[i];
        p[i] = p[r];
        p[r] = temp;
    }
    for (int i = 0; i < P_SIZE; i++) {
        p[i + P_SIZE] = p[i];
    }
}

// 2D Perlin Noise function
float perlinNoise2D(float x, float y) {
    int X = (int)floorf(x) & 255;
    int Y = (int)floorf(y) & 255;

    x -= floorf(x);
    y -= floorf(y);

    float u = fade(x);
    float v = fade(y);

    int A = p[X] + Y;
    int B = p[X + 1] + Y;

    float res = lerp(v, lerp(u, grad(p[A], x, y),
                                grad(p[B], x - 1, y)),
                       lerp(u, grad(p[A + 1], x, y - 1),
                                grad(p[B + 1], x - 1, y - 1)));
    return (res + 1.0f) / 2.0f; // Normalize to [0, 1]
}

// Function to generate terrain heights using Perlin Noise
void generateTerrain() {
    initPerlinNoise(); // Initialize Perlin noise tables

    float scale = 0.05f; // Controls the "zoom" level of the noise
    float lacunarity = 2.0f; // Frequency multiplier for each octave
    float persistence = 0.5f; // Amplitude multiplier for each octave
    int octaves = 4; // Number of noise layers

    for (int i = 0; i < TERRAIN_SIZE; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            float total = 0;
            float frequency = scale;
            float amplitude = 1.0f;
            float maxAmplitude = 0;

            for (int k = 0; k < octaves; ++k) {
                total += perlinNoise2D((float)i * frequency, (float)j * frequency) * amplitude;
                maxAmplitude += amplitude;
                amplitude *= persistence;
                frequency *= lacunarity;
            }
            terrainHeights[i][j] = (total / maxAmplitude) * MAX_HEIGHT;
        }
    }
}

void calculateAveragedNormals() {
    // 1. Initialize all vertex normals to zero
    for (int i = 0; i < TERRAIN_SIZE; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            vertexNormals[i][j][0] = 0.0f;
            vertexNormals[i][j][1] = 0.0f;
            vertexNormals[i][j][2] = 0.0f;
        }
    }

    // 2. Iterate through each quad (two triangles) and sum their weighted normals to respective vertices
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        for (int j = 0; j < TERRAIN_SIZE - 1; ++j) {
            // Vertices of the current quad:
            // (i, j)       (i+1, j)
            //    +------------+
            //    |            |
            //    |            |
            //    +------------+
            // (i, j+1)   (i+1, j+1)

            // V0 = (i, j)
            float v0x = i * CELL_SIZE;
            float v0y = terrainHeights[i][j];
            float v0z = j * CELL_SIZE;

            // V1 = (i+1, j)
            float v1x = (i + 1) * CELL_SIZE;
            float v1y = terrainHeights[i + 1][j];
            float v1z = j * CELL_SIZE;

            // V2 = (i, j+1)
            float v2x = i * CELL_SIZE;
            float v2y = terrainHeights[i][j + 1];
            float v2z = (j + 1) * CELL_SIZE;

            // V3 = (i+1, j+1)
            float v3x = (i + 1) * CELL_SIZE;
            float v3y = terrainHeights[i + 1][j + 1];
            float v3z = (j + 1) * CELL_SIZE;

            // --- Triangle 1: V0, V2, V1 ---
            float e1x = v2x - v0x;
            float e1y = v2y - v0y;
            float e1z = v2z - v0z;

            float e2x = v1x - v0x;
            float e2y = v1y - v0y;
            float e2z = v1z - v0z;

            // Face normal 1 (cross product E1 x E2)
            float n1x = e1y * e2z - e1z * e2y;
            float n1y = e1z * e2x - e1x * e2z;
            float n1z = e1x * e2y - e1y * e2x;

            float nLength = sqrtf(n1x * n1x + n1y * n1y + n1z * n1z);
            if (nLength > 0.0f) {
                // Normalize face normal
                float nx = n1x / nLength;
                float ny = n1y / nLength;
                float nz = n1z / nLength;

                // Weight by face area (length)
                float weight = nLength;

                // Add weighted normal to triangle vertices
                vertexNormals[i][j][0]     += nx * weight;
                vertexNormals[i][j][1]     += ny * weight;
                vertexNormals[i][j][2]     += nz * weight;

                vertexNormals[i][j+1][0]   += nx * weight;
                vertexNormals[i][j+1][1]   += ny * weight;
                vertexNormals[i][j+1][2]   += nz * weight;

                vertexNormals[i+1][j][0]   += nx * weight;
                vertexNormals[i+1][j][1]   += ny * weight;
                vertexNormals[i+1][j][2]   += nz * weight;
            }

            // --- Triangle 2: V1, V2, V3 ---
            e1x = v3x - v1x;
            e1y = v3y - v1y;
            e1z = v3z - v1z;

            e2x = v2x - v1x;
            e2y = v2y - v1y;
            e2z = v2z - v1z;

            // Face normal 2 (cross product E1 x E2)
            float n2x = e1y * e2z - e1z * e2y;
            float n2y = e1z * e2x - e1x * e2z;
            float n2z = e1x * e2y - e1y * e2x;

            nLength = sqrtf(n2x * n2x + n2y * n2y + n2z * n2z);
            if (nLength > 0.0f) {
                float nx = n2x / nLength;
                float ny = n2y / nLength;
                float nz = n2z / nLength;

                float weight = nLength;

                vertexNormals[i+1][j][0]   += nx * weight;
                vertexNormals[i+1][j][1]   += ny * weight;
                vertexNormals[i+1][j][2]   += nz * weight;

                vertexNormals[i+1][j+1][0] += nx * weight;
                vertexNormals[i+1][j+1][1] += ny * weight;
                vertexNormals[i+1][j+1][2] += nz * weight;

                vertexNormals[i][j+1][0]   += nx * weight;
                vertexNormals[i][j+1][1]   += ny * weight;
                vertexNormals[i][j+1][2]   += nz * weight;
            }
        }
    }

    // 3. Normalize all accumulated vertex normals
    for (int i = 0; i < TERRAIN_SIZE; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            float length = sqrtf(vertexNormals[i][j][0] * vertexNormals[i][j][0] +
                                 vertexNormals[i][j][1] * vertexNormals[i][j][1] +
                                 vertexNormals[i][j][2] * vertexNormals[i][j][2]);
            if (length > 0.0f) {
                vertexNormals[i][j][0] /= length;
                vertexNormals[i][j][1] /= length;
                vertexNormals[i][j][2] /= length;
            } else {
                // Default normal pointing up if length is zero (flat area)
                vertexNormals[i][j][0] = 0.0f;
                vertexNormals[i][j][1] = 1.0f;
                vertexNormals[i][j][2] = 0.0f;
            }
        }
    }
}

void initRain() {
    for(int i=0; i<MAX_RAINDROPS; i++) {
        rainDrops[i].x = ((float)rand()/RAND_MAX)*TERRAIN_SIZE*CELL_SIZE - terrainHalfSize;
        rainDrops[i].y = MAX_HEIGHT + 50.0f; // Start above terrain
        rainDrops[i].z = ((float)rand()/RAND_MAX)*TERRAIN_SIZE*CELL_SIZE - terrainHalfSize;
        rainDrops[i].speed = 10.0f + ((float)rand()/RAND_MAX)*10.0f;
    }
}

void updateRain(float deltaTime) {
    for(int i=0; i<MAX_RAINDROPS; i++) {
        rainDrops[i].y -= rainDrops[i].speed * deltaTime;
        if(rainDrops[i].y < 0.0f) { // respawn above terrain
            rainDrops[i].x = ((float)rand()/RAND_MAX)*TERRAIN_SIZE*CELL_SIZE - terrainHalfSize;
            rainDrops[i].y = MAX_HEIGHT + 50.0f;
            rainDrops[i].z = ((float)rand()/RAND_MAX)*TERRAIN_SIZE*CELL_SIZE - terrainHalfSize;
            rainDrops[i].speed = 10.0f + ((float)rand()/RAND_MAX)*10.0f;
        }
    }
}

void setupLanternLights()
{
    // Example: use GL_LIGHT1, GL_LIGHT2, GL_LIGHT3 for 3 lanterns
    for (int i = 0; i < NUM_LANTERNS; ++i)
    {
        GLfloat lightPos[] = {lanterns[i].x, lanterns[i].y + 1.0f, lanterns[i].z, 1.0f}; // positional light, y+1 to be above ground
        GLfloat lightAmbient[] = {0.1f, 0.08f, 0.05f, 1.0f};  // warm ambient
        GLfloat lightDiffuse[] = {1.0f, 0.85f, 0.5f, 1.0f};  // warm diffuse color
        GLfloat lightSpecular[] = {1.0f, 0.85f, 0.5f, 1.0f}; // warm specular

        GLenum lightId = GL_LIGHT1 + i;  // GL_LIGHT1, GL_LIGHT2, GL_LIGHT3...

        glEnable(lightId);
        glLightfv(lightId, GL_POSITION, lightPos);
        glLightfv(lightId, GL_AMBIENT, lightAmbient);
        glLightfv(lightId, GL_DIFFUSE, lightDiffuse);
        glLightfv(lightId, GL_SPECULAR, lightSpecular);

        // Optional attenuation for realistic light falloff
        glLightf(lightId, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(lightId, GL_LINEAR_ATTENUATION, 0.1f);
        glLightf(lightId, GL_QUADRATIC_ATTENUATION, 0.05f);
    }
}

void initializeLanternPositions() {
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;

    // Lantern 0 at (10, 15)
    lanterns[0].x = 10.0f;
    lanterns[0].z = 15.0f;
    int ix0 = (int)((lanterns[0].x + halfSize) / CELL_SIZE);
    int iz0 = (int)((lanterns[0].z + halfSize) / CELL_SIZE);
    lanterns[0].y = terrainHeights[ix0][iz0];

    // Lantern 1 at (-5, 5)
    lanterns[1].x = -5.0f;
    lanterns[1].z = 5.0f;
    int ix1 = (int)((lanterns[1].x + halfSize) / CELL_SIZE);
    int iz1 = (int)((lanterns[1].z + halfSize) / CELL_SIZE);
    lanterns[1].y = terrainHeights[ix1][iz1];

    // Lantern 2 at (20, -10)
    lanterns[2].x = 20.0f;
    lanterns[2].z = -10.0f;
    int ix2 = (int)((lanterns[2].x + halfSize) / CELL_SIZE);
    int iz2 = (int)((lanterns[2].z + halfSize) / CELL_SIZE);
    lanterns[2].y = terrainHeights[ix2][iz2];
}

void drawGrassTuft(float x, float y, float z, float size, float cameraAngleY)
{
    glPushMatrix();
    glTranslatef(x, y, z);

    // Rotate to face camera on Y axis
    glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);

    // Set green color
    glColor3f(0.1f, 0.7f, 0.1f);

    float halfSize = size / 2.0f;

    // Draw two quads crossing each other (cross billboard)
    glBegin(GL_QUADS);
    
    // First quad
    glVertex3f(-halfSize, 0.0f, 0.0f);
    glVertex3f(halfSize, 0.0f, 0.0f);
    glVertex3f(halfSize, size, 0.0f);
    glVertex3f(-halfSize, size, 0.0f);

    // Second quad perpendicular
    glVertex3f(0.0f, 0.0f, -halfSize);
    glVertex3f(0.0f, 0.0f, halfSize);
    glVertex3f(0.0f, size, halfSize);
    glVertex3f(0.0f, size, -halfSize);

    glEnd();

    glPopMatrix();
}


void drawBush(float x, float y, float z, float radius)
{
    GLUquadric* quad = gluNewQuadric();

    glPushMatrix();
    glTranslatef(x, y, z);

    glColor3f(0.0f, 0.5f, 0.0f); // darker green

    gluSphere(quad, radius, 8, 6);  // low-poly sphere

    glPopMatrix();

    gluDeleteQuadric(quad);
}

void drawRock(float x, float y, float z, float scale)
{
    glPushMatrix();

    glTranslatef(x, y, z);

    // Rotate rock randomly for variety
    float angle = (float)(rand() % 360);
    //
    //glRotatef(angle, 0, 1, 0);

    glScalef(scale, scale * 0.6f, scale); // non-uniform scale to look irregular

    glColor3f(0.4f, 0.4f, 0.4f);

    // Draw cube centered at origin (size 1)
    glBegin(GL_QUADS);

    // Front face
    glVertex3f(-0.5f, 0.0f, 0.5f);
    glVertex3f(0.5f, 0.0f, 0.5f);
    glVertex3f(0.5f, 1.0f, 0.5f);
    glVertex3f(-0.5f, 1.0f, 0.5f);

    // Back face
    glVertex3f(-0.5f, 0.0f, -0.5f);
    glVertex3f(-0.5f, 1.0f, -0.5f);
    glVertex3f(0.5f, 1.0f, -0.5f);
    glVertex3f(0.5f, 0.0f, -0.5f);

    // Left face
    glVertex3f(-0.5f, 0.0f, -0.5f);
    glVertex3f(-0.5f, 0.0f, 0.5f);
    glVertex3f(-0.5f, 1.0f, 0.5f);
    glVertex3f(-0.5f, 1.0f, -0.5f);

    // Right face
    glVertex3f(0.5f, 0.0f, -0.5f);
    glVertex3f(0.5f, 1.0f, -0.5f);
    glVertex3f(0.5f, 1.0f, 0.5f);
    glVertex3f(0.5f, 0.0f, 0.5f);

    // Top face
    glVertex3f(-0.5f, 1.0f, 0.5f);
    glVertex3f(0.5f, 1.0f, 0.5f);
    glVertex3f(0.5f, 1.0f, -0.5f);
    glVertex3f(-0.5f, 1.0f, -0.5f);

    // Bottom face
    glVertex3f(-0.5f, 0.0f, 0.5f);
    glVertex3f(-0.5f, 0.0f, -0.5f);
    glVertex3f(0.5f, 0.0f, -0.5f);
    glVertex3f(0.5f, 0.0f, 0.5f);

    glEnd();

    glPopMatrix();
}

void generateBushPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_BUSHES)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);

        if(ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if(y > WATER_LEVEL + 1.0f) // position is above water
            {
                bushPositions[count].x = x;
                bushPositions[count].y = y;
                bushPositions[count].z = z;
                count++;
            }
        }
    }
}

void generateRockPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_ROCKS)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);

        if(ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if(y > WATER_LEVEL + 1.0f)
            {
                rockPositions[count].x = x;
                rockPositions[count].y = y;
                rockPositions[count].z = z;
                count++;
            }
        }
    }
}

void generateGrassPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_GRASS)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);

        if (ix >= 0 && ix < TERRAIN_SIZE && iz >=0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if (y > WATER_LEVEL + 1.0f) {
                grassPositions[count].x = x;
                grassPositions[count].y = y;
                grassPositions[count].z = z;
                count++;
            }
        }
    }
}

void drawVegetation(float cameraAngleY)
{
    // Draw grass
    for(int i = 0; i < NUM_GRASS; i++)
        //drawGrassTuft(grassPositions[i].x, grassPositions[i].y, grassPositions[i].z, 0.5f, cameraAngleY);

    // Draw bushes
    for(int i = 0; i < NUM_BUSHES; i++)
        drawBush(bushPositions[i].x, bushPositions[i].y, bushPositions[i].z, 0.6f);

    // Draw rocks
    for(int i = 0; i < NUM_ROCKS; i++)
        drawRock(rockPositions[i].x, rockPositions[i].y, rockPositions[i].z, 0.7f);

    for (int i = 0; i < NUM_PINE_TREES; i++)
        drawPineTree(pinePositions[i].x, pinePositions[i].y, pinePositions[i].z);
}

void drawLantern(float x, float y, float z)
{
    GLfloat emission[] = {0.8f, 0.6f, 0.2f, 1.0f}; // warm glowing color
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};

    glPushMatrix();
    glTranslatef(x, y, z);

    // Set emissive material so lantern looks like it emits light itself
    glMaterialfv(GL_FRONT, GL_EMISSION, emission);

    // Draw lantern geometry: cylinder (base), cube (top), or any shape you prefer
    drawCylinder(0.2f, 1.0f); 
    glTranslatef(0.0f, 1.0f, 0.0f); 
    drawCube(0.4f);

    // Reset emission so other objects aren't affected
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);

    glPopMatrix();
}

// Procedurally generate lantern positions like trees
void generateLanterns(int numLanterns, Lantern positions[])
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    for (int i = 0; i < numLanterns; ++i) {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int gridX = (int)((x + halfSize) / CELL_SIZE);
        int gridZ = (int)((z + halfSize) / CELL_SIZE);
        if (gridX >= 0 && gridX < TERRAIN_SIZE && gridZ >= 0 && gridZ < TERRAIN_SIZE) {
            float y = terrainHeights[gridX][gridZ];
            if (y > WATER_LEVEL + 1.0f) { // avoid water
                positions[i].x = x;
                positions[i].y = y;
                positions[i].z = z;
            } else {
                // retry or adjust position for valid placement
                --i;
            }
        } else {
            --i;
        }
    }
}

void drawLanterns(Lantern positions[], int count)
{
    for (int i = 0; i < count; ++i) {
        drawLantern(positions[i].x, positions[i].y, positions[i].z);
    }
}

void drawRain() {
    float terrainHalfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;

    glPushMatrix();
    //glTranslatef(-terrainHalfSize, 0.0f, -terrainHalfSize); // align with terrain center

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);

    glColor4f(0.4f, 0.4f, 0.7f, 0.4f);
    glLineWidth(2.0f);

    glBegin(GL_LINES);
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Start point (raindrop current position)
        glVertex3f(rainDrops[i].x, rainDrops[i].y, rainDrops[i].z);
        // End point (a bit lower on y-axis, simulating falling streak)
        glVertex3f(rainDrops[i].x, rainDrops[i].y - 1.5f, rainDrops[i].z);
    }
    glEnd();

    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);

    glPopMatrix();
}

void setupFog()
{
    GLfloat fogColor[4] = {0.05f, 0.05f, 0.05f, 1.0f};
    glEnable(GL_FOG);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 50.0f);
    glFogf(GL_FOG_END, 150.0f);
    glHint(GL_FOG_HINT, GL_NICEST);
}

void drawCube(float s)
{
    float half = s / 2.0f;

    glBegin(GL_QUADS);
    // Front face
    glNormal3f(0, 0, 1);
    glVertex3f(-half, 0, half);
    glVertex3f(half, 0, half);
    glVertex3f(half, s, half);
    glVertex3f(-half, s, half);

    // Back face
    glNormal3f(0, 0, -1);
    glVertex3f(-half, 0, -half);
    glVertex3f(-half, s, -half);
    glVertex3f(half, s, -half);
    glVertex3f(half, 0, -half);

    // Left face
    glNormal3f(-1, 0, 0);
    glVertex3f(-half, 0, -half);
    glVertex3f(-half, 0, half);
    glVertex3f(-half, s, half);
    glVertex3f(-half, s, -half);

    // Right face
    glNormal3f(1, 0, 0);
    glVertex3f(half, 0, -half);
    glVertex3f(half, s, -half);
    glVertex3f(half, s, half);
    glVertex3f(half, 0, half);

    // Top face
    glNormal3f(0, 1, 0);
    glVertex3f(-half, s, half);
    glVertex3f(half, s, half);
    glVertex3f(half, s, -half);
    glVertex3f(-half, s, -half);

    // Bottom face
    glNormal3f(0, -1, 0);
    glVertex3f(-half, 0, half);
    glVertex3f(-half, 0, -half);
    glVertex3f(half, 0, -half);
    glVertex3f(half, 0, half);
    glEnd();
}

void drawCone(float baseRadius, float height)
{
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Cone: top radius = 0
    gluCylinder(quad, baseRadius, 0.0f, height, 20, 4);

    gluDeleteQuadric(quad);
}

void drawPineTree(float x, float y, float z)
{
    glPushMatrix();
    glTranslatef(x, y, z);

    // Draw trunk - brown cylinder
    glColor3f(0.55f, 0.27f, 0.07f);
    drawCylinder(0.15f, 1.0f);

    // Draw foliage - 3 stacked green cones
    
    float foliageHeight = 0.8f;
    float foliageRadius = 0.7f;
    float spacing = 0.6f;

    glColor3f(0.0f, 0.5f, 0.0f);

    // Bottom cone
    glTranslatef(0, 1.0f, 0);
    drawCone(foliageRadius, foliageHeight);

    // Move up and smaller cone
    glTranslatef(0, spacing, 0);
    drawCone(foliageRadius * 0.7f, foliageHeight);

    // Move up and smallest cone
    glTranslatef(0, spacing, 0);
    drawCone(foliageRadius * 0.4f, foliageHeight);

    glPopMatrix();
}

void drawTrees()
{
    for(int i = 0; i < TERRAIN_SIZE; i += 10) // every 8th grid point
    {
        for(int j = 0; j < TERRAIN_SIZE; j += 15)
        {
            float height = terrainHeights[i][j];
            if(height > WATER_LEVEL + 2.0f) // Draw only on higher ground
            {
                float x = i * CELL_SIZE - TERRAIN_SIZE * CELL_SIZE / 2.0f;
                float y = height;
                float z = j * CELL_SIZE - TERRAIN_SIZE * CELL_SIZE / 2.0f;

                drawTree(x, y, z);
            }
        }
    }
}

void drawCylinder(float radius, float height)
{
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Draw cylinder with base radius = radius, top radius = radius, height = height
    gluCylinder(quad, radius, radius, height, 20, 4);

    gluDeleteQuadric(quad);
}

// Create and draw a basic tree at position (x, y, z)
void drawTree(float x, float y, float z)
{
    GLUquadric *quad = gluNewQuadric();

    glPushMatrix();
    glTranslatef(x, y, z);

    // Rotate cylinder/cone to point upwards along Y axis
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    
    // Draw trunk (brown cylinder)  
    glColor3f(0.55f, 0.27f, 0.07f); // Brown color
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluCylinder(quad, 0.2f, 0.2f, 1.0f, 12, 3);

    // Move to top of trunk
    glTranslatef(0, 0, 1.0f);

    // Draw leaves (green cone)
    glColor3f(0.0f, 0.6f, 0.0f);
    gluCylinder(quad, 0.75f, 0.0f, 1.5f, 12, 3);

    glPopMatrix();
    
    glColor3f(1.0f, 1.0f, 1.0f);

    gluDeleteQuadric(quad);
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

    // Rotate the skybox based on camera's yaw and pitch
    glRotatef(pitch, 1.0f, 0.0f, 0.0f); // Pitch (up/down)
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);   // Yaw (left/right)

    // Disable depth writing so skybox doesn't occlude scene objects
    glDepthMask(GL_FALSE);
	glDisable(GL_LIGHTING); // Temporarily disable lighting
	glEnable(GL_TEXTURE_2D); // Ensure texturing is enabled
    
    // Make skybox large enough to encompass the scene
    float size = 50.0f; // Adjust size based on your scene's scale

    // Draw Front face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_front);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size, -size);
    glEnd();

    // Draw Back face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_back);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( size,  size,  size);
    glEnd();

    // Draw Left face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_left);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-size,  size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size,  size);
    glEnd();

    // Draw Right face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_right);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( size,  size, -size);
    glEnd();

    // Draw Top face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_top);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size,  size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size,  size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size,  size);
    glEnd();

    // Draw Bottom face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_bottom);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size, -size, -size);
    glEnd();

    // Re-enable depth writing for scene objects
    // After drawing ALL skybox faces:
	glEnable(GL_LIGHTING); // Re-enable lighting for the rest of your scene
	//glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // Reset texture environment for lit objects
	glDepthMask(GL_TRUE); // Re-enable depth writing for main scene

    glDisable(GL_TEXTURE_2D); // Ensure texturing is enabled

    // Restore matrix state for drawing scene objects (if you pushed it)
    glPopMatrix();

	// Set up camera
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f); // Up vector

    // Set up lighting
    GLfloat light_position[] = { 100.0f, 200.0f, 100.0f, 0.0f }; // Directional light from top-right
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    // Dim, cool ambient light (bluish-gray)
    GLfloat light_ambient[] = { 0.1f, 0.1f, 0.1f, 1.0f }; 
    // Soft moonlight diffuse color (blue-white)
    GLfloat light_diffuse[] = { 0.3f, 0.3f, 0.5f, 1.0f }; 

    // Reduced specular (optional)
    GLfloat light_specular[] = { 0.15f, 0.15f, 0.15f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

    // Terrain material
    GLfloat material_ambient[] = { 0.02f, 0.04f, 0.06f, 1.0f };
    GLfloat material_diffuse[] = { 0.05f, 0.1f, 0.15f, 1.0f };
    GLfloat material_specular[] = { 0.1f, 0.1f, 0.15f, 1.0f };
    GLfloat material_shininess = 10.0f;
    glMaterialfv(GL_FRONT, GL_AMBIENT, material_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, material_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, material_specular);
    glMaterialf(GL_FRONT, GL_SHININESS, material_shininess);
    
    glPushMatrix();
    // Terrain is centered at (0,0,0) by default, translate it
    glTranslatef(-terrainHalfSize, 0.0f, -terrainHalfSize);

    // Draw the terrain using GL_TRIANGLE_STRIP
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            // Vertex 1: (i, j)
            float x1 = i * CELL_SIZE;
            float y1 = terrainHeights[i][j];
            float z1 = j * CELL_SIZE;

            // Vertex 2: (i+1, j)
            float x2 = (i + 1) * CELL_SIZE;
            float y2 = terrainHeights[i+1][j];
            float z2 = j * CELL_SIZE;

            // Optional: Color based on height
            float height_normalized_1 = y1 / MAX_HEIGHT;
            if (height_normalized_1 < 0.2) glColor3f(0.1f, 0.4f, 0.1f); // Dark green (lowland)
            else if (height_normalized_1 < 0.5) glColor3f(0.2f, 0.6f, 0.2f); // Green
            else if (height_normalized_1 < 0.8) glColor3f(0.5f, 0.4f, 0.2f); // Brown (hill)
            else glColor3f(0.8f, 0.8f, 0.9f); // White/Gray (peak)

            // Use the pre-calculated averaged normal for vertex (i, j)
            glNormal3f(vertexNormals[i][j][0], vertexNormals[i][j][1], vertexNormals[i][j][2]);
            glVertex3f(x1, y1, z1);

            float height_normalized_2 = y2 / MAX_HEIGHT;
            if (height_normalized_2 < 0.2) glColor3f(0.1f, 0.4f, 0.1f);
            else if (height_normalized_2 < 0.5) glColor3f(0.2f, 0.6f, 0.2f);
            else if (height_normalized_2 < 0.8) glColor3f(0.5f, 0.4f, 0.2f);
            else glColor3f(0.8f, 0.8f, 0.9f);

            // Use the pre-calculated averaged normal for vertex (i+1, j)
            glNormal3f(vertexNormals[i+1][j][0], vertexNormals[i+1][j][1], vertexNormals[i+1][j][2]);
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }

    // water

    // Enable blending for transparent water
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Disable lighting to have constant water color or you can enable with different material
    //glDisable(GL_LIGHTING);

    // Set water color with transparency (blueish, semi-transparent)
    glColor4f(0.0f, 0.1f, 0.3f, 0.4f);

    // Render water surface over the terrain grid where terrain is below WATER_LEVEL
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        glBegin(GL_QUADS);
        for (int j = 0; j < TERRAIN_SIZE - 1; ++j) {
            // Check if terrain at these vertices is below water level
            float h0 = terrainHeights[i][j];
            float h1 = terrainHeights[i+1][j];
            float h2 = terrainHeights[i+1][j+1];
            float h3 = terrainHeights[i][j+1];

            // If any corner is below WATER_LEVEL, draw water quad here
            if (h0 < WATER_LEVEL || h1 < WATER_LEVEL || h2 < WATER_LEVEL || h3 < WATER_LEVEL) {
                float x0 = i * CELL_SIZE;
                float x1 = (i + 1) * CELL_SIZE;
                float z0 = j * CELL_SIZE;
                float z1 = (j + 1) * CELL_SIZE;

                // Draw flat quad at water level height
                glVertex3f(x0, WATER_LEVEL, z0);
                glVertex3f(x1, WATER_LEVEL, z0);
                glVertex3f(x1, WATER_LEVEL, z1);
                glVertex3f(x0, WATER_LEVEL, z1);
            }
        }
        glEnd();
    }

    // Re-enable lighting after drawing water
    glEnable(GL_LIGHTING);

    // Disable blending after
    glDisable(GL_BLEND);

    glPopMatrix();

    drawRain();

    drawTrees();

    //setupLanternLights();

    //drawLanterns(lanterns, NUM_LANTERNS);

    float dx = lookAtX - cameraX;
    float dz = lookAtZ - cameraZ;
    float cameraAngleY = atan2f(dx, dz) * (180.0f / 3.14159f);

    // Draw vegetation with camera angle for correct billboard facing
    drawVegetation(cameraAngleY);

    drawMoon();

    // swap the buffers
    SwapBuffers(ghdc);
}


void update(void) {
    waterAnimationTime += 0.02f;  // Adjust speed as needed

    updateRain(0.16f);
}

void uninitialize(void)
{
    // function declarations
    

    // code
	
    if(g_skybox_texture_back)
	{
		glDeleteTextures(1, &g_skybox_texture_back);
		g_skybox_texture_back = 0;
	}
	
	if(g_skybox_texture_front)
	{
		glDeleteTextures(1, &g_skybox_texture_front);
		g_skybox_texture_front = 0;
	}
	
	if(g_skybox_texture_left)
	{
		glDeleteTextures(1, &g_skybox_texture_left);
		g_skybox_texture_left = 0;
	}
	
	if(g_skybox_texture_right)
	{
		glDeleteTextures(1, &g_skybox_texture_right);
		g_skybox_texture_right = 0;
	}
	
	if(g_skybox_texture_top)
	{
		glDeleteTextures(1, &g_skybox_texture_top);
		g_skybox_texture_top = 0;
	}
	
	if(g_skybox_texture_bottom)
	{
		glDeleteTextures(1, &g_skybox_texture_bottom);
		g_skybox_texture_bottom = 0;
	}
    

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
