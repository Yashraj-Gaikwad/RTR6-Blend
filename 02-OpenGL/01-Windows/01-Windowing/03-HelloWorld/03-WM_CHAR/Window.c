/*

*/

#include <windows.h>
#include "Window.h"

// Global Callback Function Prototype
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

/* callback function - we cant decide return type, it is os dependent
 1) return type is os specified
 2) you cant decide the no.,types, order of parameters, it os specified
 3) you cant decide the calling convention, it is os specific

*/

// Entry point function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
	// variable declarations
	WNDCLASSEX wndclass;
	TCHAR szClassName[] = TEXT("MyFirstWindow");
	HWND hwnd;
	MSG msg;

	// code
	// 12 members
	wndclass.cbSize = sizeof(WNDCLASSEX);
	wndclass.style = CS_HREDRAW | CS_VREDRAW;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.hInstance = hInstance;
	wndclass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);

	// change
	wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON)); // IDI - id of default icon
	wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(YAG_ICON));

	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.lpfnWndProc = WndProc;
	wndclass.lpszClassName = szClassName;
	wndclass.lpszMenuName = NULL;

	// Register window class
	RegisterClassEx(&wndclass); // returns atomic string

	// error checking
	/*
		if(!RegisterClassEx(&wndclass))
		{
			MessageBox(NULL,TEXT("RegisterClass Failed"),MB_OK | MB_ICONERROR);

			exit(-1);
		}
	*/

	// Create the window
	// 11 parameters
	hwnd = CreateWindow(szClassName,
						TEXT("Yashraj Gaikwad: First Window"),
						WS_OVERLAPPEDWINDOW,
						CW_USEDEFAULT,
						CW_USEDEFAULT,
						CW_USEDEFAULT,
						CW_USEDEFAULT,
						NULL,
						NULL,
						hInstance,
						NULL); // LPCREATESTRUCT - long pointer to createstruct

	// error checking
	/*
		if(hwnd == NULL)
		{
			MessageBox(NULL,TEXT("Creat Window Failed"),MB_OK | MB_ICONERROR);

			exit(-1);
		}
	*/

	// Show the window
	ShowWindow(hwnd, iCmdShow);

	// Update the window
	UpdateWindow(hwnd);

	// Message Loop
	// 3rd and 4th parameter - Min and Max Limit
	// 0, 0 - default, no limit, let all msgs come
	while (GetMessage(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return (int)msg.wParam;
}

// callback window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	// variable declarations
	HDC hdc;
	RECT rc;
	PAINTSTRUCT ps;
	TCHAR str[] = TEXT("Hello World");
	static int iPaintFlag = -1;

	// code
	switch (iMsg)
	{
	case WM_CREATE:

		break;

	case WM_PAINT:

		GetClientRect(hwnd, &rc);

		hdc = GetDC(hwnd);

		hdc = BeginPaint(hwnd, &ps);

		SetBkColor(hdc, RGB(0, 0, 0));

		switch(iPaintFlag)	
		{
			case 1:
				SetTextColor(hdc, RGB(255, 0, 0));
			break;

			case 2:
				SetTextColor(hdc, RGB(0, 255, 0));
			break;
			
			case 3:
				SetTextColor(hdc, RGB(0, 0, 255));
			break;

			case 4:
				SetTextColor(hdc, RGB(247, 255, 0));
			break;

			case 5:
				SetTextColor(hdc, RGB(0, 255, 212));
			break;

			case 6:
				SetTextColor(hdc, RGB(255, 0, 255));
			break;

			case 7:
				SetTextColor(hdc, RGB(255, 255, 255));
			break;

		}
		

		// Step 5: Draw text
		DrawText(hdc,									  // painter
				 str,									  // string
				 -1,									  // when you want entire string to drawn, can also say - wcslen
				 &rc,									  // client rectangle address
				 DT_SINGLELINE | DT_CENTER | DT_VCENTER); // DT - Draw Text

		if (hdc)
		{
			EndPaint(hwnd, &ps);
			hdc = NULL;
		}

		break;

	case WM_CHAR:

		switch(wParam)
		{
			case 'R':
			case 'r':

				iPaintFlag = 1;
				InvalidateRect(hwnd, NULL, TRUE);

			break;

			case 'G':
			case 'g':

				iPaintFlag = 2;
				InvalidateRect(hwnd, NULL, TRUE);

			break;

			case 'B':
			case 'b':

				iPaintFlag = 3;
				InvalidateRect(hwnd, NULL, TRUE);

			break;

			case 'Y':
			case 'y':

				iPaintFlag = 4;
				InvalidateRect(hwnd, NULL, TRUE);

			break;

			case 'C':
			case 'c':

				iPaintFlag = 5;
				InvalidateRect(hwnd, NULL, TRUE);

			break;

			case 'M':
			case 'm':

				iPaintFlag = 6;
				InvalidateRect(hwnd, NULL, TRUE);

			break;

			case 'W':
			case 'w':

				iPaintFlag = 7;
				InvalidateRect(hwnd, NULL, TRUE);

			break;


			default:

			break;
		}

		break;

	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	default:
		break;
	}

	return DefWindowProc(hwnd, iMsg, wParam, lParam);
}
