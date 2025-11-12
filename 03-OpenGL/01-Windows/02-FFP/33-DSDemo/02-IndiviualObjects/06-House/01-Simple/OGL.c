/*
3D house
lights
textures
3d
*/

// Perspective
#define UNICODE
#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>    // For sin/cos in camera movement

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

// Camera parameters
float cameraPosX = 0.0f;            // Camera's X position in world space
float cameraPosY = 5.0f;            // Camera's Y position in world space (initial height above ocean)
float cameraPosZ = 50.0f;           // Camera's Z position in world space
float cameraAngleX = 0.0f;          // Horizontal rotation angle for camera (yaw)
float cameraAngleY = -30.0f;        // Vertical rotation angle for camera (pitch, looking down slightly)
float moveSpeed = 0.5f;             // Speed of camera movement with WASD
int lastMouseX, lastMouseY;
int mouseLeftDown;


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
    float radX = cameraAngleX * M_PI / 180.0f; // Convert camera yaw to radians
    float cosRadX = cos(radX);
    float sinRadX = sin(radX);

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

        case 'w':
        case 'W':
            cameraPosX += sinRadX * moveSpeed;
            cameraPosZ -= cosRadX * moveSpeed;
            break;
        case 's':
        case 'S':
            cameraPosX -= sinRadX * moveSpeed;
            cameraPosZ += cosRadX * moveSpeed;
            break;
        case 'a':
        case 'A':
            cameraPosX -= cosRadX * moveSpeed;
            cameraPosZ -= sinRadX * moveSpeed;
            break;
        case 'd':
        case 'D':
            cameraPosX += cosRadX * moveSpeed;
            cameraPosZ += sinRadX * moveSpeed;
            break;
        case 'q':
        case 'Q': // Move camera up
            cameraPosY += moveSpeed;
            break;
        case 'e':
        case 'E': // Move camera down
            cameraPosY -= moveSpeed;
            break;
        

        default:
            break;
        }

        break;

    case WM_LBUTTONDOWN: {
            // Left mouse button pressed
            mouseLeftDown = 1;
            lastMouseX = LOWORD(lParam); // Get X coordinate of mouse
            lastMouseY = HIWORD(lParam); // Get Y coordinate of mouse
            // Capture mouse input to continue receiving messages even if mouse moves outside window
            SetCapture(hwnd);
            break;
        }

        case WM_LBUTTONUP: {
            // Left mouse button released
            mouseLeftDown = 0;
            // Release mouse capture
            ReleaseCapture();
            break;
        }

        case WM_MOUSEMOVE: {
            // Mouse moved
            if (mouseLeftDown) {
                int currentMouseX = LOWORD(lParam);
                int currentMouseY = HIWORD(lParam);

                int diffX = currentMouseX - lastMouseX;
                int diffY = currentMouseY - lastMouseY;

                cameraAngleX += diffX * 0.5f;
                cameraAngleY += diffY * 0.5f;

                // Clamp vertical angle to prevent flipping
                if (cameraAngleY > 80.0f) cameraAngleY = 80.0f;
                if (cameraAngleY < -80.0f) cameraAngleY = -80.0f;

                lastMouseX = currentMouseX;
                lastMouseY = currentMouseY;

                InvalidateRect(hwnd, NULL, FALSE); // Request a repaint (sends WM_PAINT message)
            }
            break;
        }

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
	BOOL LoadGLTexture(GLuint *texture, TCHAR imageResourceId[]);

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
	glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL); // Enable color material for lighting to work with glColor3f or vertex colors
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE); // Make vertex colors affect ambient and diffuse light

    // Enable Texturing
    glEnable(GL_TEXTURE_2D);

    // Define light properties (e.g., a simple directional light)
    GLfloat light_position[] = { 1.0f, 1.0f, 1.0f, 0.0f }; // Directional light
    GLfloat light_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat light_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.2f, 0.2f, 0.3f, 1.0f); // Dark blue background
    
	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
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
        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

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
    void DrawSimpleQuad(float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float x4, float y4, float z4,
                      GLfloat nx, GLfloat ny, GLfloat nz);
    void DrawSimpleTriangle(float x1, float y1, float z1,
                        float x2, float y2, float z2,
                        float x3, float y3, float z3,
                        GLfloat nx, GLfloat ny, GLfloat nz);
    void DrawMainWalls();
    void DrawPitchedRoofSection(float base_width, float base_depth, float peak_height, float roof_height_offset, float z_offset);
    void DrawChimney();
    void DrawDoorWithFrame();
    void DrawWindow(float xPos, float yPos, float zPos, float width, float height);
    void DrawPorch();
    void DrawSteps();

    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);
	
	// Set it to identity matrix
	glLoadIdentity();
	
    // --- Camera Control (WASD and Mouse combined) ---
    // First, translate the world by the inverse of the camera's position
    glTranslatef(-cameraPosX, -cameraPosY, -cameraPosZ);
    // Then, rotate the world by the inverse of the camera's orientation
    glRotatef(-cameraAngleY, 1.0f, 0.0f, 0.0f); // Invert pitch
    glRotatef(-cameraAngleX, 0.0f, 1.0f, 0.0f); // Invert yaw

    // --- Draw the Complex House ---
    glPushMatrix(); // Save the current (camera) matrix

        // **********************************************
        // NEW: Apply a uniform scaling factor to the entire house
        float houseGlobalScale = 1.5f; // Increase this value to make the house even larger
        glScalef(houseGlobalScale, houseGlobalScale, houseGlobalScale);
        // **********************************************

        // All the house drawing calls remain the same, but their output
        // will now be scaled up by 'houseGlobalScale'
        DrawMainWalls();
        DrawPitchedRoofSection(10.0f, 10.0f, 3.0f, 6.0f, 0.0f); // Main roof
        DrawChimney();
        DrawDoorWithFrame();

        // Windows on the front wall
        DrawWindow(-3.0f, 3.0f, 5.01f, 2.0f, 2.0f); // Left window
        DrawWindow( 3.0f, 3.0f, 5.01f, 2.0f, 2.0f); // Right window

        // Window on the left wall
        glPushMatrix();
            glTranslatef(-5.01f, 3.0f, 0.0f);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Rotate to face left
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        // Window on the right wall
        glPushMatrix();
            glTranslatef(5.01f, 3.0f, 0.0f);
            glRotatef(-90.0f, 0.0f, 1.0f, 0.0f); // Rotate to face right
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        // Window on the back wall
        glPushMatrix();
            glTranslatef(0.0f, 3.0f, -5.01f);
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f); // Rotate to face back
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        DrawPorch();
        DrawSteps();

    glPopMatrix(); // Restore the camera matrix

    // If you have a terrain, draw it here
    // DrawTerrain(); // If scaled, ensure its coordinates match the new house scale if they need to interact

    // swap the buffers
    SwapBuffers(ghdc);
}

