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
#import <OpenCL/opencl.h>  // OpenCL for GPU compute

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
    AMC_ATTRIBUTE_COLOR
};

GLuint vao = 0;
GLuint vbo_position_cpu = 0;
GLuint vbo_gpu = 0;

GLuint mvpMatrixUniform = 0;    // mvp = model view position
GLuint colorUniform = 0;    // color uniform for wave color

mat4 perspectiveProjectionMatrix;

// Color variables
float waveColor[3] = {1.0f, 0.5f, 0.0f};  // Default: Orange
float bgColor[3] = {0.0f, 0.0f, 0.0f};    // Background color (default: black)

// Sine Wave Related variables
unsigned int gMeshWidth = 64;
unsigned int gMeshHeight = 64;
const unsigned int gMeshDepth = 4;
const unsigned int MIN_MESH_SIZE = 64;
const unsigned int MAX_MESH_SIZE = 1024;
const unsigned int MESH_SIZE_STEP = 64;

#define BLOCK_WIDTH 8
#define BLOCK_HEIGHT 8

float animationTime = 0.0f;
BOOL bOnGPU = FALSE;

// OpenCL Variables
cl_int oclResult;
cl_mem oclGraphicsResource = NULL;

cl_device_id oclDeviceID;
cl_context oclContext;
cl_command_queue oclCommandQueue;
cl_program oclProgram = NULL;
cl_kernel oclKernel = NULL;

// Position array for mesh (dynamically allocated)
float *position = NULL;

// GPU/CPU device flag
BOOL bUsingGPU = FALSE;

