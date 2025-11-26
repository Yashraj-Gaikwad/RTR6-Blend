// custom header file
#include "OGL_main.h"

#include "./scenes/common.h"

#include "./external/helper_timer.h"
#include "./scenes/end_credits/end_credits.h"
#include "./scenes/scene_1/scene_1.h"
#include "./scenes/scene_2/scene_2.h"
#include "./scenes/scene_3/scene_3.h"
#include "./scenes/scene_4/scene_4.h"
#include "./scenes/scene_5/scene_5.h"
#include "./scenes/scene_6/scene_6.h"
#include "./scenes/scene_7/scene_7.h"
#include "./scenes/scene_8/scene_8.h"
#include "./scenes/scene_9/scene_9.h"
#include "./scenes/scene_10/scene_10.h"
#include  "./scenes/opening/opening.h"
#include <gl/GL.h>

// macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// global function declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// global variables declarations
// variables realted to fullscreen
BOOL gbFullScreen = FALSE;
HWND ghwnd = NULL;
DWORD dwStyle;
WINDOWPLACEMENT wpPrev;

// variables related to File I/O
CHAR gszLogFileName[] = "Log.txt"; // we are making a file i/o, hence we are using CHAR

// Active window related variable
BOOL gbActiveWindow = FALSE;

// Exit key press related
BOOL gbEscapeKeyIsPressed = FALSE;

// OpenGL related global variables
HDC ghdc = NULL;
HGLRC ghrc = NULL;

// timer
StopWatchInterface *ptrTimer = NULL;

// Scene linked list structure
typedef struct SceneNode {
    int sceneId;
    void (*displayFunction)(void);
    struct SceneNode* next;
} SceneNode;

// Head of the scene linked list
SceneNode* sceneListHead = NULL;

// Function to add scene to linked list
void addSceneToList(int sceneId, void (*displayFunc)(void)) {
    SceneNode* newNode = (SceneNode*)malloc(sizeof(SceneNode));
    newNode->sceneId = sceneId;
    newNode->displayFunction = displayFunc;
    newNode->next = NULL;
    
    if (sceneListHead == NULL) {
        sceneListHead = newNode;
    } else {
        SceneNode* current = sceneListHead;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = newNode;
    }
}

// Function to find and execute scene display function
void displaySceneFromList(int sceneId) {
    SceneNode* current = sceneListHead;
    while (current != NULL) {
        if (current->sceneId == sceneId) {
            glPushMatrix();
            current->displayFunction();
            glPopMatrix();
            return;
        }
        current = current->next;
    }
}

// Function to initialize scene linked list
void initializeSceneList(void) {
    addSceneToList(SCENE_OPENING, display_opening);
    addSceneToList(SCENE_ONE, display_scene_1);
    addSceneToList(SCENE_TWO, display_scene_2);
    addSceneToList(SCENE_THREE, display_scene_3);
    addSceneToList(SCENE_FOUR, display_scene_4);
    addSceneToList(SCENE_FIVE, display_scene_5);
    addSceneToList(SCENE_SIX, display_scene_6);
    addSceneToList(SCENE_SEVEN, display_scene_7);
    addSceneToList(SCENE_EIGHT, display_scene_8);
    addSceneToList(SCENE_NINE, display_scene_9);
    addSceneToList(SCENE_TEN, display_scene_10);
    addSceneToList(SCENE_END_CREDITS, display_end_credits);
}

// Function to cleanup scene linked list
void cleanupSceneList(void) {
    SceneNode* current = sceneListHead;
    while (current != NULL) {
        SceneNode* temp = current;
        current = current->next;
        free(temp);
    }
    sceneListHead = NULL;
}

// Global variables to track mouse
static int lastMouseX = -1;
static int lastMouseY = -1;
static BOOL isFirstMouseMove = TRUE;
float mouseSensitivity = 0.1f;