// Helper to draw a textured quad with normals
void DrawSimpleQuad(float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float x4, float y4, float z4,
                      GLfloat nx, GLfloat ny, GLfloat nz) {
    glNormal3f(nx, ny, nz);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y1, z1);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x2, y2, z2);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x3, y3, z3);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x4, y4, z4);
}

// Draws a triangle with a single normal for the entire face
void DrawSimpleTriangle(float x1, float y1, float z1,
                        float x2, float y2, float z2,
                        float x3, float y3, float z3,
                        GLfloat nx, GLfloat ny, GLfloat nz) {
    glNormal3f(nx, ny, nz);
    glVertex3f(x1, y1, z1);
    glVertex3f(x2, y2, z2);
    glVertex3f(x3, y3, z3);
}


// --- Complex House Components ---

void DrawMainWalls() {
    glColor3f(0.85f, 0.85f, 0.8f); // Light beige/cream for walls

    glBegin(GL_QUADS);
        // Front Wall (facing +Z)
        DrawSimpleQuad(-5.0f, 0.0f, 5.0f,  5.0f, 0.0f, 5.0f,  5.0f, 6.0f, 5.0f, -5.0f, 6.0f, 5.0f, 0.0f, 0.0f, 1.0f);
        // Back Wall (facing -Z)
        DrawSimpleQuad( 5.0f, 0.0f, -5.0f, -5.0f, 0.0f, -5.0f, -5.0f, 6.0f, -5.0f,  5.0f, 6.0f, -5.0f, 0.0f, 0.0f, -1.0f);
        // Right Wall (facing +X)
        DrawSimpleQuad(5.0f, 0.0f,  5.0f,  5.0f, 0.0f, -5.0f,  5.0f, 6.0f, -5.0f,  5.0f, 6.0f,  5.0f, 1.0f, 0.0f, 0.0f);
        // Left Wall (facing -X)
        DrawSimpleQuad(-5.0f, 0.0f, -5.0f, -5.0f, 0.0f,  5.0f, -5.0f, 6.0f,  5.0f, -5.0f, 6.0f, -5.0f, -1.0f, 0.0f, 0.0f);
    glEnd();
}

