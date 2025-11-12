/*
3D house
lights
textures
3d
*/

// Perspective
#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>    // For sin/cos in camera movement
#include <time.h>   // For seeding srand()

// OpenGL Header Files
#include <gl/GL.h>
#include <gl/GLU.h>

// Custom Header Files
#include "OGL.h"

// Images
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"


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

// Camera parameters
float cameraPosX = 0.0f;            // Camera's X position in world space
float cameraPosY = 5.0f;            // Camera's Y position in world space (initial height above ocean)
float cameraPosZ = 50.0f;           // Camera's Z position in world space
float cameraAngleX = 0.0f;          // Horizontal rotation angle for camera (yaw)
float cameraAngleY = -30.0f;        // Vertical rotation angle for camera (pitch, looking down slightly)
float moveSpeed = 0.5f;             // Speed of camera movement with WASD
int lastMouseX, lastMouseY;
int mouseLeftDown;

GLuint wallTextureID = 0; // Global scope, initialized to 0 before texture is loaded
GLuint roofTextureID = 0;
GLuint chimneyTextureID = 0;

// Global texture IDs
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;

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

#define NUM_GRASS_BLADES 10000

// Structure to hold each blade's random position and sway offset
typedef struct {
    float x, z;          // Ground plane positions
    float swayOffset;    // Phase offset for animation
} GrassBlade;

GrassBlade grassField[NUM_GRASS_BLADES];

#define NUM_FLOWERS 1000
typedef struct {
    float x, z;
    float swayOffset;
} Flower;

Flower flowerField[NUM_FLOWERS];

float grassAnimationAngle = 0.0f;

GLuint moonTextureID;   // OpenGL texture ID for moon texture
float moonX = 0.0f, moonY = 50.0f, moonZ = -80.0f; // Moon position in scene
float moonRadius = 10.0f; // Radius of moon sphere

int initialize(void);
    void display(void);
    void uninitialize(void);
    void toggleFullscreen(void);
    void update(void);
	void resize(int, int);
void drawSkybox(float size, float camX, float camY, float camZ);
void setupFog();
void drawRain();
void initRain();
void updateRain(float deltaTime);
void initGrassField();
void initFlowerField();
void drawGround();
    void drawGrassField();
    void drawGrassBlade();
    void drawFlower();
    void drawFlowerField();
    void drawMoon();

// Define desired spawn area ranges
float x_min = -50.0f;
float x_max =  50.0f;
float z_min = -50.0f;
float z_max =  50.0f;
float rain_start_height = 30.0f;



