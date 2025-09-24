// Perspective

#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h> // For sin/cos if you want smoother animation
#include <time.h>
#include <vector>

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

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"


#define FONT_BITMAP_SIZE 512
unsigned char fontBitmap[FONT_BITMAP_SIZE * FONT_BITMAP_SIZE];

#define NUM_CLOTH_VERTS 20

GLuint fontTexture;
stbtt_bakedchar cdata[96]; // ASCII 32..126
stbtt_aligned_quad q;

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
float angleTriangle = 0.0f;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// Texture related global variables
GLuint texture_smiley;

// Material colors (examples)
GLfloat brown[]   = {0.6f, 0.4f, 0.2f, 1.0f};
GLfloat blue[]    = {0.1f, 0.1f, 0.7f, 1.0f};
GLfloat red[]     = {0.7f, 0.1f, 0.1f, 1.0f};
GLfloat green[]   = {0.1f, 0.7f, 0.1f, 1.0f};
GLfloat white[]   = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat yellow[]  = {0.9f, 0.9f, 0.0f, 1.0f};
GLfloat grey[]    = {0.5f, 0.5f, 0.5f, 1.0f};
GLfloat shiny[]   = {100.0f}; // High shininess for specular highlights
GLfloat dull[]    = {10.0f};  // Low shininess for matte surfaces


// Lighting properties (can be adjusted)
GLfloat light_position[] = {0.0f, 10.0f, 1.0f, 1.0f}; // Positional light (w=1)
GLfloat light_ambient[]  = {0.2f, 0.2f, 0.2f, 1.0f};
GLfloat light_diffuse[]  = {0.8f, 0.8f, 0.8f, 1.0f};
GLfloat light_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};

GLUquadricObj *quadric; // Declare a global quadric

struct Vec3 {
    float x, y, z;
    Vec3(float x=0, float y=0, float z=	0): x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3& v) const { return Vec3(x+v.x, y+v.y, z+v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x-v.x, y-v.y, z-v.z); }
    Vec3 operator*(float s) const { return Vec3(x*s, y*s, z*s); }
    Vec3& operator+=(const Vec3& v) { x+=v.x; y+=v.y; z+=v.z; return *this; }
	Vec3& operator-=(const Vec3& v) {
        x -= v.x; y -= v.y; z -= v.z;
        return *this;
    }
};

struct Particle {
    Vec3 pos, prevPos, acceleration;
    bool fixed;
    Particle(float x, float y, float z): pos(x,y,z), prevPos(x,y,z), acceleration(0,0,0), fixed(false) {}
    void addForce(const Vec3& f) { if(!fixed) acceleration += f; }
    void timeStep(float dt) {
        if (fixed) return;
        Vec3 temp = pos;
        pos += (pos - prevPos) + acceleration * (dt*dt);
        prevPos = temp;
        acceleration = Vec3(0,0,0);
    }
};

const int N = 20, M = 20;
Particle* cloth[N][M];


void initCloth();
void satisfyConstraint(Particle* p1, Particle* p2, float restLen);
void simulate(float dt);

// Camera/Viewpoint variables
float cameraX = 0.0f, cameraY = 3.0f, cameraZ = 10.0f;
float lookAtX = 0.0f, lookAtY = 1.0f, lookAtZ = 0.0f;

// Texture IDs (placeholders)
GLuint backWallTextureID;
GLuint windowTextureID;
GLuint clothTextureID;
GLuint rightWallTextureID;
GLuint leftWallTextureID;
GLuint ceilingTextureID;
GLuint floorTextureID;
GLuint bedTextureID;
GLuint rugTextureID;
GLuint motherTextureID;
GLuint fatherTextureID;
// ... more texture IDs for other objects

