#include "end_credits.h"

// Scene-specific lighting properties
GLfloat end_credits_light_position[] = {0.0f, 5.0f, 5.0f, 1.0f};
GLfloat end_credits_light_ambient[]  = {0.3f, 0.3f, 0.3f, 1.0f}; // Moderate ambient for credits
GLfloat end_credits_light_diffuse[]  = {0.7f, 0.7f, 0.7f, 1.0f}; // Bright diffuse light
GLfloat end_credits_light_specular[] = {0.5f, 0.5f, 0.5f, 1.0f}; // Moderate specular

// Scene-specific camera settings
float end_credits_cameraX = 0.0f;
float end_credits_cameraY = 0.0f;
float end_credits_cameraZ = 4.0f;
float end_credits_lookAtX = 0.0f;
float end_credits_lookAtY = 0.0f;
float end_credits_lookAtZ = 0.0f;
float end_credits_yaw = 0.0f;
float end_credits_pitch = 0.0f;

int initialize_end_credits(void)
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
    glLightfv(GL_LIGHT0, GL_POSITION, end_credits_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, end_credits_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, end_credits_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, end_credits_light_specular);
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Set scene-specific camera settings
    cameraX = end_credits_cameraX;
    cameraY = end_credits_cameraY;
    cameraZ = end_credits_cameraZ;
    lookAtX = end_credits_lookAtX;
    lookAtY = end_credits_lookAtY;
    lookAtZ = end_credits_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect

    return 0;
}

void start_end_credits(void)
{
    
}

void display_end_credits(void)
{
    // Store current global camera settings
    float temp_cameraX = cameraX;
    float temp_cameraY = cameraY;
    float temp_cameraZ = cameraZ;
    float temp_lookAtX = lookAtX;
    float temp_lookAtY = lookAtY;
    float temp_lookAtZ = lookAtZ;
    
    // Set scene-specific camera for rendering
    cameraX = end_credits_cameraX;
    cameraY = end_credits_cameraY;
    cameraZ = end_credits_cameraZ;
    lookAtX = end_credits_lookAtX;
    lookAtY = end_credits_lookAtY;
    lookAtZ = end_credits_lookAtZ;
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Use scene-specific camera settings
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f);

    // Draw scrolling credits text
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    
    
    
    glEnable(GL_DEPTH_TEST);
    //glEnable(GL_LIGHTING);
    
    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    
    // Render fade effect overlay
    renderFadeEffect();
}

void update_end_credits(void)
{
    // Update fade effect
    updateFadeEffect();
    
    // No fade out needed for end credits as it's the last scene
}

void uninitialize_end_credits(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}