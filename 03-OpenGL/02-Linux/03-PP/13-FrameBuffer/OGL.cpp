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
#include <GL/glew.h> // Always include GLEW before other OpenGL headers
#include <GL/gl.h>  // Core OpenGL API functions (e.g., glClearColor, glViewport, glClear).
#include <GL/glx.h> // OpenGL X Extension - critical for integrating OpenGL rendering with X Window System.

// Custom Header Files
#include "vmath.h"
#include "Sphere.h"

// SOIL
#include <SOIL/SOIL.h>

// Namespaces
using namespace vmath;

// ======================================================================================================
// Macros
// ======================================================================================================
#define WIN_WIDTH 800  // Initial width of the application window.
#define WIN_HEIGHT 600 // Initial height of the application window.

#define FBO_WIDTH 512
#define FBO_HEIGHT 512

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
// New PP
typedef GLXContext (*glXCreateContextAttribsARBProc)(Display*, GLXFBConfig, GLXContext, Bool, const int*);
glXCreateContextAttribsARBProc glXCreateContextAttribsARB = NULL;   // pointer
GLXFBConfig glxFBConfig;    // struct var
GLXFBConfig *pGLxFBConfig = NULL;   // pointer array
GLXFBConfig bestGLxFBConfig = NULL;
XVisualInfo *pXvisualInfo = NULL;
int iNumFBConfigs = 0; 

GLXContext glxContext = NULL; // The OpenGL rendering context. This holds the state for OpenGL commands.

// Window dimensions, updated during resize events for proper drawing calculations.
int currentWinWidth = WIN_WIDTH;
int currentWinHeight = WIN_HEIGHT;

// shader related variables
GLuint shaderProgramObject = 0;

enum
{
	AMC_ATTRIBUTE_POSITION = 0,
    AMC_ATTRIBUTE_COLOR,
	AMC_ATTRIBUTE_TEXCOORD,
    AMC_ATTRIBUTE_NORMAL
};

GLuint vao = 0;
GLuint vbo_position = 0;
GLuint vbo_texture = 0;

GLuint mvpMatrixUniform = 0;	// mvp = model view position

mat4 perspectiveProjectionMatrix;

GLuint textureSamplerUniform = 0;

// Rotation angles
float CubeAngle = 0.0f;

// Texture related global variables
GLuint texture_kundali;

// FBO related global variables
GLuint FBO = 0; // Frame buffer object
GLuint RBO = 0; // Render buffer object
GLuint fboTexture = 0;
int fboResult = -1;

// Sphere related variables
GLuint shaderProgramObject_pf_sphere = 0;

float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[746];
unsigned short sphere_elements[2280];
unsigned int gNumVertices, gNumElements;

GLuint gVao_sphere = 0;
GLuint gVbo_sphere_position = 0;
GLuint gVbo_sphere_normal = 0;
GLuint gVbo_sphere_element = 0;

GLuint modelMatrixUniform_pf_sphere = 0;
GLuint viewMatrixUniform_pf_sphere = 0;
GLuint projectionMatrixUniform_pf_sphere = 0;

GLuint laUniform_pf_sphere[3]; // light ambient
GLuint ldUniform_pf_sphere[3]; // light diffuse
GLuint lsUniform_pf_sphere[3]; // light specular

GLuint lightPositionUniform_sphere[3];

GLuint kaUniform_pf_sphere = 0; // material ambient
GLuint kdUniform_pf_sphere = 0; // material diffuse
GLuint ksUniform_pf_sphere = 0; // material specular
GLuint materialShininessUniform_pf_sphere = 0;

GLuint LKeyPressUniform_sphere = 0;

vmath::mat4 perspectiveProjectionMatrix_sphere;

struct Light
{
    vmath::vec4 ambient;
    vmath::vec4 diffused;
    vmath::vec4 specular;
    vmath::vec4 position;
};

struct Light light_sphere[3];