void DrawPitchedRoofSection(float base_width, float base_depth, float peak_height, float roof_height_offset, float z_offset) {
    glColor3f(0.6f, 0.2f, 0.1f); // Reddish-brown for roof tiles

    float half_width = base_width / 2.0f;
    float half_depth = base_depth / 2.0f;

    glBegin(GL_TRIANGLES);
        // Front slope
        DrawSimpleTriangle(-half_width, roof_height_offset, half_depth + z_offset,
                           half_width, roof_height_offset, half_depth + z_offset,
                           0.0f, roof_height_offset + peak_height, z_offset,
                           0.0f, 0.707f, 0.707f); // Normal for front slope

        // Back slope
        DrawSimpleTriangle(half_width, roof_height_offset, -half_depth + z_offset,
                           -half_width, roof_height_offset, -half_depth + z_offset,
                           0.0f, roof_height_offset + peak_height, z_offset,
                           0.0f, 0.707f, -0.707f); // Normal for back slope
    glEnd();

    glBegin(GL_QUADS);
        // Left gable (triangle converted to quad for simplicity, or use GL_TRIANGLES)
        // For a true triangle gable, you'd use GL_TRIANGLES and calculate the normal
        // For simplicity, let's assume a flat end for now, or use the triangle primitive.
        // If it's a simple pitched roof, these are the side triangles.
        // Left side triangle (gable)
        DrawSimpleTriangle(-half_width, roof_height_offset, -half_depth + z_offset,
                           -half_width, roof_height_offset, half_depth + z_offset,
                           0.0f, roof_height_offset + peak_height, z_offset,
                           -1.0f, 0.0f, 0.0f); // Normal for left gable

        // Right side triangle (gable)
        DrawSimpleTriangle(half_width, roof_height_offset, half_depth + z_offset,
                           half_width, roof_height_offset, -half_depth + z_offset,
                           0.0f, roof_height_offset + peak_height, z_offset,
                           1.0f, 0.0f, 0.0f); // Normal for right gable
    glEnd();
}

void DrawChimney() {
    glColor3f(0.5f, 0.2f, 0.1f); // Darker brick color
    glPushMatrix();
        glTranslatef(3.0f, 6.0f, -4.0f); // Position on the roof
        glScalef(0.8f, 2.0f, 0.8f); // Scale for chimney size

        glBegin(GL_QUADS);
            // Front
            DrawSimpleQuad(-0.5f, 0.0f, 0.5f,  0.5f, 0.0f, 0.5f,  0.5f, 1.0f, 0.5f, -0.5f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f);
            // Back
            DrawSimpleQuad( 0.5f, 0.0f, -0.5f, -0.5f, 0.0f, -0.5f, -0.5f, 1.0f, -0.5f,  0.5f, 1.0f, -0.5f, 0.0f, 0.0f, -1.0f);
            // Right
            DrawSimpleQuad(0.5f, 0.0f, 0.5f,  0.5f, 0.0f, -0.5f,  0.5f, 1.0f, -0.5f,  0.5f, 1.0f, 0.5f, 1.0f, 0.0f, 0.0f);
            // Left
            DrawSimpleQuad(-0.5f, 0.0f, -0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 1.0f, 0.5f, -0.5f, 1.0f, -0.5f, -1.0f, 0.0f, 0.0f);
            // Top
            DrawSimpleQuad(-0.5f, 1.0f, 0.5f,  0.5f, 1.0f, 0.5f,  0.5f, 1.0f, -0.5f, -0.5f, 1.0f, -0.5f, 0.0f, 1.0f, 0.0f);
        glEnd();
    glPopMatrix();
}

