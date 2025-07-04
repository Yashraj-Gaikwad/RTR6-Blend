// ======================================================================================================
// Required Header Files
// ======================================================================================================

// Standard C Library Header Files
#include <stdio.h>  // For standard input/output functions (e.g., fopen, fprintf, printf)
#include <stdlib.h> // For general utility functions (e.g., exit, malloc, free)
#include <memory.h> // For memory manipulation functions (e.g., memset)
#include <string.h>
#include <unistd.h> // For usleep
#include <signal.h> // For signal handling

// XLib (X Window System Library) Header Files
#include <X11/Xlib.h>   // Core Xlib functions for display connection, window management, events.
#include <X11/Xutil.h>  // Contains utility functions and data structures like XVisualInfo (important for OpenGL).
#include <X11/XKBlib.h> // Provides functions for keyboard control within X (e.g., XkbKeycodeToKeysym).
#include <X11/Xatom.h>  // For X atoms, used in window manager communication (e.g., WM_DELETE_WINDOW).

// sound
#include <AL/al.h>
#include <AL/alc.h>
#include <sndfile.h> // For loading WAV files

// OpenGL Related Header Files
#include <GL/gl.h>  // Core OpenGL API functions (e.g., glClearColor, glViewport, glClear).
#include <GL/glu.h> // OpenGL Utility Library (GLU) - provides helpful functions (e.g., for perspective), though not extensively used here.
#include <GL/glx.h> // OpenGL X Extension - critical for integrating OpenGL rendering with X Window System.

// ======================================================================================================
// Macros
// ======================================================================================================
#define WIN_WIDTH 800  // Initial width of the application window.
#define WIN_HEIGHT 600 // Initial height of the application window.

#define AL_CHECK_ERROR() check_al_error(__FILE__, __LINE__)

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

ALCdevice *device;
ALCcontext *context;
ALuint buffer, source;
SNDFILE *sndFile;
SF_INFO sfInfo;
short *audio_data;
ALenum format;
ALsizei num_frames;
const char *filepath = "Song.wav"; // Path to your WAV file

