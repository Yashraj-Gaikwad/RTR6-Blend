/*
     6. Chandoba Disappears (Gadap Jhala)
- Description: The moon suddenly vanishes from the sky.
- Elements:  
  - The moon fades out or quickly moves off-screen.
  - The stars remain, perhaps with a subtle change in lighting.
- Purpose: Visualizes the lyric “Disata disata gadap jhala” (Suddenly vanished from sight).

7. Chandoba Returns
- Description: The moon reappears, completing the cycle.
- Elements:  
  - The moon re-enters the scene, possibly from the opposite side.
  - Maybe a happy, glowing effect as it returns.
- Purpose: Represents the moon coming back as in the song’s hopeful ending.


*/


//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"

#define _USE_MATH_DEFINES

#include <math.h> // ensure included for sinf, cosf and M_PI

// Scene-specific lighting properties
GLfloat scene10_light_position[] = {0.0f, 10.0f, 0.0f, 1.0f};
GLfloat scene10_light_ambient[]  = {0.1f, 0.1f, 0.2f, 1.0f}; // Dark blue ambient for night sky
GLfloat scene10_light_diffuse[]  = {0.3f, 0.3f, 0.5f, 1.0f};
GLfloat scene10_light_specular[] = {0.5f, 0.5f, 0.7f, 1.0f};

// Scene-specific camera settings
float scene10_cameraX = 0.0f;
float scene10_cameraY = 0.0f;
float scene10_cameraZ = 5.0f;
float scene10_lookAtX = 0.0f;
float scene10_lookAtY = 0.0f;
float scene10_lookAtZ = 0.0f;
float scene10_yaw = 0.0f;
float scene10_pitch = 0.0f;

// Animation variables
static float moonAlpha = 1.0f;  // For fading the moon in/out
static float moonX = 0.0f;      // For moving the moon
static bool moonVisible = true;
static float animationTime = 0.0f;

int initialize_scene_10(void)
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
    glLightfv(GL_LIGHT0, GL_POSITION, scene10_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene10_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene10_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene10_light_specular);
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Set scene-specific camera settings
    cameraX = scene10_cameraX;
    cameraY = scene10_cameraY;
    cameraZ = scene10_cameraZ;
    lookAtX = scene10_lookAtX;
    lookAtY = scene10_lookAtY;
    lookAtZ = scene10_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect
    
    // Reset animation variables
    moonAlpha = 1.0f;
    moonX = 0.0f;
    moonVisible = true;
    animationTime = 0.0f;

    return (0);
}

void display_scene_10(void)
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
    cameraX = scene10_cameraX;
    cameraY = scene10_cameraY;
    cameraZ = scene10_cameraZ;
    lookAtX = scene10_lookAtX;
    lookAtY = scene10_lookAtY;
    lookAtZ = scene10_lookAtZ;
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Use scene-specific camera settings
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f);

    // Draw night sky background
    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
        glColor3f(0.02f, 0.02f, 0.15f); // dark blue
        glVertex3f(-10, -10, -5);
        glVertex3f( 10, -10, -5);
        glColor3f(0.0f, 0.0f, 0.0f); // fade to black top
        glVertex3f( 10, 10, -5);
        glVertex3f(-10, 10, -5);
    glEnd();
    
    // Draw stars
    glPointSize(2.0f);
    glBegin(GL_POINTS);
        glColor3f(1, 1, 1);
        for(int i=0; i<50; i++) {
            // Use consistent star positions
            float x = sin(i * 0.573f) * 8.0f;
            float y = cos(i * 0.921f) * 8.0f;
            glVertex3f(x, y, -4.9f);
        }
    glEnd();
    
    // Draw moon if visible
    if (moonVisible && moonAlpha > 0.01f) {
        glEnable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // Set moon color with alpha
        GLfloat moonColor[] = {1.0f, 1.0f, 0.8f, moonAlpha};
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, moonColor);
        
        glPushMatrix();
            glTranslatef(moonX, 1.0f, -3.0f);
            gluSphere(quadric, 0.5f, 32, 32);
        glPopMatrix();
        
        glDisable(GL_BLEND);
    }
    
    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    
    // Render fade effect overlay
    //renderFadeEffect();

    glPopAttrib();

}

void update_scene_10(void)
{
    // Update animation time
    animationTime += 0.01f;
    
    // First phase: Moon disappears (0-3 seconds)
    if (animationTime < 3.0f) {
        moonAlpha = 1.0f - (animationTime / 3.0f);
        moonX = 0.0f;
        
        // When fully transparent, set invisible
        if (moonAlpha <= 0.0f) {
            moonVisible = false;
            moonAlpha = 0.0f;
        }
    }
    // Second phase: Wait a bit (3-5 seconds)
    else if (animationTime < 5.0f) {
        moonVisible = false;
        moonAlpha = 0.0f;
    }
    // Third phase: Moon reappears from other side (5-8 seconds)
    else if (animationTime < 8.0f) {
        float t = (animationTime - 5.0f) / 3.0f;
        moonVisible = true;
        moonAlpha = t;
        moonX = -5.0f + t * 5.0f; // Move from left to center
    }
    // Final phase: Moon stays visible
    else {
        moonVisible = true;
        moonAlpha = 1.0f;
        moonX = 0.0f;
    }
    
    // Loop animation after 10 seconds
    if (animationTime > 10.0f) {
        animationTime = 0.0f;
    }
    
    // Update fade effect
    //updateFadeEffect();
    
    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_END_CREDITS - 1.0f && !isFadingOut) {
        //startFadeOut(0.02f);
    }
}

void uninitialize_scene_10(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}