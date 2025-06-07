/*
Solar System
Earth Sun
revolution
key press and animation

Y - earth around sun y - in opposide direction

D - earth rotates d - in opposide direction

Y + D =  both

SPHERE
*/

#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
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

GLUquadric *quadric = NULL;

// Albedo PBR Superbible 7th edition
// Lights
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightPosition[] = {0.0f, 10.0f, 0.0f, 1.0f};

GLfloat mat_diffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};   // White diffuse
GLfloat mat_ambient[] = {0.0f, 0.0f, 0.0f, 1.0f};   // Soft ambient
GLfloat mat_specular[] = {0.5f, 0.5f, 0.5f, 1.0f};  // Some specular
GLfloat mat_shininess = 10.0;

GLfloat spotLightDirection[] = {0.0f, -1.0f, 0.0f, 1.0f};

const GLfloat angleCutOff = 30.0f;
const GLfloat angleExponent = 30.0f;


BOOL bLight = FALSE;

// Grid dimensions
int GRID_SIZE = 50;         // Number of quads along one dimension (e.g., 50x50)
float QUAD_SIZE = 0.5f;     // Size of each individual quad

void drawFloor();
	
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
	
	// Initialize Quadric
	quadric = gluNewQuadric();
	
	// set sun's polygon property 
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	// Light Configuration
	glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);	// light float array, ambient lighting
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);	// diffused lighting
	glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);	// light specular
	
	// spotlight
	glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, spotLightDirection);
	
	// Set the cutoff angle (in degrees, max is 90)
	glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, angleCutOff);

	// Set the spotlight exponent for concentration (higher = more focused)
	glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, angleExponent);

	// Set attenuation factors for realistic light falloff
	glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.5f);
	glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.01f);
	glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.01f);
	
	glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
	glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
	glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
	glMaterialf(GL_FRONT, GL_SHININESS, mat_shininess);

	glEnable(GL_LIGHT0);
	glEnable(GL_AUTO_NORMAL);	// gives normals automatically
	glEnable(GL_NORMALIZE);		// for auto scaling of normals
	glEnable(GL_COLOR_MATERIAL);
	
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
	gluPerspective(45.0f, 	// FOV-Y = field of view
					(GLfloat)width/ (GLfloat)height, 	// aspect ration
					0.1f,	// near
					100.0f);	// far
	
}

void display(void)
{
    // code
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //Set matrix to model view mode
    glMatrixMode(GL_MODELVIEW);

    glLoadIdentity();
    
    gluLookAt(0.0, 10.0, 40.0,  // Camera position (x, y, z)
              0.0, 0.0, 0.0,    // Look-at point (x, y, z)
              0.0, 1.0, 0.0);   // Up vector (y-axis is up)
	
	glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);	// light position
	
    // Draw the horizontal floor made of white quads
    drawFloor();
	
    // Swap buffers
    SwapBuffers(ghdc);
}

// Function to draw the 50x50 grid of quads as a horizontal floor
void drawFloor() {
	
	//float GRID_SPACING = QUAD_SIZE + 0.1f; // Spacing between quads (set to QUAD_SIZE for no gaps)
	float GRID_SPACING = QUAD_SIZE; // Spacing between quads (set to QUAD_SIZE for no gaps)
    
	// Set the drawing color to white for all quads
    glColor3f(1.0f, 1.0f, 1.0f);

    // Save the current modelview matrix before applying transformations for the floor
    glPushMatrix();

    // Translate the entire grid so its effective center is at the origin (0,0,0)
    glTranslatef(-GRID_SIZE * GRID_SPACING / 2.0f + QUAD_SIZE / 2.0f,
                 -5.0f,
                 -GRID_SIZE * GRID_SPACING / 2.0f + QUAD_SIZE / 2.0f);

    // Loop through rows and columns to draw each quad
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            
            // The floor lies on the XZ plane, so Y is always 0.0f.
            float x_pos = i * GRID_SPACING;
            float z_pos = j * GRID_SPACING;

            glBegin(GL_QUADS);
			glNormal3f(0.0f, 1.0f, 0.0f); 
    
            // The quad is drawn horizontally on the XZ plane.
            glVertex3f(x_pos - QUAD_SIZE/2, 0.0f, z_pos - QUAD_SIZE/2);  // Bottom-left
            glVertex3f(x_pos + QUAD_SIZE/2, 0.0f, z_pos - QUAD_SIZE/2);  // Bottom-right
            glVertex3f(x_pos + QUAD_SIZE/2, 0.0f, z_pos + QUAD_SIZE/2);  // Top-right
            glVertex3f(x_pos - QUAD_SIZE/2, 0.0f, z_pos + QUAD_SIZE/2);  // Top-left
            glEnd(); // End drawing the quad
        }
    }

    
    glPopMatrix();
}

void update(void)
{
	
}

void uninitialize(void)
{
    // function declarations
    

    // code
	
	if(quadric)
	{
		gluDeleteQuadric(quadric);	
		quadric = NULL;
		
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
