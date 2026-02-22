//
//  Window.m
//
//  Created by Yashraj Gaikwad on 06/12/25.
//
// plain window, hello world, event handling, full screen hw

// In macOS #import also does the work of #pragma once so no need to specify it
// Foundation is already in Cocoa.h
#import <Foundation/Foundation.h>   // Core foundation classes like NSString, NSArray (like stdio.h in C)
#import <Cocoa/Cocoa.h>             // Main macOS AppKit framework (like windows.h in Win32)

#import <QuartzCore/CVDisplayLink.h> // name of Core video library
#import <OpenGL/gl3.h>  // opengl pp
#import <OpenGL/gl3ext.h>   // Extensions

#import "vmath.h"
#import "Sphere.h"

// Namespaces
using namespace vmath;

// Global Variables
FILE *gpFile = NULL;    // C NULL

// OpenGL Variables
GLuint shaderProgramObject_PV = 0;
GLuint shaderProgramObject_PF = 0;

enum
{
    AMC_ATTRIBUTE_POSITION = 0,
    AMC_ATTRIBUTE_NORMAL,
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

// PV - Lights
GLuint PV_laUniform = 0;
GLuint PV_ldUniform = 0;
GLuint PV_lsUniform = 0;
GLuint PV_lightPositionUniform = 0;

// PV - Materials
GLuint PV_kaUniform = 0;
GLuint PV_kdUniform = 0;
GLuint PV_ksUniform = 0;
GLuint PV_materialShininessUniform = 0;

// PV - Other
GLuint PV_lightKeyPressedUniform = 0;

// PF - Lights
GLuint PF_laUniform = 0;
GLuint PF_ldUniform = 0;
GLuint PF_lsUniform = 0;
GLuint PF_lightPositionUniform = 0;

// PF - Materials
GLuint PF_kaUniform = 0;
GLuint PF_kdUniform = 0;
GLuint PF_ksUniform = 0;
GLuint PF_materialShininessUniform = 0;

// PF - Other
GLuint PF_lightKeyPressedUniform = 0;

mat4 perspectiveProjectionMatrix;

// sphere related variables
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];

unsigned int gNumVertices;
unsigned int gNumElements;

BOOL bPerVertexLight = FALSE;
BOOL bPerFragmentLight = FALSE;

// Light and Materials
GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};

GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialShininess = 50.0f;


// Callback Function
CVReturn myDisplayLinkCallback(CVDisplayLinkRef, const CVTimeStamp*, const CVTimeStamp*, CVOptionFlags, CVOptionFlags*, void*);    // C API

// Forward declaration of AppDelegate class that conforms to NSApplicationDelegate and NSWindowDelegate protocols
@interface AppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@end

// Forward declaration of custom GLView class that inherits from NSOpenGLView
@interface GLView : NSOpenGLView
-(void)uninitialize;
@end

// Main entry point function - equivalent to WinMain in Windows
int main(int argc, char *argv[])
{
    // Create autorelease pool to manage temporary objects memory automatically
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc]init];  // Pool holds objects until drained
    
    // Get the shared NSApplication singleton instance (creates app if needed)
    NSApp = [NSApplication sharedApplication];  // NSApp is global variable for current app
    
    // Create AppDelegate instance and set as application's delegate (forward declaration works)
    [NSApp setDelegate: [[AppDelegate alloc]init]];  // Delegate receives app lifecycle notifications

    // Start the application event loop - blocks until app terminates
    [NSApp run];  // Processes all events, runs delegate methods

    // Drain autorelease pool - releases all autoreleased objects
    [pool release];  // Decrements retain count of pool, cleans up memory

    return 0;  // Exit success
}

// AppDelegate implementation - manages app lifecycle and window
@implementation AppDelegate
{
    @private  // Private instance variables - only accessible within this class
    NSWindow *window;  // Main application window
    GLView *glview;      // Custom glview that fills window content area
}

