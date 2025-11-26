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
    float brightness;     // Current brightness (0.0 - 1.0)
    float phaseOffset;    // Random phase offset for sine wave
    float twinkleSpeed;   // How fast this star twinkles
    float baseBrightness; // Base brightness level
    float r, g, b;        // Star color (realistic stellar colors)
    float size;           // Star point size (based on distance for depth)
    float baseSize;       // Base size before distance calculation
} Star;

// Array to store all the stars
Star stars[NUM_STARS];

// Star twinkling animation time
float starTwinkleTime = 0.0f;

// Shooting star system
#define NUM_SHOOTING_STARS 5  // More shooting stars for entire sky coverage
typedef struct {
    float x, y, z;           // Current position
    float vx, vy, vz;        // Velocity vector
    float lifetime;          // How long it's been alive
    float maxLifetime;       // When to respawn
    bool active;             // Is this shooting star visible
    float brightness;        // Brightness/alpha value
    float trailLength;       // Length of the trail
} ShootingStar;

ShootingStar shootingStars[NUM_SHOOTING_STARS];

// Nebula cloud system
#define NUM_NEBULA_CLOUDS 5      // Number of large nebula cloud layers
#define NEBULA_PARTICLES 1000     // Particles per cloud layer
typedef struct {
    float x, y, z;               // Position
    float size;                  // Particle size
    float alpha;                 // Transparency
    float colorIndex;            // Which color palette to use (0-1)
    float noiseOffset;           // Perlin noise offset for variation
} NebulaParticle;

typedef struct {
    NebulaParticle particles[NEBULA_PARTICLES];
    float centerX, centerY, centerZ;  // Cloud center position
    float radius;                      // Cloud spread radius
    float scrollSpeed;                 // Parallax scroll speed
    float colorHue;                    // Base color hue (0=purple, 0.5=blue, 1.0=pink)
    float density;                     // Overall cloud density
} NebulaCloud;

NebulaCloud nebulaClouds[NUM_NEBULA_CLOUDS];

// Legacy camera variables - will be replaced with scene-specific approach
float cameraX_5 = 0.0f;
float cameraY_5 = 0.0f;
float cameraZ_5 = 0.0f; 
float yaw_5 = 0.0f;   
float pitch_5 = 0.0f;

void generateStars();  // Generates random positions for all stars
void initShootingStars();
void updateShootingStars(float deltaTime);
void drawShootingStars();
void respawnShootingStar(int index);
void initNebulaClouds();
void updateNebulaClouds(float deltaTime);
void drawNebulaClouds();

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
    "SkyBox Rendering",
    "Rain & Fog",
    "Dynamic Lightning Bolts",
    "3D Font Rendering With Procedural Textures",
    "Batch Grass Rendering",
    "Smoke Rendering",
    "Fractal Tree",
    "Tree & Cloud Shadows",
    "Moon Rays & Reflection",
    "Bezier Camera Rotation",
    "Ocean Rendering Using Sine Waves",
    "Interactive Water Ripples",
    "Firefly Particle System",
    "Cloth Simulation",
    "Spotlight",
    "Solar System",
    "Starfield",
    "",
    "Music",
    "Chandoba Chandoba Bhaglas Ka",
    "Singer - Asha Bhosle",
    "Lyrics - Ga. Di. Madgulkar",
    "Music - Bhaskar Chandavarkar",
    "End Credits Music",
    "E.T. The Extra-Terrestrial",
    "Composer - John Williams",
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
float credits_scroll_y = -100.0f;  // Start well below screen for delayed start
float credits_scroll_speed = 0.005f;  // Slower speed
bool credits_finished = false;  // Track if credits have finished scrolling
bool credits_started = false;  // Track if credits have been started

// Font display list base
GLuint fontBase = 0;

// Texture for 3D font
#define CHECKBOARD_WIDTH 24
#define CHECKBOARD_HEIGHT 24
GLubyte scene5_checkerboard[CHECKBOARD_HEIGHT][CHECKBOARD_WIDTH][4];
GLuint scene5_texture_checkerboard = 0;