GLfloat lightAmbient_sphere[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDefused_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightSpecular_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightPosition_sphere[] = {100.0f, 100.0f, 100.0f, 1.0f};

GLfloat materialAmbient_sphere[] = {0.2f, 0.2f, 0.2f, 1.0f};
GLfloat materialDiffuse_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialSpecular_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialShininess_sphere = 50.0f;

Bool bLight_sphere = False;

float Angle = 0.0f;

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

void printGLInfo(void);
Bool createAndPrepareFboForDrawing(unsigned int, unsigned int);
int initialize_sphere(void);
void uninitialize_sphere(void);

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
        GLX_DOUBLEBUFFER, True,              // Enable double buffering
        GLX_RGBA, True,                      // Request RGBA mode
        GLX_RED_SIZE, 8,
        GLX_GREEN_SIZE, 8,
        GLX_BLUE_SIZE, 8,
        GLX_ALPHA_SIZE, 8,
        GLX_DEPTH_SIZE, 24,

        GLX_STENCIL_SIZE, 8,
        GLX_X_RENDERABLE, True,
        GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
        GLX_RENDER_TYPE, GLX_RGBA_BIT,
        GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR,
        None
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

    // Step 2 PP
    pGLxFBConfig = glXChooseFBConfig(gpDisplay, defaultScreen, framebufferAttributes, &iNumFBConfigs);
    if (pGLxFBConfig == NULL)
    {
        fprintf(gpFile, "glXChooseFBConfig() failed.\n");
        uninitialize();
        exit(EXIT_FAILURE);
    }
    fprintf(gpFile, "Number of FBConfigs = %d\n", iNumFBConfigs);

    int indexOfBestFBConfig = -1;
    int indexOfWorstFBConfig = -1;
    int bestNumberOfSamples = -1;
    int worstNumberOfSamples = 99;

    for (int i = 0; i < iNumFBConfigs; i++)
    {
        pXvisualInfo = glXGetVisualFromFBConfig(gpDisplay, pGLxFBConfig[i]);

        if(pXvisualInfo)
        {
            int sampleBuffer, samples;

            glXGetFBConfigAttrib(gpDisplay, pGLxFBConfig[i], GLX_SAMPLE_BUFFERS, &sampleBuffer);
            glXGetFBConfigAttrib(gpDisplay, pGLxFBConfig[i], GLX_SAMPLES, &samples);

            if(indexOfBestFBConfig < 0 || sampleBuffer && samples > bestNumberOfSamples)
            {
                indexOfBestFBConfig = i;
                bestNumberOfSamples = samples;            
            }

            if (indexOfWorstFBConfig > 0 || sampleBuffer && samples < worstNumberOfSamples)
            {
                indexOfWorstFBConfig = i;
                worstNumberOfSamples = samples;            
            }
            
            XFree(pXvisualInfo);
        }

    }

    bestGLxFBConfig = pGLxFBConfig[indexOfBestFBConfig];

    // Set the global GLxFBConfig
    glxFBConfig = bestGLxFBConfig;
    
    XFree(pGLxFBConfig);

    // Step 4 Choose Visual Config
    visualInfo = glXGetVisualFromFBConfig(gpDisplay, glxFBConfig);
    // No need for error checking as we have bestGLxFBConfig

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
                case 'L':
                case 'l':
                    if (bLight_sphere == False)
                    {
                        bLight_sphere = True;
                    }
                    else
                    {
                        bLight_sphere = False;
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
// initialize() Function - Sets up OpenGL and X11 2D Drawing
// ======================================================================================================
int initialize(void)
{
    // --- OpenGL Initialization ---
    GLenum glewResult;
    GLint status = 0;
	GLint infoLogLength = 0;
	GLchar *szInfoLog = NULL;

    // PP
    // Get Function Pointer
    glXCreateContextAttribsARB = (glXCreateContextAttribsARBProc)glXGetProcAddress((const GLubyte *)"glXCreateContextAttribsARB");
    
    // declate attribs array
    GLint attribs[] =
    {
        GLX_CONTEXT_MAJOR_VERSION_ARB, 4,   // major
        GLX_CONTEXT_MINOR_VERSION_ARB, 6,   // minor
        GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB, // core profile
        None
    };

    // NULL - shared context, multi monitors
    // True - hardware rendering
    glxContext = glXCreateContextAttribsARB(gpDisplay, glxFBConfig, NULL, True, attribs);
    
    if (!glxContext)
    {
        GLint attribs[] =
        {
            GLX_CONTEXT_MAJOR_VERSION_ARB, 1,   // major
            GLX_CONTEXT_MINOR_VERSION_ARB, 0,   // minor
            None
        };
        
        glxContext = glXCreateContextAttribsARB(gpDisplay, glxFBConfig, NULL, True, attribs);

        fprintf(gpFile, "Can not get OpenGL Context 4.6 but received lower Context.\n");
        uninitialize();
        exit(EXIT_FAILURE);
    }
    else
    {
        fprintf(gpFile, "Received OpenGL Context 4.6 \n");
    }

    glXMakeCurrent(gpDisplay, window, glxContext);

    glewResult = glewInit();
    if (glewResult != GLEW_OK) {
        fprintf(gpFile, "GLEW Initialization Failed: %s\n", glewGetErrorString(glewResult));
        return -1; // Indicate failure
    }


    printGLInfo();

    // Long Code
	
	// Vertex Shader
	
	// 1. Write shader source code
	// positions,vertex, normal, texcoord
	const GLchar *vertexShaderSourceCode = 
	"#version 460 core\n " \
	
	"in vec4 aPosition; \n"\
	"in vec2 aTexCoord; \n"\
	
	"uniform mat4 uMVPMatrix; \n"\

	"out vec2 TexCoord; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
		
		"TexCoord = aTexCoord; \n"\

		"gl_Position = uMVPMatrix * aPosition; \n"\
	
	"}\n"; 
	
	// 2. create shader object
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
	
	// 3. give the shader source code to shader object
	glShaderSource(vertexShaderObject, 1, (const GLchar **)&vertexShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(vertexShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Vertex Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Fragment Shader
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	// 1. write shader source code
	// lighting, textures, colors
	const GLchar* fragmentShaderSourceCode = 
	"#version 460 core \n" \
	
	"in vec2 TexCoord; \n"\

	"out vec4 FragColor; \n"\

	"uniform sampler2D uTextureSampler; \n"\
	
	"void main(void) \n" \

	"{ \n" \

		"FragColor = texture(uTextureSampler, TexCoord); // Sample the texture \n" \

	"} \n" ;

	// 2. create shader object
	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
	
	// 3. give shader source code to shader object
	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(fragmentShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Fragment Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Link
	
	// 1. create shaderProgramObject
	shaderProgramObject = glCreateProgram();
	
	// 2. Attach shader objects to shaderProgramObject
	glAttachShader(shaderProgramObject, vertexShaderObject);
	glAttachShader(shaderProgramObject, fragmentShaderObject);
	
	// Bind shader attribute at a certain index in shader to same index in host program
	// memory mapped
	// cpu 0 = gpu 0
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");

	// 3. Link shader objects to shaderProgramObject
	glLinkProgram(shaderProgramObject);
	
	// 4. check for link error log
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Shader Program Link Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Get the required uniformed location from shader
	// 0th index of uniform position in gpu
	// attributes = data does not change on runtime
	mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");

    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");
	
	// provide vertex position, color, normal, texcoord, ...etc
	// no glbegin, glend, glvertex3f, 
	// --- CUBE VERTEX DATA WITH TEXTURE COORDINATES ---
	const GLfloat cube_position[] = {
        // Front Face
        -1.0f, 1.0f, 1.0f,   // top-left
        -1.0f, -1.0f, 1.0f,  // bottom-left
        1.0f, -1.0f, 1.0f,   // bottom-right
        1.0f, -1.0f, 1.0f,   // bottom-right
        1.0f, 1.0f, 1.0f,    // top-right
        -1.0f, 1.0f, 1.0f,   // top-left

        // Right Face
        1.0f, 1.0f, 1.0f,    // top-left
        1.0f, -1.0f, 1.0f,   // bottom-left
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, 1.0f, -1.0f,   // top-right
        1.0f, 1.0f, 1.0f,    // top-left

        // Back Face
        1.0f, 1.0f, -1.0f,   // top-left
        1.0f, -1.0f, -1.0f,  // bottom-left
        -1.0f, -1.0f, -1.0f, // bottom-right
        -1.0f, -1.0f, -1.0f, // bottom-right
        -1.0f, 1.0f, -1.0f,  // top-right
        1.0f, 1.0f, -1.0f,   // top-left

        // Left Face
        -1.0f, 1.0f, -1.0f,  // top-left
        -1.0f, -1.0f, -1.0f, // bottom-left
        -1.0f, -1.0f, 1.0f,  // bottom-right
        -1.0f, -1.0f, 1.0f,  // bottom-right
        -1.0f, 1.0f, 1.0f,   // top-right
        -1.0f, 1.0f, -1.0f,  // top-left

        // Top Face
        -1.0f, 1.0f, -1.0f,  // top-left
        -1.0f, 1.0f, 1.0f,   // bottom-left
        1.0f, 1.0f, 1.0f,    // bottom-right
        1.0f, 1.0f, 1.0f,    // bottom-right
        1.0f, 1.0f, -1.0f,   // top-right
        -1.0f, 1.0f, -1.0f,  // top-left

        // Bottom Face
        -1.0f, -1.0f, 1.0f,  // top-left
        -1.0f, -1.0f, -1.0f, // bottom-left
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, 1.0f,   // top-right
        -1.0f, -1.0f, 1.0f   // top-left
    };

    const GLfloat cube_texture_coordinates[] = {
        // Front Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Right Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Back Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Left Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Top Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Bottom Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f
    };

	// gl begins
	// 1 step
	// vertex array object for arrays of vertex attributes
	// vao can be created anywhere in gpu memory
	glGenVertexArrays(1, &vao);
	
	// 2 step
	glBindVertexArray(vao);
	
	// 3 step
	// position
	// create a buffer in gpu memory for my array
	glGenBuffers(1, &vbo_position);
	
	// array specific buffer
	// data will go in buffer
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position);

	// Upload data to the bound buffer
	glBufferData(GL_ARRAY_BUFFER,                   // Target
				 sizeof(cube_position),         // Size of data array in bytes
				 cube_position,                 // Pointer to the data array
				 GL_STATIC_DRAW);                   // Usage hint

	// 4 step
	// how to use the buffer data
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	
	// 5 step
	// Enable binding point
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	
	// 6 step
	// unbind
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	
    // Texture Coordinate VBO
	glGenBuffers(1, &vbo_texture);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texture);
	glBufferData(GL_ARRAY_BUFFER, sizeof(cube_texture_coordinates), cube_texture_coordinates, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	
	// vao related step
	glBindVertexArray(0);
	
	// gl ends
	
	// Depth Related Code
	glClearDepth(1.0f);			// 
	glEnable(GL_DEPTH_TEST);	//
	glDepthFunc(GL_LEQUAL);		// 
	
    // 3. Set OpenGL Clear Color
    glEnable(GL_TEXTURE_2D);

    // glLoadIdentity in resize
    perspectiveProjectionMatrix = mat4::identity();
        
    // warmup resize
    resize(WIN_WIDTH, WIN_HEIGHT);

    // create FBO and if successful call initialize sphere
    if(createAndPrepareFboForDrawing(FBO_WIDTH, FBO_HEIGHT) == True)
    {
        fprintf(gpFile, "FBO creation successful\n");
        fboResult = initialize_sphere();
        if(fboResult != 0)
        {
            fprintf(gpFile, "initialize_sphere Failed\n");
            return(-1);
        }else{
            fprintf(gpFile, "initialize_sphere Successful\n");
        }
    }
    else{
        fprintf(gpFile, "FBO creation failed\n");
        return(-2);
    }

    return 0; // Initialization successful.
}

Bool createAndPrepareFboForDrawing(unsigned int textureWidth, unsigned int textureHeight)
{
    // variable declarations
    GLint maxRenderBufferSize;

    // step 1: check whether textureWidth and textureHeight params are compatible
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize);

    if(maxRenderBufferSize <= textureWidth || maxRenderBufferSize <= textureHeight)
    {
        fprintf(gpFile, "Max Render Buffer Size is less than texture size\n");
        return False;
    }

    // Step 2: Create new Framebuffer for incoming sphere on cube 
    glGenFramebuffers(1, &FBO);

    // Step 3: Bind with newly created framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);

    // Step 4: Create render buffer as placeholder for our depth buffer and frame buffer
    glGenRenderbuffers(1, &RBO);
    
    // Step 5: Bind with RBO
    glBindRenderbuffer(GL_RENDERBUFFER, RBO);

    // Step 6: Give storage to RBO so depth for sphere
    // GL_DEPTH_COMPONENT16 is 16 bits depth for mobiles
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight);

    // Step 7: Create texture object for texture
    glGenTextures(1, &fboTexture);

    // Step 8: Bind with texture object
    glBindTexture(GL_TEXTURE_2D, fboTexture);

    // Step 9: Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Step 10: Give storage to texture object
    // last NULL is empty texture, GL_UNSIGNED_SHORT_5_6_5 is 5+6+5=16 for 16 bits and bit for RGB RED 5, GREEN 6, for BLUE 5, why green have one bit extra for green? beacuse green light is senitive for human eyes
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL);
    
    // Step 11: generate texture mipmaps
    glGenerateMipmap(GL_TEXTURE_2D);

    // Step 12: give above empty texture to framebuffer
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTexture, 0);

    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, RBO);
    
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        fprintf(gpFile, "Frame Buffer Object Incomplete\n");
        return False;
    }
    // Step 13: Unbind FBO
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return True;
}