// Called after application finishes launching - equivalent to WM_CREATE
-(void)applicationDidFinishLaunching:(NSNotification *) notification  // notification contains launch info
{
    // code
    // create log file
    NSBundle *appBundle = [NSBundle mainBundle];
    NSString *appDirPath = [appBundle bundlePath];
    NSString *parentDirPath = [appDirPath stringByDeletingLastPathComponent];
    NSString *logFileNameWithPath = [NSString stringWithFormat:@"%@/Log.txt", parentDirPath];
    
    const char *pszLogFileNameWithPath = [logFileNameWithPath cStringUsingEncoding:NSASCIIStringEncoding];
    
    gpFile = fopen(pszLogFileNameWithPath, "w");
    if(gpFile == NULL)
    {
        // MessageBox
        NSAlert *alert = [[NSAlert alloc]init];
        
        [alert setAlertStyle:NSAlertStyleCritical];
        
        [alert setMessageText:@"Failed To Create Log File"];
        
        // Custom Text, Automatic Size Adjust
        [alert addButtonWithTitle:@"Exit"];
        
        // Imp
        // modal - program blocking msgbox
        // modalless - NOT program blocking msgbox
        [alert runModal];
        
        [alert release];
        
        [self release];
        
        [NSApp terminate:self];  // Terminates app
    }
    else
    {
        fprintf(gpFile, "Program Started Successfully! \n");
    }
    
    // Create window rectangle: x=0, y=0, width=800, height=600
    NSRect winRect = NSMakeRect(0.0, 0.0, 800.0, 600.0);  // Carbon API function still used in modern Cocoa
    
    // Create window with specified rect, style mask, backing store type, and defer flag
    window = [[NSWindow alloc]initWithContentRect:winRect  // Content area bounds
                                        styleMask:NSWindowStyleMaskTitled |  // Title bar
                                                 NSWindowStyleMaskMiniaturizable |  // Minimize button
                                                 NSWindowStyleMaskClosable |        // Close button
                                                 NSWindowStyleMaskResizable         // Resize handles
                                          backing:NSBackingStoreBuffered  // Double buffered (CPU memory, smooth drawing)
                                            defer:NO];  // Create window immediately, don't defer

    // Set window title text displayed in title bar
    [window setTitle:@"YAG: macOS Window"];

    // Center window on screen based on screen size
    [window center];

    // Create custom glview instance with window's content rect size
    glview = [[GLView alloc]initWithFrame:winRect];  // Pass frame for glview sizing

    // Set custom glview as window's content glview (replaces default empty glview)
    [window setContentView:glview];

    // Set self (AppDelegate) as window delegate to receive window events
    [window setDelegate:self];

    // Make window key (receives keyboard) and bring to front of window stack
    [window makeKeyAndOrderFront:self];  // self is sender parameter

}

// Called when app is about to quit
-(void)applicationWillTerminate:(NSNotification *)notification  // Cleanup opportunity before exit
{
    // Empty - no special cleanup needed
    if(gpFile)
    {
        fprintf(gpFile, "Program Exited Successfully! \n");
    }
    
}

-(BOOL)windowShouldClose:(NSWindow *)aWindow
{
    [glview uninitialize];
    return (YES);
}

// Called when window is about to close - terminates entire app
-(void)windowWillClose:(NSNotification *)notification  // Single window app, so quit app
{
    // Post quit message to application
    [NSApp terminate:self];  // Terminates app run loop
}

// Destructor - cleans up retained objects
-(void)dealloc
{
    // Release owned objects (manual memory management)
    [glview release];    // Decrement glview retain count
    [window release];  // Decrement window retain count

    // Call superclass destructor last
    [super dealloc];
}
@end

// Custom glview implementation for drawing and event handling
@implementation GLView
{
    @private
    CVDisplayLinkRef displayLink;
    NSColor *backgroundColor;    // NSColor wrapper for background
    struct CGColor *bgColor;     // Core Graphics color ref for layer (not CGColorRef*)
}

