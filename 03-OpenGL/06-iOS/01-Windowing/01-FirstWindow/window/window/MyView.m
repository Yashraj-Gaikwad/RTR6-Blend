//
//  MyView.m
//  window
//
//  Created by Yashraj Gaikwad on 21/12/25.
//

#import "MyView.h"

@implementation MyView

-(id)initWithFrame:(CGRect)frame
{
    // code
    self = [super initWithFrame:frame];
    
    if(self)
    {
        [self setBackgroundColor:[UIColor redColor]];
    }
    
    return self;
}

-(void)dealloc
{
    // code
    [super dealloc];
}

@end