// Entry Point Function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
    // local function declarations
    int initialize(void);
    void display(void);
    void update(void);
    void uninitialize(void);

    // Variable declarations
    WNDCLASSEX wndclass;
    HWND hwnd;
    MSG msg;
    TCHAR szAppName[] = TEXT("RTR6");
    BOOL bDone = FALSE;

    // code
    // Create log file
    gpFile = fopen(gszLogFileName, "w");
    if (gpFile == NULL)
    {
        MessageBox(HWND_DESKTOP, TEXT("log file creation fail"), TEXT("File I/O error"), MB_OK); // HWND_DESKTOP or NULL both state that your window is desktop
        exit(0);                                                                     // Error is done by OS as file is not created, and this is not my error hence we will return successfully by zero in exit(exit(0)).
    }
    else
    {
        fprintf(gpFile, "Program started successfully\n");
    }

    // window class initialization
    wndclass.cbSize = sizeof(WNDCLASSEX);
    wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.lpfnWndProc = WndProc;
    wndclass.hInstance = hInstance;
    wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.lpszClassName = szAppName;
    wndclass.lpszMenuName = NULL;
    wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));

    // registration of window class
    RegisterClassEx(&wndclass);

    // create window
    hwnd = CreateWindowEx(
        WS_EX_APPWINDOW,
        szAppName,
        TEXT("Chandoba Chandoba Bhaglas Ka"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE,
        (GetSystemMetrics(SM_CXSCREEN) / 2) - (WIN_WIDTH / 2),
        (GetSystemMetrics(SM_CYSCREEN) / 2) - (WIN_HEIGHT / 2),
        WIN_WIDTH,
        WIN_HEIGHT,
        NULL,
        NULL,
        hInstance,
        NULL);

    ghwnd = hwnd;
    // Show window
    ShowWindow(hwnd, iCmdShow);

    // Paint the background of window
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

    // play soind
    PlaySound(MAKEINTRESOURCE(ID_MUSIC), GetModuleHandle(NULL), SND_ASYNC | SND_RESOURCE);
    // Set this window foreground and active window
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    // Game Loop
    while (bDone == FALSE)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                bDone = TRUE;
            }
            else
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        else
        {
            if (gbActiveWindow == TRUE)
            {
                if (gbEscapeKeyIsPressed == TRUE)
                {
                    bDone = TRUE;
                }
                // render
                display();

                // update
                update();
            }
        }
    }

    // uninitialize
    uninitialize();

    return ((int)(msg.wParam));
}

// Callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    // local function declarations
    void toggleFullScreen(void);
    void resize(int, int);
    void uninitialize(void);

    // code
    switch (iMsg)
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

    case WM_ERASEBKGND: // this change is for smoothness or for less flicker
        return (0);

    case WM_SIZE:
        
        if(selectedScene == SCENE_OPENING)
        {
            resize_opening(LOWORD(lParam), HIWORD(lParam));
        }
        else if(selectedScene == SCENE_FIVE)
        {
            resize_scene_5(LOWORD(lParam), HIWORD(lParam));
        }

        
        resize(LOWORD(lParam), HIWORD(lParam));
        
        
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
        switch (wParam)
        {
        case VK_ESCAPE:
            gbEscapeKeyIsPressed = TRUE;
            break;

        default:
            break;
        }
        break;

        case WM_CHAR:
        switch (wParam)
        {

        case '1':
            selectedScene = SCENE_ONE;
        break;

        case '2':
            selectedScene = SCENE_TWO;
        break;
        
        case '3':
            selectedScene = SCENE_THREE;
        break;
        
        case '4':
            selectedScene = SCENE_FOUR;
        break;
        
        case '5':
            selectedScene = SCENE_FIVE;
        break;
        
        case '6':
            selectedScene = SCENE_SIX;
        break;
        
        case '7':
            selectedScene = SCENE_SEVEN;
        break;
        
        case '8':
            selectedScene = SCENE_EIGHT;
        break;
        
        case '9':
            selectedScene = SCENE_NINE;
        break;
        
        case '0':
            selectedScene = SCENE_TEN;
        break;

        case 'q':
            selectedScene = SCENE_END_CREDITS;
        break;
        
        case 'F':
        case 'f':
            if (gbFullScreen == FALSE)
            {
                toggleFullScreen();
                gbFullScreen = TRUE;
            }
            else
            {
                toggleFullScreen();
                gbFullScreen = FALSE;
            }
            break;

        case 'w': // Move camera forward
            cameraZ -= move_speed;
            lookAtZ -= move_speed;
            break;
        case 's': // Move camera backward
            cameraZ += move_speed;
            lookAtZ += move_speed;
            break;
        case 'a': // Move camera left
            cameraX -= move_speed;
            lookAtX -= move_speed;
            break;
        case 'd': // Move camera right
            cameraX += move_speed;
            lookAtX += move_speed;
            break;
        case '+': // Move camera up
        case '=': // For keyboards where '+' is shift+=
            cameraY += move_speed;
            break;
        case '-': // Move camera down
            cameraY -= move_speed;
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
        break;

    default:
        break;
    }

    return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}