// Designated initializer for NSOpenGLView
-(id)initWithFrame:(NSRect)frame  // frame is the rectangle bounds for this glview
{
    // Chain to superclass initializer first
    self = [super initWithFrame:frame];
    if(self)  // Check if initialization succeeded (self != nil)
    {
        //
        [[self window]setContentView:self];  // Sets self as window content glview

        // Enable Core Animation layer-backing for hardware acceleration
        [self setWantsLayer:YES];  // Allows layer property and GPU acceleration

        // Create black NSColor for background
        backgroundColor = [NSColor blackColor];  // System black color (+1 retain)

        // Convert NSColor to Core Graphics color for layer use
        bgColor = [backgroundColor CGColor];  // Bridge transfer, no retain needed

        // Set layer background color (CALayer property)
        [[self layer] setBackgroundColor:bgColor];  // GPU-accelerated background


        // NSOpenGL PixelFormatAttributes
        // Kbc = key value coding
        NSOpenGLPixelFormatAttribute attributes[] = {
            NSOpenGLPFAOpenGLProfile,    // OpenGL profile
            NSOpenGLProfileVersion4_1Core,  // OpenGL Version 4.1
            NSOpenGLPFAScreenMask,  // Screen mask - id of monitor or gpu current using
            CGDisplayIDToOpenGLDisplayMask(kCGDirectMainDisplay),   // Get current monitor id from attached current gpu
            NSOpenGLPFANoRecovery,  // Dont give software context
            // Commented for macOS VM, remove on actual macOS
            //NSOpenGLPFAAccelerated, // Hardware acceleration
            NSOpenGLPFAColorSize,  // Color buffer size
            24,
            NSOpenGLPFADepthSize,  // Depth buffer size
            24,
            NSOpenGLPFAAlphaSize,  // Alpha buffer size
            8,
            NSOpenGLPFADoubleBuffer,  // Double buffering
            0};

        // Create NSOpenGLPixelFormat
        // allocate memory and call constructor and automatically release it
        NSOpenGLPixelFormat *pixelFormat = [[[NSOpenGLPixelFormat alloc] initWithAttributes:attributes]autorelease];

        if(pixelFormat == nil)
        {
            fprintf(gpFile, "Failed To Create Pixel Format! \n");
            [self uninitialize];
            [self release];
            [NSApp terminate:self];
        }

        // Create and set OpenGL context
        // shareContext also used in Xlib
        NSOpenGLContext *glcontext = [[[NSOpenGLContext alloc] initWithFormat:pixelFormat shareContext:nil]autorelease];

        if(glcontext == nil)
        {
            fprintf(gpFile, "Failed To Create OpenGL Context! \n");
            [self uninitialize];
            [self release];
            [NSApp terminate:self];
        }

        // Set View's pixel format and opengl context with our pixel format and opengl context
        [self setPixelFormat:pixelFormat];
        [self setOpenGLContext:glcontext];

    }
    // If init failed, self is nil - returns nil to caller
    return self;
}

// UI Thread - Core Video Function
-(CVReturn)getFrameForTime:(const CVTimeStamp *)outputTime
{
    // code
    // Create autorelease pool to manage temporary objects memory automatically
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc]init];  // Pool holds objects until drained

    // display
    [self drawView];

    // Drain autorelease pool - releases all autoreleased objects
    [pool release];  // Decrements retain count of pool, cleans up memory

    return kCVReturnSuccess;
}

// call initialize
-(void)prepareOpenGL
{
    // code
    [super prepareOpenGL];

    // make the opengl context as current context
    // get the opengl context which we set in initWithFrame
    [[self openGLContext] makeCurrentContext];

    // set swap interval to 1 to synchronize arrival of buffers in double/triple buffering to avoid screen tearing
    GLint swapInterval = 1;

    // CP - context parameter
    [[self openGLContext] setValues:&swapInterval forParameter:NSOpenGLCPSwapInterval];

    // call our initialize
    [self initialize];

    // start the display link to create a separate rendering thread
    // create display link
    CVReturn result = CVDisplayLinkCreateWithActiveCGDisplays(&displayLink);
    if(result != kCVReturnSuccess) {
            fprintf(gpFile, "Failed To Create DisplayLink! \n");
            [self uninitialize];
            [self release];
            [NSApp terminate:self];
        }

    // set callback function of display link
    // self will go in 6th param of myDisplayLinkCallback as void*, glView
    CVDisplayLinkSetOutputCallback(displayLink, &myDisplayLinkCallback, self);

    // convert NSOpenGLContext Format to CG Context Format
    CGLContextObj cglContext = (CGLContextObj)[[self openGLContext] CGLContextObj];
    
    // convert NSOpenGL PixelFormat Format to CG Context Format
    // CGLPixelFormatObj - typecast,
    CGLPixelFormatObj cglPixelFormat = CGLGetPixelFormat(cglContext);
    
    // set above created pixel format and context to opengl
    CVDisplayLinkSetCurrentCGDisplayFromOpenGLContext(displayLink, cglContext, cglPixelFormat);

    // Start the new rendering thread - display link
    CVDisplayLinkStart(displayLink);

}

-(void)reshape
{
    // code
    [super reshape];

    // make the opengl context as current context
    // get the opengl context which we set in initWithFrame
    [[self openGLContext] makeCurrentContext];

    // multithreading - lock context
    CGLLockContext((CGLContextObj)[[self openGLContext] CGLContextObj]);

    NSRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;

    [self resize:width :height];

    // unlock context
    CGLUnlockContext((CGLContextObj)[[self openGLContext] CGLContextObj]);

}

