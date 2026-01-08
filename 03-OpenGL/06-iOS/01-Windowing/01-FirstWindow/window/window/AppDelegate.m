//
//  AppDelegate.m
//  window
//
//  Created by Yashraj Gaikwad on 21/12/25.
//

#import "AppDelegate.h"
#import "ViewController.h"
#import "MyView.h"

@implementation AppDelegate
{
    UIWindow *window;
    ViewController *viewController;
    MyView *view;
}

// WM_CREATE
-(BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions
{
    // code
    CGRect screenRect = [[UIScreen mainScreen]bounds];
    
    window = [[UIWindow alloc]initWithFrame:screenRect];
    
    viewController = [[ViewController alloc]init];
    
    [window setRootViewController:viewController];
    
    view = [[MyView alloc]initWithFrame:screenRect];
    
    [viewController setView:view];
    
    [view release];
    
    [window makeKeyAndVisible];
    
    return YES;
}

-(void)applicationWillResignActive:(UIApplication *)application
{
    // code
}

-(void)applicationDidEnterBackground:(UIApplication *)application
{
    // code
    
}

-(void)applicationWillEnterForeground:(UIApplication *)application
{
    // code
}

-(void)applicationDidBecomeActive:(UIApplication *)application
{
    // code
}

-(void)applicationWillTerminate:(UIApplication *)application
{
    // code
    
}

-(void)dealloc
{
    // code
    [view release];
    
    [viewController release];
    [window release];
    
    [super dealloc];
}

@end
