/*
Dynamic BHARAT:
-All Letters created using OpenGL Primitives and should be
in Upper Case.
-All letters will be in Grey Color at start.
-Letters will have translation as below from outside of the
screen to its original placement.
B: Left to Right movement to center.
H: Left Top corner to center.
A: Left Bottom corner to center.
R: Right Top corner to center.
A: Right Bottom corner to center.
T: Right to Left movement to center.

-Once all letters have settled at their place three planes will
come from left side of screen with animation as below:
1. Middle plane will come from the Left and towards the
Right end and follow the Horizontal line in the middle of
Letters.

2. Top plane will come from the Top Left corner of the
screen in a Curve movement , and will merge with the
Middle plane and follow the Horizontal Path in Middle of
BHARAT.

3. Bottom plane will come from the Bottom Left corner of
the screen in Curve movement, will merge with the Middle
plane and follow the Horizontal path.

4. After flying over the letter ‘T’
, Top and bottom plane will
follow the Curve movement towards Right Top and Right
Bottom Respectively

5. Once the planes pass over each letter, a Tricolor quad will
Fade In in Middle of the Letter using Blending.
Rules for Plane:
-All 3 planes must be of the same Shape drawn using
primitives and will have Bluish,Grey etc. metallic colors like
fighter planes.
-Planes will have a small IAF Insignia/Logo of circular
shape. (Concentric circle of Orange,White,Green Color)
-The Tail of planes will show Flame of Orange,White,Green
for Top,Middle,Bottom planes respectively

*/

// Perspective
#define UNICODE

#define _USE_MATH_DEFINES

// Std Header Files
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <mmsystem.h>
#include <math.h>

// OpenGL Header Files
#include <gl/GL.h>
#include <gl/GLU.h>

// Custom Header Files
#include "OGL.h"

// OpenGL related libraries
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#pragma comment(lib, "winmm.lib")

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

// BHARAT animation variables
GLfloat animateB = -9.0f; // left

// left top
GLfloat animateH_X = -12.0f;
GLfloat animateH_Y = 9.0f;

// left bottom
GLfloat animateA_X_1 = -17.0f;
GLfloat animateA_Y_1 = -17.5f;

// right top
GLfloat animateR_X = 20.0f;
GLfloat animateR_Y = 19.0f;

// right bottom
GLfloat animateA_X_2 = 26.0f;
GLfloat animateA_Y_2 = -25.0f;

// right
GLfloat animateT = 30.0f;

GLfloat animatePlane1 = -25.5f; // white
GLfloat animatePlane2 = -16.0f; // orange
GLfloat animatePlane3 = -16.1f; // green

GLfloat blendB = 0.0f; // Start at 0 (invisible), animate to 1 (fully visible)
GLfloat blendH = 0.0f;
GLfloat blendA1 = 0.0f;
GLfloat blendR = 0.0f;
GLfloat blendA2 = 0.0f;
GLfloat blendT = 0.0f;

// PLane 2 Points Top Orange
GLfloat plane2_P0[2] = {-8.0f, 6.0f};  // Start point (off-screen left)
GLfloat plane2_P1[2] = {-4.0f, 0.5f}; // Control point 1 (pulls up)
GLfloat plane2_P2[2] = {4.0f, 0.5f}; // Control point 2 (pulls up)
GLfloat plane2_P3[2] = {8.0f, 6.0f}; // End point (off-screen right)

GLfloat plane2_C1[2] = {-6.0f, 4.0f}; // Example control
GLfloat plane2_C2[2] = {6.0f, 4.0f}; // Example control
	
// PLane 3 Points Bottom Green
GLfloat plane3_P0[2] = {-8.0f, -6.0f};  // Start point (off-screen left)
GLfloat plane3_P1[2] = {-4.0f, -1.0f}; // Control point 1 (pulls up)
GLfloat plane3_P2[2] = {4.0f, -1.0f}; // Control point 2 (pulls up)
GLfloat plane3_P3[2] = {8.0f, -6.0f}; // End point (off-screen right)

GLfloat plane3_C1[2] = {-6.0f, -4.0f}; // Example control
GLfloat plane3_C2[2] = {6.0f, -4.0f}; // Example control

float UpperJetRotation = 0.0f;
float UpperJetRotation2 = 0.0f;

float lowerJetRotation = 0.0f;
float lowerJetRotation2 = 0.0f;

float JetPercent = 0.0f;
float JetMiddlePercent = 0.0f;
float JetPercentY = 0.0f;

double theta = -180.0f;
double theta2 = -90.0f;
double theta3 = 180.0f;
double theta4 = -90.0f;

BOOL planeAnimation = TRUE;

void drawBezierCurve(GLfloat P0[2], GLfloat P1[2], GLfloat P2[2], GLfloat P3[2], int segments);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int iCmdShow)
{
	// local funtions
	int initialize(void);
	void display(void);
	void uninitialize(void);
	void toggleFullscreen(void);
	void update(void);
	void resize(int, int);
	void drawFighterPlane1();
	void drawFighterPlane2();
	void drawFighterPlane3();
	void FighterJetUpper();
	void FighterJetLower();
	void FightMiddle();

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
	wndclass.cbSize = sizeof(WNDCLASSEXW);				 //  Use WNDCLASSEXW
	wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC; // own device context for opengl
	wndclass.lpfnWndProc = WndProc;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.hInstance = hInstance;
	wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(MY_ICON)); //  Large icon
	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wndclass.lpszMenuName = NULL;
	wndclass.lpszClassName = szAppName;
	wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(MY_ICON)); //  Small icon (for title bar)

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

		//PlaySound(TEXT("Song.wav"), NULL, SND_ASYNC);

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

		case VK_RIGHT:
			update();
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
	pfd.cDepthBits = 32; // 24 in mobile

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
	glShadeModel(GL_SMOOTH);						   // Smooth rendering
	glClearDepth(1.0f);								   //
	glEnable(GL_DEPTH_TEST);						   //
	glDepthFunc(GL_LEQUAL);							   //
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // Nicest appreance for coorection
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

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
	gluPerspective(45.0f,							 // FOV-Y = field of view
				   (GLfloat)width / (GLfloat)height, // aspect ration
				   0.1f,							 // near
				   100.0f);							 // far
}