int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // local funtions
    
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

        case 'w':
        case 'W':
            cameraPosX += sinRadX * moveSpeed;
            cameraPosZ -= cosRadX * moveSpeed;
            break;
        case 's':
        case 'S':
            cameraPosX -= sinRadX * moveSpeed;
            cameraPosZ += cosRadX * moveSpeed;
            break;
        case 'a':
        case 'A':
            cameraPosX -= cosRadX * moveSpeed;
            cameraPosZ -= sinRadX * moveSpeed;
            break;
        case 'd':
        case 'D':
            cameraPosX += cosRadX * moveSpeed;
            cameraPosZ += sinRadX * moveSpeed;
            break;
        case 'q':
        case 'Q': // Move camera up
            cameraPosY += moveSpeed;
            break;
        case 'e':
        case 'E': // Move camera down
            cameraPosY -= moveSpeed;
            break;
        

        default:
            break;
        }

        break;

    case WM_LBUTTONDOWN: {
            // Left mouse button pressed
            mouseLeftDown = 1;
            lastMouseX = LOWORD(lParam); // Get X coordinate of mouse
            lastMouseY = HIWORD(lParam); // Get Y coordinate of mouse
            // Capture mouse input to continue receiving messages even if mouse moves outside window
            SetCapture(hwnd);
            break;
        }

        case WM_LBUTTONUP: {
            // Left mouse button released
            mouseLeftDown = 0;
            // Release mouse capture
            ReleaseCapture();
            break;
        }

        case WM_MOUSEMOVE: {
            // Mouse moved
            if (mouseLeftDown) {
                int currentMouseX = LOWORD(lParam);
                int currentMouseY = HIWORD(lParam);

                int diffX = currentMouseX - lastMouseX;
                int diffY = currentMouseY - lastMouseY;

                cameraAngleX += diffX * 0.5f;
                cameraAngleY += diffY * 0.5f;

                // Clamp vertical angle to prevent flipping
                if (cameraAngleY > 80.0f) cameraAngleY = 80.0f;
                if (cameraAngleY < -80.0f) cameraAngleY = -80.0f;

                lastMouseX = currentMouseX;
                lastMouseY = currentMouseY;

                InvalidateRect(hwnd, NULL, FALSE); // Request a repaint (sends WM_PAINT message)
            }
            break;
        }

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
	
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL); // Enable color material for lighting to work with glColor3f or vertex colors
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE); // Make vertex colors affect ambient and diffuse light

    // Enable Texturing
    glEnable(GL_TEXTURE_2D);

    GLfloat lightAmbient[]  = {0.1f, 0.1f, 0.15f, 1.0f};   // Dim bluish ambient light
    GLfloat lightDiffuse[]  = {0.4f, 0.4f, 0.6f, 1.0f};    // Soft bluish diffuse light
    GLfloat lightSpecular[] = {0.6f, 0.6f, 0.7f, 1.0f};    // Subtle specular highlights with blue tint

    // Position the light as directional moonlight coming from above and slightly angled
    GLfloat lightPosition[] = {0.0f, 1.0f, 1.0f, 1.0f};    // Directional light (w=0)

    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.2f, 0.2f, 0.3f, 1.0f); // Dark blue background
    
    loadPNGTexture("wall.png", &wallTextureID);
    loadPNGTexture("roof.png", &roofTextureID);
    loadPNGTexture("chimney.png", &chimneyTextureID);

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

    setupFog();
    initRain();
    initGrassField();
    initFlowerField();

	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    return (0); 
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
	gluPerspective(80.0f, 	// FOV-Y = field of view
					(GLfloat)width/ (GLfloat)height, 	// aspect ration
					0.1f,	// near
					1000.0f);	// far
	
}

void display(void)
{
    void DrawSimpleQuad(float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float x4, float y4, float z4,
                      GLfloat nx, GLfloat ny, GLfloat nz);
    void DrawSimpleTriangle(float x1, float y1, float z1,
                        float x2, float y2, float z2,
                        float x3, float y3, float z3,
                        GLfloat nx, GLfloat ny, GLfloat nz);
    void DrawMainWalls();
    void DrawColumn(float x, float y, float z);
    void DrawPitchedRoofSection(float base_width, float base_depth, float peak_height, float roof_height_offset, float z_offset);
    void DrawChimney();
    void DrawDoorWithFrame();
    void DrawWindow(float xPos, float yPos, float zPos, float width, float height);
    void DrawPorch();
    void DrawSteps();
    void ComputeNormal(const GLfloat v1[3], const GLfloat v2[3], const GLfloat v3[3], GLfloat normal[3]);
    void DrawTerrain(float size, int resolution, float heightScale, float textureRepeat);

    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);
	
	// Set it to identity matrix
	glLoadIdentity();
	
    // --- Camera Control (WASD and Mouse combined) ---
    // First, translate the world by the inverse of the camera's position
    glTranslatef(-cameraPosX, -cameraPosY, -cameraPosZ);
    // Then, rotate the world by the inverse of the camera's orientation
    glRotatef(-cameraAngleY, 1.0f, 0.0f, 0.0f); // Invert pitch
    glRotatef(-cameraAngleX, 0.0f, 1.0f, 0.0f); // Invert yaw

    glColor3f(1.0f, 1.0f, 1.0f);
    // Draw skybox centered on camera
    drawSkybox(50.0f, cameraPosX, 10.0f, cameraPosZ);

    // --- Draw the Complex House ---
    glPushMatrix(); // Save the current (camera) matrix

        // **********************************************
        // NEW: Apply a uniform scaling factor to the entire house
        float houseGlobalScale = 1.5f; // Increase this value to make the house even larger
        glScalef(houseGlobalScale, houseGlobalScale, houseGlobalScale);
        // **********************************************

        // All the house drawing calls remain the same, but their output
        // will now be scaled up by 'houseGlobalScale'
        DrawMainWalls();
        DrawPitchedRoofSection(10.0f, 10.0f, 3.0f, 6.0f, 0.0f); // Main roof
        DrawChimney();
        DrawDoorWithFrame();

        // Windows on the front wall
        DrawWindow(-3.0f, 3.0f, 5.01f, 2.0f, 2.0f); // Left window
        DrawWindow( 3.0f, 3.0f, 5.01f, 2.0f, 2.0f); // Right window

        // Window on the left wall
        glPushMatrix();
            glTranslatef(-5.01f, 3.0f, 0.0f);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Rotate to face left
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        // Window on the right wall
        glPushMatrix();
            glTranslatef(5.01f, 3.0f, 0.0f);
            glRotatef(-90.0f, 0.0f, 1.0f, 0.0f); // Rotate to face right
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        // Window on the back wall
        glPushMatrix();
            glTranslatef(0.0f, 3.0f, -5.01f);
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f); // Rotate to face back
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        DrawPorch();
        DrawSteps();

    glPopMatrix(); // Restore the camera matrix

    // If you have a terrain, draw it here
    // Draw a 20x20 units terrain, 50x50 grid, with height scale 2.0 and texture repeated 4 times
    //DrawTerrain(100.0f, 50, 2.0f, 4.0f);
    
    glColor3f(1.0f, 1.0f, 1.0f);
    drawRain();
    drawGrassField();
    drawFlowerField();
    drawMoon();
    drawGround();

    // swap the buffers
    SwapBuffers(ghdc);
}

