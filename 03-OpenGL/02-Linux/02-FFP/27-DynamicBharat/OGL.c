// ======================================================================================================
// Required Header Files
// ======================================================================================================

// Standard C Library Header Files
#include <stdio.h>  // For standard input/output functions (e.g., fopen, fprintf, printf)
#include <stdlib.h> // For general utility functions (e.g., exit, malloc, free)
#include <memory.h> // For memory manipulation functions (e.g., memset)
#include <math.h>

// XLib (X Window System Library) Header Files
#include <X11/Xlib.h>   // Core Xlib functions for display connection, window management, events.
#include <X11/Xutil.h>  // Contains utility functions and data structures like XVisualInfo (important for OpenGL).
#include <X11/XKBlib.h> // Provides functions for keyboard control within X (e.g., XkbKeycodeToKeysym).
#include <X11/Xatom.h>  // For X atoms, used in window manager communication (e.g., WM_DELETE_WINDOW).

// OpenGL Related Header Files
#include <GL/gl.h>  // Core OpenGL API functions (e.g., glClearColor, glViewport, glClear).
#include <GL/glu.h> // OpenGL Utility Library (GLU) - provides helpful functions (e.g., for perspective), though not extensively used here.
#include <GL/glx.h> // OpenGL X Extension - critical for integrating OpenGL rendering with X Window System.

// OpenAL Related Header Files
#include <AL/alut.h>

// OpenAL related variables
ALuint error;
ALuint audioBuffer;
ALuint audioSource;


// ======================================================================================================
// Macros
// ======================================================================================================
#define _USE_MATH_DEFINES
#define WIN_WIDTH 800  // Initial width of the application window.
#define WIN_HEIGHT 600 // Initial height of the application window.

// ======================================================================================================
// Global Variables
// ======================================================================================================

// XLib related global variables
Display *gpDisplay = NULL;      // Pointer to the X server connection. All Xlib operations need this.
Window window;                  // The ID of our application window, the primary drawing surface.
Colormap colormap;              // The colormap associated with our window's visual. Manages color representation.
XVisualInfo *visualInfo = NULL; // Stores information about the chosen X visual (depth, visual ID, etc.). Essential for GLX.
Bool bFullscreen = False;       // Flag to track the current fullscreen state of the window.
char LogFileName[] = "Log.txt"; // The name of the file used for logging messages.
FILE *gpFile = NULL;            // File pointer to the log file.
Bool bActiveWindow = False;     // Flag indicating if the window currently has keyboard/mouse focus.

// OpenGL related global variables
GLXContext glxContext = NULL; // The OpenGL rendering context. This holds the state for OpenGL commands.

// Window dimensions, updated during resize events for proper drawing calculations.
int currentWinWidth = WIN_WIDTH;
int currentWinHeight = WIN_HEIGHT;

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

GLfloat animatePlane1 = -30.5f; // white
GLfloat animatePlane2 = -21.0f; // orange
GLfloat animatePlane3 = -21.0f; // green

GLfloat blendB = 0.0f; // Start at 0 (invisible), animate to 1 (fully visible)
GLfloat blendH = 0.0f;
GLfloat blendA1 = 0.0f;
GLfloat blendR = 0.0f;
GLfloat blendA2 = 0.0f;
GLfloat blendT = 0.0f;

// PLane 2 Points Top Orange
GLfloat plane2_P0[2] = {-7.0f, 7.0f};  // Start point (off-screen left)
GLfloat plane2_P1[2] = {-3.5f, 0.6f}; // Control point 1 (pulls up)
GLfloat plane2_P2[2] = {3.5f, 0.6f}; // Control point 2 (pulls up)
GLfloat plane2_P3[2] = {7.0f, 7.0f}; // End point (off-screen right)

GLfloat plane2_C1[2] = {-7.0f, 0.6f}; // Example control
GLfloat plane2_C2[2] = {7.0f, 0.6f}; // Example control
	
// PLane 3 Points Bottom Green
GLfloat plane3_P0[2] = {-7.0f, -7.0f};  // Start point (off-screen left)
GLfloat plane3_P1[2] = {-3.5f, -1.4f}; // Control point 1 (pulls up)
GLfloat plane3_P2[2] = {3.5f, -1.4f}; // Control point 2 (pulls up)
GLfloat plane3_P3[2] = {7.0f, -7.0f}; // End point (off-screen right)