void renderText(float x, float y, const char* text);
void drawKidsDigitalClockUpdated();
int initialize(void);
    void display(void);
    void uninitialize(void);
    void toggleFullscreen(void);
    void update(void);
	void resize(int, int);
    void drawDesk();
    void initFont(const char* fontFilePath);
    void drawTeddyBear();
    void drawWindow(float x, float y, float z, float width, float height, GLuint windowTextureID);
    void drawRoom();
    void drawBed();
    void drawCube();
    void drawKidsCupboard();
    void drawClothWaving(float x, float y, float z, float width, float height, float t, GLuint clothTextureID);
    void drawKidsCeilingFan();
    void drawToyCar();
    void drawSteelBar(float x, float y, float z,
        float length, float radius,
        int slices, int stacks);
    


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
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.7f, 0.7f, 1.0f, 1.0f); // Light blue background
	
	// Enable Texturing
	glEnable(GL_TEXTURE_2D);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    //glEnable(GL_COLOR_MATERIAL); // Allows glColor to set material properties
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glEnable(GL_NORMALIZE); // Ensures normals are unit length after scaling

    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

    // Material properties (optional, but recommended)
    GLfloat mat_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat mat_shininess[] = {50.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);
    /* SPOT LIGHT 
    // Enable lighting and light 0
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    // Set spotlight position (x, y, z, w=1.0 for positional light)
    GLfloat spotlightPos[] = {5.0f, 5.0f, 5.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, spotlightPos);

    // Set spotlight direction (pointing downwards along negative Y axis)
    GLfloat spotlightDir[] = {-1.0f, -1.0f, -1.0f};
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, spotlightDir);

    // Set spotlight cutoff angle (in degrees, max 90 or 180 for no cutoff)
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, 40.0f); // 30 degree spotlight cone

    // Set spotlight exponent (controls concentration, higher is tighter focus)
    glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, 20.0f);

    // Set attenuation factors (constant, linear, quadratic)
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.05f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.01f);

    // Set light color components (ambient, diffuse, specular)
    GLfloat ambientLight[] = {0.1f, 0.1f, 0.1f, 1.0f};
    GLfloat diffuseLight[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat specularLight[] = {1.0f, 1.0f, 1.0f, 1.0f};

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);
    */

    quadric = gluNewQuadric(); // Create the quadric object
    gluQuadricNormals(quadric, GLU_SMOOTH); // Smooth normals for spheres/cylinders
    gluQuadricDrawStyle(quadric, GLU_FILL);
	
    // Load textures
    // Make sure to have these image files in your project directory
    loadPNGTexture("wallpaper.png", &backWallTextureID);
    loadPNGTexture("windowTexture.png", &windowTextureID);
    loadPNGTexture("clothTexture.png", &clothTextureID);
    loadPNGTexture("rightWallTexture.png", &rightWallTextureID);
    loadPNGTexture("leftWallTexture.png", &leftWallTextureID);
    loadPNGTexture("ceilingTexture.png", &ceilingTextureID);
    loadPNGTexture("floor.png", &floorTextureID);
    loadPNGTexture("bed.png", &bedTextureID);
    loadPNGTexture("rug.png", &rugTextureID);
    loadPNGTexture("mother.png", &motherTextureID);
    loadPNGTexture("father.png", &fatherTextureID);
    // Add other textures as needed
    
    initFont("arial.ttf");
    initCloth();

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
	gluPerspective(45.0f, 	// FOV-Y = field of view
					(GLfloat)width/ (GLfloat)height, 	// aspect ration
					0.1f,	// near
					100.0f);	// far
	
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
	
	// Camera setup
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f);

    // Render the room elements
    glEnable(GL_TEXTURE_2D); // Enable texturing globally for room
    drawRoom();
    glDisable(GL_TEXTURE_2D);

    drawBed();
    drawTeddyBear();
    // Call other drawing functions for wardrobe, table, toys etc.
    // Example: drawWardrobe(); drawTable(); drawChair(); drawToyCar();
    
    drawDesk();
    
    drawKidsCupboard();

    drawToyCar();

    drawKidsCeilingFan();

    drawKidsDigitalClockUpdated();

    drawWindow(0.0f, 2.5f, 0.0f, 3.0f, 1.5f, windowTextureID);
    
    // Bar
    drawSteelBar(0.0f, 3.88f, 1.0f, 2.7f, 0.05f, 24, 4);

    float currentTimeSeconds = (float)clock() / (float)CLOCKS_PER_SEC;
    float speedFactor = 2.0f;

    // Cloth waving below the bar
    //drawClothWaving(0.0f, 3.88f, 1.0f, 1.5f, 1.5f, speedFactor * currentTimeSeconds, clothTextureID);

    glPushMatrix();

        // Translate cloth position
        glTranslatef(0.1f, 3.6f, 1.0f);

        // Rotate cloth around axis (angle in degrees)
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);

        glScalef(1.5, 0.3, 0.6);

        // Enable texturing before drawing cloth
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, clothTextureID);

        for(int i = 0; i < N - 1; ++i) {
            for(int j = 0; j < M - 1; ++j) {
                glBegin(GL_QUADS);

                // Map texture coordinates from 0 to 1 across the cloth dimensions
                float s0 = (float)i / (N - 1);
                float s1 = (float)(i + 1) / (N - 1);
                float t0 = (float)j / (M - 1);
                float t1 = (float)(j + 1) / (M - 1);

                // Bottom-left vertex
                glTexCoord2f(s0, t0);
                glVertex3f(cloth[i][j]->pos.x, cloth[i][j]->pos.y, cloth[i][j]->pos.z);

                // Bottom-right vertex
                glTexCoord2f(s1, t0);
                glVertex3f(cloth[i + 1][j]->pos.x, cloth[i + 1][j]->pos.y, cloth[i + 1][j]->pos.z);

                // Top-right vertex
                glTexCoord2f(s1, t1);
                glVertex3f(cloth[i + 1][j + 1]->pos.x, cloth[i + 1][j + 1]->pos.y, cloth[i + 1][j + 1]->pos.z);

                // Top-left vertex
                glTexCoord2f(s0, t1);
                glVertex3f(cloth[i][j + 1]->pos.x, cloth[i][j + 1]->pos.y, cloth[i][j + 1]->pos.z);

                glEnd();
            }
        }

        glDisable(GL_TEXTURE_2D);

    glPopMatrix();

    // swap the buffers
    SwapBuffers(ghdc);
}