-(void)drawView
{
    // code

    // make the opengl context as current context
    // get the opengl context which we set in initWithFrame
    [[self openGLContext] makeCurrentContext];

    // multithreading - lock context
    CGLLockContext((CGLContextObj)[[self openGLContext] CGLContextObj]);

    // display
    [self display];

    [self myUpdate];

    // similar to SwapBuffers in win32
    CGLFlushDrawable((CGLContextObj)[[self openGLContext] CGLContextObj]);

    // unlock context
    CGLUnlockContext((CGLContextObj)[[self openGLContext] CGLContextObj]);

}

// UI Thread
// Custom drawing method - called when glview needs redrawing (WM_PAINT equivalent)
-(void)drawRect:(NSRect)dirtyRect  // dirtyRect is region that needs repainting
{
    // code
    [self drawView];    // To avoid the possibility of flickering
}

// Event Handling
// Allow this glview to become first responder (receive keyboard events)
-(BOOL)acceptsFirstResponder  // Returns YES to become keyboard target
{
    // Force this glview to become first responder
    [[self window]makeFirstResponder:self];  // Usually just return YES is enough
    return YES;  // Accept first responder status
}

// Handle key press events
-(void)keyDown:(NSEvent *)event  // event contains keyboard info
{
    // Get ASCII code of first character (simple key detection)
    int key = (int)[[event characters]characterAtIndex:0];  // characters is NSString

    // Switch on key code
    switch(key)
    {
        // Esc key (ASCII 27)
        case 27:
            [self uninitialize];    // call our uninitialize
            [self release];  // Release self (dangerous in keyDown - avoid if ARC)
            [NSApp terminate:self];  // Quit application
            break;
        
        case 'v':  // Lowercase V
        case 'V':  // Uppercase V
            bPerVertexLight = TRUE;
            bPerFragmentLight = FALSE;
            break;
        
        case 'p':  // Lowercase P
        case 'P':  // Uppercase P
            bPerVertexLight = FALSE;
            bPerFragmentLight = TRUE;
            break;

        case 'l':  // Lowercase l
        case 'L':  // Uppercase L
            bPerVertexLight = !bPerVertexLight;
            bPerFragmentLight = !bPerFragmentLight;
            break;


        default:  // All other keys ignored
            break;
    }
}

// Handle left mouse button down events
-(void)mouseDown:(NSEvent *)event  // Left mouse button press
{
    
}