void printGLInfo(void)
{
	// variable declarations
	GLint numExtensions, i;
	
	// code
    fprintf(gpFile, "OpenGL Information \n");
    
    fprintf(gpFile, "****************** \n");
    
    fprintf(gpFile, "OpenGL Vendor : %s \n", glGetString(GL_VENDOR));
    fprintf(gpFile, "OpenGL Renderer : %s \n", glGetString(GL_RENDERER));
    fprintf(gpFile, "OpenGL Version : %s \n", glGetString(GL_VERSION));
	
	fprintf(gpFile, "GLSL Version : %s \n", glGetString(GL_SHADING_LANGUAGE_VERSION));
    
	// Get no. of extensions
	glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);
	
	fprintf(gpFile, "Number of Extensions = %d \n", numExtensions);
	
	// print opengl extensions
	for(i = 0; i < numExtensions; i++)
	{
		//fprintf(gpFile, "%s \n", glGetStringi(GL_EXTENSIONS, i));
	}
	
    fprintf(gpFile, "****************** \n");
}

int initialize_sphere(void)
{
    // function declarations
    void resize_sphere(int, int);
    void uninitialize_sphere(void);

    // variable declarations
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
    

    // PER FRAGMENT
    // step 1 (Write the shaders source code)
    const GLchar *vertexShaderSourceCode_pf =
        "#version 460 core\n"\
        
        "in vec4 aPosition;\n"\
        "in vec3 aNormal;\n"\
        
        "uniform mat4 uModelMatrix;\n"\
        "uniform mat4 uViewMatrix;\n"\
        "uniform mat4 uProjectionMatrix;\n"\
        "uniform vec4 uLightPosition[3];\n"\
        "uniform int uLKeyIsPressed;\n"\
        
        "out vec3 out_transformedNormals;\n"\
        "out vec3 out_lightDirection[3];\n"\
        "out vec3 out_viewerVector;\n"\
        
        "void main(void)\n"\
        "{\n"\
            "gl_Position=uProjectionMatrix*uViewMatrix*uModelMatrix*aPosition;\n"\
            "if(uLKeyIsPressed == 1)\n"\
            "{\n"\
                "vec4 eyeCoordinate = uViewMatrix * uModelMatrix * aPosition;\n"\
                "mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n"\
                "out_transformedNormals = normalMatrix * aNormal;\n"\
                "for(int i = 0; i < 3; i++)\n"\
                "{\n"\
                    "out_lightDirection[i] = normalize(vec3(uLightPosition[i] - eyeCoordinate));\n"\
                "}\n"\
                    "out_viewerVector = -eyeCoordinate.xyz;\n"\
            "}\n"\
        "}\n";

        // step 2 (Create the shader object)
    GLuint vertexShaderObject_pf = glCreateShader(GL_VERTEX_SHADER); // parameter of what type of object of shader

    // step 3 (Give shader source code to shader object)
    glShaderSource(vertexShaderObject_pf, 1, (const GLchar **)&vertexShaderSourceCode_pf, NULL); // 1st para - kunala dyaycha aahe,  2nd Parameter - how many shader you are giving, 3rd para - array of source codes, 4th para - if you give multiple shaders in third parameter then we have to give base address of array of length of every shader in that array, here we are giving 1 hence it is NULL

    // step 4 (Compile the shader)
    glCompileShader(vertexShaderObject_pf);

    // step 5 shader compilation error checking
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetShaderiv(vertexShaderObject_pf, GL_COMPILE_STATUS, &status);

    if (status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject_pf, infoLogLength, NULL, szInfoLog); // 3rd parameter - actual written length
                fprintf(gpFile, "Vertex shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // FRAGMENT SHADER
    const GLchar *fragmentShaderSourceCode_pf =
        "#version 460 core\n"\
        
        "in vec3 out_transformedNormals;\n"\
        "in vec3 out_lightDirection[3];\n"\
        "in vec3 out_viewerVector;\n"\
        
        "uniform vec3 uLa[3];\n"\
        "uniform vec3 uLd[3];\n"\
        "uniform vec3 uLs[3];\n"\
        "uniform vec3 uKa;\n"\
        "uniform vec3 uKd;\n"\
        "uniform vec3 uKs;\n"\
        "uniform float uMaterialShininess;\n"\
        "uniform int uLKeyIsPressed;\n"\
        
        "out vec4 FragColor;\n"\
        
        "void main(void)\n"\
        "{\n"\
            "vec3 phong_ADS_Light = vec3(0.0f, 0.0f, 0.0f);\n"\
            "if(uLKeyIsPressed == 1)\n"\
            "{\n"\
                "vec3 normalizedTransformedNormals = normalize(out_transformedNormals);\n"\
                "vec3 normalizedLightDirection[3];\n"\
                "for(int i = 0; i < 3; i++)\n"\
                "{\n"
                "normalizedLightDirection[i] = normalize(out_lightDirection[i]);\n"\
                "}\n"\
            
                "vec3 normalizedViewerVector = normalize(out_viewerVector);\n"\
                "vec3 ambientLight[3];\n"\
                "vec3 lightDirection[3];\n"\
                "vec3 diffuseLight[3];\n"\
                "vec3 reflectionVector[3];\n"\
                "vec3 specularLight[3];\n"\
                
                "for(int i = 0; i<3;i++)\n"\
                "{\n"\
                    "ambientLight[i] = uLa[i] * uKa;\n"\
                    "diffuseLight[i] = uLd[i] * uKd * max(dot(normalizedLightDirection[i], normalizedTransformedNormals), 0.0);\n"\
                    "reflectionVector[i] = reflect(-normalizedLightDirection[i], normalizedTransformedNormals);\n"\
                    "specularLight[i] = uLs[i] * uKs * pow(max(dot(reflectionVector[i], normalizedViewerVector), 0.0f), uMaterialShininess);\n"\
                    "phong_ADS_Light = phong_ADS_Light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n"\
                "}\n"\
            "}\n"\
            "else\n"\
            "{\n"\
                "phong_ADS_Light = vec3(1.0f, 1.0f, 1.0f);\n"\
            "}\n"\
            "FragColor=vec4(phong_ADS_Light, 1.0f);\n"\
        "}\n";

    GLuint fragmentShaderObject_pf = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragmentShaderObject_pf, 1, (const GLchar **)&fragmentShaderSourceCode_pf, NULL);

    glCompileShader(fragmentShaderObject_pf);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetShaderiv(fragmentShaderObject_pf, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject_pf, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "Fragment shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // Create, attach, link shader program object
    shaderProgramObject_pf_sphere = glCreateProgram();

    glAttachShader(shaderProgramObject_pf_sphere, vertexShaderObject_pf);
    glAttachShader(shaderProgramObject_pf_sphere, fragmentShaderObject_pf);

    // bind shader attribute at a certain index in shader to same index in host program
    glBindAttribLocation(shaderProgramObject_pf_sphere, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_pf_sphere, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_pf_sphere);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

    glGetProgramiv(shaderProgramObject_pf_sphere, GL_LINK_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject_pf_sphere, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "shader Program Link Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        uninitialize_sphere();
    }

    // get the required uniformed location from the shader
    modelMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uModelMatrix");
    viewMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uViewMatrix");
    projectionMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uProjectionMatrix");
    laUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[0]");
    ldUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[0]");
    lsUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[0]");
    lightPositionUniform_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[0]");

    laUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[1]");
    ldUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[1]");
    lsUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[1]");
    lightPositionUniform_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[1]");

    laUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[2]");
    ldUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[2]");
    lsUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[2]");
    lightPositionUniform_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[2]");

    kaUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKa");
    kdUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKd");
    ksUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKs");
    materialShininessUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uMaterialShininess");

    LKeyPressUniform_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLKeyIsPressed");
    
    getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices = getNumberOfSphereVertices();
    gNumElements = getNumberOfSphereElements();

    // Vertex array object for arrays of vertex attributes
    glGenVertexArrays(1, &gVao_sphere);
    glBindVertexArray(gVao_sphere);

    // position
    // step 1 : this array is in cpu memory and to put this in gpu memory create buffer in gpu memory
    glGenBuffers(1, &gVbo_sphere_position); // 1st para - how many array, 2nd para - vbo - vertex buffer object (ID of buffer in gpu)

    // step 2
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);

    // step 3
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_vertices), sphere_vertices, GL_STATIC_DRAW); // 1st - buffer kutha bind jhala aahe , 2nd - size of buffer, 3rd - data, 4th - type of data(static or dynamic)

    // step 4
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);

    // step 5
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);

    // step 6
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // normal vbo
    glGenBuffers(1, &gVbo_sphere_normal);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // element vbo
    glGenBuffers(1, &gVbo_sphere_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    glBindVertexArray(0);
    //  From here onwards OpenGL code starts
    // tell openGL to choose the color to clear the screen
    glClearDepth(1.0f);      // depth buffer madhe jaa and saglya value change karayche 1 la
    glEnable(GL_DEPTH_TEST); // depth test enable
    glDepthFunc(GL_LEQUAL);  // lequal mhanje tay tay fragments la pass kar jyachyi value clearDepth value peksha less asel.....lEqual mhanje less than or equal to
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    perspectiveProjectionMatrix_sphere = vmath::mat4::identity(); // this is analogous to glLoadIdentity in FFP

    // initialization of three lights
    light_sphere[0].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].diffused = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].specular = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);


    light_sphere[1].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[1].diffused = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    light_sphere[1].specular = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    

    light_sphere[2].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[2].diffused = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    light_sphere[2].specular = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);


    // warm up resize
    resize_sphere(FBO_WIDTH, FBO_HEIGHT);
    return (0);
}

