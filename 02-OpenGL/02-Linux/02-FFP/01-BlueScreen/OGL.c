// Standard Header Files
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

// XLib Header Files
#include <X11/Xlib.h>
#include <X11/Xutil.h>  // for visualInfo and related API
#include <X11/XKBlib.h> // for keyboard related XLib API's function

// OpenGL related header files
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glx.h>

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// Global variables
Display *gpDisplay = NULL;
Window window;
Colormap colormap; // ot should be free though it is a structure
XVisualInfo *visualInfo = NULL;
Bool bFullscreen = False;
char LogFileName[] = "Log.txt";
FILE *gpFile = NULL;
Bool bActiveWindow = False;

// OpenGL related variables
GLXContext glxContext = NULL;

int main(void)
{
    // Function Declaration
    void toggleFullscreen(void);
    void uninitialize(void);
    int initialize(void);
    void resize(int, int);
    void display(void);
    void update(void);

    // variable declaration
    int defaultScreen;
    int defaultDepth;
    XSetWindowAttributes windowAttributes;
    Atom windowManagerDeleteAtom;
    XEvent event;
    Screen *screen = NULL;
    int screenWidth, screenHeight;
    KeySym keySym;                                                                                                                             // keySymbol
    char keys[26];                                                                                                                             // Although we need only 0th index, conventionally the array size is equal to the size of alphabets ethier capital or small or both
    int framebufferAttributes[] = {GLX_DOUBLEBUFFER, GLX_RGBA, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8, GLX_ALPHA_SIZE, 8, None}; // property array must be terminated by 0 or None in X11

    Bool bDone = False;

    // code

    // create log filelength
    gpFile = fopen(LogFileName, "w");

    if (gpFile == NULL)
    {
        printf("Log File Creation Failed. \n");

        uninitialize();
        exit(EXIT_SUCCESS);
    }
    else
    {
        fprintf(gpFile, "Program Started Successfully \n");
    }

    gpDisplay = XOpenDisplay(NULL); // XLib API like getStockObject was 1st // xClient connects to xServer step1 // give command echo $DISPLAY answer should be 0:0
    if (gpDisplay == NULL)
    {
        fprintf(gpFile, "XOpenDsiplay falied to connect with the XServer.\n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Create the default screen object
    defaultScreen = XDefaultScreen(gpDisplay); // default number de screen cha

    // Get default depth
    defaultDepth = XDefaultDepth(gpDisplay, defaultScreen);

    visualInfo = glXChooseVisual(gpDisplay, defaultScreen, framebufferAttributes);
    if (visualInfo == None)
    {
        fprintf(gpFile, "glXChooseVisual Failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Set Window Attributes(Properties)
    memset((void *)&windowAttributes, 0, sizeof(XSetWindowAttributes));

    windowAttributes.border_pixel = 0; // default de
    windowAttributes.background_pixmap = 0;
    windowAttributes.background_pixel = XBlackPixel(gpDisplay, visualInfo->screen);
    windowAttributes.colormap = XCreateColormap(gpDisplay,
                                                XRootWindow(gpDisplay, visualInfo->screen),
                                                visualInfo->visual,
                                                AllocNone);
    windowAttributes.event_mask = KeyPressMask | ButtonPressMask | FocusChangeMask | StructureNotifyMask | ExposureMask; // PointerMotionMask is for WM_MOSUSEMOVE, VisibilityChangeMask for hide and show window
    // Create the window
    window = XCreateWindow(
        gpDisplay,
        XRootWindow(gpDisplay, visualInfo->screen), 0, 0, WIN_WIDTH, WIN_HEIGHT, 0, visualInfo->depth, InputOutput, visualInfo->visual, CWBorderPixel | CWBackPixel | CWEventMask | CWColormap, &windowAttributes

    );

    if (!window)
    {
        fprintf(gpFile, "XCreateWindowFailed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Create Atom for Window Manager to Destory the Window
    windowManagerDeleteAtom = XInternAtom(gpDisplay, "WM_DELETE_WINDOW", True); // true jevha alwaya tayar kar
    XSetWMProtocols(gpDisplay, window, &windowManagerDeleteAtom, 1);

    // Set Window Title
    XStoreName(gpDisplay, window, "Yashraj-Gaikwad-XWindow");

    // Map the window to show it
    XMapWindow(gpDisplay, window);

    // Centering of Window
    screen = XScreenOfDisplay(gpDisplay, visualInfo->screen);
    screenWidth = XWidthOfScreen(screen);
    screenHeight = XHeightOfScreen(screen);
    XMoveWindow(gpDisplay, window, screenWidth / 2 - WIN_WIDTH / 2, screenHeight / 2 - WIN_HEIGHT / 2);

    // initialize
    int iResult = initialize();
    if (iResult == -1)
    {
        fprintf(gpFile, "Initialize Failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Game Loop
    while (bDone == False)
    {
        // returns pending events from msg queue
        while (XPending(gpDisplay))
        {
            XNextEvent(gpDisplay, &event); // getmessage
            switch (event.type)
            {
            case MapNotify:
                break;
            // WM_SETFOCUS
            case FocusIn:
                bActiveWindow = True;
                break;
            // WM_KILLFOCUS
            case FocusOut:
                bActiveWindow = False;
                break;
            case ConfigureNotify:
                resize(event.xconfigure.width, event.xconfigure.height);
                break;

            case KeyPress:
                // For Escape Key
                keySym = XkbKeycodeToKeysym(gpDisplay, event.xkey.keycode, 0, 0);
                switch (keySym)
                {
                case XK_Escape:
                    bDone = True;
                    break;

                default:
                    break;
                }

                // For Alphabetic Keypress
                XLookupString(&event.xkey, keys, sizeof(keys), NULL, NULL);
                switch (keys[0])
                {
                case 'F':
                case 'f':
                    if (bFullscreen == False)
                    {
                        toggleFullscreen();
                        bFullscreen = True;
                    }
                    else
                    {
                        toggleFullscreen();
                        bFullscreen = False;
                    }
                    break;

                default:
                    break;
                }
                break;

            case ButtonPress:
                break;
            
            // WM_PAINT
            case Expose:
                break;

            case 33: // WM_DESTROY 33
                bDone = True;
                break;

            default:
                break;
            }

        }
        // Rendering
        if(bActiveWindow == True)
        {
            display();
            update();
        }
        

    }

    uninitialize();
    return (0);
}

int initialize(void)
{
    // code
    glxContext = glXCreateContext(gpDisplay, visualInfo, NULL, True);

    if(glxContext == NULL)
    {
        fprintf(gpFile, "glXCreateContext Failed. \n");
        exit(EXIT_FAILURE);
    }

    glXMakeCurrent(gpDisplay, window, glxContext);
    
    // Depth

    // clear color
    glClearColor(0.0f, 0.0f, 1.0f, 1.0f);

    return 0;
}

void resize(int width, int height)
{
    // code
    if(height <= 0)
    {
        height = 1;
    }

    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
}

void display(void)
{
    // code
    glClear(GL_COLOR_BUFFER_BIT);

    glXSwapBuffers(gpDisplay, window);
}

void update(void)
{
    // code
}

void toggleFullscreen(void)
{
    // variable declaration

    // code
    Atom windowManagerNormalStateAtom = XInternAtom(gpDisplay, "_NET_WM_STATE", False); // false asel tar tyar kar nhai tar nahi
    Atom windowManagerFullscreenStateAtom = XInternAtom(gpDisplay, "_NET_WM_STATE_FULLSCREEN", False);

    XEvent event;
    memset((void *)&event, 0x00, sizeof(XEvent));

    event.type = ClientMessage;
    event.xclient.window = window;
    event.xclient.message_type = windowManagerNormalStateAtom;
    event.xclient.format = 32;
    event.xclient.data.l[0] = bFullscreen ? 0 : 1; // union ahe/
    event.xclient.data.l[1] = windowManagerFullscreenStateAtom;

    // Send Above Event To X Server
    XSendEvent(gpDisplay,
               XRootWindow(gpDisplay, visualInfo->screen),
               False,
               SubstructureNotifyMask,
               &event);
}

void uninitialize(void)
{
    GLXContext currentContext = glXGetCurrentContext();

    if(currentContext && currentContext == glxContext)
    {
        glXMakeCurrent(gpDisplay, 0, 0);
    }

    if(glxContext)
    {
        glXDestroyContext(gpDisplay, glxContext);
        glxContext = NULL;
    }

    if(visualInfo)
    {
        free(visualInfo);
        visualInfo = NULL;
    }
    

    // Close the file
    if (gpFile)
    {
        fprintf(gpFile, "Program Exited Successfully \n");

        fclose(gpFile);
        gpFile = NULL;
    }

    if (window)
    {
        XDestroyWindow(gpDisplay, window);
    }

    if (colormap)
    {
        XFreeColormap(gpDisplay, colormap);
    }

    if (gpDisplay)
    {
        XCloseDisplay(gpDisplay);
        gpDisplay = NULL;
    }
}

/*
command prompt:
gcc -c -o XWindow.o XWindow.c
gcc -o XWindow XWindow.o -lX11
gcc ./XWindow

*/