// Perlin noise variables
float scene5_animateTexture = 0.0f;
const int permutation[] = {
    151,160,137,91,90,15,
    131,13,201,95,96,53,194,233,7,225,
    140,36,103,30,69,142,8,99,37,240,21,10,
    23,190, 6,148,247,120,234,75,0,26,197,
    62,94,252,219,203,117,35,11,32,57,177,
    33,88,237,149,56,87,174,20,125,136,171,
    168, 68,175,74,165,71,134,139,48,27,166,
    77,146,158,231,83,111,229,122,60,211,133,
    230,220,105,92,41,55,46,245,40,244,102,
    143,54, 65,25,63,161,1,216,80,73,209,
    76,132,187,208,89,18,169,200,196,135,130,
    116,188,159,86,164,100,109,198,173,186,3,
    64,52,217,226,250,124,123,5,202,38,147,
    118,126,255,82,85,212,207,206,59,227,47,
    16,58,17,182,189,28,42,223,183,170,213,
    119,248,152, 2,44,154,163,70,221,153,101,
    155,167, 43,172,9,129,22,39,253, 19,98,
    108,110,79,113,224,232,178,185, 112,104,
    218,246,97,228,251,34,242,193,238,210,144,
    12,191,179,162,241,81,51,145,235,249,14,
    239,107,49,192,214,31,181,199,106,157,184,
    84,204,176,115,121,50,45,127, 4,150,254,
    138,236,205,93,222,114,67,29,24,72,243,
    141,128,195,78,66,215,61,156,180
};
int scene5_perlin[512];

