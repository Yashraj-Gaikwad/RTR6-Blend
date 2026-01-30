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

// Constants
#define FBO_WIDTH 512
#define FBO_HEIGHT 512

// Global Variables
FILE *gpFile = NULL;    // C NULL

// OpenGL Variables
GLuint shaderProgramObject = 0;
GLuint shaderProgramObject_pf_sphere = 0;

enum
{
    AMC_ATTRIBUTE_POSITION = 0,
    AMC_ATTRIBUTE_COLOR,
    AMC_ATTRIBUTE_TEXCOORD,
    AMC_ATTRIBUTE_NORMAL
};

// Cube variables
GLuint vao_cube = 0;
GLuint vbo_position_cube = 0;
GLuint vbo_texture_cube = 0;
GLuint mvpMatrixUniform = 0;
GLuint textureSamplerUniform = 0;

// Sphere variables
GLuint gVao_sphere = 0;
GLuint gVbo_sphere_position = 0;
GLuint gVbo_sphere_normal = 0;
GLuint gVbo_sphere_element = 0;

GLuint modelMatrixUniform = 0;
GLuint viewMatrixUniform = 0;
GLuint projectionMatrixUniform = 0;

GLuint modelMatrixUniform_pf_sphere = 0;
GLuint viewMatrixUniform_pf_sphere = 0;
GLuint projectionMatrixUniform_pf_sphere = 0;

// Lights 0
GLuint laUniform0 = 0;
GLuint ldUniform0 = 0;
GLuint lsUniform0 = 0;
GLuint lightPositionUniform0 = 0;

// Lights 1
GLuint laUniform1 = 0;
GLuint ldUniform1 = 0;
GLuint lsUniform1 = 0;
GLuint lightPositionUniform1 = 0;

// Lights 2
GLuint laUniform2 = 0;
GLuint ldUniform2 = 0;
GLuint lsUniform2 = 0;
GLuint lightPositionUniform2 = 0;

GLuint kaUniform = 0;
GLuint kdUniform = 0;
GLuint ksUniform = 0;
GLuint materialShininessUniform = 0;

GLuint lightKeyPressedUniform = 0;

GLuint laUniform_pf_sphere[3];
GLuint ldUniform_pf_sphere[3];
GLuint lsUniform_pf_sphere[3];
GLuint lightPositionUniform_sphere[3];
GLuint kaUniform_pf_sphere = 0;
GLuint kdUniform_pf_sphere = 0;
GLuint ksUniform_pf_sphere = 0;
GLuint materialShininessUniform_pf_sphere = 0;
GLuint LKeyPressUniform_sphere = 0;

// FBO variables
GLuint FBO = 0;
GLuint RBO = 0;
GLuint fboTexture = 0;
int fboResult = -1;

// Rotation angles
GLfloat angleCube = 0.0f;
GLfloat Angle = 0.0f;

mat4 perspectiveProjectionMatrix;
mat4 perspectiveProjectionMatrix_sphere;

struct Light
{
    vmath::vec4 ambient;
    vmath::vec4 diffused;
    vmath::vec4 specular;
    vmath::vec4 position;
};

struct Light light_sphere[3];

GLfloat materialAmbient_sphere[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDiffuse_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialSpecular_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialShininess_sphere = 50.0f;

BOOL bLight_sphere = FALSE;

// sphere related variables
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];

unsigned int gNumVertices = 0;
unsigned int gNumElements = 0;

