// Perspective

#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>   // For seeding srand()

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

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define GL_CLAMP_TO_EDGE 0x812F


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

// Rotation angles
float angleCube = 0.0f;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// r,g,b,a
GLfloat lightAmbient[]  = {0.1f, 0.1f, 0.15f, 1.0f};   // Dim bluish ambient light
GLfloat lightDiffuse[]  = {0.4f, 0.4f, 0.6f, 1.0f};    // Soft bluish diffuse light
GLfloat lightSpecular[] = {0.6f, 0.6f, 0.7f, 1.0f};    // Subtle specular highlights with blue tint

// Position the light as directional moonlight coming from above and slightly angled
GLfloat lightPosition[] = {0.0f, 1.0f, 1.0f, 0.0f};    // Directional light (w=0)

// Globals
float growth = 1.0f;
int maxDepth = 7;
float swayAngle = 0.0f;
int pauseGrowth = 0;
float cameraAngle = 30.0f;
float cameraDistance = 20.0f;

// Global texture IDs
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;

BOOL bLight = FALSE;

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
float moonX = 0.0f, moonY = 50.0f, moonZ = 80.0f; // Moon position in scene
float moonRadius = 10.0f; // Radius of moon sphere

BOOL loadPNGTexture(const char* filename, GLuint* out_textureID);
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
				glEnable(GL_LIGHTING);
            }
            else
            {              
                bLight = FALSE;
				glDisable(GL_LIGHTING);
            }
        
		break;
		
		case 'p': // pause/resume growth
            pauseGrowth = !pauseGrowth;
            break;
        case 'a': // rotate camera left
            cameraAngle -= 5;
            break;
        case 'd': // rotate camera right
            cameraAngle += 5;
            break;
        case 'w': // zoom in
            cameraDistance -= 1;
            if (cameraDistance < 5) cameraDistance = 5;
            break;
        case 's': // zoom out
            cameraDistance += 1;
            if (cameraDistance > 50) cameraDistance = 50;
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
	
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Sky blue background
	
	// Light Configuration
	glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);	// light float array, ambient lighting
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);	// diffused lighting
	glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);	// light position
	glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
    
	glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
	
	//glEnable(GL_BLEND);
	//glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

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
	void drawGround();
	void drawTriangleLeaf(float size);
	void drawBranch(float length, float width, int depth);
	void buildShadowMatrix(GLfloat shadowMat[4][4], GLfloat groundplane[4], GLfloat lightpos[4]);
	void drawShadowBranch(float length, float width, int depth);
		
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Set camera
    float camX = cameraDistance * sin(cameraAngle * M_PI / 180.0f);
    float camZ = cameraDistance * cos(cameraAngle * M_PI / 180.0f);
    //gluLookAt(5, 10, 30, 0, 5, 0, 0, 1, 0);
	gluLookAt(camX, 10, camZ, 0, 5, 0, 0, 1, 0);

    glColor3f(1.0f, 1.0f, 1.0f);
    // Draw skybox centered on camera
    drawSkybox(50.0f, camX, 10.0f, camZ);

    drawGround();

    // Lighting position
    GLfloat lightPos[4] = {10.0f, 20.0f, 10.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // Build shadow matrix
    GLfloat groundPlane[4] = {0.0f, 1.0f, 0.0f, 0.0f}; // y = 0
    GLfloat shadowMat[4][4];
    buildShadowMatrix(shadowMat, groundPlane, lightPos);

    // Draw main tree
    glPushMatrix();
    float branchLength = 3.0f * fminf(growth, 1.0f);
    float branchWidth = 0.5f;
    glTranslatef(0, 0.1f, 0);
    drawBranch(branchLength, branchWidth, 1);
    glPopMatrix();

    // Draw shadow of tree
    
    glPushMatrix();
    glMultMatrixf((GLfloat*)shadowMat);
    glTranslatef(0.0f, 0.01f, 0.0f); // avoid z-fighting

	glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_LIGHTING);               // No lighting for shadow
	
    glColor4f(0.0f, 0.0f, 0.0f, 0.0f);          // Solid black shadow
     drawShadowBranch(branchLength, branchWidth, 1);
    
	glEnable(GL_LIGHTING);
	glEnable(GL_COLOR_MATERIAL); // if you use it elsewhere
	
    glPopMatrix();
	

    drawRain();
    drawGrassField();
    drawFlowerField();
    
    drawMoon();

    SwapBuffers(ghdc);  // Win32 buffer swap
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

    // Enable blending for translucency of god rays
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
    // Translate to moon position
    glTranslatef(moonX, moonY, moonZ);

    // Align beams roughly toward the tree base at (0,0,0)
    float dirX = -moonX + 0.0f;
    float dirY = -moonY + 15.0f;
    float dirZ = -moonZ + 20.0f;

    float yaw = atan2(dirX, dirZ) * 180.0f / M_PI;
    float lenXZ = sqrt(dirX * dirX + dirZ * dirZ);
    float pitch = atan2(dirY, lenXZ) * 180.0f / M_PI;

    glRotatef(yaw, 0, 1, 0);      // rotate around Y axis
    glRotatef(-pitch, 1, 0, 0);   // rotate around X axis to point down

    int numRays = 10;
    float spreadAngle = 50.0f;
    float rayLength = moonRadius * 20.0f; // scale with radius

    for (int i = 0; i < numRays; i++) {
        glPushMatrix();
        float currentAngle = (i - numRays / 2) * (spreadAngle / numRays);
        glRotatef(currentAngle, 0, 0, 1);

        glColor4f(0.8f, 0.85f, 1.0f, 0.09f);  // Soft pale blue-white translucent

        GLUquadric* quad = gluNewQuadric();
        gluCylinder(quad, moonRadius * 0.7f, 1.0f, rayLength, 10, 1);
        gluDeleteQuadric(quad);

        glPopMatrix();
    }

    glPopMatrix();

