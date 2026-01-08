//
//  ViewController.m
//  window2
//
//  Created by Yashraj Gaikwad on 21/12/25.
//

#import "ViewController.h"

#import "GLESView.h"

@implementation ViewController
{
    GLESView *view;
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
