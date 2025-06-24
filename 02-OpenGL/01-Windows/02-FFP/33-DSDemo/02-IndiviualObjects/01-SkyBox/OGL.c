// Texture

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
//#include <GL/glext.h> // !!! ADD THIS LINE !!! For GL_CLAMP_TO_EDGE and other extensions

#define GL_CLAMP_TO_EDGE 0x812F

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
// Global texture IDs
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;

// Global variables for camera position and rotation
GLfloat g_camera_x = 0.0f;
GLfloat g_camera_y = 0.0f;
GLfloat g_camera_z = 0.0f;
GLfloat g_camera_yaw = 0.0f;    // Rotation around Y-axis (look left/right)
GLfloat g_camera_pitch = 0.0f;  // Rotation around X-axis (look up/down)

GLUquadric *quadric = NULL;

// Albedo PBR Superbible 7th edition
// Lights
GLfloat lightAmbient[] = {0.5f, 0.5f, 0.5f, 1.0f};	// no light
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};	// x,y,z,w

// Materials
GLfloat materialAmbient[] = {0.5f, 0.5f, 0.5f, 1.0f};
GLfloat materialDiffuse[] = {0.5f, 0.2f, 0.7f, 1.0f};	// color of object
GLfloat materialSpecular[] = {0.7f, 0.7f, 0.7f, 1.0f};	// grey
GLfloat materialShininess[] = {128.0f};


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
		// Use a block to declare variables
            GLfloat moveSpeed = 0.1f; // Adjust this for faster/slower movement
            GLfloat rotationSpeed = 1.0f; // Adjust this for faster/slower turning

            // Convert yaw from degrees to radians for sin/cos
            // Note: Yaw is typically rotation around Y-axis.
            // If positive yaw is counter-clockwise looking down from top,
            // then:
            // Forward/Backward motion is along -Z' (where Z' is camera Z)
            // Left/Right motion is along +X' (where X' is camera X)
            GLfloat yawRad = g_camera_yaw * M_PI / 180.0f;

        switch (wParam)
        {
        case VK_ESCAPE:
            gbEscKeyPressed = TRUE;
            break;
		
		        case 'W': // Move forward
                case 'w':
                    g_camera_x -= sin(yawRad) * moveSpeed; // Move along camera's -Z (X component)
                    g_camera_z -= cos(yawRad) * moveSpeed; // Move along camera's -Z (Z component)
                    break;
                case 'S': // Move backward
                case 's':
                    g_camera_x += sin(yawRad) * moveSpeed; // Move along camera's +Z (X component)
                    g_camera_z += cos(yawRad) * moveSpeed; // Move along camera's +Z (Z component)
                    break;
                case 'A': // Move left (strafe left)
                case 'a':
                    g_camera_x -= cos(yawRad) * moveSpeed; // Move along camera's -X (X component)
                    g_camera_z += sin(yawRad) * moveSpeed; // Move along camera's -X (Z component)
                    break;
                case 'D': // Move right (strafe right)
                case 'd':
                    g_camera_x += cos(yawRad) * moveSpeed; // Move along camera's +X (X component)
                    g_camera_z -= sin(yawRad) * moveSpeed; // Move along camera's +X (Z component)
                    break;

                case VK_UP:   // Look up (pitch down in OpenGL's world)
                    g_camera_pitch -= rotationSpeed;
                    // Clamp pitch to prevent flipping
                    if (g_camera_pitch < -89.0f) g_camera_pitch = -89.0f;
                    break;
                case VK_DOWN: // Look down (pitch up in OpenGL's world)
                    g_camera_pitch += rotationSpeed;
                    // Clamp pitch to prevent flipping
                    if (g_camera_pitch > 89.0f) g_camera_pitch = 89.0f;
                    break;
                case VK_LEFT: // Look left (yaw left)
                    g_camera_yaw -= rotationSpeed;
                    break;
                case VK_RIGHT: // Look right (yaw right)
                    g_camera_yaw += rotationSpeed;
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
	
	// Load the 6 skybox textures
    
	if(LoadGLTexture(&g_skybox_texture_front, MAKEINTRESOURCE(SKY_FRONT)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for front \n");
        return (-6);
	}
	
	if(LoadGLTexture(&g_skybox_texture_back, MAKEINTRESOURCE(SKY_BACK)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	if(LoadGLTexture(&g_skybox_texture_left, MAKEINTRESOURCE(SKY_LEFT)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	if(LoadGLTexture(&g_skybox_texture_right, MAKEINTRESOURCE(SKY_RIGHT)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	if(LoadGLTexture(&g_skybox_texture_top, MAKEINTRESOURCE(SKY_TOP)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	if(LoadGLTexture(&g_skybox_texture_bottom, MAKEINTRESOURCE(SKY_BOTTOM)) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	// Enable Texturing
	glEnable(GL_TEXTURE_2D);
	
	// Initialize Quadric
	quadric = gluNewQuadric();
	
	// Set quadric properties for smoother surfaces
    gluQuadricDrawStyle(quadric, GLU_FILL); // Fill solid surfaces
    gluQuadricNormals(quadric, GLU_SMOOTH); // Generate smooth normals for lighting
    gluQuadricTexture(quadric, GL_TRUE); // Enable texture coordinates generation for quadrics

	// set sun's polygon property 
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	// Light Configuration
	glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);	// light float array, ambient lighting
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);	// diffused lighting
	glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);	// light position
	glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);	// light specular
	
	glEnable(GL_LIGHT0);
	glEnable(GL_AUTO_NORMAL);	// gives normals automatically
	glEnable(GL_NORMALIZE);
	glEnable(GL_LIGHTING);
	glEnable(GL_COLOR_MATERIAL);
	
	// Material Configuration
	glMaterialfv(GL_FRONT, GL_AMBIENT, materialAmbient);
	glMaterialfv(GL_FRONT, GL_DIFFUSE, materialDiffuse);
	glMaterialfv(GL_FRONT, GL_SHININESS, materialShininess);
	glMaterialfv(GL_FRONT, GL_SPECULAR, materialSpecular);
	
	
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
    GLubyte *pPixels = NULL; // Pointer to our own pixel buffer

    // code
    // Load the bitmap as image
    hBitmap = (HBITMAP)LoadImage(GetModuleHandle(NULL), imageResourceId, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);

    if(hBitmap)
    {
        bResult = TRUE;

        // Get bitmap struct from loaded bitmap image
        GetObject(hBitmap, sizeof(BITMAP), &bmp);

        // --- CRITICAL FIX START ---
        // Prepare a BITMAPINFOHEADER structure for GetDIBits
        BITMAPINFOHEADER bi;
        ZeroMemory(&bi, sizeof(bi)); // Initialize to zeros
        bi.biSize = sizeof(bi);
        bi.biWidth = bmp.bmWidth;
        bi.biHeight = bmp.bmHeight; // GetDIBits needs positive height for bottom-up DIB
        bi.biPlanes = 1;
        bi.biBitCount = 24; // Assuming 24-bit RGB/BGR for simplicity. Adjust if your BMPs are 32-bit.
        bi.biCompression = BI_RGB; // No compression

        // Calculate size of pixel data buffer
        // bmp.bmWidthBytes can have padding, so recalculate row size for 24-bit
        // Row size must be a multiple of 4 bytes for DIBs (DWORD alignment)
        int rowSize = ((bmp.bmWidth * 3 + 3) / 4) * 4; // Bytes per row (24-bit is 3 bytes per pixel)
        int imageSize = rowSize * bmp.bmHeight;

        pPixels = (GLubyte *)malloc(imageSize); // Allocate memory for pixels
        if (pPixels == NULL) {
            fprintf(stderr, "Error: Failed to allocate memory for pixels.\n");
            DeleteObject(hBitmap);
            return FALSE;
        }

        // Get the actual pixel bits into our buffer
        // GetDIBits reads into a bottom-up DIB by default if biHeight is positive
        HDC hdc = GetDC(NULL); // Get a screen DC
        int success = GetDIBits(hdc, hBitmap, 0, bmp.bmHeight, pPixels, (BITMAPINFO*)&bi, DIB_RGB_COLORS);
        ReleaseDC(NULL, hdc); // Release the DC
        
        if (!success) {
            fprintf(stderr, "Error: Failed to get DIBits.\n");
            free(pPixels);
            DeleteObject(hBitmap);
            return FALSE;
        }
        // --- CRITICAL FIX END ---

        // Generate opengl texture object
        glGenTextures(1, texture);

        // Bind to the new texture
        glBindTexture(GL_TEXTURE_2D, *texture);

        // Unpack the image into memory for faster loading (applies to pixel data supplied to OpenGL)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4); // Standard DIBs are 4-byte aligned rows

        // Mipmapping
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		
		// Set texture parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); // Clamp to edge is crucial for skybox
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // Combination of two functions - use our own pPixels buffer
        // Note: BMPs typically store pixel rows "upside down" (bottom-up).
        // GetDIBits with positive biHeight gets it bottom-up.
        // gluBuild2DMipmaps might expect top-down or handle bottom-up with GL_BGR/GL_RGB.
        // GL_BGR_EXT is correct for standard BMP byte order (Blue, Green, Red).
        gluBuild2DMipmaps(GL_TEXTURE_2D, 3, bmp.bmWidth, bmp.bmHeight, GL_BGR_EXT, GL_UNSIGNED_BYTE, pPixels);

        // Unbind
        glBindTexture(GL_TEXTURE_2D, 0);

        // Delete HBITMAP object and free our pixel buffer
        DeleteObject(hBitmap);
        hBitmap = NULL; // Good practice to nullify
        free(pPixels); // Free our dynamically allocated pixel buffer
        pPixels = NULL; // Good practice to nullify
    }
    // Else branch for if hBitmap is NULL, bResult remains FALSE
    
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
	
	// --- Skybox Drawing ---
    // 1. Save current matrix state
    glPushMatrix();

    // 2. Disable translation effect of camera.
    //    Get the camera's current orientation (rotation) only,
    //    and apply it to the skybox, but don't apply camera's position.
    //    This assumes your camera's modelview matrix is applied BEFORE this point,
    //    or that you're manually doing camera transformations.
    //    If you use gluLookAt(), this needs to be done carefully.
    //    A common FFP hack is to apply only rotations, and translate to origin.
    //    Let's assume a simple camera moving in Z for this example.
    
    // Instead of using glLoadIdentity() and then specific rotations,
    // a common FFP technique is to extract the rotation from the camera's
    // accumulated modelview matrix and apply it, then reset translation.
    // However, if your camera is just a simple glTranslatef and glRotatef,
    // you can simplify:

    // This block assumes your camera's modelview transformation (glTranslatef, glRotatef)
    // has already been applied *before* this display function is called.
    // If your camera translates, you need to counteract it for the skybox.
    // The easiest FFP way is often to do the skybox drawing *before* your main
    // camera setup, or to manipulate the matrix stack carefully.

    // Let's use a common FFP method:
    // a. Clear current matrix
    // b. Apply camera's *rotations* only (assuming you have separate rotation variables for your camera)
    // c. Draw skybox
    // d. Restore matrix

    // For a simpler example, let's just make the skybox always centered at (0,0,0)
    // and let camera rotation influence it naturally.
    // The trick is the glDepthMask(GL_FALSE) to draw "behind" other objects.

	// Rotate the skybox based on camera's yaw and pitch
    glRotatef(g_camera_pitch, 1.0f, 0.0f, 0.0f); // Pitch (up/down)
    glRotatef(g_camera_yaw, 0.0f, 1.0f, 0.0f);   // Yaw (left/right)

    // Disable depth writing so skybox doesn't occlude scene objects
    glDepthMask(GL_FALSE);
	glDisable(GL_LIGHTING); // Temporarily disable lighting
	glColor3f(1.0f, 1.0f, 1.0f); // Set current color to white for texture modulation (just in case)
	//glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE); // Texture completely replaces fragment color
    
    // Make skybox large enough to encompass the scene
    float size = 50.0f; // Adjust size based on your scene's scale

    // Draw Front face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_front);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size, -size);
    glEnd();

    // Draw Back face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_back);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( size,  size,  size);
    glEnd();

    // Draw Left face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_left);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-size,  size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size,  size);
    glEnd();

    // Draw Right face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_right);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( size,  size, -size);
    glEnd();

    // Draw Top face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_top);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size,  size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size,  size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size,  size);
    glEnd();

    // Draw Bottom face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_bottom);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size, -size, -size);
    glEnd();

    // Re-enable depth writing for scene objects
    // After drawing ALL skybox faces:
	glEnable(GL_LIGHTING); // Re-enable lighting for the rest of your scene
	//glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // Reset texture environment for lit objects
	glDepthMask(GL_TRUE); // Re-enable depth writing for main scene

    // Restore matrix state for drawing scene objects (if you pushed it)
    glPopMatrix();

    // --- Main Scene Drawing (e.g., your Supershape) ---
    // At this point, the matrix is back to glLoadIdentity() thanks to glPopMatrix().
    // Now, apply camera transformations for the scene objects.
    // NOTE: Order of rotations and translation is crucial for "first-person" camera.

    // 1. Apply camera's pitch (X-axis rotation)
    glRotatef(g_camera_pitch, 1.0f, 0.0f, 0.0f);

    // 2. Apply camera's yaw (Y-axis rotation)
    glRotatef(g_camera_yaw, 0.0f, 1.0f, 0.0f);

    // 3. Apply camera's translation. This moves the *world* by the NEGATIVE of camera's position.
    // If g_camera_x increases (camera moves right), the world must shift left (-g_camera_x).
    glTranslatef(-g_camera_x, -g_camera_y, -g_camera_z);

	
	// adjust the poles of the sphere of sun
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);  // as the poles are aligned in z-axis that too horizontal..using right hand rule we can see thumb as x-axis and hence we are rotating by x-axis

    // make sun white
    glColor3f(0.0f, 1.0f, 1.0f);

    gluSphere(quadric, 1.0f, 50, 50); // glBegin and glEnd is inside this function
	
	// Rectangle Drawing Code
    glBegin(GL_QUADS);
	
	// Front Face
	// all z positive
	glColor3f(1.0f, 0.0f, 0.0f);	// red
    glVertex3f(1.0f, 1.0f, 1.0f);	// Right Top
	glVertex3f(-1.0f, 1.0f, 1.0f);	// Left Top
    glVertex3f(-1.0f, -1.0f, 1.0f);	// Left Bottom
    glVertex3f(1.0f, -1.0f, 1.0f);	// Right Bottom

	// Right Face
	glColor3f(0.0f, 1.0f, 0.0f);	// blue
    glVertex3f(1.0f, 1.0f, -1.0f);	// Right Top Back
	glVertex3f(1.0f, 1.0f, 1.0f);	// Left Top Front
    glVertex3f(1.0f, -1.0f, 1.0f);	// Left Bottom Front
    glVertex3f(1.0f, -1.0f, -1.0f);	// Right Bottom	Back

	// Back Face
	// all z negative
	glColor3f(0.0f, 0.0f, 1.0f);	// green
    glVertex3f(-1.0f, 1.0f, -1.0f);	// Right Top Back
	glVertex3f(1.0f, 1.0f, -1.0f);	// Left Top Front
    glVertex3f(1.0f, -1.0f, -1.0f);	// Left Bottom Front
    glVertex3f(-1.0f, -1.0f, -1.0f);	// Right Bottom	Back
	
	// Left Face
	glColor3f(0.0f, 1.0f, 1.0f);	// cyan
    glVertex3f(-1.0f, 1.0f, 1.0f);	// Right Top Back
	glVertex3f(-1.0f, 1.0f, -1.0f);	// Left Top Front
    glVertex3f(-1.0f, -1.0f, -1.0f);	// Left Bottom Front
    glVertex3f(-1.0f, -1.0f, 1.0f);	// Right Bottom	Back

	// Top Face
	glColor3f(1.0f, 0.0f, 1.0f);	// magenta
    glVertex3f(1.0f, 1.0f, -1.0f);	// Right Top Back
	glVertex3f(-1.0f, 1.0f, -1.0f);	// Left Top Back
    glVertex3f(-1.0f, 1.0f, 1.0f);	// Left Bottom Front
    glVertex3f(1.0f, 1.0f, 1.0f);	// Right Bottom	Front

	// Bottom Face
	glColor3f(1.0f, 1.0f, 0.0f);	// yellow
    glVertex3f(1.0f, -1.0f, -1.0f);	// Right Top Back
	glVertex3f(-1.0f, -1.0f, -1.0f);	// Left Top Front
    glVertex3f(-1.0f, -1.0f, 1.0f);	// Left Bottom Front
    glVertex3f(1.0f, -1.0f, 1.0f);	// Right Bottom	Back


    glEnd();
	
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
	if(quadric)
	{
		gluDeleteQuadric(quadric);	
		quadric = NULL;
		
	}
	
	if(g_skybox_texture_back)
	{
		glDeleteTextures(1, &g_skybox_texture_back);
		g_skybox_texture_back = 0;
	}
	
	if(g_skybox_texture_front)
	{
		glDeleteTextures(1, &g_skybox_texture_front);
		g_skybox_texture_front = 0;
	}
	
	if(g_skybox_texture_left)
	{
		glDeleteTextures(1, &g_skybox_texture_left);
		g_skybox_texture_left = 0;
	}
	
	if(g_skybox_texture_right)
	{
		glDeleteTextures(1, &g_skybox_texture_right);
		g_skybox_texture_right = 0;
	}
	
	if(g_skybox_texture_top)
	{
		glDeleteTextures(1, &g_skybox_texture_top);
		g_skybox_texture_top = 0;
	}
	
	if(g_skybox_texture_bottom)
	{
		glDeleteTextures(1, &g_skybox_texture_bottom);
		g_skybox_texture_bottom = 0;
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