void DrawTerrain(float size, int resolution, float heightScale, float textureRepeat)
{
    float halfSize = size / 2.0f;
    float step = size / resolution;

    // Function to get height from X,Z coordinates (can be replaced with noise/perlin for realism)
    auto getHeight = [&](float x, float z) -> float {
        return heightScale * (sinf(x * 0.5f) * cosf(z * 0.5f));
    };

    // Compute normal at vertex (simple finite difference)
    auto computeNormal = [&](float x, float z) -> void {
        float hL = getHeight(x - step, z);
        float hR = getHeight(x + step, z);
        float hD = getHeight(x, z - step);
        float hU = getHeight(x, z + step);

        // Vector components of the normal
        float nx = hL - hR;
        float ny = 2.0f;
        float nz = hD - hU;

        float length = sqrtf(nx * nx + ny * ny + nz * nz);
        if(length != 0.0f) {
            nx /= length;
            ny /= length;
            nz /= length;
        }

        glNormal3f(nx, ny, nz);
    };

    glEnable(GL_TEXTURE_2D);
    // Bind your terrain texture before calling this function or inside as needed

    glBegin(GL_QUADS);

    for (int z = 0; z < resolution; ++z) {
        for (int x = 0; x < resolution; ++x) {
            float x0 = -halfSize + x * step;
            float z0 = -halfSize + z * step;
            float x1 = x0 + step;
            float z1 = z0 + step;

            float y00 = getHeight(x0, z0);
            float y10 = getHeight(x1, z0);
            float y11 = getHeight(x1, z1);
            float y01 = getHeight(x0, z1);

            float s0 = (float)x / resolution * textureRepeat;
            float t0 = (float)z / resolution * textureRepeat;
            float s1 = (float)(x + 1) / resolution * textureRepeat;
            float t1 = (float)(z + 1) / resolution * textureRepeat;

            // Bottom-left vertex
            computeNormal(x0, z0);
            glTexCoord2f(s0, t0);
            glVertex3f(x0, y00, z0);

            // Bottom-right vertex
            computeNormal(x1, z0);
            glTexCoord2f(s1, t0);
            glVertex3f(x1, y10, z0);

            // Top-right vertex
            computeNormal(x1, z1);
            glTexCoord2f(s1, t1);
            glVertex3f(x1, y11, z1);

            // Top-left vertex
            computeNormal(x0, z1);
            glTexCoord2f(s0, t1);
            glVertex3f(x0, y01, z1);
        }
    }

    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

// Helper to draw a textured quad with normals
void DrawSimpleQuad(float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float x4, float y4, float z4,
                      GLfloat nx, GLfloat ny, GLfloat nz) {
    glNormal3f(nx, ny, nz);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y1, z1);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x2, y2, z2);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x3, y3, z3);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x4, y4, z4);
}

