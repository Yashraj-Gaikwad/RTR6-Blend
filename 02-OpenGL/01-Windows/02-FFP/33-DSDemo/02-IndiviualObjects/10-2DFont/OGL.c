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

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#define GL_CLAMP_TO_EDGE 0x812F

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

// Font data
unsigned char* font_buffer;
stbtt_bakedchar cdata[96]; // For ASCII 32-127
GLuint font_texture_id;
int font_atlas_width = 512;
int font_atlas_height = 512;
float font_size_pixels = 32.0f; // Font height in pixels

void init_font();
void render_text(float x, float y, const char* text);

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
	//glClearDepth(1.0f);			// 
	//glEnable(GL_DEPTH_TEST);	//
	//glDepthFunc(GL_LEQUAL);		// 
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);	// Nicest appreance for coorection
	
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	
	init_font();
	 
	// warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	
    return (0); 
}

void init_font() {
    FILE* font_file;
    long font_file_size;

    // Open font file (replace "path/to/your_font.ttf" with your actual font path)
    font_file = fopen("arial.ttf", "rb");
    if (!font_file) {
        fprintf(stderr, "Failed to open font file!\n");
        return;
    }

    fseek(font_file, 0, SEEK_END);
    font_file_size = ftell(font_file);
    fseek(font_file, 0, SEEK_SET);

    font_buffer = (unsigned char*)malloc(font_file_size);
    if (!font_buffer) {
        fprintf(stderr, "Failed to allocate font buffer!\n");
        fclose(font_file);
        return;
    }
    fread(font_buffer, 1, font_file_size, font_file);
    fclose(font_file);

    // Create a bitmap for the font atlas
    unsigned char* bitmap = (unsigned char*)calloc(font_atlas_width * font_atlas_height, sizeof(unsigned char));
    if (!bitmap) {
        fprintf(stderr, "Failed to allocate font atlas bitmap!\n");
        free(font_buffer);
        return;
    }

    // Bake the font characters into the bitmap
    // This bakes ASCII characters from 32 (' ') to 127 ('~')
    stbtt_BakeFontBitmap(font_buffer, 0, font_size_pixels, bitmap, font_atlas_width, font_atlas_height, 32, 96, cdata);

    // Generate OpenGL texture from the bitmap
    glGenTextures(1, &font_texture_id);
    glBindTexture(GL_TEXTURE_2D, font_texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, font_atlas_width, font_atlas_height, 0, GL_ALPHA, GL_UNSIGNED_BYTE, bitmap);

    // Set texture parameters for linear filtering (smoother look)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Prevent issues at texture edges
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    free(bitmap); // Bitmap data is now on the GPU
}

void render_text(float x, float y, const char* text) {
    // Enable 2D texture mapping
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, font_texture_id);

    // Enable blending for transparency (important for text)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Set color (optional, you can tint the text)
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f); // White text

    // Set up orthographic projection for 2D rendering
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
	
	// Get current window dimensions
    RECT rect;
    GetClientRect(hwnd, &rect);
    float window_width = (float)rect.right;
    float window_height = (float)rect.bottom;

    // Assuming your window is `width` x `height`
    glOrtho(0, window_width, window_height, 0, -1, 1); // Left, Right, Bottom, Top, Near, Far

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Iterate through characters
    while (*text) {
        if (*text >= 32 && *text < 128) { // Only handle ASCII characters for simplicity
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(cdata, font_atlas_width, font_atlas_height, *text - 32, &x, &y, &q, 1);

            glBegin(GL_QUADS);
                glTexCoord2f(q.s0, q.t0); glVertex2f(q.x0, q.y0);
                glTexCoord2f(q.s1, q.t0); glVertex2f(q.x1, q.y0);
                glTexCoord2f(q.s1, q.t1); glVertex2f(q.x1, q.y1);
                glTexCoord2f(q.s0, q.t1); glVertex2f(q.x0, q.y1);
            glEnd();
        }
        text++;
    }

    // Restore original matrix modes
    glPopMatrix(); // Pop ModelView matrix
    glMatrixMode(GL_PROJECTION);
    glPopMatrix(); // Pop Projection matrix

    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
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
	
	// Do orthographic Projection
	// when users resizes window to maintain aspect ratio
	if(width <= height)
	{
		glOrtho(-100.0f, 	// left
				100.0f, 	// right
				(-100.0f * ((GLfloat)height/(GLfloat)width)),	// bottom
				(100.0f * ((GLfloat)height/(GLfloat)width)),	// top
				-100.0f,	// far
				100.0f);	// near
	}
	
	// width >= height
	else
	{
		glOrtho((-100.0f * ((GLfloat)width/(GLfloat)height)), 	// left
				(100.0f * ((GLfloat)width/(GLfloat)height)), 	// right
				-100.0f,	// bottom
				100.0f,	// top
				-100.0f,	// far
				100.0f);	// near
	}
	
	glMatrixMode(GL_MODELVIEW);  // Switch back to the modelview matrix
    glLoadIdentity();            // Reset the modelview matrix
	
}

