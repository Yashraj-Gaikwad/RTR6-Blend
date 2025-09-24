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
    "Music",
    "Chandoba Chandoba Bhaglas Ka",
    "Singer - Asha Bhosle",
    "Lyrics - Ga. Di. Madgulkar (G.D. Madgulkar)",
    "Music - Bhaskar Chandavarkar",
    "",
    "Special Thanks",
    "Dr. Rama Gokhale Madam",
    "Pradnya Gokhale Madam",
    "",
    "Ignited By",
    "Dr. Vijay D. Gokhale",
    "",
    "Thank You"
};

const int credits_count = sizeof(credits_text) / sizeof(credits_text[0]);
float credits_scroll_y = -50.0f;  // Start below screen
float credits_scroll_speed = 0.002f;  // Slower speed
bool credits_finished = false;  // Track if credits have finished scrolling
bool credits_started = false;  // Track if credits have been started

// Font display list base
GLuint fontBase = 0;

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
    //initFadeEffect();
    //startFadeIn(0.02f); // Start with fade in effect

    // Create font display lists for text rendering
    HDC hDC = wglGetCurrentDC();
    if (hDC) {
        fontBase = glGenLists(96);
        HFONT hFont = CreateFont(
            28,                        // Height (slightly larger for bold)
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

    return 0;
}

void start_end_credits(void)
{
    // Reset credits to start position
    credits_scroll_y = -50.0f;
    credits_finished = false;
    credits_started = true;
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
    //renderFadeEffect();
}

void update_end_credits(void)
{
    // Update fade effect
    //updateFadeEffect();
    
    // Update credits scrolling only if started and not finished
    if (credits_started && !credits_finished) {
        credits_scroll_y += credits_scroll_speed;
        
        // Stop scrolling when all credits have scrolled off screen
        if (credits_scroll_y > credits_count * 0.8f + 15.0f) {
            credits_finished = true;
        }
    }
    
    // No fade out needed for end credits as it's the last scene
}

void uninitialize_end_credits(void)
{
    // Clean up font display lists
    if (fontBase > 0) {
        glDeleteLists(fontBase, 96);
        fontBase = 0;
    }
    
    // Reset credits state
    credits_scroll_y = -50.0f;
    credits_finished = false;
    credits_started = false;
    
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}