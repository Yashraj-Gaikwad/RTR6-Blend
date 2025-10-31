// ======================================================================================================
// Required Header Files
// ======================================================================================================

// Standard C Library Header Files
#include <stdio.h>  // For standard input/output functions (e.g., fopen, fprintf, printf)
#include <stdlib.h> // For general utility functions (e.g., exit, malloc, free)
#include <memory.h> // For memory manipulation functions (e.g., memset)

// XLib (X Window System Library) Header Files
#include <X11/Xlib.h>   // Core Xlib functions for display connection, window management, events.
#include <X11/Xutil.h>  // Contains utility functions and data structures like XVisualInfo (important for OpenGL).
#include <X11/XKBlib.h> // Provides functions for keyboard control within X (e.g., XkbKeycodeToKeysym).
#include <X11/Xatom.h>  // For X atoms, used in window manager communication (e.g., WM_DELETE_WINDOW).

// OpenGL Related Header Files
#include <GL/gl.h>  // Core OpenGL API functions (e.g., glClearColor, glViewport, glClear).
#include <GL/glu.h> // OpenGL Utility Library (GLU) - provides helpful functions (e.g., for perspective), though not extensively used here.
#include <GL/glx.h> // OpenGL X Extension - critical for integrating OpenGL rendering with X Window System.

// SOIL
#include <SOIL/SOIL.h>

// ======================================================================================================
// Macros
// ======================================================================================================
#define WIN_WIDTH 800  // Initial width of the application window.
#define WIN_HEIGHT 600 // Initial height of the application window.

#define MAX_LIMIT_CUBE_TRANSLATE_X 4.5f
#define MIN_LIMIT_CUBE_TRANSLATE_X -4.5f

#define MAX_LIMIT_CUBE_TRANSLATE_Y 3.0f
#define MIN_LIMIT_CUBE_TRANSLATE_Y 1.5f

#define CLOSEST_LIMIT_CUBE_TRANSLATE_Z 1.5f
#define FARTHEST_LIMIT_CUBE_TRANSLATE_Z -6.0f

#define INCREMENT 0.05f
#define DECREMENT 0.05f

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

// r,g,b,a
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};   // black
GLfloat lightDiffused[] = {1.0f, 0.0f, 0.0f, 1.0f};  // red light
GLfloat lightPosition[] = {0.0f, 5.0f, 10.0f, 1.0f}; // x, y, z, w
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};  // white

GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};   // black
GLfloat materialDiffused[] = {1.0f, 0.0f, 0.0f, 1.0f};  // red light
GLfloat materialPosition[] = {0.0f, 5.0f, 10.0f, 1.0f}; // x, y, z, w
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};  // red
GLfloat materialShininess = 128.0f;

// special effects related variables
// Texture related global variables
GLuint texture_marble;
GLfloat translateCubeX = 0.0f;
GLfloat translateCubeY = 1.5f;
GLfloat translateCubeZ = 0.0f;
GLfloat cubeScale = 0.25f;

