// Header Files
// FreeGLUT library - for creating windows, handling input, and managing OpenGL contexts.
#define _USE_MATH_DEFINES

#include <GL/freeglut.h>
#include <stdio.h>
// For bool
#include <stdbool.h>
#include <math.h>


// global variable declarations
bool bFullscreen = false;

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
    glutInit(&argc, argv);
    // Set display mode to Double buffering for smooth rendering and RGBA color
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Yashraj Gaikwad");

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

    glMatrixMode(GL_PROJECTION);
	gluOrtho2D(-1.0, 1.0, -1.0, 1.0); // Set up a 2D orthographic projection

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
    
    // Set color to red 
    glColor3f(1.0f, 0.0f, 0.0f);

    // Circle drawing
    glBegin(GL_TRIANGLE_FAN);   // for coloring
    glVertex2f(0.0f, 0.0f);  // Center point

    for (int angle = 0; angle <= 360; angle += 5) {
        float theta = angle * (M_PI / 180.0);
        float x = 0.0f + 0.2f * sin(theta); 
        float y = 0.0f + 0.2f * cos(theta);
        glVertex2f(x, y);
    }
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
        if(bFullscreen == false)
        {
            bFullscreen = true;
            glutFullScreen();
        }

        // Leave Fullscreen
        else
        {
            glutLeaveFullScreen();
            bFullscreen = false;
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

