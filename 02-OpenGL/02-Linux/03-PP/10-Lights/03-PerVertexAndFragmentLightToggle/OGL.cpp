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
GLuint shaderProgramObject_PV = 0;
GLuint shaderProgramObject_PF = 0;

enum
{
	AMC_ATTRIBUTE_POSITION = 0,
	AMC_ATTRIBUTE_NORMAL = 1,
};

GLuint gVao_sphere = 0;
GLuint gVbo_sphere_position = 0;
GLuint gVbo_sphere_normal = 0;
GLuint gVbo_sphere_element = 0;

// Matrices - PV
GLuint PV_modelMatrixUniform = 0;
GLuint PV_viewMatrixUniform = 0;
GLuint PV_projectionMatrixUniform = 0;

// Matrices - PF
GLuint PF_modelMatrixUniform = 0;
GLuint PF_viewMatrixUniform = 0;
GLuint PF_projectionMatrixUniform = 0;

// PV
// Lights
GLuint PV_laUniform = 0;   // light ambient
GLuint PV_ldUniform = 0;   // light diffused
GLuint PV_lsUniform = 0;   // light specular
GLuint PV_lightPositionUniform = 0;

// Materials
GLuint PV_kaUniform = 0;   // material ambient
GLuint PV_kdUniform = 0;   // material diffused
GLuint PV_ksUniform = 0;   // material specular
GLuint PV_materialShininessUniform = 0;

// Other
GLuint PV_lightKeyPressedUniform = 0;

// PF
// Lights
GLuint PF_laUniform = 0;   // light ambient
GLuint PF_ldUniform = 0;   // light diffused
GLuint PF_lsUniform = 0;   // light specular
GLuint PF_lightPositionUniform = 0;

// Materials
GLuint PF_kaUniform = 0;   // material ambient
GLuint PF_kdUniform = 0;   // material diffused
GLuint PF_ksUniform = 0;   // material specular
GLuint PF_materialShininessUniform = 0;

// Other
GLuint PF_lightKeyPressedUniform = 0;

mat4 perspectiveProjectionMatrix;

// sphere related variables
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];

GLfloat gNumVertices;
GLfloat gNumElements;

Bool bPerVertexLight = False;
Bool bPerFragmentLight = False;

// Light and Materials
// Lights
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};  // no light
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};  // white light
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white light
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};   // x,y,z,w