// Draws a triangle with a single normal for the entire face
void DrawSimpleTriangle(float x1, float y1, float z1,
                        float x2, float y2, float z2,
                        float x3, float y3, float z3,
                        GLfloat nx, GLfloat ny, GLfloat nz) {
    glNormal3f(nx, ny, nz);
    glVertex3f(x1, y1, z1);
    glVertex3f(x2, y2, z2);
    glVertex3f(x3, y3, z3);
}

// Helper: Compute normal vector for a triangle defined by vertices v1, v2, v3
void ComputeNormal(const GLfloat v1[3], const GLfloat v2[3], const GLfloat v3[3], GLfloat normal[3]) {
    // Calculate vectors U = v2 - v1 and V = v3 - v1
    GLfloat U[3], V[3];
    U[0] = v2[0] - v1[0];
    U[1] = v2[1] - v1[1];
    U[2] = v2[2] - v1[2];

    V[0] = v3[0] - v1[0];
    V[1] = v3[1] - v1[1];
    V[2] = v3[2] - v1[2];

    // Cross product U x V
    normal[0] = U[1]*V[2] - U[2]*V[1];
    normal[1] = U[2]*V[0] - U[0]*V[2];
    normal[2] = U[0]*V[1] - U[1]*V[0];

    // Normalize the result
    GLfloat length = sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
    if (length != 0.0f) {
        normal[0] /= length;
        normal[1] /= length;
        normal[2] /= length;
    }
}

// Call once during initialization
void initGrassField()
{
    srand((unsigned int)time(NULL));
    float areaSize = 80.0f; // +/-5 units in x and z
    
    for (int i = 0; i < NUM_GRASS_BLADES; i++)
    {
        grassField[i].x = ((float)rand() / RAND_MAX) * areaSize - areaSize/2.0f;
        grassField[i].z = ((float)rand() / RAND_MAX) * areaSize - areaSize/2.0f;
        grassField[i].swayOffset = ((float)rand() / RAND_MAX) * 3.1415926f * 2.0f; // 0 to 2pi
    }
}

void initFlowerField()
{
    srand((unsigned int)time(NULL));
    float areaSize = 80.0f;
    for (int i = 0; i < NUM_FLOWERS; i++)
    {
        flowerField[i].x = ((float)rand() / RAND_MAX) * areaSize - areaSize / 2.0f;
        flowerField[i].z = ((float)rand() / RAND_MAX) * areaSize - areaSize / 2.0f;
        flowerField[i].swayOffset = ((float)rand() / RAND_MAX) * 6.28319f;
    }
}

void drawFlower()
{
    glPushMatrix();

    // Draw stem using scaling instead of explicit coordinates
    glPushMatrix();
    glColor3f(0.13f, 0.55f, 0.13f); // Dark green
    glTranslatef(0.0f, -0.175f, 0.0f); // Center the stem under flower
    glScalef(0.03f, 0.35f, 1.0f);     // Thin and long rectangle
    glBegin(GL_QUADS);                 // Draw a 1x1 quad centered
        glVertex3f(-0.5f, -0.5f, 0.0f);
        glVertex3f( 0.5f, -0.5f, 0.0f);
        glVertex3f( 0.5f,  0.5f, 0.0f);
        glVertex3f(-0.5f,  0.5f, 0.0f);
    glEnd();
    glPopMatrix();

    // Draw petals using transformations
    int numPetals = 7;
    for(int i = 0; i < numPetals; i++)
    {
        glPushMatrix();
        float angle = i * (360.0f / numPetals);
        glRotatef(angle, 0.0f, 0.0f, 1.0f);
        glTranslatef(0.0f, 0.15f, 0.0f);   // Move petal away from center
        glScalef(0.08f, 0.30f, 1.0f);      // Make petal longer/taller

        // For a loop like int i = 0; i < numPetals; i++
        float t = (float)i / (float)numPetals; // normalized gradient factor (0.0 to 1.0)

        // Interpolate from bright yellow to orange-yellow
        glColor3f(1.0f, 1.0f - 0.3f * t, 0.0f + 0.3f * t); // from (1.0,1.0,0.0) to (1.0,0.7,0.3)


        // Petal as triangle pointing up at origin
        glBegin(GL_TRIANGLES);
            glVertex3f(0.0f, 0.5f, 0.0f);   // Top of petal
            glVertex3f(-0.4f, -0.5f, 0.0f); // Base left
            glVertex3f(0.4f, -0.5f, 0.0f);  // Base right
        glEnd();

        glPopMatrix();
    }

    // Draw center using scaling
    glPushMatrix();
    glColor3f(1.0f, 0.75f, 0.3f);
    glScalef(0.08f, 0.08f, 1.0f); // Center disc slightly larger
    glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0.0f, 0.0f, 0.0f);
        for(int i = 0; i <= 360; i += 36)
            glVertex3f(cos(i * 3.14159f / 180.0f), sin(i * 3.14159f / 180.0f), 0.0f);
    glEnd();
    glPopMatrix();

    glPopMatrix();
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