glDisable(GL_BLEND);


    // Clean up quadric object
    gluDeleteQuadric(quad);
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

void drawTriangleLeaf(float size) {
    glBegin(GL_TRIANGLES);
    glVertex3f(0, 0, 0);
    glVertex3f(size / 2, size, 0);
    glVertex3f(size, 0, 0);
    glEnd();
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


void drawBranch(float length, float width, int depth) {
    if (depth > maxDepth) {
        // Draw a leaf with fixed size, no rotation
        glPushMatrix();
        float leafSize = 0.8f; // fixed leaf size
        glColor3f(0.0f, 0.8f, 0.0f); // fixed green color
        drawTriangleLeaf(leafSize);
        glPopMatrix();
        return;
    }

    // Set branch color brown gradient (darker near trunk)
    float brownFactor = 1.0f - (depth / (float)maxDepth);
    glColor3f(0.4f * brownFactor, 0.2f * brownFactor, 0.0f);

    // Draw branch as a quad
    glBegin(GL_QUADS);
    glVertex3f(-width / 2, 0, 0);
    glVertex3f(width / 2, 0, 0);
    glVertex3f(width / 2, length, 0);
    glVertex3f(-width / 2, length, 0);
    glEnd();

    // Move to branch top
    glTranslatef(0, length, 0);

    // Add sway rotation only for depth > 1
    if (depth > 1) {
        float sway = sin(swayAngle + depth) * 5.0f; // sway amplitude 5 degrees
        glRotatef(sway, 0, 0, 1);
    }

    // Fixed angles and length factor
    float angle1 = 25.0f;
    float angle2 = -25.0f;

    float lenFactor = 0.85f;

    float newLength = length * lenFactor;
    float newWidth = width * 0.7f;

    glPushMatrix();
    glRotatef(angle1, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();

    glPushMatrix();
    glRotatef(angle2, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();
}

void drawShadowBranch(float length, float width, int depth) {
    if (depth > maxDepth) {
        // Draw a leaf with fixed size, no rotation
        glPushMatrix();
        float leafSize = 0.8f; // fixed leaf size
        glColor3f(0.0f, 0.0f, 0.0f); // fixed green color
        drawTriangleLeaf(leafSize);
        glPopMatrix();
        return;
    }

    // Set branch color brown gradient (darker near trunk)
    float brownFactor = 1.0f - (depth / (float)maxDepth);
    glColor3f(0.0f, 0.0f, 0.0f); // fixed green color

    // Draw branch as a quad
    glBegin(GL_QUADS);
    glVertex3f(-width / 2, 0, 0);
    glVertex3f(width / 2, 0, 0);
    glVertex3f(width / 2, length, 0);
    glVertex3f(-width / 2, length, 0);
    glEnd();

    // Move to branch top
    glTranslatef(0, length, 0);

    // Add sway rotation only for depth > 1
    if (depth > 1) {
        float sway = sin(swayAngle + depth) * 5.0f; // sway amplitude 5 degrees
        glRotatef(sway, 0, 0, 1);
    }

    // Fixed angles and length factor
    float angle1 = 25.0f;
    float angle2 = -25.0f;

    float lenFactor = 0.85f;

    float newLength = length * lenFactor;
    float newWidth = width * 0.7f;

    glPushMatrix();
    glRotatef(angle1, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();

    glPushMatrix();
    glRotatef(angle2, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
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

void buildShadowMatrix(GLfloat shadowMat[4][4], GLfloat groundplane[4], GLfloat lightpos[4])
{
    GLfloat dot = groundplane[0] * lightpos[0] +
                  groundplane[1] * lightpos[1] +
                  groundplane[2] * lightpos[2] +
                  groundplane[3] * lightpos[3];

    shadowMat[0][0] = dot - lightpos[0] * groundplane[0];
    shadowMat[1][0] = 0.0f - lightpos[0] * groundplane[1];
    shadowMat[2][0] = 0.0f - lightpos[0] * groundplane[2];
    shadowMat[3][0] = 0.0f - lightpos[0] * groundplane[3];

    shadowMat[0][1] = 0.0f - lightpos[1] * groundplane[0];
    shadowMat[1][1] = dot - lightpos[1] * groundplane[1];
    shadowMat[2][1] = 0.0f - lightpos[1] * groundplane[2];
    shadowMat[3][1] = 0.0f - lightpos[1] * groundplane[3];

    shadowMat[0][2] = 0.0f - lightpos[2] * groundplane[0];
    shadowMat[1][2] = 0.0f - lightpos[2] * groundplane[1];
    shadowMat[2][2] = dot - lightpos[2] * groundplane[2];
    shadowMat[3][2] = 0.0f - lightpos[2] * groundplane[3];

    shadowMat[0][3] = 0.0f - lightpos[3] * groundplane[0];
    shadowMat[1][3] = 0.0f - lightpos[3] * groundplane[1];
    shadowMat[2][3] = 0.0f - lightpos[3] * groundplane[2];
    shadowMat[3][3] = dot - lightpos[3] * groundplane[3];
}


void update(void)
{
	
	if (!pauseGrowth) {
        growth += 0.001f;
        if (growth > 1.0f) growth = 1.0f;
    }
	
    updateRain(0.16f);

    grassAnimationAngle += 0.01f;
    if (grassAnimationAngle > 360.0f)
        grassAnimationAngle -= 360.0f;

	swayAngle += 0.05f;
        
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