void DrawDoorWithFrame() {
    // Door itself
    glColor3f(0.5f, 0.3f, 0.0f); // Brown
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.01f); // Slightly in front of the wall
        glBegin(GL_QUADS);
            DrawSimpleQuad(-1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,  1.0f, 3.0f, 0.0f, -1.0f, 3.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();

    // Door frame
    glColor3f(0.3f, 0.15f, 0.0f); // Darker brown
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.02f); // Even further in front
        glBegin(GL_QUADS);
            // Top frame
            DrawSimpleQuad(-1.2f, 3.0f, 0.0f,  1.2f, 3.0f, 0.0f,  1.2f, 3.2f, 0.0f, -1.2f, 3.2f, 0.0f, 0.0f, 0.0f, 1.0f);
            // Left frame
            DrawSimpleQuad(-1.2f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, -1.0f, 3.2f, 0.0f, -1.2f, 3.2f, 0.0f, 0.0f, 0.0f, 1.0f);
            // Right frame
            DrawSimpleQuad( 1.0f, 0.0f, 0.0f,  1.2f, 0.0f, 0.0f,  1.2f, 3.2f, 0.0f,  1.0f, 3.2f, 0.0f, 0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();
}

void DrawWindow(float xPos, float yPos, float zPos, float width, float height) {
    glColor3f(0.7f, 0.8f, 0.9f); // Light blue for glass
    glPushMatrix();
        glTranslatef(xPos, yPos, zPos); // Position the window
        glBegin(GL_QUADS);
            // Glass pane
            DrawSimpleQuad(-width/2, -height/2, 0.01f,  width/2, -height/2, 0.01f,
                           width/2,  height/2, 0.01f, -width/2,  height/2, 0.01f, 0.0f, 0.0f, 1.0f);
        glEnd();

        // Window frame
        glColor3f(0.3f, 0.15f, 0.0f); // Darker brown for frame
        glBegin(GL_QUADS);
            // Top frame
            DrawSimpleQuad(-width/2 - 0.1f, height/2, 0.02f,  width/2 + 0.1f, height/2, 0.02f,
                           width/2 + 0.1f, height/2 + 0.1f, 0.02f, -width/2 - 0.1f, height/2 + 0.1f, 0.02f, 0.0f, 0.0f, 1.0f);
            // Bottom frame
            DrawSimpleQuad(-width/2 - 0.1f, -height/2 - 0.1f, 0.02f,  width/2 + 0.1f, -height/2 - 0.1f, 0.02f,
                           width/2 + 0.1f, -height/2, 0.02f, -width/2 - 0.1f, -height/2, 0.02f, 0.0f, 0.0f, 1.0f);
            // Left frame
            DrawSimpleQuad(-width/2 - 0.1f, -height/2 - 0.1f, 0.02f, -width/2, -height/2 - 0.1f, 0.02f,
                           -width/2, height/2 + 0.1f, 0.02f, -width/2 - 0.1f, height/2 + 0.1f, 0.02f, 0.0f, 0.0f, 1.0f);
            // Right frame
            DrawSimpleQuad( width/2, -height/2 - 0.1f, 0.02f,  width/2 + 0.1f, -height/2 - 0.1f, 0.02f,
                            width/2 + 0.1f, height/2 + 0.1f, 0.02f,  width/2, height/2 + 0.1f, 0.02f, 0.0f, 0.0f, 1.0f);

            // Mullions (vertical and horizontal dividers)
            glColor3f(0.2f, 0.1f, 0.0f); // Even darker for mullions
            // Vertical mullion
            DrawSimpleQuad(-0.05f, -height/2, 0.03f,  0.05f, -height/2, 0.03f,
                           0.05f, height/2, 0.03f, -0.05f, height/2, 0.03f, 0.0f, 0.0f, 1.0f);
            // Horizontal mullion
            DrawSimpleQuad(-width/2, -0.05f, 0.03f,  width/2, -0.05f, 0.03f,
                           width/2, 0.05f, 0.03f, -width/2, 0.05f, 0.03f, 0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();
}

void DrawPorch() {
    glColor3f(0.7f, 0.7f, 0.7f); // Gray for concrete/stone
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 6.5f); // Position in front of the house
        glScalef(4.0f, 0.2f, 2.0f); // Size of the porch base
        glBegin(GL_QUADS);
            // Top surface
            DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f);
            // Sides (simplified)
            DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();

    // Porch columns
    glColor3f(0.9f, 0.9f, 0.9f); // White for columns
    // Front-left column
    glPushMatrix();
        glTranslatef(-3.5f, 0.0f, 7.5f);
        glScalef(0.3f, 3.0f, 0.3f); // Column size
        glBegin(GL_QUADS);
            DrawSimpleQuad(-0.5f, 0.0f, 0.5f,  0.5f, 0.0f, 0.5f,  0.5f, 1.0f, 0.5f, -0.5f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f);
            DrawSimpleQuad( 0.5f, 0.0f, -0.5f, -0.5f, 0.0f, -0.5f, -0.5f, 1.0f, -0.5f,  0.5f, 1.0f, -0.5f, 0.0f, 0.0f, -1.0f);
            DrawSimpleQuad(0.5f, 0.0f, 0.5f,  0.5f, 0.0f, -0.5f,  0.5f, 1.0f, -0.5f,  0.5f, 1.0f, 0.5f, 1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(-0.5f, 0.0f, -0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 1.0f, 0.5f, -0.5f, 1.0f, -0.5f, -1.0f, 0.0f, 0.0f);
        glEnd();
    glPopMatrix();

    // Front-right column
    glPushMatrix();
        glTranslatef(3.5f, 0.0f, 7.5f);
        glScalef(0.3f, 3.0f, 0.3f);
        glBegin(GL_QUADS);
            DrawSimpleQuad(-0.5f, 0.0f, 0.5f,  0.5f, 0.0f, 0.5f,  0.5f, 1.0f, 0.5f, -0.5f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f);
            DrawSimpleQuad( 0.5f, 0.0f, -0.5f, -0.5f, 0.0f, -0.5f, -0.5f, 1.0f, -0.5f,  0.5f, 1.0f, -0.5f, 0.0f, 0.0f, -1.0f);
            DrawSimpleQuad(0.5f, 0.0f, 0.5f,  0.5f, 0.0f, -0.5f,  0.5f, 1.0f, -0.5f,  0.5f, 1.0f, 0.5f, 1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(-0.5f, 0.0f, -0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 1.0f, 0.5f, -0.5f, 1.0f, -0.5f, -1.0f, 0.0f, 0.0f);
        glEnd();
    glPopMatrix();

    // Porch roof
    glColor3f(0.6f, 0.2f, 0.1f); // Same as main roof
    glPushMatrix();
        glTranslatef(0.0f, 3.0f, 7.5f); // Position above columns
        glScalef(4.5f, 0.1f, 2.5f); // Size of porch roof
        glBegin(GL_QUADS);
            // Top surface
            DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f);
            // Sides (simplified)
            DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();
}

void DrawSteps() {
    glColor3f(0.4f, 0.4f, 0.4f); // Darker gray for steps
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.0f); // Base position

        // First step
        glPushMatrix();
            glTranslatef(0.0f, 0.0f, 0.5f);
            glScalef(2.5f, 0.2f, 1.0f);
            glBegin(GL_QUADS);
                DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f); // Top
                DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f); // Front
            glEnd();
        glPopMatrix();

        // Second step
        glPushMatrix();
            glTranslatef(0.0f, 0.2f, 1.5f);
            glScalef(2.0f, 0.2f, 1.0f);
            glBegin(GL_QUADS);
                DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f); // Top
                DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f); // Front
            glEnd();
        glPopMatrix();

    glPopMatrix();
}

void update(void)
{
	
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
