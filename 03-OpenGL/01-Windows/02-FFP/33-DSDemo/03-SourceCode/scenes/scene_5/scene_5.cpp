/*
Starfield
*/

//

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"

#define _USE_MATH_DEFINES

#include <math.h> // ensure included for sinf, cosf and M_PI

#include <time.h>       // For seeding rand()

// --- Constants ---
#define NUM_STARS 1000        // Total number of stars in the starfield
#define STARFIELD_SIZE 1000.0f // Defines the cubic volume (e.g., -500 to 500 on each axis) for stars

// --- Global Variables ---
// Scene-specific lighting properties
GLfloat scene5_light_position[] = {0.0f, 10.0f, 0.0f, 1.0f};
GLfloat scene5_light_ambient[]  = {0.1f, 0.1f, 0.2f, 1.0f}; // Dark blue ambient for night sky
GLfloat scene5_light_diffuse[]  = {0.3f, 0.3f, 0.5f, 1.0f};
GLfloat scene5_light_specular[] = {0.5f, 0.5f, 0.7f, 1.0f};

// Scene-specific camera settings
float scene5_cameraX = 0.0f;
float scene5_cameraY = 0.0f;
float scene5_cameraZ = 0.0f;
float scene5_lookAtX = 0.0f;
float scene5_lookAtY = 0.0f;
float scene5_lookAtZ = -1.0f;
float scene5_yaw = 0.0f;
float scene5_pitch = 0.0f;

// Structure to hold the 3D coordinates of a single star
typedef struct {
    float x, y, z;
} Star;

// Array to store all the stars
Star stars[NUM_STARS];

// Legacy camera variables - will be replaced with scene-specific approach
float cameraX_5 = 0.0f;
float cameraY_5 = 0.0f;
float cameraZ_5 = 0.0f; 
float yaw_5 = 0.0f;   
float pitch_5 = 0.0f;

void generateStars();  // Generates random positions for all stars

// Credits text array
const char* credits_text[] = {
    "Chandoba Chandoba Bhaglas Ka",
    "",
    "Developed by",
    "Yashraj Gaikwad",
    "",
    "Group Leader",
    "Siddhant Kshirsagar",
    "",
    "Technologies used",
    "Operating System - Windows 11",
    "Programming Language - C, C++",
    "Audio Editing - Audacity",
    "Recording - OBS Studio",
    "Data Structure - Linked List",
    "Graphics - OpenGL FFP",
    "Windowing - Win32",
    "Editor - Visual Studio",
    "Audio - Play Sound",
    "Reference - RTR Assignments",
    "",
    "Effects Used",
    "Terrain Generation Using Perlin Noise",
    "Rain",
    "Fog",
    "Grass Rendering",
    "Fractal Tree",
    "Ocean Rendering Using Sine Waves",
    "SkyBox Rendering",
    "Font Rendering",
    "Cloth Simulation",
    "Spotlight",
    "Bezier Camera Rotation",
    "God Rays",
    "Starfield",
    "",
    "Music",
    "Chandoba Chandoba Bhaglas Ka",
    "Singer - Asha Bhosle",
    "Lyrics - Ga. Di. Madgulkar (G.D. Madgulkar)",
    "Music - Bhaskar Chandavarkar",
    "",
    "Special Thanks",
    "Dr. Rama Gokhale Madam",
    "Pradnya Gokhale Madam",
    "Radhika Shukla Madam",
    "Yogeshwar Shukla Sir",    
    "",
    "Ignited By",
    "Dr. Vijay D. Gokhale",
    "",
    "Thank You"
};

const int credits_count = sizeof(credits_text) / sizeof(credits_text[0]);
float credits_scroll_y = -50.0f;  // Start below screen
float credits_scroll_speed = 0.003f;  // Slower speed
bool credits_finished = false;  // Track if credits have finished scrolling
bool credits_started = false;  // Track if credits have been started

// Font display list base
GLuint fontBase = 0;

// Initialization of the scene 5: call initStars once
int initialize_scene_5(void)
{
    // Reset all OpenGL state that might be affected by other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    glDisable(GL_LIGHT4);
    glDisable(GL_LIGHT5);
    glDisable(GL_LIGHT6);
    glDisable(GL_LIGHT7);
    
    // Setup lighting for this scene
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);  // Main light for this scene
    
    // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene5_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene5_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene5_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene5_light_specular);
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Set scene-specific camera settings
    cameraX = scene5_cameraX;
    cameraY = scene5_cameraY;
    cameraZ = scene5_cameraZ;
    lookAtX = scene5_lookAtX;
    lookAtY = scene5_lookAtY;
    lookAtZ = scene5_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect
    
    generateStars();  // Generate the star positions

    // Create font display lists for text rendering
    HDC hDC = wglGetCurrentDC();
    if (hDC) {
        fontBase = glGenLists(96);
        HFONT hFont = CreateFont(
            35,                        // Height (slightly larger for bold)
            0,                         // Width
            0,                         // Escapement
            0,                         // Orientation
            FW_BOLD,                   // Weight (changed to bold)
            FALSE,                     // Italic
            FALSE,                     // Underline
            FALSE,                     // StrikeOut
            ANSI_CHARSET,              // CharSet
            OUT_TT_PRECIS,             // OutPrecision
            CLIP_DEFAULT_PRECIS,       // ClipPrecision
            ANTIALIASED_QUALITY,       // Quality
            FF_ROMAN | DEFAULT_PITCH,  // PitchAndFamily (changed to Roman family)
            L"Times New Roman"         // FaceName (changed to Times New Roman)
        );
        
        if (hFont) {
            HFONT hOldFont = (HFONT)SelectObject(hDC, hFont);
            wglUseFontBitmaps(hDC, 32, 96, fontBase);
            SelectObject(hDC, hOldFont);
            DeleteObject(hFont);
        }
    }

    // Reset credits to start position
    credits_scroll_y = -50.0f;
    credits_finished = false;
    credits_started = true;

    return 0;
}

