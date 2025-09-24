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

// Images
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define GL_CLAMP_TO_EDGE 0x812F

#define MAX_TRAIL_POINTS 100

typedef struct {
    float x, y, z;
} Vec3;

Vec3 planetTrails[9][MAX_TRAIL_POINTS]; // trail points for each planet
int trailLengths[9] = {0};               // current number of points stored per planet
int trailIndices[9] = {0};               // current insert index for circular buffer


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

void drawStars(int starCount);
void setupLighting();
void drawMoon(float radius);

// Globals for rotation angles (orbit and rotation)
float orbitAngles[9] = {0};    // Orbital position of sun+8 planets
float rotationAngles[9] = {0}; // Rotations around planet own axis

// Some example scales (not to scale!)
float planetRadius[9] = { 2.0, 0.4, 0.9, 0.95, 0.5, 1.1, 2.5, 2.0, 1.95 }; // sun,mer,ven,ear,mar,jup,sat,ura,nep
float orbitRadius[9] = { 0, 5, 7, 10, 14, 20, 27, 32, 38 }; // distances from sun center

float orbitSpeeds[9] = { 0, 4.74f, 3.5f, 2.98f, 2.4f, 1.31f, 0.97f, 0.68f, 0.54f };  // arbitrary for visualization
float rotationSpeeds[9] = { 14, 10, 8, 7, 6, 12, 9, 7, 6 }; // day rotation speeds

// Textures for sun + planets (load textures and assign GLuint here)
GLuint planetTextures[9];

// Global texture IDs
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;
GLuint g_ring_texture;
GLuint g_moon_texture;

// Global quadric for spheres
GLUquadric* quadric;

// Camera position in world coordinates
GLfloat camX = 0.0f;
GLfloat camY = 0.0f;
GLfloat camZ = 5.0f;  // Start a bit back so we can see objects in front

// Camera rotation angles (degrees)
// Yaw: rotation around Y-axis (looking left/right)
// Pitch: rotation around X-axis (looking up/down)
GLfloat yaw = 0.0f;    // 0 means looking along -Z axis
GLfloat pitch = 0.0f;  // 0 means horizon level

// Global variables to track mouse
static int lastMouseX = -1;
static int lastMouseY = -1;
static BOOL isFirstMouseMove = TRUE;
float mouseSensitivity = 0.1f;

int moonIndex = 9;           // assuming 9 is the index for the moon in your arrays
float moonOrbitRadius = 1.5f; // some radius for moon orbit distance, adjust as needed

float sunPulseAngle = 0.0f; // Incremental angle to animate pulse

