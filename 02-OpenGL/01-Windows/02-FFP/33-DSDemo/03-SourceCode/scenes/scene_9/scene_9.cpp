/*
     5. Chandoba’s Feast
- Description: A table with food (roti, ghee, etc.) and the moon looking at it.
- Elements:  
  - Simple table (rectangle) with round disks for plates and food.
  - The moon hovers above, looking eager.
- Purpose: Matches the lyric about eating roti and ghee.


*/


//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"

#define _USE_MATH_DEFINES

#include <math.h> // ensure included for sinf, cosf and M_PI


#include <GL/gl.h>
#include <GL/glu.h>

// Scene-specific lighting properties
GLfloat scene9_light_position[] = {0.0f, 5.0f, 2.0f, 1.0f};
GLfloat scene9_light_ambient[]  = {0.3f, 0.3f, 0.3f, 1.0f}; // Brighter ambient for food scene
GLfloat scene9_light_diffuse[]  = {0.8f, 0.8f, 0.7f, 1.0f}; // Warm diffuse light for food
GLfloat scene9_light_specular[] = {0.6f, 0.6f, 0.5f, 1.0f}; // Subtle specular

// Scene-specific camera settings
float scene9_cameraX = 0.0f;
float scene9_cameraY = 3.0f;
float scene9_cameraZ = 5.0f;
float scene9_lookAtX = 0.0f;
float scene9_lookAtY = 0.5f;
float scene9_lookAtZ = 0.0f;
float scene9_yaw = 0.0f;
float scene9_pitch = -20.0f; // Looking down at the table

// Assuming a global quadric created somewhere as:
// GLUquadricObj* quadric = gluNewQuadric();

extern GLUquadricObj* quadric;

int initialize_scene_9(void)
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
    glLightfv(GL_LIGHT0, GL_POSITION, scene9_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene9_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene9_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene9_light_specular);
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Set scene-specific camera settings
    cameraX = scene9_cameraX;
    cameraY = scene9_cameraY;
    cameraZ = scene9_cameraZ;
    lookAtX = scene9_lookAtX;
    lookAtY = scene9_lookAtY;
    lookAtZ = scene9_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect

    return (0);
}

void display_scene_9(void)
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
    cameraX = scene9_cameraX;
    cameraY = scene9_cameraY;
    cameraZ = scene9_cameraZ;
    lookAtX = scene9_lookAtX;
    lookAtY = scene9_lookAtY;
    lookAtZ = scene9_lookAtZ;
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Use scene-specific camera settings
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f);

    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    
    // Render fade effect overlay
    renderFadeEffect();

    glPopAttrib();
}

void update_scene_9(void)
{
    // Update fade effect
    updateFadeEffect();
    
    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_SCENE_TEN - 1.0f && !isFadingOut) {
        startFadeOut(0.02f);
    }
}

void uninitialize_scene_9(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}