// Lights 0 - Red light
GLfloat lightAmbient0[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDiffuse0[] = {1.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightSpecular0[] = {1.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightPosition0[] = {0.0f, 0.0f, 0.0f, 1.0f};

// Lights 1 - Green light
GLfloat lightAmbient1[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDiffuse1[] = {0.0f, 1.0f, 0.0f, 1.0f};
GLfloat lightSpecular1[] = {0.0f, 1.0f, 0.0f, 1.0f};
GLfloat lightPosition1[] = {0.0f, 0.0f, 0.0f, 1.0f};

// Lights 2 - Blue light
GLfloat lightAmbient2[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat lightDiffuse2[] = {0.0f, 0.0f, 1.0f, 1.0f};
GLfloat lightSpecular2[] = {0.0f, 0.0f, 1.0f, 1.0f};
GLfloat lightPosition2[] = {0.0f, 0.0f, 0.0f, 1.0f};

// Materials
GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialShininess = 50.0f;

// Light angles for movement
GLfloat lightAngle0 = 0.0f;
GLfloat lightAngle1 = 0.0f;
GLfloat lightAngle2 = 0.0f;

BOOL bLight = FALSE;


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
        
        case 'f':  // Lowercase F
        case 'F':  // Uppercase F
            [[self window] toggleFullScreen:self];  // Toggle fullscreen mode
            break;
        
        case 'l':  // Lowercase L
        case 'L':  // Uppercase L
            if (bLight_sphere == FALSE)
            {
                bLight_sphere = TRUE;
            }
            else
            {
                bLight_sphere = FALSE;
            }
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
        
    // Vertex Shader
    
    // 1. Write shader source code
    const GLchar *vertexShaderSourceCode =
        "#version 410 core\n " \
        
        "in vec4 aPosition; \n"\
        "in vec3 aNormal; \n"\
        
        "uniform mat4 uMMatrix; \n"\
        "uniform mat4 uVMatrix; \n"\
        "uniform mat4 uPMatrix; \n"\
        
        "uniform vec4 uLightPosition0; \n"\
        "uniform vec4 uLightPosition1; \n"\
        "uniform vec4 uLightPosition2; \n"\
        "uniform int uLightKeyPressed; \n"\
        
        "out vec3 out_transformedNormal; \n"\
        "out vec3 out_lightDirection0; \n"\
        "out vec3 out_lightDirection1; \n"\
        "out vec3 out_lightDirection2; \n"\
        "out vec3 out_viewerVector; \n"\
        
        "void main(void)\n"\
        
        "{\n"\
        
        "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
        
        "    if (uLightKeyPressed == 1)\n"\
        "    {\n"\
        "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
        
        "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
        
        "        out_transformedNormal = (normalMatrix * aNormal); \n"\
        
        "        out_lightDirection0 = vec3(uLightPosition0 - eyeCoordinates); \n"\
        "        out_lightDirection1 = vec3(uLightPosition1 - eyeCoordinates); \n"\
        "        out_lightDirection2 = vec3(uLightPosition2 - eyeCoordinates); \n"\
        
        "        out_viewerVector = (-eyeCoordinates.xyz); \n"\
        "    }\n"\
        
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
        
        [self uninitialize];
        return -1;
    }
    
    // Fragment Shader
    
    // re initialize
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    // 1. write shader source code
    const GLchar* fragmentShaderSourceCode =
        "#version 410 core \n" \
        
        "out vec4 Fragcolor; \n"\
        
        "uniform vec3 uLA0; \n"\
        "uniform vec3 uLD0; \n"\
        "uniform vec3 uLS0; \n"\
        
        "uniform vec3 uLA1; \n"\
        "uniform vec3 uLD1; \n"\
        "uniform vec3 uLS1; \n"\
        
        "uniform vec3 uLA2; \n"\
        "uniform vec3 uLD2; \n"\
        "uniform vec3 uLS2; \n"\
        
        "uniform vec3 uKA; \n"\
        "uniform vec3 uKD; \n"\
        "uniform vec3 uKS; \n"\
        "uniform float uMaterialShininess; \n"\
        
        "uniform int uLightKeyPressed; \n"\
        
        "in vec3 out_transformedNormal; \n"\
        "in vec3 out_lightDirection0; \n"\
        "in vec3 out_lightDirection1; \n"\
        "in vec3 out_lightDirection2; \n"\
        "in vec3 out_viewerVector; \n"\
        
        "void main(void) \n" \
        
        "{ \n" \
        
        "    vec3 phong_ads_light; \n"\
        
        "    if (uLightKeyPressed == 1)\n"\
        "    {\n"\
        "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
        "        vec3 normalized_lightDirection0 = normalize(out_lightDirection0); \n"\
        "        vec3 normalized_lightDirection1 = normalize(out_lightDirection1); \n"\
        "        vec3 normalized_lightDirection2 = normalize(out_lightDirection2); \n"\
        "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
        
        "        vec3 ambientLight = (uLA0 * uKA) + (uLA1 * uKA) + (uLA2 * uKA); \n"\
        "        vec3 diffuseLight = (uLD0 * uKD * max(dot(normalized_lightDirection0, normalized_transformedNormal), 0.0)) + (uLD1 * uKD * max(dot(normalized_lightDirection1, normalized_transformedNormal), 0.0)) + (uLD2 * uKD * max(dot(normalized_lightDirection2, normalized_transformedNormal), 0.0)); \n"\
        "        vec3 reflectionVector0 = reflect(-normalized_lightDirection0, normalized_transformedNormal); \n"\
        "        vec3 reflectionVector1 = reflect(-normalized_lightDirection1, normalized_transformedNormal); \n"\
        "        vec3 reflectionVector2 = reflect(-normalized_lightDirection2, normalized_transformedNormal); \n"\
        
        "        vec3 specularLight = (uLS0 * uKS * pow(max(dot(reflectionVector0, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS1 * uKS * pow(max(dot(reflectionVector1, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS2 * uKS * pow(max(dot(reflectionVector2, normalized_viewerVector), 0.0), uMaterialShininess)); \n"\
        
        "        phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
        
        "        Fragcolor = vec4(phong_ads_light, 1.0f); \n"\
        "    }\n"\
        "    else\n"\
        "    {\n"\
        "        Fragcolor = vec4(1.0, 1.0, 1.0, 1.0); \n"\
        "    }\n"\
        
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
        
        [self uninitialize];
        return -1;
    }
    
    // Link
    
    // 1. create shaderProgramObject
    shaderProgramObject = glCreateProgram();
    
    // 2. Attach shader objects to shaderProgramObject
    glAttachShader(shaderProgramObject, vertexShaderObject);
    glAttachShader(shaderProgramObject, fragmentShaderObject);
    
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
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
        
        [self uninitialize];
        return -1;
    }
    
    // Get the required uniformed location from shader
    modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMMatrix");
    viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uVMatrix");
    projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uPMatrix");
    
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    // Lights 0
    laUniform0 = glGetUniformLocation(shaderProgramObject, "uLA0");
    ldUniform0 = glGetUniformLocation(shaderProgramObject, "uLD0");
    lsUniform0 = glGetUniformLocation(shaderProgramObject, "uLS0");
    lightPositionUniform0 = glGetUniformLocation(shaderProgramObject, "uLightPosition0");
    
    // Lights 1
    laUniform1 = glGetUniformLocation(shaderProgramObject, "uLA1");
    ldUniform1 = glGetUniformLocation(shaderProgramObject, "uLD1");
    lsUniform1 = glGetUniformLocation(shaderProgramObject, "uLS1");
    lightPositionUniform1 = glGetUniformLocation(shaderProgramObject, "uLightPosition1");
    
    // Lights 2
    laUniform2 = glGetUniformLocation(shaderProgramObject, "uLA2");
    ldUniform2 = glGetUniformLocation(shaderProgramObject, "uLD2");
    lsUniform2 = glGetUniformLocation(shaderProgramObject, "uLS2");
    lightPositionUniform2 = glGetUniformLocation(shaderProgramObject, "uLightPosition2");
    
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");
    
    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
    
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

    // Cube VAO setup
    glGenVertexArrays(1, &vao_cube);
    glBindVertexArray(vao_cube);

    glGenBuffers(1, &vbo_position_cube);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cube);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_position), cube_position, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glGenBuffers(1, &vbo_texture_cube);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_texture_cube);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_texture_coordinates), cube_texture_coordinates, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);

    // Create a simple shader for the cube (texture display)
    const GLchar *cubeVertexShaderSourceCode =
    "#version 410 core\n " \
    "in vec4 aPosition; \n"\
    "in vec2 aTexCoord; \n"\
    "uniform mat4 uMVPMatrix; \n"\
    "out vec2 TexCoord; \n"\
    "void main(void)\n"\
    "{\n"\
        "TexCoord = aTexCoord; \n"\
        "gl_Position = uMVPMatrix * aPosition; \n"\
    "}\n";

    GLuint cubeVertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(cubeVertexShaderObject, 1, (const GLchar **)&cubeVertexShaderSourceCode, NULL);
    glCompileShader(cubeVertexShaderObject);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    glGetShaderiv(cubeVertexShaderObject, GL_COMPILE_STATUS, &status);
    if(status == GL_FALSE)
    {
        glGetShaderiv(cubeVertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(cubeVertexShaderObject, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "Cube Vertex Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }

    const GLchar* cubeFragmentShaderSourceCode =
    "#version 410 core \n" \
    "in vec2 TexCoord; \n"\
    "out vec4 FragColor; \n"\
    "uniform sampler2D uTextureSampler; \n"\
    "void main(void) \n" \
    "{ \n" \
        "FragColor = texture(uTextureSampler, TexCoord); \n" \
    "} \n" ;

    GLuint cubeFragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(cubeFragmentShaderObject, 1, (const GLchar**)&cubeFragmentShaderSourceCode, NULL);
    glCompileShader(cubeFragmentShaderObject);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    glGetShaderiv(cubeFragmentShaderObject, GL_COMPILE_STATUS, &status);
    if(status == GL_FALSE)
    {
        glGetShaderiv(cubeFragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(cubeFragmentShaderObject, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "Cube Fragment Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }

    shaderProgramObject = glCreateProgram();
    glAttachShader(shaderProgramObject, cubeVertexShaderObject);
    glAttachShader(shaderProgramObject, cubeFragmentShaderObject);
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
    glLinkProgram(shaderProgramObject);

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
                fprintf(gpFile, "Cube Shader Program Link Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }

    mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");

    glClearDepth(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_TEXTURE_2D);

    perspectiveProjectionMatrix = mat4::identity();

    NSRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;
    [self resize:width :height];

    // Create FBO and initialize sphere
    if([self createAndPrepareFboForDrawing:512 :512] == TRUE)
    {
        fprintf(gpFile, "FBO creation successful\n");
        fboResult = [self initialize_sphere];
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
    fprintf(gpFile, "GLSL Version: %s\n", glsl ? (char*)glsl : "NULL");
    fprintf(gpFile, "******************\n");
}

-(void)display
{
    [self display_sphere];
    
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    NSRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;
    [self resize:width :height];
    
    glUseProgram(shaderProgramObject);
    
    vmath::mat4 modelViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    vmath::mat4 rotationMatrix = vmath::mat4::identity();
    vmath::mat4 rotationMatrixX = vmath::mat4::identity();
    vmath::mat4 rotationMatrixY = vmath::mat4::identity();
    vmath::mat4 rotationMatrixZ = vmath::mat4::identity();
    
    modelViewMatrix = vmath::mat4::identity();
    translationMatrix = vmath::mat4::identity();
    rotationMatrix = vmath::mat4::identity();
    rotationMatrixX = vmath::rotate(angleCube, 1.0f, 0.0f, 0.0f);
    rotationMatrixY = vmath::rotate(angleCube, 0.0f, 1.0f, 0.0f);
    rotationMatrixZ = vmath::rotate(angleCube, 0.0f, 0.0f, 1.0f);
    rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ;
    translationMatrix = vmath::translate(0.0f, 0.0f, -6.0f);
    vmath::mat4 scaleMatrix = vmath::mat4::identity();
    scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);
    modelViewMatrix = translationMatrix * scaleMatrix * rotationMatrix;
    vmath::mat4 modelViewPorjectionMatrix = vmath::mat4::identity();
    modelViewPorjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewPorjectionMatrix);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboTexture);
    glUniform1i(textureSamplerUniform, 0);
    
    glBindVertexArray(vao_cube);
    
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDrawArrays(GL_TRIANGLES, 6, 6);
    glDrawArrays(GL_TRIANGLES, 12, 6);
    glDrawArrays(GL_TRIANGLES, 18, 6);
    glDrawArrays(GL_TRIANGLES, 24, 6);
    glDrawArrays(GL_TRIANGLES, 30, 6);
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

-(void)display_sphere
{
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    }
    
    [self resize_sphere:FBO_WIDTH :FBO_HEIGHT];
    
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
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
    
    vmath::mat4 modelMatrix = vmath::mat4::identity();
    vmath::mat4 ViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    
    translationMatrix = vmath::translate(0.0f, 0.0f, -2.0f);
    modelMatrix = translationMatrix;
    
    glUniformMatrix4fv(modelMatrixUniform_pf_sphere, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform_pf_sphere, 1, GL_FALSE, ViewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform_pf_sphere, 1, GL_FALSE, perspectiveProjectionMatrix_sphere);
    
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
    
    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);
    
    glBindVertexArray(0);
    glUseProgram(0);
    
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

-(void)myUpdate
{
    angleCube += 1.05f;
    if (angleCube >= 360.0f) {
        angleCube -= 360.0f;
    }
    
    Angle += 1.05f;
    if (Angle >= 360.0f) {
        Angle -= 360.0f;
    }
}

-(void)resize:(int)width :(int)height
{
    if (height <= 0)
    {
        height = 1;
    }
    
    perspectiveProjectionMatrix = vmath::perspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
}

-(void)resize_sphere:(int)width :(int)height
{
    if (height <= 0)
    {
        height = 1;
    }
    
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    perspectiveProjectionMatrix_sphere = vmath::perspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
}

-(BOOL)createAndPrepareFboForDrawing:(unsigned int)textureWidth :(unsigned int)textureHeight
{
    GLint maxRenderBufferSize;
    
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize);
    
    if(maxRenderBufferSize <= textureWidth || maxRenderBufferSize <= textureHeight)
    {
        fprintf(gpFile, "Max Render Buffer Size is less than texture size\n");
        return FALSE;
    }
    
    glGenFramebuffers(1, &FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    
    glGenRenderbuffers(1, &RBO);
    glBindRenderbuffer(GL_RENDERBUFFER, RBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight);
    
    glGenTextures(1, &fboTexture);
    glBindTexture(GL_TEXTURE_2D, fboTexture);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL);
    glGenerateMipmap(GL_TEXTURE_2D);
    
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTexture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, RBO);
    
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        fprintf(gpFile, "Frame Buffer Object Incomplete\n");
        return FALSE;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    return TRUE;
}

-(int)initialize_sphere
{
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
    
    const GLchar *vertexShaderSourceCode_pf =
        "#version 410 core\n"\
        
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
    
    GLuint vertexShaderObject_pf = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShaderObject_pf, 1, (const GLchar **)&vertexShaderSourceCode_pf, NULL);
    glCompileShader(vertexShaderObject_pf);
    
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
                glGetShaderInfoLog(vertexShaderObject_pf, infoLogLength, NULL, szInfoLog);
                fprintf(gpFile, "Vertex shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    const GLchar *fragmentShaderSourceCode_pf =
        "#version 410 core\n"\
        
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
                "{\n"\
                "normalizedLightDirection[i] = normalize(out_lightDirection[i]);\n"\
                "}\n"\
            
                "vec3 normalizedViewerVector = normalize(out_viewerVector);\n"\
                "vec3 ambientLight[3];\n"\
                "vec3 lightDirection[3];\n"\
                "vec3 diffuseLight[3];\n"\
                "vec3 reflectionVector[3];\n"\
                "vec3 specularLight[3];\n"\
                
                "for(int i = 0;i<3;i++)\n"\
                "{\n"\
                    "ambientLight[i] = uLa[i] * uKa;\n"\
                    "diffuseLight[i] = uLd[i] * uKd * max(dot(normalizedLightDirection[i], normalizedTransformedNormals), 0.0);\n"\
                    "reflectionVector[i] = reflect(-normalizedLightDirection[i], normalizedTransformedNormals);\n"\
                    "specularLight[i] = uLs[i] * uKs * pow(max(dot(reflectionVector[i], normalizedViewerVector), 0.0f), uMaterialShininess);\n"\
                    "phong_ADS_Light =  phong_ADS_Light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n"\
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
        [self uninitialize];
        return -1;
    }
    
    shaderProgramObject_pf_sphere = glCreateProgram();
    glAttachShader(shaderProgramObject_pf_sphere, vertexShaderObject_pf);
    glAttachShader(shaderProgramObject_pf_sphere, fragmentShaderObject_pf);
    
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
        [self uninitialize];
        return -1;
    }
    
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
    
    SphereGenerator *sphereGen = [[SphereGenerator alloc] init];
    [sphereGen makeSphere:0.5f slices:30 stacks:30];
    gNumVertices = [sphereGen getNumberOfSphereVertices];
    gNumElements = [sphereGen getNumberOfSphereElements];
    [sphereGen getSphereVertexData:sphere_vertices normals:sphere_normals textures:sphere_textures elements:sphere_elements];
    [sphereGen release];
    
    glGenVertexArrays(1, &gVao_sphere);
    glBindVertexArray(gVao_sphere);
    
    glGenBuffers(1, &gVbo_sphere_position);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_vertices), sphere_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glGenBuffers(1, &gVbo_sphere_normal);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glGenBuffers(1, &gVbo_sphere_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    
    glBindVertexArray(0);
    
    glClearDepth(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    perspectiveProjectionMatrix_sphere = vmath::mat4::identity();
    
    light_sphere[0].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].diffused = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].specular = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    
    light_sphere[1].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[1].diffused = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    light_sphere[1].specular = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    
    light_sphere[2].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[2].diffused = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    light_sphere[2].specular = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    
    [self resize_sphere:FBO_WIDTH :FBO_HEIGHT];
    return (0);
}