void resize_sphere(int width, int height)
{
    // code
    // if height becomes less than 0 it make it 1
    if (height <= 0)
    {
        height = 1;
    }

    // set the viewport
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

    perspectiveProjectionMatrix_sphere = vmath::perspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
}

// ======================================================================================================
// resize() Function - Handles Window Resizing
// ======================================================================================================
void resize(int width, int height)
{
    // Update global window dimensions for use in drawing text.
    currentWinWidth = width;
    currentWinHeight = height;

    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }
	
	// Do prespective Projection
	// Projection transformation					
	perspectiveProjectionMatrix = vmath::perspective(45.0f, 	// FOV-Y = field of view
        (GLfloat)width/ (GLfloat)height, 	// aspect ration
        0.1f,	// near
        100.0f);	// far

	// Set the viewport
	// viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
	
}

// ======================================================================================================
// display() Function - Contains Drawing Commands for a Single Frame
// ======================================================================================================
void display(void)
{
    void resize(int width, int height);
    void display_sphere(void);
    // code

    // call sphere related code
    if(fboResult == 0) // means initialize_sphere executed successfully in initilize()
    {
        display_sphere();
    }
    // call cube's resize to compensate sphere's resize
    resize(currentWinWidth, currentWinHeight);
    
    
    // clear color again to compensate clear color of sphere
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // use shader program object
    glUseProgram(shaderProgramObject);

    // CUBE
    // trasnformation
    vmath::mat4 rotationMatrixX = vmath::mat4::identity();
    vmath::mat4 rotationMatrixY = vmath::mat4::identity();
    vmath::mat4 rotationMatrixZ = vmath::mat4::identity();

    mat4 modelViewMatrix = mat4::identity(); // this is analogous to glLoadIdentity in display for model view matrix
    mat4 translationMatrix = mat4::identity();
    mat4 rotationMatrix = mat4::identity();
    rotationMatrixX = vmath::rotate(CubeAngle, 1.0f, 0.0f, 0.0f);
    rotationMatrixY = vmath::rotate(CubeAngle, 0.0f, 1.0f, 0.0f);
    rotationMatrixZ = vmath::rotate(CubeAngle, 0.0f, 0.0f, 1.0f);
    rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ;
    translationMatrix = vmath::translate(0.0f, 0.0f, -6.0f);
    vmath::mat4 scaleMatrix = vmath::mat4::identity();
    scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);
    modelViewMatrix = translationMatrix * scaleMatrix * rotationMatrix; // order is important
    mat4 modelViewPorjectionMatrix = vmath::mat4::identity();
    modelViewPorjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix; // order is important

    // send above matrix to the shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewPorjectionMatrix);

    // for texture
    // konta texture active aahe
    glActiveTexture(GL_TEXTURE0);

    glBindTexture(GL_TEXTURE_2D, fboTexture);

    glUniform1i(textureSamplerUniform, 0); // 2nd parameter - index of sampler i.e 0,

    // bind with vao
    glBindVertexArray(vao);

    // draw the vertex arrays
    glDrawArrays(GL_TRIANGLES, 0, 6);   // Front face
    glDrawArrays(GL_TRIANGLES, 6, 6);   // Right face
    glDrawArrays(GL_TRIANGLES, 12, 6);  // Back face
    glDrawArrays(GL_TRIANGLES, 18, 6);  // Left face
    glDrawArrays(GL_TRIANGLES, 24, 6);  // Top face
    glDrawArrays(GL_TRIANGLES, 30, 6);  // Bottom face

    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(0);

    // unuseded shader program object
    glUseProgram(0);

    // Swap buffers
    glXSwapBuffers(gpDisplay, window);
}

