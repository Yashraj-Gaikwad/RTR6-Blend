/*
1. Night Sky Introduction
- Description: A dark blue night sky with twinkling stars.
- Elements:  
  - Background gradient or solid dark blue.  
  - Randomly placed small white/yellow points as stars.
- Purpose: Sets the peaceful, dreamy mood.

*/

// Room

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

// Array to hold star positions and brightness (x, y, brightness)
typedef struct {
    float x, y;
    float brightness;
} Star;

Star stars[NUM_STARS];

// Call once during initialization to setup stars
void initStars() {
    srand((unsigned int)time(NULL));
    for (int i = 0; i < NUM_STARS; i++) {
        // Random position in normalized device coordinates (-1 to 1)
        stars[i].x = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        stars[i].y = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        // Brightness value between 0.5 and 1.0 for subtle variation
        stars[i].brightness = 0.5f + ((float)rand() / RAND_MAX) * 0.5f;
    }
}

// Render the night sky background and stars
void drawNightSky() {
    // Disable lighting for background and stars
    glDisable(GL_LIGHTING);

    // Draw background as a full screen dark blue quad
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glBegin(GL_QUADS);
        // Dark blue color for night sky
        glColor3f(0.0f, 0.0f, 0.1f);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f(1.0f, -1.0f);
        glVertex2f(1.0f, 1.0f);
        glVertex2f(-1.0f, 1.0f);
    glEnd();

    // Draw stars as small points
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < NUM_STARS; i++) {
        float brightness = stars[i].brightness;
        // White to pale yellow color depending on brightness
        glColor3f(brightness, brightness, brightness * 0.8f);
        glVertex2f(stars[i].x, stars[i].y);
    }
    glEnd();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    // Re-enable lighting if used elsewhere
    glEnable(GL_LIGHTING);
}


// Forward declarations of star functions
void initStars(void);
void drawNightSky(void);

// Initialization of the scene 5: call initStars once
int initialize_scene_5(void)
{
    initStars();  // initialize star positions and brightness
    return 0;
}

// Render the night sky background with stars
void display_scene_5(void)
{
    drawNightSky();
}

// Update the scene; for twinkling stars, you can animate brightness here if desired
void update_scene_5(void)
{
    
    
    for (int i = 0; i < NUM_STARS; i++) {
        // Randomly vary brightness slightly between 0.5 and 1.0
        stars[i].brightness += ((float)rand() / RAND_MAX - 0.5f) * 0.05f;
        if (stars[i].brightness > 1.0f) stars[i].brightness = 1.0f;
        if (stars[i].brightness < 0.5f) stars[i].brightness = 0.5f;
    }
    
}

// Cleanup resources if required (nothing here for stars)
void uninitialize_scene_5(void)
{
    // No dynamic resources allocated for stars, nothing to clean up here
}
