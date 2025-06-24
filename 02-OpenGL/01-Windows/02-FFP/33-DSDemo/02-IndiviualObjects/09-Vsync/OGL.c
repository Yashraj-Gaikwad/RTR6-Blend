// Perspective
#define UNICODE

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// OpenGL Header Files
#include <gl/GL.h>
#include <gl/GLU.h>
#include "wglext.h"	// Vsync

// Custom Header Files
#include "OGL.h"

// OpenGL related libraries
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

#define WIN_WIDTH 800
#define WIN_HEIGHT 600

#define RECURSION_DEPTH 5

GLfloat v[4][3] = {
    { 0.0f,  1.0f,  0.0f},   // Top vertex
    {-1.0f, -1.0f,  1.0f},   // Front-left
    { 1.0f, -1.0f,  1.0f},   // Front-right
    { 0.0f, -1.0f, -1.0f}    // Back
};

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

// vsync
PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = NULL;

// Rotation angles
float angle = 0.0f;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// r,g,b,a
GLfloat lightAmbient[] = {1.0f, 1.0f, 1.0f, 1.0f};	// grey
GLfloat lightDiffused[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white light
GLfloat lightPosition[] = {0.0f, 0.0f, 5.0f, 1.0f};	// x, y, z, w
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white

BOOL bLight = FALSE;

// Camera rotation state
BOOL isDragging = FALSE;
POINT lastMousePos;
float rotX = 0.0f, rotY = 0.0f;

float gZoom = 1.0f; // Default zoom

// FPS
LARGE_INTEGER frequency, lastTime, currentTime;
int frameCount = 0;
float fps = 0.0f;

// Font
GLuint base;

void drawFPS(float x, float y);
void buildFont(HDC hdc);
void drawTetrahedron(GLfloat v[4][3]);
void drawTriangle(GLfloat* a, GLfloat* b, GLfloat* c);
void midpoint(GLfloat* a, GLfloat* b, GLfloat* result);
void sierpinski(GLfloat v[4][3], int depth);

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
					update();
                    display();                    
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
	
	// mouse controls
	case WM_LBUTTONDOWN:
    isDragging = TRUE;
    SetCapture(hwnd); // capture mouse outside window
    lastMousePos.x = LOWORD(lParam);
    lastMousePos.y = HIWORD(lParam);
    break;

	case WM_LBUTTONUP:
		isDragging = FALSE;
		ReleaseCapture();
		break;

	case WM_MOUSEMOVE:
		if (isDragging) {
			int x = LOWORD(lParam);
			int y = HIWORD(lParam);

			int dx = x - lastMousePos.x;
			int dy = y - lastMousePos.y;

			rotY += dx * 0.5f;
			rotX += dy * 0.5f;

			lastMousePos.x = x;
			lastMousePos.y = y;

		}
		break;
	
	case WM_MOUSEWHEEL:
	{
		short delta = GET_WHEEL_DELTA_WPARAM(wParam);

		if (delta > 0)
			gZoom *= 1.1f;  // Zoom in
		else
			gZoom /= 1.1f;  // Zoom out
		
		if (gZoom > 10.0f) gZoom = 10.0f;
        if (gZoom < 0.1f) gZoom = 0.1f;
		
		break;
	}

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
	
	wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)
    wglGetProcAddress("wglSwapIntervalEXT");

    if (wglSwapIntervalEXT)
        wglSwapIntervalEXT(1); // 1 = enable VSync (cap to monitor refresh rate)

	// Depth Related Code
	glShadeModel(GL_SMOOTH);		// Smooth rendering
	glClearDepth(1.0f);			// 
	glEnable(GL_DEPTH_TEST);	//
	glDepthFunc(GL_LEQUAL);		// 
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);	// Nicest appreance for coorection
	glEnable(GL_POINT_SMOOTH);
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	
	// Light Configuration
	glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);	// light float array, ambient lighting
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffused);	// diffused lighting
	glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);	// light position
	glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);	// lightSpecular
	
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_COLOR_MATERIAL);
	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	
	glEnable(GL_AUTO_NORMAL);	// gives normals automatically
	glEnable(GL_NORMALIZE);		// for auto scaling of normals
	
	buildFont(ghdc);
	
	// FPS
	if (!QueryPerformanceFrequency(&frequency)) {
    MessageBox(NULL, TEXT("High-resolution timer not supported"), TEXT("Error"), MB_OK);
    exit(1);
	}

	QueryPerformanceCounter(&lastTime);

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
	
	gluPerspective(45.0f, (float)width / height, 0.1f, 100.0f);
		
}

