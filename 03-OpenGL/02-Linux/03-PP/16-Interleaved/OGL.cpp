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

// SOIL
#include <SOIL/SOIL.h>

// Namespaces
using namespace vmath;

// ======================================================================================================
// Macros
// ======================================================================================================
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
    AMC_ATTRIBUTE_NORMAL,
};

GLuint vao = 0;
GLuint vbo = 0;

// Matrices
GLuint modelMatrixUniform = 0;
GLuint viewMatrixUniform = 0;
GLuint projectionMatrixUniform = 0;

mat4 perspectiveProjectionMatrix;

GLuint textureSamplerUniform = 0;

// Rotation angles
float CubeAngle = 0.0f;

// Texture related global variables
GLuint texture_marble;

// Lights
GLuint laUniform = 0;   // light ambient
GLuint ldUniform = 0;   // light diffused
GLuint lsUniform = 0;   // light specular
GLuint lightPositionUniform = 0;

// Materials
GLuint kaUniform = 0;   // material ambient
GLuint kdUniform = 0;   // material diffused
GLuint ksUniform = 0;   // material specular
GLuint materialShininessUniform = 0;

// Other
GLuint lightKeyPressedUniform = 0;

Bool bLight = False;

// Lights
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};	// x,y,z,w

// Materials
GLfloat materialAmbient[] = {0.25f, 0.25f, 0.25f, 1.0f};
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white color of object
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white
GLfloat materialShininess = 128.0f;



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
                        
                    if (bLight == False)
                    {
                        bLight = True;
                    }
                    else
                    {              
                        bLight = False;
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
    Bool LoadGLTexture(GLuint *texture, const char *imageFilePath);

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
	"in vec4 aColor; \n"\
    "in vec2 aTexCoord; \n"\
    "in vec3 aNormal; \n"\
	
	"uniform mat4 uMMatrix; \n"\
	"uniform mat4 uVMatrix; \n"\
	"uniform mat4 uPMatrix; \n"\
    
    "uniform vec4 uLightPosition; \n"\
	"uniform int uLightKeyPressed; \n"\

    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection; \n"\
    "out vec3 out_viewerVector; \n"\

	"out vec4 fs_in_color; \n"\
    "out vec2 TexCoord; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
        
        "TexCoord = aTexCoord; \n"\

        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
		
		"fs_in_color = aColor; \n"\

        "if (uLightKeyPressed == 1)\n"\
        "{"\
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
            
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
            
            "out_transformedNormal = (normalMatrix * aNormal); \n"\
            
            "out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"\
            
            "out_viewerVector = (-eyeCoordinates.xyz); \n"\
            
        "}"\
        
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
	
	"in vec4 fs_in_color; \n"\
    "in vec2 TexCoord; \n"\
	
	"out vec4 Fragcolor; \n"\

    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection; \n"\
    "in vec3 out_viewerVector; \n"\

    "uniform vec4 uLA; \n"\
    "uniform vec4 uLD; \n"\
    "uniform vec4 uLS; \n"\
    
    "uniform vec4 uKA; \n"\
    "uniform vec4 uKD; \n"\
    "uniform vec4 uKS; \n"\

    "uniform float uMaterialShininess; \n"\
    "uniform int uLightKeyPressed; \n"\
	
    "uniform sampler2D uTextureSampler; \n"\

	"void main(void) \n" \

	"{ \n" \
        "vec4 phong_ads_light; \n"\

        "if (uLightKeyPressed == 1)\n"\
        "{"\
    
            "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
            "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"\
            "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\

            "vec4 ambientLight = uLA * uKA; \n"\
            
            "float diffuseFactor = max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
            "vec4 diffuseLight = uLD * uKD * diffuseFactor; \n"\
            
            "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
            
            "float specularFactor = pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
            "vec4 specularLight = uLS * uKS * specularFactor * diffuseFactor; \n"\
            
            "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\

            "Fragcolor = fs_in_color * texture(uTextureSampler, TexCoord) * phong_ads_light; \n" \
        
        "}"\

        "else\n"\
        "{"\
            "Fragcolor = fs_in_color * texture(uTextureSampler, TexCoord); \n" \
        "}"\

		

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
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor"); // New: Bind color attribute
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");
	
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
	modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMMatrix");
	viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uVMatrix");
    projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uPMatrix");
    
    lightPositionUniform = glGetUniformLocation(shaderProgramObject, "uLightPosition");
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    laUniform = glGetUniformLocation(shaderProgramObject, "uLA");
    ldUniform = glGetUniformLocation(shaderProgramObject, "uLD");
    lsUniform = glGetUniformLocation(shaderProgramObject, "uLS");
    
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");

    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
	
    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");

	// provide vertex position, color, normal, texcoord, ...etc
	// no glbegin, glend, glvertex3f, 

    const GLfloat cube_PCNT[] =
    {
        // front
        // position				// color			 // normals				// texcoords
        1.0f,  1.0f,  1.0f,	1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	1.0f, 1.0f,
        -1.0f,  1.0f,  1.0f,	1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	0.0f, 1.0f,
        -1.0f, -1.0f,  1.0f,	1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	0.0f, 0.0f,
        1.0f, -1.0f,  1.0f,	1.0f, 0.0f, 0.0f,	 0.0f,  0.0f,  1.0f,	1.0f, 0.0f,
                            
        // right			 
        // position				// color			 // normals				// texcoords
        1.0f,  1.0f, -1.0f,	0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	1.0f, 1.0f,
        1.0f,  1.0f,  1.0f,	0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	0.0f, 1.0f,
        1.0f, -1.0f,  1.0f,	0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	0.0f, 0.0f,
        1.0f, -1.0f, -1.0f,	0.0f, 0.0f, 1.0f,	 1.0f,  0.0f,  0.0f,	1.0f, 0.0f,
                            
        // back				 
        // position				// color			 // normals				// texcoords
        1.0f,  1.0f, -1.0f,	1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	1.0f, 1.0f,
        -1.0f,  1.0f, -1.0f,	1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	0.0f, 1.0f,
        -1.0f, -1.0f, -1.0f,	1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	0.0f, 0.0f,
        1.0f, -1.0f, -1.0f,	1.0f, 1.0f, 0.0f,	 0.0f,  0.0f, -1.0f,	1.0f, 0.0f,
                            
        // left				 
        // position				// color			 // normals				// texcoords
        -1.0f,  1.0f,  1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	1.0f, 1.0f,
        -1.0f,  1.0f, -1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	0.0f, 1.0f,
        -1.0f, -1.0f, -1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	0.0f, 0.0f,
        -1.0f, -1.0f,  1.0f,	1.0f, 0.0f, 1.0f,	-1.0f,  0.0f,  0.0f,	1.0f, 0.0f,
                            
        // top				 
        // position				// color			 // normals				// texcoords
        1.0f,  1.0f, -1.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	1.0f, 1.0f,
        -1.0f,  1.0f, -1.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	0.0f, 1.0f,
        -1.0f,  1.0f,  1.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	0.0f, 0.0f,
        1.0f,  1.0f,  1.0f,	0.0f, 1.0f, 0.0f,	 0.0f,  1.0f,  0.0f,	1.0f, 0.0f,
                            
        // bottom			 
        // position				// color			 // normals				// texcoords
        1.0f, -1.0f,  1.0f,	1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	1.0f, 1.0f,
        -1.0f, -1.0f,  1.0f,	1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	0.0f, 1.0f,
        -1.0f, -1.0f, -1.0f,	1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	0.0f, 0.0f,
        1.0f, -1.0f, -1.0f,	1.0f, 0.5f, 0.0f,	 0.0f, -1.0f,  0.0f,	1.0f, 0.0f,
    };

	// gl begins
	// 1 step
	// vertex array object for arrays of vertex attributes
	// vao can be created anywhere in gpu memory
	glGenVertexArrays(1, &vao);
	
	// 2 step
	glBindVertexArray(vao);
	
    // create a common vbo 
	glGenBuffers(1, &vbo);
	
	// array specific buffer
	// data will go in buffer
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	// Upload data to the bound buffer
	glBufferData(GL_ARRAY_BUFFER,                   // Target
				 sizeof(cube_PCNT),         // Size of data array in bytes android - 24 * 11 * 4
				 cube_PCNT,                 // Pointer to the data array
				 GL_STATIC_DRAW);                   // Usage hint

    // for position 11 -stride, 0 - position is first
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (void*)(0 * sizeof(float)));

    // for color 11 - stride, 3 - color
    glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (void*)(3 * sizeof(float)));

    // for normal 11 - stride, 6 - normal
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (void*)(6 * sizeof(float)));

    // for texcoord 11 - stride, 9 - texcoord
    glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (void*)(9 * sizeof(float)));

	// 5 step
	// Enable binding point
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
	
    glBindBuffer(GL_ARRAY_BUFFER, 0);
	
	// vao related step
	glBindVertexArray(0);
	
	// gl ends
	
	// Depth Related Code
	glClearDepth(1.0f);			// 
	glEnable(GL_DEPTH_TEST);	//
	glDepthFunc(GL_LEQUAL);		// 
	
    // 3. Set OpenGL Clear Color
    // Sets the color that glClear(GL_COLOR_BUFFER_BIT) will use (RGBA values).
    // Here, it's set to solid blue.
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // Load Textures
	if(LoadGLTexture(&texture_marble, "Marble.bmp") == False)
	{
		fprintf(gpFile, "LoadGLTexture Failed for Kundali \n");
        return (-6);
	}

    return 0; // Initialization successful.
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