// Function declarations
void scene5_initPerlin();
float scene5_fade(float t);
float scene5_lerp(float a, float b, float t);
float scene5_grad(int hash, float x, float y);
float scene5_fontPerlinNoise2D(float x, float y);
static inline GLubyte scene5_clampToByte(float v);
void scene5_makeSpacePerlinNoise(float time);
void scene5_UpdateTexture(float time);
void scene5_LoadFontTexture(void);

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
    initShootingStars(); // Initialize shooting stars
    initNebulaClouds(); // Initialize nebula clouds

    // Create 3D font display lists for text rendering
    HDC hDC = wglGetCurrentDC();
    if (hDC) {
        GLYPHMETRICSFLOAT gmf[256];
        fontBase = glGenLists(256);
        HFONT hFont = CreateFontW(
            -50,                       // Height (negative for better scaling)
            0,                         // Width
            0,                         // Escapement
            0,                         // Orientation
            FW_BOLD,                   // Weight (bold)
            FALSE,                     // Italic
            FALSE,                     // Underline
            FALSE,                     // StrikeOut
            ANSI_CHARSET,              // CharSet
            OUT_TT_PRECIS,             // OutPrecision
            CLIP_DEFAULT_PRECIS,       // ClipPrecision
            ANTIALIASED_QUALITY,       // Quality
            FF_ROMAN | DEFAULT_PITCH,  // PitchAndFamily
            L"Franklin Gothic Book"         // FaceName
        );
        
        if (hFont) {
            HFONT hOldFont = (HFONT)SelectObject(hDC, hFont);
            // Use wglUseFontOutlinesW for 3D polygon text
            wglUseFontOutlinesW(hDC, 0, 256, fontBase, 0.0f, 0.3f, WGL_FONT_POLYGONS, gmf);
            SelectObject(hDC, hOldFont);
            DeleteObject(hFont);
        }
    }

    // Load font texture
    scene5_LoadFontTexture();

    // Reset credits to start position
    credits_scroll_y = -100.0f;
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

    // --- Draw all stars with twinkling effect, colors, and size variation ---
    // Save current point size
    glPushAttrib(GL_POINT_BIT);
    
    // Draw stars with individual sizes for depth perception
    for (int i = 0; i < NUM_STARS; i++) {
        // Set individual star size based on distance
        glPointSize(stars[i].size);
        
        glBegin(GL_POINTS);
        // Apply brightness to star's base color (realistic stellar colors)
        float brightness = stars[i].brightness;
        glColor3f(
            stars[i].r * brightness,
            stars[i].g * brightness,
            stars[i].b * brightness
        );
        glVertex3f(stars[i].x, stars[i].y, stars[i].z);
        glEnd();
    }
    
    // Draw nebula clouds (between stars and shooting stars for depth)
    drawNebulaClouds();
    
    // Draw shooting stars with trails and glow
    drawShootingStars();
    
    // Render 3D text relative to camera (billboard style)
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity(); // Reset transformations to position text relative to camera
    
    // Disable fog for text so it's always visible
    glDisable(GL_FOG);
    
    // Ensure lighting is enabled for 3D text
    glEnable(GL_LIGHTING);
    //glEnable(GL_COLOR_MATERIAL);
    //glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Set text color to white
    //glColor3f(1.0f, 1.0f, 1.0f);
    
    // Set material properties for bright white appearance
    GLfloat text_ambient[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat text_diffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat text_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat text_shininess = 100.0f;
    GLfloat text_emission[] = {1.0f, 1.0f, 1.0f, 1.0f}; // Strong emission for visibility
    
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, text_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, text_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, text_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, text_shininess);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, text_emission);
    
    // Enable texturing for 3D text
    if (scene5_texture_checkerboard != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, scene5_texture_checkerboard);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        
        // Enable automatic texture coordinate generation
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        
        GLfloat sPlane[] = {0.1f, 0.0f, 0.0f, 0.0f};
        GLfloat tPlane[] = {0.0f, 0.1f, 0.0f, 0.0f};
        glTexGenfv(GL_S, GL_OBJECT_PLANE, sPlane);
        glTexGenfv(GL_T, GL_OBJECT_PLANE, tPlane);
    }
    
    // Draw each line of credits in 3D, positioned relative to camera
    for (int i = 0; i < credits_count; i++) {
        // Increased spacing from 0.8f to 1.5f for better readability
        // First string (i=0) appears first, scrolling from bottom to top
        float y_pos = credits_scroll_y + (credits_count - i - 1) * 1.5f;
        
        // Only draw if text is visible on screen
        if (y_pos > -11.0f && y_pos < 11.0f) {
            const char* text = credits_text[i];
            if (fontBase > 0 && strlen(text) > 0) {
                glPushMatrix();
                
                // Calculate text width for centering (approximate)
                float text_width = strlen(text) * 0.5f; // Approximate character width for 3D
                float x_pos = -text_width / 2.0f; // Center horizontally
                
                // Position text in front of camera at fixed distance
                // Z = -50.0f keeps it at constant distance from camera
                glTranslatef(x_pos, y_pos, -30.0f);
                
                // Scale text for larger, more visible size
                glScalef(1.1f, 1.1f, 1.1f);
                
                // Render 3D text
                glPushAttrib(GL_LIST_BIT);
                glListBase(fontBase);
                glCallLists(strlen(text), GL_UNSIGNED_BYTE, text);
                glPopAttrib();
                
                glPopMatrix();
            }
        }
    }
    
    // Disable texture and texture generation after rendering
    if (scene5_texture_checkerboard != 0) {
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    }
    
    // Reset emission
    GLfloat no_emission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, no_emission);
    
    // Restore matrix
    glPopMatrix();
    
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
        
        // Initialize twinkling properties
        stars[i].phaseOffset = ((float)rand() / RAND_MAX) * 2.0f * 3.14159f; // Random phase 0-2π
        stars[i].twinkleSpeed = 0.5f + ((float)rand() / RAND_MAX) * 2.0f; // Speed between 0.5-2.5
        stars[i].baseBrightness = 0.3f + ((float)rand() / RAND_MAX) * 0.7f; // Base brightness 0.3-1.0
        stars[i].brightness = stars[i].baseBrightness; // Start at base brightness
        
        // Initialize base size with variation
        stars[i].baseSize = 1.0f + ((float)rand() / RAND_MAX) * 2.0f; // Base size 1.0-3.0
        stars[i].size = stars[i].baseSize; // Will be updated based on distance
        
        // Assign realistic stellar colors based on temperature
        // Distribution: 60% white, 20% blue, 15% yellow, 5% red
        float colorType = (float)rand() / RAND_MAX;
        
        if (colorType < 0.20f) {
            // Blue stars (hot) - 20%
            stars[i].r = 0.7f + ((float)rand() / RAND_MAX) * 0.3f; // 0.7-1.0
            stars[i].g = 0.8f + ((float)rand() / RAND_MAX) * 0.2f; // 0.8-1.0
            stars[i].b = 1.0f; // Full blue
        } 
        else if (colorType < 0.80f) {
            // White stars (medium temperature) - 60%
            float whiteVariation = 0.9f + ((float)rand() / RAND_MAX) * 0.1f; // 0.9-1.0
            stars[i].r = whiteVariation;
            stars[i].g = whiteVariation;
            stars[i].b = whiteVariation;
        }
        else if (colorType < 0.95f) {
            // Yellow/Orange stars (warm) - 15%
            stars[i].r = 1.0f; // Full red
            stars[i].g = 0.85f + ((float)rand() / RAND_MAX) * 0.15f; // 0.85-1.0
            stars[i].b = 0.5f + ((float)rand() / RAND_MAX) * 0.3f; // 0.5-0.8
        }
        else {
            // Red stars (cool) - 5%
            stars[i].r = 1.0f; // Full red
            stars[i].g = 0.5f + ((float)rand() / RAND_MAX) * 0.2f; // 0.5-0.7
            stars[i].b = 0.4f + ((float)rand() / RAND_MAX) * 0.2f; // 0.4-0.6
        }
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
    
    // Update star twinkling animation
    starTwinkleTime += 0.016f; // Increment time for smooth animation
    
    for (int i = 0; i < NUM_STARS; i++) {
        // Calculate brightness using sine wave with random phase offset
        // Each star twinkles at its own speed and phase
        float sineWave = sinf(starTwinkleTime * stars[i].twinkleSpeed + stars[i].phaseOffset);
        
        // Map sine wave from [-1, 1] to a subtle brightness variation
        // Twinkle amount: 0.2 (20% variation around base brightness)
        float twinkleAmount = 0.2f;
        stars[i].brightness = stars[i].baseBrightness + (sineWave * twinkleAmount);
        
        // Clamp brightness to valid range [0.0, 1.0]
        if (stars[i].brightness < 0.0f) stars[i].brightness = 0.0f;
        if (stars[i].brightness > 1.0f) stars[i].brightness = 1.0f;
        
        // Calculate size based on distance from camera (depth perception)
        // Distance from camera to star
        float dx = stars[i].x - cameraX_5;
        float dy = stars[i].y - cameraY_5;
        float dz = stars[i].z - cameraZ_5;
        float distance = sqrtf(dx * dx + dy * dy + dz * dz);
        
        // Size calculation: closer stars = larger, farther stars = smaller
        // Scale factor based on distance (inverse relationship)
        float maxDistance = STARFIELD_SIZE * 1.5f; // Maximum expected distance
        float minDistance = 10.0f; // Minimum distance to prevent division issues
        
        if (distance < minDistance) distance = minDistance;
        
        // Size decreases with distance (inverse relationship)
        // Closer stars (small distance) -> larger size
        // Farther stars (large distance) -> smaller size
        float distanceFactor = 1.0f - (distance / maxDistance);
        if (distanceFactor < 0.1f) distanceFactor = 0.1f; // Minimum size factor
        
        stars[i].size = stars[i].baseSize * (0.4f + distanceFactor * 1.2f); // Subtle size range: 0.4x to 1.6x base size
        
        // Clamp size to reasonable range (smaller max to keep stars as points, not squares)
        if (stars[i].size < 0.5f) stars[i].size = 0.5f;
        if (stars[i].size > 2.8f) stars[i].size = 2.8f;
    }
    
    // Update credits scrolling only if started and not finished
    if (credits_started && !credits_finished) {
        credits_scroll_y += credits_scroll_speed;
        
        // Stop scrolling when all credits have scrolled off screen
        if (credits_scroll_y > credits_count * 1.5f + 15.0f) {
            credits_finished = true;
        }
    }

    // Update fade effect
    updateFadeEffect();
    
    // Update font texture animation
    scene5_UpdateTexture(scene5_animateTexture);
    scene5_animateTexture += 0.02f;
    
    // Update shooting stars
    updateShootingStars(0.016f);
    
    // Update nebula clouds (parallax scrolling)
    updateNebulaClouds(0.016f);
    
    // Fade out removed - only fade in at scene start
}