void toggleFullScreen(void)
{
    // variable declarations
    MONITORINFO mi;

    // code
    if (gbFullScreen == FALSE)
    {
        dwStyle = GetWindowLong(ghwnd, GWL_STYLE);
        if (dwStyle & WS_OVERLAPPEDWINDOW)
        {
            ZeroMemory((void *)&mi, sizeof(MONITORINFO));
            mi.cbSize = sizeof(MONITORINFO);

            if (GetWindowPlacement(ghwnd, &wpPrev) && GetMonitorInfo(MonitorFromWindow(ghwnd, MONITORINFOF_PRIMARY), &mi))
            {
                SetWindowLong(ghwnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(ghwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOZORDER | SWP_FRAMECHANGED);
            }
        }
        ShowCursor(FALSE);
    }
    else
    {
        SetWindowPlacement(ghwnd, &wpPrev);
        SetWindowLong(ghwnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
        ShowCursor(TRUE);
    }
}

int initialize(void)
{
    // function declarations
    void printGlInfo(void);
    void resize(int, int);
    

    // variable declarations
    PIXELFORMATDESCRIPTOR pFd;
    int iPixelFormatIndex = 0;
    // code
    // pixel format descriptor initialization
    ZeroMemory((void *)&pFd, sizeof(PIXELFORMATDESCRIPTOR));
    pFd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pFd.nVersion = 1;
    pFd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pFd.iPixelType = PFD_TYPE_RGBA;
    pFd.cColorBits = 32;
    pFd.cRedBits = 8;
    pFd.cGreenBits = 8;
    pFd.cBlueBits = 8;
    pFd.cAlphaBits = 8;
    pFd.cDepthBits = 32; // first change (in mobile its value is 24)

    // Get DC
    ghdc = GetDC(ghwnd);
    if (ghdc == NULL)
    {
        fprintf(gpFile, "GetDC Function Failed\n");
        return (-1);
    }

    // Get Matching pixel format index using hdc and pFd
    iPixelFormatIndex = ChoosePixelFormat(ghdc, &pFd);
    if (iPixelFormatIndex == 0)
    {
        fprintf(gpFile, "ChoosePixelFormat failed\n");
        return (-2);
    }

    // Select the pixel formats of found index
    if (SetPixelFormat(ghdc, iPixelFormatIndex, &pFd) == FALSE)
    {
        fprintf(gpFile, "SetPixelFormat function failed\n");
        return (-3);
    }
    // create rendering context using hdc, pfd and chossen PixelFormatIndex
    ghrc = wglCreateContext(ghdc); // bridging API
    if (ghrc == NULL)
    {
        fprintf(gpFile, "wglCreateContext function failed\n");
        return (-4);
    }

    // make this rendering context as current context
    if (wglMakeCurrent(ghdc, ghrc) == FALSE)
    {
        fprintf(gpFile, "MakeCurrentFunction Failed\n");
        return (-5);
    }

    printGlInfo();
    //  From here onwards OpenGL code starts
    // tell openGL to choose the color to clear the screen
    // depth related code
    glShadeModel(GL_SMOOTH);                           // fragment banavtana smoothness cha vichar kar
    glClearDepth(1.0f);                                // depth buffer madhe jaa and saglya value change karayche 1 la
    glEnable(GL_DEPTH_TEST);                           // depth test enable
    glDepthFunc(GL_LEQUAL);                            // lequal mhanje tay tay fragments la pass kar jyachyi value clearDepth value peksha less asel.....lEqual mhanje less than or equal to
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // openGL la hint detay jevha perspective projection mule kahi shapes vede vakde distil tyanche nicest shape dyayche
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // initialize all scene 
    initialize_opening();
    initialize_end_credits();
    initialize_scene_1();
    initialize_scene_2();
    initialize_scene_3();
    initialize_scene_4();
    initialize_scene_5();
    initialize_scene_6();
    initialize_scene_7();
    initialize_scene_8();
    initialize_scene_9();
    initialize_scene_10();
    
    // Initialize scene linked list
    initializeSceneList();
    
    selectedScene = SCENE_OPENING;
    // start with opening scene by default

    sdkCreateTimer(&ptrTimer);
    sdkStartTimer(&ptrTimer); 

    // enable texturing 
    //glEnable(GL_TEXTURE_2D);

    // warm up resize
    resize(WIN_WIDTH, WIN_HEIGHT);
    return (0);
}

void printGlInfo(void)
{
    // code
    // print openGL info
    fprintf(gpFile, "Open GL Information\n");
    fprintf(gpFile, "*******************\n");
    fprintf(gpFile, "OpenGL Vendor : %s\n", glGetString(GL_VENDOR));
    fprintf(gpFile, "OpenGL Renderer : %s\n", glGetString(GL_RENDERER));
    fprintf(gpFile, "OpenGL Version : %s\n", glGetString(GL_VERSION));
    fprintf(gpFile, "*******************\n");
}

void resize(int width, int height)
{
    // code
    // if height becomes less than 0 it make it 1
    if (height <= 0)
    {
        height = 1;
    }

    // set the viewport
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

    // set matrix projection mode
    glMatrixMode(GL_PROJECTION); // matrix cha mode projection la thev

    // set to identity matrix
    glLoadIdentity(); // jya matrix cha mode aapan varchya line la set kela tya matrix la aata identity matrix kar

    // Do perspective projection
    gluPerspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 1000.0f);
}

void display(void)
{
    // code
    // set clear color per scene to avoid inheriting from previous scenes
    switch (selectedScene)
    {
    case SCENE_ONE:
        // Sky blue used by scene 1
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        break;
    case SCENE_TWO:
        // Dark blue background used by scene 2
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        break;
    default:
        // Default background
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        break;
    }

    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // get timer value
    ELLAPSED_TIME = sdkGetTimerValue(&ptrTimer); // gets time value in miliseconds
    ELLAPSED_TIME = ELLAPSED_TIME / 1000;

    // Set matrix to model view mode
    glMatrixMode(GL_MODELVIEW);

    // cube

    // set to identity matrix
    glLoadIdentity();

    // Per-scene cameras manage their own view transforms

    // Use linked list to display scene based on enum value
    displaySceneFromList(selectedScene);


    // Swap buffers
    SwapBuffers(ghdc);
}

void update(void)
{
    // code
    
    // 
    /*
    if (ELLAPSED_TIME > START_TIME_OPENING && ELLAPSED_TIME < START_TIME_SCENE_ONE)
    {
        selectedScene = SCENE_ONE;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_ONE && ELLAPSED_TIME < START_TIME_SCENE_TWO)
    {
        selectedScene = SCENE_TWO;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_TWO && ELLAPSED_TIME < START_TIME_SCENE_THREE)
    {
        selectedScene = SCENE_THREE;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_THREE && ELLAPSED_TIME < START_TIME_SCENE_FOUR)
    {
        selectedScene = SCENE_FOUR;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_FOUR && ELLAPSED_TIME < START_TIME_SCENE_FIVE)
    {
        selectedScene = SCENE_SEVEN;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_FIVE && ELLAPSED_TIME < START_TIME_SCENE_SIX)
    {
        selectedScene = SCENE_SIX;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_SIX && ELLAPSED_TIME < START_TIME_SCENE_SEVEN)
    {
        selectedScene = SCENE_EIGHT;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_SEVEN && ELLAPSED_TIME < START_TIME_SCENE_EIGHT)
    {
        selectedScene = SCENE_NINE;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_EIGHT && ELLAPSED_TIME < START_TIME_SCENE_NINE)
    {
       selectedScene = SCENE_FIVE;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_NINE && ELLAPSED_TIME < START_TIME_SCENE_TEN)
    {
        //selectedScene = SCENE_TEN;
    }
    else if (ELLAPSED_TIME > START_TIME_SCENE_TEN && ELLAPSED_TIME < START_TIME_END_CREDITS)
    {
        //selectedScene = SCENE_TEN;
    }
    else if (ELLAPSED_TIME > START_TIME_END_CREDITS)
    {
        //selectedScene = SCENE_END_CREDITS;
    }
    // */

    // Track scene transitions to reset fade effects when scene becomes active
    static int previousScene = -1;
    if (selectedScene != previousScene) {
        // Reset and start fade in for the new scene
        initFadeEffect();
        startFadeIn(0.02f);
        
        // Special handling for end credits
        if (selectedScene == SCENE_END_CREDITS) {
            start_end_credits();
        }
        
        previousScene = selectedScene;
    }

    // for update scene
    switch(selectedScene)
    {
        case SCENE_OPENING:
            //update_opening();
            break;

        case SCENE_END_CREDITS:
            //update_end_credits();
            break;

        case SCENE_ONE:
            update_scene_1();
            break;
        case SCENE_TWO:
            update_scene_2();
            break;
        case SCENE_THREE:
            update_scene_3();
            break;
        case SCENE_FOUR:
            update_scene_4();
            break;
        case SCENE_FIVE:
            update_scene_5();
            break;
        case SCENE_SIX:
            update_scene_6();
            break;
        case SCENE_SEVEN:
            update_scene_7();
            break;
        case SCENE_EIGHT:
            update_scene_8();
            break;
        case SCENE_NINE:
            update_scene_9();
            break;
        case SCENE_TEN:
            update_scene_10();
            break;
        default:
            break;
    }
    
}

void uninitialize(void)
{
    // function delcarations
    void toggleFullScreen(void);
    // code

    // Cleanup scene linked list
    cleanupSceneList();

    uninitialize_opening();
    uninitialize_end_credits();

    // delete timer 
    if(ptrTimer)
    {
        sdkStartTimer(&ptrTimer);
        sdkDeleteTimer(&ptrTimer);
        ptrTimer = NULL;
    }
    // if user is exiting in fullscreen then restore screen back to normal
    if (gbFullScreen == TRUE)
    {
        toggleFullScreen();
        gbFullScreen = FALSE;
    }

    
    // make hdc as current context by realsing rendring context as current context
    if (wglGetCurrentContext() == ghrc)
    {
        wglMakeCurrent(NULL, NULL);
    }

    // delete the rendaring context
    if (ghrc)
    {
        wglDeleteContext(ghrc);
        ghrc = NULL;
    }

    // Release the DC
    if (ghdc)
    {
        ReleaseDC(ghwnd, ghdc);
        ghdc = NULL;
    }

    // destroy window
    if (ghwnd)
    {
        DestroyWindow(ghwnd);
        ghwnd = NULL;
    }

    // close the file
    if (gpFile)
    {
        fprintf(gpFile, "Program terminated successfully");
        fclose(gpFile);
        gpFile = NULL;
    }
}