// Create grid of particles
void initCloth() {
    for(int i=0; i<N; ++i)
        for(int j=0; j<M; ++j) {
            cloth[i][j] = new Particle(i*0.2f, 1.0f, j*0.2f);
            if(i==0 && (j==0 || j==M-1)) cloth[i][j]->fixed = true; // fix two corners
        }
}

// Satisfy structural constraint between two particles
void satisfyConstraint(Particle* p1, Particle* p2, float restLen) {
    Vec3 delta = p2->pos - p1->pos;
    float dist = sqrt(delta.x*delta.x + delta.y*delta.y + delta.z*delta.z);
    float diff = (dist - restLen) / dist;
    if(!p1->fixed) p1->pos += delta * 0.5f * diff;
    if(!p2->fixed) p2->pos -= delta * 0.5f * diff;
}

void simulate(float dt) {
    Vec3 gravity(0, -0.05f, 0);
    // Apply gravity
    for(int i=0; i<N; ++i)
        for(int j=0; j<M; ++j)
            cloth[i][j]->addForce(gravity);

    // Verlet integration
    for(int i=0; i<N; ++i)
        for(int j=0; j<M; ++j)
            cloth[i][j]->timeStep(dt);

    // Satisfy constraints (structural)
    for(int k=0; k<5; ++k) // iterate for stability
        for(int i=0; i<N; ++i)
            for(int j=0; j<M; ++j) {
                if(i<N-1) satisfyConstraint(cloth[i][j], cloth[i+1][j], 0.2f);
                if(j<M-1) satisfyConstraint(cloth[i][j], cloth[i][j+1], 0.2f);
            }
}


void drawClothWaving(float x, float y, float z, float width, float height, float t, GLuint clothTexture)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, clothTexture);
    glNormal3f(0,0,1);
    glColor4f(1,1,1,1);

    glBegin(GL_QUADS);
    for (int i=0; i<NUM_CLOTH_VERTS-1; ++i)
    {
        float tx0 = (float)i/(NUM_CLOTH_VERTS-1);
        float tx1 = (float)(i+1)/(NUM_CLOTH_VERTS-1);

        float dx0 = x + width*tx0;
        float dx1 = x + width*tx1;

        float wave0 = sinf(t + tx0*3.14159*2)*0.03f; // 3cm amplitude
        float wave1 = sinf(t + tx1*3.14159*2)*0.03f;


        // Bottom edge (attached to bar)
        glTexCoord2f(tx0, 0); glVertex3f(dx0, y, z);
        glTexCoord2f(tx1, 0); glVertex3f(dx1, y, z);


        // Top edge (free, wavy)
        glTexCoord2f(tx1, 1); glVertex3f(dx1, y - height + wave1, z);
        glTexCoord2f(tx0, 1); glVertex3f(dx0, y - height + wave0, z);
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

void drawSteelBar(float x, float y, float z,
                  float length, float radius,
                  int slices, int stacks)
{
    // Set steel color (soft gray with specular highlight)
    GLfloat mat_ambient[]  = {0.3f, 0.3f, 0.34f, 1.0f};
    GLfloat mat_diffuse[]  = {0.4f, 0.4f, 0.44f, 1.0f};
    GLfloat mat_specular[] = {0.7f, 0.7f, 0.8f, 1.0f};
    GLfloat mat_shininess[] = {50.0f};

    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);

    // Transform to position above the window
    glPushMatrix();
        glTranslatef(x, y, z);         // position
        glRotatef(90, 0, 1, 0);        // orient horizontally (along X axis)

        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);
        gluCylinder(quad, radius, radius, length, slices, stacks);
        gluDeleteQuadric(quad);
    glPopMatrix();
}

