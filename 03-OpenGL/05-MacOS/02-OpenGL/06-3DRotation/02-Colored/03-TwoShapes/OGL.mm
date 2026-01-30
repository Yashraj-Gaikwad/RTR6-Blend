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

// Namespaces
using namespace vmath;

// Global Variables
FILE *gpFile = NULL;    // C NULL

// OpenGL Variables
GLuint shaderProgramObject = 0;

enum
{
    AMC_ATTRIBUTE_POSITION = 0,
    AMC_ATTRIBUTE_COLOR = 1,
};

// For the Triangle
GLuint vao_pyramid = 0;
GLuint vbo_pyramid_position = 0;

// For the Rectangle
GLuint vao_cube = 0;
GLuint vbo_cube_position = 0;

GLuint vbo_cube_color = 0;
GLuint vbo_pyramid_color = 0;

GLuint mvpMatrixUniform = 0;    // mvp = model view position

mat4 perspectiveProjectionMatrix;

// Rotation angles
GLfloat CubeAngle = 0.0f;
GLfloat anglePyramid = 0.0f;
	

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
        "in vec4 aColor; \n"\
        
        "uniform mat4 uMVPMatrix; \n"\
        
        "out vec4 fs_in_color; \n"\
        
        "void main(void)\n"\
        
        "{\n"\
        
            "gl_Position = uMVPMatrix * aPosition; \n"\
            
            "fs_in_color = aColor; \n"\
        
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
    "in vec4 fs_in_color; \n"\
        
        "out vec4 Fragcolor; \n"\
        
        "void main(void) \n" \

        "{ \n" \

            "Fragcolor = fs_in_color; \n" \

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
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor"); // New: Bind color attribute
    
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
        // 0th index of uniform position in gpu
        // attributes = data does not change on runtime
        mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
        
    // provide vertex position, color, normal, texcoord, ...etc
    const GLfloat pyramid_position[] = {
                                        
                                        // Front Face
                                        0.0f, 1.0f, 0.0f,
                                        -1.0f, -1.0f, 1.0f,
                                        1.0f, -1.0f, 1.0f,
                                        
                                        // Right Face
                                        0.0f, 1.0f, 0.0f,
                                        1.0f, -1.0f, 1.0f,
                                        1.0f, -1.0f, -1.0f,
                                        
                                        // Back Face
                                        0.0f, 1.0f, 0.0f,
                                        1.0f, -1.0f, -1.0f,
                                        -1.0f, -1.0f, -1.0f,
                                        
                                        // Left Face
                                        0.0f, 1.0f, 0.0f,
                                        -1.0f, -1.0f, -1.0f,
                                        -1.0f, -1.0f, 1.0f

};
    
    const GLfloat pyramid_colors[] = {
    
    // Front Face
    // Apex
    1.0f, 0.0f, 0.0f,
    // Left Bottom
    0.0f, 1.0f, 0.0f,
    // Right Bottom
    0.0f, 0.0f, 1.0f,

    // Right Face
    // Apex
    1.0f, 0.0f, 0.0f,
    // Left Bottom
    0.0f, 0.0f, 1.0f,
    // Right Bottom
    0.0f, 1.0f, 0.0f,

    // Back Face
    // Apex
    1.0f, 0.0f, 0.0f,
    // Left Face
    0.0f, 1.0f, 0.0f,
    // Right Face
    0.0f, 0.0f, 1.0f,

    // Left Face
    // Apex
    1.0f, 0.0f, 0.0f,
    // Left Bottom
    0.0f, 0.0f, 1.0f,
    // Right Bottom
    0.0f, 1.0f, 0.0f,
    
    };


    // gl begins
    // 1 step
    // vertex array object for arrays of vertex attributes
    // vao can be created anywhere in gpu memory
    glGenVertexArrays(1, &vao_pyramid);
    
    // 2 step
    glBindVertexArray(vao_pyramid);
    
    // 3 step
    // position
    // create a buffer in gpu memory for my array
    glGenBuffers(1, &vbo_pyramid_position);
    
    // array specific buffer
    // data will go in buffer
    // Bind the buffer
    glBindBuffer(GL_ARRAY_BUFFER, vbo_pyramid_position);

    // Upload data to the bound buffer
    glBufferData(GL_ARRAY_BUFFER,                   // Target
                 sizeof(pyramid_position),         // Size of data array in bytes
                 pyramid_position,                 // Pointer to the data array
                 GL_STATIC_DRAW);                   // Usage hint

    // 4 step
    // how to use the buffer data
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    
    // 5 step
    // Enable binding point
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    
    glGenBuffers(1, &vbo_pyramid_color); // Declare vbo_pyramid_color globally/as member
        glBindBuffer(GL_ARRAY_BUFFER, vbo_pyramid_color); // Bind the color VBO
        glBufferData(GL_ARRAY_BUFFER,
                     sizeof(pyramid_colors),
                     pyramid_colors,
                     GL_STATIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); // 3 components (RGB)
        glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); // Enable the color attribute
        
    // 6 step
    // unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    // vao related step
    glBindVertexArray(0);
    
    const GLfloat cube_position[] = {
                                        
                                        // Front Face
                                        1.0f, 1.0f, 1.0f,
                                        -1.0f, 1.0f, 1.0f,
                                        -1.0f, -1.0f, 1.0f,
                                        1.0f, -1.0f, 1.0f,
                                        
                                        // Right Face
                                        1.0f, 1.0f, -1.0f,
                                        1.0f, 1.0f, 1.0f,
                                        1.0f, -1.0f, 1.0f,
                                        1.0f, -1.0f, -1.0f,
                                        
                                        // Back Face
                                        -1.0f, 1.0f, -1.0f,
                                        1.0f, 1.0f, -1.0f,
                                        1.0f, -1.0f, -1.0f,
                                        -1.0f, -1.0f, -1.0f,
                                        
                                        // Left Face
                                        -1.0f, 1.0f, 1.0f,
                                        -1.0f, 1.0f, -1.0f,
                                        -1.0f, -1.0f, -1.0f,
                                        -1.0f, -1.0f, 1.0f,
                                        
                                        // Top Face
                                        1.0f, 1.0f, -1.0f,
                                        -1.0f, 1.0f, -1.0f,
                                        -1.0f, 1.0f, 1.0f,
                                        1.0f, 1.0f, 1.0f,
                                        
                                        // Bottom Face
                                        1.0f, -1.0f, -1.0f,
                                        -1.0f, -1.0f, -1.0f,
                                        -1.0f, -1.0f, 1.0f,
                                        1.0f, -1.0f, 1.0f,

};
    
    GLfloat cube_colors[] =
    {
        // front
        1.0f, 0.0f, 0.0f, // top-right of front
        1.0f, 0.0f, 0.0f, // top-left of front
        1.0f, 0.0f, 0.0f, // bottom-left of front
        1.0f, 0.0f, 0.0f, // bottom-right of front

        // right
        0.0f, 0.0f, 1.0f, // top-right of right
        0.0f, 0.0f, 1.0f, // top-left of right
        0.0f, 0.0f, 1.0f, // bottom-left of right
        0.0f, 0.0f, 1.0f, // bottom-right of right

        // back
        1.0f, 1.0f, 0.0f, // top-right of back
        1.0f, 1.0f, 0.0f, // top-left of back
        1.0f, 1.0f, 0.0f, // bottom-left of back
        1.0f, 1.0f, 0.0f, // bottom-right of back

        // left
        1.0f, 0.0f, 1.0f, // top-right of left
        1.0f, 0.0f, 1.0f, // top-left of left
        1.0f, 0.0f, 1.0f, // bottom-left of left
        1.0f, 0.0f, 1.0f, // bottom-right of left

        // top
        0.0f, 1.0f, 0.0f, // top-right of top
        0.0f, 1.0f, 0.0f, // top-left of top
        0.0f, 1.0f, 0.0f, // bottom-left of top
        0.0f, 1.0f, 0.0f, // bottom-right of top

        // bottom
        1.0f, 0.5f, 0.0f, // top-right of bottom
        1.0f, 0.5f, 0.0f, // top-left of bottom
        1.0f, 0.5f, 0.0f, // bottom-left of bottom
        1.0f, 0.5f, 0.0f, // bottom-right of bottom
    };
    
    // gl begins
    // 1 step
    glGenVertexArrays(1, &vao_cube);
    
    // 2 step
    glBindVertexArray(vao_cube);
    
    // 3 step
    glGenBuffers(1, &vbo_cube_position);
    
    // Bind the buffer
    glBindBuffer(GL_ARRAY_BUFFER, vbo_cube_position);

    // Upload data to the bound buffer
    glBufferData(GL_ARRAY_BUFFER,                   // Target
                 sizeof(cube_position),         // Size of data array in bytes
                 cube_position,                 // Pointer to the data array
                 GL_STATIC_DRAW);                   // Usage hint


        // 4 step
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
        
        // 5 step
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        
    glGenBuffers(1, &vbo_cube_color); // Declare vbo_cube_color globally/as member
        glBindBuffer(GL_ARRAY_BUFFER, vbo_cube_color); // Bind the color VBO
        glBufferData(GL_ARRAY_BUFFER,
                     sizeof(cube_colors),
                     cube_colors,
                     GL_STATIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); // 3 components (RGB)
        glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); // Enable the color attribute
        
        // 6 step
        // unbind
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        
        // vao related step
        glBindVertexArray(0);
        
        
	// Depth Related Code
	glClearDepth(1.0f);			// 
	glEnable(GL_DEPTH_TEST);	//
	glDepthFunc(GL_LEQUAL);		// 
	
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
    
    // Load
    // Use shaderProgramObject
    glUseProgram(shaderProgramObject);
    
    // code
    // matrices
    mat4 modelViewMatrix;
    mat4 modelViewProjectionMatrix;
    mat4 translateMatrix;
    mat4 rotateMatrix;
    //mat4 scaleMatrix;
    
    // transformations
    
    // Draw Triangle
    // 1. Create the Model-View Matrix
    modelViewMatrix = mat4::identity();
    
    // 2. Create the Translation Matrix
    rotateMatrix = vmath::rotate(anglePyramid, 0.0f, 1.0f, 0.0f); // Rotate
    
    // The vmath::translate function creates a translation matrix
    translateMatrix = vmath::translate(-1.5f, 0.0f, -6.0f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix * rotateMatrix;    // rotate about itself
    
    // NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
    modelViewProjectionMatrix = mat4::identity();
    
    // order is imp in matrix multiplication
    // 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // send this matrix to the vertex shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Bind the VAO before drawing
    glBindVertexArray(vao_pyramid);
    
    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLES, 0, 12);
    
    // Draw Rectangle
    // glloadidentity in display
    // 1. Create the Model-View Matrix
    modelViewMatrix = mat4::identity();
    
    // 2. Create the Translation Matrix
    mat4 rotateMatrixX = vmath::rotate(CubeAngle, 1.0f, 0.0f, 0.0f);
    mat4 rotateMatrixY = vmath::rotate(CubeAngle, 0.0f, 1.0f, 0.0f);
    mat4 rotateMatrixZ = vmath::rotate(CubeAngle, 0.0f, 0.0f, 1.0f);
    
    mat4 cube_rotationMatrix = rotateMatrixX * rotateMatrixY * rotateMatrixZ;
    
    mat4 scaleMatrix = mat4::identity();
    
    scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);
    
    // The vmath::translate function creates a translation matrix
    translateMatrix = vmath::translate(1.5f, 0.0f, -6.0f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix * scaleMatrix * cube_rotationMatrix;    // rotate about itself
    
    // NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
    
    modelViewProjectionMatrix = mat4::identity();
    
    // order is imp in matrix multiplication
    // 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // send this matrix to the vertex shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Bind the VAO before drawing
    glBindVertexArray(vao_cube);
    
    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 4, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 8, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 12, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 16, 4);
    glDrawArrays(GL_TRIANGLE_FAN, 20, 4);
    
    
    // Unload
    // Un-use shaderProgramObject
    glUseProgram(0);
    
}

