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

#define CHECKBOARD_WIDTH 64
#define CHECKBOARD_HEIGHT 64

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
    AMC_ATTRIBUTE_TEXCOORD,
};

GLuint vao = 0;
GLuint vbo_position = 0;
GLuint vbo_checkerboard_texture = 0;

GLuint mvpMatrixUniform = 0;    // mvp = model view position

mat4 perspectiveProjectionMatrix;

GLuint textureSamplerUniform = 0;

// Rotation angles
float anglePyramid = 0.0f;

// Texture related global variables
GLuint texture_checkerboard;

GLubyte checkerboard[CHECKBOARD_HEIGHT][CHECKBOARD_WIDTH][4];    // 3d array column major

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
    NSString *parentDirPath;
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
    
    // Get ParentDie
    NSBundle *appBundle = [NSBundle mainBundle];
    self->parentDirPath = [appBundle bundlePath];
    self->parentDirPath = [self->parentDirPath stringByDeletingLastPathComponent];

    
    // Long Code
        
    // Vertex Shader
    
    // 1. Write shader source code
    const GLchar *vertexShaderSourceCode =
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
        
        [self uninitialize];
        return -1;
    }
    
    // Get the required uniformed location from shader
        // 0th index of uniform position in gpu
        // attributes = data does not change on runtime
        mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
        
    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");
    
        // provide vertex position, color, normal, texcoord, ...etc
        // no glbegin, glend, glvertex3f,
    // provide vertex position, color, normal, texcoord, ...etc
        // no glbegin, glend, glvertex3f,
    const GLfloat rectangle_texture_coordinates[] = {
            1.0f, 1.0f,
            0.0f, 1.0f,
            0.0f, 0.0f,
            1.0f, 0.0f,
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
                     sizeof(GLfloat) * 3 * 4,         // Size of data array in bytes 4 vertices * 3 components * sizeof(GLfloat)
                     NULL,                 // Pointer to the data array
                     GL_DYNAMIC_DRAW);                   // Usage hint

        // 4 step
        // how to use the buffer data
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
        
        // 5 step
        // Enable binding point
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        
    // Texture Coordinate VBO
    glGenBuffers(1, &vbo_checkerboard_texture);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_checkerboard_texture);
        glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texture_coordinates), rectangle_texture_coordinates, GL_STATIC_DRAW); // Use pyramid_texture_coordinates
        glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);

        // 6 step
        // unbind
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        
        // vao related step
        glBindVertexArray(0);
        
        
    // Depth Related Code
    glClearDepth(1.0f);            //
    glEnable(GL_DEPTH_TEST);    //
    glDepthFunc(GL_LEQUAL);        //
    
    // OpenGL code starts
    // Tell opengl to Choose the color to clear the screen
    glClearColor(0.75f, 0.75f, 0.75f, 1.0f);    // gray
    
    // glLoadIdentity in resize
    perspectiveProjectionMatrix = mat4::identity();
    
    NSRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;

    [self loadGLTextureCheckerboard];
    
    // warmup resize
    [self resize:width :height];
    
    return 0;
}

-(void) makeCheckerboard
{
    // variable declarations
    int i, j, c;
    
    for(i = 0; i < CHECKBOARD_HEIGHT; i++)
    {
        for(j = 0; j < CHECKBOARD_WIDTH; j++)
        {
            // i & 0x8: Checks if the 4th bit of i is set (equivalent to i % 16 >= 8).
            // j & 0x8: Same check for j.
            // ^ (XOR): Returns 1 (true) if either condition is true but not both.
            // * 255: Converts the boolean result (0 or 1) to grayscale (0 = black, 255 = white).
            
            c = (((i & 0x8) == 0) ^ ((j & 0x8) == 0)) * 255;
            
            checkerboard[i][j][0] = (GLubyte) c;  // Red channel
            checkerboard[i][j][1] = (GLubyte) c;  // Green channel
            checkerboard[i][j][2] = (GLubyte) c;  // Blue channel
            checkerboard[i][j][3] = (GLubyte) 255; // Alpha (fully opaque)

        }
    }
    
}

-(void) loadGLTextureCheckerboard
{
    // code
    [self makeCheckerboard];
        
    // Generate opengl texture object
    glGenTextures(1, &texture_checkerboard);
        
    // Bind to the new structure
    glBindTexture(GL_TEXTURE_2D, texture_checkerboard);
        
    // Unpack the image into memory for faster loading, rgba
    // never 0
    // 1 - dont do unpacking by row column - default
    // 2 - do unpacking by a number divisible by 2
    // 4 - do unpacking by rgba row column method
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    
    // Mipmapping
    // MAG - magnified object when object is near
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        
    // MIN - minification when object is far
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    
    // GL_TEXTURE_WRAP_S - wrap horizontally
    // repeat the patterns
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    
    // GL_TEXTURE_WRAP_T - wrap vertically
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    // No mipmapping for procedural texture
    // Combination of two functions = glTexImage2D, glGenerateMipMap
    //gluBuild2DMipmaps(GL_TEXTURE_2D, 3, bmp.bmWidth, bmp.bmHeight, GL_BGR_EXT, GL_UNSIGNED_BYTE, bmp.bmBits);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, CHECKBOARD_WIDTH, CHECKBOARD_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, checkerboard);
    
    // Unbind
    glBindTexture(GL_TEXTURE_2D, 0);

}

