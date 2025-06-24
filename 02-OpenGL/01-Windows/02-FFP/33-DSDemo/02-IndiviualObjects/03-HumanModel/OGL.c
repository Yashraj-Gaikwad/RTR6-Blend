// Perspective

#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// OpenGL Header Files
//#include <GL/freeglut.h>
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

// Rotation angles
float angleCube = 0.0f;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// r,g,b,a
GLfloat lightAmbient[] = {1.0f, 1.0f, 1.0f, 1.0f};	// grey
GLfloat lightDiffused[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white light
GLfloat lightPosition[] = {0.0f, 0.0f, 2.0f, 1.0f};	// x, y, z, w

BOOL bLight = FALSE;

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
	
	// Light Configuration
	glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);	// light float array, ambient lighting
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffused);	// diffused lighting
	glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);	// light position
	
	glEnable(GL_LIGHT0);
		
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
	void drawHuman();
	void drawSolidCube(float size);
	void drawSolidSphere(float radius, int slices, int stacks);
	
    // Clear OpenGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Set matrix mode
    glMatrixMode(GL_MODELVIEW);
    
	glLoadIdentity();
    
    glTranslatef(0.0f, -1.0f, -4.0f);  // Move into view
    
	drawHuman();

    // Swap buffers (Win32)
    SwapBuffers(ghdc);
}

void drawHuman() {
    // Head
    glColor3f(1.0f, 0.8f, 0.6f); // Light skin tone
    glPushMatrix();
    glTranslatef(0.0, 1.8, 0.0);
    drawSolidSphere(0.2, 20, 20);
    glPopMatrix();

    // Torso (blue shirt)
    glColor3f(0.2f, 0.3f, 0.8f);
    glPushMatrix();
    glTranslatef(0.0, 1.2, 0.0);
    glScalef(0.3, 0.6, 0.15);
    drawSolidCube(1.0);
    glPopMatrix();

    // Left Arm
    glColor3f(1.0f, 0.8f, 0.6f);
    glPushMatrix();
    glTranslatef(-0.35, 1.3, 0.0);
    glRotatef(10, 0, 0, 1);
    glScalef(0.12, 0.5, 0.12);
    drawSolidCube(1.0);
    glPopMatrix();

    // Right Arm
    glColor3f(1.0f, 0.8f, 0.6f);
    glPushMatrix();
    glTranslatef(0.35, 1.3, 0.0);
    glRotatef(-10, 0, 0, 1);
    glScalef(0.12, 0.5, 0.12);
    drawSolidCube(1.0);
    glPopMatrix();

    // Left Hand (optional)
    glPushMatrix();
    glTranslatef(-0.35, 1.05, 0.0);
    drawSolidSphere(0.05, 10, 10);
    glPopMatrix();

    // Right Hand (optional)
    glPushMatrix();
    glTranslatef(0.35, 1.05, 0.0);
    drawSolidSphere(0.05, 10, 10);
    glPopMatrix();

    // Left Leg
    glColor3f(0.2f, 0.2f, 0.2f); // Dark gray pants
    glPushMatrix();
    glTranslatef(-0.13, 0.6, 0.0);
    glScalef(0.13, 0.6, 0.13);
    drawSolidCube(1.0);
    glPopMatrix();

    // Right Leg
    glColor3f(0.2f, 0.2f, 0.2f);
    glPushMatrix();
    glTranslatef(0.13, 0.6, 0.0);
    glScalef(0.13, 0.6, 0.13);
    drawSolidCube(1.0);
    glPopMatrix();

    // Left Foot (optional)
    glPushMatrix();
    glTranslatef(-0.13, 0.3, 0.05);
    glScalef(0.15, 0.05, 0.25);
    drawSolidCube(1.0);
    glPopMatrix();

    // Right Foot (optional)
    glPushMatrix();
    glTranslatef(0.13, 0.3, 0.05);
    glScalef(0.15, 0.05, 0.25);
    drawSolidCube(1.0);
    glPopMatrix();
}

void drawSolidCube(float size) {
    float s = size / 2.0f;
    glBegin(GL_QUADS);
    // Front face
    glNormal3f(0,0,1);
    glVertex3f(-s,-s, s);
    glVertex3f( s,-s, s);
    glVertex3f( s, s, s);
    glVertex3f(-s, s, s);
    // Back face
    glNormal3f(0,0,-1);
    glVertex3f(-s,-s,-s);
    glVertex3f(-s, s,-s);
    glVertex3f( s, s,-s);
    glVertex3f( s,-s,-s);
    // Left face
    glNormal3f(-1,0,0);
    glVertex3f(-s,-s,-s);
    glVertex3f(-s,-s, s);
    glVertex3f(-s, s, s);
    glVertex3f(-s, s,-s);
    // Right face
    glNormal3f(1,0,0);
    glVertex3f( s,-s,-s);
    glVertex3f( s, s,-s);
    glVertex3f( s, s, s);
    glVertex3f( s,-s, s);
    // Top face
    glNormal3f(0,1,0);
    glVertex3f(-s, s,-s);
    glVertex3f(-s, s, s);
    glVertex3f( s, s, s);
    glVertex3f( s, s,-s);
    // Bottom face
    glNormal3f(0,-1,0);
    glVertex3f(-s,-s,-s);
    glVertex3f( s,-s,-s);
    glVertex3f( s,-s, s);
    glVertex3f(-s,-s, s);
    glEnd();
}

void drawSolidSphere(float radius, int slices, int stacks) {
    for (int i = 0; i < stacks; ++i) {
        float lat0 = M_PI * (-0.5 + (float)i / stacks);
        float z0  = radius * sinf(lat0);
        float zr0 = radius * cosf(lat0);

        float lat1 = M_PI * (-0.5 + (float)(i+1) / stacks);
        float z1 = radius * sinf(lat1);
        float zr1 = radius * cosf(lat1);

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j) {
            float lng = 2 * M_PI * (float)(j-1) / slices;
            float x = cosf(lng);
            float y = sinf(lng);

            glNormal3f(x * zr0, y * zr0, z0);
            glVertex3f(x * zr0, y * zr0, z0);
            glNormal3f(x * zr1, y * zr1, z1);
            glVertex3f(x * zr1, y * zr1, z1);
        }
        glEnd();
    }
}


void update(void)
{
	angleCube = angleCube + 0.05f;
	if(angleCube >= 360.0f)
	{
		angleCube -= 360.0f;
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