void display(void)
{
	// function declarations
	void drawColoredB();
	void drawColoredH();
	void drawColoredA1();
	void drawColoredR();
	void drawColoredA2();
	void drawColoredT();

	void drawGrayB();
	void drawGrayH();
	void drawGrayA1();
	void drawGrayR();
	void drawGrayA2();
	void drawGrayT();

	void drawFilledCircle(float cx, float cy, float cz, float r, float R, float G, float B);
	void drawIAFInsignia(float cx, float cy, float cz, float radius);

	// Clear opengl buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// Set Matrix to Model View Mode
	// view and model transformation
	// model view duality
	glMatrixMode(GL_MODELVIEW);

	// glColor3f(1.0f, 0.6f, 0.2f);	// Orange
	// glColor3f(1.0f, 1.0f, 1.0f);	// White
	// glColor3f(0.07f, 0.53f, 0.03f);	// Green

	// All letters will be in Grey Color at start.
	// glColor3f(0.75f, 0.75f, 0.75f);

	// drawBezierCurve(plane2_P0, plane2_P1, plane2_P2, plane2_P3, 100);  // 100 segments = smoother curve

	drawGrayB();
	drawGrayH();
	drawGrayA1();
	drawGrayR();
	drawGrayA2();
	drawGrayT();

	if (animatePlane1 >= -3.0f)
	{
		drawColoredB(); // B appears later
	}

	if (animatePlane1 >= -2.5f)
	{
		drawColoredH(); // H appears next
	}

	if (animatePlane1 >= -1.5f)
	{
		drawColoredA1(); // First A
	}

	if (animatePlane1 >= 1.0f)
	{
		drawColoredR(); // R
	}

	if (animatePlane1 >= 1.5f)
	{
		drawColoredA2(); // Second A
	}

	if (animatePlane1 >= 3.0f)
	{
		drawColoredT(); // T appears last
	}

	drawFighterPlane1();
	//drawFighterPlane2();
	//drawFighterPlane3();

	glPushMatrix();
	glTranslatef(-3.0f, -4.8f, 0.0f);
	FighterJetLower();
	glPopMatrix();

	glPushMatrix();
	glTranslatef(-3.0f, 4.8f, 0.0f);
	FighterJetUpper();
	glPopMatrix();

	glPushMatrix();
	glTranslatef(-3.0f, 0.0f, 0.0f);
	FightMiddle();
	glPopMatrix();


	// drawBezierCurve(plane2_P0, plane2_P1, plane2_P2, plane2_P3, 100);  // 100 segments = smoother curve

	// swap the buffers
	SwapBuffers(ghdc);
}

void drawGrayB()
{
	// Draw B
	// B: Left to Right movement to center. = only x axis
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-3.5f, -0.5f, -8.0f);

	glTranslatef(animateB, -0.5f, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-3.5f, -0.5f, -8.0f);

	glTranslatef(animateB, -0.5f, -8.0f);

	glScalef(0.5f, 0.8f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-3.5f, -1.4f, -8.0f);

	glTranslatef(animateB, -1.4f, -8.0f);
	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-2.7f, -0.67f, -8.0f);

	glTranslatef(animateB + 0.8f, -0.67f, -8.0f);

	glScalef(0.5f, 1.7f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 right
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-2.7f, -1.37f, -8.0f);

	glTranslatef(animateB + 0.8f, -1.37f, -8.0f);

	glScalef(0.5f, 1.45f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-3.2f, 0.5f, -8.0f);
	glTranslatef(animateB + 0.3f, 0.5f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-3.2f, -0.4f, -8.0f);
	glTranslatef(animateB + 0.3f, -0.4f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - bottom
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-3.2f, -1.2f, -8.0f);
	glTranslatef(animateB + 0.3f, -1.2f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();
}