// Stub Functions
-(int)initialize
{
    // code
    
    // variables
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
        
    [self printGLInfo];
    
    // Long Code
        
    // PV Vertex Shader
    
    // 1. Write shader source code
    const GLchar *PV_vertexShaderSourceCode =
        "#version 410 core\n " \
        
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
        
        "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
        
        "    if (uLightKeyPressed == 1)\n"\
        "    {\n"\
        "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
        "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
        "        vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"\
        "        vec3 lightDirection = normalize(vec3(uLightPosition - eyeCoordinates)); \n"\
        
        "        vec3 ambientLight = uLA * uKA; \n"\
        "        vec3 diffuseLight = uLD * uKD * max(dot(lightDirection, transformedNormal), 0.0); \n"\
        "        vec3 reflectionVector = reflect(-lightDirection, transformedNormal); \n"\
        "        vec3 viewerVector = normalize(-eyeCoordinates.xyz); \n"\
        "        vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, viewerVector), 0.0), uMaterialShininess); \n"\
        
        "        out_phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
        "    }\n"\
        "    else\n"\
        "    {\n"\
        "        out_phong_ads_light = vec3(1.0, 1.0, 1.0); \n"\
        "    }\n"\
        
        "}\n";
    
    // PF Vertex Shader
    const GLchar *PF_vertexShaderSourceCode =
        "#version 410 core\n " \
        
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
        
        "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
        
        "    if (uLightKeyPressed == 2)\n"\
        "    {\n"\
        "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
        
        "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
        
        "        out_transformedNormal = (normalMatrix * aNormal); \n"\
        
        "        out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"\
        
        "        out_viewerVector = (-eyeCoordinates.xyz); \n"\
        "    }\n"\
        
        "}\n";
        
    // 2. create PV vertex shader object
    GLuint PV_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(PV_vertexShaderObject, 1, (const GLchar **)&PV_vertexShaderSourceCode, NULL);
    glCompileShader(PV_vertexShaderObject);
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
                fprintf(gpFile, "PV Vertex Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // 2b. create PF vertex shader object
    GLuint PF_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(PF_vertexShaderObject, 1, (const GLchar **)&PF_vertexShaderSourceCode, NULL);
    glCompileShader(PF_vertexShaderObject);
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
                fprintf(gpFile, "PF Vertex Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // PV Fragment Shader
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    const GLchar* PV_fragmentShaderSourceCode =
        "#version 410 core \n" \
        
        "out vec4 Fragcolor; \n"\
        "in vec3 out_phong_ads_light; \n"\
        
        "void main(void) \n" \
        "{ \n" \
        "    Fragcolor = vec4(out_phong_ads_light, 1.0f); \n" \
        "} \n" ;
    
    // PF Fragment Shader
    const GLchar* PF_fragmentShaderSourceCode =
        "#version 410 core \n" \
        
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
        "    vec3 phong_ads_light; \n"\
        "    if (uLightKeyPressed == 2)\n"\
        "    {\n"\
        "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
        "        vec3 normalized_lightDirection = normalize(out_lightDirection); \n"\
        "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
        "        vec3 ambientLight = uLA * uKA; \n"\
        "        vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
        "        vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
        "        vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
        "        phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
        "        Fragcolor = vec4(phong_ads_light, 1.0f); \n"\
        "    }\n"\
        "    else\n"\
        "    {\n"\
        "        Fragcolor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n"\
        "    }\n"\
        "} \n" ;

    // Create and compile PV fragment shader
    GLuint PV_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(PV_fragmentShaderObject, 1, (const GLchar**)&PV_fragmentShaderSourceCode, NULL);
    glCompileShader(PV_fragmentShaderObject);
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
                fprintf(gpFile, "PV Fragment Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // Create and compile PF fragment shader
    GLuint PF_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(PF_fragmentShaderObject, 1, (const GLchar**)&PF_fragmentShaderSourceCode, NULL);
    glCompileShader(PF_fragmentShaderObject);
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
                fprintf(gpFile, "PF Fragment Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // Link PV Shader Program
    shaderProgramObject_PV = glCreateProgram();
    glAttachShader(shaderProgramObject_PV, PV_vertexShaderObject);
    glAttachShader(shaderProgramObject_PV, PV_fragmentShaderObject);
    glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_PV);
    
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
                fprintf(gpFile, "PV Shader Program Link Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // Link PF Shader Program
    shaderProgramObject_PF = glCreateProgram();
    glAttachShader(shaderProgramObject_PF, PF_vertexShaderObject);
    glAttachShader(shaderProgramObject_PF, PF_fragmentShaderObject);
    glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_PF);
    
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
                fprintf(gpFile, "PF Shader Program Link Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // Get uniform locations for PV shader
    PV_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uMMatrix");
    PV_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uVMatrix");
    PV_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uPMatrix");
    PV_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightPosition");
    PV_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightKeyPressed");
    PV_laUniform = glGetUniformLocation(shaderProgramObject_PV, "uLA");
    PV_ldUniform = glGetUniformLocation(shaderProgramObject_PV, "uLD");
    PV_lsUniform = glGetUniformLocation(shaderProgramObject_PV, "uLS");
    PV_kaUniform = glGetUniformLocation(shaderProgramObject_PV, "uKA");
    PV_kdUniform = glGetUniformLocation(shaderProgramObject_PV, "uKD");
    PV_ksUniform = glGetUniformLocation(shaderProgramObject_PV, "uKS");
    PV_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PV, "uMaterialShininess");
    
    // Get uniform locations for PF shader
    PF_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uMMatrix");
    PF_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uVMatrix");
    PF_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uPMatrix");
    PF_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightPosition");
    PF_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightKeyPressed");
    PF_laUniform = glGetUniformLocation(shaderProgramObject_PF, "uLA");
    PF_ldUniform = glGetUniformLocation(shaderProgramObject_PF, "uLD");
    PF_lsUniform = glGetUniformLocation(shaderProgramObject_PF, "uLS");
    PF_kaUniform = glGetUniformLocation(shaderProgramObject_PF, "uKA");
    PF_kdUniform = glGetUniformLocation(shaderProgramObject_PF, "uKD");
    PF_ksUniform = glGetUniformLocation(shaderProgramObject_PF, "uKS");
    PF_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PF, "uMaterialShininess");
    
    // provide vertex position, color, normal, texcoord, ...etc
    // no glbegin, glend, glvertex3f,
    SphereGenerator *sphereGen = [[SphereGenerator alloc] init];
    [sphereGen makeSphere:1.0f slices:25 stacks:25];
    gNumVertices = [sphereGen getNumberOfSphereVertices];
    gNumElements = [sphereGen getNumberOfSphereElements];
    fprintf(gpFile, "Sphere generated: vertices=%u, elements=%u\n", gNumVertices, gNumElements);
    [sphereGen getSphereVertexData:sphere_vertices normals:sphere_normals textures:sphere_textures elements:sphere_elements];
    [sphereGen release];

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

    // Unbind gVao_sphere related step
    glBindVertexArray(0);
        
        
    // Depth Related Code
    glClearDepth(1.0f);            //
    glEnable(GL_DEPTH_TEST);    //
    glDepthFunc(GL_LEQUAL);        //
    
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    // glLoadIdentity in resize
    perspectiveProjectionMatrix = mat4::identity();
        
    
    NSRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;

    // warmup resize
    [self resize:width :height];
    
    return 0;
}

-(void)printGLInfo {
    fprintf(gpFile, "OpenGL Information\n******************\n");
    
    // Check context first
    CGLContextObj ctx = (CGLContextObj)[[self openGLContext] CGLContextObj];
    if (!ctx) {
        fprintf(gpFile, "ERROR: No valid OpenGL context!\n");
        return;
    }
    
    const GLubyte *vendor = glGetString(GL_VENDOR);
    const GLubyte *renderer = glGetString(GL_RENDERER);
    const GLubyte *version = glGetString(GL_VERSION);
    const GLubyte *glsl = glGetString(GL_SHADING_LANGUAGE_VERSION);
    
    // Null checks
    fprintf(gpFile, "Vendor: %s\n", vendor ? (char*)vendor : "NULL");
    fprintf(gpFile, "Renderer: %s\n", renderer ? (char*)renderer : "NULL");
    fprintf(gpFile, "Version: %s\n", version ? (char*)version : "NULL");
    fprintf(gpFile, "GLSL: %s\n", glsl ? (char*)glsl : "NULL");
    
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        fprintf(gpFile, "GL Error after glGetString: 0x%x\n", err);
    }
    
    fprintf(gpFile, "******************\n");
}

-(void)resize:(int)width : (int)height
{
    // code

    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }
    
    // Projection transformation
        perspectiveProjectionMatrix = vmath::perspective(45.0f,     // FOV-Y = field of view
                                                        (GLfloat)width/ (GLfloat)height,     // aspect ration
                                                        0.1f,    // near
                                                        100.0f);    // far
    // Set the viewport
    // viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
}

