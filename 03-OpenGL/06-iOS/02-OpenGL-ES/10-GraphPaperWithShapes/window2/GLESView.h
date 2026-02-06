//
//  MyView.h
//  window2
//
//  Created by Yashraj Gaikwad on 22/12/25.
//

#import <UIKit/UIKit.h>

@interface GLESView : UIView <UIGestureRecognizerDelegate>

// public
-(void) startDisplayLink;
-(void) stopDisplayLink;

@end
