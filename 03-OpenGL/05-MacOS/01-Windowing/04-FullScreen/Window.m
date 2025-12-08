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

// Forward declaration of AppDelegate class that conforms to NSApplicationDelegate and NSWindowDelegate protocols
@interface AppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@end

// Forward declaration of custom MyView class that inherits from NSView
@interface MyView : NSView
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
    MyView *view;      // Custom view that fills window content area
}

// Called after application finishes launching - equivalent to WM_CREATE
-(void)applicationDidFinishLaunching:(NSNotification *) notification  // notification contains launch info
{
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

    // Create custom view instance with window's content rect size
    view = [[MyView alloc]initWithFrame:winRect];  // Pass frame for view sizing

    // Set custom view as window's content view (replaces default empty view)
    [window setContentView:view];

    // Set self (AppDelegate) as window delegate to receive window events
    [window setDelegate:self];

    // Make window key (receives keyboard) and bring to front of window stack
    [window makeKeyAndOrderFront:self];  // self is sender parameter

}

// Called when app is about to quit
-(void)applicationWillTerminate:(NSNotification *)notification  // Cleanup opportunity before exit
{
    // Empty - no special cleanup needed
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
    [view release];    // Decrement view retain count
    [window release];  // Decrement window retain count

    // Call superclass destructor last
    [super dealloc];
}
@end

// Custom view implementation for drawing and event handling
@implementation MyView
{
    @private
    NSString *text;              // Text string to display (Hello World or event messages)
    NSColor *backgroundColor;    // NSColor wrapper for background
    struct CGColor *bgColor;     // Core Graphics color ref for layer (not CGColorRef*)
}

// Designated initializer for NSView
-(id)initWithFrame:(NSRect)frame  // frame is the rectangle bounds for this view
{
    // Chain to superclass initializer first
    self = [super initWithFrame:frame];
    if(self)  // Check if initialization succeeded (self != nil)
    {
        
        [[self window]setContentView:self];  // Sets self as window content view

        // Initial text to display
        text = @"Hello World!!";  // Retained by assignment (NSString is immutable)

        // Enable Core Animation layer-backing for hardware acceleration
        [self setWantsLayer:YES];  // Allows layer property and GPU acceleration

        // Create black NSColor for background
        backgroundColor = [NSColor blackColor];  // System black color (+1 retain)

        // Convert NSColor to Core Graphics color for layer use
        bgColor = [backgroundColor CGColor];  // Bridge transfer, no retain needed

        // Set layer background color (CALayer property)
        [[self layer] setBackgroundColor:bgColor];  // GPU-accelerated background

    }
    // If init failed, self is nil - returns nil to caller
    return self;
}

// Custom drawing method - called when view needs redrawing (WM_PAINT equivalent)
-(void)drawRect:(NSRect)dirtyRect  // dirtyRect is region that needs repainting
{
    // Create Helvetica font at 32pt size
    NSFont *textFont = [NSFont fontWithName:@"Helvetica" size:32];  // +1 retain on font
    
    // Create green color (R=0,G=1,B=0,A=1)
    NSColor *textColor = [NSColor colorWithDeviceRed:0.0 green:1.0 blue:0.0 alpha:1.0];  // Device RGB space
    
    // Create attribute dictionary for text drawing
    NSDictionary *dictionary = [NSDictionary dictionaryWithObjectsAndKeys:
                               textFont, NSFontAttributeName,      // Font attribute
                               textColor, NSForegroundColorAttributeName,  // Text color attribute
                               nil];  // End of key-value pairs
    
    // Calculate rendered text size using attributes
    NSSize textSize = [text sizeWithAttributes:dictionary];  // Measures string bounds
    
    // Calculate centered position
    NSPoint point;
    point.x = (dirtyRect.size.width/2) - (textSize.width/2);   // Horizontal center
    point.y = (dirtyRect.size.height/2) - (textSize.height/2) + 12;  // Vertical center + offset

    // Draw text at calculated position using attributes
    [text drawAtPoint:point withAttributes:dictionary];  // Renders to current context
}

// Allow this view to become first responder (receive keyboard events)
-(BOOL)acceptsFirstResponder  // Returns YES to become keyboard target
{
    // Force this view to become first responder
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
            [self release];  // Release self (dangerous in keyDown - avoid if ARC)
            [NSApp terminate:self];  // Quit application
            break;
        
        case 'f':  // Lowercase F
        case 'F':  // Uppercase F
            text = @" 'F' or 'f' Key Is Pressed";  // Update display text
            [[self window] toggleFullScreen:self];  // Toggle fullscreen mode
            break;

        default:  // All other keys ignored
            break;
    }
}

// Handle left mouse button down events
-(void)mouseDown:(NSEvent *)event  // Left mouse button press
{
    // Update text to show mouse event occurred
    text = @"Left Mouse Button Is Pressed";
    // Request redraw of entire view
    [self setNeedsDisplay:YES];  // Marks view dirty, triggers drawRect:
}

// Destructor
-(void)dealloc
{
    // bgColor is Core Foundation - no release needed (bridge transferred)
    // text/backgroundColor autoreleased or managed elsewhere
    [super dealloc];  // Call superclass cleanup first
}
@end