Bool LoadGLTexture(GLuint *texture, const char *imageFilePath)
{
	// variable declarations
	Bool bResult = False;
	int width, height;
    unsigned char *imageData = NULL;

	// code
	// Load the bitmap as image
	imageData = SOIL_load_image(imageFilePath, &width, &height, NULL, SOIL_LOAD_RGB);
	
    if(imageData == NULL)
    {
        fprintf(gpFile, "Failed to load Image File. \n");
        return (False);
    }

	if(imageData)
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
		
		// Specify the texture image data to OpenGL
		// Parameters:
		// target: GL_TEXTURE_2D
		// level: 0 (base mipmap level)
		// internalformat: GL_RGB (OpenGL will store it as 3 components)
		// width, height: dimensions of the image
		// border: Must be 0
		// format: GL_BGR_EXT (format of the pixel data you are providing)
		// type: GL_UNSIGNED_BYTE (data type of each color component)
		// data: pointer to the image data
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, imageData);

		// Generate mipmaps AFTER sending the base image
		glGenerateMipmap(GL_TEXTURE_2D);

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
    // --- OpenGL Drawing ---

    // 1. Clear the Color Buffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(shaderProgramObject);

    // 1. Create the Model-View Matrix (start as identity)
    mat4 modelMatrix = mat4::identity();
	mat4 viewMatrix = mat4::identity();

    // 2. Create the Translation Matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -7.0f);

    // 3. Apply Translation FIRST (to move the object to its position)
    // This ensures subsequent rotations are around the object's own center
    modelMatrix = modelMatrix * translateMatrix;

    // 4. Create and Apply Individual Rotation Matrices
    mat4 rotateMatrixX = vmath::rotate(CubeAngle, 1.0f, 0.0f, 0.0f);
    mat4 rotateMatrixY = vmath::rotate(CubeAngle, 0.0f, 1.0f, 0.0f);
    mat4 rotateMatrixZ = vmath::rotate(CubeAngle, 0.0f, 0.0f, 1.0f);
	
	mat4 cube_rotationMatrix = rotateMatrixX * rotateMatrixY * rotateMatrixZ;

	mat4 scaleMatrix = mat4::identity();

	scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);

    // Apply rotations:
    // This order means Z-axis rotation happens first, then X-axis, then Y-axis.
    // The previous rotation affects the axis of the next rotation.
    modelMatrix = modelMatrix * scaleMatrix * cube_rotationMatrix;	// rotate about itself

    glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

    if(bLight == True)
    {
        // if 1 in shader then light
        glUniform4fv(lightPositionUniform, 1, lightPosition);
        glUniform4fv(laUniform, 1, lightAmbient);
        glUniform4fv(ldUniform, 1, lightDiffuse);
        glUniform4fv(lsUniform, 1, lightSpecular);
        
        glUniform4fv(kdUniform, 1, materialDiffuse);
        glUniform4fv(kaUniform, 1, materialAmbient);
        glUniform4fv(ksUniform, 1, materialSpecular);
        glUniform1f(materialShininessUniform, materialShininess);
        
        glUniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        // no light in shader
        glUniform1i(lightKeyPressedUniform, 0);
    }


    // Activate texture unit 0
    glActiveTexture(GL_TEXTURE0);
    
    // Bind the texture (texture_kundali) to texture unit 0
    glBindTexture(GL_TEXTURE_2D, texture_marble);
    
    glUniform1i(textureSamplerUniform, 0);

    glBindVertexArray(vao);
    
	// Now draw using indices
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 4, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 8, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 12, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 16, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 20, 4);


    glUseProgram(0);
    
    // --- Buffer Swap ---
    glXSwapBuffers(gpDisplay, window);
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
	
    // free vbo
	if(vbo)
	{
		glDeleteBuffers(1, &vbo);
		vbo = 0;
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