// Helper functions for Perlin noise texture generation
void scene5_initPerlin() {
    for (int i = 0; i < 256; i++)
        scene5_perlin[256 + i] = scene5_perlin[i] = permutation[i];
}

float scene5_fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

float scene5_lerp(float a, float b, float t) {
    return a + t * (b - a);
}

float scene5_grad(int hash, float x, float y) {
    int h = hash & 3;
    float u = h < 2 ? x : y;
    float v = h < 2 ? y : x;
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

float scene5_fontPerlinNoise2D(float x, float y) {
    int X = (int)floorf(x) & 255;
    int Y = (int)floorf(y) & 255;
    float xf = x - floorf(x);
    float yf = y - floorf(y);
    float u = scene5_fade(xf);
    float v = scene5_fade(yf);
    int aa = scene5_perlin[scene5_perlin[X] + Y];
    int ab = scene5_perlin[scene5_perlin[X] + Y + 1];
    int ba = scene5_perlin[scene5_perlin[X + 1] + Y];
    int bb = scene5_perlin[scene5_perlin[X + 1] + Y + 1];
    float x1 = scene5_lerp(scene5_grad(aa, xf, yf), scene5_grad(ba, xf - 1, yf), u);
    float x2 = scene5_lerp(scene5_grad(ab, xf, yf - 1), scene5_grad(bb, xf - 1, yf - 1), u);
    return scene5_lerp(x1, x2, v);
}

static inline GLubyte scene5_clampToByte(float v) {
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return (GLubyte)v;
}

void scene5_makeSpacePerlinNoise(float time) {
    int i, j;
    float scale = 10.5f;
    float speed = 0.3f;
    
    for (i = 0; i < CHECKBOARD_HEIGHT; i++) {
        for (j = 0; j < CHECKBOARD_WIDTH; j++) {
            float n1 = scene5_fontPerlinNoise2D(j * scale, i * scale + time * speed);
            float n2 = scene5_fontPerlinNoise2D(j * scale * 2.0f, i * scale * 2.0f + time * speed * 1.5f) * 0.5f;
            float n = n1 + n2;
            n = (n + 1.5f) / 3.0f;
            
            float centerX = (float)j / CHECKBOARD_WIDTH;
            float centerY = (float)i / CHECKBOARD_HEIGHT;
            float distFromCenter = sqrtf((centerX - 0.5f) * (centerX - 0.5f) + 
                                         (centerY - 0.5f) * (centerY - 0.5f));
            
            float intensity = powf(n, 0.8f) * (1.0f - distFromCenter * 0.2f);
            
            if (intensity > 1.0f) intensity = 1.0f;
            if (intensity < 0.0f) intensity = 0.0f;
            
            float r, g, b;
            auto smoothstep = [](float edge0, float edge1, float x) -> float {
                float t = (x - edge0) / (edge1 - edge0);
                if (t < 0.0f) t = 0.0f;
                if (t > 1.0f) t = 1.0f;
                return t * t * (3.0f - 2.0f * t);
            };
            
            if (intensity < 0.25f) {
                float t = smoothstep(0.0f, 0.25f, intensity);
                r = 0.0f + t * 0.1f;
                g = 0.0f + t * 0.15f;
                b = 0.05f + t * 0.2f;
            }
            else if (intensity < 0.5f) {
                float t = smoothstep(0.25f, 0.5f, intensity);
                r = 0.1f + t * 0.45f;
                g = 0.15f + t * 0.5f;
                b = 0.25f + t * 0.45f;
            }
            else if (intensity < 0.75f) {
                float t = smoothstep(0.5f, 0.75f, intensity);
                r = 0.55f + t * 0.25f;
                g = 0.65f + t * 0.2f;
                b = 0.7f + t * 0.15f;
            }
            else {
                float t = smoothstep(0.75f, 1.0f, intensity);
                r = 0.8f + t * 0.2f;
                g = 0.85f + t * 0.15f;
                b = 0.85f + t * 0.15f;
            }
            
            scene5_checkerboard[i][j][0] = scene5_clampToByte(r * 255.0f);
            scene5_checkerboard[i][j][1] = scene5_clampToByte(g * 255.0f);
            scene5_checkerboard[i][j][2] = scene5_clampToByte(b * 255.0f);
            scene5_checkerboard[i][j][3] = 255;
        }
    }
}

void scene5_UpdateTexture(float time) {
    scene5_makeSpacePerlinNoise(time);
    glBindTexture(GL_TEXTURE_2D, scene5_texture_checkerboard);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, CHECKBOARD_WIDTH, CHECKBOARD_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, scene5_checkerboard);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void scene5_LoadFontTexture(void) {
    scene5_initPerlin();
    
    glGenTextures(1, &scene5_texture_checkerboard);
    glBindTexture(GL_TEXTURE_2D, scene5_texture_checkerboard);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, CHECKBOARD_WIDTH, CHECKBOARD_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, scene5_checkerboard);
    glBindTexture(GL_TEXTURE_2D, 0);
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
        glDeleteLists(fontBase, 256);
        fontBase = 0;
    }
    
    // Clean up font texture
    if (scene5_texture_checkerboard) {
        glDeleteTextures(1, &scene5_texture_checkerboard);
        scene5_texture_checkerboard = 0;
    }
    
    // Reset credits state
    credits_scroll_y = -120.0f;
    credits_finished = false;
    credits_started = false;
    
    // Reset star twinkling time
    starTwinkleTime = 0.0f;

    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}