// Rotation angles
float angleCube = 0.0f;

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
        GLX_DOUBLEBUFFER,  // Request double buffering for smooth animations (drawing to back buffer, then swapping).
        GLX_RGBA,          // Request RGBA color mode (Red, Green, Blue, Alpha components).
        GLX_RED_SIZE, 8,   // Request 8 bits for the Red color component.
        GLX_GREEN_SIZE, 8, // Request 8 bits for the Green color component.
        GLX_BLUE_SIZE, 8,  // Request 8 bits for the Blue color component.
        GLX_ALPHA_SIZE, 8, // Request 8 bits for the Alpha (transparency) component.
        GLX_DEPTH_SIZE, 24,
        GLX_STENCIL_SIZE, 8,
        None // This marks the end of the attribute list.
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

                    // translate cube to right
                case XK_Right: // Corresponds to VK_RIGHT
                    if (translateCubeX <= MAX_LIMIT_CUBE_TRANSLATE_X)
                    {
                        translateCubeX += INCREMENT;
                    }
                    fprintf(gpFile, "Right arrow pressed. translateCubeX: %.2f\n", translateCubeX);
                    break;

                case XK_Left: // Corresponds to VK_LEFT
                    if (translateCubeX >= MIN_LIMIT_CUBE_TRANSLATE_X)
                    {
                        translateCubeX -= DECREMENT;
                    }
                    fprintf(gpFile, "Left arrow pressed. translateCubeX: %.2f\n", translateCubeX);
                    break;

                case XK_Up: // Corresponds to VK_UP
                    if (translateCubeY <= MAX_LIMIT_CUBE_TRANSLATE_Y)
                    {
                        translateCubeY += INCREMENT;
                    }
                    fprintf(gpFile, "Up arrow pressed. translateCubeY: %.2f\n", translateCubeY);
                    break;

                case XK_Down: // Corresponds to VK_DOWN
                    if (translateCubeY >= MIN_LIMIT_CUBE_TRANSLATE_Y)
                    {
                        translateCubeY -= DECREMENT;
                    }
                    fprintf(gpFile, "Down arrow pressed. translateCubeY: %.2f\n", translateCubeY);
                    break;

                // Translate towards camera
                case XK_KP_Add: // Numpad '+'
                case XK_plus:   // Main keyboard '+' (often shifted '=')
                    if (translateCubeZ <= CLOSEST_LIMIT_CUBE_TRANSLATE_Z)
                    {
                        translateCubeZ += INCREMENT;
                    }
                    fprintf(gpFile, "Add pressed. translateCubeZ: %.2f\n", translateCubeZ);
                    break;

                // Translate away from camera
                case XK_KP_Subtract: // Numpad '-'
                case XK_minus:       // Main keyboard '-'
                    if (translateCubeZ >= FARTHEST_LIMIT_CUBE_TRANSLATE_Z)
                    {
                        translateCubeZ -= DECREMENT;
                    }
                    fprintf(gpFile, "Subtract pressed. translateCubeZ: %.2f\n", translateCubeZ);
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
    Bool LoadGLTexture(GLuint * tex, const char *);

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

    // 3. Set OpenGL Clear Color
    // Sets the color that glClear(GL_COLOR_BUFFER_BIT) will use (RGBA values).
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // Light Configuration
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);   // light float array, ambient lighting
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffused);  // diffused lighting
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition); // light position
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular); // lightSpecular

    glEnable(GL_LIGHT0);
    glEnable(GL_AUTO_NORMAL); // gives normals automatically
    glEnable(GL_NORMALIZE);   // for auto scaling of normals

    glMaterialfv(GL_FRONT, GL_AMBIENT, materialAmbient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, materialDiffused);
    glMaterialfv(GL_FRONT, GL_SPECULAR, materialSpecular);
    glMaterialf(GL_FRONT, GL_SHININESS, materialShininess);

    // Load Textures
    if (LoadGLTexture(&texture_marble, "Marble.bmp") == False)
    {
        fprintf(gpFile, "LoadGLTexture Failed for Smiley \n");
        return (-6);
    }

    // Enable Texturing
    glEnable(GL_TEXTURE_2D);

    return 0; // Initialization successful.
}

Bool LoadGLTexture(GLuint *texture, const char *imageFilePath)
{
    // variable declarations
    Bool bResult = False;
    int width, height;
    unsigned char *imageData = NULL;

    // code
    // Load the bitmap as image
    imageData = SOIL_load_image(imageFilePath, &width, &height, NULL, SOIL_LOAD_RGB);

    if (imageData == NULL)
    {
        fprintf(gpFile, "Failed to load Image File. \n");
        return (False);
    }

    if (imageData)
    {
        bResult = True;

        // Generate opengl texture object
        glGenTextures(1, texture);

        // Bind to the new structure
        glBindTexture(GL_TEXTURE_2D, *texture);

        // Unpack the image into memory for faster loading
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

        // Mipmapping
        // MAG - magnified object when object is near
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // MIN - minification when object is far
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

        // Combination of two functions
        // GLenum target, GLint components, GLint width, GLint height, GLenum format, GLenum type, const void *data
        gluBuild2DMipmaps(GL_TEXTURE_2D, 3, width, height, GL_RGB, GL_UNSIGNED_BYTE, imageData);

        // free image
        SOIL_free_image_data(imageData);

        // Unbind
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    return bResult;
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
    void drawLitCube();
    void drawFloor();

    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Set Matrix to Model View Mode
    // view and model transformation
    // model view duality
    glMatrixMode(GL_MODELVIEW);

    // Set it to identity matrix
    glLoadIdentity();

    gluLookAt(0.0f, 5.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

    // Render the actual cube
    // pushing camera matrix
    glPushMatrix();

    // Translate Triangle backwards by z
    // glTranslatef(0.0f, 0.0f, -5.0f);
    glTranslatef(translateCubeX, translateCubeY, translateCubeZ);

    glScalef(cubeScale, cubeScale, cubeScale);

    // Rotate
    glRotatef(angleCube, 1.0f, 1.0f, 1.0f); // tri axial rotation

    drawLitCube();

    glPopMatrix();

    // Define the floor as stencil
    // disable depth testing
    glDisable(GL_DEPTH_TEST);

    // as we are not going to render anything
    // mask out all the four components
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE); // do you want to render r,g,b,a

    // enable sentcil test
    glEnable(GL_STENCIL_TEST);

    // always pass the sentcil test
    glStencilFunc(GL_ALWAYS, 1, 1);

    // what should i do when the stencil test passes
    // in directx depth and stencil buffer are same
    // replace all the values in stencil buffer with 2nd param of glStencilFunc
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    // This call will not render the floor
    // this is the definition of the stencil buffer
    drawFloor();

    // Render the Reflected cube
    // re enable depth test
    glEnable(GL_DEPTH_TEST);

    // render all
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE); // do you want to render r,g,b,a

    // always pass the sentcil test
    // draw only at 1
    glStencilFunc(GL_EQUAL, 1, 1);

    // what should i do when the stencil test passes
    // in directx depth and stencil buffer are same
    // replace all the values in stencil buffer with 2nd param of glStencilFunc
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

    // pushing camera matrix
    glPushMatrix();

    glScalef(1.0f, -1.0f, 1.0f);

    // Translate Triangle backwards by z
    glTranslatef(translateCubeX, translateCubeY, translateCubeZ);

    glScalef(cubeScale, cubeScale, cubeScale);

    // Rotate
    glRotatef(angleCube, 1.0f, 1.0f, 1.0f); // tri axial rotation

    drawLitCube();

    glPopMatrix();

    // Render the floor
    glDisable(GL_STENCIL_TEST);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(1.0f, 1.0f, 1.0f, 0.7f);

    drawFloor();

    glDisable(GL_BLEND);

    // swap the buffers
    glXSwapBuffers(gpDisplay, window);
}