// Function to draw a unit cube with normals and texture coordinates
void drawCube() {
    glBegin(GL_QUADS);
        // Face 1: Front face (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, 0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f, 0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f, 0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, 0.5f);

        // Face 2: Back face (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f,  0.5f, -0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f,  0.5f, -0.5f);

        // Face 3: Top face (+Y)
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 0.5f, -0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.5f,  0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 0.5f,  0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 0.5f, -0.5f);

        // Face 4: Bottom face (-Y)
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, -0.5f,  0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f,  0.5f);

        // Face 5: Right face (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(0.5f, -0.5f, -0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(0.5f,  0.5f, -0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(0.5f,  0.5f,  0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(0.5f, -0.5f,  0.5f);

        // Face 6: Left face (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f,  0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f,  0.5f,  0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, -0.5f);
    glEnd();
}

void drawRoom() {
    // Enable textures if not already enabled
    glEnable(GL_TEXTURE_2D);

    // -- Floor --
    //glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, brown);
    //glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
    glBindTexture(GL_TEXTURE_2D, floorTextureID);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing upward
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(5.0f, 0.0f); glVertex3f( 5.0f, 0.0f, -5.0f);
        glTexCoord2f(5.0f, 5.0f); glVertex3f( 5.0f, 0.0f,  5.0f);
        glTexCoord2f(0.0f, 5.0f); glVertex3f(-5.0f, 0.0f,  5.0f);
    glEnd();

    // -- Back Wall --
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
    //glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
    glBindTexture(GL_TEXTURE_2D, backWallTextureID);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f); // Normal pointing outwards
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 5.0f, 5.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 5.0f, -5.0f);
    glEnd();

    // -- Right Wall --
    glBindTexture(GL_TEXTURE_2D, rightWallTextureID);
    glBegin(GL_QUADS);
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(5.0f, 0.0f,  5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(5.0f, 5.0f,  5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(5.0f, 5.0f, -5.0f);
    glEnd();

    // -- Left Wall --
    glBindTexture(GL_TEXTURE_2D, leftWallTextureID);
    glBegin(GL_QUADS);
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f,  5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 5.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 5.0f,  5.0f);
    glEnd();

    // -- Ceiling --
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
    //glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
    // Optional ceiling texture binding
    glBindTexture(GL_TEXTURE_2D, ceilingTextureID);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, -1.0f, 0.0f); // Normal pointing downward
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 5.0f, -5.0f);
        glTexCoord2f(5.0f, 0.0f); glVertex3f( 5.0f, 5.0f, -5.0f);
        glTexCoord2f(5.0f, 5.0f); glVertex3f( 5.0f, 5.0f,  5.0f);
        glTexCoord2f(0.0f, 5.0f); glVertex3f(-5.0f, 5.0f,  5.0f);
    glEnd();

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, motherTextureID); // your texture ID

    glPushMatrix();

    // Translate the quad to roughly the center of the floor at y = 0 (floor height)
    glTranslatef(0.0f, 1.0f, 4.5f);  // slightly above floor to avoid z-fighting
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(0.7, 0.7, 0.7);

    glBegin(GL_QUADS);

    glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing up

    // Define quad size, centered at origin (adjust size as needed)
    float halfWidth = 1.0f;
    float halfHeight = 1.0f;

    glTexCoord2f(0.0f, 0.0f); glVertex3f(-halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( halfWidth, 0.0f,  halfHeight);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-halfWidth, 0.0f,  halfHeight);

    glEnd();

    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    /*
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fatherTextureID); // your texture ID

    glPushMatrix();

    // Translate the quad to roughly the center of the floor at y = 0 (floor height)
    glTranslatef(1.0f, 1.0f, 5.0f);  // slightly above floor to avoid z-fighting
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(1, 1, 1);

    glBegin(GL_QUADS);

    glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing up

    glTexCoord2f(0.0f, 0.0f); glVertex3f(-halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( halfWidth, 0.0f,  halfHeight);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-halfWidth, 0.0f,  halfHeight);

    glEnd();

    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    */
}

