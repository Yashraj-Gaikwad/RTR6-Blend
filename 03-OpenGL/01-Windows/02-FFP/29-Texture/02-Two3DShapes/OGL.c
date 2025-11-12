// Texture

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

// Rotation angles
float angleCube = 0.0f;
float anglePyramid = 0.0f;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// Texture related global variables
GLuint texture_stone;
GLuint texture_kundali;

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
	BOOL LoadGLTexture(GLuint*, TCHAR[]);
	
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
	
	// Load Textures
	if(LoadGLTexture(&texture_stone, MAKEINTRESOURCE(IDBITMAP_STONE)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for Stone \n");
        return (-6);
	}
	
	if(LoadGLTexture(&texture_kundali, MAKEINTRESOURCE(IDBITMAP_KUNDALI)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for Kundali \n");
        return (-7);
	}
	
	// Enable Texturing
	glEnable(GL_TEXTURE_2D);
	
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

BOOL LoadGLTexture(GLuint *texture, TCHAR imageResourceId[])
{
	// variable declarations
	HBITMAP hBitmap = NULL;
	BITMAP bmp;
	BOOL bResult = FALSE;
	
	// code
	// Load the bitmap as image
	// LR - load resource
	// GetModuleHandle to get hInstance
	// 0, 0 = width, height = default
	// DIB = device independent bitmap
	// win32 api
	hBitmap = (HBITMAP)LoadImage(GetModuleHandle(NULL), imageResourceId, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
	
	if(hBitmap)
	{
		bResult = TRUE;
		
		// Get bitmap struct from loaded bitmap image
		// win32 api
		GetObject(hBitmap, sizeof(BITMAP), &bmp);
		
		// Generate opengl texture object
		glGenTextures(1, texture);
		
		// Bind to the new structure
		glBindTexture(GL_TEXTURE_2D, *texture);
		
		// Unpack the image into memory for faster loading, rgba
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		
		// Mipmapping
		// MAG - magnified object when object is near
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		
		// MIN - minification when object is far
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		
		// Combination of two functions = glTexImage2D, glGenerateMipMap
		// GLenum target, GLint components, GLint width, GLint height, GLenum format, GLenum type, const void *data
		// BGR - flip image
		gluBuild2DMipmaps(GL_TEXTURE_2D, 3, bmp.bmWidth, bmp.bmHeight, GL_BGR_EXT, GL_UNSIGNED_BYTE, bmp.bmBits);
		
		// Unbind
		glBindTexture(GL_TEXTURE_2D, 0);
		
		// Delete Object
		// win32 api
		DeleteObject(hBitmap);
		
		hBitmap = NULL;
		
	}

	return bResult;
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
	
	// Translate rectangle backwards by z
	glTranslatef(2.0f, 0.0f, -7.0f);
	
	glScalef(0.8f, 0.8f, 0.8f);
	
	// Rotate
	glRotatef(angleCube, 1.0f, 1.0f, 1.0f);
	//glRotatef(angleCube, 0.0f, 1.0f, 0.0f);
	//glRotatef(angleCube, 0.0f, 0.0f, 1.0f);
	
	// bind
	glBindTexture(GL_TEXTURE_2D, texture_kundali);
	
    // Rectangle Drawing Code
    glBegin(GL_QUADS);
	
	// Front Face
	// all z positive
	////glColor3f(1.0f, 0.0f, 0.0f);	// red
	
	glTexCoord2f(1.0f, 1.0f);
    glVertex3f(1.0f, 1.0f, 1.0f);	// Right Top
	
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(-1.0f, 1.0f, 1.0f);	// Left Top
    
	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-1.0f, -1.0f, 1.0f);	// Left Bottom
    
	glTexCoord2f(1.0f, 0.0f);
	glVertex3f(1.0f, -1.0f, 1.0f);	// Right Bottom

	// Right Face
	//glColor3f(0.0f, 1.0f, 0.0f);	// blue
	glTexCoord2f(1.0f, 1.0f);
    glVertex3f(1.0f, 1.0f, -1.0f);	// Right Top Back
	
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(1.0f, 1.0f, 1.0f);	// Left Top Front
	
	glTexCoord2f(0.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, 1.0f);	// Left Bottom Front
	
	glTexCoord2f(1.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, -1.0f);	// Right Bottom	Back

	// Back Face
	// all z negative
	//glColor3f(0.0f, 0.0f, 1.0f);	// green
	glTexCoord2f(1.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, -1.0f);	// Right Top Back
	
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(1.0f, 1.0f, -1.0f);	// Left Top Front
	
	glTexCoord2f(0.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, -1.0f);	// Left Bottom Front
	
	glTexCoord2f(1.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, -1.0f);	// Right Bottom	Back
	
	// Left Face
	//glColor3f(0.0f, 1.0f, 1.0f);	// cyan
	glTexCoord2f(1.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, 1.0f);	// Right Top Back
	
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(-1.0f, 1.0f, -1.0f);	// Left Top Front
	
	glTexCoord2f(0.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, -1.0f);	// Left Bottom Front
	
	glTexCoord2f(1.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, 1.0f);	// Right Bottom	Back

	// Top Face
	//glColor3f(1.0f, 0.0f, 1.0f);	// magenta
	glTexCoord2f(1.0f, 1.0f);
    glVertex3f(1.0f, 1.0f, -1.0f);	// Right Top Back
	
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(-1.0f, 1.0f, -1.0f);	// Left Top Back
	
	glTexCoord2f(0.0f, 0.0f);
    glVertex3f(-1.0f, 1.0f, 1.0f);	// Left Bottom Front
	
	glTexCoord2f(1.0f, 0.0f);
    glVertex3f(1.0f, 1.0f, 1.0f);	// Right Bottom	Front

	// Bottom Face
	//glColor3f(1.0f, 1.0f, 0.0f);	// yellow
	glTexCoord2f(1.0f, 1.0f);
    glVertex3f(1.0f, -1.0f, -1.0f);	// Right Top Back
	
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(-1.0f, -1.0f, -1.0f);	// Left Top Front
	
	glTexCoord2f(0.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, 1.0f);	// Left Bottom Front
	
	glTexCoord2f(1.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, 1.0f);	// Right Bottom	Back


    glEnd();
	
	// Unbind texture
	glBindTexture(GL_TEXTURE_2D, 0);
	
	// Set it to identity matrix
	glLoadIdentity();
	
	// Translate Triangle backwards by z
	glTranslatef(-2.0f, 0.0f, -7.0f);
	
	glScalef(0.9f, 0.9f, 0.9f);
	
	// Rotate
	glRotatef(anglePyramid, 0.0f, 1.0f, 0.0f);
	
	// bind
	glBindTexture(GL_TEXTURE_2D, texture_stone);
	
    // Triangle Drawing Code
    glBegin(GL_TRIANGLES);
	
	// Front Face
	//glColor3f(1.0f, 0.0f, 0.0f);
	glTexCoord2f(0.5f, 1.0f);
    glVertex3f(0.0f, 1.0f, 0.0f);	// apex
	
	//glColor3f(0.0f, 1.0f, 0.0f);
	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-1.0f, -1.0f, 1.0f);	// front left 
	
	//glColor3f(0.0f, 0.0f, 1.0f);
	glTexCoord2f(1.0f, 0.0f);
	glVertex3f(1.0f, -1.0f, 1.0f);	// front right
	
	// Right Face
	//glColor3f(1.0f, 0.0f, 0.0f);
	glTexCoord2f(0.5f, 1.0f);
    glVertex3f(0.0f, 1.0f, 0.0f);	// apex
	
	//glColor3f(0.0f, 0.0f, 1.0f);
	glTexCoord2f(1.0f, 0.0f);
	glVertex3f(1.0f, -1.0f, 1.0f);	// right - left
	
	//glColor3f(0.0f, 1.0f, 0.0f);
	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(1.0f, -1.0f, -1.0f);
	
	// Back Face
    //glColor3f(1.0f, 0.0f, 0.0f);
	glTexCoord2f(0.5f, 1.0f);
	glVertex3f(0.0f, 1.0f, 0.0f);	// apex
	
	//glColor3f(0.0f, 0.0f, 1.0f);
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(1.0f, -1.0f, -1.0f);
	
	////glColor3f(0.0f, 1.0f, 0.0f);
	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-1.0f, -1.0f, -1.0f);
	
	// Left Face
    //glColor3f(1.0f, 0.0f, 0.0f);
	glTexCoord2f(0.5f, 1.0f);
	glVertex3f(0.0f, 1.0f, 0.0f);	// apex
	
	//glColor3f(0.0f, 1.0f, 0.0f);
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(-1.0f, -1.0f, -1.0f);
	
	//////glColor3f(0.0f, 0.0f, 1.0f);
	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-1.0f, -1.0f, 1.0f);
	
	
    glEnd();
	
	// Unbind texture
	glBindTexture(GL_TEXTURE_2D, 0);
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	angleCube = angleCube + 0.05f;
	if(angleCube >= 360.0f)
	{
		angleCube -= 360.0f;
	}
	
	anglePyramid = anglePyramid + 0.05f;
	if(anglePyramid >= 360.0f)
	{
		anglePyramid -= 360.0f;
	}
}

void uninitialize(void)
{
    // function declarations
    

    // code
	
	if(texture_kundali)
	{
		glDeleteTextures(1, &texture_kundali);
		texture_kundali = 0;
	}
	
	if(texture_stone)
	{
		glDeleteTextures(1, &texture_stone);
		texture_stone = 0;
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