// --- Shooting Star System Implementation ---

void respawnShootingStar(int index) {
    // Start from random position in the ENTIRE starfield (all sky)
    shootingStars[index].x = ((float)rand() / RAND_MAX) * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
    shootingStars[index].y = ((float)rand() / RAND_MAX) * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f); // Entire sky
    shootingStars[index].z = ((float)rand() / RAND_MAX) * STARFIELD_SIZE - (STARFIELD_SIZE / 2.0f);
    
    // Random velocity vector (diagonal movement for meteor effect)
    float speed = 15.0f + ((float)rand() / RAND_MAX) * 10.0f; // Speed between 15-25
    float angleXZ = ((float)rand() / RAND_MAX) * 2.0f * 3.14159f; // Random horizontal direction
    
    shootingStars[index].vx = cosf(angleXZ) * speed;
    shootingStars[index].vy = -5.0f - ((float)rand() / RAND_MAX) * 5.0f; // Downward movement
    shootingStars[index].vz = sinf(angleXZ) * speed;
    
    shootingStars[index].lifetime = 0.0f;
    shootingStars[index].maxLifetime = 4.0f + ((float)rand() / RAND_MAX) * 6.0f; // Live for 4-10 seconds (longer)
    shootingStars[index].active = true;
    shootingStars[index].brightness = 1.0f;
    shootingStars[index].trailLength = 60.0f + ((float)rand() / RAND_MAX) * 80.0f; // Trail length 60-140 units (much longer)
}