void drawWindow(float x, float y, float z, float width, float height, GLuint windowTexture) {
    // Bind your window texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, windowTexture);

    // Set normal for lighting (e.g., window on the back wall facing forward)
    glNormal3f(0.0f, 0.0f, 1.0f);

    // Set glass color (white, transparent if blending is enabled)
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
        // Bottom left
        glTexCoord2f(0.0f, 0.0f);
        glVertex3f(x, y, z);

        // Bottom right
        glTexCoord2f(1.0f, 0.0f);
        glVertex3f(x + width, y, z);

        // Top right
        glTexCoord2f(1.0f, 1.0f);
        glVertex3f(x + width, y + height, z);

        // Top left
        glTexCoord2f(0.0f, 1.0f);
        glVertex3f(x, y + height, z);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

void drawBed() {
    glPushMatrix();
        glTranslatef(-3.0f, 0.0f, -3.5f); // Position the bed

        // Bed Frame (Brown)
        glPushMatrix();
            glTranslatef(0.0f, 0.5f, 0.0f); // Center of bed frame
            glScalef(1.5f, 0.5f, 2.0f);
            GLfloat brown[] = {0.6f, 0.3f, 0.0f, 1.0f};
            GLfloat dull[] = {10.0f};
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, brown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, brown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
            drawCube();
        glPopMatrix();

        // Mattress (Light blue)
        glPushMatrix();
            glTranslatef(0.0f, 0.8f, 0.0f);
            glScalef(1.4f, 0.2f, 1.9f);
            GLfloat lightBlue[] = {0.4f, 0.6f, 0.9f, 1.0f};
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, lightBlue);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, lightBlue);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
            drawCube();
        glPopMatrix();

        // Headboard (Darker brown)
        glPushMatrix();
            glTranslatef(0.0f, 1.2f, -1.0f);
            glScalef(1.5f, 1.0f, 0.1f);
            GLfloat darkBrown[] = {0.4f, 0.2f, 0.0f, 1.0f};
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, darkBrown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, darkBrown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
            drawCube();
        glPopMatrix();

        // Pillows (White)
        glPushMatrix();
            glTranslatef(-0.4f, 0.95f, -0.7f);
            glScalef(0.4f, 0.15f, 0.3f);
            GLfloat white[] = {1.0f, 1.0f, 1.0f, 1.0f};
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, white);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
            drawCube();
        glPopMatrix();

        glPushMatrix();
            glTranslatef(0.4f, 0.95f, -0.7f);
            glScalef(0.4f, 0.15f, 0.3f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, white);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);
            drawCube();
        glPopMatrix();

        // Blanket with texture (use white so texture colors show)
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, bedTextureID);
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);

        glPushMatrix();
            glTranslatef(0.0f, 0.95f, 0.2f);
            glScalef(1.3f, 0.05f, 1.6f);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 1.0f, 0.0f);
                glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.5f, -0.5f);
                glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 0.5f, -0.5f);
                glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 0.5f,  0.5f);
                glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 0.5f,  0.5f);
            glEnd();
        glPopMatrix();

        glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

