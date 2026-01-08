//
//  ViewController.m
//  window2
//
//  Created by Yashraj Gaikwad on 21/12/25.
//

#import "ViewController.h"

#import "MyView.h"

@implementation ViewController
{
    MyView *view;
}

-(void)loadView
{
    // code
    // dont call super load view in custom view
    view = [[MyView alloc]initWithFrame:CGRectZero];
    
    [self setView:view];
}

-(void)viewDidLoad
{
    // code
    
    [super viewDidLoad];
    // Do any additional setup after loading the view.
}

-(void)didReceiveMemoryWarning
{
    // code
    [super didReceiveMemoryWarning];
}

-(void)dealloc
{
    // code
    [view release];
    
    [super dealloc];
}


@end