-(void)uninitialize
{
    if(fboResult == 0)
    {
        [self uninitialize_sphere];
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
    
    if(vbo_texture_cube)
    {
        glDeleteBuffers(1, &vbo_texture_cube);
        vbo_texture_cube = 0;
    }
    
    if(vbo_position_cube)
    {
        glDeleteBuffers(1, &vbo_position_cube);
        vbo_position_cube = 0;
    }
    
    if(vao_cube)
    {
        glDeleteVertexArrays(1, &vao_cube);
        vao_cube = 0;
    }
    
    if(shaderProgramObject)
    {
        glUseProgram(shaderProgramObject);
        
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            
            if(pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
                
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            
            free(pShaders);
            pShaders = 0;
        }
        
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject);
        shaderProgramObject = 0;
    }
}

-(void)uninitialize_sphere
{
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
    
    if (gVao_sphere)
    {
        glDeleteVertexArrays(1, &gVao_sphere);
        gVao_sphere = 0;
    }
    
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

// Destructor
-(void)dealloc
{
    if(displayLink)
    {
        CVDisplayLinkStop(displayLink);
        CVDisplayLinkRelease(displayLink);
    }
    
    [super dealloc];
}
@end

CVReturn myDisplayLinkCallback(CVDisplayLinkRef displayLinkRef, const CVTimeStamp *current, const CVTimeStamp *output, CVOptionFlags inputFlags, CVOptionFlags *outputFlags, void *view)
{
    CVReturn result = [(GLView *)view getFrameForTime:output];
    return result;
}