// Draw a single grass blade
void drawGrassBlade()
{
    //glColor3f(0.0f, 0.8f, 0.0f); // Bright green

    glPushMatrix();

    // Optional: translate, rotate or scale here if needed

    // Draw isosceles triangle for blade
    glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 0.0f, 1.0f);

    // Base dark green
    glColor3f(0.1f, 0.4f, 0.1f);
    glVertex3f(-0.05f, 0.0f, 0.0f);
    glVertex3f(0.05f, 0.0f, 0.0f);

    // Tip light green
    glColor3f(0.5f, 0.9f, 0.4f);
    glVertex3f(0.0f, 0.8f, 0.0f);
    
    glEnd();

    glPopMatrix();
}

// Draw grass blades with animation sway
// Draw grass with turbulence animation    
void drawGrassField()
{
    for (int i = 0; i < NUM_GRASS_BLADES; i++)
    {
        glPushMatrix();

        glTranslatef(grassField[i].x, 0.0f, grassField[i].z);

        // Add turbulence by phase shifting the sway sine wave by swayOffset
        float sway = 20.0f * sin(grassAnimationAngle + grassField[i].swayOffset);
        glRotatef(sway, 0.0f, 0.0f, 1.0f);

        drawGrassBlade();

        glPopMatrix();
    }
}

void drawFlowerField()
{
    for (int i = 0; i < NUM_FLOWERS; i++)
    {
        glPushMatrix();
        glTranslatef(flowerField[i].x, 0.5f, flowerField[i].z);
        float sway = 20.0f * sin(grassAnimationAngle + flowerField[i].swayOffset);
        glRotatef(sway, 0.0f, 0.0f, 1.0f);
        drawFlower();
        glPopMatrix();
    }
}

void drawRain() {
    glPushMatrix();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);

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

// --- Complex House Components ---

void DrawMainWalls() {
    // Bind wall texture
    glBindTexture(GL_TEXTURE_2D, wallTextureID);

    // Set material properties for walls
    GLfloat matAmbient[] = {0.85f, 0.85f, 0.8f, 1.0f};
    GLfloat matDiffuse[] = {0.85f, 0.85f, 0.8f, 1.0f};
    GLfloat matSpecular[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat matShininess = 10.0f;
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);

    glBegin(GL_QUADS);
        // Front Wall (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(5.0f, 6.0f, 5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 6.0f, 5.0f);

        // Back Wall (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 6.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(5.0f, 6.0f, -5.0f);

        // Right Wall (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(5.0f, 6.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(5.0f, 6.0f, 5.0f);

        // Left Wall (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 6.0f, 5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 6.0f, -5.0f);
    glEnd();

    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);
}