// Macro for mesh array size
#define MESH_ARRAY_SIZE (gMeshWidth * gMeshHeight * gMeshDepth)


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
    // Check for special keys (arrow keys, etc) using keyCode
    unsigned short keyCode = [event keyCode];
    
    // Arrow key codes on macOS
    // Up arrow: 126, Down arrow: 125
    if(keyCode == 126)  // Up arrow
    {
        // Increase mesh size
        if (gMeshWidth < MAX_MESH_SIZE)
        {
            gMeshWidth += MESH_SIZE_STEP;
            gMeshHeight += MESH_SIZE_STEP;
            if (gMeshWidth > MAX_MESH_SIZE) gMeshWidth = MAX_MESH_SIZE;
            if (gMeshHeight > MAX_MESH_SIZE) gMeshHeight = MAX_MESH_SIZE;
            fprintf(gpFile, "Mesh size increased to: %u x %u\n", gMeshWidth, gMeshHeight);
            fflush(gpFile);
            
            // Reallocate buffers
            [self reinitializeBuffers];
        }
        return;
    }
    else if(keyCode == 125)  // Down arrow
    {
        // Decrease mesh size
        if (gMeshWidth > MIN_MESH_SIZE)
        {
            gMeshWidth -= MESH_SIZE_STEP;
            gMeshHeight -= MESH_SIZE_STEP;
            if (gMeshWidth < MIN_MESH_SIZE) gMeshWidth = MIN_MESH_SIZE;
            if (gMeshHeight < MIN_MESH_SIZE) gMeshHeight = MIN_MESH_SIZE;
            fprintf(gpFile, "Mesh size decreased to: %u x %u\n", gMeshWidth, gMeshHeight);
            fflush(gpFile);
            
            // Reallocate buffers
            [self reinitializeBuffers];
        }
        return;
    }
    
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
        
        // Processor
        case 'P':
        case 'p':
            bOnGPU = FALSE;
            fprintf(gpFile, "Mode: CPU\n");
        break;
        
        // GPU (OpenCL)
        case 'H':
        case 'h':
            bOnGPU = TRUE;
            fprintf(gpFile, "Mode: GPU (OpenCL)\n");
        break;
        
        // Colors
        case 'R':
        case 'r':
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Color: RED\n");
        break;
        
        case 'G':
        case 'g':
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Color: GREEN\n");
        break;
        
        case 'B':
        case 'b':
            waveColor[0] = 0.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Color: BLUE\n");
        break;
        
        case 'Y':
        case 'y':
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;
            fprintf(gpFile, "Color: YELLOW\n");
        break;
        
        case 'W':
        case 'w':
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Color: WHITE\n");
        break;
        
        case 'C':
        case 'c':
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Color: CYAN\n");
        break;
        
        case 'M':
        case 'm':
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;
            fprintf(gpFile, "Color: MAGENTA\n");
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
    
    fprintf(gpFile, "=== Initialize Started ===\n");
    fflush(gpFile);
    
    // variables
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
        
    [self printGLInfo];
    
    // Long Code
        
    // OpenCL Initialization
    fprintf(gpFile, "Starting OpenCL initialization...\n");
    fflush(gpFile);
    
    cl_platform_id oclPlatformID;
    cl_device_id* oclDeviceIDs = NULL;
    cl_uint devCount;

    // Get Platform ID
    fprintf(gpFile, "Getting platform IDs...\n");
    fflush(gpFile);
    
    oclResult = clGetPlatformIDs(1, &oclPlatformID, NULL);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clGetPlatformIDs() failed with error code: %d\n", oclResult);
        fflush(gpFile);
        [self uninitialize];
        return -1;
    }
    
    fprintf(gpFile, "Platform ID obtained successfully\n");
    fflush(gpFile);

    // Get OpenCL Related Device Count - Try GPU first
    fprintf(gpFile, "Querying GPU devices...\n");
    fflush(gpFile);
    
    BOOL bUsingGPU = TRUE;
    oclResult = clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_GPU, 0, NULL, &devCount);
    if(oclResult != CL_SUCCESS || devCount == 0)
    {
        fprintf(gpFile, "No GPU devices found (error: %d, count: %u). Trying CPU devices...\n", oclResult, devCount);
        fflush(gpFile);
        
        bUsingGPU = FALSE;
        
        // Fallback to CPU devices
        oclResult = clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_CPU, 0, NULL, &devCount);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clGetDeviceIDs() for CPU failed with error: %d\n", oclResult);
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
        else if(devCount == 0)
        {
            fprintf(gpFile, "No CPU devices found either.\n");
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
        
        fprintf(gpFile, "Found %u CPU device(s)\n", devCount);
        fflush(gpFile);
        
        // Allocate memory to device ID Array
        oclDeviceIDs = (cl_device_id*)malloc(sizeof(cl_device_id) * devCount);
        if(!oclDeviceIDs)
        {
            fprintf(gpFile, "Failed to allocate device ID array\n");
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }

        // Fill our device id array with CPU devices
        oclResult = clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_CPU, devCount, oclDeviceIDs, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "Second call to clGetDeviceIDs() for CPU failed with error: %d\n", oclResult);
            fflush(gpFile);
            free(oclDeviceIDs);
            [self uninitialize];
            return -1;
        }
    }
    else
    {
        fprintf(gpFile, "Found %u GPU device(s)\n", devCount);
        fflush(gpFile);
        
        // Allocate memory to device ID Array
        oclDeviceIDs = (cl_device_id*)malloc(sizeof(cl_device_id) * devCount);
        if(!oclDeviceIDs)
        {
            fprintf(gpFile, "Failed to allocate device ID array\n");
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }

        // Fill our device id array with GPU devices
        oclResult = clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_GPU, devCount, oclDeviceIDs, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "Second call to clGetDeviceIDs() for GPU failed with error: %d\n", oclResult);
            fflush(gpFile);
            free(oclDeviceIDs);
            [self uninitialize];
            return -1;
        }
    }

    // From array select 0th device
    oclDeviceID = oclDeviceIDs[0];
    fprintf(gpFile, "Selected device: %p (GPU: %s)\n", oclDeviceID, bUsingGPU ? "YES" : "NO");
    fflush(gpFile);

    // Free the array memory
    free(oclDeviceIDs);
    oclDeviceIDs = NULL;

    // Initialize OpenCL Context
    fprintf(gpFile, "Creating OpenCL context...\n");
    fflush(gpFile);
    
    if(bUsingGPU)
    {
        // For GPU devices, use CGL sharegroup interop
        fprintf(gpFile, "GPU device detected - using CGL sharegroup interop\n");
        fflush(gpFile);
        
        CGLContextObj cglContext = (CGLContextObj)[[self openGLContext] CGLContextObj];
        if(!cglContext)
        {
            fprintf(gpFile, "ERROR: Failed to get CGL context\n");
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
        
        CGLShareGroupObj shareGroup = CGLGetShareGroup(cglContext);
        if(!shareGroup)
        {
            fprintf(gpFile, "ERROR: Failed to get CGL share group\n");
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
        
        cl_context_properties oclContextProperties[] =
        {
            CL_CONTEXT_PROPERTY_USE_CGL_SHAREGROUP_APPLE, (cl_context_properties)shareGroup,
            CL_CONTEXT_PLATFORM, (cl_context_properties)oclPlatformID,
            0
        };

        oclContext = clCreateContext(oclContextProperties, 1, &oclDeviceID, NULL, NULL, &oclResult);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clCreateContext() with CGL sharegroup failed with error code: %d\n", oclResult);
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
    }
    else
    {
        // For CPU devices, use regular OpenCL context (no GL interop)
        fprintf(gpFile, "CPU device detected - using regular OpenCL context (no GL interop)\n");
        fflush(gpFile);
        
        cl_context_properties oclContextProperties[] =
        {
            CL_CONTEXT_PLATFORM, (cl_context_properties)oclPlatformID,
            0
        };

        oclContext = clCreateContext(oclContextProperties, 1, &oclDeviceID, NULL, NULL, &oclResult);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clCreateContext() failed with error code: %d\n", oclResult);
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
    }
    
    fprintf(gpFile, "OpenCL context created successfully\n");
    fflush(gpFile);

    // Create OpenCL Command Queue
    fprintf(gpFile, "Creating OpenCL command queue...\n");
    fflush(gpFile);
    
    if(bUsingGPU)
    {
        // Use APPLE variant for GPU
        oclCommandQueue = clCreateCommandQueueWithPropertiesAPPLE(oclContext, oclDeviceID, 0, &oclResult);
    }
    else
    {
        // Use standard variant for CPU
        oclCommandQueue = clCreateCommandQueue(oclContext, oclDeviceID, 0, &oclResult);
    }
    
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateCommandQueue() failed with error code: %d\n", oclResult);
        fflush(gpFile);
        [self uninitialize];
        return -1;
    }
    
    fprintf(gpFile, "OpenCL command queue created successfully\n");
    fflush(gpFile);

    // OpenCL Kernel Source Code
    fprintf(gpFile, "Creating OpenCL kernel program...\n");
    fflush(gpFile);
    
    const char* oclKernelSourceCode =
    "\n" \
    "__kernel void sineWaveKernel(__global float4 *pos, unsigned int width, unsigned int height, float time)\n" \
    "{\n" \
    "    unsigned int i = get_global_id(0);\n" \
    "    unsigned int j = get_global_id(1);\n" \
    "    float u = (float)i / (float)width;\n" \
    "    float v = (float)j / (float)height;\n" \
    "    u = u * 2.0f - 1.0f;\n" \
    "    v = v * 2.0f - 1.0f;\n" \
    "    float frequency = 4.0f;\n" \
    "    float w = sin(u * frequency + time) * cos(v * frequency + time) * 0.5f;\n" \
    "    pos[j * width + i] = (float4)(u, w, v, 1.0f);\n" \
    "}\n";
    
    // Create opencl program using above code
    fprintf(gpFile, "Calling clCreateProgramWithSource...\n");
    fflush(gpFile);
    
    oclProgram = clCreateProgramWithSource(oclContext, 1, &oclKernelSourceCode, NULL, &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateProgramWithSource() failed with error code: %d\n", oclResult);
        fflush(gpFile);
        [self uninitialize];
        return -1;
    }
    
    fprintf(gpFile, "Program created successfully\n");
    fflush(gpFile);

    // Build OpenCL program
    fprintf(gpFile, "Building OpenCL program...\n");
    fflush(gpFile);
    
    oclResult = clBuildProgram(oclProgram, 0, NULL, "-cl-fast-relaxed-math", NULL, NULL);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clBuildProgram() failed with error code: %d\n", oclResult);
        fflush(gpFile);
        
        cl_int oclBuildResult;
        char szBuffer[512];

        oclBuildResult = clGetProgramBuildInfo(oclProgram, oclDeviceID, CL_PROGRAM_BUILD_LOG, sizeof(szBuffer), szBuffer, NULL);
        if(oclBuildResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clGetProgramBuildInfo() failed with error code: %d\n", oclBuildResult);
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
        else
        {
            fprintf(gpFile, "Program Build Log: \n%s\n", szBuffer);
            fflush(gpFile);
        }

        [self uninitialize];
        return -1;
    }
    
    fprintf(gpFile, "Program built successfully\n");
    fflush(gpFile);

    // Create OpenCL kernel
    fprintf(gpFile, "Creating OpenCL kernel...\n");
    fflush(gpFile);
    
    oclKernel = clCreateKernel(oclProgram, "sineWaveKernel", &oclResult);
    if(oclResult != CL_SUCCESS)
    {
        fprintf(gpFile, "clCreateKernel() failed with error code: %d\n", oclResult);
        fflush(gpFile);
        [self uninitialize];
        return -1;
    }
    
    fprintf(gpFile, "Kernel created successfully\n");
    fflush(gpFile);

    // VERTEX SHADER
    const GLchar *vertexShaderSourceCode =
        "#version 410 core\n" \
        "in vec4 aPosition;\n" \
        "in vec4 aColor;\n" \
        "out vec4 out_color;\n" \
        "uniform mat4 uMVPMatrix;\n" \
        "void main(void)\n" \
        "{\n" \
        "gl_Position=uMVPMatrix*aPosition;\n" \
        "out_color = aColor;\n" \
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
    
    // FRAGMENT SHADER
    const GLchar *fragmentShaderSourceCode =
        "#version 410 core\n" \
        "out vec4 FragColor;\n" \
        "in vec4 out_color;\n" \
        "uniform vec3 uWaveColor;\n" \
        "void main(void)\n" \
        "{\n" \
        "FragColor=vec4(uWaveColor, 1.0f);\n" \
        "}\n";
    
    // re initialize
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;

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
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor");
    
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
    fprintf(gpFile, "Getting shader uniforms...\n");
    fflush(gpFile);
    
    mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
    colorUniform = glGetUniformLocation(shaderProgramObject, "uWaveColor");
    
    fprintf(gpFile, "mvpMatrixUniform: %d, colorUniform: %d\n", mvpMatrixUniform, colorUniform);
    fflush(gpFile);

    // Allocate position array dynamically
    fprintf(gpFile, "Allocating position array...\n");
    fflush(gpFile);
    
    unsigned int totalSize = gMeshWidth * gMeshHeight * gMeshDepth;
    if (position != NULL)
    {
        free(position);
        position = NULL;
    }
    position = (float *)malloc(totalSize * sizeof(float));
    if (position == NULL)
    {
        fprintf(gpFile, "Failed to allocate position array\n");
        fflush(gpFile);
        return (-7);
    }
    fprintf(gpFile, "Allocated position array: %u x %u x %u = %u floats\n", gMeshWidth, gMeshHeight, gMeshDepth, totalSize);
    fflush(gpFile);

    // Initialize position array to 0
    for(unsigned int i = 0; i < totalSize; i++)
    {
        position[i] = 0.0f;
    }
    
    // Vertex array object for arrays of vertex attributes
    fprintf(gpFile, "Creating VAO and VBOs...\n");
    fflush(gpFile);
    
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // position - CPU buffer
    glGenBuffers(1, &vbo_position_cpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);
    unsigned int meshArraySize_cpu = gMeshWidth * gMeshHeight * gMeshDepth;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize_cpu * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    fprintf(gpFile, "CPU buffer created: %u\n", vbo_position_cpu);
    fflush(gpFile);

    // GPU buffer
    glGenBuffers(1, &vbo_gpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_gpu);
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * gMeshDepth;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    fprintf(gpFile, "GPU buffer created: %u\n", vbo_gpu);
    fflush(gpFile);

    glBindVertexArray(0);

    // Tell openGL to choose the color to clear the screen
    fprintf(gpFile, "Setting OpenGL state...\n");
    fflush(gpFile);
    
    glClearDepth(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // Create opencl graphics resource
    fprintf(gpFile, "Creating OpenCL graphics resource from GL buffer...\n");
    fflush(gpFile);
    
    if(bUsingGPU)
    {
        oclGraphicsResource = clCreateFromGLBuffer(oclContext, CL_MEM_WRITE_ONLY, vbo_gpu, &oclResult);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clCreateFromGLBuffer() failed with error code: %d\n", oclResult);
            fflush(gpFile);
            [self uninitialize];
            return -1;
        }
        fprintf(gpFile, "OpenCL graphics resource created successfully\n");
        fflush(gpFile);
    }
    else
    {
        fprintf(gpFile, "CPU device - skipping OpenCL graphics resource creation (no GL interop)\n");
        fflush(gpFile);
        oclGraphicsResource = NULL;
    }

    // Initialize projection matrix
    fprintf(gpFile, "Initializing projection matrix...\n");
    fflush(gpFile);
    
    perspectiveProjectionMatrix = vmath::mat4::identity();
    
    // Warm up resize
    fprintf(gpFile, "Calling resize...\n");
    fflush(gpFile);
    
    NSRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;
    [self resize:width :height];
    
    fprintf(gpFile, "=== Initialize Completed Successfully ===\n");
    fflush(gpFile);
    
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

    // Update window title with current mode and mesh size
    NSString *modeStr = bOnGPU ? @"GPU" : @"CPU";
    NSString *message = [NSString stringWithFormat:@"OpenGL-OpenCL Interop Sine Wave Visualization - Mode: %@ | Mesh: %u x %u", modeStr, gMeshWidth, gMeshHeight];
    
    // Update title on main thread
    dispatch_async(dispatch_get_main_queue(), ^{
        if([self window])
        {
            [[self window] setTitle:message];
        }
    });

    // Use shader program object
    glUseProgram(shaderProgramObject);

    // Transformation
    vmath::mat4 modelViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    translationMatrix = vmath::translate(0.0f, 0.0f, -1.0f);
    modelViewMatrix = translationMatrix;
    vmath::mat4 modelViewProjectionMatrix = vmath::mat4::identity();
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;

    // Send MVP matrix to shader
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);

    // Send color uniform
    glUniform3fv(colorUniform, 1, waveColor);

    // Bind with VAO
    glBindVertexArray(vao);

    if(bOnGPU == TRUE && oclKernel != NULL && oclGraphicsResource != NULL)
    {
        // Set kernel arguments
        oclResult = clSetKernelArg(oclKernel, 0, sizeof(cl_mem), &oclGraphicsResource);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 0th Arg \n");
            [self uninitialize];
            return;
        }

        oclResult = clSetKernelArg(oclKernel, 1, sizeof(unsigned int), &gMeshWidth);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 1st Arg\n");
            [self uninitialize];
            return;
        }

        oclResult = clSetKernelArg(oclKernel, 2, sizeof(unsigned int), &gMeshHeight);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 2nd Arg\n");
            [self uninitialize];
            return;
        }

        oclResult = clSetKernelArg(oclKernel, 3, sizeof(float), &animationTime);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clSetKernelArg() failed to 3rd Arg\n");
            [self uninitialize];
            return;
        }

        // Acquire GL objects
        oclResult = clEnqueueAcquireGLObjects(oclCommandQueue, 1, &oclGraphicsResource, 0, NULL, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clEnqueueAcquireGLObjects() failed \n");
            [self uninitialize];
            return;
        }

        // Enqueue kernel
        size_t globalWorkSize[2];
        globalWorkSize[0] = gMeshWidth;
        globalWorkSize[1] = gMeshHeight;

        size_t localWorkSize[2];
        localWorkSize[0] = 8;
        localWorkSize[1] = 8;

        oclResult = clEnqueueNDRangeKernel(oclCommandQueue, oclKernel, 2, NULL, globalWorkSize, localWorkSize, 0, NULL, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clEnqueueNDRangeKernel() failed \n");
            [self uninitialize];
            return;
        }

        // Release GL objects
        oclResult = clEnqueueReleaseGLObjects(oclCommandQueue, 1, &oclGraphicsResource, 0, NULL, NULL);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clEnqueueReleaseGLObjects() failed \n");
            [self uninitialize];
            return;
        }

        // Finish command queue
        clFinish(oclCommandQueue);

        // Bind GPU buffer
        glBindBuffer(GL_ARRAY_BUFFER, vbo_gpu);
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    }
    else
    {
        // CPU path: generate sine wave and upload to GPU
        [self sineWave:gMeshWidth :gMeshHeight :animationTime];
        glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);
        unsigned int meshArraySize = gMeshWidth * gMeshHeight * gMeshDepth;
        glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), position, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    }

    glDrawArrays(GL_POINTS, 0, gMeshWidth * gMeshHeight);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Unuse shader program object
    glUseProgram(0);
}