void display_sphere(void)
{
    void resize_sphere(int, int);
    // do FBO related changes
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    }

    // call sphere's resize to compensate the cube's resize
    resize_sphere(FBO_WIDTH, FBO_HEIGHT);

    // call clearcolor of sphere to compensate the effect of clearcolor of cube
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    // code
    // clear openGL buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Use per-fragment lighting shader
    glUseProgram(shaderProgramObject_pf_sphere);
    

    float theta = (Angle * (M_PI / 180.0f));
    float x = 5.0f + 5.0f * sin(theta);
    float z = 0.0f + 5.0f * cos(theta);
    light_sphere[0].position = vmath::vec4(x, 0.0f, z, 1.0f);

    float z1 = 5.0f + 5.0f * sin(theta);
    float y = 0.0f + 5.0f * cos(theta);
    light_sphere[1].position = vmath::vec4(0.0f, y, z1, 1.0f);

    float y1 = 5.0f + 5.0f * sin(theta);
    float x1 = 0.0f + 5.0f * cos(theta);
    light_sphere[2].position = vmath::vec4(x1, y1, 0.0f, 1.0f);

    vmath::mat4 modelMatrix = vmath::mat4::identity(); // this is analogous to glLoadIdentity in display for model view matrix
    vmath::mat4 ViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();

    translationMatrix = vmath::mat4::identity();
    translationMatrix = vmath::translate(0.0f, 0.0f, -2.0f);
    modelMatrix = translationMatrix; // order is important
    
    // Set uniforms for per-fragment shader
    glUniformMatrix4fv(modelMatrixUniform_pf_sphere, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform_pf_sphere, 1, GL_FALSE, ViewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform_pf_sphere, 1, GL_FALSE, perspectiveProjectionMatrix_sphere);

    // Set lighting uniforms for per-fragment shader
    if (bLight_sphere)
    {
        glUniform3fv(laUniform_pf_sphere[0], 1, light_sphere[0].ambient);
        glUniform3fv(ldUniform_pf_sphere[0], 1, light_sphere[0].diffused);
        glUniform3fv(lsUniform_pf_sphere[0], 1, light_sphere[0].specular);
        glUniform4fv(lightPositionUniform_sphere[0], 1, light_sphere[0].position);

        glUniform3fv(laUniform_pf_sphere[1], 1, light_sphere[1].ambient);
        glUniform3fv(ldUniform_pf_sphere[1], 1, light_sphere[1].diffused);
        glUniform3fv(lsUniform_pf_sphere[1], 1, light_sphere[1].specular);
        glUniform4fv(lightPositionUniform_sphere[1], 1, light_sphere[1].position);

        glUniform3fv(laUniform_pf_sphere[2], 1, light_sphere[2].ambient);
        glUniform3fv(ldUniform_pf_sphere[2], 1, light_sphere[2].diffused);
        glUniform3fv(lsUniform_pf_sphere[2], 1, light_sphere[2].specular);
        glUniform4fv(lightPositionUniform_sphere[2], 1, light_sphere[2].position);

        glUniform3fv(kaUniform_pf_sphere, 1, materialAmbient_sphere);
        glUniform3fv(kdUniform_pf_sphere, 1, materialDiffuse_sphere);
        glUniform3fv(ksUniform_pf_sphere, 1, materialSpecular_sphere);

        glUniform1f(materialShininessUniform_pf_sphere, materialShininess_sphere);
        glUniform1i(LKeyPressUniform_sphere, 1);
    }
    else
    {
        glUniform1i(LKeyPressUniform_sphere, 0);
    }

    // bind with vao
    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    // draw the vertex arrays
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);

    glBindVertexArray(0);

    // unuseded shader program object
    glUseProgram(0);

    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