// update() is in NSOpenGLView
-(void)myUpdate
{
    CubeAngle += 1.1f; // Speed for X rotation
    if (CubeAngle >= 360.0f) {
        CubeAngle -= 360.0f;
    }
    
    anglePyramid = anglePyramid + 1.1f;
    if(anglePyramid >= 360.0f)
    {
        anglePyramid -= 360.0f;
    }
}


-(void)uninitialize
{
    // code
    
// Detach and Delete shaderProgramObject and shaderobjects
    
    // free vbo_triangle_position
    if (vbo_pyramid_color) { // New: Delete color VBO
            glDeleteBuffers(1, &vbo_pyramid_color);
            vbo_pyramid_color = 0;
        }
        
    if (vbo_cube_color) { // New: Delete color VBO
            glDeleteBuffers(1, &vbo_cube_color);
            vbo_cube_color = 0;
        }
        
        
    // free vbo_pyramid_position
        if(vbo_pyramid_position)
        {
            glDeleteBuffers(1, &vbo_pyramid_position);
            vbo_pyramid_position = 0;
        }
        
        // free vao_pyramid
        if(vao_pyramid)
        {
            glDeleteVertexArrays(1, &vao_pyramid);
            vao_pyramid = 0;
        }
        
        // free vbo_cube_position
        if(vbo_cube_position)
        {
            glDeleteBuffers(1, &vbo_cube_position);
            vbo_cube_position = 0;
        }
        
        // free vao_pyramid
        if(vao_cube)
        {
            glDeleteVertexArrays(1, &vao_cube);
            vao_cube = 0;
        }
        
        
    GLint numShaders = 0;
    
    // Get number of shaders
    glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
    
    if(numShaders > 0)
    {
        // create an array to hold shader objects
        GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
        
        if(pShaders != NULL)
        {
            // get shader
    // Generic for all shaders any no. and type
    if(shaderProgramObject)
    {
        glUseProgram(shaderProgramObject);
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


