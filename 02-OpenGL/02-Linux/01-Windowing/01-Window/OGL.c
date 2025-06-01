// first window in x11

// Std Header Files
#include <stdio.h>  // printf
#include <stdlib.h> // for exit
#include <memory.h> // for memset

// Xlib Header Files
#include <X11/Xlib.h>   // Xlib APIs
#include <X11/Xutil.h>  // 

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// Global variables
Display *gpDisplay = NULL;  // 77 members struct, interface between Xserver and Xclient
XVisualInfo visualInfo; // X11's gpu device context
Window window;  // window object
Colormap colormap;  // hardware ds

// Global functions

int main(void)
{
    // local variables
    int defaultScreen;
    int defaultDepth;

    // function declarations
    void uninitialize(void);

    // code
    gpDisplay = XOpenDisplay(NULL);

    if(gpDisplay == NULL)
    {
        pritnf("XOpenDisplay failed to connect with the XServer \n");
        exit(1);
    }

    // create the default screen object
    defaultScreen = XDefaultScreen(gpDisplay);

    // get default depth
    defaultDepth = XDefaultDepth(gpDisplay, defaultScreen);

    // Get Visual Info
    

    return 0;
}

