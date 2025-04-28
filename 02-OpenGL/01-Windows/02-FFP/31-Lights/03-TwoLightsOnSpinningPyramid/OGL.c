// Win32 headers
#include <Windows.h>
#include <stdio.h>
#include <stdlib.h>

// OpenGl related header file
#include <gl/GL.h>
#include <gl/GLU.h>

// custom header file
#include "OGL.h"

// OpenGL related libraries
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "GLU32.lib")

// macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// global function declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// global variables declarations
// variables realted to fullscreen
BOOL gbFullScreen = FALSE;
HWND ghwnd = NULL;
DWORD dwStyle;
WINDOWPLACEMENT wpPrev;

// variables related to File I/O
CHAR gszLogFileName[] = "Log.txt"; // we are making a file i/o, hence we are using CHAR
FILE *gpFile = NULL;

// Active window related variable
BOOL gbActiveWindow = FALSE;

// Exit key press related
BOOL gbEscapeKeyIsPressed = FALSE;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// Rotation Angles
GLfloat anglePyramid = 0.0f;

// lighting related variables
GLfloat lightAmbient0[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDifussed0[] = {1.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightSpecular0[] = {1.0f, 0.0f, 0.0f, 1.0f}; // giving same color as difussed increases intenisty of object
GLfloat lightPosition0[] = {-2.0f, 0.0f, 0.0f, 1.0f};

GLfloat lightAmbient1[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDifussed1[] = {0.0f, 0.0f, 1.0f, 1.0f};
GLfloat lightSpecular1[] = {0.0f, 0.0f, 1.0f, 1.0f}; // giving same color as difussed increases intenisty of object
GLfloat lightPosition1[] = {2.0f, 0.0f, 0.0f, 1.0f};

GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDifussed[] = {1.0f, 1.0f, 1.0f, 1.0};
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialShininess = 50.0f;

BOOL bLight = FALSE;

// Entry Point Function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
    // local function declarations
    int initialize(void);
    void display(void);
    void update(void);
    void uninitialize(void);

    // Variable declarations
    WNDCLASSEX wndclass;
    HWND hwnd;
    MSG msg;
    TCHAR szAppName[] = TEXT("RTR6");
    BOOL bDone = FALSE;

    // code
    // Create log file
    gpFile = fopen(gszLogFileName, "w");
    if (gpFile == NULL)
    {
        MessageBox(HWND_DESKTOP, "log file creation fail", "File I/O error", MB_OK); // HWND_DESKTOP or NULL both state that your window is desktop
        exit(0);                                                                     // Error is done by OS as file is not created, and this is not my error hence we will return successfully by zero in exit(exit(0)).
    }
    else
    {
        fprintf(gpFile, "Program started successfully\n");
    }

    // window class initialization
    wndclass.cbSize = sizeof(WNDCLASSEX);
    wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.lpfnWndProc = WndProc;
    wndclass.hInstance = hInstance;
    wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON));
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.lpszClassName = szAppName;
    wndclass.lpszMenuName = NULL;
    wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON));

    // registration of window class
    RegisterClassEx(&wndclass);

    // create window
    hwnd = CreateWindowEx(
        WS_EX_APPWINDOW,
        szAppName,
        TEXT("Yashraj Gaikwad"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        WIN_WIDTH,
        WIN_HEIGHT,
        NULL,
        NULL,
        hInstance,
        NULL);

    ghwnd = hwnd;
    // Show window
    ShowWindow(hwnd, iCmdShow);

    // Paint the background of window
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

    // Set this window foreground and active window
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    // Game Loop
    while (bDone == FALSE)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                bDone = TRUE;
            }
            else
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        else
        {
            if (gbActiveWindow == TRUE)
            {
                if (gbEscapeKeyIsPressed == TRUE)
                {
                    bDone = TRUE;
                }
                // render
                display();

                // update
                update();
            }
        }
    }

    // uninitialize
    uninitialize();

    return ((int)(msg.wParam));
}

// Callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    // local function declarations
    void toggleFullScreen(void);
    void resize(int, int);
    void uninitialize(void);

    // code
    switch (iMsg)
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

    case WM_ERASEBKGND: // this change is for smoothness or for less flicker
        return (0);

    case WM_SIZE:
        resize(LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_ESCAPE:
            gbEscapeKeyIsPressed = TRUE;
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
                toggleFullScreen();
                gbFullScreen = TRUE;
            }
            else
            {
                toggleFullScreen();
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
        break;

    default:
        break;
    }

    return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}

