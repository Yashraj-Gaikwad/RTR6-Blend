// Perspective
#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <mmsystem.h>

// OpenGL Header Files
#include <gl/GL.h>
#include <gl/GLU.h>

// Custom Header Files
#include "OGL.h"

// OpenGL related libraries
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#pragma comment(lib, "winmm.lib")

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

// BHARAT animation variables
GLfloat animateB = -5.0f;	// left

// left top
GLfloat animateH_X = -3.0f;
GLfloat animateH_Y = 3.0f;

GLfloat animateA_X_1 = -1.0f;
GLfloat animateA_Y_1 = -1.0f;

GLfloat animateR_X = 1.0f;
GLfloat animateR_Y = 1.0f;

GLfloat animateA_X_2 = 1.0f;
GLfloat animateA_Y_2 = -1.0f;

GLfloat animateT = 1.0f;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // local funtions
    int initialize(void);
    void display(void);
    void uninitialize(void);
    void toggleFullscreen(void);
    void update(void);
	void resize(int, int);
	void drawFighterPlane();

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
		
		PlaySound(TEXT("Song.wav"), NULL, SND_ASYNC | SND_LOOP);
		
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
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);
	
	//glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	//glColor3f(1.0f, 1.0f, 1.0f);	// White
	//glColor3f(0.07f, 0.53f, 0.03f);	// Green
	
	// All letters will be in Grey Color at start.
	//glColor3f(0.75f, 0.75f, 0.75f);
	
	// Draw B
	// B: Left to Right movement to center. = only x axis
	
	//glLoadIdentity();
	
	//glTranslatef(1.0f, -0.5f, -7.0f);
	
	//drawFighterPlane();
	
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-3.5f, -0.5f, -7.0f);
	
	glTranslatef(animateB, -0.5f, -7.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-3.5f, -0.5f, -7.0f);
	
	glTranslatef(animateB, -0.5f, -7.0f);
	
	glScalef(0.5f, 0.8f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-3.5f, -1.4f, -7.0f);
	
	glTranslatef(animateB, -1.4f, -7.0f);
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.7f, -0.67f, -7.0f);
	
	glTranslatef(animateB + 0.8f, -0.67f, -7.0f);
	
	glScalef(0.5f, 1.7f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 right
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.7f, -1.37f, -7.0f);
	
	glTranslatef(animateB + 0.8f, -1.37f, -7.0f);
	
	glScalef(0.5f, 1.45f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	//glTranslatef(-3.2f, 0.5f, -7.0f);
	glTranslatef(animateB + 0.3f, 0.5f, -7.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	//glTranslatef(-3.2f, -0.4f, -7.0f);
	glTranslatef(animateB + 0.3f, -0.4f, -7.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - bottom
	// Set it to identity matrix
	glLoadIdentity();
	
	//glTranslatef(-3.2f, -1.2f, -7.0f);
	glTranslatef(animateB + 0.3f, -1.2f, -7.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	
	// Draw H
	// H: Left Top corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.2f, -0.7f, -7.0f);
	
	glTranslatef(animateH_X, animateH_Y, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-2.2f, -0.7f, -7.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-2.2f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-1.4f, -0.7f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-1.4f, -0.7f, -7.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-1.4f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(-1.8f, -0.4f, -7.0f);
	
	glScalef(1.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	
	// Draw A
	// A: Left Bottom corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(0.0f, -0.67f, -7.0f);
	
	glScalef(0.5f, 1.7f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(0.0f, -0.7f, -7.0f);
	
	glScalef(0.5f, 0.9f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(0.0f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-0.8f, -0.5f, -7.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-0.8f, -0.7f, -7.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-0.8f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(-0.4f, -0.4f, -7.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(-0.4f, 0.5f, -7.0f);
	
	glScalef(1.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	
	
	
	// Draw R
	// R: Right Top corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(0.5f, -0.5f, -7.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(0.5f, -0.7f, -7.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(0.5f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(0.8f, -0.4f, -7.0f);
	
	glScalef(1.4f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(0.74f, 0.5f, -7.0f);
	
	glScalef(1.7f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(1.18f, -0.66f, -7.0f);
	
	glScalef(0.5f, 1.69f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// R \
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(0.8f, -1.72f, -7.0f);
	
	glScalef(0.5f, 1.9f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.0f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.4f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.5f, 0.37f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.9f, 0.37f, 0.0f);	// right bottom
	
	glEnd();
	
	
	
	// Draw A
	// A: Right Bottom corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(1.7f, -0.67f, -7.0f);
	
	glScalef(0.5f, 1.7f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(1.7f, -0.7f, -7.0f);
	
	glScalef(0.5f, 0.9f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(1.7f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(2.5f, -0.5f, -7.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(2.5f, -0.7f, -7.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(2.5f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(2.0f, -0.4f, -7.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(2.1f, 0.5f, -7.0f);
	
	glScalef(1.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw T
	// T: Right to Left movement to center =  only X
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(3.5f, -0.5f, -7.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(3.5f, -0.7f, -7.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(3.5f, -1.8f, -7.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 1.0f, 1.0f);	// White
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.07f, 0.53f, 0.03f);	// Green
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	glTranslatef(3.5f, 0.5f, -7.0f);
	
	glScalef(2.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	animateB += 0.0001f;
	if(animateB >= -3.5f)
	{
		animateB = -3.5f;
	}
	
	animateH_X += 0.0001f;
	if(animateH_X >= -2.2f)
	{
		animateH_X = -2.2f;
	}	
	
	animateH_Y -= 0.0001f;
	if(animateH_Y <= -0.7f)
	{
		animateH_Y = -0.7f;
	}
}

void drawFighterPlane() {
    
	// draw Body
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.55f, 0.6f);	// bluish grey
	
	glVertex3f(0.2f, 0.2f, 0.0f);	// top right
	glVertex3f(-0.2f, 0.2f, 0.0f);	// top left
	glVertex3f(-0.2f, -0.2f, 0.0f);	// bottom left
	glVertex3f(0.2f, -0.2f, 0.0f);	// bottom right
	
	glEnd();
	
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