void resize_scene_5(int width, int height)
{
    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }

    // Set the viewport
    // viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    
    // Set Matrix Projection Mode
    glMatrixMode(GL_PROJECTION);
    
    // Set to Identity Matrix
    glLoadIdentity();
    
    // Do prespective Projection
    // Projection transformation
    gluPerspective(75.0f,   // FOV-Y = field of view
                    (GLfloat)width/ (GLfloat)height,    // aspect ration
                    0.1f,   // near
                    STARFIELD_SIZE * 2.0f // Far clipping plane (ensures all stars are visible)
    );  // far
    
}

// Render the night sky background with stars
void display_scene_5(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    // Store current global camera settings
    float temp_cameraX = cameraX;
    float temp_cameraY = cameraY;
    float temp_cameraZ = cameraZ;
    float temp_lookAtX = lookAtX;
    float temp_lookAtY = lookAtY;
    float temp_lookAtZ = lookAtZ;
    
    // Set scene-specific camera for rendering
    cameraX = scene5_cameraX;
    cameraY = scene5_cameraY;
    cameraZ = scene5_cameraZ;
    lookAtX = scene5_lookAtX;
    lookAtY = scene5_lookAtY;
    lookAtZ = scene5_lookAtZ;
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Use scene-specific camera settings
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f);

    // For stars, we typically want to disable lighting
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    // draw stars here

    // Set the size for points (our stars). A larger value makes stars more visible.
    glPointSize(1.5f); // Adjust this value to make stars bigger or smaller
    
    glLineWidth(2.0f); // Set line width for constellations

    glRotatef(pitch_5, 1.0f, 0.0f, 0.0f);
    glRotatef(yaw_5, 0.0f, 1.0f, 0.0f);
    glTranslatef(-cameraX_5, -cameraY_5, -cameraZ_5);

    // --- Draw all stars ---
    // Save current point size
    glPushAttrib(GL_POINT_BIT);
    glPointSize(2.5f); // Default star size
    glBegin(GL_POINTS);
    glColor3f(1.0f, 1.0f, 1.0f); // White color for default stars
    for (int i = 0; i < NUM_STARS; i++) {
        glVertex3f(stars[i].x, stars[i].y, stars[i].z);
    }
    glEnd();
    
    // Set up orthographic projection for 2D text
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(-10.0, 10.0, -10.0, 10.0, -1.0, 1.0);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Set text color to white
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Draw each line of credits
    for (int i = 0; i < credits_count; i++) {
        float y_pos = credits_scroll_y + (credits_count - i - 1) * 0.8f;
        
        // Only draw if text is visible on screen
        if (y_pos > -11.0f && y_pos < 11.0f) {
            const char* text = credits_text[i];
            if (fontBase > 0 && strlen(text) > 0) {
                // Calculate text width for centering (approximate)
                float text_width = strlen(text) * 0.15f; // Approximate character width
                float x_pos = -text_width / 2.0f; // Center horizontally
                
                glRasterPos2f(x_pos, y_pos);
                
                glPushAttrib(GL_LIST_BIT);
                glListBase(fontBase - 32);
                glCallLists(strlen(text), GL_UNSIGNED_BYTE, text);
                glPopAttrib();
            }
        }
    }
    
    // Restore matrices
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    glPopAttrib(); // Restore previous point size
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    
    // Render fade effect overlay
    renderFadeEffect();

    glPopAttrib();
}

/**
 * @brief Generates random 3D positions for all stars within the defined STARFIELD_SIZE.
 */
void generateStars() {
    // Seed the random number generator using the current time.
    // This ensures a different set of stars each time the program runs.
    srand(time(NULL));

    for (int i = 0; i < NUM_STARS; i++) {
        // Generate random X, Y, Z coordinates for each star.
        // (rand() / (float)RAND_MAX) gives a float between 0.0 and 1.0.
        // Multiplying by STARFIELD_SIZE and subtracting half centers the starfield around the origin.
        stars[i].x = (float)rand() / RAND_MAX * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
        stars[i].y = (float)rand() / RAND_MAX * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
        stars[i].z = (float)rand() / RAND_MAX * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
    }
}


// Update the scene; for twinkling stars, you can animate brightness here if desired
void update_scene_5(void)
{
    // Move the camera forward along the Z-axis.
    // This creates the illusion of flying through the starfield.
    cameraZ_5 += 0.05f; // Adjust this value to change speed

    // If the camera moves too far forward (past the positive boundary of the starfield),
    // reset its Z position to the negative boundary. This creates an infinite looping effect.
    if (cameraZ_5 > STARFIELD_SIZE / 2.0f) {
        //cameraZ = -STARFIELD_SIZE / 2.0f;
    }
    
    // Update credits scrolling only if started and not finished
    if (credits_started && !credits_finished) {
        credits_scroll_y += credits_scroll_speed;
        
        // Stop scrolling when all credits have scrolled off screen
        if (credits_scroll_y > credits_count * 0.8f + 15.0f) {
            credits_finished = true;
        }
    }

    // Update fade effect
    updateFadeEffect();
    
    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_SCENE_SIX - 1.0f && !isFadingOut) {
        startFadeOut(0.02f);
    }
}

// Cleanup resources if required (nothing here for stars)
void uninitialize_scene_5(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Clean up font display lists
    if (fontBase > 0) {
        glDeleteLists(fontBase, 96);
        fontBase = 0;
    }
    
    // Reset credits state
    credits_scroll_y = -50.0f;
    credits_finished = false;
    credits_started = false;
    

    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}