void display(void)
{
	float get_text_width(const char* text);
	
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT);
	
	// Get current window dimensions
    RECT rect;
    GetClientRect(hwnd, &rect);
    float window_width = (float)rect.right;
    float window_height = (float)rect.bottom;

    // --- Title Text ---
    const char* title_line1 = "ASTROMEDICOMP";
    const char* title_line2 = "Presents";
    const char* title_line3 = "Chandoma Chandoma Bhaglas Ka";
    const char* title_line4 = "By Blend Group";

    // Calculate text widths
    float width1 = get_text_width(title_line1);
    float width2 = get_text_width(title_line2);
    float width3 = get_text_width(title_line3);
    float width4 = get_text_width(title_line4);

    // Calculate base Y position to center the block of text vertically
    // Approx height of each line is font_size_pixels.
    // Total height of the text block = (number_of_lines * font_size_pixels)
    // Add some spacing between lines for better look
    float line_spacing = font_size_pixels * 0.2f; // Example: 20% of font size
    float total_text_height = (font_size_pixels * 4) + (line_spacing * 3); // 4 lines, 3 spaces

    float start_y = (window_height / 2.0f) - (total_text_height / 2.0f);

    // Render each line, calculating its centered X position
    render_text((window_width / 2.0f) - (width1 / 2.0f), start_y, title_line1);
    start_y += font_size_pixels + line_spacing;

    render_text((window_width / 2.0f) - (width2 / 2.0f), start_y, title_line2);
    start_y += font_size_pixels + line_spacing;

    render_text((window_width / 2.0f) - (width3 / 2.0f), start_y, title_line3);
    start_y += font_size_pixels + line_spacing;

    render_text((window_width / 2.0f) - (width4 / 2.0f), start_y, title_line4);

    // --- Original Text (Optional, if you still want these) ---
    // You might remove these if you want only the movie title.
    // render_text(10, 50, "Hello, OpenGL FFP!");
    // render_text(10, 100, "Using stb_truetype.h");
    // render_text(10, 150, "C Language");
	
    // swap the buffers
    SwapBuffers(ghdc);
}

// Add this helper function somewhere accessible, e.g., above display()
float get_text_width(const char* text) {
    float x_pos = 0;
    float y_pos = 0; // Not used for width, but GetBakedQuad requires it

    const char* p = text;
    while (*p) {
        if (*p >= 32 && *p < 128) {
            stbtt_aligned_quad q;
            // The last '1' is gl_compatible_quads, but we don't care about y here
            // Just use the x advance
            stbtt_GetBakedQuad(cdata, font_atlas_width, font_atlas_height, *p - 32, &x_pos, &y_pos, &q, 1);
        }
        p++;
    }
    return x_pos; // x_pos now holds the total width
}

void update(void)
{
	
}

void uninitialize(void)
{
    // function declarations
    

    // code
	if (font_buffer) {
        free(font_buffer);
        font_buffer = NULL;
    }
    if (font_texture_id) {
        glDeleteTextures(1, &font_texture_id);
        font_texture_id = 0;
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
