// Perspective
#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <mmsystem.h>
#include <math.h>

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
GLfloat animateB = -10.0f;	// left

// left top
GLfloat animateH_X = -12.0f;
GLfloat animateH_Y = 9.0f;

// left bottom
GLfloat animateA_X_1 = -17.0f;
GLfloat animateA_Y_1 = -17.5f;

// right top
GLfloat animateR_X = 20.0f;
GLfloat animateR_Y = 19.0f;

// right bottom
GLfloat animateA_X_2 = 26.0f;
GLfloat animateA_Y_2 = -25.0f;

// right
GLfloat animateT = 30.0f;

GLfloat animatePlane1 = -10.0f;
GLfloat animatePlane2 = 0.0f;
GLfloat animatePlane3 = 0.0f;

// Time control
float animationTime = 0.0f;
float deltaTime = 0.02f;

// Letter positions (final)
typedef struct {
    float x, y;
} Vec2;

Vec2 letterPositions[6] = {
    {-3.0f, 0.0f},  // B
    {-1.8f, 0.0f},  // H
    {-0.6f, 0.0f},  // A
    {0.6f, 0.0f},   // R
    {1.8f, 0.0f},   // A
    {3.0f, 0.0f}    // T
};

// Letter start positions (off-screen)
Vec2 letterStarts[6] = {
    {-8.0f, 0.0f},    // B: Left to right
    {-8.0f, 5.0f},    // H: Left top corner to center
    {-8.0f, -5.0f},   // A: Left bottom corner to center
    {8.0f, 5.0f},     // R: Right top corner to center
    {8.0f, -5.0f},    // A: Right bottom corner to center
    {8.0f, 0.0f}      // T: Right to left
};

// Letter current positions (animated)
Vec2 letterCurrent[6];

// Flags to check if letters settled
bool lettersSettled = false;

// Plane positions and states
typedef struct {
    float x, y;
    float progress; // 0 to 1 along path
    bool active;
} Plane;

Plane planeMiddle = { -8.0f, 0.0f, 0.0f, false };
Plane planeTop = { -8.0f, 5.0f, 0.0f, false };
Plane planeBottom = { -8.0f, -5.0f, 0.0f, false };

// Fade-in alpha for tricolor on letters
float tricolorAlpha[6] = {0,0,0,0,0,0};

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // local funtions
    int initialize(void);
    void display(void);
    void uninitialize(void);
    void toggleFullscreen(void);
    void update(void);
	void resize(int, int);
	void drawFighterPlane1();
	void drawFighterPlane2();
	void drawFighterPlane3();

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
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	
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
	// function declarations
	void drawColoredB();
	void drawColoredH();
	void drawColoredA1();
	void drawColoredR();
	void drawColoredA2();
	void drawColoredT();
	
	void drawGrayB();
	void drawGrayH();
	void drawGrayA1();
	void drawGrayR();
	void drawGrayA2();
	void drawGrayT();
	
	float lerp(float a, float b, float t);
	void updateLetters(float t);
	void drawLetter(int index);
	
	void drawFilledCircle(float cx, float cy, float cz, float r, float R, float G, float B);
	void drawIAFInsignia(float cx, float cy, float cz, float radius);
	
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
	
	// Initialize letter current positions to starts
    for (int i=0; i<6; i++) {
        letterCurrent[i] = letterStarts[i];
    }

	drawGrayB();
	drawGrayH();
	drawGrayA1();
	drawGrayR();
	drawGrayA2();
	drawGrayT();
	
	drawFighterPlane1();
	//drawFighterPlane2();
	//drawFighterPlane3();
	
	//if(animateT == 3.5f)
		//drawColoredB();
	
	
	//drawColoredH();
	//drawColoredA1();
	//drawColoredR();
	//drawColoredA2();
	//drawColoredT();
	
    // swap the buffers
    SwapBuffers(ghdc);
}

// Utility: Linear interpolation
float lerp(float a, float b, float t) {
    return a + t*(b - a);
}