void drawFloor()
{
    glPushMatrix();

    // Translate Triangle backwards by z
    glTranslatef(0.0f, -1.0f, -2.0f);

    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);

    glScalef(5.0f, 5.0f, 1.0f);

    // bind
    glBindTexture(GL_TEXTURE_2D, texture_marble);

    // Triangle Drawing Code
    glBegin(GL_QUADS);

    glTexCoord2f(1.0f, 1.0f);
    glVertex3f(1.0f, 1.0f, 0.0f);

    glTexCoord2f(0.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, 0.0f);

    glTexCoord2f(0.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, 0.0f);

    glTexCoord2f(1.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, 0.0f);

    glEnd();

    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);

    glPopMatrix();
}

void drawLitCube()
{
    glEnable(GL_LIGHTING);

    // Rectangle Drawing Code
    glBegin(GL_QUADS);

    // Front Face
    // all z positive
    glNormal3f(0.0f, 0.0f, 1.0f);

    glVertex3f(1.0f, 1.0f, 1.0f);   // Right Top
    glVertex3f(-1.0f, 1.0f, 1.0f);  // Left Top
    glVertex3f(-1.0f, -1.0f, 1.0f); // Left Bottom
    glVertex3f(1.0f, -1.0f, 1.0f);  // Right Bottom

    // Right Face
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(1.0f, 1.0f, -1.0f);  // Right Top Back
    glVertex3f(1.0f, 1.0f, 1.0f);   // Left Top Front
    glVertex3f(1.0f, -1.0f, 1.0f);  // Left Bottom Front
    glVertex3f(1.0f, -1.0f, -1.0f); // Right Bottom	Back

    // Back Face
    // all z negative
    glNormal3f(0.0f, 0.0f, -1.0f);

    glVertex3f(-1.0f, 1.0f, -1.0f);  // Right Top Back
    glVertex3f(1.0f, 1.0f, -1.0f);   // Left Top Front
    glVertex3f(1.0f, -1.0f, -1.0f);  // Left Bottom Front
    glVertex3f(-1.0f, -1.0f, -1.0f); // Right Bottom	Back

    // Left Face
    glNormal3f(-1.0f, 0.0f, 0.0f);

    glVertex3f(-1.0f, 1.0f, 1.0f);   // Right Top Back
    glVertex3f(-1.0f, 1.0f, -1.0f);  // Left Top Front
    glVertex3f(-1.0f, -1.0f, -1.0f); // Left Bottom Front
    glVertex3f(-1.0f, -1.0f, 1.0f);  // Right Bottom	Back

    // Top Face
    glNormal3f(0.0f, 1.0f, 0.0f);

    glVertex3f(1.0f, 1.0f, -1.0f);  // Right Top Back
    glVertex3f(-1.0f, 1.0f, -1.0f); // Left Top Back
    glVertex3f(-1.0f, 1.0f, 1.0f);  // Left Bottom Front
    glVertex3f(1.0f, 1.0f, 1.0f);   // Right Bottom	Front

    // Bottom Face
    glNormal3f(0.0f, -1.0f, 0.0f);

    glVertex3f(1.0f, -1.0f, -1.0f);  // Right Top Back
    glVertex3f(-1.0f, -1.0f, -1.0f); // Left Top Front
    glVertex3f(-1.0f, -1.0f, 1.0f);  // Left Bottom Front
    glVertex3f(1.0f, -1.0f, 1.0f);   // Right Bottom	Back

    glEnd();

    glDisable(GL_LIGHTING);
}

// ======================================================================================================
// update() Function - Placeholder for Animation/Game Logic
// ======================================================================================================
void update(void)
{
    angleCube = angleCube + 0.5f;
    if (angleCube >= 360.0f)
    {
        angleCube -= 360.0f;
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
    if (texture_marble)
    {
        glDeleteTextures(1, &texture_marble);
        texture_marble = 0;
    }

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