void DrawPitchedRoofSection(float base_width, float base_depth, float peak_height, float roof_height_offset, float z_offset) {
    // Bind the roof texture
    glBindTexture(GL_TEXTURE_2D, roofTextureID);

    glColor3f(0.6f, 0.2f, 0.1f); // Fallback color if texture off

    float half_width = base_width / 2.0f;
    float half_depth = base_depth / 2.0f;

    GLfloat frontLeft[3]  = {-half_width, roof_height_offset,  half_depth + z_offset};
    GLfloat frontRight[3] = { half_width, roof_height_offset,  half_depth + z_offset};
    GLfloat backLeft[3]   = {-half_width, roof_height_offset, -half_depth + z_offset};
    GLfloat backRight[3]  = { half_width, roof_height_offset, -half_depth + z_offset};
    GLfloat peak[3]       = {0.0f, roof_height_offset + peak_height, z_offset};

    GLfloat normal[3];

    glBegin(GL_TRIANGLES);
        // Front slope
        ComputeNormal(frontLeft, frontRight, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(frontLeft);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(frontRight);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);

        // Back slope
        ComputeNormal(backRight, backLeft, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(backRight);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(backLeft);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);

        // Left gable
        ComputeNormal(backLeft, frontLeft, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(backLeft);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(frontLeft);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);

        // Right gable
        ComputeNormal(frontRight, backRight, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(frontRight);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(backRight);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);
    glEnd();

    // Unbind the texture to avoid unintended usage later
    glBindTexture(GL_TEXTURE_2D, 0);
}

void DrawChimney() 
{
    glColor3f(1.0f, 1.0f, 1.0f); // Use white so texture colors show accurately
    glBindTexture(GL_TEXTURE_2D, chimneyTextureID); // Bind brick texture

    glPushMatrix();
        glTranslatef(3.0f, 6.0f, -4.0f); // Position on the roof
        glScalef(0.8f, 2.0f, 0.8f);      // Scale for chimney size

        glBegin(GL_QUADS);
            // Front
            glNormal3f(0.0f, 0.0f, 1.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 1.0f, 0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 1.0f, 0.5f);

            // Back
            glNormal3f(0.0f, 0.0f, -1.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f, 1.0f,-0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f, 1.0f,-0.5f);

            // Right
            glNormal3f(1.0f, 0.0f, 0.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(0.5f, 1.0f,-0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(0.5f, 1.0f, 0.5f);

            // Left
            glNormal3f(-1.0f, 0.0f, 0.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f, 1.0f, 0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 1.0f,-0.5f);

            // Top
            glNormal3f(0.0f, 1.0f, 0.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 1.0f, 0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 1.0f, 0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 1.0f,-0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 1.0f,-0.5f);
        glEnd();
    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0); // Unbind texture
}

void DrawDoorWithFrame() {
    // Draw Door itself
    glColor3f(0.55f, 0.33f, 0.1f); // Richer brown for door
    
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.01f); // Slightly in front of the wall

        glBegin(GL_QUADS);
            // Front face with normal for lighting
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-1.0f, 0.0f, 0.0f,
                            1.0f, 0.0f, 0.0f,
                            1.0f, 3.0f, 0.0f,
                           -1.0f, 3.0f, 0.0f, 
                            0.0f, 0.0f, 1.0f);
        glEnd();

        // Optional: add door panel lines for detail (vertical and horizontal)
        glColor3f(0.36f, 0.21f, 0.05f); // Darker panel lines
        glLineWidth(2.0f);
        glBegin(GL_LINES);
            // Vertical panel lines
            glVertex3f(-0.3f, 0.5f, 0.01f);
            glVertex3f(-0.3f, 2.5f, 0.01f);

            glVertex3f(0.3f, 0.5f, 0.01f);
            glVertex3f(0.3f, 2.5f, 0.01f);

            // Horizontal panel lines
            glVertex3f(-0.8f, 1.0f, 0.01f);
            glVertex3f(0.8f, 1.0f, 0.01f);

            glVertex3f(-0.8f, 2.0f, 0.01f);
            glVertex3f(0.8f, 2.0f, 0.01f);
        glEnd();
    glPopMatrix();


    // Draw Door frame
    glColor3f(0.35f, 0.18f, 0.07f); // Darker brown frame

    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.02f); // Slightly in front, to avoid z-fighting

        glBegin(GL_QUADS);
            // Top frame with lighting normal
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-1.2f, 3.0f, 0.0f,
                            1.2f, 3.0f, 0.0f,
                            1.2f, 3.2f, 0.0f,
                           -1.2f, 3.2f, 0.0f,
                            0.0f, 0.0f, 1.0f);

            // Left frame side
            DrawSimpleQuad(-1.2f, 0.0f, 0.0f,
                           -1.0f, 0.0f, 0.0f,
                           -1.0f, 3.2f, 0.0f,
                           -1.2f, 3.2f, 0.0f,
                            0.0f, 0.0f, 1.0f);

            // Right frame side
            DrawSimpleQuad(1.0f, 0.0f, 0.0f,
                           1.2f, 0.0f, 0.0f,
                           1.2f, 3.2f, 0.0f,
                           1.0f, 3.2f, 0.0f,
                            0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();
}