void initShootingStars() {
    for (int i = 0; i < NUM_SHOOTING_STARS; i++) {
        // Stagger initial spawn times
        shootingStars[i].active = false;
        shootingStars[i].lifetime = -i * 2.0f; // Start at different times
        shootingStars[i].maxLifetime = 0.0f;
    }
}

void updateShootingStars(float deltaTime) {
    for (int i = 0; i < NUM_SHOOTING_STARS; i++) {
        if (shootingStars[i].active) {
            // Update position
            shootingStars[i].x += shootingStars[i].vx * deltaTime;
            shootingStars[i].y += shootingStars[i].vy * deltaTime;
            shootingStars[i].z += shootingStars[i].vz * deltaTime;
            
            // Update lifetime
            shootingStars[i].lifetime += deltaTime;
            
            // Fade out near end of lifetime
            float lifeRatio = shootingStars[i].lifetime / shootingStars[i].maxLifetime;
            if (lifeRatio > 0.7f) {
                shootingStars[i].brightness = 1.0f - ((lifeRatio - 0.7f) / 0.3f);
            } else {
                shootingStars[i].brightness = 1.0f;
            }
            
            // Deactivate if lifetime exceeded or out of bounds
            if (shootingStars[i].lifetime >= shootingStars[i].maxLifetime ||
                shootingStars[i].y < -STARFIELD_SIZE / 2.0f) {
                shootingStars[i].active = false;
                shootingStars[i].lifetime = 0.0f;
            }
        } else {
            // Inactive - wait for random delay before respawning
            shootingStars[i].lifetime += deltaTime;
            float respawnDelay = 4.0f + ((float)((i * 123) % 1000)) / 1000.0f * 8.0f; // 4-12 seconds between shooting stars
            
            if (shootingStars[i].lifetime >= respawnDelay) {
                respawnShootingStar(i);
            }
        }
    }
}

void drawShootingStars() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
    glLineWidth(5.0f); // Thicker trails
    
    for (int i = 0; i < NUM_SHOOTING_STARS; i++) {
        if (!shootingStars[i].active || shootingStars[i].brightness <= 0.0f) continue;
        
        float brightness = shootingStars[i].brightness;
        
        // Calculate trail end position (opposite to velocity direction)
        float trailDirX = -shootingStars[i].vx;
        float trailDirY = -shootingStars[i].vy;
        float trailDirZ = -shootingStars[i].vz;
        
        // Normalize trail direction
        float length = sqrtf(trailDirX * trailDirX + trailDirY * trailDirY + trailDirZ * trailDirZ);
        if (length > 0.001f) {
            trailDirX /= length;
            trailDirY /= length;
            trailDirZ /= length;
        }
        
        // Trail end point
        float trailEndX = shootingStars[i].x + trailDirX * shootingStars[i].trailLength;
        float trailEndY = shootingStars[i].y + trailDirY * shootingStars[i].trailLength;
        float trailEndZ = shootingStars[i].z + trailDirZ * shootingStars[i].trailLength;
        
        // Draw bright core (head of shooting star) - BIGGER
        glPointSize(10.0f); // Increased from 6.0f
        glBegin(GL_POINTS);
        glColor4f(1.0f, 1.0f, 0.9f, brightness); // Bright white-yellow
        glVertex3f(shootingStars[i].x, shootingStars[i].y, shootingStars[i].z);
        glEnd();
        
        // Draw glow halo around head - BIGGER
        glPointSize(20.0f); // Increased from 12.0f
        glBegin(GL_POINTS);
        glColor4f(1.0f, 0.9f, 0.7f, brightness * 0.3f); // Soft yellow glow
        glVertex3f(shootingStars[i].x, shootingStars[i].y, shootingStars[i].z);
        glEnd();
        
        // Draw trail with gradient fade
        glBegin(GL_LINE_STRIP);
        
        int trailSegments = 20; // More segments for smoother longer trails
        for (int seg = 0; seg <= trailSegments; seg++) {
            float t = (float)seg / (float)trailSegments;
            
            // Interpolate position along trail
            float px = shootingStars[i].x + (trailEndX - shootingStars[i].x) * t;
            float py = shootingStars[i].y + (trailEndY - shootingStars[i].y) * t;
            float pz = shootingStars[i].z + (trailEndZ - shootingStars[i].z) * t;
            
            // Fade trail from bright to transparent
            float alpha = brightness * (1.0f - t) * 0.8f;
            
            // Color gradient from white-yellow to orange-red
            float r = 1.0f;
            float g = 1.0f - t * 0.3f;
            float b = 0.9f - t * 0.7f;
            
            glColor4f(r, g, b, alpha);
            glVertex3f(px, py, pz);
        }
        
        glEnd();
    }
    
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- Nebula Cloud System Implementation ---