void drawTeddyBear() {
    glPushMatrix();
        glTranslatef(3.0f, 0.5f, -2.0f); // Position the teddy bear
        glScalef(0.5f, 0.5f, 0.5f);     // Scale down for a toy

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, brown); // Brown fur
        glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, dull);

        // Body
        glPushMatrix();
            glTranslatef(0.0f, 0.5f, 0.0f);
            gluSphere(quadric, 0.4, 32, 32);
        glPopMatrix();

        // Head
        glPushMatrix();
            glTranslatef(0.0f, 1.0f, 0.0f);
            gluSphere(quadric, 0.3, 32, 32);
            // Ears
            glPushMatrix();
                glTranslatef(-0.2f, 0.25f, 0.0f);
                gluSphere(quadric, 0.1, 16, 16);
            glPopMatrix();
            glPushMatrix();
                glTranslatef(0.2f, 0.25f, 0.0f);
                gluSphere(quadric, 0.1, 16, 16);
            glPopMatrix();
            // Nose (small black sphere)
            GLfloat eyeColor[] = {0.0f, 0.0f, 0.0f, 1.0f}; // Define a local array
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, eyeColor);
            glPushMatrix();
                glTranslatef(0.0f, 0.0f, 0.28f);
                gluSphere(quadric, 0.05, 16, 16);
            glPopMatrix();
            // Eyes (small black spheres)
            glPushMatrix();
                glTranslatef(0.1f, 0.1f, 0.25f);
                gluSphere(quadric, 0.03, 16, 16);
            glPopMatrix();
            glPushMatrix();
                glTranslatef(-0.1f, 0.1f, 0.25f);
                gluSphere(quadric, 0.03, 16, 16);
            glPopMatrix();
        glPopMatrix();

        // Arms (simple cylinders)
        glPushMatrix();
            glTranslatef(0.4f, 0.7f, 0.0f);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
            glRotatef(45.0f, 1.0f, 0.0f, 0.0f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, brown);
            gluCylinder(quadric, 0.1, 0.1, 0.5, 16, 16);
        glPopMatrix();
        glPushMatrix();
            glTranslatef(-0.4f, 0.7f, 0.0f);
            glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
            glRotatef(45.0f, 1.0f, 0.0f, 0.0f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, brown);
            gluCylinder(quadric, 0.1, 0.1, 0.5, 16, 16);
        glPopMatrix();

        // Legs (simple cylinders)
        glPushMatrix();
            glTranslatef(0.2f, 0.2f, 0.0f);
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, brown);
            gluCylinder(quadric, 0.15, 0.15, 0.5, 16, 16);
        glPopMatrix();
        glPushMatrix();
            glTranslatef(-0.2f, 0.2f, 0.0f);
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, brown);
            gluCylinder(quadric, 0.15, 0.15, 0.5, 16, 16);
        glPopMatrix();

    glPopMatrix();
}

void drawDesk() {
    GLfloat woodBrown[] = {0.55f, 0.27f, 0.07f, 1.0f};
    GLfloat shiny[] = {30.0f};

    glPushMatrix();
        glTranslatef(-4.0f, 0.0f, 2.5f);  // Position the desk
        glRotatef(90.0f, 0, 1, 0);
        
        // Tabletop - a flat cube
        glPushMatrix();
            glTranslatef(0.0f, 1.0f, 0.0f);
            glScalef(2.0f, 0.2f, 1.2f);  // Width, thickness, depth
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, woodBrown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, woodBrown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
            drawCube();
        glPopMatrix();

        // Four legs - cylinders
        float legHeight = 1.0f;
        float legRadius = 0.1f;

        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);

        float legPositions[4][3] = {
            {0.9f, 0.0f, 0.5f},
            {-0.9f, 0.0f, 0.5f},
            {0.9f, 0.0f, -0.5f},
            {-0.9f, 0.0f, -0.5f}
        };

        for (int i = 0; i < 4; i++) {
            glPushMatrix();
                glTranslatef(legPositions[i][0], 0.0f, legPositions[i][2]);
                glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, woodBrown);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, woodBrown);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
                // Legs stand upright along y-axis, but gluCylinder aligns along z, rotate
                glRotatef(-90, 1, 0, 0);
                gluCylinder(quad, legRadius, legRadius, legHeight, 20, 5);

                // Optional leg caps
                gluDisk(quad, 0, legRadius, 20, 1);
                glTranslatef(0, 0, legHeight);
                gluDisk(quad, 0, legRadius, 20, 1);
            glPopMatrix();
        }

        gluDeleteQuadric(quad);

        // Drawer box - small cube under tabletop
        glPushMatrix();
            glTranslatef(0.0f, 0.4f, 0.5f);  // Slightly below tabletop and offset forward
            glScalef(1.2f, 0.4f, 0.6f);
            GLfloat drawerBrown[] = {0.4f, 0.2f, 0.0f, 1.0f};
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, drawerBrown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, drawerBrown);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
            drawCube();
        glPopMatrix();

    glPopMatrix();
}

