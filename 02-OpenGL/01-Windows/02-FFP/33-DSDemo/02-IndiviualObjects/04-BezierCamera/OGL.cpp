#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h> // For gluPerspective, gluLookAt, gluNewQuadric, gluSphere, gluCylinder
#include <math.h>   // For M_PI if needed, or define PI

// For debug output
#include <stdio.h>  // For sprintf_s
#include <string>   // For std::string (optional, but good for building debug strings)

// Link with OpenGL libraries
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

// Global variables
HDC   ghdc = NULL;
HGLRC ghrc = NULL;
HWND  ghwnd = NULL;
bool  gbActiveWindow = false;
GLUquadric* quadric = NULL; // Global quadric object for spheres/cylinders

// Camera and Light Globals (can be modified for interactivity)
float cameraX = 0.0f;
float cameraY = 10.0f;
float cameraZ = 30.0f;
float lookAtX = 0.0f;
float lookAtY = 0.0f;
float lookAtZ = 0.0f;

GLfloat p0[3] = {0.0f, 1.0f, 5.0f};  // Start
GLfloat p1[3] = {2.0f, 2.0f, 3.0f};  // Control 1
GLfloat p2[3] = {-2.0f, 2.0f, 1.0f}; // Control 2
GLfloat p3[3] = {0.0f, 1.0f, -5.0f}; // End

float t = 0.0f; // global camera progress
GLfloat camPos[3];
GLfloat camTarget[3] = {0.0f, 1.0f, 0.0f}; // look at a point (you can animate this too)

// Function Prototypes
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void Initialize(void);
void Resize(int, int);
void Display(void);
void Cleanup(void);
void update(void);

// Helper function for debug output (useful in Visual Studio's Output window or with tools like DebugView)
void DebugLog(const char* format, ...)
{
#ifdef _DEBUG // Only compile in Debug mode
    char buffer[512];
    va_list args;
    va_start(args, format);
    vsprintf_s(buffer, sizeof(buffer), format, args);
    va_end(args);
    OutputDebugStringA(buffer);
#endif
}


// Main Win32 entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
    // variable declarations
    WNDCLASSEX wndclass;
    HWND hwnd;
    MSG msg;
    TCHAR szAppName[] = TEXT("OpenGL3DScene");
    bool bDone = false;

    // initialization of WNDCLASSEX
    wndclass.cbSize = sizeof(WNDCLASSEX);
    wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.lpfnWndProc = WndProc;
    wndclass.hInstance = hInstance;
    wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wndclass.lpszClassName = szAppName;
    wndclass.lpszMenuName = NULL;
    wndclass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    // register class
    RegisterClassEx(&wndclass);

    // create window
    hwnd = CreateWindowEx(WS_EX_APPWINDOW,
                          szAppName,
                          TEXT("OpenGL 3D Scene - Road, Cars, Street Lights"),
                          WS_OVERLAPPEDWINDOW | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                          100,
                          100,
                          800,
                          600,
                          NULL,
                          NULL,
                          hInstance,
                          NULL);

    ghwnd = hwnd;

    // initialize OpenGL
    Initialize();

    ShowWindow(hwnd, iCmdShow);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    // game loop
    while (bDone == false)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                bDone = true;
            else
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        else
        {
            if (gbActiveWindow == true)
            {
				update();
                Display();
            }
        }
    }

    Cleanup();
    return ((int)msg.wParam);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    // function declarations
    void ToggleFullscreen(void);

    switch (iMsg)
    {
    case WM_CREATE:
        // No specific actions here, initialization handled by Initialize()
        break;

    case WM_SETFOCUS:
        gbActiveWindow = true;
        DebugLog("Window Gained Focus\n");
        break;

    case WM_KILLFOCUS:
        gbActiveWindow = false;
        DebugLog("Window Lost Focus\n");
        break;

    case WM_SIZE:
        Resize(LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    case WM_KEYDOWN:
        DebugLog("WM_KEYDOWN received: Virtual Key Code = 0x%X\n", wParam); // Log ALL key presses

        switch (wParam)
        {
        case VK_ESCAPE:
            PostQuitMessage(0);
            break;
        case 'F':
        case 'f':
            ToggleFullscreen();
            break;
        case VK_UP: // Move camera forward (along Z axis)
            DebugLog("VK_UP detected!\n");
            cameraZ -= 5.0f; // Increased movement speed
            lookAtZ -= 5.0f;
            break;
        case VK_DOWN: // Move camera backward (along Z axis)
            DebugLog("VK_DOWN detected!\n");
            cameraZ += 5.0f; // Increased movement speed
            lookAtZ += 5.0f;
            break;
        case VK_LEFT: // Move camera left (along X axis)
            DebugLog("VK_LEFT detected!\n");
            cameraX -= 5.0f; // Increased movement speed
            lookAtX -= 5.0f;
            break;
        case VK_RIGHT: // Move camera right (along X axis)
            DebugLog("VK_RIGHT detected!\n");
            cameraX += 5.0f; // Increased movement speed
            lookAtX += 5.0f;
            break;
        case 'W': // Look up (change lookAtY)
            DebugLog("W detected!\n");
            lookAtY += 0.5f;
            break;
        case 'S': // Look down (change lookAtY)
            DebugLog("S detected!\n");
            lookAtY -= 0.5f;
            break;
        case 'A': // Look left (change lookAtX)
            DebugLog("A detected!\n");
            lookAtX -= 0.5f;
            break;
        case 'D': // Look right (change lookAtX)
            DebugLog("D detected!\n");
            lookAtX += 0.5f;
            break;
        }
        break;
    }
    return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}