void toggleFullScreen(void)
{
    // variable declarations
    MONITORINFO mi;

    // code
    if (gbFullScreen == FALSE)
    {
        dwStyle = GetWindowLong(ghwnd, GWL_STYLE);
        if (dwStyle & WS_OVERLAPPEDWINDOW)
        {
            ZeroMemory((void *)&mi, sizeof(MONITORINFO));
            mi.cbSize = sizeof(MONITORINFO);

            if (GetWindowPlacement(ghwnd, &wpPrev) && GetMonitorInfo(MonitorFromWindow(ghwnd, MONITORINFOF_PRIMARY), &mi))
            {
                SetWindowLong(ghwnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(ghwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOZORDER | SWP_FRAMECHANGED);
            }
        }
        ShowCursor(FALSE);
    }
    else
    {
        SetWindowPlacement(ghwnd, &wpPrev);
        SetWindowLong(ghwnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
        ShowCursor(TRUE);
    }
}

int initialize(void)
{
    // function declarations
    void printGlInfo(void);
    void resize(int, int);

    // variable declarations
    PIXELFORMATDESCRIPTOR pFd;
    int iPixelFormatIndex = 0;
    // code
    // pixel format descriptor initialization
    ZeroMemory((void *)&pFd, sizeof(PIXELFORMATDESCRIPTOR));
    pFd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pFd.nVersion = 1;
    pFd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pFd.iPixelType = PFD_TYPE_RGBA;
    pFd.cColorBits = 32;
    pFd.cRedBits = 8;
    pFd.cGreenBits = 8;
    pFd.cBlueBits = 8;
    pFd.cAlphaBits = 8;
    pFd.cDepthBits = 32; // first change (in mobile its value is 24)

    // Get DC
    ghdc = GetDC(ghwnd);
    if (ghdc == NULL)
    {
        fprintf(gpFile, "GetDC Function Failed\n");
        return (-1);
    }

    // Get Matching pixel format index using hdc and pFd
    iPixelFormatIndex = ChoosePixelFormat(ghdc, &pFd);
    if (iPixelFormatIndex == 0)
    {
        fprintf(gpFile, "ChoosePixelFormat failed\n");
        return (-2);
    }

    // Select the pixel formats of found index
    if (SetPixelFormat(ghdc, iPixelFormatIndex, &pFd) == FALSE)
    {
        fprintf(gpFile, "SetPixelFormat function failed\n");
        return (-3);
    }
    // create rendering context using hdc, pfd and chossen PixelFormatIndex
    ghrc = wglCreateContext(ghdc); // bridging API
    if (ghrc == NULL)
    {
        fprintf(gpFile, "wglCreateContext function failed\n");
        return (-4);
    }

    // make this rendering context as current context
    if (wglMakeCurrent(ghdc, ghrc) == FALSE)
    {
        fprintf(gpFile, "MakeCurrentFunction Failed\n");
        return (-5);
    }

    printGlInfo();
    //  From here onwards OpenGL code starts
    // tell openGL to choose the color to clear the screen
    // depth related code
    glShadeModel(GL_SMOOTH);                           // fragment banavtana smoothness cha vichar kar
    glClearDepth(1.0f);                                // depth buffer madhe jaa and saglya value change karayche 1 la
    glEnable(GL_DEPTH_TEST);                           // depth test enable
    glDepthFunc(GL_LEQUAL);                            // lequal mhanje tay tay fragments la pass kar jyachyi value clearDepth value peksha less asel.....lEqual mhanje less than or equal to
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // openGL la hint detay jevha perspective projection mule kahi shapes vede vakde distil tyanche nicest shape dyayche
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // light zero configuration
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient0);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDifussed0);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular0);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition0);
    glEnable(GL_LIGHT0);

    // light 1 configuration
    glLightfv(GL_LIGHT1, GL_AMBIENT, lightAmbient1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, lightDifussed1);
    glLightfv(GL_LIGHT1, GL_SPECULAR, lightSpecular1);
    glLightfv(GL_LIGHT1, GL_POSITION, lightPosition1);
    glEnable(GL_LIGHT1);

    // material 
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, materialAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, materialDifussed);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, materialSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, materialShininess);
    

    // warm up resize
    resize(WIN_WIDTH, WIN_HEIGHT);
    return (0);
}