void drawKidsCupboard() {
    GLfloat woodColor[] = {0.82f, 0.71f, 0.55f, 1.0f};  // Light wood color
    GLfloat doorColor[] = {0.75f, 0.60f, 0.40f, 1.0f};  // Slightly darker doors
    GLfloat shiny[] = {20.0f};

    glPushMatrix();
        glTranslatef(4.5f, 1.0f, 2.5f);  // Position cupboard
        glRotatef(270.0f, 0, 1, 0);

        // Cupboard main body
        glPushMatrix();
            glScalef(1.5f, 2.0f, 0.6f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, woodColor);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, woodColor);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
            drawCube();
        glPopMatrix();

        // Shelf divisions (3 horizontal shelves)
        for (int i = 1; i <= 3; i++) {
            glPushMatrix();
                float y = -1.0f + i * (2.0f/4.0f);  // Divide height into 4 parts for shelves
                glTranslatef(0.0f, y, 0.3f);       // Slightly in front
                glScalef(1.44f, 0.05f, 0.58f);
                glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, doorColor);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, doorColor);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
                drawCube();
            glPopMatrix();
        }

        // Doors (two vertical cuboids on front)
        // Left door
        glPushMatrix();
            glTranslatef(-0.4f, 0.0f, 0.33f);
            glScalef(0.6f, 2.0f, 0.1f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, doorColor);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, doorColor);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
            drawCube();
        glPopMatrix();

        // Right door
        glPushMatrix();
            glTranslatef(0.4f, 0.0f, 0.33f);
            glScalef(0.6f, 2.0f, 0.1f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, doorColor);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, doorColor);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
            drawCube();
        glPopMatrix();

    glPopMatrix();
}

void drawToyCar() {
    GLfloat red[] = {1.0f, 0.0f, 0.0f, 1.0f};
    GLfloat black[] = {0.0f, 0.0f, 0.0f, 1.0f};
    GLfloat grey[] = {0.3f, 0.3f, 0.3f, 1.0f};
    GLfloat shiny[] = {50.0f};

    static GLUquadric* quadric = NULL;
    if (!quadric) {
        quadric = gluNewQuadric();
        gluQuadricNormals(quadric, GLU_SMOOTH);
        gluQuadricTexture(quadric, GL_FALSE);
    }

    glPushMatrix();
        glTranslatef(1.0f, 1.0f, 1.0f);  // Position car
        glRotatef(270.0f, 0, 1, 0);
        glScalef(0.8, 0.8, 0.8);

        glPushMatrix();
            glTranslatef(0.0f, 0.25f, 0.0f);
            glScalef(0.8f, 0.4f, 1.5f);

            // Body
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, red);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, red);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
            drawCube();
        glPopMatrix();

        // Windshield
        glPushMatrix();
            glTranslatef(0.0f, 0.6f, -0.25f);
            glScalef(0.8f, 0.3f, 0.6f);
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, grey);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, grey);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
            drawCube();
        glPopMatrix();

        // Wheels
        float wheelRadius = 0.2f;
        float wheelWidth = 0.15f;
        float wheelPositions[4][3] = {
            {0.35f, 0.15f, 0.65f},
            {-0.35f, 0.15f, 0.65f},
            {0.35f, 0.15f, -0.65f},
            {-0.35f, 0.15f, -0.65f}
        };

        for(int i = 0; i < 4; i++) {
            glPushMatrix();
                glTranslatef(wheelPositions[i][0], wheelPositions[i][1], wheelPositions[i][2]);
                glRotatef(90, 0, 1, 0);
                //glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, black);
                //glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
                gluCylinder(quadric, wheelRadius, wheelRadius, wheelWidth, 20, 5);
                gluDisk(quadric, 0, wheelRadius, 20, 1);
                glTranslatef(0, 0, wheelWidth);
                gluDisk(quadric, 0, wheelRadius, 20, 1);
            glPopMatrix();
        }
    glPopMatrix();
}

void drawKidsCeilingFan() {
    static GLUquadric* quadric = NULL;
    if (!quadric) {
        quadric = gluNewQuadric();
        gluQuadricNormals(quadric, GLU_SMOOTH);
    }

    GLfloat fanBodyColor[] = {0.2f, 0.2f, 0.7f, 1.0f};   // Blueish
    GLfloat bladeColor[] = {0.7f, 0.7f, 0.9f, 1.0f};     // Light blue blades
    GLfloat shiny[] = {30.0f};

    glPushMatrix();
        // Position to ceiling center (adjust height as per your scene)
        glTranslatef(0.0f, 4.7f, -2.0f);  

        // Draw fan motor (small cylinder)
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, fanBodyColor);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
        glRotatef(-90, 1, 0, 0);  // Align cylinder vertically
        gluCylinder(quadric, 0.2f, 0.2f, 0.5f, 20, 5);

        // Draw top disk for motor cap
        gluDisk(quadric, 0.0, 0.2f, 20, 1);

        glRotatef(90, 1, 0, 0);  // Reset rotation

        // Draw fan blades - 4 blades evenly spaced around center
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
                glRotatef(i * 90.0f, 0, 1, 0); // Rotate blade around y-axis
                glTranslatef(0.5f, 0.0f, 0.0f); // Position blade out from center
                glScalef(5, 5, 5);

                glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, bladeColor);
                glBegin(GL_QUADS);
                    // Flat blade, thin rectangle
                    glNormal3f(0.0f, 1.0f, 0.0f);
                    glVertex3f(-0.1f, 0.0f, -0.05f);
                    glVertex3f(0.1f, 0.0f, -0.05f);
                    glVertex3f(0.1f, 0.0f, 0.05f);
                    glVertex3f(-0.1f, 0.0f, 0.05f);
                glEnd();
            glPopMatrix();
        }
    glPopMatrix();
}