void DrawWindow(float xPos, float yPos, float zPos, float width, float height) {
    glPushMatrix();
    glTranslatef(xPos, yPos, zPos); // Position the window

    // Draw glass pane with subtle color variation and lighting
    glColor3f(0.7f, 0.8f, 0.9f); // Light blue for glass
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        DrawSimpleQuad(-width/2, -height/2, 0.01f,
                        width/2, -height/2, 0.01f,
                        width/2, height/2, 0.01f,
                       -width/2, height/2, 0.01f,
                        0.0f, 0.0f, 1.0f);
    glEnd();

    // Window Frame: add small shading difference
    glColor3f(0.35f, 0.18f, 0.0f); // Darker brown for frame
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        // Top frame
        DrawSimpleQuad(-width/2 - 0.1f, height/2, 0.02f,
                        width/2 + 0.1f, height/2, 0.02f,
                        width/2 + 0.1f, height/2 + 0.1f, 0.02f,
                       -width/2 - 0.1f, height/2 + 0.1f, 0.02f,
                        0.0f, 0.0f, 1.0f);
        // Bottom frame
        DrawSimpleQuad(-width/2 - 0.1f, -height/2 - 0.1f, 0.02f,
                        width/2 + 0.1f, -height/2 - 0.1f, 0.02f,
                        width/2 + 0.1f, -height/2, 0.02f,
                       -width/2 - 0.1f, -height/2, 0.02f,
                        0.0f, 0.0f, 1.0f);
        // Left frame
        DrawSimpleQuad(-width/2 - 0.1f, -height/2 - 0.1f, 0.02f,
                       -width/2,          -height/2 - 0.1f, 0.02f,
                       -width/2,          height/2 + 0.1f,  0.02f,
                       -width/2 - 0.1f,   height/2 + 0.1f,  0.02f,
                        0.0f, 0.0f, 1.0f);
        // Right frame
        DrawSimpleQuad(width/2, -height/2 - 0.1f, 0.02f,
                       width/2 + 0.1f, -height/2 - 0.1f, 0.02f,
                       width/2 + 0.1f, height/2 + 0.1f, 0.02f,
                       width/2, height/2 + 0.1f, 0.02f,
                        0.0f, 0.0f, 1.0f);
    glEnd();

    // Mullions: vertical and horizontal dividers in darker shade
    glColor3f(0.2f, 0.1f, 0.0f);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        // Vertical mullion
        DrawSimpleQuad(-0.05f, -height/2, 0.03f,
                       0.05f,  -height/2, 0.03f,
                       0.05f,   height/2, 0.03f,
                      -0.05f,   height/2, 0.03f,
                       0.0f, 0.0f, 1.0f);
        // Horizontal mullion
        DrawSimpleQuad(-width/2, -0.05f, 0.03f,
                        width/2, -0.05f, 0.03f,
                        width/2,  0.05f, 0.03f,
                       -width/2,  0.05f, 0.03f,
                        0.0f, 0.0f, 1.0f);
    glEnd();

    glPopMatrix();
}

