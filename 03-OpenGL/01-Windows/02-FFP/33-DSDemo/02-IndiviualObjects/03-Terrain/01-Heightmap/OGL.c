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

// Global variables for heightmap data, terrain size, camera, etc.
unsigned char* g_HeightmapData = NULL;
int g_HeightmapWidth, g_HeightmapHeight;
GLuint g_TerrainTexture; // For terrain texture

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
float angleTriangle = 0.0f;

// In OGL.h or at the top of your .c file
typedef struct {
    float x, y, z;
} VECTOR3;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// Texture related global variables
GLuint texture_smiley;

// Camera parameters
float cameraPosX = 0.0f;            // Camera's X position in world space
float cameraPosY = 5.0f;            // Camera's Y position in world space (initial height above ocean)
float cameraPosZ = 50.0f;           // Camera's Z position in world space
float cameraAngleX = 0.0f;          // Horizontal rotation angle for camera (yaw)
float cameraAngleY = -30.0f;        // Vertical rotation angle for camera (pitch, looking down slightly)
float moveSpeed = 3.5f;             // Speed of camera movement with WASD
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
	void LoadBMPHeightmap(const TCHAR* filename);
    VECTOR3 CalculateTerrainNormal(int x, int z, float heightScale, int width, int height);
	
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


    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	
    // Set up light properties (ambient, diffuse, specular, position)
    GLfloat light_position[] = {0.0f, 100.0f, 0.0f, 0.0f}; // Directional light from top
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    GLfloat light_ambient[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat light_diffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);

	// Load Textures
	// --- NEW: Load Heightmap ---
    LoadBMPHeightmap(TEXT("Heightmap.bmp")); // Make sure you have a Heightmap.bmp in your project directory
                                            // You might need to adjust the path or copy it to the executable's directory.

	// Enable Texturing
	glEnable(GL_TEXTURE_2D);
	
	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    return (0); 
}

// --- NEW FUNCTION: LoadBMPHeightmap ---
void LoadBMPHeightmap(const TCHAR* filename) {
    HBITMAP hBitmap = (HBITMAP)LoadImage(NULL, filename, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);

    if (hBitmap) {
        BITMAP bmp;
        GetObject(hBitmap, sizeof(BITMAP), &bmp);

        // Ensure it's a grayscale or 24-bit/32-bit BMP
        if (bmp.bmBitsPixel != 8 && bmp.bmBitsPixel != 24 && bmp.bmBitsPixel != 32) {
            fprintf(gpFile, "Unsupported BMP format: %d bits per pixel. Expected 8, 24, or 32.\n", bmp.bmBitsPixel);
            DeleteObject(hBitmap);
            return;
        }

        g_HeightmapWidth = bmp.bmWidth;
        g_HeightmapHeight = bmp.bmHeight;

        // Allocate memory for heightmap data (1 byte per pixel for grayscale)
        // For color BMPs, we'll convert to grayscale.
        g_HeightmapData = (unsigned char*)malloc(g_HeightmapWidth * g_HeightmapHeight * sizeof(unsigned char));
        if (!g_HeightmapData) {
            fprintf(gpFile, "Failed to allocate memory for heightmap data.\n");
            DeleteObject(hBitmap);
            return;
        }

        // Get pointer to bitmap bits
        unsigned char* bmpBits = (unsigned char*)bmp.bmBits;
        if (!bmpBits) {
             fprintf(gpFile, "Failed to get bitmap bits.\n");
             free(g_HeightmapData);
             g_HeightmapData = NULL;
             DeleteObject(hBitmap);
             return;
        }


        // Copy and convert to grayscale if needed. BMPs are stored from bottom-left.
        for (int y = 0; y < g_HeightmapHeight; ++y) {
            for (int x = 0; x < g_HeightmapWidth; ++x) {
                // BMP scanlines are DWORD-aligned, so calculate stride
                int stride = ((bmp.bmWidth * bmp.bmBitsPixel + 31) / 32) * 4;

                unsigned char* pixel = bmpBits + ((g_HeightmapHeight - 1 - y) * stride) + (x * (bmp.bmBitsPixel / 8));

                unsigned char grayValue;
                if (bmp.bmBitsPixel == 8) { // Grayscale BMP
                    grayValue = *pixel;
                } else { // 24-bit or 32-bit BMP (BGR order)
                    grayValue = (unsigned char)(0.299 * pixel[2] + 0.587 * pixel[1] + 0.114 * pixel[0]);
                }
                g_HeightmapData[y * g_HeightmapWidth + x] = grayValue;
            }
        }
        fprintf(gpFile, "Heightmap loaded: Width = %d, Height = %d\n", g_HeightmapWidth, g_HeightmapHeight);

        DeleteObject(hBitmap);
    } else {
        fprintf(gpFile, "Failed to load heightmap BMP: %ls\n", filename);
    }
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
	gluPerspective(60.0f, 	// FOV-Y = field of view
					(GLfloat)width/ (GLfloat)height, 	// aspect ration
					0.1f,	// near
					1000.0f);	// far
	
}

