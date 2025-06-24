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

// Light source position (in world coordinates)
// You would ideally project this to screen coordinates for accurate ray origin
// For simplicity in FFP, we'll assume it's somewhat fixed relative to the camera
// or calculate its screen position for ray fan origin.
float light_x = 0.0f;
float light_y = 5.0f;
float light_z = -10.0f;

// Camera position (for a simple view)
float cam_x = 0.0f;
float cam_y = 2.0f;
float cam_z = 10.0f;

// Number of "rays" to draw
#define NUM_RAYS 15
// Length of each ray segment
#define RAY_LENGTH 20.0f
// Angle spread for the rays (in degrees)
#define RAY_SPREAD_ANGLE 45.0f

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
	// Simple camera movement for testing
    float move_speed = 0.5f;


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
			
		case 'w': cam_z -= move_speed; break;
        case 's': cam_z += move_speed; break;
        case 'a': cam_x -= move_speed; break;
        case 'd': cam_x += move_speed; break;
        case 'q': cam_y -= move_speed; break;
        case 'e': cam_y += move_speed; break;
        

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
	void drawGodRays();
	void drawScene();
	void drawCustomCube(float size);
	
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);
	
	// Set it to identity matrix
	glLoadIdentity();
	
	// Set camera
    gluLookAt(cam_x, cam_y, cam_z,
              light_x, light_y, light_z, // Look towards the light source for better effect
              0.0f, 1.0f, 0.0f);

	// Render the main scene
    drawScene();

    // Render the "god rays"
    drawGodRays();
	
    // swap the buffers
    SwapBuffers(ghdc);
}

void drawScene() {
    // Draw a simple ground plane
    glColor3f(0.5f, 0.5f, 0.5f);
    glBegin(GL_QUADS);
        glVertex3f(-10.0f, 0.0f, -10.0f);
        glVertex3f(10.0f, 0.0f, -10.0f);
        glVertex3f(10.0f, 0.0f, 10.0f);
        glVertex3f(-10.0f, 0.0f, 10.0f);
    glEnd();

    // Draw a simple obstacle (e.g., a cube)
    glColor3f(0.8f, 0.2f, 0.2f);
    glPushMatrix();
    glTranslatef(0.0f, 5.0f, -7.0f);
	
    drawCustomCube(2.0f);
    
	
	glPopMatrix();
}

// Function to draw a cube using GL_QUADS
// size: the length of one side of the cube
void drawCustomCube(float size) {
    float s = size / 2.0f; // Half-size for easy vertex calculation around origin

    glBegin(GL_QUADS);
    // Front face
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-s, -s, s);
    glVertex3f( s, -s, s);
    glVertex3f( s,  s, s);
    glVertex3f(-s,  s, s);

    // Back face
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(-s, -s, -s);
    glVertex3f(-s,  s, -s);
    glVertex3f( s,  s, -s);
    glVertex3f( s, -s, -s);

    // Top face
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-s, s, -s);
    glVertex3f(-s, s,  s);
    glVertex3f( s, s,  s);
    glVertex3f( s, s, -s);

    // Bottom face
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-s, -s, -s);
    glVertex3f( s, -s, -s);
    glVertex3f( s, -s,  s);
    glVertex3f(-s, -s,  s);

    // Right face
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f( s, -s, -s);
    glVertex3f( s,  s, -s);
    glVertex3f( s,  s,  s);
    glVertex3f( s, -s,  s);

    // Left face
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-s, -s, -s);
    glVertex3f(-s, -s,  s);
    glVertex3f(-s,  s,  s);
    glVertex3f(-s,  s, -s);
    glEnd();
}

void drawGodRays() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT); // Save current GL state

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for light rays

    // Disable depth writing for the rays, so they don't block the scene behind them
    glDepthMask(GL_FALSE);

    // Color of the god rays (e.g., yellowish-white)
    float ray_r = 1.0f;
    float ray_g = 0.9f;
    float ray_b = 0.7f;

    // Calculate direction vectors for rays
    for (int i = 0; i < NUM_RAYS; ++i) {
        float angle = -RAY_SPREAD_ANGLE / 2.0f + (float)i / (NUM_RAYS - 1) * RAY_SPREAD_ANGLE;
        angle = angle * M_PI / 180.0f; // Convert to radians

        // Create a simple rotation matrix for the rays around the light source
        // This is a very simplified 2D-like fan. For true 3D, you'd need more complex
        // vector math based on camera direction.
        float dir_x = sin(angle);
        float dir_z = cos(angle);

        // Define the ray quad's width
        float ray_width = 0.5f;

        glBegin(GL_QUADS);
        for (int j = 0; j < 5; ++j) { // Draw multiple segments per ray for fading
            float current_length = (float)j / 5.0f * RAY_LENGTH;
            float next_length = ((float)j + 1) / 5.0f * RAY_LENGTH;
            float alpha = 0.1f * (1.0f - (float)j / 5.0f); // Fade out alpha

            // Starting point of current segment
            float x1_start = light_x + dir_x * current_length;
            float z1_start = light_z + dir_z * current_length;
            float x2_start = light_x + dir_x * current_length + dir_z * ray_width; // Perpendicular offset
            float z2_start = light_z + dir_z * current_length - dir_x * ray_width; // Perpendicular offset

            // End point of current segment
            float x1_end = light_x + dir_x * next_length;
            float z1_end = light_z + dir_z * next_length;
            float x2_end = light_x + dir_x * next_length + dir_z * ray_width;
            float z2_end = light_z + dir_z * next_length - dir_x * ray_width;
            
            // For a "fan" effect, the inner edge of the quads always points towards the light source
            // This is still highly simplified.
            
            // Color for current segment
            glColor4f(ray_r, ray_g, ray_b, alpha);

            glVertex3f(light_x, light_y, light_z); // Origin of ray
            glVertex3f(x1_end, light_y + (current_length + next_length) / 2.0f * 0.1f, z1_end); // End of ray segment, slightly lifted
            
            // This is where it gets tricky for the "width" of the rays.
            // For a basic fan, we just create two vertices for the "outer" edge
            // and the two inner vertices are the light source itself.
            // This will draw triangles effectively, fanning out from the light.
            
            // To make proper quads for wider rays that fade out:
            glColor4f(ray_r, ray_g, ray_b, alpha); glVertex3f(light_x, light_y, light_z); // Point 1 (light source)
            glColor4f(ray_r, ray_g, ray_b, alpha); glVertex3f(light_x + dir_z * ray_width, light_y, light_z - dir_x * ray_width); // Point 2 (offset from light source)
            glColor4f(ray_r, ray_g, ray_b, alpha * 0.5); glVertex3f(x1_end + dir_z * ray_width, light_y + current_length*0.1, z1_end - dir_x * ray_width); // Point 3 (offset at end of segment)
            glColor4f(ray_r, ray_g, ray_b, alpha * 0.5); glVertex3f(x1_end, light_y + current_length*0.1, z1_end); // Point 4 (at end of segment)
        }
        glEnd();
    }

    glDepthMask(GL_TRUE); // Re-enable depth writing
    glPopAttrib(); // Restore saved GL state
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
