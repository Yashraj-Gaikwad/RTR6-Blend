// Perspective

#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>    // Required for time() to seed srand()
#include <math.h>    // Required for sin(), cos() if advanced camera movement is added (not explicitly used in this simple version, but good practice)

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
#define NUM_STARS 1000        // Total number of stars in the starfield
#define STARFIELD_SIZE 1000.0f // Defines the cubic volume (e.g., -500 to 500 on each axis) for stars

// --- Global Variables ---
// Structure to hold the 3D coordinates of a single star
typedef struct {
    float x, y, z;
} Star;

// Array to store all the stars
Star stars[NUM_STARS];

// Camera position (where the camera is located in 3D space)
float cameraX = 0.0f;
float cameraY = 0.0f;
float cameraZ = -STARFIELD_SIZE / 2.0f; // Start the camera slightly in front of the starfield center

// Camera orientation (yaw and pitch for looking around)
// In this simple example, they are not directly controlled by user input but could be
float cameraYaw = 0.0f;   // Rotation around the Y-axis (left/right)
float cameraPitch = 0.0f; // Rotation around the X-axis (up/down)

// --- Constellation Definition ---
// Define a simple constellation using indices of stars in the 'stars' array.
// For a real application, you'd algorithmically find nearby stars or use a database.
// Here, we'll just pick some arbitrary indices that might form a pattern
// once the stars are generated, and hope they're not too far apart!
// In a real scenario, you'd choose actual stars and their relative positions.
// Let's try to define a simple 'square' or 'dipper' shape from 5 stars.

// We need to ensure these indices are within NUM_STARS range.
// The actual visual shape will depend on the random generation of these stars.
#define CONSTELLATION_NUM_STARS 5
#define CONSTELLATION_NUM_LINES 4 // Number of lines to draw for the constellation

// Indices of stars forming the constellation.
// It's crucial that these indices refer to valid stars in the 'stars' array.
// We'll just use the first few stars for simplicity here.
int constellationStarIndices[CONSTELLATION_NUM_STARS] = {
    0, 1, 2, 3, 4 // Example: Use the first 5 stars
};

// Define connections between the constellation stars using pairs of indices
// into the 'constellationStarIndices' array.
// E.g., {0,1} connects the star at constellationStarIndices[0] to constellationStarIndices[1]
int constellationLines[CONSTELLATION_NUM_LINES][2] = {
    {0, 1}, // Star 0 to Star 1
    {1, 2}, // Star 1 to Star 2
    {2, 3}, // Star 2 to Star 3
    {3, 0}  // Star 3 to Star 0 (to close a square/rectangle)
    // You could add {0,4} to make it look like a dipper handle from the square, etc.
};


void generateStars();  // Generates random positions for all stars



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
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	
	generateStars();  // Generate the star positions
	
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
	gluPerspective(75.0f, 	// FOV-Y = field of view
					(GLfloat)width/ (GLfloat)height, 	// aspect ration
					1.0f,	// near
					STARFIELD_SIZE * 2.0f // Far clipping plane (ensures all stars are visible)
	);	// far
	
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
	
	// Set the size for points (our stars). A larger value makes stars more visible.
    glPointSize(1.5f); // Adjust this value to make stars bigger or smaller
	
	glLineWidth(2.0f); // Set line width for constellations

	glRotatef(cameraPitch, 1.0f, 0.0f, 0.0f);
    glRotatef(cameraYaw, 0.0f, 1.0f, 0.0f);
    glTranslatef(-cameraX, -cameraY, -cameraZ);

    // --- Draw all stars ---
    // Save current point size
    glPushAttrib(GL_POINT_BIT);
    glPointSize(1.5f); // Default star size
    glBegin(GL_POINTS);
    glColor3f(1.0f, 1.0f, 1.0f); // White color for default stars
    for (int i = 0; i < NUM_STARS; i++) {
        glVertex3f(stars[i].x, stars[i].y, stars[i].z);
    }
    glEnd();
    glPopAttrib(); // Restore previous point size

    // --- Draw constellation stars (highlighted) ---
    // Save current point size again for highlighted stars
    /*
	glPushAttrib(GL_POINT_BIT);
    glPointSize(5.0f); // Larger size for constellation stars
    glBegin(GL_POINTS);
    glColor3f(0.0f, 1.0f, 1.0f); // Cyan color for constellation stars
    for (int i = 0; i < CONSTELLATION_NUM_STARS; i++) {
        int starIdx = constellationStarIndices[i];
        glVertex3f(stars[starIdx].x, stars[starIdx].y, stars[starIdx].z);
    }
    glEnd();
    glPopAttrib(); // Restore previous point size

    // --- Draw constellation lines ---
    glPushAttrib(GL_LINE_BIT); // Save current line width
    glLineWidth(2.0f);         // Set line width for constellation lines
    glBegin(GL_LINES);
    glColor3f(0.0f, 0.8f, 0.8f); // Slightly darker cyan for lines
    for (int i = 0; i < CONSTELLATION_NUM_LINES; i++) {
        // Get the actual star indices from the constellation definition
        int star1_idx = constellationStarIndices[constellationLines[i][0]];
        int star2_idx = constellationStarIndices[constellationLines[i][1]];

        // Draw line from star1 to star2
        glVertex3f(stars[star1_idx].x, stars[star1_idx].y, stars[star1_idx].z);
        glVertex3f(stars[star2_idx].x, stars[star2_idx].y, stars[star2_idx].z);
    }
    glEnd();
    glPopAttrib(); // Restore previous line width
	*/
		
    // swap the buffers
    SwapBuffers(ghdc);
}

/**
 * @brief Generates random 3D positions for all stars within the defined STARFIELD_SIZE.
 */
void generateStars() {
    // Seed the random number generator using the current time.
    // This ensures a different set of stars each time the program runs.
    srand(time(NULL));

    for (int i = 0; i < NUM_STARS; i++) {
        // Generate random X, Y, Z coordinates for each star.
        // (rand() / (float)RAND_MAX) gives a float between 0.0 and 1.0.
        // Multiplying by STARFIELD_SIZE and subtracting half centers the starfield around the origin.
        stars[i].x = (float)rand() / RAND_MAX * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
        stars[i].y = (float)rand() / RAND_MAX * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
        stars[i].z = (float)rand() / RAND_MAX * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
    }
}


void update(void)
{
	// Move the camera forward along the Z-axis.
    // This creates the illusion of flying through the starfield.
    cameraZ += 0.05f; // Adjust this value to change speed

    // If the camera moves too far forward (past the positive boundary of the starfield),
    // reset its Z position to the negative boundary. This creates an infinite looping effect.
    if (cameraZ > STARFIELD_SIZE / 2.0f) {
        //cameraZ = -STARFIELD_SIZE / 2.0f;
    }

    // Optional: Add subtle rotation to the camera for a more dynamic view.
     //cameraYaw += 0.01f;   // Rotate slowly around Y-axis
     //cameraPitch += 0.01f; // Rotate slowly around X-axis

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
