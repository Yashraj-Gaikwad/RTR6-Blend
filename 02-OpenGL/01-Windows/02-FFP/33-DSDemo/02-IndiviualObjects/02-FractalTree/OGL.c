// Perspective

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

// Rotation angles
float angleCube = 0.0f;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// r,g,b,a
GLfloat lightAmbient[] = {0.5f, 0.5f, 0.5f, 1.0f};	// grey
GLfloat lightDiffused[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white light
GLfloat lightPosition[] = {0.0f, 0.0f, 2.0f, 1.0f};	// x, y, z, w

// Globals
float growth = 0.0f;
int maxDepth = 7;
float swayAngle = 0.0f;
int pauseGrowth = 0;
float cameraAngle = 30.0f;
float cameraDistance = 20.0f;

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
		
		case 'p': // pause/resume growth
            pauseGrowth = !pauseGrowth;
            break;
        case 'a': // rotate camera left
            cameraAngle -= 5;
            break;
        case 'd': // rotate camera right
            cameraAngle += 5;
            break;
        case 'w': // zoom in
            cameraDistance -= 1;
            if (cameraDistance < 5) cameraDistance = 5;
            break;
        case 's': // zoom out
            cameraDistance += 1;
            if (cameraDistance > 50) cameraDistance = 50;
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
    glClearColor(0.6f, 0.8f, 1.0f, 1.0f); // Sky blue background
	
	// Light Configuration
	glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);	// light float array, ambient lighting
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffused);	// diffused lighting
	glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);	// light position
	
	glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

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
	void drawGround();
	void drawTriangleLeaf(float size);
	void drawBranch(float length, float width, int depth);
	void buildShadowMatrix(GLfloat shadowMat[4][4], GLfloat groundplane[4], GLfloat lightpos[4]);
	void drawShadowBranch(float length, float width, int depth);
		
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Set camera
    float camX = cameraDistance * sin(cameraAngle * M_PI / 180.0f);
    float camZ = cameraDistance * cos(cameraAngle * M_PI / 180.0f);
    //gluLookAt(5, 10, 30, 0, 5, 0, 0, 1, 0);
	gluLookAt(camX, 10, camZ, 0, 5, 0, 0, 1, 0);

    drawGround();

    // Lighting position
    GLfloat lightPos[4] = {10.0f, 20.0f, 10.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // Build shadow matrix
    GLfloat groundPlane[4] = {0.0f, 1.0f, 0.0f, 0.0f}; // y = 0
    GLfloat shadowMat[4][4];
    buildShadowMatrix(shadowMat, groundPlane, lightPos);

    // Draw main tree
    glPushMatrix();
    float branchLength = 3.0f * fminf(growth, 1.0f);
    float branchWidth = 0.5f;
    glTranslatef(0, 0.1f, 0);
    drawBranch(branchLength, branchWidth, 1);
    glPopMatrix();

    // Draw shadow of tree
    glPushMatrix();
    glMultMatrixf((GLfloat*)shadowMat);
    glTranslatef(0.0f, 0.01f, 0.0f); // avoid z-fighting

	glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_LIGHTING);               // No lighting for shadow
	
    glColor4f(0.0f, 0.0f, 0.0f, 0.0f);          // Solid black shadow
    drawShadowBranch(branchLength, branchWidth, 1);
    
	glEnable(GL_LIGHTING);
	glEnable(GL_COLOR_MATERIAL); // if you use it elsewhere
	
    glPopMatrix();
	
    SwapBuffers(ghdc);  // Win32 buffer swap
}

void drawTriangleLeaf(float size) {
    glBegin(GL_TRIANGLES);
    glVertex3f(0, 0, 0);
    glVertex3f(size / 2, size, 0);
    glVertex3f(size, 0, 0);
    glEnd();
}