// Materials
GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};   // white color of object
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};  // white
GLfloat materialShininess = 50.0f;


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
                    bFullscreen = !bFullscreen;
                    if (bFullscreen == True)
                    {
                        toggleFullscreen();
                    }
                    else
                    {
                        toggleFullscreen();
                    }
                    break;
                default:
                    break;
                }

                // Get the ASCII representation of the pressed key.
                XLookupString(&event.xkey, keys, sizeof(keys), NULL, NULL);
                switch (keys[0])
                {
                    case 'Q':
                    case 'q':
                        bDone = True; // Set flag to exit the main loop.
                    break;
            
                    case 'F':
                    case 'f':
                        if (bPerFragmentLight == False)
                        {
                            bPerFragmentLight = True;
                        }
                        else
                        {              
                            bPerFragmentLight = False;
                        }
                    break;
                    
                    case 'V':
                    case 'v':
                        if (bPerVertexLight == True)
                        {                
                            bPerVertexLight = False;
                            bPerFragmentLight = True;
                        }
                        else if(bPerFragmentLight == True)
                        {   
                            bPerFragmentLight = False;           
                            bPerVertexLight = True;
                        }
                    break;
            
                    case 'L':
                    case 'l':
                            
                        if (bPerVertexLight == False)
                        {
                            bPerVertexLight = True;
                        }
                        else
                        {              
                            bPerVertexLight = False;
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
	const GLchar *PV_vertexShaderSourceCode = 
	"#version 460 core\n " \
	
	"in vec4 aPosition; \n"\
    "in vec3 aNormal; \n"\
	
	"uniform mat4 uMMatrix; \n"\
	"uniform mat4 uVMatrix; \n"\
	"uniform mat4 uPMatrix; \n"\
	
    "uniform vec3 uLA; \n"\
    "uniform vec3 uLD; \n"\
    "uniform vec3 uLS; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    "uniform float uMaterialShininess; \n"\
    
    "uniform vec4 uLightPosition; \n"\
	"uniform int uLightKeyPressed; \n"\
	
	"out vec3 out_phong_ads_light; \n"\
	
	"void main(void)\n"\
	
	"{\n"\
	
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
        
        "if (uLightKeyPressed == 1)\n"\
        "{"\
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
            "vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"\
            "vec3 lightDirection = normalize(vec3(uLightPosition - eyeCoordinates)); \n"\
            
            "vec3 ambientLight = uLA * uKA; \n"\
            "vec3 diffuseLight = uLD * uKD * max(dot(lightDirection, transformedNormal), 0.0); \n"\
            "vec3 reflectionVector = reflect(-lightDirection, transformedNormal); \n"\
            "vec3 viewerVector = normalize(-eyeCoordinates.xyz); \n"\
            "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, viewerVector), 0.0), uMaterialShininess); \n"\

            "out_phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
        "}"\
        
        "else\n"\
        "{"\
            "out_phong_ads_light = vec3(1.0, 1.0, 1.0); \n"\
        "}"\
        
	"}\n"; 
	
	// 2. create shader object
	GLuint PV_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
	
	// 3. give the shader source code to shader object
	glShaderSource(PV_vertexShaderObject, 1, (const GLchar **)&PV_vertexShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PV_vertexShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PV_vertexShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PV_vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PV_vertexShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Vertex Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}

    // re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	
    // Per Fragment Vertex Shader
    const GLchar *PF_vertexShaderSourceCode = 
	"#version 460 core\n " \
	
	"in vec4 aPosition; \n"\
    "in vec3 aNormal; \n"\
	
	"uniform mat4 uMMatrix; \n"\
	"uniform mat4 uVMatrix; \n"\
	"uniform mat4 uPMatrix; \n"\
    
    "uniform vec4 uLightPosition; \n"\
	"uniform int uLightKeyPressed; \n"\

    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection; \n"\
    "out vec3 out_viewerVector; \n"\

	"void main(void)\n"\
	
	"{\n"\
	
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
        
        "if (uLightKeyPressed == 2)\n"\
        "{"\
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
            
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
            
            "out_transformedNormal = (normalMatrix * aNormal); \n"\
            
            "out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"\
            
            "out_viewerVector = (-eyeCoordinates.xyz); \n"\
            
        "}"\
        
	"}\n"; 
	
	// 2. create shader object
	GLuint PF_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
	
	// 3. give the shader source code to shader object
	glShaderSource(PF_vertexShaderObject, 1, (const GLchar **)&PF_vertexShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PF_vertexShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PF_vertexShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PF_vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PF_vertexShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Vertex Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	

	// Per Vertex Fragment Shader
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	// 1. write shader source code
	// lighting, textures, colors
	const GLchar* PV_fragmentShaderSourceCode = 
	"#version 460 core \n" \
	
    "out vec4 Fragcolor; \n"\
    "in vec3 out_phong_ads_light; \n"\
	
	"void main(void) \n" \

	"{ \n" \

	    "Fragcolor = vec4(out_phong_ads_light, 1.0f); \n" \

	"} \n" ;

	// 2. create shader object
	GLuint PV_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
	
	// 3. give shader source code to shader object
	glShaderSource(PV_fragmentShaderObject, 1, (const GLchar**)&PV_fragmentShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PV_fragmentShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PV_fragmentShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PV_fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PV_fragmentShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Fragment Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
    // re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
    // Per Fragment, Fragment Shader
    const GLchar* PF_fragmentShaderSourceCode = 
	"#version 460 core \n" \
	
    "out vec4 Fragcolor; \n"\
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection; \n"\
    "in vec3 out_viewerVector; \n"\

    "uniform vec3 uLA; \n"\
    "uniform vec3 uLD; \n"\
    "uniform vec3 uLS; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\

    "uniform float uMaterialShininess; \n"\
    "uniform int uLightKeyPressed; \n"\

	"void main(void) \n" \

	"{ \n" \

        "vec3 phong_ads_light; \n"\
        
        "if (uLightKeyPressed == 2)\n"\
        "{"\
    
            "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
            "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"\
            "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\

            "vec3 ambientLight = uLA * uKA; \n"\
            
            "vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
            
            "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
            
            "vec3 viewerVector = normalize(-normalized_transformedNormal); \n"\
            
            "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
            
            "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\

            "Fragcolor = vec4(phong_ads_light, 1.0f); \n" \
        
        "}"\

        "else\n"\
        "{"\
            "Fragcolor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n" \
        "}"\

	"} \n" ;

	// 2. create shader object
	GLuint PF_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
	
	// 3. give shader source code to shader object
	glShaderSource(PF_fragmentShaderObject, 1, (const GLchar**)&PF_fragmentShaderSourceCode, NULL);
	
	// 4. compile the shader
	glCompileShader(PF_fragmentShaderObject);
	
	// 5. do shader compilation error checking
	glGetShaderiv(PF_fragmentShaderObject, GL_COMPILE_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetShaderiv(PF_fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetShaderInfoLog(PF_fragmentShaderObject, infoLogLength, NULL, szInfoLog);
				
				fprintf(gpFile, "Fragment Shader Compilation Log = %s \n", szInfoLog);
				
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		
		uninitialize();
	}
	
	// Link Per Vertex Shader
	
	// 1. create shaderProgramObject
	shaderProgramObject_PV = glCreateProgram();
	
	// 2. Attach shader objects to shaderProgramObject
	glAttachShader(shaderProgramObject_PV, PV_vertexShaderObject);
	glAttachShader(shaderProgramObject_PV, PV_fragmentShaderObject);
	
	// Bind shader attribute at a certain index in shader to same index in host program
	// memory mapped
	// cpu 0 = gpu 0
	glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_NORMAL, "aNormal");

	// 3. Link shader objects to shaderProgramObject
	glLinkProgram(shaderProgramObject_PV);
	
	// 4. check for link error log
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	glGetProgramiv(shaderProgramObject_PV, GL_LINK_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetProgramiv(shaderProgramObject_PV, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetProgramInfoLog(shaderProgramObject_PV, infoLogLength, NULL, szInfoLog);
				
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
	PV_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uMMatrix");
	PV_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uVMatrix");
    PV_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uPMatrix");
    
    PV_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightPosition");
    PV_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightKeyPressed");
    
    PV_laUniform = glGetUniformLocation(shaderProgramObject_PV, "uLA");
    PV_ldUniform = glGetUniformLocation(shaderProgramObject_PV, "uLD");
    PV_lsUniform = glGetUniformLocation(shaderProgramObject_PV, "uLS");
    
    PV_kdUniform = glGetUniformLocation(shaderProgramObject_PV, "uKD");
    PV_kaUniform = glGetUniformLocation(shaderProgramObject_PV, "uKA");
    PV_ksUniform = glGetUniformLocation(shaderProgramObject_PV, "uKS");

    PV_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PV, "uMaterialShininess");
	
    
    // Link Per Fragment Shaders
	
	// 1. create shaderProgramObject
	shaderProgramObject_PF = glCreateProgram();
	
	// 2. Attach shader objects to shaderProgramObject
	glAttachShader(shaderProgramObject_PF, PF_vertexShaderObject);
	glAttachShader(shaderProgramObject_PF, PF_fragmentShaderObject);
	
	// Bind shader attribute at a certain index in shader to same index in host program
	// memory mapped
	// cpu 0 = gpu 0
	glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_NORMAL, "aNormal");

	// 3. Link shader objects to shaderProgramObject
	glLinkProgram(shaderProgramObject_PF);
	
	// 4. check for link error log
	
	// re initialize
	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;
	
	glGetProgramiv(shaderProgramObject_PF, GL_LINK_STATUS, &status);
	
	if(status == GL_FALSE)
	{
		glGetProgramiv(shaderProgramObject_PF, GL_INFO_LOG_LENGTH, &infoLogLength);
		
		if(infoLogLength > 0)
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			
			if(szInfoLog != NULL)
			{
				glGetProgramInfoLog(shaderProgramObject_PF, infoLogLength, NULL, szInfoLog);
				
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
	PF_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uMMatrix");
	PF_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uVMatrix");
    PF_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uPMatrix");
    
    PF_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightPosition");
    PF_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightKeyPressed");
    
    PF_laUniform = glGetUniformLocation(shaderProgramObject_PF, "uLA");
    PF_ldUniform = glGetUniformLocation(shaderProgramObject_PF, "uLD");
    PF_lsUniform = glGetUniformLocation(shaderProgramObject_PF, "uLS");
    
    PF_kdUniform = glGetUniformLocation(shaderProgramObject_PF, "uKD");
    PF_kaUniform = glGetUniformLocation(shaderProgramObject_PF, "uKA");
    PF_ksUniform = glGetUniformLocation(shaderProgramObject_PF, "uKS");

    PF_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PF, "uMaterialShininess");
	

    getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices = getNumberOfSphereVertices();
    gNumElements = getNumberOfSphereElements();

	
	// provide vertex position, color, normal, texcoord, ...etc
	// no glbegin, glend, glvertex3f, 

	// gl begins
	// 1 step
	// vertex array object for arrays of vertex attributes
	// gVao_sphere can be created anywhere in gpu memory
	glGenVertexArrays(1, &gVao_sphere);
	
	// 2 step
	glBindVertexArray(gVao_sphere);
	
	// 3 step
	// position
	// create a buffer in gpu memory for my array
	glGenBuffers(1, &gVbo_sphere_position);
	
	// array specific buffer
	// data will go in buffer
	// Bind the buffer
	glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);

	// Upload data to the bound buffer
	glBufferData(GL_ARRAY_BUFFER,                   // Target
				 sizeof(sphere_vertices),         // Size of data array in bytes
				 sphere_vertices,                 // Pointer to the data array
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

	
	// gVao_sphere related step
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

    // code
	// transformations
	
	// glloadidentity in display
	// 1. Create the Model-View Matrix
	mat4 modelMatrix = mat4::identity();
	mat4 viewMatrix = mat4::identity();

	// 2. Create the Translation Matrix
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -2.5f); // Translate on the Z-axis
	
	// NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
	
	// 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelMatrix = modelMatrix * translateMatrix;
	
    // Select shader and set uniforms based on lighting mode
    if(bPerVertexLight == True)
    {
        // Use Per-Vertex lighting shader
        glUseProgram(shaderProgramObject_PV);

        // Set matrix uniforms
        glUniformMatrix4fv(PV_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PV_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PV_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

        // Set light uniforms
        glUniform4fv(PV_lightPositionUniform, 1, lightPosition);
        glUniform3fv(PV_laUniform, 1, lightAmbient);
        glUniform3fv(PV_ldUniform, 1, lightDiffuse);
        glUniform3fv(PV_lsUniform, 1, lightSpecular);
        
        // Set material uniforms
        glUniform3fv(PV_kdUniform, 1, materialDiffuse);
        glUniform3fv(PV_kaUniform, 1, materialAmbient);
        glUniform3fv(PV_ksUniform, 1, materialSpecular);
        glUniform1f(PV_materialShininessUniform, materialShininess);
        
        // Enable lighting
        glUniform1i(PV_lightKeyPressedUniform, 1);
    }
    else if(bPerFragmentLight == True)
    {
        // Use Per-Fragment lighting shader
        glUseProgram(shaderProgramObject_PF);

        // Set matrix uniforms
        glUniformMatrix4fv(PF_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PF_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PF_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

        // Set light uniforms
        glUniform4fv(PF_lightPositionUniform, 1, lightPosition);
        glUniform3fv(PF_laUniform, 1, lightAmbient);
        glUniform3fv(PF_ldUniform, 1, lightDiffuse);
        glUniform3fv(PF_lsUniform, 1, lightSpecular);
        
        // Set material uniforms
        glUniform3fv(PF_kdUniform, 1, materialDiffuse);
        glUniform3fv(PF_kaUniform, 1, materialAmbient);
        glUniform3fv(PF_ksUniform, 1, materialSpecular);
        glUniform1f(PF_materialShininessUniform, materialShininess);
        
        // Enable lighting
        glUniform1i(PF_lightKeyPressedUniform, 2);
    }
    else
    {
        // No lighting - use default PV shader
        glUseProgram(shaderProgramObject_PV);
        
        // Set matrix uniforms
        glUniformMatrix4fv(PV_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PV_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PV_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);
        
        // Disable lighting
        glUniform1i(PV_lightKeyPressedUniform, 0);
    }

	// Bind the gVao_sphere before drawing
	glBindVertexArray(gVao_sphere);
	
	// *** draw, either by glDrawTriangles() or glDrawArrays() or glDrawElements()
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);

	// Unload
	// Un-use shaderProgramObject
	glUseProgram(0);
	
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

    // free gVbo_sphere_position
	if(gVbo_sphere_position)
	{
		glDeleteBuffers(1, &gVbo_sphere_position);
		gVbo_sphere_position = 0;
	}
	
    if(gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }
    
    if(gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }
	
	// free gVao_sphere
	if(gVao_sphere)
	{
		glDeleteVertexArrays(1, &gVao_sphere);
		gVao_sphere = 0;
	}
	
    // Detach and Delete shaderProgramObject_PV and shaderobjects
	// Generic for all shaders any no. and type
	if(shaderProgramObject_PV)
	{
		glUseProgram(shaderProgramObject_PV);
		
		GLint numShaders = 0;
		
		// Get number of shaders
		glGetProgramiv(shaderProgramObject_PV, GL_ATTACHED_SHADERS, &numShaders);
		
		if(numShaders > 0)
		{
			// create an array to hold shader objects
			GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
			
			if(pShaders != NULL)
			{
				// get shader objects
				glGetAttachedShaders(shaderProgramObject_PV, numShaders, NULL, pShaders);
				
				// loop for shaders, detach, delete
				for(GLint i = 0; i < numShaders; i++)
				{
					glDetachShader(shaderProgramObject_PV, pShaders[i]);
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
		glDeleteProgram(shaderProgramObject_PV);
		shaderProgramObject_PV = 0;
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
