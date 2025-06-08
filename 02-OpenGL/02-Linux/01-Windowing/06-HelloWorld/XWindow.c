// Standard Header Files
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

// XLib Header Files
#include <X11/Xlib.h>
#include <X11/Xutil.h>  // for visualInfo and related API
#include <X11/XKBlib.h> // for keyboard related XLib API's function

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// Global variables
Display *gpDisplay = NULL;
Window window;
Colormap colormap; // ot should be free though it is a structure
XVisualInfo visualInfo;
Bool bFullscreen = False;
char LogFileName[] = "Log.txt";
FILE *gpFile = NULL;

int main(void)
{
    // Function Declaration
    void toggleFullscreen(void);
    void uninitialize(void);

    // variable declaration
    int defaultScreen;
    int defaultDepth;
    Status status;
    XSetWindowAttributes windowAttributes;
    Atom windowManagerDeleteAtom;
    XEvent event;
    Screen *screen = NULL;
    int screenWidth, screenHeight;
    KeySym keySym; // keySymbol
    char keys[26]; // Although we need only 0th index, conventionally the array size is equal to the size of alphabets ethier capital or small or both

    // hello world variables
    static XFontStruct *pFontStruct = NULL;
    static int winWidth, winHeight;
    static GC gc; // graphics context
    XGCValues gcValues;
    XColor color;
    int strLength;
    int strWidth;
    int fontHeight;
    char str[] = "Hello World!!!";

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

    memset((void *)&visualInfo, 0, sizeof(XVisualInfo));

    // Get Visual Info
    status = XMatchVisualInfo(gpDisplay, defaultScreen, defaultDepth, TrueColor, &visualInfo);
    if (status == 0)
    {
        fprintf(gpFile, "XMatchVisualInfo Failed");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Set Window Attributes(Properties)
    memset((void *)&windowAttributes, 0, sizeof(XSetWindowAttributes));

    windowAttributes.border_pixel = 0; // default de
    windowAttributes.background_pixmap = 0;
    windowAttributes.background_pixel = XBlackPixel(gpDisplay, visualInfo.screen);
    windowAttributes.colormap = XCreateColormap(gpDisplay,
                                                XRootWindow(gpDisplay, visualInfo.screen),
                                                visualInfo.visual,
                                                AllocNone);
    windowAttributes.event_mask = KeyPressMask | ButtonPressMask | FocusChangeMask | StructureNotifyMask | ExposureMask; // PointerMotionMask is for WM_MOSUSEMOVE, VisibilityChangeMask for hide and show window

    // Create the window
    window = XCreateWindow(gpDisplay,
                           XRootWindow(gpDisplay, visualInfo.screen), 0, 0, WIN_WIDTH, WIN_HEIGHT, 0, visualInfo.depth, InputOutput, visualInfo.visual, CWBorderPixel | CWBackPixel | CWEventMask | CWColormap, &windowAttributes

    );

    if (!window)
    {
        fprintf(gpFile, "XCreateWindowFailed");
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
    screen = XScreenOfDisplay(gpDisplay, visualInfo.screen);
    screenWidth = XWidthOfScreen(screen);
    screenHeight = XHeightOfScreen(screen);
    XMoveWindow(gpDisplay, window, screenWidth / 2 - WIN_WIDTH / 2, screenHeight / 2 - WIN_HEIGHT / 2);

    // Message Loop
    while (1)
    {
        XNextEvent(gpDisplay, &event); // getmessage
        switch (event.type)
        {

        // WM_CREATE
        case MapNotify:
            pFontStruct = XLoadQueryFont(gpDisplay, "FIXED");
            break;

        case FocusIn:
            break;

        case FocusOut:
            break;

        // WM_SIZE
        case ConfigureNotify:

            winWidth = event.xconfigure.width;
            winHeight = event.xconfigure.height;

            break;

        case KeyPress:
            // For Escape Key
            keySym = XkbKeycodeToKeysym(gpDisplay, event.xkey.keycode, 0, 0);
            switch (keySym)
            {
            case XK_Escape:
                // free font
                XUnloadFont(gpDisplay, pFontStruct->fid);
                XFreeGC(gpDisplay, gc);
                
                uninitialize();
                exit(EXIT_SUCCESS);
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
            
            // Create Graphics Context 
            gc = XCreateGC(gpDisplay, window, False, &gcValues);

            // set font
            XSetFont(gpDisplay, gc, pFontStruct->fid);  // fid  = font id

            // Get green color for text
            XAllocNamedColor(gpDisplay, colormap, "green", &color, &color);

            // Set color in GC
            XSetForeground(gpDisplay, gc, color.pixel);

            // Find the length of string
            strLength = strlen(str);

            // Find width of string
            strWidth = XTextWidth(pFontStruct, str, strLength);

            // Find font height
            fontHeight = pFontStruct -> ascent + pFontStruct -> descent;

            // Draw Text
            XDrawString(gpDisplay, window, gc, winWidth/2 - strWidth/2, winHeight/2 - fontHeight/2, str, strLength);

            break;

        case 33: // WM_DESTROY 33
            
            // free font
            XUnloadFont(gpDisplay, pFontStruct->fid);
            XFreeGC(gpDisplay, gc);
            
            uninitialize();
            exit(EXIT_SUCCESS);
            break;

        default:
            break;
        }
    }

    uninitialize();
    return (0);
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
               XRootWindow(gpDisplay, visualInfo.screen),
               False,
               SubstructureNotifyMask,
               &event);
}

void uninitialize(void)
{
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
