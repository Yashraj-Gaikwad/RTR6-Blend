//
//  MyView.m
//  window2
//
//  Created by Yashraj Gaikwad on 22/12/25.
//

#import "MyView.h"
	
@implementation MyView
{
    NSString* text;
}

-(id)initWithFrame:(CGRect)frame
{
    // code
    self = [super initWithFrame:frame];
    if(self)
    {
        [self setBackgroundColor:[UIColor blackColor]];
        
        // Initial text to display
        text = @"Hello World!!";
        
        // event handling
        // single tap
        UITapGestureRecognizer *singleTapGestureRecognizer = [[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(onSingleTap:)];
        [singleTapGestureRecognizer setNumberOfTapsRequired:1];
        [singleTapGestureRecognizer setNumberOfTouchesRequired:1];
        [singleTapGestureRecognizer setDelegate:self];
        [self addGestureRecognizer:singleTapGestureRecognizer];
        
        // double tap
        UITapGestureRecognizer *doubleTapGestureRecognizer = [[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(onDoubleTap:)];
        [doubleTapGestureRecognizer setNumberOfTapsRequired:2];
        [doubleTapGestureRecognizer setNumberOfTouchesRequired:1];
        [doubleTapGestureRecognizer setDelegate:self];
        [self addGestureRecognizer:doubleTapGestureRecognizer];
        
        // tell single tap recognizer to fail when there is double tap
        [singleTapGestureRecognizer requireGestureRecognizerToFail:doubleTapGestureRecognizer];
        
        // swipe
        UISwipeGestureRecognizer *swipeGestureRecognizer = [[UISwipeGestureRecognizer alloc]initWithTarget:self action:@selector(onSwipe:)];
        [swipeGestureRecognizer setDelegate:self];
        [self addGestureRecognizer:swipeGestureRecognizer];
        
        // longPress
        UILongPressGestureRecognizer *longPressGestureRecognizer = [[UILongPressGestureRecognizer alloc]initWithTarget:self action:@selector(onLongPress:)];
        [longPressGestureRecognizer setDelegate:self];
        [self addGestureRecognizer:longPressGestureRecognizer];
        
        
    }
    return self;
}

-(void)drawRect:(CGRect)rect
{
    // Drawing code
    // Create Helvetica font at 32pt size
    UIFont *textFont = [UIFont fontWithName:@"Helvetica" size:32];  // +1 retain on font
    
    // Create green color (R=0,G=1,B=0,A=1)
    UIColor *textColor = [UIColor colorWithRed:0.0 green:1.0 blue:0.0 alpha:1.0];  // Device RGB space
    
    // Create attribute dictionary for text drawing
    NSDictionary *dictionary = [NSDictionary dictionaryWithObjectsAndKeys:
                               textFont, NSFontAttributeName,      // Font attribute
                               textColor, NSForegroundColorAttributeName,  // Text color attribute
                               nil];  // End of key-value pairs
    
    // Calculate rendered text size using attributes
    CGSize textSize = [text sizeWithAttributes:dictionary];  // Measures string bounds
    
    // Calculate centered position
    CGPoint point;
    point.x = (rect.size.width/2) - (textSize.width/2);   // Horizontal center
    point.y = (rect.size.height/2) - (textSize.height/2) + 12;  // Vertical center + offset

    // Draw text at calculated position using attributes
    [text drawAtPoint:point withAttributes:dictionary];  // Renders to current context
}

-(bool)becomeFirstResponder
{
    // code
    return (YES);
}

-(void)touchesBegan:(UITouch *)touches withEvent:(UIEvent *)event
{
    // code
    
}

-(void)onSingleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // code
    text = @"SingleTap";
    [self setNeedsDisplay]; // Invalidate Rect
}

-(void)onDoubleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // code
    text = @"Double Tap";
    [self setNeedsDisplay]; // Invalidate Rect
}

-(void)onSwipe:(UISwipeGestureRecognizer *)gestureRecognizer
{
    // code
    [self release];
    exit(0);
}

-(void)onLongPress:(UILongPressGestureRecognizer *)gestureRecognizer
{
    // code
    text = @"Long Press";
    [self setNeedsDisplay]; // Invalidate Rect
}


-(void)dealloc
{
    // code
    [super dealloc];
}

@end
