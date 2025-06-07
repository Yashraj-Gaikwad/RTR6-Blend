// Header Files
// FreeGLUT library - for creating windows, handling input, and managing OpenGL contexts.
#include <GL/freeglut.h>
#include <stdio.h>

// Xlib Header Files
#include <X11/Xlib.h>  // Xlib APIs
#include <X11/Xutil.h> //

// global variable declarations
BOOL bFullscreen = FALSE;

// Entry Point Function
int main(int argc, char *argv[])
{
    // Local Function Declarations
    int initialize(void);
    void resize(int, int);
    void display(void);
    void keyboard(unsigned char, int, int);
    void mouse(int, int, int, int);
    void uninitialize(void);

    
    // code
    // Initialize GLUT
    glutInit(&argc, argv); // = wndclassex, registerclassEx, winmain, create window
    // Set display mode to Double buffering for smooth rendering and RGBA color
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);   // winmain, create window, pfd, getdc, choosepixel, setpixel, wglcreatecontext, wglmakecurrent
    glutInitWindowSize(800, 600);       // create window, move window, setwindowpos
    glutInitWindowPosition(100, 100);   // create window
    glutCreateWindow("Yashraj Gaikwad");    // create window

    // Set OpenGL state
    initialize();
    // Callback function for window resize
    glutReshapeFunc(resize);
    // Callback function to render graphics
    glutDisplayFunc(display);
    // Callback function for keyboard input
    glutKeyboardFunc(keyboard);
    // Callback funtion for mouse input
    glutMouseFunc(mouse);
    // Function called when window is closed
    glutCloseFunc(uninitialize);
    
    // Wait and handle events
    glutMainLoop();

    return(0);

}


int initialize(void)
{
    // code
    // (r,g,b,a)
    // set black color with full opacity
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);


    return(0);
}

void resize(int width, int height)
{
    // code
    // set viewport for new window dimensions
    glViewport(0, 0, width, height);

}

void display(void)
{
    // code
    // Clear color buffer
    glClear(GL_COLOR_BUFFER_BIT);
    // Draw Triangles
    glBegin(GL_TRIANGLES);

        // Set color to red 
        glColor3f(1.0f, 0.0f, 0.0f);
        // Top vertex
        glVertex3f(0.0f, 1.0f, 0.0f);

        // Set color to green
        glColor3f(0.0f, 1.0f, 0.0f);
        // bottom right vertex
        glVertex3f(1.0f, -1.0f, 0.0f);

        // Set color to blue
        glColor3f(0.0f, 0.0f, 1.0f);
        // Bottom left vertex
        glVertex3f(-1.0f, -1.0f, 0.0f);

    // End drawing
    glEnd();

    // Swap front and back buffers for smooth rendering
    glutSwapBuffers();
}

// Handle keyboard events   
void keyboard(unsigned char key, int x, int y)
{
    // code
    switch (key)
    {
    // Esc key
    case 27:
        // Exit main loop
        glutLeaveMainLoop();
        
        break;
    
    // Press f to toggle fullscreen
    case 'F':
    case 'f':

        // Enter fullscreen
        if(bFullscreen == FALSE)
        {
            bFullscreen = TRUE;
            glutFullScreen();
        }

        // Leave Fullscreen
        else
        {
            glutLeaveFullScreen();
            bFullscreen = FALSE;
        }
        

        break;

    default:
        break;
    }
}

// Handle mouse events
void mouse(int button, int state, int x, int y)
{
    // code
    switch (button)
    {
    // Exit on left mouse button
    case GLUT_LEFT_BUTTON:
        glutLeaveMainLoop();
        break;
    
    default:
        break;
    }
}

void uninitialize(void)
{
    // code



}

