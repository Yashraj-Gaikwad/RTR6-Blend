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
#define GRID_SIZE_X 100             // Increased grid size for more detail
#define GRID_SIZE_Z 100             // Increased grid size for more detail
#define MESH_SPACING 0.5f           // Reduced spacing for more vertices per area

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
float cameraPosX = 0.0f;            // Camera's X position in world space
float cameraPosY = 5.0f;            // Camera's Y position in world space (initial height above ocean)
float cameraPosZ = 50.0f;           // Camera's Z position in world space
float cameraAngleX = 0.0f;          // Horizontal rotation angle for camera (yaw)
float cameraAngleY = -30.0f;        // Vertical rotation angle for camera (pitch, looking down slightly)
float moveSpeed = 0.5f;             // Speed of camera movement with WASD
int lastMouseX, lastMouseY;
int mouseLeftDown;

// Time variable for wave animation
float animationTime = 0.0f;

// --- Structure to hold vertex data (position and normal) ---
typedef struct {
    float x, y, z;
    float nx, ny, nz; // Normal vector components
} OceanVertex;

// --- Global Variables ---
OceanVertex oceanMesh[GRID_SIZE_X][GRID_SIZE_Z];

void updateOceanWaves();
void generateOceanMesh();
void setupWaveComponents(); // New function for wave setup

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
    glEnable(GL_LIGHT0); // Enable light source 0
    glEnable(GL_COLOR_MATERIAL); // Allow glColor to set material properties

    // Set up Light0 properties
    GLfloat light_position[] = { 10.0f, 20.0f, 10.0f, 0.0f }; // Directional light (w=0)
    GLfloat light_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat light_diffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

    // Set up material properties for the ocean
    // These will be overridden by glColor when GL_COLOR_MATERIAL is enabled
    // but useful for default specular/shininess
    GLfloat material_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, material_specular);
    glMaterialf(GL_FRONT, GL_SHININESS, 80.0f); // Shininess for specular highlights
	
	// Setup the properties for multiple wave components
    setupWaveComponents();
    
	// Generate the initial flat ocean mesh
    generateOceanMesh();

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
					1.0f,	// near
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
	
// --- Camera Control (WASD and Mouse combined) ---
    // First, translate the world by the inverse of the camera's position
    glTranslatef(-cameraPosX, -cameraPosY, -cameraPosZ);
    // Then, rotate the world by the inverse of the camera's orientation
    glRotatef(-cameraAngleY, 1.0f, 0.0f, 0.0f); // Invert pitch
    glRotatef(-cameraAngleX, 0.0f, 1.0f, 0.0f); // Invert yaw

    // Center the mesh in the view
    glTranslatef(-(GRID_SIZE_X - 1) * MESH_SPACING / 2.0f, 0.0f, -(GRID_SIZE_Z - 1) * MESH_SPACING / 2.0f);


    // --- Render Ocean Mesh ---
    // Set ocean color and transparency
    glColor4f(0.0f, 0.3f, 0.7f, 0.7f); // Blue, translucent

    // Iterate through the grid to draw quads (or triangle strips)
    for (int i = 0; i < GRID_SIZE_X - 1; i++) {
        glBegin(GL_TRIANGLE_STRIP); // Use triangle strips for efficiency
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            // Vertex (i, j)
            glNormal3f(oceanMesh[i][j].nx, oceanMesh[i][j].ny, oceanMesh[i][j].nz);
            glVertex3f(oceanMesh[i][j].x, oceanMesh[i][j].y, oceanMesh[i][j].z);

            // Vertex (i+1, j)
            glNormal3f(oceanMesh[i+1][j].nx, oceanMesh[i+1][j].ny, oceanMesh[i+1][j].nz);
            glVertex3f(oceanMesh[i+1][j].x, oceanMesh[i+1][j].y, oceanMesh[i+1][j].z);
        }
        glEnd();
    }

    // swap the buffers
    SwapBuffers(ghdc);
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


// --- generateOceanMesh Function ---
// Initializes the grid of vertices (flat initially)
void generateOceanMesh() {
    float startX = -(GRID_SIZE_X - 1) * MESH_SPACING / 2.0f;
    float startZ = -(GRID_SIZE_Z - 1) * MESH_SPACING / 2.0f;

    for (int i = 0; i < GRID_SIZE_X; i++) {
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            oceanMesh[i][j].x = startX + i * MESH_SPACING;
            oceanMesh[i][j].y = 0.0f; // Start flat
            oceanMesh[i][j].z = startZ + j * MESH_SPACING;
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
                    animationTime * waves[k].speed
                );

                // Approximate derivatives for normal calculation
                // dy/dx for a single sine wave A*sin(kx + kz + wt)
                // d(sin(u))/dx = cos(u) * du/dx
                // du/dx = kx * cos(direction) + kz * sin(direction)

                float term = wave_x * waves[k].frequencyX + wave_z * waves[k].frequencyZ + animationTime * waves[k].speed;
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
    animationTime += 0.5f; // Adjust this value to change wave speed
	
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