-(void)myUpdate
{
    animationTime += 0.01f;
}

-(void)reinitializeBuffers
{
    fprintf(gpFile, "Reinitializing buffers for new mesh size...\n");
    fflush(gpFile);
    
    // Release old OpenCL graphics resource
    if (oclGraphicsResource != NULL && bUsingGPU)
    {
        clReleaseMemObject(oclGraphicsResource);
        oclGraphicsResource = NULL;
    }
    
    // Delete old GPU buffer
    if (vbo_gpu)
    {
        glDeleteBuffers(1, &vbo_gpu);
        vbo_gpu = 0;
    }
    
    // Delete old CPU buffer
    if (vbo_position_cpu)
    {
        glDeleteBuffers(1, &vbo_position_cpu);
        vbo_position_cpu = 0;
    }
    
    // Reallocate position array
    unsigned int totalSize = gMeshWidth * gMeshHeight * gMeshDepth;
    if (position != NULL)
    {
        free(position);
        position = NULL;
    }
    position = (float *)malloc(totalSize * sizeof(float));
    if (position == NULL)
    {
        fprintf(gpFile, "Failed to reallocate position array\n");
        fflush(gpFile);
        return;
    }
    fprintf(gpFile, "Reallocated position array: %u x %u x %u = %u floats\n", gMeshWidth, gMeshHeight, gMeshDepth, totalSize);
    fflush(gpFile);
    
    // Initialize position array to 0
    for(unsigned int i = 0; i < totalSize; i++)
    {
        position[i] = 0.0f;
    }
    
    // Create new CPU buffer
    glGenBuffers(1, &vbo_position_cpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);
    unsigned int meshArraySize_cpu = gMeshWidth * gMeshHeight * gMeshDepth;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize_cpu * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    fprintf(gpFile, "CPU buffer recreated: %u\n", vbo_position_cpu);
    fflush(gpFile);
    
    // Create new GPU buffer
    glGenBuffers(1, &vbo_gpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_gpu);
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * gMeshDepth;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    fprintf(gpFile, "GPU buffer recreated: %u\n", vbo_gpu);
    fflush(gpFile);
    
    // Re-register OpenCL graphics resource if using GPU
    if(bUsingGPU)
    {
        oclGraphicsResource = clCreateFromGLBuffer(oclContext, CL_MEM_WRITE_ONLY, vbo_gpu, &oclResult);
        if(oclResult != CL_SUCCESS)
        {
            fprintf(gpFile, "clCreateFromGLBuffer() failed after resize: Error code %d\n", oclResult);
            fflush(gpFile);
            oclGraphicsResource = NULL;
        }
        else
        {
            fprintf(gpFile, "OpenCL-OpenGL interop re-initialized successfully for new mesh size.\n");
            fflush(gpFile);
        }
    }
}