void ToggleFullscreen(void)
{
    static DWORD dwStyle;
    static WINDOWPLACEMENT wpPrev = {sizeof(WINDOWPLACEMENT)};
    MONITORINFO mi;

    if (IsZoomed(ghwnd)) // If window is maximized, restore it first
    {
        SendMessage(ghwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    }

    dwStyle = GetWindowLong(ghwnd, GWL_STYLE);
    if (dwStyle & WS_OVERLAPPEDWINDOW)
    {
        mi = {sizeof(MONITORINFO)};
        if (GetWindowPlacement(ghwnd, &wpPrev) && GetMonitorInfo(MonitorFromWindow(ghwnd, MONITOR_DEFAULTTOPRIMARY), &mi))
        {
            SetWindowLong(ghwnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(ghwnd, HWND_TOP,
                         mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOZORDER | SWP_FRAMECHANGED);
        }
    }
    else
    {
        SetWindowLong(ghwnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(ghwnd, &wpPrev);
        SetWindowPos(ghwnd, HWND_TOP,
                     0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}


void Initialize(void)
{
    PIXELFORMATDESCRIPTOR pfd;
    int iPixelFormatIndex;

    ZeroMemory(&pfd, sizeof(PIXELFORMATDESCRIPTOR));

    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 32;
    pfd.cAccumBits = 0;
    pfd.cStencilBits = 0;

    ghdc = GetDC(ghwnd);

    iPixelFormatIndex = ChoosePixelFormat(ghdc, &pfd);
    if (iPixelFormatIndex == 0)
    {
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    if (SetPixelFormat(ghdc, iPixelFormatIndex, &pfd) == FALSE)
    {
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    ghrc = wglCreateContext(ghdc);
    if (ghrc == NULL)
    {
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    if (wglMakeCurrent(ghdc, ghrc) == FALSE)
    {
        wglDeleteContext(ghrc);
        ghrc = NULL;
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    glClearColor(0.2f, 0.3f, 0.5f, 1.0f); // Sky blue background

    // Enable Depth
    glShadeModel(GL_SMOOTH);
    glClearDepth(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

    // Enable Lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL); // Allow glColor to set ambient/diffuse material

    // Setup main scene light (GL_LIGHT0)
    GLfloat light0_ambient[] = {0.1f, 0.1f, 0.1f, 1.0f};
    GLfloat light0_diffuse[] = {0.8f, 0.8f, 0.8f, 1.0f};
    GLfloat light0_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat light0_position[] = {0.0f, 10.0f, 0.0f, 0.0f}; // Directional light from above

    glLightfv(GL_LIGHT0, GL_AMBIENT, light0_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_specular);
    glLightfv(GL_LIGHT0, GL_POSITION, light0_position);
    glEnable(GL_LIGHT0);

    // Enable additional lights for streetlights (need up to GL_LIGHT6 for 6 lights)
    glEnable(GL_LIGHT1);
    glEnable(GL_LIGHT2);
    glEnable(GL_LIGHT3);
    glEnable(GL_LIGHT4);
    glEnable(GL_LIGHT5); // New light for street lights
    glEnable(GL_LIGHT6); // New light for street lights

    // Create a new quadric object for spheres and cylinders
    quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH); // Generate smooth normals for lighting

    // Warm-up resize
    RECT rc;
    GetClientRect(ghwnd, &rc);
    Resize(rc.right - rc.left, rc.bottom - rc.top);
}

void Resize(int width, int height)
{
    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }

    // Set the viewport
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

    // Set Matrix Projection Mode
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    // Do perspective Projection
    gluPerspective(75.0f,                   // FOV-Y = field of view
                   (GLfloat)width / (GLfloat)height, // aspect ratio
                   0.1f,                    // near
                   1000.0f);                // far (increased far plane for larger scene)
}

// Function to draw a unit cube with normals
void DrawUnitCube()
{
    glBegin(GL_QUADS);
        // Front face (Z positive)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f( 0.5f,  0.5f,  0.5f);
        glVertex3f(-0.5f,  0.5f,  0.5f);
        glVertex3f(-0.5f, -0.5f,  0.5f);
        glVertex3f( 0.5f, -0.5f,  0.5f);

        // Back face (Z negative)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f( 0.5f, -0.5f, -0.5f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f(-0.5f,  0.5f, -0.5f);
        glVertex3f( 0.5f,  0.5f, -0.5f);

        // Top face (Y positive)
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f( 0.5f,  0.5f, -0.5f);
        glVertex3f(-0.5f,  0.5f, -0.5f);
        glVertex3f(-0.5f,  0.5f,  0.5f);
        glVertex3f( 0.5f,  0.5f,  0.5f);

        // Bottom face (Y negative)
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f( 0.5f, -0.5f,  0.5f);
        glVertex3f(-0.5f, -0.5f,  0.5f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f( 0.5f, -0.5f, -0.5f);

        // Right face (X positive)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f( 0.5f,  0.5f, -0.5f);
        glVertex3f( 0.5f,  0.5f,  0.5f);
        glVertex3f( 0.5f, -0.5f,  0.5f);
        glVertex3f( 0.5f, -0.5f, -0.5f);

        // Left face (X negative)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(-0.5f,  0.5f,  0.5f);
        glVertex3f(-0.5f,  0.5f, -0.5f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f(-0.5f, -0.5f,  0.5f);
    glEnd();
}


// Function to draw a car
void DrawCar(float r, float g, float b)
{
    // Car body
    glColor3f(r, g, b); // Set car color
    glPushMatrix();
    glScalef(2.0f, 1.8f, 1.0f); // Scale for car body shape (length, height, width)
    DrawUnitCube(); // Draw the car body using our custom cube function
    glPopMatrix();

    // Wheels
    glColor3f(0.1f, 0.1f, 0.1f); // Dark color for wheels
    float wheelRadius = 0.3f;
    float wheelWidth = 0.4f;

    // Front-left wheel
    glPushMatrix();
    glTranslatef(-0.8f, -0.4f, 0.6f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Rotate cylinder to face correctly (along X-axis)
    gluCylinder(quadric, wheelRadius, wheelRadius, wheelWidth, 16, 16);
    glPopMatrix();

    // Front-right wheel
    glPushMatrix();
    glTranslatef(0.8f, -0.4f, 0.6f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Rotate cylinder to face correctly
    gluCylinder(quadric, wheelRadius, wheelRadius, wheelWidth, 16, 16);
    glPopMatrix();

    // Back-left wheel
    glPushMatrix();
    glTranslatef(-0.8f, -0.4f, -0.6f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Rotate cylinder to face correctly
    gluCylinder(quadric, wheelRadius, wheelRadius, wheelWidth, 16, 16);
    glPopMatrix();

    // Back-right wheel
    glPushMatrix();
    glTranslatef(0.8f, -0.4f, -0.6f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Rotate cylinder to face correctly
    gluCylinder(quadric, wheelRadius, wheelRadius, wheelWidth, 16, 16);
    glPopMatrix();
}

// Function to draw a street light
void DrawStreetLight(int lightId, float posX, float posY, float posZ)
{
    // Pole
    glColor3f(0.3f, 0.3f, 0.3f); // Dark gray for pole
    glPushMatrix();
    glTranslatef(posX, posY, posZ);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); // Stand cylinder upright (along Y-axis)
    gluCylinder(quadric, 0.2f, 0.2f, 8.0f, 16, 16); // Pole dimensions (radius, radius, height)
    glPopMatrix();

    // Lamp (at top of pole) - drawn as a cube
    glColor3f(1.0f, 1.0f, 0.5f); // Yellowish color for lamp object
    glPushMatrix();
    glTranslatef(posX, posY + 8.0f, posZ); // Position above pole
    glScalef(1.0f, 1.0f, 1.0f); // Scale for lamp (unit cube size)
    DrawUnitCube(); // Draw the lamp using our custom cube function
    glPopMatrix();

    // Setup the actual light source for this street light
    GLfloat light_ambient[] = {0.0f, 0.0f, 0.0f, 1.0f}; // No ambient from street light
    GLfloat light_diffuse[] = {1.0f, 1.0f, 0.8f, 1.0f}; // Warm yellowish light
    GLfloat light_specular[] = {1.0f, 1.0f, 0.8f, 1.0f};
    GLfloat light_position[] = {posX, posY + 8.0f, posZ, 1.0f}; // Point light at lamp position

    // Set attenuation for the light (make it dim over distance)
    glLightf(lightId, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(lightId, GL_LINEAR_ATTENUATION, 0.05f);
    glLightf(lightId, GL_QUADRATIC_ATTENUATION, 0.005f);

    glLightfv(lightId, GL_AMBIENT, light_ambient);
    glLightfv(lightId, GL_DIFFUSE, light_diffuse);
    glLightfv(lightId, GL_SPECULAR, light_specular);
    glLightfv(lightId, GL_POSITION, light_position);
}


void Display(void)
{
	void bezierPoint(float t, GLfloat* p0, GLfloat* p1, GLfloat* p2, GLfloat* p3, GLfloat* out);
	
    // code
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Camera setup: x,y,z eye position; x,y,z look-at position; x,y,z up vector
    //gluLookAt(cameraX, cameraY, cameraZ,   // Eye position
      //        lookAtX, lookAtY, lookAtZ,   // Look-at position
        //      0.0f, 1.0f, 0.0f);           // Up vector

	bezierPoint(t, p0, p1, p2, p3, camPos);
	
	gluLookAt(camPos[0], camPos[1], camPos[2],
              camTarget[0], camTarget[1], camTarget[2],
              0.0, 1.0, 0.0);  // up vector
	
    // --- Draw Road ---
    glColor3f(0.2f, 0.2f, 0.2f); // Dark gray/black for road
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing straight up
        glVertex3f(-50.0f, 0.0f, -100.0f); // Back-left
        glVertex3f( 50.0f, 0.0f, -100.0f); // Back-right
        glVertex3f( 50.0f, 0.0f,  100.0f); // Front-right
        glVertex3f(-50.0f, 0.0f,  100.0f); // Front-left
    glEnd();

    // --- Draw White Stripes on Road ---
    glColor3f(1.0f, 1.0f, 1.0f); // White for stripes
    float stripeWidth = 0.5f;
    float stripeLength = 5.0f;
    float stripeGap = 5.0f;
    float roadCenter = 0.0f; // Center of the road in X

    for (float z = -90.0f; z < 100.0f; z += (stripeLength + stripeGap))
    {
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing straight up
            glVertex3f(roadCenter - stripeWidth / 2, 0.01f, z); // Slightly above road to prevent Z-fighting
            glVertex3f(roadCenter + stripeWidth / 2, 0.01f, z);
            glVertex3f(roadCenter + stripeWidth / 2, 0.01f, z + stripeLength);
            glVertex3f(roadCenter - stripeWidth / 2, 0.01f, z + stripeLength);
        glEnd();
    }

    // --- Draw Cars ---
    glPushMatrix();
    glTranslatef(-5.0f, 0.5f, 10.0f); // Position first car
    DrawCar(0.8f, 0.2f, 0.2f); // Red car
    glPopMatrix();

    glPushMatrix();
    glTranslatef(5.0f, 0.5f, -15.0f); // Position second car
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f); // Make it face opposite direction
    DrawCar(0.2f, 0.2f, 0.8f); // Blue car
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-8.0f, 0.5f, -50.0f); // Position third car
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Facing across the road
    DrawCar(0.8f, 0.8f, 0.2f); // Yellow car
    glPopMatrix();

    glPushMatrix();
    glTranslatef(8.0f, 0.5f, 40.0f); // Position fourth car
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f); // Facing across the road
    DrawCar(0.2f, 0.8f, 0.2f); // Green car
    glPopMatrix();

    // --- Draw Street Lights ---
    // Original 4 lights
    DrawStreetLight(GL_LIGHT1, -20.0f, 0.0f, 30.0f);
    DrawStreetLight(GL_LIGHT2,  20.0f, 0.0f, 30.0f);
    DrawStreetLight(GL_LIGHT3, -20.0f, 0.0f, -30.0f);
    DrawStreetLight(GL_LIGHT4,  20.0f, 0.0f, -30.0f);

    // Two new lights
    DrawStreetLight(GL_LIGHT5, -20.0f, 0.0f, 70.0f); // Further up the road
    DrawStreetLight(GL_LIGHT6,  20.0f, 0.0f, 70.0f); // Further up the road


    SwapBuffers(ghdc);
}

void bezierPoint(float t, GLfloat* p0, GLfloat* p1, GLfloat* p2, GLfloat* p3, GLfloat* out) {
    float u = 1 - t;
    float tt = t * t;
    float uu = u * u;
    float uuu = uu * u;
    float ttt = tt * t;

    for (int i = 0; i < 3; ++i) {
        out[i] = uuu * p0[i] +
                 3 * uu * t * p1[i] +
                 3 * u * tt * p2[i] +
                 ttt * p3[i];
    }
}

void update(void)
{
	t += 0.0001f; // speed
    if (t > 1.0f) 
	{
		t = 0.0f; // stop at end
	}
		
}

void Cleanup(void)
{
    // Delete the quadric object
    if (quadric)
    {
        gluDeleteQuadric(quadric);
        quadric = NULL;
    }

    // Release OpenGL context
    if (ghrc)
    {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(ghrc);
        ghrc = NULL;
    }

    // Release device context
    if (ghdc)
    {
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    // Destroy window (handled by WM_DESTROY, but good practice if called manually)
    if (ghwnd)
    {
        DestroyWindow(ghwnd); // This will cause WM_DESTROY to be posted
        ghwnd = NULL;
    }
}