/*
Win32 First Program

*/

// Win32 headers
#define UNICODE
#include <windows.h>

// Global function declarations
// Global Callback Function Prototype
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// Entry point function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
    // variable declarations
    WNDCLASSEX wndclass;
    HWND hwnd;
    MSG msg;
    TCHAR szAppName[] = TEXT("RTR 6");

    // code
    // 11 members
    // Window class initialization
    // order does'nt matter
    wndclass.cbSize = sizeof(WNDCLASSEX);
    wndclass.style = CS_HREDRAW | CS_VREDRAW;
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.lpfnWndProc = WndProc;
    wndclass.hInstance = hInstance;
    wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.lpszClassName = szAppName;
    wndclass.lpszMenuName = NULL;
    wndclass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    // Register window class
    // returns atom
    RegisterClassEx(&wndclass);

    // Create the window
    // 11 parameters
    // creates window in memory
    hwnd = CreateWindow(szAppName,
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

    // Show the window
    // shows the window on screen
    ShowWindow(hwnd, iCmdShow);

    // Update the window
    UpdateWindow(hwnd);

    // Message Loop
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
    // Variable Declarations
	TCHAR str[256];
    // Function Declarations

    // code
    switch (iMsg)
    {

    case WM_CREATE:
    {
		wsprintf(str, TEXT("This is the first Message"));
        MessageBox(hwnd, str, TEXT("WM_CREATE"), MB_OK);
    }
    break;

    case WM_SIZE:
    {
		wsprintf(str, TEXT("Window is Resized"));
        MessageBox(hwnd, str, TEXT("WM_SIZE"), MB_OK);
    }
    break;

    case WM_MOVE:
    {
		wsprintf(str, TEXT("Window is Moved"));
        MessageBox(hwnd, str, TEXT("WM_MOVE"), MB_OK);
    }
    break;

    case WM_KEYDOWN:
    {
        switch (wParam)
        {
        case VK_ESCAPE:
        {
			wsprintf(str, TEXT("Esc Key is Pressed"));
			MessageBox(hwnd, str, TEXT("WM_KEYDOWN"), MB_OK);
            
        }
        break;

        default:
            break;
        }
    }
    break;

    case WM_CHAR:
    {
        switch (wParam)
        {
        case 'F':
			wsprintf(str, TEXT("F Key is pressed"));
			MessageBox(hwnd, str, TEXT("WM_CHAR"), MB_OK);
                   
            break;

        case 'f':
            wsprintf(str, TEXT("f Key is pressed"));
			MessageBox(hwnd, str, TEXT("WM_CHAR"), MB_OK);
            
            break;

        default:

            break;
        }
    }
    break;

    case WM_LBUTTONDOWN:
		
		wsprintf(str, TEXT("Left Mouse Button is clicked"));
		MessageBox(hwnd, str, TEXT("WM_LBUTTONDOWN"), MB_OK);
            
     
        break;

    case WM_CLOSE:
        wsprintf(str, TEXT("Window is closed"));
		MessageBox(hwnd, str, TEXT("WM_CLOSE"), MB_OK);
        

        DestroyWindow(hwnd);
    break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        break;
    }

    return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}