// --- NEW FUNCTION: CalculateTerrainNormal ---
// Calculates the normal for a vertex at (x, z)
// You might need to adjust the 'scaleY' based on how much you scale your heightmap
// so the normal reflects the true slope.
// For simplification, this calculates a normal for a specific (x,z) based on its neighbors.
// A more robust solution would average normals from all surrounding triangles.
VECTOR3 CalculateTerrainNormal(int x, int z, float heightScale, int width, int height) {
    VECTOR3 normal;
    float hL = (x > 0) ? (g_HeightmapData[z * width + (x - 1)] / 255.0f * heightScale) : (g_HeightmapData[z * width + x] / 255.0f * heightScale);
    float hR = (x < width - 1) ? (g_HeightmapData[z * width + (x + 1)] / 255.0f * heightScale) : (g_HeightmapData[z * width + x] / 255.0f * heightScale);
    float hD = (z > 0) ? (g_HeightmapData[(z - 1) * width + x] / 255.0f * heightScale) : (g_HeightmapData[z * width + x] / 255.0f * heightScale);
    float hU = (z < height - 1) ? (g_HeightmapData[(z + 1) * width + x] / 255.0f * heightScale) : (g_HeightmapData[z * width + x] / 255.0f * heightScale);

    normal.x = hL - hR;
    normal.y = 2.0f; // This ensures the normal points generally upwards
    normal.z = hD - hU;

    // Normalize the vector
    float length = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    normal.x /= length;
    normal.y /= length;
    normal.z /= length;

    return normal;
}

// --- MODIFIED FUNCTION: DrawTerrain ---
void DrawTerrain() {
    if (!g_HeightmapData) return;

    // Bind terrain texture
    glBindTexture(GL_TEXTURE_2D, g_TerrainTexture);

    // Set a basic material color for the terrain, this will be multiplied by the texture color
    glColor3f(1.0f, 1.0f, 1.0f); // White color, so texture colors are not tinted

    // Adjust this scale based on your desired terrain "ruggedness"
    float heightScale = 20.0f; // Same as in LoadBMPHeightmap and CalculateTerrainNormal

    for (int z = 0; z < g_HeightmapHeight - 1; z++) {
        glBegin(GL_TRIANGLE_STRIP); // Start a new triangle strip for each row
        for (int x = 0; x < g_HeightmapWidth; x++) { // Iterate through all vertices in the current and next row
            // Vertex 1: Current row (z), current column (x)
            float h1 = g_HeightmapData[z * g_HeightmapWidth + x] / 255.0f * heightScale;
            VECTOR3 normal1 = CalculateTerrainNormal(x, z, heightScale, g_HeightmapWidth, g_HeightmapHeight);
            glNormal3f(normal1.x, normal1.y, normal1.z);
            glTexCoord2f((float)x / (g_HeightmapWidth - 1), (float)z / (g_HeightmapHeight - 1));
            glVertex3f(x, h1, z);

            // Vertex 2: Next row (z+1), current column (x)
            float h2 = g_HeightmapData[(z + 1) * g_HeightmapWidth + x] / 255.0f * heightScale;
            VECTOR3 normal2 = CalculateTerrainNormal(x, z + 1, heightScale, g_HeightmapWidth, g_HeightmapHeight);
            glNormal3f(normal2.x, normal2.y, normal2.z);
            glTexCoord2f((float)x / (g_HeightmapWidth - 1), (float)(z + 1) / (g_HeightmapHeight - 1));
            glVertex3f(x, h2, z + 1);
        }
        glEnd();
    }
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
	
	// --- Camera Control (WASD and Mouse combined) ---
    // First, translate the world by the inverse of the camera's position
    glTranslatef(-cameraPosX, -cameraPosY, -cameraPosZ);
    // Then, rotate the world by the inverse of the camera's orientation
    glRotatef(-cameraAngleY, 1.0f, 0.0f, 0.0f); // Invert pitch
    glRotatef(-cameraAngleX, 0.0f, 1.0f, 0.0f); // Invert yaw

    DrawTerrain();

    // swap the buffers
    SwapBuffers(ghdc);
}

void update(void)
{
	angleTriangle = angleTriangle + 0.2f;
	if(angleTriangle >= 360.0f)
	{
		angleTriangle -= 360.0f;
	}
}

void uninitialize(void)
{
    // function declarations
    

    // code
	
	if(texture_smiley)
	{
		glDeleteTextures(1, &texture_smiley);
		texture_smiley = 0;
	}
	
    // --- NEW: Free heightmap data ---
    if (g_HeightmapData) {
        free(g_HeightmapData);
        g_HeightmapData = NULL;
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