void initNebulaClouds() {
    // Initialize 5 large nebula cloud layers at different depths and positions
    for (int cloud = 0; cloud < NUM_NEBULA_CLOUDS; cloud++) {
        // Position clouds at different depths and locations
        nebulaClouds[cloud].centerX = ((float)rand() / RAND_MAX) * STARFIELD_SIZE * 0.6f - STARFIELD_SIZE * 0.3f;
        nebulaClouds[cloud].centerY = ((float)rand() / RAND_MAX) * STARFIELD_SIZE * 0.4f - STARFIELD_SIZE * 0.2f;
        nebulaClouds[cloud].centerZ = -STARFIELD_SIZE * 0.3f - cloud * STARFIELD_SIZE * 0.15f; // Layered depth
        
        nebulaClouds[cloud].radius = 250.0f + cloud * 80.0f; // Larger clouds farther away
        nebulaClouds[cloud].scrollSpeed = 0.5f + cloud * 0.3f; // Parallax effect - closer clouds move faster
        nebulaClouds[cloud].density = 0.5f + ((float)rand() / RAND_MAX) * 0.4f; // Increased density for brightness
        
        // Assign color hues: purple, blue, pink, cyan, magenta
        if (cloud == 0) {
            nebulaClouds[cloud].colorHue = 0.0f; // Purple
        } else if (cloud == 1) {
            nebulaClouds[cloud].colorHue = 0.5f; // Blue
        } else if (cloud == 2) {
            nebulaClouds[cloud].colorHue = 1.0f; // Pink
        } else if (cloud == 3) {
            nebulaClouds[cloud].colorHue = 0.65f; // Cyan
        } else {
            nebulaClouds[cloud].colorHue = 0.85f; // Magenta
        }
        
        // Generate particles for this cloud using Perlin noise
        for (int i = 0; i < NEBULA_PARTICLES; i++) {
            // Random position within cloud radius using spherical distribution
            float theta = ((float)rand() / RAND_MAX) * 2.0f * 3.14159f;
            float phi = ((float)rand() / RAND_MAX) * 3.14159f;
            float r = ((float)rand() / RAND_MAX) * nebulaClouds[cloud].radius;
            
            nebulaClouds[cloud].particles[i].x = nebulaClouds[cloud].centerX + r * sinf(phi) * cosf(theta);
            nebulaClouds[cloud].particles[i].y = nebulaClouds[cloud].centerY + r * sinf(phi) * sinf(theta);
            nebulaClouds[cloud].particles[i].z = nebulaClouds[cloud].centerZ + r * cosf(phi);
            
            // Particle properties
            nebulaClouds[cloud].particles[i].size = 4.0f + ((float)rand() / RAND_MAX) * 10.0f; // Size 4-14 (much larger)
            nebulaClouds[cloud].particles[i].colorIndex = ((float)rand() / RAND_MAX);
            nebulaClouds[cloud].particles[i].noiseOffset = ((float)rand() / RAND_MAX) * 100.0f;
            
            // Use Perlin noise to create density variation
            float noiseX = nebulaClouds[cloud].particles[i].x * 0.01f;
            float noiseY = nebulaClouds[cloud].particles[i].y * 0.01f;
            float noiseValue = scene5_fontPerlinNoise2D(noiseX, noiseY);
            noiseValue = (noiseValue + 1.0f) / 2.0f; // Normalize to 0-1
            
            // Alpha based on noise and distance from center (BRIGHTER)
            float distFromCenter = r / nebulaClouds[cloud].radius;
            nebulaClouds[cloud].particles[i].alpha = noiseValue * (1.0f - distFromCenter * 0.5f) * nebulaClouds[cloud].density * 0.7f;
            
            if (nebulaClouds[cloud].particles[i].alpha > 0.85f) {
                nebulaClouds[cloud].particles[i].alpha = 0.85f; // Higher cap for brighter clouds
            }
        }
    }
}