void printGlInfo(void)
{
    // code
    // print openGL info
    fprintf(gpFile, "Open GL Information\n");
    fprintf(gpFile, "*******************\n");
    fprintf(gpFile, "OpenGL Vendor : %s\n", glGetString(GL_VENDOR));
    fprintf(gpFile, "OpenGL Renderer : %s\n", glGetString(GL_RENDERER));
    fprintf(gpFile, "OpenGL Version : %s\n", glGetString(GL_VERSION));
    fprintf(gpFile, "*******************\n");
}

void resize(int width, int height)
{
    // code
    // if height becomes less than 0 it make it 1
    if (height <= 0)
    {
        height = 1;
    }

    // set the viewport
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

    // set matrix projection mode
    glMatrixMode(GL_PROJECTION); // matrix cha mode projection la thev

    // set to identity matrix
    glLoadIdentity(); // jya matrix cha mode aapan varchya line la set kela tya matrix la aata identity matrix kar

    // Do perspective projection
    gluPerspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
}

void display(void)
{
    // code
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Set matrix to model view mode
    glMatrixMode(GL_MODELVIEW);

    // Triangle

    // set to identity matrix
    glLoadIdentity();

    // Translate triangle backwards by z
    glTranslatef(0.0f, 0.0f, -6.0f);

    glRotatef(anglePyramid, 0.0f, 1.0f, 0.0f);

    // triangle drawing code
    // front face
    glBegin(GL_TRIANGLES);

    glNormal3f(0.0f, 0.447214f, 0.894428f);
    // apex
    glVertex3f(0.0f, 1.0f, 0.0f);

    // left bottom
    glVertex3f(-1.0f, -1.0f, 1.0f);

    // right bottom
    glVertex3f(1.0f, -1.0f, 1.0f);

    // right face

    glNormal3f(0.894428f, 0.447214f, 0.0f);
    // apex
    glVertex3f(0.0f, 1.0f, 0.0f);

    // left bottom
    glVertex3f(1.0f, -1.0f, 1.0f);

    // right bottom
    glVertex3f(1.0f, -1.0f, -1.0f);

    // back face
    glNormal3f(0.0f, 0.447214f, -0.894428f);
    // apex
    glVertex3f(0.0f, 1.0f, 0.0f);

    // left face

    glVertex3f(1.0f, -1.0f, -1.0f);

    // right face
    glVertex3f(-1.0f, -1.0f, -1.0f);

    // left surface
    glNormal3f(-0.894428f, 0.447214f, 0.0f);
    // apex
    glVertex3f(0.0f, 1.0f, 0.0f);

    // left bottom
    glVertex3f(-1.0f, -1.0f, -1.0f);

    // right bottom
    glVertex3f(-1.0f, -1.0f, 1.0f);

    glEnd();

    // Swap buffers
    SwapBuffers(ghdc);
}

void update(void)
{
    // code
    anglePyramid = anglePyramid + 0.09f;
    if (anglePyramid >= 360.0f)
        anglePyramid = anglePyramid - 360.0f;
}

void uninitialize(void)
{
    // function delcarations
    void toggleFullScreen(void);
    // code
    // if user is exiting in fullscreen then restore screen back to normal
    if (gbFullScreen == TRUE)
    {
        toggleFullScreen();
        gbFullScreen = FALSE;
    }

    // make hdc as current context by realsing rendring context as current context
    if (wglGetCurrentContext() == ghrc)
    {
        wglMakeCurrent(NULL, NULL);
    }

    // delete the rendaring context
    if (ghrc)
    {
        wglDeleteContext(ghrc);
        ghrc = NULL;
    }

    // Release the DC
    if (ghdc)
    {
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    // destroy window
    if (ghwnd)
    {
        DestroyWindow(ghwnd);
        ghwnd = NULL;
    }

    // close the file
    if (gpFile)
    {
        fprintf(gpFile, "Program terminated successfully");
        fclose(gpFile);
        gpFile = NULL;
    }
}