void drawGrayH()
{
	// Draw H
	// H: Left Top corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-2.2f, -0.7f, -8.0f);

	glTranslatef(animateH_X, animateH_Y, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-2.2f, -0.7f, -8.0f);

	glTranslatef(animateH_X, animateH_Y, -8.0f);

	glScalef(0.5f, 1.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-2.2f, -1.8f, -8.0f);

	glTranslatef(animateH_X, animateH_Y - 1.1f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-1.4f, -0.7f, -8.0f);

	glTranslatef(animateH_X + 0.8f, animateH_Y, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-1.4f, -0.7f, -8.0f);

	glTranslatef(animateH_X + 0.8f, animateH_Y, -8.0f);

	glScalef(0.5f, 1.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-1.4f, -1.8f, -8.0f);

	glTranslatef(animateH_X + 0.8f, animateH_Y - 1.1f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-1.8f, -0.4f, -8.0f);
	glTranslatef(animateH_X + 0.4f, animateH_Y + 0.3f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();
}

void drawGrayA1()
{
	// Draw A1
	// A: Left Bottom corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.0f, -0.67f, -8.0f);

	glTranslatef(animateA_X_1, animateA_Y_1, -8.0f);

	glScalef(0.5f, 1.7f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.0f, -0.7f, -8.0f);

	glTranslatef(animateA_X_1, animateA_Y_1 - 0.03, -8.0f);

	glScalef(0.5f, 0.9f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.0f, -1.8f, -8.0f);

	glTranslatef(animateA_X_1, animateA_Y_1 - 1.14, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-0.8f, -0.5f, -8.0f);

	glTranslatef(animateA_X_1 - 0.8f, animateA_Y_1 + 0.16, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-0.8f, -0.7f, -8.0f);

	glTranslatef(animateA_X_1 - 0.8f, animateA_Y_1 + 0.07, -8.0f);

	glScalef(0.5f, 1.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-0.8f, -1.8f, -8.0f);

	glTranslatef(animateA_X_1 - 0.8f, animateA_Y_1 - 1.13, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-0.4f, -0.4f, -8.0f);
	glTranslatef(animateA_X_1 - 0.4f, animateA_Y_1 + 0.27f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-0.4f, 0.5f, -8.0f);
	glTranslatef(animateA_X_1 - 0.4f, animateA_Y_1 + 1.17f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();
}

void drawGrayR()
{
	// Draw R
	// R: Right Top corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.5f, -0.5f, -8.0f);

	glTranslatef(animateR_X, animateR_Y, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.5f, -0.7f, -8.0f);

	glTranslatef(animateR_X, animateR_Y - 0.2f, -8.0f);

	glScalef(0.5f, 1.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.5f, -1.8f, -8.0f);

	glTranslatef(animateR_X, animateR_Y - 1.3f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(1.0f, -0.49f, -8.0f);

	glTranslatef(animateR_X + 0.38f, animateR_Y + 0.04f, -8.0f);

	glScalef(2.0f, 0.60f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(0.74f, 0.5f, -8.0f);

	glTranslatef(animateR_X + 0.34f, animateR_Y + 1.00f, -8.0f);

	glScalef(1.2f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(1.18f, -0.66f, -8.0f);

	glTranslatef(animateR_X + 0.68f, animateR_Y - 0.16f, -8.0f);

	glScalef(0.5f, 1.69f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// R \
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.8f, -1.72f, -8.0f);

	glTranslatef(animateR_X + 0.29f, animateR_Y - 1.16f, -8.0f);

	glScalef(0.5f, 1.8f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.0f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.4f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(0.5f, 0.37f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(0.9f, 0.37f, 0.0f); // right bottom

	glEnd();
}

void drawGrayA2()
{
	// Draw A2
	// A: Right Bottom corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(1.7f, -0.67f, -8.0f);

	glTranslatef(animateA_X_2, animateA_Y_2 + 0.03f, -8.0f);

	glScalef(0.5f, 1.7f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(1.7f, -0.7f, -8.0f);

	glTranslatef(animateA_X_2, animateA_Y_2, -8.0f);

	glScalef(0.5f, 0.9f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(1.7f, -1.8f, -8.0f);

	glTranslatef(animateA_X_2, animateA_Y_2 - 1.1f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(2.5f, -0.5f, -8.0f);

	glTranslatef(animateA_X_2 + 0.8f, animateA_Y_2 + 0.2f, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(2.5f, -0.7f, -8.0f);

	glTranslatef(animateA_X_2 + 0.8f, animateA_Y_2, -8.0f);

	glScalef(0.5f, 1.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(2.5f, -1.8f, -8.0f);

	glTranslatef(animateA_X_2 + 0.8f, animateA_Y_2 - 1.1f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(2.0f, -0.4f, -8.0f);

	glTranslatef(animateA_X_2 + 0.5f, animateA_Y_2 + 0.3f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(2.1f, 0.5f, -8.0f);

	glTranslatef(animateA_X_2 + 0.4f, animateA_Y_2 + 1.2f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();
}

void drawGrayT()
{
	// Draw T
	// T: Right to Left movement to center =  only X
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(3.5f, -0.5f, -8.0f);

	glTranslatef(animateT, -0.5f, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(3.5f, -0.7f, -8.0f);

	glTranslatef(animateT, -0.7f, -8.0f);

	glScalef(0.5f, 1.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(3.5f, -1.8f, -8.0f);

	glTranslatef(animateT, -1.8f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(3.5f, 0.5f, -8.0f);

	glTranslatef(animateT, 0.5f, -8.0f);

	glScalef(2.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.8f, 0.0f); // right top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top

	glColor3f(0.5f, 0.5f, 0.5f);   // light gray
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom

	glColor3f(0.5f, 0.5f, 0.5f);  // light gray
	glVertex3f(0.2f, 0.4f, 0.0f); // right bottom

	glEnd();
}

void drawColoredB()
{
	// Draw B
	// B: Left to Right movement to center. = only x axis
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-3.5f, -0.5f, -8.0f);

	glTranslatef(animateB, -0.38f, -8.0f);

	glScalef(0.5f, 1.35f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-3.5f, -0.5f, -8.0f);

	glTranslatef(animateB, -0.16f, -8.0f);

	glScalef(0.5f, 0.4f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-3.5f, -1.4f, -8.0f);

	glTranslatef(animateB, -1.4f, -8.0f);
	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			// right bottom

	glEnd();

	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-2.7f, -0.67f, -8.0f);

	glTranslatef(animateB + 0.8f, -0.67f, -8.0f);

	glScalef(0.5f, 1.7f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 2 right
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(-2.7f, -1.37f, -8.0f);

	glTranslatef(animateB + 0.8f, -1.37f, -8.0f);

	glScalef(0.5f, 1.45f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			// right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-3.2f, 0.5f, -8.0f);
	glTranslatef(animateB + 0.3f, 0.5f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-3.2f, -0.4f, -8.0f);
	glTranslatef(animateB + 0.3f, -0.4f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw - bottom
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(-3.2f, -1.2f, -8.0f);
	glTranslatef(animateB + 0.3f, -1.2f, -8.0f);

	glScalef(2.0f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(0.2f, 0.8f, 0.0f);			// right top

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(-0.2f, 0.8f, 0.0f);			// left top

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			// right bottom

	glEnd();
}

void drawColoredH()
{
	// Draw H
	// H: Left Top corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-2.2f, -0.7f, -8.0f);

	// glTranslatef(animateH_X, animateH_Y, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendH); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendH); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-2.2f, -0.5f, -8.0f);

	// glTranslatef(animateH_X, animateH_Y, -8.0f);

	glScalef(0.5f, 0.75f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-2.2f, -1.8f, -8.0f);

	// glTranslatef(animateH_X, animateH_Y - 1.1f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			// right bottom

	glEnd();

	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-1.4f, -0.7f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendH); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendH); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-1.4f, -0.5f, -8.0f);

	glScalef(0.5f, 0.75f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-1.4f, -1.8f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			// right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	glTranslatef(-1.8f, -0.4f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();
}

void drawColoredA1()
{
	// Draw A1
	// A: Left Bottom corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(0.0f, -0.73f, -8.0f);

	glScalef(0.5f, 1.8f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(0.0f, -0.43f, -8.0f);

	glScalef(0.5f, 0.55f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(0.0f, -1.86f, -8.0f);

	glScalef(0.5f, 2.1f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			 // left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			 // right bottom

	glEnd();

	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-0.8f, -0.67f, -8.0f);

	glScalef(0.5f, 1.7f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-0.8f, -0.41f, -8.0f);

	glScalef(0.5f, 0.52f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(-0.8f, -1.8f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			 // left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			 // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	glTranslatef(-0.4f, -0.4f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	glTranslatef(-0.4f, 0.5f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();
}

void drawColoredR()
{
	// Draw R
	// R: Right Top corner to center. = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(0.5f, -0.5f, -8.0f);

	// glTranslatef(animateR_X, animateR_Y, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(0.5f, -0.5f, -8.0f);

	// glTranslatef(animateR_X, animateR_Y - 0.2f, -8.0f);

	glScalef(0.5f, 0.75f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(0.5f, -1.8f, -8.0f);

	// glTranslatef(animateR_X, animateR_Y - 1.3f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			// right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(1.0f, -0.49f, -8.0f);

	glTranslatef(animateR_X + 0.44f, animateR_Y + 0.04f, -8.0f);

	glScalef(1.7f, 0.60f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	// glTranslatef(0.74f, 0.5f, -8.0f);

	glTranslatef(animateR_X + 0.34f, animateR_Y + 1.00f, -8.0f);

	glScalef(1.2f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 1 right
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(1.18f, -0.66f, -8.0f);

	glTranslatef(animateR_X + 0.68f, animateR_Y - 0.16f, -8.0f);

	glScalef(0.5f, 1.69f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// R \
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	// glTranslatef(0.8f, -1.72f, -8.0f);

	glTranslatef(animateR_X + 0.29f, animateR_Y - 1.16f, -8.0f);

	glScalef(0.5f, 1.8f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.0f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
	glVertex3f(-0.4f, 0.8f, 0.0f);		 // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
	glVertex3f(0.5f, 0.37f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
	glVertex3f(0.9f, 0.37f, 0.0f);			// right bottom

	glEnd();
}

void drawColoredA2()
{
	// Draw A2
	// A: Right Bottom corner to center = both X and Y
	// Draw | left
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(1.7f, -0.67f, -8.0f);

	glScalef(0.5f, 1.7f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(1.7f, -0.41f, -8.0f);

	glScalef(0.5f, 0.52f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(1.7f, -1.8f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			 // left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			 // right bottom

	glEnd();

	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(2.5f, -0.5f, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(2.5f, -0.5f, -8.0f);

	glScalef(0.5f, 0.75f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(2.5f, -1.8f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			 // left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			 // right bottom

	glEnd();

	// Draw - middle
	// Set it to identity matrix
	glLoadIdentity();

	glTranslatef(2.1f, -0.4f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	glTranslatef(2.1f, 0.5f, -8.0f);

	glScalef(1.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		  // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		  // left top

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);		  // left bottom

	glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
	glVertex3f(0.2f, 0.4f, 0.0f);		  // right bottom

	glEnd();
}

void drawColoredT()
{
	// Draw T
	// T: Right to Left movement to center =  only X
	// Draw | right
	// Draw | 1 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(3.5f, -0.5f, -8.0f);

	glScalef(0.5f, 1.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 2 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(3.5f, -0.5f, -8.0f);

	glScalef(0.5f, 0.75f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();

	// Draw | 3 left
	// Set it to identity matrix
	glLoadIdentity();

	// Translate Triangle backwards by z
	glTranslatef(3.5f, -1.8f, -8.0f);

	glScalef(0.5f, 2.0f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(0.07f, 0.53f, 0.03f, blendT); // Green
	glVertex3f(-0.2f, 0.4f, 0.0f);			// left bottom

	glColor4f(0.07f, 0.53f, 0.03f, blendT); // Green
	glVertex3f(0.2f, 0.4f, 0.0f);			// right bottom

	glEnd();

	// Draw - top
	// Set it to identity matrix
	glLoadIdentity();

	glTranslatef(3.5f, 0.5f, -8.0f);

	glScalef(2.5f, 0.5f, 1.0f);

	glBegin(GL_QUADS);

	glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
	glVertex3f(0.2f, 0.8f, 0.0f);		 // right top

	glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
	glVertex3f(-0.2f, 0.8f, 0.0f);		 // left top

	glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
	glVertex3f(-0.2f, 0.4f, 0.0f);		 // left bottom

	glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
	glVertex3f(0.2f, 0.4f, 0.0f);		 // right bottom

	glEnd();
}

void drawBezierCurve(GLfloat P0[2], GLfloat P1[2], GLfloat P2[2], GLfloat P3[2], int segments)
{
	glColor3f(1.0f, 1.0f, 0.0f); // Yellow color for the curve
	glLineWidth(2.0f);
	glBegin(GL_LINE_STRIP);

	for (int i = 0; i <= segments; ++i)
	{
		float t = (float)i / segments;
		float u = 1.0f - t;
		float tt = t * t;
		float uu = u * u;
		float uuu = uu * u;
		float ttt = tt * t;

		float x = uuu * P0[0] + 3 * uu * t * P1[0] + 3 * u * tt * P2[0] + ttt * P3[0];
		float y = uuu * P0[1] + 3 * uu * t * P1[1] + 3 * u * tt * P2[1] + ttt * P3[1];

		glVertex3f(x, y, -8.0f);
	}

	glEnd();
}

// orange
void drawFighterPlane2()
{

	float t = animatePlane2 / 25.0f;
	if (t < 0) t = 0;
	if (t > 1) t = 1;

	float plane_x, plane_y, dx, dy;
	float angle_rad, angle_deg;

	// Define split points for three segments
	const float t1 = 0.3f; // End of first curve
	const float t2 = 0.7f; // End of straight line segment

	if (t < t1)
	{
		float u = t / t1;
		float one_minus_u = (1 - u);

		// Position (quadratic Bézier)
		plane_x = one_minus_u * one_minus_u * plane2_P0[0] +
				2 * one_minus_u * u * plane2_C1[0] +
				u * u * plane2_P1[0];

		plane_y = one_minus_u * one_minus_u * plane2_P0[1] +
				2 * one_minus_u * u * plane2_C1[1] +
				u * u * plane2_P1[1];

		// Derivative for angle
		dx = 2 * (one_minus_u) * (plane2_C1[0] - plane2_P0[0]) +
			2 * u * (plane2_P1[0] - plane2_C1[0]);
		dy = 2 * (one_minus_u) * (plane2_C1[1] - plane2_P0[1]) +
			2 * u * (plane2_P1[1] - plane2_C1[1]);
	}

	else if (t < t2)
	{
		float u = (t - t1) / (t2 - t1);

		// Position linear interpolation
		plane_x = plane2_P1[0] + u * (plane2_P2[0] - plane2_P1[0]);
		plane_y = plane2_P1[1] + u * (plane2_P2[1] - plane2_P1[1]);

		// Direction vector (constant along line)
		dx = plane2_P2[0] - plane2_P1[0];
		dy = plane2_P2[1] - plane2_P1[1];
	}
	else
	{
		float u = (t - t2) / (1 - t2);
		float one_minus_u = (1 - u);

		// Position (quadratic Bézier)
		plane_x = one_minus_u * one_minus_u * plane2_P2[0] +
				2 * one_minus_u * u * plane2_C2[0] +
				u * u * plane2_P3[0];

		plane_y = one_minus_u * one_minus_u * plane2_P2[1] +
				2 * one_minus_u * u * plane2_C2[1] +
				u * u * plane2_P3[1];

		// Derivative for angle
		dx = 2 * (one_minus_u) * (plane2_C2[0] - plane2_P2[0]) +
			2 * u * (plane2_P3[0] - plane2_C2[0]);
		dy = 2 * (one_minus_u) * (plane2_C2[1] - plane2_P2[1]) +
			2 * u * (plane2_P3[1] - plane2_C2[1]);
	}

	angle_rad = atan2(dy, dx);
	angle_deg = angle_rad * (180.0f / M_PI);

	// Use plane_x, plane_y, angle_deg to place and rotate plane parts
	// ... (rest of your draw code)

	// glColor3f(1.0f, 0.6f, 0.2f);	// Orange

	// Body
	glLoadIdentity();

	// glTranslatef(0.0f, -0.4f, -8.0f);
	// glTranslatef(animatePlane2, 0.6f, -8.0f);

	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	// glScalef(7.0f, 1.5f, 1.0f);
	glScalef(1.5f, 0.5f, 1.0f);

	glColor3f(0.2f, 0.2f, 0.2f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.2f, 0.8f, 0.0f);  // right top
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// top missile 1
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.0f, -0.2f, -8.0f);
	// glTranslatef(animatePlane2, 0.8f, -8.0f);

	glTranslatef(0.0f, 0.2f, 0.0f); // 3. Local Y-offset (now rotated)

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f); // 4. Scale

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	// cone 1
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.24f, 0.16f, -8.0f);
	// glTranslatef(animatePlane2 + 0.24f, 1.16f, -8.0f);
	glTranslatef(0.24f, 0.56f, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// top missile 2
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.03f, -0.15f, -5.0f);
	// glTranslatef(animatePlane2 + 0.01f, -0.86f, -8.0f);
	// glTranslatef(animatePlane2 + 0.01f, 0.14f, -8.0f);
	glTranslatef(0.05f, -0.35f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	// cone 2
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.29f, 0.06f, -8.0f);
	// glTranslatef(animatePlane2 + 0.29f, 1.06f, -8.0f);
	glTranslatef(0.29f, 0.46, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 1
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.05f, -0.3f, -8.0f);
	// glTranslatef(animatePlane2 + 0.05f, 0.7f, -8.0f);
	glTranslatef(0.05, 0.1f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// cone 1
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.29f, -0.39f, -8.0f);
	// glTranslatef(animatePlane2 + 0.29f, 0.61f, -8.0f);
	glTranslatef(0.29f, 0.01f, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 2
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.05f, -0.75f, -8.0f);
	// glTranslatef(animatePlane2 + 0.05f, 0.25f, -8.0f);
	glTranslatef(0.1f, -0.45f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.2f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// cone 2
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.25f, -0.5f, -8.0f);
	// glTranslatef(animatePlane2 + 0.25f, 0.5f, -8.0f);
	glTranslatef(0.25f, -0.09f, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Big Wings
	// left
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.0f, -0.12f, -8.0f);
	// glTranslatef(animatePlane2, 0.88f, -8.0f);
	glTranslatef(0.0f, 0.28f, 0.0f);

	// glScalef(2.0f, 1.0f, 1.0f);
	glScalef(0.4f, 0.3f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.2f, 1.5f, 0.0f);  // right top
	glVertex3f(0.0f, 1.5f, 0.0f);  // left top
	glVertex3f(-0.1f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 0.4f, 0.0f);  // right bottom

	glEnd();

	glScalef(1.0f, 1.0f, 1.0f);

	drawIAFInsignia(0.2f, 0.7f, 0.0f, 0.2f);

	// Big Wings
	// Right
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.0f, -0.65f, -8.0f);
	// glTranslatef(animatePlane2, 0.35f, -8.0f);
	glTranslatef(0.0f, -0.25f, 0.0f);

	// glScalef(2.0f, 1.0f, 1.0f);
	glScalef(0.4f, 0.3f, 1.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 0.4f, 0.0f);  // left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(1.0f, 1.0f, 1.0f);

	drawIAFInsignia(0.2f, 1.2f, 0.0f, 0.2f);

	// Top
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.3f, -0.4f, -8.0f);
	// glTranslatef(animatePlane2 + 0.3f, 0.6f, -8.0f);
	glTranslatef(0.3f, 0.0f, 0.0f);

	// glScalef(5.0f, 0.6f, 1.0f);
	glScalef(1.5f, 0.2f, 1.0f);

	glColor3f(0.2f, 0.2f, 0.2f); // Dark gray

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Bottom
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(-0.3f, 0.05f, -8.0f);
	// glTranslatef(animatePlane2 - 0.3f, 1.05f, -8.0f);
	glTranslatef(-0.3f, 0.45f, 0.0f);

	// glScalef(2.0f, 0.2f, 1.0f);
	glScalef(0.7f, 0.1f, 1.0f);

	glRotatef(180.0f, 0.0f, 0.0f, 1.0f);

	glColor3f(1.0f, 0.6f, 0.2f); // Orange

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Missiles
	// top wing
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.05f, -0.93f, -8.0f);
	// glTranslatef(animatePlane2 + 0.006f, 0.9f, -8.0f);
	glTranslatef(0.006f, 0.3f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	// bottom wing
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.02f, -0.95f, -8.0f);
	// glTranslatef(animatePlane2 + 0.02f, 0.05f, -8.0f);
	glTranslatef(0.02f, -0.55f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// Draw Cockpit
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.2f, -0.35f, -8.0f);
	// glTranslatef(animatePlane2 + 0.2f, 0.65f, -8.0f);
	glTranslatef(0.2f, 0.05f, 0.0f);

	// glScalef(1.0f, 0.5f, 1.0f);
	glScalef(0.2f, 0.2f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.4f, 1.5f, 0.0f); // left top
	glVertex3f(0.4f, 1.0f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.0f, 0.0f); // right bottom

	glEnd();

	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(0.36f, -0.25f, -8.0f);
	// glTranslatef(animatePlane2 + 0.36f, 0.75f, -8.0f);
	glTranslatef(0.36f, 0.15f, 0.0f);

	// glScalef(1.0f, 0.25f, 1.0f);
	glScalef(0.3f, 0.1f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Back wings
	// left
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(-0.3f, -0.05f, -8.0f);
	// glTranslatef(animatePlane2 - 0.3f, 0.95f, -8.0f);
	glTranslatef(-0.3f, 0.35f, 0.0f);

	// glScalef(0.7f, 0.4f, 1.0f);
	glScalef(0.2f, 0.1f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.1f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.2f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 0.4f, 0.0f);  // left bottom
	glVertex3f(0.4f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// right
	glLoadIdentity();

	glTranslatef(plane_x, plane_y, -8.0f);	// 1. Move to plane center
	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // 2. Apply plane rotation

	// glTranslatef(-0.28f, -0.35f, -8.0f);
	// glTranslatef(animatePlane2 - 0.28f, 0.65f, -8.0f);
	glTranslatef(-0.28f, 0.05f, 0.0f);

	// glScalef(0.7f, 0.4f, 1.0f);
	glScalef(0.2f, 0.1f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.3f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.3f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.0f, 0.4f, 0.0f);  // right bottom

	glEnd();
}

// white
void drawFighterPlane1()
{

	// Body
	glLoadIdentity();

	// glTranslatef(0.0f, -0.4f, -8.0f);
	glTranslatef(animatePlane1, -0.4f, -8.0f);

	// glScalef(7.0f, 1.5f, 1.0f);
	glScalef(1.5f, 0.5f, 1.0f);

	glColor3f(0.2f, 0.2f, 0.2f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.2f, 0.8f, 0.0f);  // right top
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// top missile 1
	glLoadIdentity();

	// glTranslatef(0.0f, -0.2f, -8.0f);
	glTranslatef(animatePlane1, -0.2f, -8.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	glLoadIdentity();

	// cone
	// glTranslatef(0.24f, 0.16f, -8.0f);
	glTranslatef(animatePlane1 + 0.24f, 0.16f, -8.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// top missile 2
	glLoadIdentity();

	// glTranslatef(0.03f, -0.15f, -5.0f);
	glTranslatef(animatePlane1 + 0.01f, -0.86f, -8.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	// cone
	glLoadIdentity();

	// glTranslatef(0.29f, 0.06f, -8.0f);
	glTranslatef(animatePlane1 + 0.29f, 0.06f, -8.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 1
	glLoadIdentity();

	// glTranslatef(0.05f, -0.3f, -8.0f);
	glTranslatef(animatePlane1 + 0.05f, -0.3f, -8.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// cone
	glLoadIdentity();

	// glTranslatef(0.29f, -0.39f, -8.0f);
	glTranslatef(animatePlane1 + 0.29f, -0.39f, -8.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 2
	glLoadIdentity();

	// glTranslatef(0.05f, -0.75f, -8.0f);
	glTranslatef(animatePlane1 + 0.05f, -0.75f, -8.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// cone
	glLoadIdentity();

	// glTranslatef(0.25f, -0.5f, -8.0f);
	glTranslatef(animatePlane1 + 0.25f, -0.5f, -8.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Big Wings
	// left
	glLoadIdentity();

	// glTranslatef(0.0f, -0.12f, -8.0f);
	glTranslatef(animatePlane1, -0.12f, -8.0f);

	// glScalef(2.0f, 1.0f, 1.0f);
	glScalef(0.4f, 0.3f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.2f, 1.5f, 0.0f);  // right top
	glVertex3f(0.0f, 1.5f, 0.0f);  // left top
	glVertex3f(-0.1f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 0.4f, 0.0f);  // right bottom

	glEnd();

	glScalef(1.0f, 1.0f, 1.0f);

	drawIAFInsignia(0.2f, 0.7f, 0.0f, 0.2f);

	// Big Wings
	// Right
	glLoadIdentity();

	// glTranslatef(0.0f, -0.65f, -8.0f);
	glTranslatef(animatePlane1, -0.65f, -8.0f);

	// glScalef(2.0f, 1.0f, 1.0f);
	glScalef(0.4f, 0.3f, 1.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 0.4f, 0.0f);  // left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(1.0f, 1.0f, 1.0f);

	drawIAFInsignia(0.2f, 1.2f, 0.0f, 0.2f);

	// Top
	glLoadIdentity();

	// glTranslatef(0.3f, -0.4f, -8.0f);
	glTranslatef(animatePlane1 + 0.3f, -0.4f, -8.0f);

	// glScalef(5.0f, 0.6f, 1.0f);
	glScalef(1.5f, 0.2f, 1.0f);

	glColor3f(0.2f, 0.2f, 0.2f); // Dark gray

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Bottom
	glLoadIdentity();

	// glTranslatef(-0.3f, 0.05f, -8.0f);
	glTranslatef(animatePlane1 - 0.3f, 0.05f, -8.0f);

	// glScalef(2.0f, 0.2f, 1.0f);
	glScalef(0.7f, 0.1f, 1.0f);

	glRotatef(180.0f, 0.0f, 0.0f, 1.0f);

	glColor3f(1.0f, 1.0f, 1.0f); // Darker orange

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Missiles
	// top wing
	glLoadIdentity();

	// glTranslatef(0.05f, -0.93f, -8.0f);
	glTranslatef(animatePlane1 + 0.006f, -0.1f, -8.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	// bottom wing
	glLoadIdentity();

	// glTranslatef(0.02f, -0.95f, -8.0f);
	glTranslatef(animatePlane1 + 0.02f, -0.95f, -8.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// Draw Cockpit
	glLoadIdentity();

	// glTranslatef(0.2f, -0.35f, -8.0f);
	glTranslatef(animatePlane1 + 0.2f, -0.35f, -8.0f);

	// glScalef(1.0f, 0.5f, 1.0f);
	glScalef(0.2f, 0.2f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.4f, 1.5f, 0.0f); // left top
	glVertex3f(0.4f, 1.0f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.0f, 0.0f); // right bottom

	glEnd();

	glLoadIdentity();

	// glTranslatef(0.36f, -0.25f, -8.0f);
	glTranslatef(animatePlane1 + 0.36f, -0.25f, -8.0f);

	// glScalef(1.0f, 0.25f, 1.0f);
	glScalef(0.3f, 0.1f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Back wings
	// left
	glLoadIdentity();

	// glTranslatef(-0.3f, -0.05f, -8.0f);
	glTranslatef(animatePlane1 - 0.3f, -0.05f, -8.0f);

	// glScalef(0.7f, 0.4f, 1.0f);
	glScalef(0.2f, 0.1f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.1f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.2f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 0.4f, 0.0f);  // left bottom
	glVertex3f(0.4f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// right
	glLoadIdentity();

	// glTranslatef(-0.28f, -0.35f, -8.0f);
	glTranslatef(animatePlane1 - 0.28f, -0.35f, -8.0f);

	// glScalef(0.7f, 0.4f, 1.0f);
	glScalef(0.2f, 0.1f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.3f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.3f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.0f, 0.4f, 0.0f);  // right bottom

	glEnd();
}

// green
void drawFighterPlane3()
{

	// Clip t between 0 and 1
	float t = animatePlane3 / 25.0f;
	if (t < 0) t = 0;
	if (t > 1) t = 1;

	const float t1 = 0.3f; // fraction for end of first curve
	const float t2 = 0.7f; // fraction for end of straight line

	float plane_x, plane_y, dx, dy;

	if (t < t1) {
		// Quadratic Bézier curve from plane3_P0 to plane3_P1
		float u = t / t1;
		float omu = 1-u;
		plane_x = omu*omu*plane3_P0[0] + 2*omu*u*plane3_C1[0] + u*u*plane3_P1[0];
		plane_y = omu*omu*plane3_P0[1] + 2*omu*u*plane3_C1[1] + u*u*plane3_P1[1];
		dx = 2*omu*(plane3_C1[0]-plane3_P0[0]) + 2*u*(plane3_P1[0]-plane3_C1[0]);
		dy = 2*omu*(plane3_C1[1]-plane3_P0[1]) + 2*u*(plane3_P1[1]-plane3_C1[1]);
	}
	else if (t < t2) {
		// Linear interpolation from plane3_P1 to plane3_P2
		float u = (t - t1)/(t2 - t1);
		plane_x = plane3_P1[0] + u*(plane3_P2[0] - plane3_P1[0]);
		plane_y = plane3_P1[1] + u*(plane3_P2[1] - plane3_P1[1]);
		dx = plane3_P2[0] - plane3_P1[0];
		dy = plane3_P2[1] - plane3_P1[1];
	}
	else {
		// Quadratic Bézier curve from plane3_P2 to plane3_P3
		float u = (t - t2)/(1 - t2);
		float omu = 1-u;
		plane_x = omu*omu*plane3_P2[0] + 2*omu*u*plane3_C2[0] + u*u*plane3_P3[0];
		plane_y = omu*omu*plane3_P2[1] + 2*omu*u*plane3_C2[1] + u*u*plane3_P3[1];
		dx = 2*omu*(plane3_C2[0]-plane3_P2[0]) + 2*u*(plane3_P3[0]-plane3_C2[0]);
		dy = 2*omu*(plane3_C2[1]-plane3_P2[1]) + 2*u*(plane3_P3[1]-plane3_C2[1]);
	}

	float angle_rad = atan2(dy, dx);
	float angle_deg = angle_rad * (180.0f / M_PI);

	// Use plane_x, plane_y, angle_deg for all your transformations
	// Then proceed to draw as before with glTranslatef, glRotatef, glScalef, etc.
	// Body
	glLoadIdentity();

	// glTranslatef(0.0f, -0.4f, -8.0f);
	// glTranslatef(animatePlane3, -1.4f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	// glScalef(7.0f, 1.5f, 1.0f);
	glScalef(1.5f, 0.5f, 1.0f);

	glColor3f(0.2f, 0.2f, 0.2f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.2f, 0.8f, 0.0f);  // right top
	glVertex3f(-0.2f, 0.8f, 0.0f); // left top
	glVertex3f(-0.2f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// top missile 1
	glLoadIdentity();

	// glTranslatef(0.0f, -0.2f, -8.0f);
	// glTranslatef(animatePlane3, -1.2f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.0f, 0.2f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	glLoadIdentity();

	// cone
	// glTranslatef(0.24f, 0.16f, -8.0f);
	// glTranslatef(animatePlane3 + 0.24f, -0.84f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.24f, 0.56f, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// top missile 2
	glLoadIdentity();

	// glTranslatef(0.03f, -0.15f, -5.0f);
	// glTranslatef(animatePlane3 + 0.01f, -1.86f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.01f, -0.46f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	// cone
	glLoadIdentity();

	// glTranslatef(0.29f, 0.06f, -8.0f);
	// glTranslatef(animatePlane3 + 0.29f, -0.94f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.29f, 0.46f, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 1
	glLoadIdentity();

	// glTranslatef(0.05f, -0.3f, -8.0f);
	// glTranslatef(animatePlane3 + 0.05f, -1.3f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.05f, 0.1f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// cone
	glLoadIdentity();

	// glTranslatef(0.29f, -0.39f, -8.0f);
	// glTranslatef(animatePlane3 + 0.29f, -1.39f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.29f, 0.01f, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// bottom missile 2
	glLoadIdentity();

	// glTranslatef(0.05f, -0.75f, -8.0f);
	// glTranslatef(animatePlane3 + 0.05f, -1.75f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.05f, -0.35f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// cone
	glLoadIdentity();

	// glTranslatef(0.25f, -0.5f, -8.0f);
	// glTranslatef(animatePlane3 + 0.25f, -1.5f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.25f, -0.1f, 0.0f);

	// glScalef(0.5f, 0.1f, 1.0f);
	glScalef(0.12f, 0.05f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Big Wings
	// left
	glLoadIdentity();

	// glTranslatef(0.0f, -0.12f, -8.0f);
	// glTranslatef(animatePlane3, -1.12f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.0f, 0.28f, 0.0f);

	// glScalef(2.0f, 1.0f, 1.0f);
	glScalef(0.4f, 0.3f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.2f, 1.5f, 0.0f);  // right top
	glVertex3f(0.0f, 1.5f, 0.0f);  // left top
	glVertex3f(-0.1f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 0.4f, 0.0f);  // right bottom

	glEnd();

	glScalef(1.0f, 1.0f, 1.0f);

	drawIAFInsignia(0.2f, 0.7f, 0.0f, 0.2f);

	// Big Wings
	// Right
	glLoadIdentity();

	// glTranslatef(0.0f, -0.65f, -8.0f);
	// glTranslatef(animatePlane3, -1.65f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.0f, -0.25f, 0.0f);

	// glScalef(2.0f, 1.0f, 1.0f);
	glScalef(0.4f, 0.3f, 1.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 0.4f, 0.0f);  // left bottom
	glVertex3f(0.2f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(1.0f, 1.0f, 1.0f);

	drawIAFInsignia(0.2f, 1.2f, 0.0f, 0.2f);

	// Top
	glLoadIdentity();

	// glTranslatef(0.3f, -0.4f, -8.0f);
	// glTranslatef(animatePlane3 + 0.3f, -1.4f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.3f, 0.0f, 0.0f);

	// glScalef(5.0f, 0.6f, 1.0f);
	glScalef(1.5f, 0.2f, 1.0f);

	glColor3f(0.2f, 0.2f, 0.2f); // Dark gray

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Bottom
	glLoadIdentity();

	// glTranslatef(-0.3f, 0.05f, -8.0f);
	// glTranslatef(animatePlane3 - 0.3f, -0.95f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(-0.3f, 0.45f, 0.0f);

	// glScalef(2.0f, 0.2f, 1.0f);
	glScalef(0.7f, 0.1f, 1.0f);

	glRotatef(180.0f, 0.0f, 0.0f, 1.0f);

	glColor3f(0.07f, 0.53f, 0.03f); // Green

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Missiles
	// top wing
	glLoadIdentity();

	// glTranslatef(0.05f, -0.93f, -8.0f);
	// glTranslatef(animatePlane3 + 0.006f, -1.1f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.006f, 0.3f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f); // right bottom

	glEnd();

	// bottom wing
	glLoadIdentity();

	// glTranslatef(0.02f, -0.95f, -8.0f);
	// glTranslatef(animatePlane3 + 0.02f, -1.95f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.02f, -0.55f, 0.0f);

	// glScalef(1.0f, 1.0f, 1.0f);
	glScalef(0.3f, 0.3f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.1f, 1.4f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.4f, 0.0f);  // right bottom

	glEnd();

	// Draw Cockpit
	glLoadIdentity();

	// glTranslatef(0.2f, -0.35f, -8.0f);
	// glTranslatef(animatePlane3 + 0.2f, -1.35f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.2f, 0.05f, 0.0f);

	// glScalef(1.0f, 0.5f, 1.0f);
	glScalef(0.2f, 0.2f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_QUADS);

	glVertex3f(0.8f, 1.5f, 0.0f); // right top
	glVertex3f(0.4f, 1.5f, 0.0f); // left top
	glVertex3f(0.4f, 1.0f, 0.0f); // left bottom
	glVertex3f(0.8f, 1.0f, 0.0f); // right bottom

	glEnd();

	glLoadIdentity();

	// glTranslatef(0.36f, -0.25f, -8.0f);
	// glTranslatef(animatePlane3 + 0.36f, -1.25f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(0.36f, 0.15f, 0.0f);

	// glScalef(1.0f, 0.25f, 1.0f);
	glScalef(0.3f, 0.1f, 1.0f);

	glColor3f(0.7f, 0.7f, 0.7f); // Silver (light gray)

	glBegin(GL_TRIANGLES);

	glVertex3f(0.2f, 1.5f, 0.0f); // right top
	glVertex3f(0.0f, 2.0f, 0.0f); // left top
	glVertex3f(0.0f, 1.0f, 0.0f); // left bottom (changed Y from 2.0f to 1.0f)

	glEnd();

	// Back wings
	// left
	glLoadIdentity();

	// glTranslatef(-0.3f, -0.05f, -8.0f);
	// glTranslatef(animatePlane3 - 0.3f, -1.05f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(-0.3f, 0.35f, 0.0f);

	// glScalef(0.7f, 0.4f, 1.0f);
	glScalef(0.2f, 0.1f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.1f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.2f, 1.5f, 0.0f); // left top
	glVertex3f(0.0f, 0.4f, 0.0f);  // left bottom
	glVertex3f(0.4f, 0.4f, 0.0f);  // right bottom

	glEnd();

	// right
	glLoadIdentity();

	// glTranslatef(-0.28f, -0.35f, -8.0f);
	// glTranslatef(animatePlane3 - 0.28f, -1.35f, -8.0f);
	glTranslatef(plane_x, plane_y, -8.0f);

	glRotatef(angle_deg, 0.0f, 0.0f, 1.0f); // Z-axis rotation

	glTranslatef(-0.28f, 0.05f, 0.0f);

	// glScalef(0.7f, 0.4f, 1.0f);
	glScalef(0.2f, 0.1f, 1.0f);

	// glRotatef(60.0f, 0.0f, 0.0f, 0.0f);

	glColor3f(0.3f, 0.3f, 0.3f); // Deeper dark grey

	glBegin(GL_QUADS);

	glVertex3f(0.3f, 1.5f, 0.0f);  // right top
	glVertex3f(-0.1f, 1.5f, 0.0f); // left top
	glVertex3f(-0.3f, 0.4f, 0.0f); // left bottom
	glVertex3f(0.0f, 0.4f, 0.0f);  // right bottom

	glEnd();
}

// Function to draw a filled circle
void drawFilledCircle(float cx, float cy, float cz, float r, float R, float G, float B)
{
	int num_segments = 100;
	glColor3f(R, G, B);
	glBegin(GL_TRIANGLE_FAN);
	glVertex3f(cx, cy, cz); // Center
	for (int i = 0; i <= num_segments; i++)
	{
		float theta = 2.0f * 3.1415926f * ((float)i / (float)num_segments);
		float x = r * cosf(theta);
		float y = r * sinf(theta);
		glVertex3f(cx + x, cy + y, cz);
	}
	glEnd();
}

// Function to draw the IAF Insignia
void drawIAFInsignia(float cx, float cy, float cz, float radius)
{
	// Outer circle - Orange
	drawFilledCircle(cx, cy, cz, radius, 1.0f, 0.6f, 0.0f); // Orange (approx. RGB 255,153,0)
	// Middle circle - White
	drawFilledCircle(cx, cy, cz, radius * 0.67f, 1.0f, 1.0f, 1.0f); // White
	// Inner circle - Green
	drawFilledCircle(cx, cy, cz, radius * 0.34f, 0.0f, 0.5f, 0.0f); // Dark Green
}

void FighterJetUpper()
{
	float x = 0.0f + 4.0f * cos((M_PI / 180.0f) * theta);
	float y = 0.0f + 4.0f * sin((M_PI / 180.0f) * theta);

	glPushMatrix();
	if(UpperJetRotation < 1.0f)
	{
		glTranslatef(x, y, 0.0f);
		glScalef(0.5f, 0.5f, 0.5f);
		glRotatef(180 + (90.0f * UpperJetRotation), 0.0f, 0.0f, 1.0f);
	}

	if(UpperJetRotation >= 1.0f && JetPercent < 1.0f)
	{
		glTranslatef(x + ((7.0f - x) * JetPercent), y, 0.0f);
		glScalef(0.5f, 0.5f, 0.5f);
		glRotatef(270, 0.0f, 0.0f, 1.0f);
	}

	if(JetPercent > 1.0f)
	{
		float x1 = 0.0f + 4.0f * cos((M_PI / 180.0f) * theta2);
		float y1 = 0.0f + 4.0f * sin((M_PI / 180.0f) * theta2);

		glTranslatef(x1 + 7.0f, y1, 0.0f);
		glScalef(0.5f, 0.5f, 0.5f);
		glRotatef(270 + (90 * UpperJetRotation2), 0.0f, 0.0f, 1.0f);

		if(UpperJetRotation2 >= 1.0f)
		{
			glTranslatef(x1, y1 + (1.0f * JetPercentY), 0.0f);
			glScalef(0.5f, 0.5f, 0.5f);
			glRotatef(360, 0.0f, 0.0f, 1.0f);
	
		}
	}
	drawFighterPlane2();
	glPopMatrix();

}

void FighterJetLower()
{
	float x = 0.0f + 4.0f * cos((M_PI / 180.0f) * theta3);
	float y = 0.0f + 4.0f * sin((M_PI / 180.0f) * theta3);

	glPushMatrix();
	if(lowerJetRotation < 1.0f)
	{
		glTranslatef(x, y, 0.0f);
		glScalef(0.5f, 0.5f, 0.5f);
		glRotatef(0 + (-90.0f * lowerJetRotation), 0.0f, 0.0f, 1.0f);
	}

	if(lowerJetRotation >= 1.0f && JetPercent < 1.0f)
	{
		glTranslatef(x + ((7.0f - x) * JetPercent), y, 0.0f);
		glScalef(0.5f, 0.5f, 0.5f);
		glRotatef(270, 0.0f, 0.0f, 1.0f);
	}

	if(JetPercent > 1.0f)
	{
		float x1 = 0.0f + 4.0f * cos((M_PI / 180.0f) * theta4);
		float y1 = 0.0f + 4.0f * sin((M_PI / 180.0f) * theta4);

		glTranslatef(x1 + 7.0f, y1, 0.0f);
		glScalef(0.5f, 0.5f, 0.5f);
		glRotatef(270 + (-90 * lowerJetRotation2), 0.0f, 0.0f, 1.0f);

		/*
		if(lowerJetRotation2 >= 1.0f)
		{
			glTranslatef(x1, y1 + (1.0f * JetPercentY), 0.0f);
			glScalef(0.5f, 0.5f, 0.5f);
			glRotatef(360, 0.0f, 0.0f, 1.0f);
	
		}
		*/
	}
	drawFighterPlane3();
	glPopMatrix();

}

void FightMiddle()
{
	glTranslatef(-5.0f + (18.0f * JetMiddlePercent), 0.0f, 0.0f);
	glScalef(0.5f, 0.5f, 0.5f);
	glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
	drawFighterPlane1();

}

void update(void)
{
	if(planeAnimation)
	{


		if (animatePlane1 >= -3.0f && blendB <= 1.0f)
		{
			blendB += 0.001f;
		}

		if (animatePlane1 >= -2.5f && blendH <= 1.0f)
		{
			blendH += 0.001f;
		}

		if (animatePlane1 >= -1.5f && blendA1 <= 1.0f)
		{
			blendA1 += 0.001f;
		}

		if (animatePlane1 >= 1.0f && blendR <= 1.0f)
		{
			blendR += 0.001f;
		}

		if (animatePlane1 >= 1.5f && blendA2 <= 1.0f)
		{
			blendA2 += 0.001f;
		}

		if (animatePlane1 >= 3.0f && blendT <= 1.0f)
		{
			blendT += 0.001f;
		}

		if(JetMiddlePercent > 1.0f)
		{
			// upper plane
			if(theta < -90.0f)
			{
				theta = theta + 0.5f;
			}

			if(UpperJetRotation < 1.0f)
			{
				UpperJetRotation = UpperJetRotation + 0.06f; // 00
			}

			if(JetPercent >= 1.0f)
			{
				if(theta2 < 0.0f)
				{
					theta2 = theta2 + 0.5f;
				}
				if(UpperJetRotation2 < 1.0f)
				{
					UpperJetRotation2 = UpperJetRotation2 + 0.06f;	// 00
				}

				if(theta4 > 0.0f)
				{
					theta4 = theta4 - 0.5f;
				}
				if(lowerJetRotation2 < 1.0f)
				{
					lowerJetRotation2 = lowerJetRotation2 + 0.06; // 00
				}
			}

			// lower plane
			if(theta3 > 90.0f)
			{
				theta3 = theta3 - 0.5f;
			}
			if(lowerJetRotation < 1.0f)
			{
				lowerJetRotation = lowerJetRotation + 0.06;
			}

		}

		animatePlane1 += 0.00094f;
		if (animatePlane1 >= 25.0f)
		{
			animatePlane1 = 25.0f;
		}

		animatePlane2 += 0.001f;
		if (animatePlane2 >= 25.0f)
		{
			animatePlane2 = 25.0f;
		}

		animatePlane3 += 0.001f;
		if (animatePlane3 >= 25.0f)
		{
			animatePlane3 = 25.0f;
		}


	}
	
	animateB += 0.003f;
	if (animateB >= -3.5f)
	{
		animateB = -3.5f;
	}

	animateH_X += 0.003f;
	if (animateH_X >= -2.2f)
	{
		animateH_X = -2.2f;
	}

	animateH_Y -= 0.003f;
	if (animateH_Y <= -0.7f)
	{
		animateH_Y = -0.7f;
	}

	animateA_X_1 += 0.003f;
	if (animateA_X_1 >= 0.0f)
	{
		animateA_X_1 = 0.0f;
	}

	animateA_Y_1 += 0.003f;
	if (animateA_Y_1 >= -0.67f)
	{
		animateA_Y_1 = -0.67f;
	}

	animateR_X -= 0.003f;
	if (animateR_X <= 0.5f)
	{
		animateR_X = 0.5f;
	}

	animateR_Y -= 0.003f;
	if (animateR_Y <= -0.5f)
	{
		animateR_Y = -0.5f;
	}

	animateA_X_2 -= 0.003f;
	if (animateA_X_2 <= 1.7f)
	{
		animateA_X_2 = 1.7f;
	}

	animateA_Y_2 += 0.003f;
	if (animateA_Y_2 >= -0.7f)
	{
		animateA_Y_2 = -0.7f;
	}

	animateT -= 0.003f;
	if (animateT <= 3.5f)
	{
		animateT = 3.5f;
	}
	else if(animateT == 3.5f)
	{
		planeAnimation = TRUE;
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