-(void)display
{
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // code
    // transformations
    
    // glloadidentity in display
    // 1. Create the Model Matrix
    mat4 modelMatrix = mat4::identity();
    
    // 2. Create the Translation Matrix
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -3.5f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model matrix
    // This updates the modelMatrix to include the translation
    modelMatrix = modelMatrix * translateMatrix;
    
    // 4. Create the View Matrix (identity for now)
    mat4 viewMatrix = mat4::identity();
    
    // Determine which shader program to use
    GLuint activeShaderProgram = 0;
    GLuint modelMatrixUniform_active = 0;
    GLuint viewMatrixUniform_active = 0;
    GLuint projectionMatrixUniform_active = 0;
    GLuint lightPositionUniform_active = 0;
    GLuint lightKeyPressedUniform_active = 0;
    GLuint laUniform_active = 0;
    GLuint ldUniform_active = 0;
    GLuint lsUniform_active = 0;
    GLuint kaUniform_active = 0;
    GLuint kdUniform_active = 0;
    GLuint ksUniform_active = 0;
    GLuint materialShininessUniform_active = 0;
    
    if(bPerVertexLight == TRUE)
    {
        activeShaderProgram = shaderProgramObject_PV;
        modelMatrixUniform_active = PV_modelMatrixUniform;
        viewMatrixUniform_active = PV_viewMatrixUniform;
        projectionMatrixUniform_active = PV_projectionMatrixUniform;
        lightPositionUniform_active = PV_lightPositionUniform;
        lightKeyPressedUniform_active = PV_lightKeyPressedUniform;
        laUniform_active = PV_laUniform;
        ldUniform_active = PV_ldUniform;
        lsUniform_active = PV_lsUniform;
        kaUniform_active = PV_kaUniform;
        kdUniform_active = PV_kdUniform;
        ksUniform_active = PV_ksUniform;
        materialShininessUniform_active = PV_materialShininessUniform;
    }
    else if(bPerFragmentLight == TRUE)
    {
        activeShaderProgram = shaderProgramObject_PF;
        modelMatrixUniform_active = PF_modelMatrixUniform;
        viewMatrixUniform_active = PF_viewMatrixUniform;
        projectionMatrixUniform_active = PF_projectionMatrixUniform;
        lightPositionUniform_active = PF_lightPositionUniform;
        lightKeyPressedUniform_active = PF_lightKeyPressedUniform;
        laUniform_active = PF_laUniform;
        ldUniform_active = PF_ldUniform;
        lsUniform_active = PF_lsUniform;
        kaUniform_active = PF_kaUniform;
        kdUniform_active = PF_kdUniform;
        ksUniform_active = PF_ksUniform;
        materialShininessUniform_active = PF_materialShininessUniform;
    }
    
    // Use the active shader program
    glUseProgram(activeShaderProgram);
    
    // send matrices to the vertex shader in uniforms
    glUniformMatrix4fv(modelMatrixUniform_active, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform_active, 1, GL_FALSE, viewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform_active, 1, GL_FALSE, perspectiveProjectionMatrix);
    
    // Pass lighting uniforms
    glUniform4fv(lightPositionUniform_active, 1, lightPosition);
    glUniform3fv(laUniform_active, 1, lightAmbient);
    glUniform3fv(ldUniform_active, 1, lightDiffuse);
    glUniform3fv(lsUniform_active, 1, lightSpecular);
    
    glUniform3fv(kaUniform_active, 1, materialAmbient);
    glUniform3fv(kdUniform_active, 1, materialDiffuse);
    glUniform3fv(ksUniform_active, 1, materialSpecular);
    glUniform1f(materialShininessUniform_active, materialShininess);
    
    // Pass the light key pressed uniform
    if(bPerVertexLight == TRUE)
    {
        glUniform1i(lightKeyPressedUniform_active, 1);
    }
    else if(bPerFragmentLight == TRUE)
    {
        glUniform1i(lightKeyPressedUniform_active, 2);
    }
    else
    {
        glUniform1i(lightKeyPressedUniform_active, 0);
    }
    
    // Bind the gVao_sphere before drawing
    glBindVertexArray(gVao_sphere);
    
    // *** draw, either by glDrawTriangles() or glDrawArrays() or glDrawElements()
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);
    
    // Unload
    // Un-use shaderProgramObject
    glUseProgram(0);
}