// Utility: Move letter from start to final position over 3 seconds
void updateLetters(float t) {
    // t from 0 to 1
    if (t > 1.0f) t = 1.0f;
    for (int i=0; i<6; i++) {
        letterCurrent[i].x = lerp(letterStarts[i].x, letterPositions[i].x, t);
        letterCurrent[i].y = lerp(letterStarts[i].y, letterPositions[i].y, t);
    }
}

// Draw grey letter at current position
void drawLetter(int index) {
    glPushMatrix();
    glTranslatef(letterCurrent[index].x, letterCurrent[index].y, 0.0f);
    glColor3f(0.6f, 0.6f, 0.6f);

    switch(index) {
        case 0: drawLetterB(); break;
        case 1: drawLetterH(); break;
        case 2: drawLetterA(); break;
        case 3: drawLetterR(); break;
        case 4: drawLetterA(); break;
        case 5: drawLetterT(); break;
    }
    glPopMatrix();
}

void drawGrayB()
{
	// Draw B
	// B: Left to Right movement to center. = only x axis
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-3.5f, -0.5f, -6.0f);
	
	glTranslatef(animateB, -0.5f, -6.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-3.5f, -0.5f, -6.0f);
	
	glTranslatef(animateB, -0.5f, -6.0f);
	
	glScalef(0.5f, 0.8f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-3.5f, -1.4f, -6.0f);
	
	glTranslatef(animateB, -1.4f, -6.0f);
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.7f, -0.67f, -6.0f);
	
	glTranslatef(animateB + 0.8f, -0.67f, -6.0f);
	
	glScalef(0.5f, 1.7f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 right
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.7f, -1.37f, -6.0f);
	
	glTranslatef(animateB + 0.8f, -1.37f, -6.0f);
	
	glScalef(0.5f, 1.45f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	//glTranslatef(-3.2f, 0.5f, -6.0f);
	glTranslatef(animateB + 0.3f, 0.5f, -6.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	//glTranslatef(-3.2f, -0.4f, -6.0f);
	glTranslatef(animateB + 0.3f, -0.4f, -6.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - bottom
	// Set it to identity matrix
	glLoadIdentity();
	
	//glTranslatef(-3.2f, -1.2f, -6.0f);
	glTranslatef(animateB + 0.3f, -1.2f, -6.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}

void drawGrayH()
{
	// Draw H
	// H: Left Top corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.2f, -0.7f, -6.0f);
	
	glTranslatef(animateH_X, animateH_Y, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.2f, -0.7f, -6.0f);
	
	glTranslatef(animateH_X, animateH_Y, -6.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	//glTranslatef(-2.2f, -1.8f, -6.0f);
	
	glTranslatef(animateH_X, animateH_Y - 1.1f, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(-1.4f, -0.7f, -6.0f);
	
	glTranslatef(animateH_X + 0.8f, animateH_Y, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(-1.4f, -0.7f, -6.0f);
	
	glTranslatef(animateH_X + 0.8f, animateH_Y, -6.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(-1.4f, -1.8f, -6.0f);
	
	glTranslatef(animateH_X + 0.8f, animateH_Y - 1.1f, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(-1.8f, -0.4f, -6.0f);
	glTranslatef(animateH_X + 0.4f, animateH_Y + 0.3f, -6.0f);
	
	glScalef(1.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}

void drawGrayA1()
{
	// Draw A1
	// A: Left Bottom corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(0.0f, -0.67f, -6.0f);
	
	glTranslatef(animateA_X_1, animateA_Y_1, -6.0f);
	
	glScalef(0.5f, 1.7f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(0.0f, -0.7f, -6.0f);
	
	glTranslatef(animateA_X_1, animateA_Y_1 - 0.03, -6.0f);
	
	glScalef(0.5f, 0.9f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(0.0f, -1.8f, -6.0f);
	
	glTranslatef(animateA_X_1, animateA_Y_1 - 1.14, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(-0.8f, -0.5f, -6.0f);
	
	glTranslatef(animateA_X_1 - 0.8f, animateA_Y_1 + 0.16, -6.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(-0.8f, -0.7f, -6.0f);
	
	glTranslatef(animateA_X_1 - 0.8f, animateA_Y_1 + 0.07, -6.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(-0.8f, -1.8f, -6.0f);
	
	glTranslatef(animateA_X_1 - 0.8f, animateA_Y_1 - 1.13, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(-0.4f, -0.4f, -6.0f);
	glTranslatef(animateA_X_1 - 0.4f, animateA_Y_1 + 0.27f, -6.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(-0.4f, 0.5f, -6.0f);
	glTranslatef(animateA_X_1 - 0.4f, animateA_Y_1 + 1.17f, -6.0f);
	
	glScalef(1.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}

void drawGrayR()
{
	// Draw R
	// R: Right Top corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(0.5f, -0.5f, -6.0f);
	
	glTranslatef(animateR_X, animateR_Y, -6.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(0.5f, -0.7f, -6.0f);
	
	glTranslatef(animateR_X, animateR_Y - 0.2f, -6.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(0.5f, -1.8f, -6.0f);
	
	glTranslatef(animateR_X, animateR_Y - 1.3f, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(1.0f, -0.49f, -8.0f);
	
	glTranslatef(animateR_X + 0.38f, animateR_Y + 0.04f, -6.0f);
	
	glScalef(2.0f, 0.60f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(0.74f, 0.5f, -6.0f);
	
	glTranslatef(animateR_X + 0.34f, animateR_Y + 1.00f, -6.0f);
	
	glScalef(1.2f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(1.18f, -0.66f, -6.0f);
	
	glTranslatef(animateR_X + 0.68f, animateR_Y - 0.16f, -6.0f);
	
	glScalef(0.5f, 1.69f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// R \
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(0.8f, -1.72f, -6.0f);
	
	glTranslatef(animateR_X + 0.2f, animateR_Y - 1.20f, -6.0f);
	
	glScalef(0.5f, 1.9f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.0f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.4f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.5f, 0.37f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.9f, 0.37f, 0.0f);	// right bottom
	
	glEnd();
	
}

void drawGrayA2()
{
	// Draw A2
	// A: Right Bottom corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(1.7f, -0.67f, -6.0f);
	
	glTranslatef(animateA_X_2, animateA_Y_2 + 0.03f, -6.0f);
	
	glScalef(0.5f, 1.7f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(1.7f, -0.7f, -6.0f);
	
	glTranslatef(animateA_X_2, animateA_Y_2, -6.0f);
	
	glScalef(0.5f, 0.9f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(1.7f, -1.8f, -6.0f);
	
	glTranslatef(animateA_X_2, animateA_Y_2 - 1.1f, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(2.5f, -0.5f, -6.0f);
	
	glTranslatef(animateA_X_2 + 0.8f, animateA_Y_2 + 0.2f, -6.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(2.5f, -0.7f, -6.0f);
	
	glTranslatef(animateA_X_2 + 0.8f, animateA_Y_2, -6.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(2.5f, -1.8f, -6.0f);
	
	glTranslatef(animateA_X_2 + 0.8f, animateA_Y_2 - 1.1f, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - middle 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(2.0f, -0.4f, -6.0f);
	
	glTranslatef(animateA_X_2 + 0.5f, animateA_Y_2 + 0.3f, -6.0f);
	
	glScalef(2.0f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(2.1f, 0.5f, -6.0f);
	
	glTranslatef(animateA_X_2 + 0.4f, animateA_Y_2 + 1.2f, -6.0f);
	
	glScalef(1.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}

void drawGrayT()
{
	// Draw T
	// T: Right to Left movement to center =  only X
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(3.5f, -0.5f, -6.0f);
	
	glTranslatef(animateT, -0.5f, -6.0f);
	
	glScalef(0.5f, 1.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(3.5f, -0.7f, -6.0f);
	
	glTranslatef(animateT, -0.7f, -6.0f);
	
	glScalef(0.5f, 1.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	// glTranslatef(3.5f, -1.8f, -6.0f);
	
	glTranslatef(animateT, -1.8f, -6.0f);
	
	glScalef(0.5f, 2.0f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Draw - top 
	// Set it to identity matrix
	glLoadIdentity();
	
	// glTranslatef(3.5f, 0.5f, -6.0f);
	
	glTranslatef(animateT, 0.5f, -6.0f);
	
	glScalef(2.5f, 0.5f, 1.0f);
	
	glBegin(GL_QUADS);
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	
	glColor3f(0.5f, 0.5f, 0.5f); // light gray
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}


void drawColoredB()
{
	// Draw B
	// B: Left to Right movement to center. = only x axis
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
	
}

void drawColoredH()
{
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
	//glTranslatef(-2.2f, -0.7f, -7.0f);
	
	glTranslatef(animateH_X, animateH_Y, -7.0f);
	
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
	//glTranslatef(-2.2f, -1.8f, -7.0f);
	
	glTranslatef(animateH_X, animateH_Y - 1.1f, -7.0f);
	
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
	
}

void drawColoredA1()
{
	// Draw A1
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
	
}

void drawColoredR()
{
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
	
	glTranslatef(1.0f, -0.49f, -8.0f);
	
	glScalef(2.3f, 0.64f, 1.0f);
	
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
	
	
}

void drawColoredA2()
{
	// Draw A2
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
	
}

void drawColoredT()
{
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
	
}


void drawFighterPlane1() {
    
	// glColor3f(0.0f, 0.5f, 0.0f); // Military green or olive
	// glColor3f(0.3f, 0.3f, 0.3f); // Dark gray
	// glColor3f(0.0f, 0.5f, 1.0f); // Baby blue
	// glColor3f(0.5f, 0.5f, 0.5f); // Gray
	// glColor3f(0.0f, 0.5f, 0.5f); // Blue-green
	
	// Body
	
	
	glLoadIdentity();
	
	// glTranslatef(0.0f, -1.5f, -20.0f);
	
	glTranslatef(animatePlane1, -1.5f, -20.0f);
	
	glScalef(7.0f, 1.5f, 1.0f);
	
	glColor3f(0.2f, 0.2f, 0.2f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// top missile 1
	glLoadIdentity();
	
	// glTranslatef(-0.2f, -1.0f, -20.0f);
	
	glTranslatef(animatePlane1 + 0.2f, -1.0f, -20.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	// cone
	// glTranslatef(0.6f, 0.3f, -20.0f);
	glTranslatef(animatePlane1 + 0.6f, 0.3f, -20.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// top missile 2
	glLoadIdentity();
	
	// glTranslatef(0.2f, -1.3f, -20.0f);
	glTranslatef(animatePlane1, -1.3f, -20.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	// glTranslatef(1.0f, 0.0f, -20.0f);
	glTranslatef(animateB, 0.0f, -20.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 1
	glLoadIdentity();
	
	// glTranslatef(-0.1f, -3.1f, -20.0f);
	glTranslatef(animateB, -3.1f, -20.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	// glTranslatef(0.7f, -1.8f, -20.0f);
	glTranslatef(animatePlane1, -1.8f, -20.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 2
	glLoadIdentity();
	
	// glTranslatef(0.2f, -2.8f, -20.0f);
	glTranslatef(animatePlane1, -2.8f, -20.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	// glTranslatef(1.0f, -1.5f, -20.0f);
	glTranslatef(animatePlane1, -1.5f, -20.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();


	// Big Wings 
	// left
	glLoadIdentity();
	
	// glTranslatef(-0.5f, -0.7f, -20.0f);
	glTranslatef(animatePlane1, -0.7f, -20.0f);
	
	glScalef(2.0f, 1.0f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.2f, 1.5f, 0.0f);	// right top
	glVertex3f(0.0f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Big Wings 
	// Right
	glLoadIdentity();
	
	// glTranslatef(-0.5f, -2.4f, -20.0f);
	glTranslatef(animatePlane1, -2.4f, -20.0f);
	
	glScalef(2.0f, 1.0f, 1.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(0.0f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	// Top
	glLoadIdentity();
	
	// glTranslatef(1.4f, -1.5f, -20.0f);
	glTranslatef(animatePlane1, -1.5f, -20.0f);
	
	glScalef(5.0f, 0.6f, 1.0f);
	
    glColor3f(0.2f, 0.2f, 0.2f); // Dark gray
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Bottom
	glLoadIdentity();
	
	// glTranslatef(-1.4f, -0.3f, -20.0f);
	glTranslatef(animatePlane1, -0.3f, -20.0f);

	glScalef(2.0f, 0.2f, 1.0f);
	
	glRotatef(180.0f, 0.0f, 0.0f, 1.0f);
	
    glColor3f(1.0f, 0.6f, 0.0f);  // Darker orange
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Missiles
	// top wing
	glLoadIdentity();
	
	// glTranslatef(-0.4f, -0.7f, -20.0f);
	glTranslatef(animatePlane1, -0.7f, -20.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// bottom wing
	glLoadIdentity();
	
	// glTranslatef(-0.4f, -3.5f, -20.0f);
	glTranslatef(animatePlane1, -3.5f, -20.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	// Draw insignia at (x, y, z) with desired radius
	glLoadIdentity();
	
	// glTranslatef(-0.05f, 0.05f, -6.0f);
	glTranslatef(animatePlane1, 0.05f, -6.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
	drawIAFInsignia(0.0f, 0.0f, 0.0f, 0.1f);

	// Draw insignia at (x, y, z) with desired radius
	glLoadIdentity();
	
	// glTranslatef(-0.05f, -0.4f, -6.0f);
	glTranslatef(animatePlane1, -0.4f, -6.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
	drawIAFInsignia(0.0f, 0.0f, 0.0f, 0.1f);
	
	// Draw Cockpit
	glLoadIdentity();
	
	// glTranslatef(0.8f, -1.2f, -20.0f);
	glTranslatef(animatePlane1, -1.2f, -20.0f);
	
	glScalef(1.0f, 0.5f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(0.4f, 1.5f, 0.0f);	// left top
	glVertex3f(0.4f, 1.0f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.0f, 0.0f);	// right bottom
	
	glEnd();
		
	glLoadIdentity();
	
	// glTranslatef(1.6f, -0.95f, -20.0f);
	glTranslatef(animatePlane1, -0.95f, -20.0f);
	
	glScalef(1.0f, 0.25f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();
	
	// Back wings
	// left
	glLoadIdentity();
	
	// glTranslatef(-1.4f, -0.46f, -20.0f);
	glTranslatef(animatePlane1, -0.46f, -20.0f);
	
	glScalef(0.7f, 0.4f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.1f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.2f, 1.5f, 0.0f);	// left top
	glVertex3f(0.0f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.4f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// right
	glLoadIdentity();
	
	// glTranslatef(-1.32f, -1.5f, -20.0f);
	glTranslatef(animatePlane1, -1.5f, -20.0f);
	
	glScalef(0.7f, 0.4f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.3f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.3f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.0f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}

// Function to draw a filled circle
void drawFilledCircle(float cx, float cy, float cz, float r, float R, float G, float B) {
    int num_segments = 100;
    glColor3f(R, G, B);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(cx, cy, cz); // Center
    for (int i = 0; i <= num_segments; i++) {
        float theta = 2.0f * 3.1415926f * ((float)i / (float)num_segments);
        float x = r * cosf(theta);
        float y = r * sinf(theta);
        glVertex3f(cx + x, cy + y, cz);
    }
    glEnd();
}

// Function to draw the IAF Insignia
void drawIAFInsignia(float cx, float cy, float cz, float radius) {
    // Outer circle - Orange
    drawFilledCircle(cx, cy, cz, radius, 1.0f, 0.6f, 0.0f); // Orange (approx. RGB 255,153,0)
    // Middle circle - White
    drawFilledCircle(cx, cy, cz, radius * 0.67f, 1.0f, 1.0f, 1.0f); // White
    // Inner circle - Green
    drawFilledCircle(cx, cy, cz, radius * 0.34f, 0.0f, 0.5f, 0.0f); // Dark Green
}

void drawFighterPlane2() {
    
	// glColor3f(0.0f, 0.5f, 0.0f); // Military green or olive
	// glColor3f(0.3f, 0.3f, 0.3f); // Dark gray
	// glColor3f(0.0f, 0.5f, 1.0f); // Baby blue
	// glColor3f(0.5f, 0.5f, 0.5f); // Gray
	// glColor3f(0.0f, 0.5f, 0.5f); // Blue-green
	
	// Body
	
	
	glLoadIdentity();
	
	glTranslatef(0.0f, -1.5f, -7.0f);
	
	glScalef(7.0f, 1.5f, 1.0f);
	
	glColor3f(0.2f, 0.2f, 0.2f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// top missile 1
	glLoadIdentity();
	
	glTranslatef(-0.2f, -1.0f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(0.6f, 0.3f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// top missile 2
	glLoadIdentity();
	
	glTranslatef(0.2f, -1.3f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(1.0f, 0.0f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 1
	glLoadIdentity();
	
	glTranslatef(-0.1f, -3.1f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(0.7f, -1.8f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 2
	glLoadIdentity();
	
	glTranslatef(0.2f, -2.8f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(1.0f, -1.5f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();


	// Big Wings 
	// left
	glLoadIdentity();
	
	glTranslatef(-0.5f, -0.7f, -7.0f);
	
	glScalef(2.0f, 1.0f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.2f, 1.5f, 0.0f);	// right top
	glVertex3f(0.0f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Big Wings 
	// Right
	glLoadIdentity();
	
	glTranslatef(-0.5f, -2.4f, -7.0f);
	
	glScalef(2.0f, 1.0f, 1.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(0.0f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	// Top
	glLoadIdentity();
	
	glTranslatef(1.4f, -1.5f, -7.0f);
	
	glScalef(5.0f, 0.6f, 1.0f);
	
    glColor3f(0.2f, 0.2f, 0.2f); // Dark gray
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Bottom
	glLoadIdentity();
	
	glTranslatef(-1.4f, -0.3f, -7.0f);

	glScalef(2.0f, 0.2f, 1.0f);
	
	glRotatef(180.0f, 0.0f, 0.0f, 1.0f);
	
    glColor3f(1.0f, 1.0f, 1.0f);  // Darker orange
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Missiles
	// top wing
	glLoadIdentity();
	
	glTranslatef(-0.4f, -0.7f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// bottom wing
	glLoadIdentity();
	
	glTranslatef(-0.4f, -3.5f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	// Draw insignia at (x, y, z) with desired radius
	glLoadIdentity();
	
	glTranslatef(-0.05f, 0.05f, -2.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
	drawIAFInsignia(0.0f, 0.0f, 0.0f, 0.1f);

	// Draw insignia at (x, y, z) with desired radius
	glLoadIdentity();
	
	glTranslatef(-0.05f, -0.4f, -2.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
	drawIAFInsignia(0.0f, 0.0f, 0.0f, 0.1f);
	
	// Draw Cockpit
	glLoadIdentity();
	
	glTranslatef(0.8f, -1.2f, -7.0f);
	
	glScalef(1.0f, 0.5f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(0.4f, 1.5f, 0.0f);	// left top
	glVertex3f(0.4f, 1.0f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.0f, 0.0f);	// right bottom
	
	glEnd();
		
	glLoadIdentity();
	
	glTranslatef(1.6f, -0.95f, -7.0f);
	
	glScalef(1.0f, 0.25f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();
	
	// Back wings
	// left
	glLoadIdentity();
	
	glTranslatef(-1.4f, -0.46f, -7.0f);
	
	glScalef(0.7f, 0.4f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.1f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.2f, 1.5f, 0.0f);	// left top
	glVertex3f(0.0f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.4f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// right
	glLoadIdentity();
	
	glTranslatef(-1.32f, -1.5f, -7.0f);
	
	glScalef(0.7f, 0.4f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.3f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.3f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.0f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}

void drawFighterPlane3() {
    
	// glColor3f(0.0f, 0.5f, 0.0f); // Military green or olive
	// glColor3f(0.3f, 0.3f, 0.3f); // Dark gray
	// glColor3f(0.0f, 0.5f, 1.0f); // Baby blue
	// glColor3f(0.5f, 0.5f, 0.5f); // Gray
	// glColor3f(0.0f, 0.5f, 0.5f); // Blue-green
	
	// Body
	
	
	glLoadIdentity();
	
	glTranslatef(0.0f, -1.5f, -7.0f);
	
	glScalef(7.0f, 1.5f, 1.0f);
	
	glColor3f(0.2f, 0.2f, 0.2f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.2f, 0.8f, 0.0f);	// right top
	glVertex3f(-0.2f, 0.8f, 0.0f);	// left top
	glVertex3f(-0.2f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// top missile 1
	glLoadIdentity();
	
	glTranslatef(-0.2f, -1.0f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(0.6f, 0.3f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// top missile 2
	glLoadIdentity();
	
	glTranslatef(0.2f, -1.3f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(1.0f, 0.0f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 1
	glLoadIdentity();
	
	glTranslatef(-0.1f, -3.1f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(0.7f, -1.8f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 2
	glLoadIdentity();
	
	glTranslatef(0.2f, -2.8f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	glLoadIdentity();
	
	glTranslatef(1.0f, -1.5f, -7.0f);
	
	glScalef(0.5f, 0.1f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();


	// Big Wings 
	// left
	glLoadIdentity();
	
	glTranslatef(-0.5f, -0.7f, -7.0f);
	
	glScalef(2.0f, 1.0f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.2f, 1.5f, 0.0f);	// right top
	glVertex3f(0.0f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// Big Wings 
	// Right
	glLoadIdentity();
	
	glTranslatef(-0.5f, -2.4f, -7.0f);
	
	glScalef(2.0f, 1.0f, 1.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(0.0f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	// Top
	glLoadIdentity();
	
	glTranslatef(1.4f, -1.5f, -7.0f);
	
	glScalef(5.0f, 0.6f, 1.0f);
	
    glColor3f(0.2f, 0.2f, 0.2f); // Dark gray
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Bottom
	glLoadIdentity();
	
	glTranslatef(-1.4f, -0.3f, -7.0f);

	glScalef(2.0f, 0.2f, 1.0f);
	
	glRotatef(180.0f, 0.0f, 0.0f, 1.0f);
	
    glColor3f(0.0f, 0.5f, 0.0f);  // Darker orange
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Missiles
	// top wing
	glLoadIdentity();
	
	glTranslatef(-0.4f, -0.7f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// bottom wing
	glLoadIdentity();
	
	glTranslatef(-0.4f, -3.5f, -7.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.1f, 1.4f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);	// right bottom
	
	glEnd();
	
	
	// Draw insignia at (x, y, z) with desired radius
	glLoadIdentity();
	
	glTranslatef(-0.05f, 0.05f, -2.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
	drawIAFInsignia(0.0f, 0.0f, 0.0f, 0.1f);

	// Draw insignia at (x, y, z) with desired radius
	glLoadIdentity();
	
	glTranslatef(-0.05f, -0.4f, -2.0f);
	
	glScalef(1.0f, 1.0f, 1.0f);
	
	drawIAFInsignia(0.0f, 0.0f, 0.0f, 0.1f);
	
	// Draw Cockpit
	glLoadIdentity();
	
	glTranslatef(0.8f, -1.2f, -7.0f);
	
	glScalef(1.0f, 0.5f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.8f, 1.5f, 0.0f);	// right top
	glVertex3f(0.4f, 1.5f, 0.0f);	// left top
	glVertex3f(0.4f, 1.0f, 0.0f);	// left bottom
	glVertex3f(0.8f, 1.0f, 0.0f);	// right bottom
	
	glEnd();
		
	glLoadIdentity();
	
	glTranslatef(1.6f, -0.95f, -7.0f);
	
	glScalef(1.0f, 0.25f, 1.0f);
	
    glColor3f(0.5f, 0.5f, 0.5f);  // Silver (light gray)
	
	glBegin(GL_TRIANGLES);

    glVertex3f(0.2f, 1.5f, 0.0f);  // right top
    glVertex3f(0.0f, 2.0f, 0.0f);  // left top
    glVertex3f(0.0f, 1.0f, 0.0f);  // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();
	
	// Back wings
	// left
	glLoadIdentity();
	
	glTranslatef(-1.4f, -0.46f, -7.0f);
	
	glScalef(0.7f, 0.4f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.1f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.2f, 1.5f, 0.0f);	// left top
	glVertex3f(0.0f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.4f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
	// right
	glLoadIdentity();
	
	glTranslatef(-1.32f, -1.5f, -7.0f);
	
	glScalef(0.7f, 0.4f, 1.0f);
	
	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);
	
    glColor3f(0.3f, 0.3f, 0.3f);  // Deeper dark grey
	
	glBegin(GL_QUADS);
	
	glVertex3f(0.3f, 1.5f, 0.0f);	// right top
	glVertex3f(-0.1f, 1.5f, 0.0f);	// left top
	glVertex3f(-0.3f, 0.4f, 0.0f);	// left bottom
	glVertex3f(0.0f, 0.4f, 0.0f);	// right bottom
	
	glEnd();
	
}

void update(void)
{
	animatePlane1 += 0.003f;
	if(animatePlane1 >= 25.0f)
	{
		animatePlane1 = 25.0f;
	}
	
	animatePlane2 += 0.0003f;
	if(animatePlane2 >= -3.5f)
	{
		animatePlane2 = -3.5f;
	}
	
	animatePlane2 += 0.0003f;
	if(animatePlane2 >= -3.5f)
	{
		animatePlane2 = -3.5f;
	}
	
	animateB += 0.0003f;
	if(animateB >= -3.5f)
	{
		animateB = -3.5f;
	}
	
	animateH_X += 0.0003f;
	if(animateH_X >= -2.2f)
	{
		animateH_X = -2.2f;
	}	
	
	animateH_Y -= 0.0003f;
	if(animateH_Y <= -0.7f)
	{
		animateH_Y = -0.7f;
	}
	
	animateA_X_1 += 0.0003f;
	if(animateA_X_1 >= 0.0f)
	{
		animateA_X_1 = 0.0f;
	}	
	
	animateA_Y_1 += 0.0003f;
	if(animateA_Y_1 >= -0.67f)
	{
		animateA_Y_1 = -0.67f;
	}
	
	animateR_X -= 0.0003f;
	if(animateR_X <= 0.5f)
	{
		animateR_X = 0.5f;
	}	
	
	animateR_Y -= 0.0003f;
	if(animateR_Y <= -0.5f)
	{
		animateR_Y = -0.5f;
	}
	
	animateA_X_2 -= 0.0003f;
	if(animateA_X_2 <= 1.7f)
	{
		animateA_X_2 = 1.7f;
	}	
	
	animateA_Y_2 += 0.0003f;
	if(animateA_Y_2 >= -0.7f)
	{
		animateA_Y_2 = -0.7f;
	}

	animateT -= 0.0003f;
	if(animateT <= 3.5f)
	{
		animateT = 3.5f;
	}	
	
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