void updateNebulaClouds(float deltaTime) {
    // Parallax scrolling effect - clouds move at different speeds based on depth
    for (int cloud = 0; cloud < NUM_NEBULA_CLOUDS; cloud++) {
        // Slow horizontal drift
        float driftSpeed = nebulaClouds[cloud].scrollSpeed * deltaTime * 0.5f;
        
        nebulaClouds[cloud].centerX += driftSpeed;
        
        // Update all particles in this cloud
        for (int i = 0; i < NEBULA_PARTICLES; i++) {
            nebulaClouds[cloud].particles[i].x += driftSpeed;
            
            // Wrap around if cloud drifts too far
            if (nebulaClouds[cloud].particles[i].x > STARFIELD_SIZE / 2.0f + nebulaClouds[cloud].radius) {
                nebulaClouds[cloud].particles[i].x -= STARFIELD_SIZE + nebulaClouds[cloud].radius * 2.0f;
            }
        }
        
        // Wrap cloud center
        if (nebulaClouds[cloud].centerX > STARFIELD_SIZE / 2.0f + nebulaClouds[cloud].radius) {
            nebulaClouds[cloud].centerX -= STARFIELD_SIZE + nebulaClouds[cloud].radius * 2.0f;
        }
    }
}

void drawNebulaClouds() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // Alpha blending for transparency
    
    // Draw clouds from farthest to nearest for proper alpha blending
    for (int cloud = NUM_NEBULA_CLOUDS - 1; cloud >= 0; cloud--) {
        glPushAttrib(GL_POINT_BIT);
        
        glBegin(GL_POINTS);
        
        for (int i = 0; i < NEBULA_PARTICLES; i++) {
            float alpha = nebulaClouds[cloud].particles[i].alpha;
            if (alpha <= 0.01f) continue; // Skip nearly transparent particles
            
            float colorIndex = nebulaClouds[cloud].particles[i].colorIndex;
            float hue = nebulaClouds[cloud].colorHue;
            
            // Generate color based on hue and particle variation
            float r, g, b;
            
            if (hue < 0.3f) {
                // Purple nebula
                r = 0.5f + colorIndex * 0.4f; // 0.5-0.9
                g = 0.1f + colorIndex * 0.3f; // 0.1-0.4
                b = 0.7f + colorIndex * 0.3f; // 0.7-1.0
            } else if (hue < 0.55f) {
                // Blue nebula
                r = 0.1f + colorIndex * 0.3f; // 0.1-0.4
                g = 0.3f + colorIndex * 0.4f; // 0.3-0.7
                b = 0.7f + colorIndex * 0.3f; // 0.7-1.0
            } else if (hue < 0.75f) {
                // Cyan nebula
                r = 0.1f + colorIndex * 0.3f; // 0.1-0.4
                g = 0.6f + colorIndex * 0.4f; // 0.6-1.0
                b = 0.7f + colorIndex * 0.3f; // 0.7-1.0
            } else if (hue < 0.9f) {
                // Magenta nebula
                r = 0.7f + colorIndex * 0.3f; // 0.7-1.0
                g = 0.1f + colorIndex * 0.3f; // 0.1-0.4
                b = 0.7f + colorIndex * 0.3f; // 0.7-1.0
            } else {
                // Pink nebula
                r = 0.8f + colorIndex * 0.2f; // 0.8-1.0
                g = 0.2f + colorIndex * 0.4f; // 0.2-0.6
                b = 0.5f + colorIndex * 0.4f; // 0.5-0.9
            }
            
            // Set point size and color with alpha
            glPointSize(nebulaClouds[cloud].particles[i].size);
            glColor4f(r, g, b, alpha);
            
            glVertex3f(
                nebulaClouds[cloud].particles[i].x,
                nebulaClouds[cloud].particles[i].y,
                nebulaClouds[cloud].particles[i].z
            );
        }
        
        glEnd();
        glPopAttrib();
    }
    
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}