void display(void) {

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
	// Set matrix mode
    glMatrixMode(GL_MODELVIEW);

	glLoadIdentity();

    glTranslatef(0.0f, 0.0f, -4.0f);  // Move back to see 3D structure

	// Apply zoom
	glScalef(gZoom, gZoom, gZoom);  // Scale the scene based on gZoom
	
    //glRotatef(angle, 1.0f, 1.0f, 1.0f); // Animate rotation (optional)

	// Apply mouse-controlled rotation
	glRotatef(rotX, 1.0f, 0.0f, 0.0f);
	glRotatef(rotY, 0.0f, 1.0f, 0.0f);

	glBegin(GL_TRIANGLES);
        sierpinski(v, RECURSION_DEPTH);
    glEnd();
	
	drawFPS(700, 570);
	
    SwapBuffers(ghdc);
}

void drawFPS(float x, float y) {
    char buffer[64];
    sprintf(buffer, "FPS: %.2f", fps);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600); // Adjust to your window size

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glColor3f(0.0f, 1.0f, 0.0f); // Green text

    glRasterPos2f(x, y);
    glPushAttrib(GL_LIST_BIT);
    glListBase(base - 32);
    glCallLists(strlen(buffer), GL_UNSIGNED_BYTE, buffer);
    glPopAttrib();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void buildFont(HDC hdc) {
    HFONT font;
    base = glGenLists(96);
    font = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                      ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                      ANTIALIASED_QUALITY, FF_DONTCARE | DEFAULT_PITCH,
                      TEXT("Courier New"));

    SelectObject(hdc, font);
    wglUseFontBitmaps(hdc, 32, 96, base);
}

void sierpinski(GLfloat v[4][3], int depth) {
    if (depth == 0) {
        drawTetrahedron(v);
        return;
    }

    GLfloat v0[3], v1[3], v2[3], v3[3], v4[3], v5[3];

	midpoint(v[0], v[1], v0);
	midpoint(v[0], v[2], v1);
	midpoint(v[0], v[3], v2);
	midpoint(v[1], v[2], v3);
	midpoint(v[1], v[3], v4);
	midpoint(v[2], v[3], v5);

	GLfloat t1[4][3] = { {v[0][0], v[0][1], v[0][2]},
						 {v0[0],  v0[1],  v0[2]},
						 {v1[0],  v1[1],  v1[2]},
						 {v2[0],  v2[1],  v2[2]} };

	GLfloat t2[4][3] = { {v0[0],  v0[1],  v0[2]},
						 {v[1][0], v[1][1], v[1][2]},
						 {v3[0],  v3[1],  v3[2]},
						 {v4[0],  v4[1],  v4[2]} };

	GLfloat t3[4][3] = { {v1[0],  v1[1],  v1[2]},
						 {v3[0],  v3[1],  v3[2]},
						 {v[2][0], v[2][1], v[2][2]},
						 {v5[0],  v5[1],  v5[2]} };

	GLfloat t4[4][3] = { {v2[0],  v2[1],  v2[2]},
						 {v4[0],  v4[1],  v4[2]},
						 {v5[0],  v5[1],  v5[2]},
						 {v[3][0], v[3][1], v[3][2]} };

    sierpinski(t1, depth - 1);
    sierpinski(t2, depth - 1);
    sierpinski(t3, depth - 1);
    sierpinski(t4, depth - 1);
}

void drawTriangle(GLfloat* a, GLfloat* b, GLfloat* c) {
    glVertex3fv(a); glVertex3fv(b); glVertex3fv(c);
}

void drawTetrahedron(GLfloat v[4][3]) {
    glColor3f(1, 0, 0);
    drawTriangle(v[0], v[1], v[2]); // Base

    glColor3f(0, 1, 0);
    drawTriangle(v[0], v[2], v[3]); // Right

    glColor3f(0, 0, 1);
    drawTriangle(v[0], v[3], v[1]); // Left

    glColor3f(1, 1, 0);
    drawTriangle(v[1], v[3], v[2]); // Bottom
}

void midpoint(GLfloat* a, GLfloat* b, GLfloat* result) {
    result[0] = (a[0] + b[0]) / 2.0f;
    result[1] = (a[1] + b[1]) / 2.0f;
    result[2] = (a[2] + b[2]) / 2.0f;
}


void update(void)
{
	frameCount++;

	QueryPerformanceCounter(&currentTime);
	double elapsed = (double)(currentTime.QuadPart - lastTime.QuadPart) / frequency.QuadPart;

	if (elapsed >= 1.0) {
		fps = (double)frameCount / elapsed;
		frameCount = 0;
		lastTime = currentTime;
	}

	angle = angle + 0.05f;
	if(angle >= 360.0f)
	{
		angle -= 360.0f;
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