-(void)sineWave:(unsigned int)mesh_width :(unsigned int)mesh_height :(float)time
{
    for(int i = 0; i < (int)gMeshWidth; i++)
    {
        for(int j = 0; j < (int)gMeshHeight; j++)
        {
            for(int k = 0; k < (int)gMeshDepth; k++)
            {
                float u = (float)i / (float)mesh_width;
                float v = (float)j / (float)mesh_height;
                
                u = u * 2.0f - 1.0f;
                v = v * 2.0f - 1.0f;

                float frequency = 4.0f;
                float w = sin(u * frequency + time) * cos(v * frequency + time) * 0.5f;
                unsigned int index = (i * gMeshHeight * gMeshDepth) + (j * gMeshDepth) + k;
                if(k == 0)
                {
                    position[index] = u;
                }
                if(k == 1)
                {
                    position[index] = w;
                }
                if(k == 2)
                {
                    position[index] = v;
                }
                if(k == 3)
                {
                    position[index] = 1.0f;
                }
            }
        }
    }
}

-(void)uninitialize
{
    // Release OpenCL resources
    if(vbo_gpu)
    {
        if(oclGraphicsResource)
        {
            clReleaseMemObject(oclGraphicsResource);
            oclGraphicsResource = NULL;
        }

        glDeleteBuffers(1, &vbo_gpu);
        vbo_gpu = 0;
    }

    // Free OpenCL
    if (oclKernel) {
      clReleaseKernel(oclKernel);
      oclKernel = NULL;
    }

    if (oclProgram) {
      clReleaseProgram(oclProgram);
      oclProgram = NULL;
    }

    if (oclCommandQueue) {
      clReleaseCommandQueue(oclCommandQueue);
      oclCommandQueue = NULL;
    }

    if (oclContext) {
      clReleaseContext(oclContext);
      oclContext = NULL;
    }

    // Free CPU buffer
    if(vbo_position_cpu)
    {
        glDeleteBuffers(1, &vbo_position_cpu);
        vbo_position_cpu = 0;
    }
    
    // Free VAO
    if(vao)
    {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
    
    // Free position array
    if(position)
    {
        free(position);
        position = NULL;
    }
    
    // Detach and Delete shaderProgramObject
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


	