void drawBranch(float length, float width, int depth) {
    if (depth > maxDepth) {
        // Draw a leaf with fixed size, no rotation
        glPushMatrix();
        float leafSize = 0.8f; // fixed leaf size
        glColor3f(0.0f, 0.8f, 0.0f); // fixed green color
        drawTriangleLeaf(leafSize);
        glPopMatrix();
        return;
    }

    // Set branch color brown gradient (darker near trunk)
    float brownFactor = 1.0f - (depth / (float)maxDepth);
    glColor3f(0.4f * brownFactor, 0.2f * brownFactor, 0.0f);

    // Draw branch as a quad
    glBegin(GL_QUADS);
    glVertex3f(-width / 2, 0, 0);
    glVertex3f(width / 2, 0, 0);
    glVertex3f(width / 2, length, 0);
    glVertex3f(-width / 2, length, 0);
    glEnd();

    // Move to branch top
    glTranslatef(0, length, 0);

    // Add sway rotation only for depth > 1
    if (depth > 1) {
        float sway = sin(swayAngle + depth) * 5.0f; // sway amplitude 5 degrees
        glRotatef(sway, 0, 0, 1);
    }

    // Fixed angles and length factor
    float angle1 = 25.0f;
    float angle2 = -25.0f;

    float lenFactor = 0.85f;

    float newLength = length * lenFactor;
    float newWidth = width * 0.7f;

    glPushMatrix();
    glRotatef(angle1, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();

    glPushMatrix();
    glRotatef(angle2, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();
}

void drawShadowBranch(float length, float width, int depth) {
    if (depth > maxDepth) {
        // Draw a leaf with fixed size, no rotation
        glPushMatrix();
        float leafSize = 0.8f; // fixed leaf size
        glColor3f(0.0f, 0.0f, 0.0f); // fixed green color
        drawTriangleLeaf(leafSize);
        glPopMatrix();
        return;
    }

    // Set branch color brown gradient (darker near trunk)
    float brownFactor = 1.0f - (depth / (float)maxDepth);
    glColor3f(0.0f, 0.0f, 0.0f); // fixed green color

    // Draw branch as a quad
    glBegin(GL_QUADS);
    glVertex3f(-width / 2, 0, 0);
    glVertex3f(width / 2, 0, 0);
    glVertex3f(width / 2, length, 0);
    glVertex3f(-width / 2, length, 0);
    glEnd();

    // Move to branch top
    glTranslatef(0, length, 0);

    // Add sway rotation only for depth > 1
    if (depth > 1) {
        float sway = sin(swayAngle + depth) * 5.0f; // sway amplitude 5 degrees
        glRotatef(sway, 0, 0, 1);
    }

    // Fixed angles and length factor
    float angle1 = 25.0f;
    float angle2 = -25.0f;

    float lenFactor = 0.85f;

    float newLength = length * lenFactor;
    float newWidth = width * 0.7f;

    glPushMatrix();
    glRotatef(angle1, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();

    glPushMatrix();
    glRotatef(angle2, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();
}

void drawGround() {
    glColor3f(0.1f, 0.5f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-40, 0, -40);
    glVertex3f(40, 0, -40);
    glVertex3f(40, 0, 40);
    glVertex3f(-40, 0, 40);
    glEnd();
}

void buildShadowMatrix(GLfloat shadowMat[4][4], GLfloat groundplane[4], GLfloat lightpos[4])
{
    GLfloat dot = groundplane[0] * lightpos[0] +
                  groundplane[1] * lightpos[1] +
                  groundplane[2] * lightpos[2] +
                  groundplane[3] * lightpos[3];

    shadowMat[0][0] = dot - lightpos[0] * groundplane[0];
    shadowMat[1][0] = 0.0f - lightpos[0] * groundplane[1];
    shadowMat[2][0] = 0.0f - lightpos[0] * groundplane[2];
    shadowMat[3][0] = 0.0f - lightpos[0] * groundplane[3];

    shadowMat[0][1] = 0.0f - lightpos[1] * groundplane[0];
    shadowMat[1][1] = dot - lightpos[1] * groundplane[1];
    shadowMat[2][1] = 0.0f - lightpos[1] * groundplane[2];
    shadowMat[3][1] = 0.0f - lightpos[1] * groundplane[3];

    shadowMat[0][2] = 0.0f - lightpos[2] * groundplane[0];
    shadowMat[1][2] = 0.0f - lightpos[2] * groundplane[1];
    shadowMat[2][2] = dot - lightpos[2] * groundplane[2];
    shadowMat[3][2] = 0.0f - lightpos[2] * groundplane[3];

    shadowMat[0][3] = 0.0f - lightpos[3] * groundplane[0];
    shadowMat[1][3] = 0.0f - lightpos[3] * groundplane[1];
    shadowMat[2][3] = 0.0f - lightpos[3] * groundplane[2];
    shadowMat[3][3] = dot - lightpos[3] * groundplane[3];
}


void update(void)
{
	
	if (!pauseGrowth) {
        growth += 0.001f;
        if (growth > 1.0f) growth = 1.0f;
    }
	
	//swayAngle += 0.001f;
        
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