void initFont(const char* fontFilePath) {
    FILE* fontFile = fopen(fontFilePath, "rb");
    if (!fontFile) { /* handle error */ }

    fseek(fontFile, 0, SEEK_END);
    size_t size = ftell(fontFile);
    fseek(fontFile, 0, SEEK_SET);
    unsigned char* fontBuffer = (unsigned char*)malloc(size);
    fread(fontBuffer, 1, size, fontFile);
    fclose(fontFile);

    unsigned char temp_bitmap[FONT_BITMAP_SIZE * FONT_BITMAP_SIZE];
    stbtt_BakeFontBitmap(fontBuffer, 0, 32.0, temp_bitmap, FONT_BITMAP_SIZE, FONT_BITMAP_SIZE, 32, 96, cdata);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &fontTexture);
    glBindTexture(GL_TEXTURE_2D, fontTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, FONT_BITMAP_SIZE, FONT_BITMAP_SIZE, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, temp_bitmap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    free(fontBuffer);
}

void renderText(float x, float y, const char* text) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fontTexture);
    glColor3f(1.0f, 1.0f, 1.0f); // set text color
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    while (*text) {
        if (*text >= 32 && *text < 128) {
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(cdata, 512, 512, *text - 32, &x, &y, &q, 1);

            glBegin(GL_QUADS);
                glTexCoord2f(q.s0, q.t0); glVertex2f(q.x0, q.y0);
                glTexCoord2f(q.s1, q.t0); glVertex2f(q.x1, q.y0);
                glTexCoord2f(q.s1, q.t1); glVertex2f(q.x1, q.y1);
                glTexCoord2f(q.s0, q.t1); glVertex2f(q.x0, q.y1);
            glEnd();
        }
        ++text;
    }

    glDisable(GL_TEXTURE_2D);
}

void drawKidsDigitalClockUpdated() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timeString[9];
    snprintf(timeString, sizeof(timeString), "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec);

    glPushMatrix();

    // Setup orthographic projection for 2D overlay
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 600, 0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Translate once to position entire clock
    float posX = 250.0f;
    float posY = 80.0f;
    glTranslatef(posX, posY, 0.0f);
    glScalef(0.5, 0.5, 0.5);

    // Draw the background rectangle at origin
    GLfloat bgColor[] = {0.1f, 0.1f, 0.1f, 0.8f};
    float width = 200.0f;
    float height = 50.0f;

    glColor4fv(bgColor);
    glBegin(GL_QUADS);
        glVertex2f(0.0f, 0.0f);
        glVertex2f(width, 0.0f);
        glVertex2f(width, height);
        glVertex2f(0.0f, height);
    glEnd();

    // Draw frame rectangle (outer)
    GLfloat frameColor[] = {0.8f, 0.8f, 0.8f, 1.0f};
    float frameThickness = 4.0f;
    glLineWidth(frameThickness);
    glColor4fv(frameColor);
    glBegin(GL_LINE_LOOP);
        glVertex2f(0.0f, 0.0f);
        glVertex2f(width, 0.0f);
        glVertex2f(width, height);
        glVertex2f(0.0f, height);
    glEnd();

    // Translate to text inside the frame
    glTranslatef(15.0f, height - 15.0f, 0.0f);
    glScalef(1.5, 1.3, 1.5);
    renderText(0, 0, timeString);

    glPopMatrix();  // Modelview pop
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();  // Projection pop
    glMatrixMode(GL_MODELVIEW);

    glPopMatrix();  // Outer push pop
}

void update(void)
{
    simulate(0.01f);

}

void uninitialize(void)
{
    // function declarations
    

    // code
	
    if (quadric)
    {
        gluDeleteQuadric(quadric); // Clean up
        quadric = NULL;
    }

	if(texture_smiley)
	{
		glDeleteTextures(1, &texture_smiley);
		texture_smiley = 0;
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
