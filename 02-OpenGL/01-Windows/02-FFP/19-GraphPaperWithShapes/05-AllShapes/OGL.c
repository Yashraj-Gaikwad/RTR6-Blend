// Perspective

#define UNICODE
#define _MATH_DEFINES
#define M_PI 3.142

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
// OpenGL Header Files
#include <gl/GL.h>
#include <gl/GLU.h>
#include <math.h>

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

BOOL gbCircleKeyPressed = FALSE; // circle toggle
BOOL gbSquareKeyPressed = FALSE; // square toggle
BOOL gbTriangleKeyPressed = FALSE; // triangle toggle
BOOL gbGraphKeyPressed = FALSE; // graph toggle
BOOL gbZeroKeyPressed = FALSE; // Zero toggle

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
    // local funtions
    int initialize(void);
    void display(void);
    void uninitialize(void);
    void toggleFullscreen(void);
    void update(void);
	void resize(int, int);
	void drawCircle(float cx, float cy, float r, int num_segments);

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

    ShowWindow(hwnd, iCmdShow);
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

		case 'C':
        case 'c':
            if (gbCircleKeyPressed == FALSE)
            {
                gbCircleKeyPressed = TRUE;
            }
            else
            {
                gbCircleKeyPressed = FALSE;
            }
			
			if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            
            break;
		
		case 'S':
        case 's':
            if (gbSquareKeyPressed == FALSE)
            {
                gbSquareKeyPressed = TRUE;
            }
            else
            {
                gbSquareKeyPressed = FALSE;
            }
			
			if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            
            break;
		
		case 'T':
        case 't':
            if (gbTriangleKeyPressed == FALSE)
            {
                gbTriangleKeyPressed = TRUE;
            }
            else
            {
                gbTriangleKeyPressed = FALSE;
            }
			
			if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
           
            break;
		
		case 'G':
        case 'g':
            if (gbGraphKeyPressed == FALSE)
            {
                gbGraphKeyPressed = TRUE;
            }
            else
            {
                gbGraphKeyPressed = FALSE;
            }
            break;
		
		case 'Z':
        case 'z':
            if (gbZeroKeyPressed == FALSE)
            {
                gbZeroKeyPressed = TRUE;
            }
            else
            {
                gbZeroKeyPressed = FALSE;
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
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);
	
	// Set it to identity matrix
	glLoadIdentity();
	
	// Move the scene backwards to view it properly
	glTranslatef(0.0f, 0.0f, -2.5f);
	
	if(gbGraphKeyPressed)
	{	
		// --- Draw blue horizontal lines above and below x-axis ---
		glColor3f(0.0f, 0.0f, 1.0f); // Blue color
		
		int totalLines = 20;
		float spacing = 0.05f; // Distance between lines
		
		for (int i = 1; i <= totalLines; i++)
		{
			float yPosUp = i * spacing;    // Lines above x-axis
			float yPosDown = -i * spacing; // Lines below x-axis
			
			// Set line width: thicker every 5th line
			if (i % 5 == 0)
				glLineWidth(4.0f);
			else
				glLineWidth(2.0f);
			
			// Draw horizontal line above x-axis
			glBegin(GL_LINES);
				glVertex3f(-1.0f, yPosUp, 0.0f);
				glVertex3f(1.0f, yPosUp, 0.0f);
			glEnd();
			
			// Draw horizontal line below x-axis
			glBegin(GL_LINES);
				glVertex3f(-1.0f, yPosDown, 0.0f);
				glVertex3f(1.0f, yPosDown, 0.0f);
			glEnd();
		}

		// --- Draw blue vertical lines right and left of y-axis ---
		for (int i = 1; i <= totalLines; i++)
		{
			float xPosRight = i * spacing;   // Lines right of y-axis
			float xPosLeft = -i * spacing;   // Lines left of y-axis
			
			// Set line width: thicker every 5th line
			if (i % 5 == 0)
				glLineWidth(4.0f);
			else
				glLineWidth(2.0f);
			
			// Draw vertical line right of y-axis
			glBegin(GL_LINES);
				glVertex3f(xPosRight, -1.0f, 0.0f);
				glVertex3f(xPosRight, 1.0f, 0.0f);
			glEnd();
			
			// Draw vertical line left of y-axis
			glBegin(GL_LINES);
				glVertex3f(xPosLeft, -1.0f, 0.0f);
				glVertex3f(xPosLeft, 1.0f, 0.0f);
			glEnd();
		}
		
		// --- Draw red horizontal x-axis line ---
		glLineWidth(8.0f);
		glColor3f(1.0f, 0.0f, 0.0f); // Red color
		glBegin(GL_LINES);
			glVertex3f(-1.0f, 0.0f, 0.0f);
			glVertex3f(1.0f, 0.0f, 0.0f);
		glEnd();

		// --- Draw green vertical y-axis line ---
		glColor3f(0.0f, 1.0f, 0.0f); // green color
		glBegin(GL_LINES);
			glVertex3f(0.0f, -1.0f, 0.0f);
			glVertex3f(0.0f, 1.0f, 0.0f);
		glEnd();
		
			
	}
	
	if(gbCircleKeyPressed)
	{
		glLineWidth(4.0f);
		glColor3f(1.0f, 1.0f, 0.0f);
		drawCircle(0.0f, 0.0f, 0.2f, 100);

	}
	
	if(gbSquareKeyPressed)
	{
		
		glLineWidth(4.0f);
		
		glBegin(GL_LINES);
		
		glColor3f(1.0f, 1.0f, 0.0f);
		
		glVertex3f(-0.2f, 0.2f, 0.0f);
		glVertex3f(-0.2f, -0.2f, 0.0f);	
		
		glVertex3f(-0.2f, -0.2f, 0.0f);
		glVertex3f(0.2f, -0.2f, 0.0f);	
		
		glVertex3f(0.2f, -0.2f, 0.0f);	
		glVertex3f(0.2f, 0.2f, 0.0f);	
		
		glVertex3f(-0.2f, 0.2f, 0.0f);
		glVertex3f(0.2f, 0.2f, 0.0f);	
		
		glEnd();

	}
	
	if(gbTriangleKeyPressed)
	{
		glLineWidth(4.0f);
	
		glBegin(GL_LINES);
		
		glColor3f(1.0f, 1.0f, 0.0f);
		
		glVertex3f(0.0f, 0.2f, 0.0f);
		glVertex3f(-0.2f, -0.2f, 0.0f);	
		
		glVertex3f(0.0f, 0.2f, 0.0f);
		glVertex3f(0.2f, -0.2f, 0.0f);	
		
		glVertex3f(-0.2f, -0.2f, 0.0f);	
		glVertex3f(0.2f, -0.2f, 0.0f);	
		
		glEnd();

	}
	
	if(gbZeroKeyPressed)
	{
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Black background
		
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	
}

void drawCircle(float cx, float cy, float r, int num_segments)
{
	glBegin(GL_LINE_LOOP);
	
	for(int i = 0; i < num_segments; i++)
	{
		float theta = 2.0f * acos(-1) * ((float)(i) / (float)(num_segments));
		float x = r * cosf(theta);
		float y = r * sinf(theta);
		glVertex2f(x + cx, y + cy);
	}
	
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