// Global flag to control program execution
volatile sig_atomic_t g_running = 1;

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
void check_al_error(const char *filename, int line);
int play_audio_file(const char *filepath);
void sig_handler(int signo);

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
        None               // This marks the end of the attribute list.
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

                case 'S':
                case 's':

                    // Register the signal handler for SIGINT (Ctrl+C)
                    if (signal(SIGINT, sig_handler) == SIG_ERR)
                    {
                        fprintf(stderr, "Cannot catch SIGINT\n");
                        return EXIT_FAILURE;
                    }
                    // Call the function to play the audio file
                    int result = play_audio_file(filepath);

                    if (result == EXIT_SUCCESS)
                    {
                        printf("Program finished normally.\n");
                    }
                    else
                    {
                        fprintf(stderr, "Program terminated due to interruption or error.\n");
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

// Signal handler function for SIGINT (Ctrl+C)
void sig_handler(int signo)
{
    if (signo == SIGINT)
    {
        printf("\nSIGINT received, attempting graceful exit...\n");
        g_running = 0; // Set the flag to stop the main loop
    }
}

/**
 * @brief Plays a WAV audio file using OpenAL.
 *
 * This function initializes OpenAL, loads the specified WAV file,
 * creates an OpenAL buffer and source, plays the sound, and then
 * cleans up OpenAL resources.
 *
 * @param filepath The path to the WAV audio file to play.
 * @return EXIT_SUCCESS on successful playback, EXIT_FAILURE on error.
 */
int play_audio_file(const char *filepath)
{
    ALCdevice *device = NULL;
    ALCcontext *context = NULL;
    ALuint buffer = 0, source = 0; // Initialize to 0 for safe cleanup
    SNDFILE *sndFile = NULL;
    SF_INFO sfInfo;
    short *audio_data = NULL; // Initialize to NULL for safe freeing
    ALenum format;
    ALsizei num_frames;

    // Reset running flag at the start of playing a new file, in case
    // it was set to 0 by a previous interruption
    g_running = 1;

    // 1. Initialize OpenAL
    device = alcOpenDevice(NULL); // Open the default audio device
    if (!device)
    {
        fprintf(stderr, "Failed to open OpenAL device\n");
        return EXIT_FAILURE;
    }

    context = alcCreateContext(device, NULL); // Create an OpenAL context
    if (!context)
    {
        fprintf(stderr, "Failed to create OpenAL context\n");
        alcCloseDevice(device); // Clean up device if context creation fails
        return EXIT_FAILURE;
    }

    alcMakeContextCurrent(context); // Make the context current
    AL_CHECK_ERROR();               // Check for any errors

    printf("OpenAL initialized successfully.\n");

    // 2. Load audio data using libsndfile
    sndFile = sf_open(filepath, SFM_READ, &sfInfo); // Open the audio file for reading
    if (!sndFile)
    {
        fprintf(stderr, "Could not open audio file %s: %s\n", filepath, sf_strerror(NULL));
        // Clean up OpenAL before returning failure
        alcMakeContextCurrent(NULL);
        alcDestroyContext(context);
        alcCloseDevice(device);
        return EXIT_FAILURE;
    }

    if (sfInfo.frames == 0)
    { // Check if the audio file contains any frames
        fprintf(stderr, "Audio file %s has no frames.\n", filepath);
        sf_close(sndFile);
        alcMakeContextCurrent(NULL);
        alcDestroyContext(context);
        alcCloseDevice(device);
        return EXIT_FAILURE;
    }

    num_frames = sfInfo.frames * sfInfo.channels;             // Calculate total number of short samples
    audio_data = (short *)malloc(num_frames * sizeof(short)); // Allocate memory
    if (!audio_data)
    {
        fprintf(stderr, "Failed to allocate memory for audio data.\n");
        sf_close(sndFile);
        alcMakeContextCurrent(NULL);
        alcDestroyContext(context);
        alcCloseDevice(device);
        return EXIT_FAILURE;
    }

    long read_count = sf_read_short(sndFile, audio_data, num_frames); // Read audio data
    if (read_count != num_frames)
    {
        fprintf(stderr, "Failed to read all audio frames: read %ld, expected %ld\n", read_count, (long)num_frames);
        free(audio_data);
        sf_close(sndFile);
        alcMakeContextCurrent(NULL);
        alcDestroyContext(context);
        alcCloseDevice(device);
        return EXIT_FAILURE;
    }
    sf_close(sndFile);

    // Determine the appropriate OpenAL format based on channels
    if (sfInfo.channels == 1)
    {
        format = AL_FORMAT_MONO16; // 16-bit mono
    }
    else if (sfInfo.channels == 2)
    {
        format = AL_FORMAT_STEREO16; // 16-bit stereo
    }
    else
    {
        fprintf(stderr, "Unsupported number of channels: %d\n", sfInfo.channels);
        free(audio_data);
        alcMakeContextCurrent(NULL);
        alcDestroyContext(context);
        alcCloseDevice(device);
        return EXIT_FAILURE;
    }
    printf("Audio file loaded: %s, Channels: %d, Sample Rate: %d, Frames: %ld\n",
           filepath, sfInfo.channels, sfInfo.samplerate, sfInfo.frames);

    // 3. Create OpenAL Buffer
    alGenBuffers(1, &buffer); // Generate a single buffer ID
    AL_CHECK_ERROR();
    alBufferData(buffer, format, audio_data, num_frames * sizeof(short), sfInfo.samplerate); // Fill buffer
    AL_CHECK_ERROR();
    free(audio_data); // Data is copied to OpenAL buffer, so free local copy

    printf("OpenAL buffer created.\n");

    // 4. Create OpenAL Source
    alGenSources(1, &source); // Generate a single source ID
    AL_CHECK_ERROR();
    alSourcei(source, AL_BUFFER, buffer); // Attach buffer to source
    AL_CHECK_ERROR();

    // Optional: Set source properties
    alSourcef(source, AL_GAIN, 1.0f);
    alSource3f(source, AL_POSITION, 0.0f, 0.0f, 0.0f);
    alSourcei(source, AL_LOOPING, AL_FALSE);
    AL_CHECK_ERROR();

    // Optional: Set listener properties
    alListener3f(AL_POSITION, 0.0f, 0.0f, 0.0f);
    alListener3f(AL_VELOCITY, 0.0f, 0.0f, 0.0f);
    ALfloat orientation[] = {0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f};
    alListenerfv(AL_ORIENTATION, orientation);
    AL_CHECK_ERROR();

    printf("OpenAL source created and configured.\n");

    // 5. Play the sound
    printf("Playing sound...\n");
    alSourcePlay(source);
    AL_CHECK_ERROR();

    // Wait for the sound to finish playing OR for interruption
    ALint state;
    do
    {
        alGetSourcei(source, AL_SOURCE_STATE, &state);
        usleep(10000); // Sleep for 10 milliseconds
    } while (state == AL_PLAYING && g_running); // Continue if playing AND not interrupted

    if (!g_running)
    {
        printf("Playback interrupted.\n");
        alSourceStop(source); // Stop the sound if interrupted
        AL_CHECK_ERROR();
    }
    else
    {
        printf("Sound finished.\n");
    }

    // 6. Cleanup
    // Only delete resources if they were successfully generated (non-zero)
    if (source)
    {
        alDeleteSources(1, &source);
        AL_CHECK_ERROR();
    }
    if (buffer)
    {
        alDeleteBuffers(1, &buffer);
        AL_CHECK_ERROR();
    }

    if (context)
    {
        alcMakeContextCurrent(NULL); // Detach context
        alcDestroyContext(context);
    }
    if (device)
    {
        alcCloseDevice(device);
    }

    printf("OpenAL cleaned up successfully.\n");

    return g_running ? EXIT_SUCCESS : EXIT_FAILURE; // Return success if completed, failure if interrupted
}

// Function to check for OpenAL errors
void check_al_error(const char *filename, int line)
{
    ALenum error = alGetError();
    if (error != AL_NO_ERROR)
    {
        fprintf(stderr, "OpenAL Error at %s:%d: %s\n", filename, line, alGetString(error));
        exit(EXIT_FAILURE);
    }
}

// ======================================================================================================
// initialize() Function - Sets up OpenGL and X11 2D Drawing
// ======================================================================================================
int initialize(void)
{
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

    // 3. Set OpenGL Clear Color
    // Sets the color that glClear(GL_COLOR_BUFFER_BIT) will use (RGBA values).
    // Here, it's set to solid blue.
    glClearColor(0.0f, 0.0f, 1.0f, 1.0f);

    return 0; // Initialization successful.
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

    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
}

// ======================================================================================================
// display() Function - Contains Drawing Commands for a Single Frame
// ======================================================================================================
void display(void)
{
    // --- OpenGL Drawing ---

    // 1. Clear the Color Buffer
    glClear(GL_COLOR_BUFFER_BIT);

    // --- Buffer Swap ---
    glXSwapBuffers(gpDisplay, window);
}

// ======================================================================================================
// update() Function - Placeholder for Animation/Game Logic
// ======================================================================================================
void update(void)
{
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