void drawGround() {
    glColor3f(0.1f, 0.5f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-40, 0, -40);
    glVertex3f(40, 0, -40);
    glVertex3f(40, 0, 40);
    glVertex3f(-40, 0, 40);
    glEnd();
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

// Helper to draw a column at specified position
void DrawColumn(float x, float y, float z) {
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(0.3f, 3.0f, 0.3f);
        glBegin(GL_QUADS);
            // Front
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-0.5f, 0.0f, 0.5f,
                           0.5f, 0.0f, 0.5f,
                           0.5f, 1.0f, 0.5f,
                          -0.5f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f);

            // Back
            glNormal3f(0.0f, 0.0f, -1.0f);
            DrawSimpleQuad(0.5f, 0.0f, -0.5f,
                          -0.5f, 0.0f, -0.5f,
                          -0.5f, 1.0f, -0.5f,
                           0.5f, 1.0f, -0.5f, 0.0f, 0.0f, -1.0f);

            // Right
            glNormal3f(1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(0.5f, 0.0f, 0.5f,
                           0.5f, 0.0f, -0.5f,
                           0.5f, 1.0f, -0.5f,
                           0.5f, 1.0f, 0.5f, 1.0f, 0.0f, 0.0f);

            // Left
            glNormal3f(-1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(-0.5f, 0.0f, -0.5f,
                          -0.5f, 0.0f, 0.5f,
                          -0.5f, 1.0f, 0.5f,
                          -0.5f, 1.0f, -0.5f, -1.0f, 0.0f, 0.0f);
        glEnd();
    glPopMatrix();
}

void DrawPorch() {
    // Porch base: concrete/stone with shading
    glColor3f(0.6f, 0.6f, 0.65f); // Bluish gray
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 6.5f);
        glScalef(4.0f, 0.2f, 2.0f);

        glBegin(GL_QUADS);
            // Top surface
            glNormal3f(0.0f, 1.0f, 0.0f);
            DrawSimpleQuad(-0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, -0.5f,
                          -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f);

            // Bottom surface
            glNormal3f(0.0f, -1.0f, 0.0f);
            DrawSimpleQuad(-0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, -0.5f,
                          -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f);

            // Front face
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
                          -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f);

            // Back face
            glNormal3f(0.0f, 0.0f, -1.0f);
            DrawSimpleQuad(0.5f, -0.5f, -0.5f,
                           -0.5f, -0.5f, -0.5f,
                           -0.5f, 0.5f, -0.5f,
                           0.5f, 0.5f, -0.5f, 0.0f, 0.0f, -1.0f);

            // Right face
            glNormal3f(1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, -0.5f,
                           0.5f, 0.5f, -0.5f,
                           0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f);

            // Left face
            glNormal3f(-1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(-0.5f, -0.5f, -0.5f,
                           -0.5f, -0.5f, 0.5f,
                           -0.5f, 0.5f, 0.5f,
                           -0.5f, 0.5f, -0.5f, -1.0f, 0.0f, 0.0f);
        glEnd();
    glPopMatrix();

    // Porch columns
    glColor3f(0.95f, 0.95f, 0.95f);
    //DrawColumn(-2.0f, 0.0f, 7.5f);
    //DrawColumn(2.0f, 0.0f, 7.5f);

    // Porch roof
    glColor3f(0.6f, 0.2f, 0.1f);
    glPushMatrix();
        glTranslatef(0.0f, 3.0f, 7.5f);
        glScalef(4.5f, 0.1f, 2.5f);
        glBegin(GL_QUADS);
            // Top surface
            glNormal3f(0.0f, 1.0f, 0.0f);
            //DrawSimpleQuad(-0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, -0.5f,
            //              -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f);
            // Front side (simplified)
            glNormal3f(0.0f, 0.0f, 1.0f);
            //DrawSimpleQuad(-0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
            //              -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();
}

void DrawSteps() {
    glColor3f(0.4f, 0.4f, 0.4f); // Darker gray for steps
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.0f); // Base position

        // First step
        glPushMatrix();
            glTranslatef(0.0f, 0.0f, 0.5f);
            glScalef(2.5f, 0.2f, 1.0f);
            glBegin(GL_QUADS);
                DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f); // Top
                DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f); // Front
            glEnd();
        glPopMatrix();

        // Second step
        glPushMatrix();
            glTranslatef(0.0f, 0.2f, 1.5f);
            glScalef(2.0f, 0.2f, 1.0f);
            glBegin(GL_QUADS);
                DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f); // Top
                DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f); // Front
            glEnd();
        glPopMatrix();

    glPopMatrix();
}

void update(void)
{
    updateRain(0.16f);

    grassAnimationAngle += 0.01f;
    if (grassAnimationAngle > 360.0f)
        grassAnimationAngle -= 360.0f;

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

    if(wallTextureID)
    {
        glDeleteTextures(1, &wallTextureID);
        wallTextureID = 0;
    }

    if(roofTextureID)
    {
        glDeleteTextures(1, &roofTextureID);
        roofTextureID = 0;
    }

    if(chimneyTextureID)
    {
        glDeleteTextures(1, &chimneyTextureID);
        chimneyTextureID = 0;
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