// ======================================================================================================
// update() Function - Placeholder for Animation/Game Logic
// ======================================================================================================
void update(void)
{
    CubeAngle += 0.5f; // Speed for X rotation
    if (CubeAngle >= 360.0f) {
        CubeAngle -= 360.0f;
    }
    
    // Update sphere light angle
    Angle += 0.5f;
    if (Angle >= 360.0f) {
        Angle -= 360.0f;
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

    if(fboResult == 0)
    {
        uninitialize_sphere();
    }

    if(RBO)
    {
        glDeleteRenderbuffers(1, &RBO);
        RBO = 0;
    }

    if(FBO)
    {
        glDeleteFramebuffers(1, &FBO);
        FBO = 0;
    }

    if(fboTexture)
    {
        glDeleteTextures(1, &fboTexture);
        fboTexture = 0;
    }

    if(vbo_texture)
	{
		glDeleteBuffers(1, &vbo_texture);
		vbo_texture = 0;
	}
	
    // free vbo_position
	if(vbo_position)
	{
		glDeleteBuffers(1, &vbo_position);
		vbo_position = 0;
	}
	
	// free vao
	if(vao)
	{
		glDeleteVertexArrays(1, &vao);
		vao = 0;
	}
	
    // Detach and Delete shaderProgramObject and shaderobjects
	// Generic for all shaders any no. and type
	if(shaderProgramObject)
	{
		glUseProgram(shaderProgramObject);
		
		GLint numShaders = 0;
		
		// Get number of shaders
		glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
		
		if(numShaders > 0)
		{
			// create an array to hold shader objects
			GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
			
			if(pShaders != NULL)
			{
				// get shader objects
				glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
				
				// loop for shaders, detach, delete
				for(GLint i = 0; i < numShaders; i++)
				{
					glDetachShader(shaderProgramObject, pShaders[i]);
					glDeleteShader(pShaders[i]);
					pShaders[i] = 0;
				}
			}
			
			// free
			free(pShaders);
			pShaders = 0;
		}
		
		// delete
		glUseProgram(0);
		glDeleteProgram(shaderProgramObject);
		shaderProgramObject = 0;
	}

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

void uninitialize_sphere(void)
{
    
    // code
    // free vbo of position
    if (gVbo_sphere_position)
    {
        glDeleteBuffers(1, &gVbo_sphere_position);
        gVbo_sphere_position = 0;
    }

    if (gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }

    if (gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }

    // free vao of position
    if (gVao_sphere)
    {
        glDeleteVertexArrays(1, &gVao_sphere);
        gVao_sphere = 0;
    }

    // detach, delete shaderobject and delete shader program objects
    if (shaderProgramObject_pf_sphere)
    {
        glUseProgram(shaderProgramObject_pf_sphere);
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_ATTACHED_SHADERS, &numShaders);
        if (numShaders > 0)
        {
            GLuint *pShaders = (GLuint *)malloc(numShaders * sizeof(GLuint));
            if (pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_pf_sphere, numShaders, NULL, pShaders);
                for (GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_pf_sphere, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            free(pShaders);
            pShaders = NULL;
        }
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_pf_sphere);
        shaderProgramObject_pf_sphere = 0;
    }

    
}
