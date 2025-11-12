// first window in x11

// Std Header Files
#include <stdio.h>	// printf
#include <stdlib.h> // for exit
#include <memory.h> // for memset

// Xlib Header Files
#include <X11/Xlib.h>  // Xlib APIs
#include <X11/Xutil.h> //

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// Global variables
Display *gpDisplay = NULL; // 77 members struct, interface between Xserver and Xclient
XVisualInfo visualInfo;	   // X11's gpu device context
Window window;			   // window object
Colormap colormap;		   // hardware ds, should be global and freeded later tho it is a struct object
Screen *screen = NULL;

int screenWidth, screenHeight = 0;

// Global functions

int main(void)
{
	// local variables
	int defaultScreen;
	int defaultDepth;
	Status status;
	Atom windowManagerDeleteAtom;
	XEvent event;

	// function declarations
	void uninitialize(void);

	// code

	// Display Connection
	gpDisplay = XOpenDisplay(NULL);

	// error checking
	if (gpDisplay == NULL)
	{
		printf("XOpenDisplay failed to connect with the XServer \n");
		exit(EXIT_FAILURE);
	}

	// create the default screen object
	defaultScreen = XDefaultScreen(gpDisplay);

	// get default depth
	defaultDepth = XDefaultDepth(gpDisplay, defaultScreen);

	// Initialze struct to 0
	memset((void *)&visualInfo, 0, sizeof(XVisualInfo));

	// Get Visual Info
	// X11's Pixel Format Descriptor
	// TrueColor = 32bit color = r,g,b,a
	status = XMatchVisualInfo(gpDisplay, defaultScreen, defaultDepth, TrueColor, &visualInfo);

	// visual info also gives us screen which is same as default Screen

	// error checking
	if (status == 0)
	{
		printf("XMatchVisualInfo Failed. \n");
		uninitialize();
		exit(EXIT_FAILURE);
	}

	// Set window attributes
	XSetWindowAttributes(windowAttributes);

	// Initialize to 0
	memset((void *)&windowAttributes, 0, sizeof(XSetWindowAttributes));

	// set window attributes
	windowAttributes.border_pixel = 0;																								 // default
	windowAttributes.background_pixmap = 0;																							 // no background, color, PPM = portable pix map
	windowAttributes.background_pixel = XBlackPixel(gpDisplay, visualInfo.screen);													 // black color
	windowAttributes.colormap = XCreateColormap(gpDisplay, XRootWindow(gpDisplay, visualInfo.screen), visualInfo.visual, AllocNone); // color map

	// store colormap
	colormap = windowAttributes.colormap;

	// create window
	window = XCreateWindow(gpDisplay,
						   XRootWindow(gpDisplay, visualInfo.screen),
						   0, // x, later center window
						   0, // y
						   WIN_WIDTH,
						   WIN_HEIGHT,
						   0, // border width default
						   visualInfo.depth,
						   InputOutput,											   // IO
						   visualInfo.visual,									   // gpu info
						   CWBorderPixel | CWBackPixel | CWEventMask | CWColormap, // Macros
						   &windowAttributes);

	// error checking
	if (!window)
	{
		printf("XCreateWindow() failed. \n");
		uninitialize();
		exit(EXIT_FAILURE);
	}

	// Create Atom for window manager to destroy the window
	// XProtocol
	// WM = Window Manager
	// Xlib's True
	windowManagerDeleteAtom = XInternAtom(gpDisplay, "WM_DELETE_WINDOW", True);

	// WM protocol
	XSetWMProtocols(gpDisplay, window, &windowManagerDeleteAtom, 1);

	// map the window to show it, show window in memory
	XMapWindow(gpDisplay, window);

	// Set Window Title
	XStoreName(gpDisplay, window, "Yashraj-Gaikwad-XWindow");

	// Set Event Mask
	// windowAttributes.event_mask
	// XSelectInput(event_mask)

	XSelectInput(gpDisplay, window, KeyPressMask | ButtonPressMask | FocusChangeMask | StructureNotifyMask | ExposureMask);

	// PointerMotionMask == WM_MOVE
	// VisibilityChangeMask = Hide window
	// KeyPressMask == WM_KEYDOWN

	// Centering of window
	screen = XScreenOfDisplay(gpDisplay, visualInfo.screen);

	screenWidth = XWidthOfScreen(screen);
	screenHeight = XHeightOfScreen(screen);

	XMoveWindow(gpDisplay, window, (screenWidth/2) - (WIN_WIDTH/2), (screenHeight/2) - (WIN_HEIGHT/2));
	
	// Message Loop
	while (1)
	{
		XNextEvent(gpDisplay, &event); // getmsg()

		// wndproc inside msg loop
		// event struct is of 33 members
		switch (event.type)
		{
		
		case MapNotify:			
			printf("MapNotify Event is received. \n");
		break;
		
		case FocusIn:
			printf("Window got focused. \n");
		break;
		
		case FocusOut:
			printf("Window lost focused. \n");
		break;
		
		case ConfigureNotify:
			printf("Window is resized. \n");
		break;
		
		case KeyPress:
			printf("Key is pressed. \n");
		break;
		
		case ButtonPress:
			
			// event = 33 members union = 31 structs
			switch(event.xbutton.button)
			{
				case 1:
				printf("Left Mouse Button is clicked. \n");
				break;

				case 2:
				printf("Middle Mouse Button is clicked. \n");
				break;
				
				case 3:
				printf("Right Mouse Button is clicked. \n");
				break;

				case 4:
				printf("Middle Mouse Button is scrolled up. \n");
				break;
				
				case 5:
				printf("Middle Mouse Button is scrolled down. \n");
				break;
				
				default:
				break;
			}

		break;
		
		// WM_PAINT
		case Expose:

		break;

		case 33: // WM_DESTROY, Atom specific, window manager neutral

			uninitialize();
			exit(EXIT_SUCCESS);

			break;
		
		default:
			break;
		}
	}

	// Exit program
	uninitialize();

	return 0;
}

void uninitialize(void)
{
	// code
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
