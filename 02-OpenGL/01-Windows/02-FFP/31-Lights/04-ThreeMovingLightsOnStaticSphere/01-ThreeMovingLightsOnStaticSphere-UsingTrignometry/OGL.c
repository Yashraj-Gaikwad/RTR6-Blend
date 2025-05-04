/*
SPHERE
*/

#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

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

// Lights 0 
GLfloat lightAmbient0[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
GLfloat lightDiffuse0[] = {1.0f, 0.0f, 0.0f, 1.0f};	// red light
GLfloat lightSpecular0[] = {1.0f, 0.0f, 0.0f, 1.0f};	// red light
GLfloat lightPosition0[] = {0.0f, 0.0f, 0.0f, 1.0f};	// x,y,z,w	

// w = 0 = directional light
// w = 1 = positional light

// Lights 1
GLfloat lightAmbient1[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
GLfloat lightDiffuse1[] = {0.0f, 1.0f, 0.0f, 1.0f};	// green light
GLfloat lightSpecular1[] = {0.0f, 1.0f, 0.0f, 1.0f};	// green light
GLfloat lightPosition1[] = {0.0f, 0.0f, 0.0f, 1.0f};	// x,y,z,w

// Lights 2
GLfloat lightAmbient2[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
GLfloat lightDiffuse2[] = {0.0f, 0.0f, 1.0f, 1.0f};	// blue light
GLfloat lightSpecular2[] = {0.0f, 0.0f, 1.0f, 1.0f};	// blue light
GLfloat lightPosition2[] = {0.0f, 0.0f, 0.0f, 1.0f};	// x,y,z,w

// Materials
GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};	// black
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// color of object white
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white
GLfloat materialShininess = 50.0f;

BOOL bLight = FALSE;

GLfloat lightAngle0 = 0.0f;
GLfloat lightAngle1 = 0.0f;
GLfloat lightAngle2 = 0.0f;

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

	// Light Configuration 0
	glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient0);	// light float array, ambient lighting
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse0);	// diffused lighting
	glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular0);	// light specular
	//glLightfv(GL_LIGHT0, GL_POSITION, lightPosition0);	// light position
	
	glEnable(GL_LIGHT0);
	
	// Light Configuration 1
	glLightfv(GL_LIGHT1, GL_AMBIENT, lightAmbient1);	// light float array, ambient lighting
	glLightfv(GL_LIGHT1, GL_DIFFUSE, lightDiffuse1);	// diffused lighting
	//glLightfv(GL_LIGHT1, GL_POSITION, lightPosition1);	// light position
	glLightfv(GL_LIGHT1, GL_SPECULAR, lightSpecular1);	// light specular
	
	glEnable(GL_LIGHT1);
	
	// Light Configuration 1
	glLightfv(GL_LIGHT2, GL_AMBIENT, lightAmbient2);	// light float array, ambient lighting
	glLightfv(GL_LIGHT2, GL_DIFFUSE, lightDiffuse2);	// diffused lighting
	//glLightfv(GL_LIGHT2, GL_POSITION, lightPosition2);	// light position
	glLightfv(GL_LIGHT2, GL_SPECULAR, lightSpecular2);	// light specular
	
	glEnable(GL_LIGHT2);
	
	// Material Configuration
	glMaterialfv(GL_FRONT, GL_AMBIENT, materialAmbient);
	glMaterialfv(GL_FRONT, GL_DIFFUSE, materialDiffuse);
	glMaterialfv(GL_FRONT, GL_SPECULAR, materialSpecular);
	glMaterialf(GL_FRONT, GL_SHININESS, materialShininess);
	
	// warmup resize
	RECT rect;
	if (GetClientRect(hwnd, &rect)) {
		int width = rect.right - rect.left;
		int height = rect.bottom - rect.top;
		// Use width and height as needed
		resize(width, height);
	}
	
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
    // Clear OpenGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Set matrix to model view mode
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Translate scene backwards by z
    glTranslatef(0.0f, 0.0f, -3.0f);

    // --- Red Light Rotation (around X-axis) ---
    float radius0 = 2.0f; // adjust as needed
    float angleRad0 = lightAngle0 * M_PI / 180.0f;
    lightPosition0[0] = 0.0f; // X remains constant
    lightPosition0[1] = radius0 * cos(angleRad0); // Y
    lightPosition0[2] = radius0 * sin(angleRad0); // Z
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition0);

    // --- Green Light Rotation (around Y-axis) ---
    float radius1 = 2.0f; // adjust as needed
    float angleRad1 = lightAngle1 * M_PI / 180.0f;
    lightPosition1[0] = radius1 * cos(angleRad1); // X
    lightPosition1[1] = 0.0f; // Y remains constant
    lightPosition1[2] = radius1 * sin(angleRad1); // Z
    glLightfv(GL_LIGHT1, GL_POSITION, lightPosition1);

    // --- Blue Light Rotation (around Z-axis) ---
    float radius2 = 2.0f; // adjust as needed
    float angleRad2 = lightAngle2 * M_PI / 180.0f;
    lightPosition2[0] = radius2 * cos(angleRad2); // X
    lightPosition2[1] = radius2 * sin(angleRad2); // Y
    lightPosition2[2] = 0.0f; // Z remains constant
    glLightfv(GL_LIGHT2, GL_POSITION, lightPosition2);

    // Draw the sun (sphere)
    glNormal3f(0.0f, 0.0f, 1.0f);
    gluSphere(quadric, 0.75f, 30, 30);

    // Swap buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	lightAngle0 += 0.05f;
	if(lightAngle0 >= 360.0f)
	{
		lightAngle0 -= 360.0f;
	}
		
	
	lightAngle1 += 0.05f;
	if(lightAngle1 >= 360.0f)
	{
		lightAngle1 -= 360.0f;
	}
		
	
	lightAngle2 += 0.05f;
	if(lightAngle2 >= 360.0f)
	{
		lightAngle2 -= 360.0f;
	}
		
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