-(GLuint) loadGLTexture:(const char*)textureFileName
{
    // code
    NSString *textureFileNameWithPath = [NSString stringWithFormat:@"%@/%s", parentDirPath, textureFileName];

    // get NSImage object
    NSImage *nsImage = [[NSImage alloc]initWithContentsOfFile:textureFileNameWithPath];

    // Error checking & return 0 if error
    if(nsImage == nil)
    {
        fprintf(gpFile, "NSImage Failed!\n");
        return 0;
    }

    // convert NSImage to CGImage
    CGImageRef cgImage = [nsImage CGImageForProposedRect:nil context:nil hints:nil];

    // Error checking for cgImage
    if(cgImage == NULL)
    {
        fprintf(gpFile, "CGImage conversion failed!\n");
        [nsImage release];
        return 0;
    }

    // get width and height
    int imageWidth = (int)CGImageGetWidth(cgImage);
    int imageHeight = (int)CGImageGetHeight(cgImage);
    
    // get image data step 1: get CGDataProvider
    CGDataProviderRef cgDataProvider = CGImageGetDataProvider(cgImage);

    // get image data step 2: get CFData representation of CGData
    CFDataRef cfData = CGDataProviderCopyData(cgDataProvider);

    // step3: get CFData in form of bytes
    void* imageData = (void*)CFDataGetBytePtr(cfData);

    // Error checking for imageData
    if(imageData == NULL)
    {
        fprintf(gpFile, "Image data extraction failed!\n");
        CFRelease(cfData);
        [nsImage release];
        return 0;
    }

    // Usual Texture code
    GLuint texture;

    // Generate opengl texture object
    glGenTextures(1, &texture);

    // Bind to the new structure
    glBindTexture(GL_TEXTURE_2D, texture);

    // Unpack the image into memory for faster loading
    // This ensures proper byte alignment for your image data
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Mipmapping parameters
    // MAG_FILTER: how to sample when object is magnified (close up)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // MIN_FILTER: how to sample when object is minified (far away)
    // GL_LINEAR_MIPMAP_LINEAR for smoother transitions between mipmap levels
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

    // Specify the texture image data to OpenGL
    // Parameters:
    // target: GL_TEXTURE_2D
    // level: 0 (base mipmap level)
    // internalformat: GL_RGBA (OpenGL will store it as 4 components)
    // width, height: dimensions of the image
    // border: Must be 0
    // format: GL_RGBA (format of the pixel data you are providing)
    // type: GL_UNSIGNED_BYTE (data type of each color component)
    // data: pointer to the image data
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, imageWidth, imageHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, imageData);

    // Generate mipmaps AFTER sending the base image
    glGenerateMipmap(GL_TEXTURE_2D);

    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);

    // release CFData
    CFRelease(cfData);

    // release NSImage
    [nsImage release];

    return texture;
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
    // transformations
    
    // glloadidentity in display
    // 1. Create the Model-View Matrix
    mat4 modelViewMatrix = mat4::identity();
    
    // 2. Create the Translation Matrix
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -4.5f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix;
    
    // NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
    
    mat4 modelViewProjectionMatrix = mat4::identity();
    
    // order is imp in matrix multiplication
    // 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // send this matrix to the vertex shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Activate texture unit 0
    glActiveTexture(GL_TEXTURE0);
    
    // Bind the texture (texture_stone) to texture unit 0
    glBindTexture(GL_TEXTURE_2D, texture_checkerboard);
    
    glUniform1i(textureSamplerUniform, 0);

    // Bind the VAO before drawing
    glBindVertexArray(vao);
    
    GLfloat rectangle_position[12];

    rectangle_position[0] = 0.0f;
    rectangle_position[1] = 1.0f;
    rectangle_position[2] = 0.0f;

    rectangle_position[3] = -2.0f;
    rectangle_position[4] = 1.0f;
    rectangle_position[5] = 0.0f;

    rectangle_position[6] = -2.0f;
    rectangle_position[7] = -1.0f;
    rectangle_position[8] = 0.0f;

    rectangle_position[9] = 0.0f;
    rectangle_position[10] = -1.0f;
    rectangle_position[11] = 0.0f;

    // Upload data to the bound buffer
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position);
    glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);    // 4 vertices

    translateMatrix = vmath::translate(1.5f, 0.0f, -4.5f); // Translate on the Z-axis
    mat4 rotateMatrix = vmath::rotate(50.0f, 0.0f, 0.5f, 0.0f); // Rotate on the Y-axis
    mat4 scaleMatrix = vmath::scale(1.0f, 0.8f, 1.0f); // Scale on the X-axis

    modelViewMatrix = modelViewMatrix * translateMatrix;
    modelViewMatrix = modelViewMatrix * rotateMatrix;
    modelViewMatrix = modelViewMatrix * scaleMatrix;
    
    modelViewProjectionMatrix = mat4::identity();
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // 2nd rectangle
    rectangle_position[0] = 2.41421f;
    rectangle_position[1] = 1.0f;
    rectangle_position[2] = -1.41421f;

    rectangle_position[3] = 1.0f;
    rectangle_position[4] = 1.0f;
    rectangle_position[5] = 0.0f;

    rectangle_position[6] = 1.0f;
    rectangle_position[7] = -1.0f;
    rectangle_position[8] = 0.0f;

    rectangle_position[9] = 2.41421f;
    rectangle_position[10] = -1.0f;
    rectangle_position[11] = -1.41421f;

    // Upload data to the bound buffer
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position);
    glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);    // 4 vertices

    // Unbind VAO
    glBindVertexArray(0);

    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Unload
    // Un-use shaderProgramObject
    glUseProgram(0);
}


// update() is in NSOpenGLView
-(void)myUpdate
{
}

-(void)uninitialize
{
    // code
    
    if(texture_checkerboard)
    {
        glDeleteTextures(1, &texture_checkerboard);
        texture_checkerboard = 0;
    }

    if(vbo_checkerboard_texture)
    {
        glDeleteBuffers(1, &vbo_checkerboard_texture);
        vbo_checkerboard_texture = 0;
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