// update() is in NSOpenGLView
-(void)myUpdate
{
    // code

}

-(void)uninitialize
{
    // code
    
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
    
    // Detach and Delete PV shaderProgramObject
    if(shaderProgramObject_PV)
    {
        glUseProgram(shaderProgramObject_PV);
        
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_PV, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            if(pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_PV, numShaders, NULL, pShaders);
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_PV, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            free(pShaders);
            pShaders = 0;
        }
        
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_PV);
        shaderProgramObject_PV = 0;
    }
    
    // Detach and Delete PF shaderProgramObject
    if(shaderProgramObject_PF)
    {
        glUseProgram(shaderProgramObject_PF);
        
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_PF, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            if(pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_PF, numShaders, NULL, pShaders);
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_PF, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            free(pShaders);
            pShaders = 0;
        }
        
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_PF);
        shaderProgramObject_PF = 0;
    }
}


// Destructor
-(void)dealloc
{
    if(displayLink)
    {
        CVDisplayLinkStop(displayLink);
        CVDisplayLinkRelease(displayLink);
    }
    
    // bgColor is Core Foundation - no release needed (bridge transferred)
    // text/backgroundColor autoreleased or managed elsewhere
    [super dealloc];  // Call superclass cleanup first
}
@end

CVReturn myDisplayLinkCallback(CVDisplayLinkRef displayLinkRef, const CVTimeStamp *current, const CVTimeStamp *output, CVOptionFlags inputFlags, CVOptionFlags *outputFlags, void *view)
{
    // code
    CVReturn result = [(GLView *)view getFrameForTime:output];
    
    return result;
}