void drawPlanet(int planetIndex);
void updateSolarSystem();
void drawRing(GLfloat innerRadius, GLfloat outerRadius, int numSegments, GLuint ringTexture);
BOOL loadPNGTexture(const char* filename, GLuint* out_textureID);
void drawTrails();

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
    
        case WM_MOUSEMOVE:
        {
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);

            if (isFirstMouseMove)
            {
                lastMouseX = mouseX;
                lastMouseY = mouseY;
                isFirstMouseMove = FALSE;
            }

            int deltaX = mouseX - lastMouseX;
            int deltaY = mouseY - lastMouseY;

            lastMouseX = mouseX;
            lastMouseY = mouseY;

            // Update yaw and pitch with sensitivity, invert Y for natural look
            yaw += deltaX * mouseSensitivity;
            pitch -= deltaY * mouseSensitivity;

            // Clamp pitch to avoid flipping
            if (pitch > 89.0f) pitch = 89.0f;
            if (pitch < -89.0f) pitch = -89.0f;

            // Keep yaw in [0, 360)
            if (yaw >= 360.0f) yaw -= 360.0f;
            else if (yaw < 0.0f) yaw += 360.0f;

            break;
        }

        case WM_KEYDOWN:
        {
            GLfloat moveSpeed = 0.1f;      // units to move per key press
            GLfloat rotationSpeed = 2.0f;  // degrees to rotate per key press
        
            // Convert yaw degrees to radians for movement calculations
            float yawRad = yaw * (float)M_PI / 180.0f;
        
            switch (wParam)
            {
                // Move forward
                case 'W':
                case 'w':
                    camX -= sinf(yawRad) * moveSpeed;
                    camZ -= cosf(yawRad) * moveSpeed;
                    break;
        
                // Move backward
                case 'S':
                case 's':
                    camX += sinf(yawRad) * moveSpeed;
                    camZ += cosf(yawRad) * moveSpeed;
                    break;
        
                // Strafe left
                case 'A':
                case 'a':
                    camX -= cosf(yawRad) * moveSpeed;
                    camZ += sinf(yawRad) * moveSpeed;
                    break;
        
                // Strafe right
                case 'D':
                case 'd':
                    camX += cosf(yawRad) * moveSpeed;
                    camZ -= sinf(yawRad) * moveSpeed;
                    break;
        
                // Look up (pitch up)
                case VK_UP:
                    pitch -= rotationSpeed;
                    if (pitch < -89.0f) pitch = -89.0f;
                    break;
        
                // Look down (pitch down)
                case VK_DOWN:
                    pitch += rotationSpeed;
                    if (pitch > 89.0f) pitch = 89.0f;
                    break;
        
                // Turn left (yaw left)
                case VK_LEFT:
                    yaw -= rotationSpeed;
                    if (yaw < 0.0f) yaw += 360.0f;
                    break;
        
                // Turn right (yaw right)
                case VK_RIGHT:
                    yaw += rotationSpeed;
                    if (yaw >= 360.0f) yaw -= 360.0f;
                    break;
        
                // Escape key to exit
                case VK_ESCAPE:
                    gbEscKeyPressed = TRUE;
                    break;
        
                default:
                    break;
            }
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

    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	
    quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_TRUE);

    if(loadPNGTexture("sun.png", &planetTextures[0]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for SUN \n");
        return (-6);
	}

    if(loadPNGTexture("mercury.png", &planetTextures[1]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for MERCURY \n");
        return (-6);
	}

    if(loadPNGTexture("venus.png", &planetTextures[2]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for VENUS \n");
        return (-6);
	}

    if(loadPNGTexture("earth.png", &planetTextures[3]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for EARTH \n");
        return (-6);
	}

    if(loadPNGTexture("mars.png", &planetTextures[4]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for MARS \n");
        return (-6);
	}

    if(loadPNGTexture("jupiter.png", &planetTextures[5]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for JUPITER \n");
        return (-6);
	}

    if(loadPNGTexture("saturn.png", &planetTextures[6]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for SATURN \n");
        return (-6);
	}

    if(loadPNGTexture("uranus.png", &planetTextures[7]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for URANUS \n");
        return (-6);
	}

    if(loadPNGTexture("neptune.png", &planetTextures[8]) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for NEPTUNE \n");
        return (-6);
	}

    if (loadPNGTexture("skybox_front.png", &g_skybox_texture_front) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for front \n");
        return (-6);
	}
	
	if(loadPNGTexture("skybox_back.png", &g_skybox_texture_back) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	if(loadPNGTexture("skybox_left.png", &g_skybox_texture_left) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for left \n");
        return (-7);
	}
	
	if(loadPNGTexture("skybox_right.png", &g_skybox_texture_right) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for right \n");
        return (-7);
	}
	
	if(loadPNGTexture("skybox_top.png", &g_skybox_texture_top) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for top \n");
        return (-7);
	}
	
	if(loadPNGTexture("skybox_bottom.png", &g_skybox_texture_bottom) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for bottom \n");
        return (-7);
	}
	
    glEnable(GL_AUTO_NORMAL);	// gives normals automatically
	glEnable(GL_NORMALIZE);
	glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Call this once after OpenGL context is ready
	loadPNGTexture("rings.png", &g_ring_texture);
    loadPNGTexture("moon.png", &g_moon_texture);

	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    return (0); 
}

BOOL loadPNGTexture(const char* filename, GLuint* out_textureID)
{
    int width, height, channels;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* image = stbi_load(filename, &width, &height, &channels, 4); // force RGBA
    if (!image) {
        MessageBox(NULL, TEXT("Failed to load image"), TEXT("Error"), MB_OK);
        return FALSE;
    }

    glGenTextures(1, out_textureID);
    glBindTexture(GL_TEXTURE_2D, *out_textureID);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // robust against irregular row sizes

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, image);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(image);

    return TRUE;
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

void drawRing(GLfloat innerRadius, GLfloat outerRadius, int numSegments, GLuint ringTexture)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ringTexture);

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= numSegments; ++i) {
        float theta = 2.0f * M_PI * (float)i / (float)numSegments;
        float cosTheta = cosf(theta), sinTheta = sinf(theta);

        // Outer vertex
        glTexCoord2f(1.0f * i / numSegments, 1.0f);
        glVertex3f(outerRadius * cosTheta, 0.0f, outerRadius * sinTheta);

        // Inner vertex
        glTexCoord2f(1.0f * i / numSegments, 0.0f);
        glVertex3f(innerRadius * cosTheta, 0.0f, innerRadius * sinTheta);
    }
    glEnd();

    glDisable(GL_TEXTURE_2D);
}


void drawStars(int starCount)
{
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    glPointSize(1.5f);
    glColor3f(1.0f, 1.0f, 1.0f); // White stars
    
    glBegin(GL_POINTS);
    srand(42); // fixed seed for same stars every frame
    for (int i = 0; i < starCount; i++) {
        // Random points on a far sphere around the viewer
        float theta = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        float phi = ((float)rand() / RAND_MAX) * M_PI;
        float r = 100.0f; // far away
        
        float x = r * sinf(phi) * cosf(theta);
        float y = r * cosf(phi);
        float z = r * sinf(phi) * sinf(theta);
        
        glVertex3f(x, y, z);
    }
    glEnd();
    
    glPopAttrib();
}


void drawMoon(float radius)
{
    if (!quadric)
        quadric = gluNewQuadric();
    
    gluQuadricTexture(quadric, GL_TRUE);
    gluQuadricNormals(quadric, GLU_SMOOTH);
    
    glEnable(GL_TEXTURE_2D);
    //glBindTexture(GL_TEXTURE_2D, moonTexture);

    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);  // as the poles are aligned in z-axis that too horizontal..using right hand rule we can see thumb as x-axis and hence we are rotating by x-axis

    gluSphere(quadric, radius, 100, 100);  // more slices and stacks than 50

    
    glDisable(GL_TEXTURE_2D);
}

void drawPlanet(int planetIndex)
{
    glPushMatrix();

    // Apply orbit rotation around the sun for all planets except the sun itself
    if (planetIndex != 0)
        glRotatef(orbitAngles[planetIndex], 0.0, 1.0, 0.0);

    // Translate planet to its orbit radius from the sun center
    glTranslatef(orbitRadius[planetIndex], 0.0, 0.0);

    // Apply planet rotation around its own axis
    glRotatef(rotationAngles[planetIndex], 0.0, 1.0, 0.0);

    // Enable texturing and bind the planet texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, planetTextures[planetIndex]);

    // Align poles vertically
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);

    // Set emission for the sun to make it glow
    if (planetIndex == 0)  // Sun
    {
        // Pulsing value between 0.5 and 1.0
        float intensity = 0.75f + 0.25f * sinf(sunPulseAngle);
        GLfloat emissionColor[] = {intensity, intensity * 0.9f, 0.0f, 1.0f}; // yellowish glow
        glMaterialfv(GL_FRONT, GL_EMISSION, emissionColor);
    }
    else  // Other planets no emission
    {
        GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    }

    // Draw the planet sphere with texture
    gluQuadricTexture(quadric, GL_TRUE);
    gluSphere(quadric, planetRadius[planetIndex], 100, 100);

    // Reset emission to default
    if (planetIndex == 0)
    {
        GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    }

    // Draw Earth's moon
    if (planetIndex == 3)
    {
        glPushMatrix();

        // Moon's orbit rotation around Earth (assuming moonIndex and moonOrbitRadius are declared properly)
        glRotatef(orbitAngles[moonIndex], 0.0f, 1.0f, 0.0f);

        // Moon's distance from Earth
        glTranslatef(moonOrbitRadius, 0.0f, 0.0f);

        // Moon self rotation
        glRotatef(rotationAngles[moonIndex], 0.0f, 1.0f, 0.0f);

        // Draw moon with texture
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, g_moon_texture);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        gluSphere(quadric, planetRadius[moonIndex], 30, 30);
        glDisable(GL_TEXTURE_2D);

        glPopMatrix();
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // Draw Saturn's rings static relative to its orbit position (no rotation)
    if (planetIndex == 6)
    {
        glPushMatrix();

        // Move to Saturn's orbit position only (no rotation)
        glRotatef(orbitAngles[planetIndex], 0.0f, 1.0f, 0.0f);
        glTranslatef(orbitRadius[planetIndex], 0.0f, 0.0f);

        // Align and tilt rings
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(27.0f, 0.0f, 0.0f, 1.0f); // axial tilt

        float saturnRadius = planetRadius[6];
        float inner = 1.3f * saturnRadius;
        float outer = 2.3f * saturnRadius;
        int numSegments = 100;

        drawRing(inner, outer, numSegments, g_ring_texture);

        glPopMatrix();
    }
}
    
void updateSolarSystem()
{
    float speedFactor = 0.01f;  // 10% of original speed

    for (int i = 0; i < 9; ++i)
    {
        orbitAngles[i] += orbitSpeeds[i] * speedFactor;
        if (orbitAngles[i] >= 360.0f) orbitAngles[i] -= 360.0f;

        rotationAngles[i] += rotationSpeeds[i] * speedFactor;
        if (rotationAngles[i] >= 360.0f) rotationAngles[i] -= 360.0f;
    }

    // trails
    for (int i = 1; i < 9; ++i) // skip sun (index 0)
    {
        // Calculate current position of planet i in orbit
        float angleRad = orbitAngles[i] * (float)M_PI / 180.0f;
        float x = orbitRadius[i] * cosf(angleRad);
        float y = 0.0f; // orbital plane assumed horizontal
        float z = orbitRadius[i] * sinf(angleRad);

        // Store position in circular buffer
        planetTrails[i][trailIndices[i]] = (Vec3){x, y, z};
        trailIndices[i] = (trailIndices[i] + 1) % MAX_TRAIL_POINTS;

        if (trailLengths[i] < MAX_TRAIL_POINTS)
            trailLengths[i]++;
    }
    
}

void setupLighting()
{
    GLfloat light_ambient[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    GLfloat light_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // White light
    GLfloat light_position[] = { 0.0f, 0.0f, 0.0f, 1.0f }; // Sun at origin

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
}

void drawTrails()
{
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);

    for (int i = 1; i < 9; ++i)
    {
        if (trailLengths[i] < 2) continue; // need at least two points to draw a line

        glBegin(GL_LINE_STRIP);
        for (int j = 0; j < trailLengths[i]; ++j)
        {
            // Compute index in circular buffer
            int idx = (trailIndices[i] + j) % MAX_TRAIL_POINTS;

            // Fade alpha from 1.0 (newest) to 0.0 (oldest)
            float alpha = (float)j / (float)(trailLengths[i] - 1);

            glColor4f(1.0f, 1.0f, 1.0f, 1.0f - alpha); // white fading to transparent

            Vec3 pos = planetTrails[i][idx];
            glVertex3f(pos.x, pos.y, pos.z);
        }
        glEnd();
    }

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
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

void drawOrbitTrail(float radius)
{
    int segments = 100; // number of line segments for smooth circle
    glColor4f(1.0f, 1.0f, 1.0f, 0.3f); // white with 30% opacity (faint)
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING); // or disable lighting to keep color solid
    glDisable(GL_TEXTURE_2D);

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; i++)
    {
        float angle = 2.0f * M_PI * ((float) i / (float) segments);
        float x = radius * cosf(angle);
        float z = radius * sinf(angle);
        glVertex3f(x, 0.0f, z); // y=0 plane for orbit
    }
    glEnd();

    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
}

void display(void)
{
    void drawOrbitTrail(float radius);

    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);
	
	// Set it to identity matrix
	glLoadIdentity();

    glPushMatrix();

    // Rotate the skybox based on camera's yaw and pitch
    glRotatef(pitch, 1.0f, 0.0f, 0.0f); // Pitch (up/down)
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);   // Yaw (left/right)

    // Disable depth writing so skybox doesn't occlude scene objects
    glDepthMask(GL_FALSE);
	glDisable(GL_LIGHTING); // Temporarily disable lighting
	glEnable(GL_TEXTURE_2D); // Ensure texturing is enabled
    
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
	
    // Rotate pitch around X axis (look up/down)
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f);

    // Rotate yaw around Y axis (look left/right)
    glRotatef(-yaw, 0.0f, 1.0f, 0.0f);

    // Translate scene by negative camera position
    glTranslatef(-camX, -camY, -camZ);

    // Draw stars background
    //drawStars(500);

    // Enable lighting and set it up
    setupLighting();

    //drawTrails();
    
    // Draw circular orbits for all planets except the sun (index 0)
    for (int i = 1; i < 9; i++)
    {
        //drawOrbitTrail(orbitRadius[i]);
    }

    drawPlanet(0); // Sun

    // Draw all other planets
    for (int i = 1; i < 9; i++)
        drawPlanet(i);

    // Draw animated glowing corona as a translucent sphere
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f); // Sun center

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    // Pulsate scale of glow
    float glowScale = 1.05f;
    //glColor4f(1.5f, 0.9f, 0.0f, 0.5f); // Yellowish glow with alpha

    // Use your existing quadric object for sphere
    //gluQuadricDrawStyle(quadric, GLU_FILL);
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_FALSE);

    // Draw sphere slightly larger than the Sun radius, scaled by glowScale
    //gluSphere(quadric, planetRadius[0] * glowScale, 50, 50);

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    // Assume sunRenderTexture is the texture where your sun was rendered

    // Enable blending for glow accumulation
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, planetTextures[0]);

    int num_blur_passes = 10;

    for (int i = 0; i < num_blur_passes; ++i) {
        float scale = 1.1f + i * 0.05f; // gradually increase size
        float alpha = 0.3f / (i + 1);   // decrease alpha
        
        glColor4f(1.0f, 1.0f, 0.8f, alpha);
        
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f); // Sun center
        glScalef(scale, scale, scale);
        
        // Draw a textured quad or sphere here textured with sunRenderTexture
        // Draw the planet sphere with texture
        gluQuadricTexture(quadric, GL_TRUE);
        gluSphere(quadric, planetRadius[0], 100, 100);

        glPopMatrix();
    }
    glDisable(GL_BLEND);

	
    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
    updateSolarSystem();

    //sunPulseAngle += 0.01f; // adjust speed as desired
    if (sunPulseAngle > 2 * M_PI) {
        sunPulseAngle -= 2 * M_PI;
    }

}

void uninitialize(void)
{
    // function declarations
    

    // code
    if (quadric)
    {
        gluDeleteQuadric(quadric);
        quadric = NULL;
    }

    // Delete all planet textures
    glDeleteTextures(9, planetTextures);
    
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
    
    if(g_ring_texture)
    {
        glDeleteTextures(1, &g_ring_texture);
        g_ring_texture = 0;
    }

    if(g_moon_texture)
    {
        glDeleteTextures(1, &g_moon_texture);
        g_moon_texture = 0;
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