GLfloat plane3_C1[2] = {-7.0f, -1.4f};  
GLfloat plane3_C2[2] = {7.0f, -1.4f}; 

void drawBezierCurve(GLfloat P0[2], GLfloat P1[2], GLfloat P2[2], GLfloat P3[2], int segments);
void drawFighterPlane1();
void drawFighterPlane2();
void drawFighterPlane3();
void drawIAFInsignia(float cx, float cy, float cz, float radius);

// ======================================================================================================
// Function Declarations (Prototypes) - Tell the compiler about functions defined later in the file.
// ======================================================================================================
// These are declared globally so they are visible to all other functions.
void toggleFullscreen(void); // Toggles the window between fullscreen and windowed mode.
void uninitialize(void);     // Cleans up all allocated resources before exiting the program.
int initialize(void);        // Sets up the X11 window and OpenGL rendering context.
void resize(int, int);       // Handles window resizing events and updates OpenGL viewport.
void display(void);          // Contains the OpenGL and X11 2D drawing commands for a single frame.
void update(void);           // Placeholder for animation or game logic that updates scene state.

// ======================================================================================================
// main() Function - The Entry Point of the Application
// ======================================================================================================
int main(void)
{
    // Local variable declarations for the main function
    int defaultScreen;                     // Default screen number of the X display.
    int defaultDepth;                      // Default color depth of the X display.
    XSetWindowAttributes windowAttributes; // Structure to define window properties like background, events, colormap.
    Atom windowManagerDeleteAtom;          // An X atom for the "WM_DELETE_WINDOW" protocol.
    XEvent event;                          // A union to hold various types of X events (keyboard, mouse, window, etc.).
    Screen *screen = NULL;                 // Pointer to the Screen object for screen dimensions.
    int screenWidth, screenHeight;         // Dimensions of the screen.
    KeySym keySym;                         // KeySym is a standard symbol for a key (e.g., XK_Escape).
    char keys[26];                         // Buffer to store ASCII representation of pressed keys (e.g., 'f', 'F').

    // Attributes array for GLX to choose a suitable OpenGL visual (framebuffer configuration).
    int framebufferAttributes[] = {
        GLX_DOUBLEBUFFER,   // Request double buffering for smooth animations (drawing to back buffer, then swapping).
        GLX_RGBA,           // Request RGBA color mode (Red, Green, Blue, Alpha components).
        GLX_RED_SIZE, 8,    // Request 8 bits for the Red color component.
        GLX_GREEN_SIZE, 8,  // Request 8 bits for the Green color component.
        GLX_BLUE_SIZE, 8,   // Request 8 bits for the Blue color component.
        GLX_ALPHA_SIZE, 8,  // Request 8 bits for the Alpha (transparency) component.
        GLX_DEPTH_SIZE, 24, // For 3d depth buffer
        None                // This marks the end of the attribute list.
    };

    Bool bDone = False; // Loop control flag; set to True to exit the main event loop.

    // --- Application Initialization ---

    // 1. Create Log File
    gpFile = fopen(LogFileName, "w"); // Open "Log.txt" in write mode.
    if (gpFile == NULL)               // Check if file creation failed.
    {
        printf("Log File Creation Failed. \n");
        // In case of log file failure, attempt minimal cleanup and exit.
        uninitialize();
        exit(EXIT_SUCCESS); // Exit with success code, as program itself may be okay even without log.
    }
    else
    {
        fprintf(gpFile, "Program Started Successfully \n"); // Write initial message to log.
    }

    // 2. Connect to X Server
    gpDisplay = XOpenDisplay(NULL); // Connects to the default X server (specified by DISPLAY environment variable).
    if (gpDisplay == NULL)          // Check if connection failed.
    {
        fprintf(gpFile, "XOpenDisplay failed to connect with the XServer.\n");
        uninitialize();     // Clean up resources.
        exit(EXIT_FAILURE); // Exit with failure code.
    }

    // 3. Get Default Screen and Depth Information
    defaultScreen = XDefaultScreen(gpDisplay);              // Get the identifier for the default screen.
    defaultDepth = XDefaultDepth(gpDisplay, defaultScreen); // Get the default color depth for that screen.

    // 4. Choose an OpenGL-compatible Visual
    // This function finds an XVisualInfo that matches the requested framebuffer attributes.
    visualInfo = glXChooseVisual(gpDisplay, defaultScreen, framebufferAttributes);
    if (visualInfo == None) // glXChooseVisual returns NULL (or None, which is 0) if no suitable visual is found.
    {
        fprintf(gpFile, "glXChooseVisual Failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // 5. Set Window Attributes (Properties)
    memset((void *)&windowAttributes, 0, sizeof(XSetWindowAttributes)); // Clear the windowAttributes structure to all zeros.

    windowAttributes.border_pixel = 0;      // Set border color to 0 (usually black).
    windowAttributes.background_pixmap = 0; // No background pixmap used.
    // Set background color to black using the X server's black pixel value.
    windowAttributes.background_pixel = XBlackPixel(gpDisplay, visualInfo->screen);

    // FIX: Assign the created colormap to the global 'colormap' variable.
    // Create a colormap for the window based on the chosen visual.
    colormap = XCreateColormap(gpDisplay,
                               XRootWindow(gpDisplay, visualInfo->screen), // Root window is the parent.
                               visualInfo->visual,                         // The visual chosen by GLX.
                               AllocNone);                                 // Colormap allocation strategy (AllocNone for read-only cells).
    // Now assign the created colormap to the window attributes.
    windowAttributes.colormap = colormap;

    // Define which types of events the window will respond to.
    windowAttributes.event_mask = KeyPressMask |        // Respond to keyboard key presses.
                                  ButtonPressMask |     // Respond to mouse button presses.
                                  FocusChangeMask |     // Respond to window gaining/losing focus.
                                  StructureNotifyMask | // Respond to window resizing/moving (ConfigureNotify).
                                  ExposureMask;         // Respond to window needing redrawing (Expose).

    // 6. Create the Window
    window = XCreateWindow(
        gpDisplay,                                              // The display connection.
        XRootWindow(gpDisplay, visualInfo->screen),             // The parent window (desktop background).
        0, 0,                                                   // Initial X, Y position (top-left corner).
        WIN_WIDTH, WIN_HEIGHT,                                  // Initial width and height of the window.
        0,                                                      // Border width (set to 0 for no border).
        visualInfo->depth,                                      // The depth of the window (from the chosen visual).
        InputOutput,                                            // Window class (allows input and output).
        visualInfo->visual,                                     // The visual to use for the window.
        CWBorderPixel | CWBackPixel | CWEventMask | CWColormap, // A mask indicating which attributes from windowAttributes are valid.
        &windowAttributes                                       // Pointer to the filled XSetWindowAttributes structure.
    );

    if (!window) // Check if window creation failed.
    {
        fprintf(gpFile, "XCreateWindow Failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // 7. Set Up Window Manager Delete Protocol (for closing window with 'X' button)
    // XInternAtom gets the Atom (unique identifier) for a string, here "WM_DELETE_WINDOW".
    windowManagerDeleteAtom = XInternAtom(gpDisplay, "WM_DELETE_WINDOW", True);
    // XSetWMProtocols tells the window manager that our window supports this protocol.
    XSetWMProtocols(gpDisplay, window, &windowManagerDeleteAtom, 1);

    // 8. Set Window Title
    XStoreName(gpDisplay, window, "Yashraj-Gaikwad-XWindow");

    // 9. Map (Show) the Window
    XMapWindow(gpDisplay, window); // Makes the created window visible on the screen.

    // 10. Center the Window on the Screen
    screen = XScreenOfDisplay(gpDisplay, visualInfo->screen); // Get the Screen object for dimensions.
    screenWidth = XWidthOfScreen(screen);                     // Get total screen width.
    screenHeight = XHeightOfScreen(screen);                   // Get total screen height.
    // Move the window to the calculated center position.
    XMoveWindow(gpDisplay, window, screenWidth / 2 - WIN_WIDTH / 2, screenHeight / 2 - WIN_HEIGHT / 2);

    // Get initial window dimensions to ensure currentWinWidth/Height are correct from start.
    XWindowAttributes gwa;
    XGetWindowAttributes(gpDisplay, window, &gwa);
    currentWinWidth = gwa.width;
    currentWinHeight = gwa.height;

    // 11. Initialize OpenGL and X11 2D Drawing Components
    int iResult = initialize(); // Call our custom initialization function.
    if (iResult == -1)          // Check if initialization failed.
    {
        fprintf(gpFile, "Initialize Failed. \n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // --- Game Loop (Main Event Loop) ---
    // This loop continuously processes X events and renders frames.
    while (bDone == False)
    {
        // 12. Process Pending X Events
        // XPending checks if there are any events in the event queue without blocking.
        while (XPending(gpDisplay))
        {
            XNextEvent(gpDisplay, &event); // Get the next event from the queue. This call blocks if no events are present.
            switch (event.type)            // Handle different types of events.
            {
            case MapNotify: // Occurs when the window becomes visible (e.g., on first map).
                break;
            case FocusIn: // Occurs when the window gains keyboard focus.
                bActiveWindow = True;
                break;
            case FocusOut: // Occurs when the window loses keyboard focus.
                bActiveWindow = False;
                break;
            case ConfigureNotify: // Occurs when the window is resized or moved.
                // Call the resize function to update OpenGL viewport and window dimensions.
                resize(event.xconfigure.width, event.xconfigure.height);
                break;
            case KeyPress: // Occurs when a keyboard key is pressed.
                // Convert the X keycode to a standard KeySym (symbolic representation of the key).
                keySym = XkbKeycodeToKeysym(gpDisplay, event.xkey.keycode, 0, 0);
                switch (keySym)
                {
                case XK_Escape:   // If the Escape key is pressed.
                    bDone = True; // Set flag to exit the main loop.
                    break;
                default:
                    break;
                }

                // Get the ASCII representation of the pressed key.
                XLookupString(&event.xkey, keys, sizeof(keys), NULL, NULL);
                switch (keys[0])
                {
                case 'F':
                case 'f': // If 'F' or 'f' is pressed, toggle fullscreen.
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
            case ButtonPress: // Occurs when a mouse button is pressed.
                break;
            case Expose: // Occurs when part of the window needs to be redrawn (e.g., uncovered).
                // For continuous OpenGL rendering in a game loop, the 'display()' function
                // being called in the main loop is usually sufficient. XDrawString below
                // would also redraw on expose events since it's in display().
                break;
            case 33:          // ClientMessage event, specifically the WM_DELETE_WINDOW protocol (value 33).
                bDone = True; // Set flag to exit the main loop (user clicked close button).
                break;
            default:
                break;
            }
        }

        // 13. Rendering and Update
        if (bActiveWindow == True) // Only perform rendering and updates if the window has focus.
        {
            display(); // Call the display function to draw a frame.
            update();  // Call the update function for animation/game logic.
        }
    }

    // --- Application Shutdown ---
    uninitialize(); // Call the uninitialize function to clean up all resources.
    return (0);     // Exit the program with a success code.
}

// ======================================================================================================
// initialize() Function - Sets up OpenGL
// ======================================================================================================
int initialize(void)
{
    // function declarations
    void initializeAudio(void);

    // --- OpenGL Initialization ---

    // 1. Create OpenGL Rendering Context
    // glXCreateContext creates an OpenGL context.
    // gpDisplay: The display connection.
    // visualInfo: The chosen visual.
    // NULL: No shared context.
    // True: Request direct rendering if possible (better performance).
    glxContext = glXCreateContext(gpDisplay, visualInfo, NULL, True);

    if (glxContext == NULL) // Check if context creation failed.
    {
        fprintf(gpFile, "glXCreateContext Failed. \n");
        // Consider calling uninitialize() here for partial cleanup,
        // although main() will call it on exit.
        exit(EXIT_FAILURE); // Exit if critical OpenGL context cannot be created.
    }

    // 2. Make the OpenGL Context Current
    // glXMakeCurrent binds the OpenGL context to the specified window.
    // All subsequent OpenGL commands will operate on this context and draw to this window.
    glXMakeCurrent(gpDisplay, window, glxContext);

    // Depth Related Code
    glShadeModel(GL_SMOOTH);                           // Smooth rendering
    glClearDepth(1.0f);                                //
    glEnable(GL_DEPTH_TEST);                           //
    glDepthFunc(GL_LEQUAL);                            //
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // Nicest appreance for coorection
    glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 3. Set OpenGL Clear Color
    // Sets the color that glClear(GL_COLOR_BUFFER_BIT) will use (RGBA values).
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    initializeAudio();

    return 0; // Initialization successful.
}

void initializeAudio(void)
{
    // function declarations
    void uninitializeAudio(void);

    // code
    // Initialize ALUT
    alutInit(NULL, 0);

    error = alutGetError();
    if(error != ALUT_ERROR_NO_ERROR)
    {
        fprintf(gpFile, "alutInit() Failed. \n");
        uninitializeAudio();
        return;
    }

    // Create Audio Buffer from audio file
    audioBuffer = alutCreateBufferFromFile("Song.wav");

    if(audioBuffer == 0)
    {
        fprintf(gpFile, "alutCreateBufferFromFile() Failed. \n");
        uninitializeAudio();
        return;
    }

    // Create Audio Source
    alGenSources(1, &audioSource);

    if(audioSource == AL_NONE)
    {
        fprintf(gpFile, "alGenSources() Failed. \n");
        uninitializeAudio();
        return;
    }

    // Attach Audio Buffer to Source
    alSourcei(audioSource, AL_BUFFER, audioBuffer);

    // Set Source Properties
    alSourcef(audioSource, AL_PITCH, 1.0f);
    alSourcef(audioSource, AL_GAIN, 1.0f);
    alSource3f(audioSource, AL_POSITION, 0.0f, 0.0f, 0.0f);
    alSource3f(audioSource, AL_VELOCITY, 0.0f, 0.0f, 0.0f);
    alSourcei(audioSource, AL_LOOPING, AL_TRUE);

    // Play Audio
    alSourcePlay(audioSource);

}

void uninitializeAudio(void)
{
    // code
    ALint state;

    // get audio source state
    alGetSourcei(audioSource, AL_SOURCE_STATE, &state);

    if(state == AL_PLAYING)
    {
        // Stop Audio
        alSourceStop(audioSource);

    }
    
    // Delete Audio Source
    alDeleteSources(1, &audioSource);

    // Destroy Audio Buffer
    alDeleteBuffers(1, &audioBuffer);

    audioSource = 0;
    audioBuffer = 0;

    // Terminate ALUT
    alutExit();
}

// ======================================================================================================
// resize() Function - Handles Window Resizing
// ======================================================================================================
void resize(int width, int height)
{
    // Update global window dimensions for use in drawing text.
    currentWinWidth = width;
    currentWinHeight = height;

    // OpenGL Viewport Setup
    // Ensure height is not zero to prevent division by zero in OpenGL calculations.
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
    gluPerspective(45.0f,                            // FOV-Y = field of view
                   (GLfloat)width / (GLfloat)height, // aspect ration
                   0.1f,                             // near
                   100.0f);                          // far
}

// ======================================================================================================
// display() Function - Contains Drawing Commands for a Single Frame
// ======================================================================================================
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
    drawFighterPlane2();
    drawFighterPlane3();

    // drawBezierCurve(plane2_P0, plane2_P1, plane2_P2, plane2_P3, 100);  // 100 segments = smoother curve

    // swap the buffers
    glXSwapBuffers(gpDisplay, window);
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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);           // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);           // right bottom

    glEnd();

    // Draw - top
    // Set it to identity matrix
    glLoadIdentity();

    // glTranslatef(-3.2f, 0.5f, -8.0f);
    glTranslatef(animateB + 0.3f, 0.5f, -8.0f);

    glScalef(2.0f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 0.6f, 0.2f, blendB); // Orange
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

    glEnd();

    // Draw - middle
    // Set it to identity matrix
    glLoadIdentity();

    // glTranslatef(-3.2f, -0.4f, -8.0f);
    glTranslatef(animateB + 0.3f, -0.4f, -8.0f);

    glScalef(2.0f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendB); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

    glEnd();

    // Draw - bottom
    // Set it to identity matrix
    glLoadIdentity();

    // glTranslatef(-3.2f, -1.2f, -8.0f);
    glTranslatef(animateB + 0.3f, -1.2f, -8.0f);

    glScalef(2.0f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(0.2f, 0.8f, 0.0f);           // right top

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(-0.2f, 0.8f, 0.0f);          // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendB); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);           // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendH); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);           // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendH); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

    glEnd();

    // Draw | 2 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(-1.4f, -0.5f, -8.0f);

    glScalef(0.5f, 0.75f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

    glEnd();

    // Draw | 3 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(-1.4f, -1.8f, -8.0f);

    glScalef(0.5f, 2.0f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendH); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);           // right bottom

    glEnd();

    // Draw - middle
    // Set it to identity matrix
    glLoadIdentity();

    glTranslatef(-1.8f, -0.4f, -8.0f);

    glScalef(1.5f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendH); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glTranslatef(0.0f, -0.67f, -8.0f);

    glScalef(0.5f, 1.7f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 2 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(0.0f, -0.41f, -8.0f);

    glScalef(0.5f, 0.52f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 3 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(0.0f, -1.8f, -8.0f);

    glScalef(0.5f, 2.0f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);           // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);            // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 2 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(-0.8f, -0.41f, -8.0f);

    glScalef(0.5f, 0.52f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 3 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(-0.8f, -1.8f, -8.0f);

    glScalef(0.5f, 2.0f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);           // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendA1); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);            // right bottom

    glEnd();

    // Draw - middle
    // Set it to identity matrix
    glLoadIdentity();

    glTranslatef(-0.4f, -0.4f, -8.0f);

    glScalef(1.5f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA1); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw - top
    // Set it to identity matrix
    glLoadIdentity();

    glTranslatef(-0.4f, 0.5f, -8.0f);

    glScalef(1.5f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 0.6f, 0.2f, blendA1); // Orange
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);           // right bottom

    glEnd();

    // Draw - middle
    // Set it to identity matrix
    glLoadIdentity();

    // glTranslatef(1.0f, -0.49f, -8.0f);

    glTranslatef(animateR_X + 0.44f, animateR_Y + 0.04f, -8.0f);

    glScalef(1.7f, 0.60f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

    glEnd();

    // Draw - top
    // Set it to identity matrix
    glLoadIdentity();

    // glTranslatef(0.74f, 0.5f, -8.0f);

    glTranslatef(animateR_X + 0.34f, animateR_Y + 1.00f, -8.0f);

    glScalef(1.2f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendR); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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
    glVertex3f(-0.0f, 0.8f, 0.0f);       // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendR); // White
    glVertex3f(-0.4f, 0.8f, 0.0f);       // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
    glVertex3f(0.5f, 0.37f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendR); // Green
    glVertex3f(0.9f, 0.37f, 0.0f);          // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 2 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(1.7f, -0.41f, -8.0f);

    glScalef(0.5f, 0.52f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 3 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(1.7f, -1.8f, -8.0f);

    glScalef(0.5f, 2.0f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);           // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);            // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 2 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(2.5f, -0.5f, -8.0f);

    glScalef(0.5f, 0.75f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw | 3 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(2.5f, -1.8f, -8.0f);

    glScalef(0.5f, 2.0f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);           // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendA2); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);            // right bottom

    glEnd();

    // Draw - middle
    // Set it to identity matrix
    glLoadIdentity();

    glTranslatef(2.1f, -0.4f, -8.0f);

    glScalef(1.5f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendA2); // White
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

    glEnd();

    // Draw - top
    // Set it to identity matrix
    glLoadIdentity();

    glTranslatef(2.1f, 0.5f, -8.0f);

    glScalef(1.5f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
    glVertex3f(0.2f, 0.8f, 0.0f);         // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);        // left top

    glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
    glVertex3f(-0.2f, 0.4f, 0.0f);        // left bottom

    glColor4f(1.0f, 0.6f, 0.2f, blendA2); // Orange
    glVertex3f(0.2f, 0.4f, 0.0f);         // right bottom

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
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

    glEnd();

    // Draw | 2 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(3.5f, -0.5f, -8.0f);

    glScalef(0.5f, 0.75f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

    glEnd();

    // Draw | 3 left
    // Set it to identity matrix
    glLoadIdentity();

    // Translate Triangle backwards by z
    glTranslatef(3.5f, -1.8f, -8.0f);

    glScalef(0.5f, 2.0f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 1.0f, 1.0f, blendT); // White
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(0.07f, 0.53f, 0.03f, blendT); // Green
    glVertex3f(-0.2f, 0.4f, 0.0f);          // left bottom

    glColor4f(0.07f, 0.53f, 0.03f, blendT); // Green
    glVertex3f(0.2f, 0.4f, 0.0f);           // right bottom

    glEnd();

    // Draw - top
    // Set it to identity matrix
    glLoadIdentity();

    glTranslatef(3.5f, 0.5f, -8.0f);

    glScalef(2.5f, 0.5f, 1.0f);

    glBegin(GL_QUADS);

    glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
    glVertex3f(0.2f, 0.8f, 0.0f);        // right top

    glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
    glVertex3f(-0.2f, 0.8f, 0.0f);       // left top

    glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
    glVertex3f(-0.2f, 0.4f, 0.0f);       // left bottom

    glColor4f(1.0f, 0.6f, 0.2f, blendT); // Orange
    glVertex3f(0.2f, 0.4f, 0.0f);        // right bottom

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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    glTranslatef(plane_x, plane_y, -8.0f);  // 1. Move to plane center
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

    float t = animatePlane3 / 25.0f;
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
		plane_x = one_minus_u * one_minus_u * plane3_P0[0] +
				2 * one_minus_u * u * plane3_C1[0] +
				u * u * plane3_P1[0];

		plane_y = one_minus_u * one_minus_u * plane3_P0[1] +
				2 * one_minus_u * u * plane3_C1[1] +
				u * u * plane3_P1[1];

		// Derivative for angle
		dx = 2 * (one_minus_u) * (plane3_C1[0] - plane3_P0[0]) +
			2 * u * (plane3_P1[0] - plane3_C1[0]);
		dy = 2 * (one_minus_u) * (plane3_C1[1] - plane3_P0[1]) +
			2 * u * (plane3_P1[1] - plane3_C1[1]);
	}

	else if (t < t2)
	{
		float u = (t - t1) / (t2 - t1);

		// Position linear interpolation
		plane_x = plane3_P1[0] + u * (plane3_P2[0] - plane3_P1[0]);
		plane_y = plane3_P1[1] + u * (plane3_P2[1] - plane3_P1[1]);

		// Direction vector (constant along line)
		dx = plane3_P2[0] - plane3_P1[0];
		dy = plane3_P2[1] - plane3_P1[1];
	}
	else
	{
		float u = (t - t2) / (1 - t2);
		float one_minus_u = (1 - u);

		// Position (quadratic Bézier)
		plane_x = one_minus_u * one_minus_u * plane3_P2[0] +
				2 * one_minus_u * u * plane3_C2[0] +
				u * u * plane3_P3[0];

		plane_y = one_minus_u * one_minus_u * plane3_P2[1] +
				2 * one_minus_u * u * plane3_C2[1] +
				u * u * plane3_P3[1];

		// Derivative for angle
		dx = 2 * (one_minus_u) * (plane3_C2[0] - plane3_P2[0]) +
			2 * u * (plane3_P3[0] - plane3_C2[0]);
		dy = 2 * (one_minus_u) * (plane3_C2[1] - plane3_P2[1]) +
			2 * u * (plane3_P3[1] - plane3_C2[1]);
	}

	angle_rad = atan2(dy, dx);
	angle_deg = angle_rad * (180.0f / M_PI);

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

// ======================================================================================================
// update() Function - Placeholder for Animation/Game Logic
// ======================================================================================================
void update(void)
{
    if (animatePlane1 >= -2.0f && blendB <= 1.0f)
    {
        blendB += 0.01f;
    }

    if (animatePlane1 >= -1.5f && blendH <= 1.0f)
    {
        blendH += 0.01f;
    }

    if (animatePlane1 >= -0.5f && blendA1 <= 1.0f)
    {
        blendA1 += 0.01f;
    }

    if (animatePlane1 >= 2.0f && blendR <= 1.0f)
    {
        blendR += 0.01f;
    }

    if (animatePlane1 >= 3.5f && blendA2 <= 1.0f)
    {
        blendA2 += 0.01f;
    }

    if (animatePlane1 >= 4.0f && blendT <= 1.0f)
    {
        blendT += 0.01f;
    }

    animatePlane1 += 0.014f;
    if (animatePlane1 >= 25.0f)
    {
        animatePlane1 = 25.0f;
    }

    animatePlane2 += 0.015f;
    if (animatePlane2 >= 25.0f)
    {
        animatePlane2 = 25.0f;
    }

    animatePlane3 += 0.015f;
    if (animatePlane3 >= 25.0f)
    {
        animatePlane3 = 25.0f;
    }

    animateB += 0.02f;
    if (animateB >= -3.5f)
    {
        animateB = -3.5f;
    }

    animateH_X += 0.02f;
    if (animateH_X >= -2.2f)
    {
        animateH_X = -2.2f;
    }

    animateH_Y -= 0.02f;
    if (animateH_Y <= -0.7f)
    {
        animateH_Y = -0.7f;
    }

    animateA_X_1 += 0.02f;
    if (animateA_X_1 >= 0.0f)
    {
        animateA_X_1 = 0.0f;
    }

    animateA_Y_1 += 0.02f;
    if (animateA_Y_1 >= -0.67f)
    {
        animateA_Y_1 = -0.67f;
    }

    animateR_X -= 0.02f;
    if (animateR_X <= 0.5f)
    {
        animateR_X = 0.5f;
    }

    animateR_Y -= 0.02f;
    if (animateR_Y <= -0.5f)
    {
        animateR_Y = -0.5f;
    }

    animateA_X_2 -= 0.02f;
    if (animateA_X_2 <= 1.7f)
    {
        animateA_X_2 = 1.7f;
    }

    animateA_Y_2 += 0.02f;
    if (animateA_Y_2 >= -0.7f)
    {
        animateA_Y_2 = -0.7f;
    }

    animateT -= 0.02f;
    if (animateT <= 3.5f)
    {
        animateT = 3.5f;
    }
}

// ======================================================================================================
// toggleFullscreen() Function - Toggles Fullscreen Mode
// ======================================================================================================
void toggleFullscreen(void)
{

    // Get the Atom for the "_NET_WM_STATE" property, which controls window state changes.
    Atom windowManagerNormalStateAtom = XInternAtom(gpDisplay, "_NET_WM_STATE", False);
    // Get the Atom for the "_NET_WM_STATE_FULLSCREEN" state.
    Atom windowManagerFullscreenStateAtom = XInternAtom(gpDisplay, "_NET_WM_STATE_FULLSCREEN", False);

    XEvent event;
    memset((void *)&event, 0x00, sizeof(XEvent)); // Clear the event structure to zero.

    // Construct a ClientMessage event, which is a generic event for sending messages
    // between clients or to the window manager.
    event.type = ClientMessage;                                // Type of the event.
    event.xclient.window = window;                             // The window to which this message applies.
    event.xclient.message_type = windowManagerNormalStateAtom; // The type of message (a state change request).
    event.xclient.format = 32;                                 // The format of the data (32-bit longs).
    // data.l[0]: 1 to set the state, 0 to unset the state.
    // We use bFullscreen (global flag) to decide whether to set (1) or unset (0) fullscreen.
    event.xclient.data.l[0] = bFullscreen ? 0 : 1;
    // data.l[1]: The atom representing the state to change (fullscreen).
    event.xclient.data.l[1] = windowManagerFullscreenStateAtom;

    // Send the constructed event to the root window. Window managers typically listen
    // for these messages on the root window.
    XSendEvent(gpDisplay,
               XRootWindow(gpDisplay, visualInfo->screen), // Send to the root window of the screen.
               False,                                      // do_not_propagate: Don't propagate the event to child windows.
               SubstructureNotifyMask,                     // Event mask for the root window (window managers listen with this).
               &event);                                    // The event structure to send.
}

// ======================================================================================================
// uninitialize() Function - Cleans up All Allocated Resources
// ======================================================================================================
void uninitialize(void)
{
    // --- OpenGL Context Cleanup ---
    GLXContext currentContext = glXGetCurrentContext(); // Get the currently bound GLX context.
    // Check if there's a current context and if it's ours.
    if (currentContext && currentContext == glxContext)
    {
        glXMakeCurrent(gpDisplay, 0, 0); // Release the OpenGL context from the window.
    }
    if (glxContext) // Check if the OpenGL context was successfully created.
    {
        glXDestroyContext(gpDisplay, glxContext); // Destroy the OpenGL context.
        glxContext = NULL;                        // Set pointer to NULL to prevent dangling pointer issues.
    }

    // --- XLib Resource Cleanup ---
    if (visualInfo) // Check if visualInfo was allocated.
    {
        XFree(visualInfo); // XFree is the correct function to free memory allocated by Xlib functions.
        visualInfo = NULL;
    }

    // Close Log File
    if (gpFile) // Check if the log file is open.
    {
        fprintf(gpFile, "Program Exited Successfully \n");
        fclose(gpFile); // Close the log file.
        gpFile = NULL;
    }

    // Destroy Window
    if (window) // Check if the window was created.
    {
        XDestroyWindow(gpDisplay, window); // Destroy the X window.
    }

    // Free Colormap
    if (colormap) // Check if the colormap was created.
    {
        XFreeColormap(gpDisplay, colormap); // Free the colormap resource.
    }

    // Close X Display Connection
    if (gpDisplay) // Check if the display connection is open.
    {
        XCloseDisplay(gpDisplay); // Close the connection to the X server.
        gpDisplay = NULL;
    }
}
