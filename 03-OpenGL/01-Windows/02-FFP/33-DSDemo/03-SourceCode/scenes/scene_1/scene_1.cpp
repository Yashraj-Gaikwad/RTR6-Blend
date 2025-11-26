#define TERRAIN_SIZE 256 // Number of vertices in one dimension
#define CELL_SIZE 1.5f   // Size of each grid cell
#define MAX_HEIGHT 50.0f // Maximum height for the terrain

#define NUM_BUSHES 10
#define NUM_ROCKS 10
#define NUM_PINE_TREES 400
#define NUM_OAK_TREES 300
#define NUM_BIRCH_TREES 200
#define NUM_WILLOW_TREES 100

typedef struct {
    float x, y, z;
} Vec3;

Vec3 bushPositions[NUM_BUSHES];
Vec3 rockPositions[NUM_ROCKS];
Vec3 pinePositions[NUM_PINE_TREES];
Vec3 oakPositions[NUM_OAK_TREES];
Vec3 birchPositions[NUM_BIRCH_TREES];
Vec3 willowPositions[NUM_WILLOW_TREES];

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"
#include <math.h>
#include <ctime>

// Fallback for very old GL headers
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

#define S1_NUM_GRASS_BLADES 100
#define S1_NUM_FLOWERS 100

// Ripple system constants for Scene 1
#define S1_MAX_RIPPLES 10           // Maximum number of active ripples
#define S1_RIPPLE_LIFETIME 2.5f     // How long ripples last (seconds)
#define S1_RIPPLE_SPEED 4.0f        // How fast ripples expand
#define S1_RIPPLE_AMPLITUDE 0.2f    // Initial ripple height

// Firefly system constants
#define NUM_FIREFLIES 1000            // Number of fireflies in scene
#define FIREFLY_SIZE 0.1f           // Size of firefly billboard
#define FIREFLY_MIN_HEIGHT 5.0f     // Minimum height above terrain
#define FIREFLY_MAX_HEIGHT 10.0f    // Maximum height above terrain


// Forward declarations for functions used before definitions
void generateTerrain();
void calculateAveragedNormals();
void initializeLanternPositions();
void generateGrassPositions();
void generateBushPositions();
void generateRockPositions();
void drawCube(float s);
void drawCylinder(float radius, float height);
void drawPineTree(float x, float y, float z);
void drawPineTreesBatched();
void drawTree(float x, float y, float z);
void drawOakTree(float x, float y, float z);
void drawBirchTree(float x, float y, float z);
void drawWillowTree(float x, float y, float z);
void generateOakPositions();
void generateBirchPositions();
void generateWillowPositions();
void scene1_drawMoon();
void scene1_setupFog();
void scene1_updateCameraAnimation(float deltaTime);

// Moon variables for scene 1
GLuint scene1_moonTextureID = 0;   // OpenGL texture ID for moon texture
float scene1_moonX = 33.0f, scene1_moonY = 50.0f, scene1_moonZ = -200.0f; // Moon position (closer and more visible)
float scene1_moonRadius = 10.0f; // Radius of moon sphere (slightly larger)

// 3D Cloud system constants for Scene 1
#define SCENE1_NUM_CLOUDS 30
#define SCENE1_CLOUD_PUFFS_PER_CLOUD 10

// Cloud structure for volumetric 3D clouds
typedef struct {
    float x, y, z;           // Cloud center position
    float vx, vy, vz;        // Drift velocity
    float scale;             // Overall cloud size
    float density;           // Opacity (0-1)
    float puffOffsets[SCENE1_CLOUD_PUFFS_PER_CLOUD][3];  // Offset for each puff sphere
    float puffSizes[SCENE1_CLOUD_PUFFS_PER_CLOUD];       // Size of each puff
} Scene1_Cloud;

// Cloud array for Scene 1
Scene1_Cloud scene1_clouds[SCENE1_NUM_CLOUDS];

// Cloud function declarations
void scene1_initClouds();
void scene1_updateClouds(float deltaTime);
void scene1_drawClouds();

#define WATER_LEVEL 20.0f  // Height below which is water surface
#define WAVE_AMPLITUDE 0.3f
#define WAVE_FREQUENCY 2.0f

// Perlin Noise related includes/defines
#define P_SIZE 256
int p[P_SIZE * 2]; // Permutation table
float gradients[P_SIZE][2]; // 2D gradients for Perlin Noise

float terrainHeights[TERRAIN_SIZE][TERRAIN_SIZE];
float vertexNormals[TERRAIN_SIZE][TERRAIN_SIZE][3]; // [x][z][R,G,B] for normal components

float waterAnimationTime = 0.0f;

// Camera position and orientation come from common.h externs

float terrainHalfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;

// yaw/pitch and input state are shared via common.h


// Global texture IDs
/*
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;
*/

#define NUM_LANTERNS 3

typedef struct {
    float x, y, z;
} Lantern;

#define NUM_GRASS 1

Vec3 grassPositions[NUM_GRASS];

// GrassBlade, Flower, S1_NUM_GRASS_BLADES, S1_NUM_FLOWERS defined in common.h

Lantern lanterns[NUM_LANTERNS];

#define CHECKBOARD_WIDTH 24
#define CHECKBOARD_HEIGHT 24
GLubyte checkerboard[CHECKBOARD_HEIGHT][CHECKBOARD_WIDTH][4];	// 3d array column major
GLuint texture_checkerboard;

// Scene-specific camera settings
float scene1_cameraX = 0.0f;
float scene1_cameraY = 40.0f;
float scene1_cameraZ = 10.0f;
float scene1_lookAtX = 0.0f;
float scene1_lookAtY = 0.0f;
float scene1_lookAtZ = 0.0f;
float scene1_yaw = 0.0f;
float scene1_pitch = 0.0f;

// Camera animation variables for scene 1
float scene1_cameraAnimationTime = 0.0f;
float scene1_animationDuration = 15.0f; // 20 seconds for the intro animation
bool scene1_animationComplete = false;
float scene1_initialCameraX = 0.0f;
float scene1_initialCameraY = 45.0f;
float scene1_initialCameraZ = 220.0f;

// Text animation variables for scene 1
float scene1_textAnimationTime = 0.0f;
float scene1_textAnimationDuration = 3.0f; // 3 seconds for text to rise
bool scene1_textAnimationStarted = false;
bool scene1_textAnimationComplete = false;
float scene1_textYOffset = 0.0f; // Current Y offset for text animation
float scene1_finalCameraX = 0.0f;
float scene1_finalCameraY = 40.0f;
float scene1_finalCameraZ = -100.0f;

// Set emissive material color for lantern glow
GLfloat lantern_emission[] = {0.8f, 0.6f, 0.2f, 1.0f}; // Warm yellow glow

// Global material properties for scene 1 - enhanced for mountain visibility
GLfloat scene1_material_ambient[] = { 0.03f, 0.03f, 0.05f, 1.0f }; // Brighter ambient for visibility
GLfloat scene1_material_diffuse[] = { 0.2f, 0.2f, 0.3f, 1.0f }; // Enhanced bluish diffuse
GLfloat scene1_material_specular[] = { 0.3f, 0.3f, 0.4f, 1.0f }; // Stronger specular for mountain highlights
GLfloat scene1_material_shininess = 15.0f; // Higher shininess for better reflections

// Font data for Windows CreateFont
GLuint scene1_fontBase = 0;
GLuint scene1_fontTextureID = 0;  // Texture ID for 3D text

float animateTexture = 0.0f;
// Permutation table for hashing coordinates (256 elements repeated)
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

int perlin[512];
float timer = 0.0f;

// Structure to define a water ripple
typedef struct {
    float x, z;           // Center position of ripple
    float age;            // How old the ripple is (0 = just created)
    bool active;          // Whether this ripple slot is in use
} Scene1_Ripple;

// Ripple array for Scene 1
Scene1_Ripple scene1_ripples[S1_MAX_RIPPLES];

// Structure for firefly particle
typedef struct {
    float x, y, z;          // Current position
    float baseX, baseZ;     // Base position for circular motion
    float vx, vy, vz;       // Velocity
    float brightness;       // Current brightness (0.0 - 1.0)
    float pulsePhase;       // Phase offset for pulsing animation
    float pulseSpeed;       // Speed of pulsing
    float orbitRadius;      // Radius of circular motion
    float orbitAngle;       // Current angle in orbit
    float orbitSpeed;       // Speed of orbital motion
} Firefly;

// Firefly array
Firefly fireflies[NUM_FIREFLIES];

// Lightning system variables
static float lightningTimer = 0.0f;
static float lightningIntensity = 0.0f;
static bool lightningActive = false;
static float lightningCooldown = 0.0f;
static float nextLightningDelay = 0.0f;

// grassAnimationAngle, grassField, flowerField declared extern in common.h

//RainDrop rainDrops[MAX_RAINDROPS];

void scene1_drawRain();
void scene1_updateRain(float deltaTime);
void scene1_initRain();
void scene1_init_font();
void scene1_render_text(float x, float y, float z, const char* text);
void initPerlin();
float fontPerlinNoise2D(float x, float y);
static inline GLubyte clampToByte(float v);
void makeSpacePerlinNoise(float time);
void LoadFontTexture(void);
void scene1_initGrassField();
void scene1_initFlowerField();
void scene1_drawGrassField();
void scene1_drawGrassBlade();
void scene1_drawFlower();
void scene1_drawFlowerField();

// Ripple functions for Scene 1
void scene1_initRipples();
void scene1_createRipple(float x, float z);
void scene1_updateRipples(float deltaTime);
void scene1_drawRipples();

// Firefly functions for Scene 1
void scene1_initFireflies();
void scene1_updateFireflies(float deltaTime);
void scene1_drawFireflies();

// Lightning system functions for Scene 1
void scene1_initLightning();
void scene1_updateLightning(float deltaTime);
void scene1_drawLightningFlash();
void scene1_drawLightningBolt();


int initialize_scene_1(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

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
    
    // Scene-specific lighting properties - moonlight atmosphere
    GLfloat scene1_light_position[] = {0.0f, 50.0f, -200.0f, 1.0f}; // Moon position (positional light)
    GLfloat scene1_light_ambient[]  = { 0.05f, 0.05f, 0.08f, 1.0f }; // Brighter bluish ambient for mountain visibility
    GLfloat scene1_light_diffuse[]  = { 0.25f, 0.25f, 0.35f, 1.0f }; // Stronger bluish moonlight
    GLfloat scene1_light_specular[] = { 0.4f, 0.4f, 0.5f, 1.0f }; // Enhanced blue specular highlights

    // Scene-specific material properties are now declared globally above

    // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene1_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene1_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene1_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene1_light_specular);
    
    // Set reduced attenuation for better mountain illumination
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.002f);  // Reduced for better reach
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.00005f); // Reduced for better reach
    
    // Enable color material to use vertex colors properly
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Set only specular material property (not affected by color material)
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, scene1_material_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, scene1_material_shininess);
    
    // Enable normal normalization (helps if scaling is non-uniform)
    glEnable(GL_NORMALIZE);
    glEnable(GL_AUTO_NORMAL);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Background clear color is set per-scene in OGL_main.cpp::display()
	
    generateTerrain(); // Generate terrain heights using Perlin Noise
    calculateAveragedNormals();

    // Initialize grass and flowers on terrain
    scene1_initGrassField();
    scene1_initFlowerField();

    scene1_initRain();
    scene1_initRipples(); // Initialize water ripple system
    scene1_initFireflies(); // Initialize firefly particle system
    scene1_initLightning(); // Initialize lightning system
    scene1_initClouds(); // Initialize 3D cloud system
    scene1_setupFog(); // Setup atmospheric fog for night scene

    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    float original_yaw = yaw;
    float original_pitch = pitch;
    
    // Initialize camera animation
    scene1_cameraAnimationTime = 0.0f;
    scene1_animationComplete = false;
    
    // Initialize text animation
    scene1_textAnimationTime = 0.0f;
    scene1_textAnimationStarted = false;
    scene1_textAnimationComplete = false;
    scene1_textYOffset = 100.0f; // Start text off-screen at bottom
    
    // Set scene-specific camera settings to initial animation position
    scene1_cameraX = scene1_initialCameraX;
    scene1_cameraY = scene1_initialCameraY;
    scene1_cameraZ = scene1_initialCameraZ;
    cameraX = scene1_cameraX;
    cameraY = scene1_cameraY;
    cameraZ = scene1_cameraZ;
    yaw = scene1_yaw;       // facing towards -Z
    pitch = scene1_pitch;   // level with horizon
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect
    
    /*
    // Calculate lookAt point 1 unit forward in camera direction
    float radYaw = yaw * (3.14159f / 180.0f);
    float radPitch = pitch * (3.14159f / 180.0f);

    // Derive the forward vector using yaw and pitch
    float forwardX = sinf(radYaw) * cosf(radPitch);
    float forwardY = sinf(radPitch);
    float forwardZ = -cosf(radYaw) * cosf(radPitch);

    // Set the lookAt to one unit in front of camera position in direction of forward vector
    lookAtX = cameraX + forwardX;
    lookAtY = cameraY + forwardY;
    lookAtZ = cameraZ + forwardZ;
    
    // Save current camera settings for this scene
    scene1_lookAtX = lookAtX;
    scene1_lookAtY = lookAtY;
    scene1_lookAtZ = lookAtZ;
    */

    if (loadPNGTexture("assests\\textures\\skybox_front.png", &g_skybox_texture_front) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for front \n");
        return (-6);
	}
	
	if(loadPNGTexture("assests\\textures\\skybox_back.png", &g_skybox_texture_back) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for back \n");
        return (-7);
	}
	
	if(loadPNGTexture("assests\\textures\\skybox_left.png", &g_skybox_texture_left) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for left \n");
        return (-7);
	}
	
	if(loadPNGTexture("assests\\textures\\skybox_right.png", &g_skybox_texture_right) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for right \n");
        return (-7);
	}
	
	if(loadPNGTexture("assests\\textures\\skybox_top.png", &g_skybox_texture_top) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for top \n");
        return (-7);
	}
	
    if(loadPNGTexture("assests\\textures\\skybox_bottom.png", &g_skybox_texture_bottom) == FALSE)
	{
		fprintf(gpFile, "LoadGLTexture Failed for bottom \n");
        return (-7);
	}

    // Load moon texture - try multiple possible paths
    if (loadPNGTexture("assests\\textures\\moon.png", &scene1_moonTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for moon.png, trying alternative paths...\n");
        
        // Try alternative texture paths
        if (loadPNGTexture("assests\\textures\\moon.png", &scene1_moonTextureID) == FALSE)
        {
            fprintf(gpFile, "LoadGLTexture Failed for all moon texture alternatives in scene 1\n");
            scene1_moonTextureID = 0; // Set to 0 to use fallback rendering
            // Don't return error, continue without texture
        }
        else
        {
            fprintf(gpFile, "Using skybox_top.png as moon texture fallback\n");
        }
    }
    else
    {
        fprintf(gpFile, "Moon texture loaded successfully\n");
    }

    // Load texture for 3D text
    if (loadPNGTexture("assests\\textures\\font.png", &scene1_fontTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for font.png, text will use material color only\n");
        scene1_fontTextureID = 0; // Set to 0 to use fallback rendering without texture
        // Don't return error, continue without texture
    }
    else
    {
        fprintf(gpFile, "Font texture loaded successfully\n");
    }

    // Configure skybox textures to avoid seams and ensure smooth sampling
    glEnable(GL_TEXTURE_2D);
    GLuint skybox_textures[6] = {
        g_skybox_texture_front,
        g_skybox_texture_back,
        g_skybox_texture_left,
        g_skybox_texture_right,
        g_skybox_texture_top,
        g_skybox_texture_bottom
    };
    for (int i = 0; i < 6; ++i) {
        glBindTexture(GL_TEXTURE_2D, skybox_textures[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    initializeLanternPositions();

    generateGrassPositions();
    generateBushPositions();
    generateOakPositions();
    generateBirchPositions();
    generateWillowPositions();
    //generateRockPositions();

    LoadFontTexture();

    scene1_init_font();

    glPopAttrib();

    return (0);
}

void scene1_drawRain() {
    glEnable(GL_COLOR_MATERIAL);
    glPushMatrix();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);

    // Draw main rain streaks with varying thickness
    glBegin(GL_LINES);
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Vary alpha and brightness based on speed and height
        float speedFactor = rainDrops[i].speed / 30.0f;  // 0-1+ range
        float alpha = 0.4f + ((float)rand() / RAND_MAX) * 0.5f;  // 0.4-0.9
        
        // Longer streaks for faster drops (motion blur)
        float dropLength = 1.5f + speedFactor * 3.0f;  // 1.5-4.5 units
        
        // Vary line thickness based on height (depth perception)
        float distanceFactor = (rainDrops[i].y - 5.0f) / 55.0f;
        float thickness = 1.5f + distanceFactor * 1.5f;  // 1.5-3.0 pixels
        glLineWidth(thickness);
        
        // Brighter, more white-blue color
        glColor4f(0.6f, 0.7f, 0.9f, alpha);
        
        // Add wind angle to rain streak
        float windX = rainDrops[i].vx * 0.3f;
        float windZ = rainDrops[i].vz * 0.3f;
        
        glVertex3f(rainDrops[i].x, rainDrops[i].y, rainDrops[i].z);
        glVertex3f(rainDrops[i].x + windX, rainDrops[i].y - dropLength, rainDrops[i].z + windZ);
    }
    glEnd();

    // Add mist effect with points (lighter, more diffuse)
    glPointSize(1.5f);
    glBegin(GL_POINTS);
    for (int i = 0; i < MAX_RAINDROPS / 2; i++) {
        glColor4f(0.5f, 0.6f, 0.8f, 0.3f);
        glVertex3f(rainDrops[i].x, rainDrops[i].y, rainDrops[i].z);
    }
    glEnd();
    
    // Add smafll splash particles near ground
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < MAX_RAINDROPS / 4; i++) {
        if (rainDrops[i].y < 3.0f && rainDrops[i].y > 0.0f) {  // Near ground
            float splashAlpha = 0.4f * (1.0f - rainDrops[i].y / 3.0f);  // Fade with height
            glColor4f(0.7f, 0.8f, 1.0f, splashAlpha);
            // Small splash pattern
            for (int s = 0; s < 4; s++) {
                float angle = (float)s * 1.57f;  // 90 degree intervals
                float splashDist = 0.2f + ((float)rand() / RAND_MAX) * 0.3f;
                glVertex3f(
                    rainDrops[i].x + cos(angle) * splashDist,
                    0.2f,
                    rainDrops[i].z + sin(angle) * splashDist
                );
            }
        }
    }
    glEnd();

    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
}

void scene1_updateRain(float deltaTime) {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Apply horizontal drift (wind)
        rainDrops[i].x += rainDrops[i].vx * deltaTime;
        rainDrops[i].z += rainDrops[i].vz * deltaTime;
        
        // Apply gravity acceleration for realistic physics
        rainDrops[i].speed += 12.0f * deltaTime;  // Gravity acceleration
        if (rainDrops[i].speed > 35.0f) rainDrops[i].speed = 35.0f;  // Terminal velocity
        
        rainDrops[i].y -= rainDrops[i].speed * deltaTime;

        // Respawn raindrop when it hits ground
        if (rainDrops[i].y <= 0) {
            // Wider spawn area for better coverage
            rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 500.0f;  // -250 to +250
            rainDrops[i].y = 50.0f + ((float)rand() / RAND_MAX) * 40.0f;     // 50-90 (higher start)
            rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 500.0f;  // -250 to +250
            rainDrops[i].speed = 15.0f + ((float)rand() / RAND_MAX) * 15.0f;  // 15-30 initial speed
            // Add wind drift (diagonal rain)
            rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.3f) * 2.5f;  // Wind effect
            rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 2.0f;
        }
    }
}

void scene1_initRain() {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Wider initial distribution for better coverage
        rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 500.0f;   // -250 to +250
        rainDrops[i].y = 50.0f + ((float)rand() / RAND_MAX) * 40.0f;      // 50 to 90 (higher)
        rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 500.0f;   // -250 to +250
        rainDrops[i].speed = 15.0f + ((float)rand() / RAND_MAX) * 15.0f; // 15 to 30 (faster)
        // Add wind effect for diagonal rain
        rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.3f) * 2.5f;    // Wind drift
        rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 2.0f;    // Side wind
    }
}

// Perlin Noise Helper Functions
static float fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

static float lerp(float t, float a, float b) {
    return a + t * (b - a);
}

static float grad(int hash, float x, float y) {
    int h = hash & 15;
    float u = h < 8 ? x : y;
    float v = h < 4 ? y : h == 12 || h == 14 ? x : 0;
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

void UpdateTexture(float time)
{
	makeSpacePerlinNoise(time);
	//makeEarthPerlinNoise(time);
	
    //makeRainbowPerlinNoise(time);
	//makeGrassPerlinNoise(time);
	
    glBindTexture(GL_TEXTURE_2D, texture_checkerboard);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, CHECKBOARD_WIDTH, CHECKBOARD_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, checkerboard);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void LoadFontTexture(void)
{
    // code
    initPerlin();
    //UpdateTexture(animateTexture);
        
    // Generate opengl texture object
    glGenTextures(1, &texture_checkerboard);
        
    // Bind to the new structure
    glBindTexture(GL_TEXTURE_2D, texture_checkerboard);
        
    // Unpack the image into memory for faster loading, rgba
    // never 0
    // 1 - dont do unpacking by row column - default
    // 2 - do unpacking by a number divisible by 2
    // 4 - do unpacking by rgba row column method
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Mipmapping
    // MAG - magnified object when object is near
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        
    // MIN - minification when object is far
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    // GL_TEXTURE_WRAP_S - wrap horizontally
    // repeat the patterns
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);

    // GL_TEXTURE_WRAP_T - wrap vertically
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        
    // Combination of two functions = glTexImage2D, glGenerateMipMap
    //gluBuild2DMipmaps(GL_TEXTURE_2D, 3, bmp.bmWidth, bmp.bmHeight, GL_BGR_EXT, GL_UNSIGNED_BYTE, bmp.bmBits);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, CHECKBOARD_WIDTH, CHECKBOARD_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, checkerboard);

    // Unbind
    glBindTexture(GL_TEXTURE_2D, 0);
}

void scene1_init_font() {
    // Create 3D font display lists for text rendering using Windows CreateFont
    HDC hDC = wglGetCurrentDC();
    if (hDC) {
        GLYPHMETRICSFLOAT gmf[256];
        scene1_fontBase = glGenLists(256);
        HFONT hFont = CreateFontW(
            -30,                       // Height (negative for better scaling)
            0,                         // Width (0 = default)
            0,                         // Escapement (rotation angle in 0.1 degree units, 0 = no rotation)
            0,                         // Orientation (same as escapement for TrueType fonts)
            FW_BOLD,                   // Weight (bold)
            FALSE,                     // Italic
            FALSE,                     // Underline
            FALSE,                     // StrikeOut
            ANSI_CHARSET,              // CharSet
            OUT_TT_PRECIS,             // OutPrecision (TrueType precision)
            CLIP_DEFAULT_PRECIS,       // ClipPrecision
            ANTIALIASED_QUALITY,       // Quality
            FF_DONTCARE | DEFAULT_PITCH,  // PitchAndFamily
            L"Copperplate Gothic Bold"         // FaceName
        );
        
        if (hFont) {
            HFONT hOldFont = (HFONT)SelectObject(hDC, hFont);
            // Use wglUseFontOutlinesW for 3D polygon text
            // Parameters: DC, first char, num chars, base, deviation, extrusion (depth), format, metrics
            wglUseFontOutlinesW(hDC, 0, 256, scene1_fontBase, 0.0f, 0.4f, WGL_FONT_POLYGONS, gmf);
            SelectObject(hDC, hOldFont);
            DeleteObject(hFont);
        }
    }
}

void scene1_render_text(float x, float y, float z, const char* text) {
    // Render 3D text in world space with lighting and texture
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_TEXTURE_BIT);
    
    // Disable fog for text so it's always visible
    glDisable(GL_FOG);
    
    // Ensure lighting is enabled for 3D text
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Enable texturing if texture is loaded
    if (texture_checkerboard != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture_checkerboard);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        
        // Set texture parameters for better quality
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        
        // Enable automatic texture coordinate generation
        // Since wglUseFontOutlinesW doesn't generate texture coords
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        
        // Use object linear mapping for texture coordinates
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        
        // Set up texture coordinate planes
        GLfloat sPlane[] = {0.1f, 0.0f, 0.0f, 0.0f};  // S based on X coordinate
        GLfloat tPlane[] = {0.0f, 0.1f, 0.0f, 0.0f};  // T based on Y coordinate
        glTexGenfv(GL_S, GL_OBJECT_PLANE, sPlane);
        glTexGenfv(GL_T, GL_OBJECT_PLANE, tPlane);
    }
    
    glPushMatrix();
    
    // Position text in 3D space
    glTranslatef(x, y, z);
    
    // Rotate 180 degrees around Y axis to flip text to face camera
    // This ensures the front face of the 3D text is visible
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f);
    
    // Scale text for appropriate size (uniform scaling to avoid distortion)
    glScalef(1.7f, 1.7f, 1.7f);
    
    // Set text color - bright white for good contrast
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Set material properties for textured appearance
    GLfloat text_ambient[] = {1.0f, 1.0f, 1.0f, 1.0f};    // Full white ambient
    GLfloat text_diffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};    // Full white diffuse
    GLfloat text_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};   // Full white specular
    GLfloat text_shininess = 80.0f;
    GLfloat text_emission[] = {0.4f, 0.4f, 0.4f, 1.0f};   // Reduced emission to let texture show through
    
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, text_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, text_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, text_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, text_shininess);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, text_emission);
    
    // Render 3D text using font display lists
    if (scene1_fontBase > 0 && strlen(text) > 0) {
        glPushAttrib(GL_LIST_BIT);
        glListBase(scene1_fontBase);
        glCallLists(strlen(text), GL_UNSIGNED_BYTE, text);
        glPopAttrib();
    }
    
    glPopMatrix();
    
    // Disable texture and texture generation after rendering
    if (texture_checkerboard != 0) {
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    }
    
    glPopAttrib(); // Restore all previous states
}

// Initialize permutation table and gradients for Perlin Noise
void initPerlinNoise() {
    srand(1); // Seed for reproducible noise

    for (int i = 0; i < P_SIZE; ++i) {
        p[i] = i;
        gradients[i][0] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        gradients[i][1] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
        float len = sqrtf(gradients[i][0]*gradients[i][0] + gradients[i][1]*gradients[i][1]);
        if (len > 0) {
            gradients[i][0] /= len;
            gradients[i][1] /= len;
        }
    }

    // Shuffle permutation table
    for (int i = 0; i < P_SIZE; ++i) {
        int r = rand() % P_SIZE;
        int temp = p[i];
        p[i] = p[r];
        p[r] = temp;
    }
    for (int i = 0; i < P_SIZE; i++) {
        p[i + P_SIZE] = p[i];
    }
}

void makeSpacePerlinNoise(float time)
{
    int i, j;
    float scale = 10.5f;    // Larger scale for more visible patterns on text
    float speed = 0.3f;     // Slower animation speed for elegance
    
    for (i = 0; i < CHECKBOARD_HEIGHT; i++) {
        for (j = 0; j < CHECKBOARD_WIDTH; j++) {
            // Multi-octave noise for richer detail
            float n1 = fontPerlinNoise2D(j * scale, i * scale + time * speed);
            float n2 = fontPerlinNoise2D(j * scale * 2.0f, i * scale * 2.0f + time * speed * 1.5f) * 0.5f;
            float n = n1 + n2;
            
            // Normalize noise from [-1.5,1.5] to [0,1]
            n = (n + 1.5f) / 3.0f;
            
            // Add slight center bias for better readability
            float centerX = (float)j / CHECKBOARD_WIDTH;
            float centerY = (float)i / CHECKBOARD_HEIGHT;
            float distFromCenter = sqrtf((centerX - 0.5f) * (centerX - 0.5f) + 
                                         (centerY - 0.5f) * (centerY - 0.5f));
            
            // Enhance contrast with power function
            float intensity = powf(n, 0.8f) * (1.0f - distFromCenter * 0.2f);
            
            // Clamp intensity to [0,1]
            if (intensity > 1.0f) intensity = 1.0f;
            if (intensity < 0.0f) intensity = 0.0f;
            
            // Smoother color transitions using smoothstep interpolation
            // Define color stops for gradient
            float r, g, b;
            
            // Use smoothstep for smoother transitions: t * t * (3 - 2 * t)
            auto smoothstep = [](float edge0, float edge1, float x) -> float {
                float t = (x - edge0) / (edge1 - edge0);
                if (t < 0.0f) t = 0.0f;
                if (t > 1.0f) t = 1.0f;
                return t * t * (3.0f - 2.0f * t);
            };
            
            // Color stops: Dark blue-black -> Blue -> Silver -> Golden-white
            if (intensity < 0.25f) {
                // Dark blue-black base with smooth ramp
                float t = smoothstep(0.0f, 0.25f, intensity);
                r = 0.0f + t * 0.1f;
                g = 0.0f + t * 0.15f;
                b = 0.05f + t * 0.2f;
            }
            else if (intensity < 0.5f) {
                // Blue to silver transition
                float t = smoothstep(0.25f, 0.5f, intensity);
                r = 0.1f + t * 0.45f;
                g = 0.15f + t * 0.5f;
                b = 0.25f + t * 0.45f;
            }
            else if (intensity < 0.75f) {
                // Silver to golden transition
                float t = smoothstep(0.5f, 0.75f, intensity);
                r = 0.55f + t * 0.25f;
                g = 0.65f + t * 0.2f;
                b = 0.7f + t * 0.15f;
            }
            else {
                // Golden to bright white highlights
                float t = smoothstep(0.75f, 1.0f, intensity);
                r = 0.8f + t * 0.2f;
                g = 0.85f + t * 0.15f;
                b = 0.85f + t * 0.15f;
            }
            
            checkerboard[i][j][0] = clampToByte(r * 255.0f);
            checkerboard[i][j][1] = clampToByte(g * 255.0f);
            checkerboard[i][j][2] = clampToByte(b * 255.0f);
            checkerboard[i][j][3] = 255;  // Fully opaque
        }
    }
}

// Initialize permutation table (call once before noise)
void initPerlin()
{
    for (int i = 0; i < 256; i++)
        perlin[256 + i] = perlin[i] = permutation[i];
}

// 2D Perlin Noise function
float perlinNoise2D(float x, float y) {
    int X = (int)floorf(x) & 255;
    int Y = (int)floorf(y) & 255;

    x -= floorf(x);
    y -= floorf(y);

    float u = fade(x);
    float v = fade(y);

    int A = p[X] + Y;
    int B = p[X + 1] + Y;

    float res = lerp(v, lerp(u, grad(p[A], x, y),
                                grad(p[B], x - 1, y)),
                       lerp(u, grad(p[A + 1], x, y - 1),
                                grad(p[B + 1], x - 1, y - 1)));
    return (res + 1.0f) / 2.0f; // Normalize to [0, 1]
}

// Helper function to clamp values between 0 and 255
static inline GLubyte clampToByte(float v) {
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return (GLubyte)v;
}

float fontPerlinNoise2D(float x, float y)
{
    // Find unit grid cell containing point
    int X = (int)floorf(x) & 255;
    int Y = (int)floorf(y) & 255;

    // Relative x, y in cell
    float xf = x - floorf(x);
    float yf = y - floorf(y);

    // Compute fade curves for x and y
    float u = fade(xf);
    float v = fade(yf);

    // Hash coordinates of the 4 corners
    int aa = perlin[perlin[X] + Y];
    int ab = perlin[perlin[X] + Y + 1];
    int ba = perlin[perlin[X + 1] + Y];
    int bb = perlin[perlin[X + 1] + Y + 1];

    // Add blended results from 4 corners
    float x1 = lerp(grad(aa, xf, yf), grad(ba, xf - 1, yf), u);
    float x2 = lerp(grad(ab, xf, yf - 1), grad(bb, xf - 1, yf - 1), u);
    float result = lerp(x1, x2, v);

    return result;  // Range approx [-1,1]
}

// Function to generate terrain heights using Perlin Noise
void generateTerrain() {
    initPerlinNoise(); // Initialize Perlin noise tables

    float scale = 0.05f; // Controls the "zoom" level of the noise
    float lacunarity = 2.0f; // Frequency multiplier for each octave
    float persistence = 0.5f; // Amplitude multiplier for each octave
    int octaves = 4; // Number of noise layers

    for (int i = 0; i < TERRAIN_SIZE; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            float total = 0;
            float frequency = scale;
            float amplitude = 1.0f;
            float maxAmplitude = 0;

            for (int k = 0; k < octaves; ++k) {
                total += perlinNoise2D((float)i * frequency, (float)j * frequency) * amplitude;
                maxAmplitude += amplitude;
                amplitude *= persistence;
                frequency *= lacunarity;
            }
            terrainHeights[i][j] = (total / maxAmplitude) * MAX_HEIGHT;
        }
    }
}

void calculateAveragedNormals() {
    // 1. Initialize all vertex normals to zero
    for (int i = 0; i < TERRAIN_SIZE; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            vertexNormals[i][j][0] = 0.0f;
            vertexNormals[i][j][1] = 0.0f;
            vertexNormals[i][j][2] = 0.0f;
        }
    }

    // 2. Iterate through each quad (two triangles) and sum their weighted normals to respective vertices
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        for (int j = 0; j < TERRAIN_SIZE - 1; ++j) {
            // Vertices of the current quad:
            // (i, j)       (i+1, j)
            //    +------------+
            //    |            |
            //    |            |
            //    +------------+
            // (i, j+1)   (i+1, j+1)

            // V0 = (i, j)
            float v0x = i * CELL_SIZE;
            float v0y = terrainHeights[i][j];
            float v0z = j * CELL_SIZE;

            // V1 = (i+1, j)
            float v1x = (i + 1) * CELL_SIZE;
            float v1y = terrainHeights[i + 1][j];
            float v1z = j * CELL_SIZE;

            // V2 = (i, j+1)
            float v2x = i * CELL_SIZE;
            float v2y = terrainHeights[i][j + 1];
            float v2z = (j + 1) * CELL_SIZE;

            // V3 = (i+1, j+1)
            float v3x = (i + 1) * CELL_SIZE;
            float v3y = terrainHeights[i + 1][j + 1];
            float v3z = (j + 1) * CELL_SIZE;

            // --- Triangle 1: V0, V2, V1 ---
            float e1x = v2x - v0x;
            float e1y = v2y - v0y;
            float e1z = v2z - v0z;

            float e2x = v1x - v0x;
            float e2y = v1y - v0y;
            float e2z = v1z - v0z;

            // Face normal 1 (cross product E1 x E2)
            float n1x = e1y * e2z - e1z * e2y;
            float n1y = e1z * e2x - e1x * e2z;
            float n1z = e1x * e2y - e1y * e2x;

            float nLength = sqrtf(n1x * n1x + n1y * n1y + n1z * n1z);
            if (nLength > 0.0f) {
                // Normalize face normal
                float nx = n1x / nLength;
                float ny = n1y / nLength;
                float nz = n1z / nLength;

                // Weight by face area (length)
                float weight = nLength;

                // Add weighted normal to triangle vertices
                vertexNormals[i][j][0]     += nx * weight;
                vertexNormals[i][j][1]     += ny * weight;
                vertexNormals[i][j][2]     += nz * weight;

                vertexNormals[i][j+1][0]   += nx * weight;
                vertexNormals[i][j+1][1]   += ny * weight;
                vertexNormals[i][j+1][2]   += nz * weight;

                vertexNormals[i+1][j][0]   += nx * weight;
                vertexNormals[i+1][j][1]   += ny * weight;
                vertexNormals[i+1][j][2]   += nz * weight;
            }

            // --- Triangle 2: V1, V2, V3 ---
            e1x = v3x - v1x;
            e1y = v3y - v1y;
            e1z = v3z - v1z;

            e2x = v2x - v1x;
            e2y = v2y - v1y;
            e2z = v2z - v1z;

            // Face normal 2 (cross product E1 x E2)
            float n2x = e1y * e2z - e1z * e2y;
            float n2y = e1z * e2x - e1x * e2z;
            float n2z = e1x * e2y - e1y * e2x;

            nLength = sqrtf(n2x * n2x + n2y * n2y + n2z * n2z);
            if (nLength > 0.0f) {
                float nx = n2x / nLength;
                float ny = n2y / nLength;
                float nz = n2z / nLength;

                float weight = nLength;

                vertexNormals[i+1][j][0]   += nx * weight;
                vertexNormals[i+1][j][1]   += ny * weight;
                vertexNormals[i+1][j][2]   += nz * weight;

                vertexNormals[i+1][j+1][0] += nx * weight;
                vertexNormals[i+1][j+1][1] += ny * weight;
                vertexNormals[i+1][j+1][2] += nz * weight;

                vertexNormals[i][j+1][0]   += nx * weight;
                vertexNormals[i][j+1][1]   += ny * weight;
                vertexNormals[i][j+1][2]   += nz * weight;
            }
        }
    }

    // 3. Normalize all accumulated vertex normals
    for (int i = 0; i < TERRAIN_SIZE; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            float length = sqrtf(vertexNormals[i][j][0] * vertexNormals[i][j][0] +
                                 vertexNormals[i][j][1] * vertexNormals[i][j][1] +
                                 vertexNormals[i][j][2] * vertexNormals[i][j][2]);
            if (length > 0.0f) {
                vertexNormals[i][j][0] /= length;
                vertexNormals[i][j][1] /= length;
                vertexNormals[i][j][2] /= length;
            } else {
                // Default normal pointing up if length is zero (flat area)
                vertexNormals[i][j][0] = 0.0f;
                vertexNormals[i][j][1] = 1.0f;
                vertexNormals[i][j][2] = 0.0f;
            }
        }
    }
}

void setupLanternLights()
{
    // Example: use GL_LIGHT1, GL_LIGHT2, GL_LIGHT3 for 3 lanterns
    for (int i = 0; i < NUM_LANTERNS; ++i)
    {
        GLfloat lightPos[] = {lanterns[i].x, lanterns[i].y + 1.0f, lanterns[i].z, 1.0f}; // positional light, y+1 to be above ground
        GLfloat lightAmbient[] = {0.1f, 0.08f, 0.05f, 1.0f};  // warm ambient
        GLfloat lightDiffuse[] = {1.0f, 0.85f, 0.5f, 1.0f};  // warm diffuse color
        GLfloat lightSpecular[] = {1.0f, 0.85f, 0.5f, 1.0f}; // warm specular

        GLenum lightId = GL_LIGHT1 + i;  // GL_LIGHT1, GL_LIGHT2, GL_LIGHT3...

        glEnable(lightId);
        glLightfv(lightId, GL_POSITION, lightPos);
        glLightfv(lightId, GL_AMBIENT, lightAmbient);
        glLightfv(lightId, GL_DIFFUSE, lightDiffuse);
        glLightfv(lightId, GL_SPECULAR, lightSpecular);

        // Optional attenuation for realistic light falloff
        glLightf(lightId, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(lightId, GL_LINEAR_ATTENUATION, 0.1f);
        glLightf(lightId, GL_QUADRATIC_ATTENUATION, 0.05f);
    }
}

void initializeLanternPositions() {
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;

    // Lantern 0 at (10, 15)
    lanterns[0].x = 10.0f;
    lanterns[0].z = 15.0f;
    int ix0 = (int)((lanterns[0].x + halfSize) / CELL_SIZE);
    int iz0 = (int)((lanterns[0].z + halfSize) / CELL_SIZE);
    lanterns[0].y = terrainHeights[ix0][iz0];

    // Lantern 1 at (-5, 5)
    lanterns[1].x = -5.0f;
    lanterns[1].z = 5.0f;
    int ix1 = (int)((lanterns[1].x + halfSize) / CELL_SIZE);
    int iz1 = (int)((lanterns[1].z + halfSize) / CELL_SIZE);
    lanterns[1].y = terrainHeights[ix1][iz1];

    // Lantern 2 at (20, -10)
    lanterns[2].x = 20.0f;
    lanterns[2].z = -10.0f;
    int ix2 = (int)((lanterns[2].x + halfSize) / CELL_SIZE);
    int iz2 = (int)((lanterns[2].z + halfSize) / CELL_SIZE);
    lanterns[2].y = terrainHeights[ix2][iz2];
}

void drawGrassTuft(float x, float y, float z, float size, float cameraAngleY)
{
    glPushMatrix();
    glTranslatef(x, y, z);

    // Rotate to face camera on Y axis
    glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);

    // Set green color
    glColor3f(0.1f, 0.7f, 0.1f);

    float halfSize = size / 2.0f;

    // Draw two quads crossing each other (cross billboard)
    glBegin(GL_QUADS);
    
    // First quad
    glVertex3f(-halfSize, 0.0f, 0.0f);
    glVertex3f(halfSize, 0.0f, 0.0f);
    glVertex3f(halfSize, size, 0.0f);
    glVertex3f(-halfSize, size, 0.0f);

    // Second quad perpendicular
    glVertex3f(0.0f, 0.0f, -halfSize);
    glVertex3f(0.0f, 0.0f, halfSize);
    glVertex3f(0.0f, size, halfSize);
    glVertex3f(0.0f, size, -halfSize);

    glEnd();

    glPopMatrix();
}

void drawBush(float x, float y, float z, float radius)
{
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    glPushMatrix();
    glTranslatef(x, y, z);

    // Draw multi-layered bush for more realistic appearance
    // Bottom layer - darker green
    glColor3f(0.0f, 0.45f, 0.0f);
    gluSphere(quad, radius, 12, 10);

    // Middle layer - medium green, slightly offset
    glPushMatrix();
    glTranslatef(0.0f, radius * 0.3f, 0.0f);
    glColor3f(0.1f, 0.55f, 0.1f);
    gluSphere(quad, radius * 0.8f, 12, 10);
    glPopMatrix();

    // Top layer - lighter green for highlights
    glPushMatrix();
    glTranslatef(0.0f, radius * 0.5f, 0.0f);
    glColor3f(0.2f, 0.65f, 0.2f);
    gluSphere(quad, radius * 0.6f, 12, 10);
    glPopMatrix();

    glPopMatrix();

    gluDeleteQuadric(quad);
}

void drawRock(float x, float y, float z, float scale)
{
    glPushMatrix();
    glTranslatef(x, y, z);

    // Use position-based hash for consistent but varied appearance (no srand to avoid affecting rain)
    unsigned int seed = (unsigned int)(x * 1000 + z * 1000);
    
    // Fixed rotation based on position (not random each frame)
    float angleY = (float)((seed % 360));
    float angleX = (float)(((seed * 7) / 10) % 30) - 15.0f; // -15 to +15 degrees
    float angleZ = (float)(((seed * 13) / 20) % 30) - 15.0f;
    
    glRotatef(angleY, 0, 1, 0);
    glRotatef(angleX, 1, 0, 0);
    glRotatef(angleZ, 0, 0, 1);

    // More irregular scaling for natural rock shapes
    float scaleX = scale * (0.8f + ((seed * 17) % 40) / 100.0f); // 0.8 to 1.2
    float scaleY = scale * (0.5f + ((seed * 23) % 30) / 100.0f); // 0.5 to 0.8
    float scaleZ = scale * (0.7f + ((seed * 31) % 50) / 100.0f); // 0.7 to 1.2
    glScalef(scaleX, scaleY, scaleZ);

    // Color variation - different shades of gray/brown for realism
    float colorVar = ((seed * 11) % 20) / 100.0f; // 0.0 to 0.2 variation
    float baseGray = 0.35f + colorVar;
    float brownTint = 0.05f + ((seed * 19) % 10) / 200.0f; // Slight brown tint
    
    // Draw irregular rock using multiple overlapping shapes
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    
    // Main rock body - slightly flattened sphere
    glColor3f(baseGray, baseGray - brownTint * 0.5f, baseGray - brownTint);
    glPushMatrix();
    glScalef(1.0f, 0.7f, 1.0f);
    gluSphere(quad, 0.5f, 10, 8); // Low poly for performance
    glPopMatrix();
    
    // Add bumps/irregularities with smaller spheres
    glColor3f(baseGray + 0.05f, baseGray, baseGray - brownTint * 0.3f);
    
    // Bump 1
    glPushMatrix();
    glTranslatef(0.25f, 0.1f, 0.15f);
    gluSphere(quad, 0.25f, 8, 6);
    glPopMatrix();
    
    // Bump 2
    glPushMatrix();
    glTranslatef(-0.2f, 0.05f, -0.2f);
    gluSphere(quad, 0.2f, 8, 6);
    glPopMatrix();
    
    // Bump 3 (smaller)
    glPushMatrix();
    glTranslatef(0.1f, 0.15f, -0.25f);
    glColor3f(baseGray + 0.1f, baseGray + 0.05f, baseGray);
    gluSphere(quad, 0.15f, 6, 5);
    glPopMatrix();
    
    // Add darker crevices/shadows with small dark spheres
    glColor3f(baseGray - 0.15f, baseGray - 0.15f, baseGray - 0.1f);
    glPushMatrix();
    glTranslatef(-0.15f, -0.1f, 0.1f);
    gluSphere(quad, 0.12f, 6, 5);
    glPopMatrix();
    
    gluDeleteQuadric(quad);
    
    glPopMatrix();
}

void generateBushPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_BUSHES)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);

        if(ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if(y > WATER_LEVEL + 1.0f) // position is above water
            {
                bushPositions[count].x = x;
                bushPositions[count].y = y;
                bushPositions[count].z = z;
                count++;
            }
        }
    }
}

void generateRockPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_ROCKS)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);

        if(ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if(y > WATER_LEVEL + 1.0f)
            {
                rockPositions[count].x = x;
                rockPositions[count].y = y;
                rockPositions[count].z = z;
                count++;
            }
        }
    }
}

void generateGrassPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_GRASS)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);

        if (ix >= 0 && ix < TERRAIN_SIZE && iz >=0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if (y > WATER_LEVEL + 1.0f) {
                grassPositions[count].x = x;
                grassPositions[count].y = y;
                grassPositions[count].z = z;
                count++;
            }
        }
    }
}

void drawVegetation(float cameraAngleY)
{
    glEnable(GL_COLOR_MATERIAL);
    
    // Draw grass
    //for(int i = 0; i < NUM_GRASS; i++)
        //drawGrassTuft(grassPositions[i].x, grassPositions[i].y, grassPositions[i].z, 0.5f, cameraAngleY);

    // Draw bushes
    for(int i = 0; i < NUM_BUSHES; i++)
        drawBush(bushPositions[i].x, bushPositions[i].y, bushPositions[i].z, 0.6f);

    // Draw rocks
    for(int i = 0; i < NUM_ROCKS; i++)
        drawRock(rockPositions[i].x, rockPositions[i].y, rockPositions[i].z, 0.7f);

    // Batch render all pine trees in a single optimized pass
    drawPineTreesBatched();
    
    // Draw other tree types
    //for(int i = 0; i < NUM_OAK_TREES; i++)
        //drawOakTree(oakPositions[i].x, oakPositions[i].y, oakPositions[i].z);
    
    //for(int i = 0; i < NUM_BIRCH_TREES; i++)
        //drawBirchTree(birchPositions[i].x, birchPositions[i].y, birchPositions[i].z);
    
    //for(int i = 0; i < NUM_WILLOW_TREES; i++)
        //drawWillowTree(willowPositions[i].x, willowPositions[i].y, willowPositions[i].z);

    glDisable(GL_COLOR_MATERIAL);
}

void drawLantern(float x, float y, float z)
{
    GLfloat emission[] = {0.8f, 0.6f, 0.2f, 1.0f}; // warm glowing color
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};

    glPushMatrix();
    glTranslatef(x, y, z);

    // Set emissive material so lantern looks like it emits light itself
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);

    // Draw lantern geometry: cylinder (base), cube (top), or any shape you prefer
    drawCylinder(0.2f, 1.0f); 
    glTranslatef(0.0f, 1.0f, 0.0f); 
    drawCube(0.4f);

    // Reset emission so other objects aren't affected
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);

    glPopMatrix();
}

// Procedurally generate lantern positions like trees
void generateLanterns(int numLanterns, Lantern positions[])
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    for (int i = 0; i < numLanterns; ++i) {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int gridX = (int)((x + halfSize) / CELL_SIZE);
        int gridZ = (int)((z + halfSize) / CELL_SIZE);
        if (gridX >= 0 && gridX < TERRAIN_SIZE && gridZ >= 0 && gridZ < TERRAIN_SIZE) {
            float y = terrainHeights[gridX][gridZ];
            if (y > WATER_LEVEL + 1.0f) { // avoid water
                positions[i].x = x;
                positions[i].y = y;
                positions[i].z = z;
            } else {
                // retry or adjust position for valid placement
                --i;
            }
        } else {
            --i;
        }
    }
}

void drawLanterns(Lantern positions[], int count)
{
    for (int i = 0; i < count; ++i) {
        drawLantern(positions[i].x, positions[i].y, positions[i].z);
    }
}

void drawCube(float s)
{
    float half = s / 2.0f;

    glBegin(GL_QUADS);
    // Front face
    glNormal3f(0, 0, 1);
    glVertex3f(-half, 0, half);
    glVertex3f(half, 0, half);
    glVertex3f(half, s, half);
    glVertex3f(-half, s, half);

    // Back face
    glNormal3f(0, 0, -1);
    glVertex3f(-half, 0, -half);
    glVertex3f(-half, s, -half);
    glVertex3f(half, s, -half);
    glVertex3f(half, 0, -half);

    // Left face
    glNormal3f(-1, 0, 0);
    glVertex3f(-half, 0, -half);
    glVertex3f(-half, 0, half);
    glVertex3f(-half, s, half);
    glVertex3f(-half, s, -half);

    // Right face
    glNormal3f(1, 0, 0);
    glVertex3f(half, 0, -half);
    glVertex3f(half, s, -half);
    glVertex3f(half, s, half);
    glVertex3f(half, 0, half);

    // Top face
    glNormal3f(0, 1, 0);
    glVertex3f(-half, s, half);
    glVertex3f(half, s, half);
    glVertex3f(half, s, -half);
    glVertex3f(-half, s, -half);

    // Bottom face
    glNormal3f(0, -1, 0);
    glVertex3f(-half, 0, half);
    glVertex3f(-half, 0, -half);
    glVertex3f(half, 0, -half);
    glVertex3f(half, 0, half);
    glEnd();
}

void drawCone(float baseRadius, float height)
{
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Cone: top radius = 0
    gluCylinder(quad, baseRadius, 0.0f, height, 20, 4);

    gluDeleteQuadric(quad);
}

// Helper function to draw a cone manually for batching
void drawConeManual(float baseRadius, float height, int segments)
{
    float angleStep = 2.0f * 3.14159f / segments;
    
    // Draw cone sides as triangles
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < segments; i++)
    {
        float angle1 = i * angleStep;
        float angle2 = (i + 1) * angleStep;
        
        float x1 = baseRadius * cosf(angle1);
        float z1 = baseRadius * sinf(angle1);
        float x2 = baseRadius * cosf(angle2);
        float z2 = baseRadius * sinf(angle2);
        
        // Calculate normal for this triangle
        float nx = (x1 + x2) * 0.5f;
        float ny = baseRadius;
        float nz = (z1 + z2) * 0.5f;
        float len = sqrtf(nx*nx + ny*ny + nz*nz);
        if (len > 0.0f) {
            nx /= len; ny /= len; nz /= len;
        }
        
        glNormal3f(nx, ny, nz);
        glVertex3f(x1, 0.0f, z1);
        glVertex3f(x2, 0.0f, z2);
        glVertex3f(0.0f, height, 0.0f);
    }
    glEnd();
    
    // Draw base cap
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    for (int i = segments; i >= 0; i--)
    {
        float angle = i * angleStep;
        float x = baseRadius * cosf(angle);
        float z = baseRadius * sinf(angle);
        glVertex3f(x, 0.0f, z);
    }
    glEnd();
}

// OPTIMIZED: Batch render all pine trees in minimal draw calls
void drawPineTreesBatched()
{
    if (NUM_PINE_TREES == 0) return;
    
    glEnable(GL_COLOR_MATERIAL);
    
    // Fixed dimensions
    const float trunkHeight = 1.1f;
    const float trunkRadius = 0.17f;
    const float foliageHeight = 0.9f;
    const float foliageRadius = 0.8f;
    const float spacing = 0.55f;
    const int segments = 8; // Lower poly for performance
    
    // Batch render all trunks
    glColor3f(0.50f, 0.25f, 0.07f);
    for (int i = 0; i < NUM_PINE_TREES; i++)
    {
        glPushMatrix();
        glTranslatef(pinePositions[i].x, pinePositions[i].y, pinePositions[i].z);
        
        // Draw trunk as cylinder (using quads for simplicity)
        float angleStep = 2.0f * 3.14159f / segments;
        glBegin(GL_QUADS);
        for (int j = 0; j < segments; j++)
        {
            float angle1 = j * angleStep;
            float angle2 = (j + 1) * angleStep;
            
            float x1 = trunkRadius * cosf(angle1);
            float z1 = trunkRadius * sinf(angle1);
            float x2 = trunkRadius * cosf(angle2);
            float z2 = trunkRadius * sinf(angle2);
            
            glNormal3f(cosf(angle1), 0.0f, sinf(angle1));
            glVertex3f(x1, 0.0f, z1);
            glVertex3f(x1, trunkHeight, z1);
            glNormal3f(cosf(angle2), 0.0f, sinf(angle2));
            glVertex3f(x2, trunkHeight, z2);
            glVertex3f(x2, 0.0f, z2);
        }
        glEnd();
        
        glPopMatrix();
    }
    
    // Batch render all foliage layers
    // Layer 1 - Bottom cone (darkest green)
    glColor3f(0.0f, 0.4f, 0.0f);
    for (int i = 0; i < NUM_PINE_TREES; i++)
    {
        glPushMatrix();
        glTranslatef(pinePositions[i].x, pinePositions[i].y + trunkHeight, pinePositions[i].z);
        drawConeManual(foliageRadius, foliageHeight, segments);
        glPopMatrix();
    }
    
    // Layer 2 - Second cone (medium dark green)
    glColor3f(0.05f, 0.5f, 0.05f);
    for (int i = 0; i < NUM_PINE_TREES; i++)
    {
        glPushMatrix();
        glTranslatef(pinePositions[i].x, pinePositions[i].y + trunkHeight + spacing, pinePositions[i].z);
        drawConeManual(foliageRadius * 0.75f, foliageHeight, segments);
        glPopMatrix();
    }
    
    // Layer 3 - Third cone (medium green)
    glColor3f(0.1f, 0.55f, 0.1f);
    for (int i = 0; i < NUM_PINE_TREES; i++)
    {
        glPushMatrix();
        glTranslatef(pinePositions[i].x, pinePositions[i].y + trunkHeight + spacing * 2, pinePositions[i].z);
        drawConeManual(foliageRadius * 0.55f, foliageHeight, segments);
        glPopMatrix();
    }
    
    // Layer 4 - Top cone (lightest green)
    glColor3f(0.2f, 0.65f, 0.2f);
    for (int i = 0; i < NUM_PINE_TREES; i++)
    {
        glPushMatrix();
        glTranslatef(pinePositions[i].x, pinePositions[i].y + trunkHeight + spacing * 3, pinePositions[i].z);
        drawConeManual(foliageRadius * 0.35f, foliageHeight, segments);
        glPopMatrix();
    }
    
    glDisable(GL_COLOR_MATERIAL);
}

void drawPineTree(float x, float y, float z)
{
    glPushMatrix();

    glEnable(GL_COLOR_MATERIAL);

    glTranslatef(x, y, z);

    // Fixed dimensions - no random variation to prevent flickering
    float trunkHeight = 1.1f;
    float trunkRadius = 0.17f;

    // Draw trunk - brown cylinder
    glColor3f(0.50f, 0.25f, 0.07f);
    drawCylinder(trunkRadius, trunkHeight);

    // Draw foliage - 4 stacked green cones with color variation
    float foliageHeight = 0.9f;
    float foliageRadius = 0.8f;
    float spacing = 0.55f;

    // Bottom cone - darkest green
    glTranslatef(0, trunkHeight, 0);
    glColor3f(0.0f, 0.4f, 0.0f);
    drawCone(foliageRadius, foliageHeight);

    // Second cone - medium dark green
    glTranslatef(0, spacing, 0);
    glColor3f(0.05f, 0.5f, 0.05f);
    drawCone(foliageRadius * 0.75f, foliageHeight);

    // Third cone - medium green
    glTranslatef(0, spacing, 0);
    glColor3f(0.1f, 0.55f, 0.1f);
    drawCone(foliageRadius * 0.55f, foliageHeight);

    // Top cone - lightest green (sunlit)
    glTranslatef(0, spacing, 0);
    glColor3f(0.2f, 0.65f, 0.2f);
    drawCone(foliageRadius * 0.35f, foliageHeight);

    glDisable(GL_COLOR_MATERIAL);

    glPopMatrix();
}

void drawTrees()
{
    glEnable(GL_COLOR_MATERIAL);

    for(int i = 0; i < TERRAIN_SIZE; i += 10) // every 8th grid point
    {
        for(int j = 0; j < TERRAIN_SIZE; j += 15)
        {
            float height = terrainHeights[i][j];
            if(height > WATER_LEVEL + 2.0f) // Draw only on higher ground
            {
                float x = i * CELL_SIZE - TERRAIN_SIZE * CELL_SIZE / 2.0f;
                float y = height;
                float z = j * CELL_SIZE - TERRAIN_SIZE * CELL_SIZE / 2.0f;

                drawTree(x, y, z);
            }
        }
    }
    glDisable(GL_COLOR_MATERIAL);
}

void drawCylinder(float radius, float height)
{
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Draw cylinder with base radius = radius, top radius = radius, height = height
    gluCylinder(quad, radius, radius, height, 20, 4);

    gluDeleteQuadric(quad);
}

// Create and draw a basic tree at position (x, y, z)
void drawTree(float x, float y, float z)
{
    GLUquadric *quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    glPushMatrix();
    glTranslatef(x, y, z);

    // Rotate cylinder/cone to point upwards along Y axis
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    
    // Fixed dimensions - no random variation to prevent flickering
    float trunkHeight = 1.15f;
    float trunkRadius = 0.22f;
    float canopySize = 0.8f;
    
    // Draw trunk (brown cylinder with slight taper)
    glColor3f(0.45f, 0.25f, 0.07f);
    gluCylinder(quad, trunkRadius, trunkRadius * 0.9f, trunkHeight, 16, 4);

    // Move to top of trunk
    glTranslatef(0, 0, trunkHeight);

    // Draw multi-layered canopy for fuller appearance
    // Bottom layer - darkest
    glColor3f(0.0f, 0.5f, 0.0f);
    gluCylinder(quad, canopySize, 0.0f, 1.2f, 16, 4);
    
    // Middle layer - medium green
    glTranslatef(0, 0, 0.4f);
    glColor3f(0.1f, 0.6f, 0.1f);
    gluCylinder(quad, canopySize * 0.8f, 0.0f, 1.0f, 16, 4);
    
    // Top layer - lightest (sunlit)
    glTranslatef(0, 0, 0.4f);
    glColor3f(0.2f, 0.7f, 0.2f);
    gluCylinder(quad, canopySize * 0.6f, 0.0f, 0.8f, 16, 4);

    glPopMatrix();
    
    glColor3f(1.0f, 1.0f, 1.0f);

    gluDeleteQuadric(quad);
}

// Oak Tree - Broad, rounded canopy
void drawOakTree(float x, float y, float z)
{
    GLUquadric *quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    glEnable(GL_COLOR_MATERIAL);

    glPushMatrix();
    glTranslatef(x, y, z);

    // Thick trunk
    glColor3f(0.35f, 0.25f, 0.15f); // Dark brown
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.25f, 0.3f, 1.3f, 12, 4); // Thicker at base

    // Broad, rounded canopy using spheres
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    
    // Main canopy - large sphere
    glPushMatrix();
    glTranslatef(0.0f, 1.5f, 0.0f);
    glColor3f(0.1f, 0.5f, 0.1f); // Medium green
    gluSphere(quad, 1.2f, 12, 10);
    glPopMatrix();
    
    // Top highlight
    glPushMatrix();
    glTranslatef(0.0f, 2.0f, 0.0f);
    glColor3f(0.2f, 0.6f, 0.2f); // Lighter green
    gluSphere(quad, 0.8f, 10, 8);
    glPopMatrix();
    
    // Side bulges for fuller appearance
    glPushMatrix();
    glTranslatef(0.6f, 1.3f, 0.0f);
    glColor3f(0.05f, 0.45f, 0.05f);
    gluSphere(quad, 0.7f, 10, 8);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(-0.6f, 1.3f, 0.0f);
    glColor3f(0.05f, 0.45f, 0.05f);
    gluSphere(quad, 0.7f, 10, 8);
    glPopMatrix();

    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
    gluDeleteQuadric(quad);
}

// Birch Tree - Tall, slender with white bark
void drawBirchTree(float x, float y, float z)
{
    GLUquadric *quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    glEnable(GL_COLOR_MATERIAL);

    glPushMatrix();
    glTranslatef(x, y, z);

    // White/pale trunk with dark marks
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    
    // Main trunk - white
    glColor3f(0.9f, 0.9f, 0.85f); // Pale white
    gluCylinder(quad, 0.15f, 0.12f, 1.8f, 12, 4); // Tall and thin
    
    // Dark bands (birch characteristic)
    glColor3f(0.2f, 0.2f, 0.2f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.5f);
    gluCylinder(quad, 0.16f, 0.16f, 0.1f, 12, 1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 1.2f);
    gluCylinder(quad, 0.13f, 0.13f, 0.08f, 12, 1);
    glPopMatrix();

    // Small, delicate canopy
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    
    glPushMatrix();
    glTranslatef(0.0f, 1.8f, 0.0f);
    glColor3f(0.3f, 0.7f, 0.3f); // Light green
    gluSphere(quad, 0.6f, 10, 8);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.0f, 2.2f, 0.0f);
    glColor3f(0.4f, 0.8f, 0.4f); // Lighter green
    gluSphere(quad, 0.4f, 8, 6);
    glPopMatrix();

    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
    gluDeleteQuadric(quad);
}

// Willow Tree - Drooping branches
void drawWillowTree(float x, float y, float z)
{
    GLUquadric *quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    glEnable(GL_COLOR_MATERIAL);

    glPushMatrix();
    glTranslatef(x, y, z);

    // Thick, gnarled trunk
    glColor3f(0.4f, 0.3f, 0.2f); // Gray-brown
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.3f, 0.35f, 1.0f, 12, 4);

    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    
    // Main canopy - wide and drooping
    glPushMatrix();
    glTranslatef(0.0f, 1.2f, 0.0f);
    glColor3f(0.2f, 0.6f, 0.2f); // Yellow-green
    glScalef(1.5f, 0.8f, 1.5f); // Flatten vertically, widen horizontally
    gluSphere(quad, 1.0f, 12, 10);
    glPopMatrix();
    
    // Drooping branches (elongated downward spheres)
    for(int i = 0; i < 6; i++)
    {
        float angle = i * 60.0f; // 6 branches around
        float rad = angle * 3.14159f / 180.0f;
        float offsetX = 0.8f * cosf(rad);
        float offsetZ = 0.8f * sinf(rad);
        
        glPushMatrix();
        glTranslatef(offsetX, 0.8f, offsetZ);
        glColor3f(0.15f, 0.55f, 0.15f);
        glScalef(0.3f, 1.2f, 0.3f); // Elongate downward
        gluSphere(quad, 0.5f, 8, 8);
        glPopMatrix();
    }

    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
    gluDeleteQuadric(quad);
}

// Generate positions for oak trees
void generateOakPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_OAK_TREES)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);
        if (ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if(y > WATER_LEVEL + 1.5f) // Oak trees on higher ground
            {
                oakPositions[count].x = x;
                oakPositions[count].y = y;
                oakPositions[count].z = z;
                count++;
            }
        }
    }
}

// Generate positions for birch trees
void generateBirchPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_BIRCH_TREES)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);
        if (ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if(y > WATER_LEVEL + 1.0f && y < MAX_HEIGHT - 10.0f) // Mid-elevation
            {
                birchPositions[count].x = x;
                birchPositions[count].y = y;
                birchPositions[count].z = z;
                count++;
            }
        }
    }
}

// Generate positions for willow trees
void generateWillowPositions()
{
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    while (count < NUM_WILLOW_TREES)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);
        if (ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if(y > WATER_LEVEL + 0.5f && y < WATER_LEVEL + 3.0f) // Near water
            {
                willowPositions[count].x = x;
                willowPositions[count].y = y;
                willowPositions[count].z = z;
                count++;
            }
        }
    }
}

void scene1_setupFog()
{
    // Enable fog
    glEnable(GL_FOG);
    
    // Set fog color to match night atmosphere - dark bluish gray
    GLfloat fogColor[] = {0.05f, 0.08f, 0.15f, 1.0f}; // Dark bluish fog
    
    // Configure fog parameters
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);        // Linear fog for smooth distance falloff
    glFogf(GL_FOG_START, -200.0f);          // Fog starts at distance 30
    glFogf(GL_FOG_END, 200.0f);           // Fog completely obscures at distance 150
    glFogf(GL_FOG_DENSITY, 0.02f);        // Fog density (used for EXP modes)
    glHint(GL_FOG_HINT, GL_NICEST);       // Best quality fog rendering
}

// Smooth interpolation function (easing)
float scene1_smoothStep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

void scene1_updateCameraAnimation(float deltaTime) {
    if (scene1_animationComplete) {
        return; // Animation finished
    }
    
    // Update animation time
    scene1_cameraAnimationTime += deltaTime;
    
    // Calculate animation progress (0.0 to 1.0)
    float progress = scene1_cameraAnimationTime / scene1_animationDuration;
    
    if (progress >= 1.0f) {
        // Animation complete
        progress = 1.0f;
        scene1_animationComplete = true;
    }
    
    // Apply smooth easing
    float smoothProgress = scene1_smoothStep(progress);
    
    // Interpolate camera position
    scene1_cameraX = scene1_initialCameraX + (scene1_finalCameraX - scene1_initialCameraX) * smoothProgress;
    scene1_cameraY = scene1_initialCameraY + (scene1_finalCameraY - scene1_initialCameraY) * smoothProgress;
    scene1_cameraZ = scene1_initialCameraZ + (scene1_finalCameraZ - scene1_initialCameraZ) * smoothProgress;
    
    // Three-phase animation: terrain -> moon -> final position
    if (progress < 0.4f) {
        // Phase 1: Look at terrain (0-40%)
        float terrainProgress = progress / 0.4f;
        scene1_lookAtX = -15.0f + (30.0f * terrainProgress); // Sweep across terrain
        scene1_lookAtY = 5.0f + (5.0f * terrainProgress);    // Look at terrain level
        scene1_lookAtZ = -5.0f + (10.0f * terrainProgress);
        scene1_pitch = -15.0f + (10.0f * terrainProgress);   // Slight downward tilt
        scene1_yaw = 20.0f - (15.0f * terrainProgress);      // Rotate toward center
    } else if (progress < 0.8f) {
        // Phase 2: Look at moon (40-80%)
        float moonProgress = (progress - 0.4f) / 0.4f;
        // Calculate direction to moon from current camera position
        float currentCamX = scene1_initialCameraX + (scene1_finalCameraX - scene1_initialCameraX) * smoothProgress;
        float currentCamY = scene1_initialCameraY + (scene1_finalCameraY - scene1_initialCameraY) * smoothProgress;
        float currentCamZ = scene1_initialCameraZ + (scene1_finalCameraZ - scene1_initialCameraZ) * smoothProgress;
        
        // Look directly at moon
        scene1_lookAtX = scene1_moonX;
        scene1_lookAtY = scene1_moonY;
        scene1_lookAtZ = scene1_moonZ;
        
        // Calculate pitch and yaw to look at moon
        float dx = scene1_moonX - currentCamX;
        float dy = scene1_moonY - currentCamY;
        float dz = scene1_moonZ - currentCamZ;
        float distance = sqrtf(dx*dx + dz*dz);
        
        scene1_pitch = atan2f(dy, distance) * (180.0f / 3.14159f); // Look up at moon
        scene1_yaw = atan2f(dx, -dz) * (180.0f / 3.14159f);        // Turn toward moon
    } else {
        // Phase 3: Transition to final position (80-100%)
        float finalProgress = (progress - 0.8f) / 0.2f;
        scene1_lookAtX = scene1_moonX + (-scene1_moonX * finalProgress); // Move to final lookAt
        scene1_lookAtY = scene1_moonY + (-scene1_moonY * finalProgress);
        scene1_lookAtZ = scene1_moonZ + (-scene1_moonZ * finalProgress);
        scene1_pitch = scene1_pitch * (1.0f - finalProgress);              // Return to level
        scene1_yaw = scene1_yaw * (1.0f - finalProgress);                  // Return to forward
    }
}

void scene1_drawMoon()
{
    // Disable fog for moon so it remains clearly visible
    glDisable(GL_FOG);
    glDisable(GL_COLOR_MATERIAL);
    // Use white color to let texture show through
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Create a quadric object to draw sphere
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Check if moon texture is loaded, if not use a fallback color
    if (scene1_moonTextureID != 0) {
        // Enable texturing and bind the moon texture
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, scene1_moonTextureID);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        
        // Set texture parameters for better quality
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        
        // Use white color to let texture show through
        glColor3f(1.0f, 1.0f, 1.0f);
    } else {
        // Fallback: render moon as pale yellow/white sphere without texture
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.95f, 0.95f, 0.8f); // Pale yellowish-white moon color
    }

    // Set emission to give the moon a glowing effect
    GLfloat emission[] = {0.6f, 0.6f, 0.5f, 1.0f}; // Soft bluish-white glow
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);

    // Draw the textured sphere at the moon's position
    glPushMatrix();
        glTranslatef(scene1_moonX, scene1_moonY, scene1_moonZ);
        gluSphere(quad, scene1_moonRadius, 36, 36);
    glPopMatrix();

    // Reset emission to zero for other objects
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);

    // Disable texturing for following draws
    glDisable(GL_TEXTURE_2D);

    // Optional: Draw a soft glow halo around moon using blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
        glTranslatef(scene1_moonX, scene1_moonY, scene1_moonZ);
        glColor4f(0.8f, 0.8f, 0.9f, 0.1f); // Soft bluish-white with transparency
        gluSphere(quad, scene1_moonRadius * 1.2f, 36, 36);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);  // Reset color
    glPopMatrix();

    glDisable(GL_BLEND);
    
    // Re-enable fog after drawing moon
    glEnable(GL_FOG);
    glEnable(GL_COLOR_MATERIAL);

    // Clean up quadric object
    gluDeleteQuadric(quad);
}

// Call once during initialization
void scene1_initGrassField()
{
    srand((unsigned int)time(NULL));
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    
    while (count < S1_NUM_GRASS_BLADES)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);
        
        if (ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if (y > WATER_LEVEL + 0.5f && y < MAX_HEIGHT - 5.0f) // Across most terrain, except peaks and water
            {
                grassField[count].x = x;
                grassField[count].z = z;
                grassField[count].swayOffset = ((float)rand() / RAND_MAX) * 3.1415926f * 2.0f;
                count++;
            }
        }
    }
}

void scene1_initFlowerField()
{
    srand((unsigned int)time(NULL) + 12345); // Different seed from grass
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    int count = 0;
    
    while (count < S1_NUM_FLOWERS)
    {
        float x = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        float z = ((float)rand() / RAND_MAX) * TERRAIN_SIZE * CELL_SIZE - halfSize;
        int ix = (int)((x + halfSize) / CELL_SIZE);
        int iz = (int)((z + halfSize) / CELL_SIZE);
        
        if (ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            if (y > WATER_LEVEL + 1.0f && y < WATER_LEVEL + 12.0f) // On mid-level ground
            {
                flowerField[count].x = x;
                flowerField[count].z = z;
                flowerField[count].swayOffset = ((float)rand() / RAND_MAX) * 6.28319f;
                count++;
            }
        }
    }
}

// Draw a single grass blade
void scene1_drawGrassBlade()
{
    glEnable(GL_COLOR_MATERIAL);
    //glColor3f(0.0f, 0.8f, 0.0f); // Bright green

    glPushMatrix();

    // Optional: translate, rotate or scale here if needed

    // Draw isosceles triangle for blade
    glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 0.0f, 1.0f);

    // Base dark green
    glColor3f(0.1f, 0.4f, 0.1f);
    glVertex3f(-0.05f, 0.0f, 0.0f);
    glVertex3f(0.05f, 0.0f, 0.0f);

    // Tip light green
    glColor3f(0.5f, 0.9f, 0.4f);
    glVertex3f(0.0f, 0.8f, 0.0f);
    
    glEnd();

    glDisable(GL_COLOR_MATERIAL);
    glPopMatrix();
}

// OPTIMIZED: Batched rendering - single draw call for all grass blades
// Significantly reduces CPU overhead and improves GPU utilization
void scene1_drawGrassField()
{
    glEnable(GL_COLOR_MATERIAL);
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    
    // Single draw call for ALL grass blades - massive performance improvement
    glBegin(GL_TRIANGLES);
    
    for (int i = 0; i < S1_NUM_GRASS_BLADES; i++)
    {
        // Get terrain height at grass position
        int ix = (int)((grassField[i].x + halfSize) / CELL_SIZE);
        int iz = (int)((grassField[i].z + halfSize) / CELL_SIZE);
        
        if (ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            float posX = grassField[i].x;
            float posZ = grassField[i].z;
            
            // Calculate sway animation
            float swayAngle = 10.0f * sin(grassAnimationAngle + grassField[i].swayOffset);
            float swayRad = swayAngle * 3.14159f / 180.0f;
            float cosS = cos(swayRad);
            float sinS = sin(swayRad);
            
            // Grass blade vertices (isosceles triangle)
            // Base vertices (bottom left and right)
            float v1x = -0.05f;
            float v1y = 0.0f;
            float v2x = 0.05f;
            float v2y = 0.0f;
            // Tip vertex (top center)
            float v3x = 0.0f;
            float v3y = 0.8f;
            
            // Apply rotation (around Z axis) and translation
            // Rotated vertex 1
            float rv1x = v1x * cosS - v1y * sinS;
            float rv1y = v1x * sinS + v1y * cosS;
            // Rotated vertex 2
            float rv2x = v2x * cosS - v2y * sinS;
            float rv2y = v2x * sinS + v2y * cosS;
            // Rotated vertex 3
            float rv3x = v3x * cosS - v3y * sinS;
            float rv3y = v3x * sinS + v3y * cosS;
            
            // Set normal for lighting
            glNormal3f(0.0f, 0.0f, 1.0f);
            
            // Vertex 1 (base left - dark green)
            glColor3f(0.1f, 0.4f, 0.1f);
            glVertex3f(posX + rv1x, y + rv1y, posZ);
            
            // Vertex 2 (base right - dark green)
            glColor3f(0.1f, 0.4f, 0.1f);
            glVertex3f(posX + rv2x, y + rv2y, posZ);
            
            // Vertex 3 (tip - light green)
            glColor3f(0.5f, 0.9f, 0.4f);
            glVertex3f(posX + rv3x, y + rv3y, posZ);
        }
    }
    
    glEnd();
    glDisable(GL_COLOR_MATERIAL);
}

// OPTIMIZED: Batched rendering for flowers - single draw call
void scene1_drawFlowerField()
{
    glEnable(GL_COLOR_MATERIAL);
    float halfSize = TERRAIN_SIZE * CELL_SIZE / 2.0f;
    
    // Batch all flower petals in one draw call
    glBegin(GL_TRIANGLES);
    
    for (int i = 0; i < S1_NUM_FLOWERS; i++)
    {
        // Get terrain height at flower position
        int ix = (int)((flowerField[i].x + halfSize) / CELL_SIZE);
        int iz = (int)((flowerField[i].z + halfSize) / CELL_SIZE);
        
        if (ix >= 0 && ix < TERRAIN_SIZE && iz >= 0 && iz < TERRAIN_SIZE)
        {
            float y = terrainHeights[ix][iz];
            float posX = flowerField[i].x;
            float posY = y + 0.5f;
            float posZ = flowerField[i].z;
            
            // Calculate sway animation
            float swayAngle = 8.0f * sin(grassAnimationAngle + flowerField[i].swayOffset);
            float swayRad = swayAngle * 3.14159f / 180.0f;
            float cosS = cos(swayRad);
            float sinS = sin(swayRad);
            
            // Draw stem first (scaled quad as two triangles)
            // Stem dimensions: width=0.03, height=0.35, centered at y=-0.175
            float stemWidth = 0.03f;
            float stemHeight = 0.35f;
            float stemCenterY = -0.175f;
            
            // Stem quad vertices (before rotation)
            float s1x = -stemWidth * 0.5f;
            float s1y = stemCenterY - stemHeight * 0.5f;
            float s2x = stemWidth * 0.5f;
            float s2y = stemCenterY - stemHeight * 0.5f;
            float s3x = stemWidth * 0.5f;
            float s3y = stemCenterY + stemHeight * 0.5f;
            float s4x = -stemWidth * 0.5f;
            float s4y = stemCenterY + stemHeight * 0.5f;
            
            // Apply sway to stem vertices
            float ss1x = s1x * cosS - s1y * sinS;
            float ss1y = s1x * sinS + s1y * cosS;
            float ss2x = s2x * cosS - s2y * sinS;
            float ss2y = s2x * sinS + s2y * cosS;
            float ss3x = s3x * cosS - s3y * sinS;
            float ss3y = s3x * sinS + s3y * cosS;
            float ss4x = s4x * cosS - s4y * sinS;
            float ss4y = s4x * sinS + s4y * cosS;
            
            // Draw stem as two triangles (quad)
            glColor3f(0.13f, 0.55f, 0.13f); // Dark green
            glNormal3f(0.0f, 0.0f, 1.0f);
            
            // First triangle (bottom-left, bottom-right, top-right)
            glVertex3f(posX + ss1x, posY + ss1y, posZ);
            glVertex3f(posX + ss2x, posY + ss2y, posZ);
            glVertex3f(posX + ss3x, posY + ss3y, posZ);
            
            // Second triangle (bottom-left, top-right, top-left)
            glVertex3f(posX + ss1x, posY + ss1y, posZ);
            glVertex3f(posX + ss3x, posY + ss3y, posZ);
            glVertex3f(posX + ss4x, posY + ss4y, posZ);
            
            // Draw 7 petals around center
            int numPetals = 7;
            for (int p = 0; p < numPetals; p++)
            {
                float angle = p * (360.0f / numPetals);
                float angleRad = angle * 3.14159f / 180.0f;
                float cosA = cos(angleRad);
                float sinA = sin(angleRad);
                
                // Petal as triangle pointing outward
                // Scale: width=0.08, height=0.30
                float v1x = 0.0f;
                float v1y = 0.5f * 0.30f;  // tip
                float v2x = -0.4f * 0.08f;
                float v2y = -0.5f * 0.30f; // base left
                float v3x = 0.4f * 0.08f;
                float v3y = -0.5f * 0.30f; // base right
                
                // Apply petal rotation
                float pv1x = v1x * cosA - v1y * sinA;
                float pv1y = v1x * sinA + v1y * cosA;
                float pv2x = v2x * cosA - v2y * sinA;
                float pv2y = v2x * sinA + v2y * cosA;
                float pv3x = v3x * cosA - v3y * sinA;
                float pv3y = v3x * sinA + v3y * cosA;
                
                // Move petal away from center
                pv1y += 0.15f;
                pv2y += 0.15f;
                pv3y += 0.15f;
                
                // Apply flower sway
                float fv1x = pv1x * cosS - pv1y * sinS;
                float fv1y = pv1x * sinS + pv1y * cosS;
                float fv2x = pv2x * cosS - pv2y * sinS;
                float fv2y = pv2x * sinS + pv2y * cosS;
                float fv3x = pv3x * cosS - pv3y * sinS;
                float fv3y = pv3x * sinS + pv3y * cosS;
                
                // Color gradient for petals
                float t = (float)p / (float)numPetals;
                float r = 1.0f;
                float g = 1.0f - 0.3f * t;
                float b = 0.0f + 0.3f * t;
                
                glNormal3f(0.0f, 0.0f, 1.0f);
                glColor3f(r, g, b);
                
                glVertex3f(posX + fv1x, posY + fv1y, posZ);
                glVertex3f(posX + fv2x, posY + fv2y, posZ);
                glVertex3f(posX + fv3x, posY + fv3y, posZ);
            }
            
            // Draw center disc as triangle fan (simplified as triangles)
            glColor3f(1.0f, 0.75f, 0.3f);
            int centerSegments = 10;
            for (int s = 0; s < centerSegments; s++)
            {
                float a1 = s * (360.0f / centerSegments) * 3.14159f / 180.0f;
                float a2 = (s + 1) * (360.0f / centerSegments) * 3.14159f / 180.0f;
                
                float cx1 = cos(a1) * 0.08f;
                float cy1 = sin(a1) * 0.08f;
                float cx2 = cos(a2) * 0.08f;
                float cy2 = sin(a2) * 0.08f;
                
                // Apply sway to center
                float fcx1 = cx1 * cosS - cy1 * sinS;
                float fcy1 = cx1 * sinS + cy1 * cosS;
                float fcx2 = cx2 * cosS - cy2 * sinS;
                float fcy2 = cx2 * sinS + cy2 * cosS;
                
                glVertex3f(posX, posY, posZ);
                glVertex3f(posX + fcx1, posY + fcy1, posZ);
                glVertex3f(posX + fcx2, posY + fcy2, posZ);
            }
        }
    }
    
    glEnd();
    glDisable(GL_COLOR_MATERIAL);
}

void scene1_drawFlower()
{
    glEnable(GL_COLOR_MATERIAL);

    glPushMatrix();

    // Draw stem using scaling instead of explicit coordinates
    glPushMatrix();
    glColor3f(0.13f, 0.55f, 0.13f); // Dark green
    glTranslatef(0.0f, -0.175f, 0.0f); // Center the stem under flower
    glScalef(0.03f, 0.35f, 1.0f);     // Thin and long rectangle
    glBegin(GL_QUADS);                 // Draw a 1x1 quad centered
        glVertex3f(-0.5f, -0.5f, 0.0f);
        glVertex3f( 0.5f, -0.5f, 0.0f);
        glVertex3f( 0.5f,  0.5f, 0.0f);
        glVertex3f(-0.5f,  0.5f, 0.0f);
    glEnd();
    glPopMatrix();

    // Draw petals using transformations
    int numPetals = 7;
    for(int i = 0; i < numPetals; i++)
    {
        glPushMatrix();
        float angle = i * (360.0f / numPetals);
        glRotatef(angle, 0.0f, 0.0f, 1.0f);
        glTranslatef(0.0f, 0.15f, 0.0f);   // Move petal away from center
        glScalef(0.08f, 0.30f, 1.0f);      // Make petal longer/taller

        // For a loop like int i = 0; i < numPetals; i++
        float t = (float)i / (float)numPetals; // normalized gradient factor (0.0 to 1.0)

        // Interpolate from bright yellow to orange-yellow
        glColor3f(1.0f, 1.0f - 0.3f * t, 0.0f + 0.3f * t); // from (1.0,1.0,0.0) to (1.0,0.7,0.3)


        // Petal as triangle pointing up at origin
        glBegin(GL_TRIANGLES);
            glVertex3f(0.0f, 0.5f, 0.0f);   // Top of petal
            glVertex3f(-0.4f, -0.5f, 0.0f); // Base left
            glVertex3f(0.4f, -0.5f, 0.0f);  // Base right
        glEnd();

        glPopMatrix();
    }

    // Draw center using scaling
    glPushMatrix();
    glColor3f(1.0f, 0.75f, 0.3f);
    glScalef(0.08f, 0.08f, 1.0f); // Center disc slightly larger
    glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0.0f, 0.0f, 0.0f);
        for(int i = 0; i <= 360; i += 36)
            glVertex3f(cos(i * 3.14159f / 180.0f), sin(i * 3.14159f / 180.0f), 0.0f);
    glEnd();
    glPopMatrix();

    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
}

void display_scene_1(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    // Buffers are cleared in OGL_main.cpp per scene
    
    // Use scene-specific camera settings
    // Store current global camera settings
    float temp_cameraX = cameraX;
    float temp_cameraY = cameraY;
    float temp_cameraZ = cameraZ;
    float temp_lookAtX = lookAtX;
    float temp_lookAtY = lookAtY;
    float temp_lookAtZ = lookAtZ;
    float temp_yaw = yaw;
    float temp_pitch = pitch;
    
    // Set scene-specific camera for rendering
    cameraX = scene1_cameraX;
    cameraY = scene1_cameraY;
    cameraZ = scene1_cameraZ;
    lookAtX = scene1_lookAtX;
    lookAtY = scene1_lookAtY;
    lookAtZ = scene1_lookAtZ;
    yaw = scene1_yaw;
    pitch = scene1_pitch;
	
    gluLookAt(cameraX, cameraY, cameraZ, lookAtX, lookAtY, lookAtZ, 0, 1, 0);

    // Disable lighting only for skybox
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Draw skybox - remove camera translation so it stays fixed
    // Save current matrix
    glPushMatrix();
    
    // Remove translation component (keep only rotation)
    // Get the current modelview matrix
    GLfloat m[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    
    // Zero out the translation components (last column)
    m[12] = 0.0f;  // X translation
    m[13] = 0.0f;  // Y translation
    m[14] = 0.0f;  // Z translation
    
    // Load the modified matrix
    glLoadMatrixf(m);
    
    // Draw skybox at origin (it will appear infinitely far away)
    drawSkybox(50.0f, 0.0f, 0.0f, 0.0f);
    
    // Restore matrix
    glPopMatrix();

    // Re-enable depth writing, lighting, and fog for scene objects
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // Restore default env mode for lit objects
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG); // Re-enable fog for scene objects
    glDepthMask(GL_TRUE);
    glDisable(GL_TEXTURE_2D);

    // Only render text if animation has started (after camera animation completes)
    // Render text BEFORE loading identity so it uses the camera view
    if (scene1_textAnimationStarted) {
        // Render 3D text in world space with proper camera view
        glPushMatrix();
        
        // Apply Y offset for animation (scaled for 3D space, minimal offset)
        float textYOffset3D = scene1_textYOffset * 0.0001f; // Very small offset to reduce Y spacing
        
        // Position text in top LEFT side of view
        // Negative X for left side, higher Y for top
        scene1_render_text(09.0f, 35.0f + textYOffset3D, -70.0f, "ASTROMEDICOMP");
        scene1_render_text(06.0f, 33.0f + textYOffset3D, -70.0f, "Presents");
        scene1_render_text(13.0f, 31.0f + textYOffset3D, -70.0f, "Chandoba Chandoba Bhaglas Ka");
        scene1_render_text(08.0f, 29.0f + textYOffset3D, -70.0f, "By Blend Group");
        
        glPopMatrix();
    }
    
    // Apply inverse camera transform for the scene
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(10.0f, -40.0f, -cameraZ);
    
    // Lighting and materials are already set up in initialize_scene_1() - no need to override here
    
    glPushMatrix();
    // Terrain is centered at (0,0,0) by default, translate it
    glTranslatef(-terrainHalfSize, 0.0f, -terrainHalfSize);

    // Temporarily disable lighting for terrain to show pure vertex colors
    //glDisable(GL_LIGHTING);
    
    // Ensure we're using vertex colors directly
    //glDisable(GL_COLOR_MATERIAL);

    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // --- Batched Terrain Rendering with Vertex Arrays ---
    // Enable client states for batched rendering
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    
    // Build interleaved vertex data for entire terrain
    // Each triangle strip row needs (TERRAIN_SIZE * 2) vertices
    static float* terrainVertexData = NULL;
    static int totalTerrainVertices = (TERRAIN_SIZE - 1) * TERRAIN_SIZE * 2;
    
    // Allocate vertex data buffer once (9 floats per vertex: 3 pos + 3 normal + 3 color)
    if (terrainVertexData == NULL) {
        terrainVertexData = (float*)malloc(totalTerrainVertices * 9 * sizeof(float));
    }
    
    // Fill vertex data buffer
    int vertexIndex = 0;
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            // Vertex 1: (i, j)
            float x1 = i * CELL_SIZE;
            float y1 = terrainHeights[i][j];
            float z1 = j * CELL_SIZE;
            
            // Calculate color based on height
            float height_normalized_1 = y1 / MAX_HEIGHT;
            float r1, g1, b1;
            if (height_normalized_1 < 0.2) { r1 = 0.1f; g1 = 0.4f; b1 = 0.1f; }
            else if (height_normalized_1 < 0.5) { r1 = 0.2f; g1 = 0.5f; b1 = 0.2f; }
            else if (height_normalized_1 < 0.8) { r1 = 0.6f; g1 = 0.5f; b1 = 0.3f; }
            else { r1 = 0.8f; g1 = 0.8f; b1 = 0.9f; }
            
            // Position
            terrainVertexData[vertexIndex++] = x1;
            terrainVertexData[vertexIndex++] = y1;
            terrainVertexData[vertexIndex++] = z1;
            // Normal
            terrainVertexData[vertexIndex++] = vertexNormals[i][j][0];
            terrainVertexData[vertexIndex++] = vertexNormals[i][j][1];
            terrainVertexData[vertexIndex++] = vertexNormals[i][j][2];
            // Color
            terrainVertexData[vertexIndex++] = r1;
            terrainVertexData[vertexIndex++] = g1;
            terrainVertexData[vertexIndex++] = b1;
            
            // Vertex 2: (i+1, j)
            float x2 = (i + 1) * CELL_SIZE;
            float y2 = terrainHeights[i+1][j];
            float z2 = j * CELL_SIZE;
            
            // Calculate color based on height
            float height_normalized_2 = y2 / MAX_HEIGHT;
            float r2, g2, b2;
            if (height_normalized_2 < 0.2) { r2 = 0.1f; g2 = 0.4f; b2 = 0.1f; }
            else if (height_normalized_2 < 0.5) { r2 = 0.2f; g2 = 0.5f; b2 = 0.2f; }
            else if (height_normalized_2 < 0.8) { r2 = 0.6f; g2 = 0.5f; b2 = 0.3f; }
            else { r2 = 0.8f; g2 = 0.8f; b2 = 0.9f; }
            
            // Position
            terrainVertexData[vertexIndex++] = x2;
            terrainVertexData[vertexIndex++] = y2;
            terrainVertexData[vertexIndex++] = z2;
            // Normal
            terrainVertexData[vertexIndex++] = vertexNormals[i+1][j][0];
            terrainVertexData[vertexIndex++] = vertexNormals[i+1][j][1];
            terrainVertexData[vertexIndex++] = vertexNormals[i+1][j][2];
            // Color
            terrainVertexData[vertexIndex++] = r2;
            terrainVertexData[vertexIndex++] = g2;
            terrainVertexData[vertexIndex++] = b2;
        }
    }
    
    // Set up array pointers (stride = 9 floats = 36 bytes)
    int stride = 9 * sizeof(float);
    glVertexPointer(3, GL_FLOAT, stride, terrainVertexData);
    glNormalPointer(GL_FLOAT, stride, terrainVertexData + 3);
    glColorPointer(3, GL_FLOAT, stride, terrainVertexData + 6);
    
    // Draw all triangle strips in batches
    int stripVertexCount = TERRAIN_SIZE * 2;
    for (int i = 0; i < TERRAIN_SIZE - 1; i++) {
        glDrawArrays(GL_TRIANGLE_STRIP, i * stripVertexCount, stripVertexCount);
    }
    
    // Disable client states
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);

    // Re-enable lighting and color material for other objects
    //glEnable(GL_LIGHTING);
    //glEnable(GL_COLOR_MATERIAL);
    //glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // water

    // Enable blending for transparent water
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Temporarily disable color material for water to set explicit colors
    glDisable(GL_COLOR_MATERIAL);
    
    // Set water material properties for proper lighting
    GLfloat water_ambient[] = { 0.0f, 0.1f, 0.3f, 0.4f };
    GLfloat water_diffuse[] = { 0.0f, 0.3f, 0.6f, 0.4f };
    GLfloat water_specular[] = { 0.8f, 0.8f, 1.0f, 0.4f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, water_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, water_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, water_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f); // High shininess for water reflection

    // Set water color with transparency (blueish, semi-transparent)
    glColor4f(0.0f, 0.1f, 0.3f, 0.4f);

    // Render water surface over the terrain grid where terrain is below WATER_LEVEL
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        glBegin(GL_QUADS);
        for (int j = 0; j < TERRAIN_SIZE - 1; ++j) {
            // Check if terrain at these vertices is below water level
            float h0 = terrainHeights[i][j];
            float h1 = terrainHeights[i+1][j];
            float h2 = terrainHeights[i+1][j+1];
            float h3 = terrainHeights[i][j+1];

            // If any corner is below WATER_LEVEL, draw water quad here
            if (h0 < WATER_LEVEL || h1 < WATER_LEVEL || h2 < WATER_LEVEL || h3 < WATER_LEVEL) {
                float x0 = i * CELL_SIZE;
                float x1 = (i + 1) * CELL_SIZE;
                float z0 = j * CELL_SIZE;
                float z1 = (j + 1) * CELL_SIZE;

                // Draw flat quad at water level height
                glVertex3f(x0, WATER_LEVEL, z0);
                glVertex3f(x1, WATER_LEVEL, z0);
                glVertex3f(x1, WATER_LEVEL, z1);
                glVertex3f(x0, WATER_LEVEL, z1);
            }
        }
        glEnd();
    }

    // Re-enable color material for other objects
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Set only specular properties (not affected by color material)
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, scene1_material_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, scene1_material_shininess);

    // Draw ripples on water surface before disabling blend
    scene1_drawRipples();

    // Disable blending after
    glDisable(GL_BLEND);

    glPopMatrix();

    scene1_drawRain();

    drawTrees();
    
    // Draw grass and flowers on terrain
    //scene1_drawGrassField();
    //scene1_drawFlowerField();

    // Enable lantern lighting for atmospheric effect
    //setupLanternLights();

    //drawLanterns(lanterns, NUM_LANTERNS);

    //float dx = lookAtX - cameraX;
    //float dz = lookAtZ - cameraZ;
    //float cameraAngleY = atan2f(dx, dz) * (180.0f / 3.14159f);

    // Draw vegetation with camera angle for correct billboard facing
    drawVegetation(cameraY);
    
    // Draw clouds in sky near moon
    scene1_drawClouds();
    
    // Draw the moon in the night sky
    scene1_drawMoon();
    
    // Draw lightning bolt in 3D space (if active)
    scene1_drawLightningBolt();
    
    // Draw fireflies floating around scene
    scene1_drawFireflies();
    
    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    yaw = temp_yaw;
    pitch = temp_pitch;
    
    // Render fade effect overlay
    renderFadeEffect();
    
    // Draw lightning screen flash (2D overlay)
    scene1_drawLightningFlash();

    glPopAttrib();

}

void update_scene_1(void)
{
    // Update camera animation for cinematic intro
    scene1_updateCameraAnimation(0.02f); // Assuming ~60 FPS (16ms per frame)
    
    // Start text animation after camera animation completes
    if (scene1_animationComplete && !scene1_textAnimationStarted) {
        scene1_textAnimationStarted = true;
        scene1_textAnimationTime = 0.0f;
    }
    
    // Update text animation
    if (scene1_textAnimationStarted && !scene1_textAnimationComplete) {
        scene1_textAnimationTime += 0.016f; // 16ms per frame
        float t = scene1_textAnimationTime / scene1_textAnimationDuration;
        
        if (t >= 1.0f) {
            t = 1.0f;
            scene1_textAnimationComplete = true;
        }
        
        // Apply smooth easing (ease out)
        float smoothT = t * t * (3.0f - 2.0f * t);
        
        // Animate text from bottom (-600) to final position (0)
        scene1_textYOffset = -100.0f + (100.0f * smoothT);
    }
    
    // Update rain animation
    scene1_updateRain(0.16f);
    
    // Update ripples
    scene1_updateRipples(0.016f);
    
    // Update clouds
    scene1_updateClouds(0.01f);
    
    // Create ripples when rain hits water surface
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Check if raindrop is near water level
        if (rainDrops[i].y <= WATER_LEVEL + 0.5f && rainDrops[i].y >= WATER_LEVEL - 0.5f) {
            // Convert world position to terrain grid coordinates
            float worldX = rainDrops[i].x + terrainHalfSize;
            float worldZ = rainDrops[i].z + terrainHalfSize;
            
            // Check if position is over water (terrain below water level)
            int gridX = (int)(worldX / CELL_SIZE);
            int gridZ = (int)(worldZ / CELL_SIZE);
            
            if (gridX >= 0 && gridX < TERRAIN_SIZE && gridZ >= 0 && gridZ < TERRAIN_SIZE) {
                if (terrainHeights[gridX][gridZ] < WATER_LEVEL) {
                    // Create ripple in grid space (matching water rendering coordinates)
                    scene1_createRipple(worldX - terrainHalfSize, worldZ - terrainHalfSize);
                    // Move raindrop below surface to prevent multiple ripples
                    rainDrops[i].y = WATER_LEVEL - 5.0f;
                }
            }
        }
    }
    
    // Update grass animation
    grassAnimationAngle += 0.02f;
    
    // Update fireflies
    scene1_updateFireflies(0.016f);
    
    // Update lightning system
    scene1_updateLightning(0.016f);
    
    // Update fade effect
    updateFadeEffect();

    UpdateTexture(animateTexture);
	animateTexture += 0.02f;
	
    
    // Fade out removed - only fade in at scene start
}

void uninitialize_scene_1(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    if(g_skybox_texture_back)
	{
		glDeleteTextures(1, &g_skybox_texture_back);
		g_skybox_texture_back = 0;
	}
	
	if(g_skybox_texture_front)
	{
		glDeleteTextures(1, &g_skybox_texture_front);
		g_skybox_texture_front = 0;
	}
	
	if(g_skybox_texture_left)
	{
		glDeleteTextures(1, &g_skybox_texture_left);
		g_skybox_texture_left = 0;
	}
	
	if(g_skybox_texture_right)
	{
		glDeleteTextures(1, &g_skybox_texture_right);
		g_skybox_texture_right = 0;
	}
	
	if(g_skybox_texture_top)
	{
		glDeleteTextures(1, &g_skybox_texture_top);
		g_skybox_texture_top = 0;
	}
	
	if(g_skybox_texture_bottom)
	{
		glDeleteTextures(1, &g_skybox_texture_bottom);
		g_skybox_texture_bottom = 0;
	}
	
	if(scene1_moonTextureID)
	{
		glDeleteTextures(1, &scene1_moonTextureID);
		scene1_moonTextureID = 0;
	}
	
	if(texture_checkerboard)
	{
		glDeleteTextures(1, &texture_checkerboard);
		texture_checkerboard = 0;
	}
	
	// Delete font display lists
	if(scene1_fontBase > 0)
	{
		glDeleteLists(scene1_fontBase, 256);
		scene1_fontBase = 0;
	}
    
}

// --- Water Ripple System Implementation for Scene 1 ---

void scene1_initRipples() {
    // Initialize all ripples as inactive
    for (int i = 0; i < S1_MAX_RIPPLES; i++) {
        scene1_ripples[i].active = false;
        scene1_ripples[i].age = 0.0f;
    }
}

void scene1_createRipple(float x, float z) {
    // Find an inactive ripple slot
    for (int i = 0; i < S1_MAX_RIPPLES; i++) {
        if (!scene1_ripples[i].active) {
            scene1_ripples[i].x = x;
            scene1_ripples[i].z = z;
            scene1_ripples[i].age = 0.0f;
            scene1_ripples[i].active = true;
            return;
        }
    }
    // If all slots are full, replace oldest ripple
    int oldestIndex = 0;
    float maxAge = scene1_ripples[0].age;
    for (int i = 1; i < S1_MAX_RIPPLES; i++) {
        if (scene1_ripples[i].age > maxAge) {
            maxAge = scene1_ripples[i].age;
            oldestIndex = i;
        }
    }
    scene1_ripples[oldestIndex].x = x;
    scene1_ripples[oldestIndex].z = z;
    scene1_ripples[oldestIndex].age = 0.0f;
    scene1_ripples[oldestIndex].active = true;
}

void scene1_updateRipples(float deltaTime) {
    for (int i = 0; i < S1_MAX_RIPPLES; i++) {
        if (scene1_ripples[i].active) {
            scene1_ripples[i].age += deltaTime;
            // Deactivate ripple if it's too old
            if (scene1_ripples[i].age > S1_RIPPLE_LIFETIME) {
                scene1_ripples[i].active = false;
            }
        }
    }
}

void scene1_drawRipples() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);
    
    // Draw each active ripple as concentric circles
    for (int i = 0; i < S1_MAX_RIPPLES; i++) {
        if (!scene1_ripples[i].active) continue;
        
        // Calculate ripple properties
        float rippleRadius = scene1_ripples[i].age * S1_RIPPLE_SPEED;
        float lifetimeRatio = scene1_ripples[i].age / S1_RIPPLE_LIFETIME;
        float alpha = 0.4f * (1.0f - lifetimeRatio); // Fade over lifetime
        
        // Draw multiple concentric rings for better visibility
        for (int ring = 0; ring < 3; ring++) {
            float ringOffset = ring * 0.3f;
            float currentRadius = rippleRadius + ringOffset;
            
            glBegin(GL_LINE_LOOP);
            glColor4f(0.7f, 0.9f, 1.0f, alpha * 0.8f); // Light blue-white
            
            int segments = 24;
            for (int seg = 0; seg < segments; seg++) {
                float angle = (seg / (float)segments) * 2.0f * 3.14159f;
                float x = scene1_ripples[i].x + cosf(angle) * currentRadius;
                float z = scene1_ripples[i].z + sinf(angle) * currentRadius;
                
                // Draw at water level
                float y = WATER_LEVEL + 0.05f; // Slightly above water to be visible
                
                glVertex3f(x, y, z);
            }
            glEnd();
        }
    }
    
    glDisable(GL_BLEND);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f); // Reset color
}

// --- Firefly Particle System Implementation ---

void scene1_initFireflies() {
    // Initialize fireflies with random positions and properties
    for (int i = 0; i < NUM_FIREFLIES; i++) {
        // Random position in terrain bounds, above water level
        float randomX = ((rand() % 1000) / 1000.0f - 0.5f) * TERRAIN_SIZE * CELL_SIZE * 0.7f;
        float randomZ = ((rand() % 1000) / 1000.0f - 0.5f) * TERRAIN_SIZE * CELL_SIZE * 0.7f;
        
        // Convert to grid coordinates to check terrain height
        int gridX = (int)((randomX + terrainHalfSize) / CELL_SIZE);
        int gridZ = (int)((randomZ + terrainHalfSize) / CELL_SIZE);
        
        // Clamp to valid range
        if (gridX < 0) gridX = 0;
        if (gridX >= TERRAIN_SIZE) gridX = TERRAIN_SIZE - 1;
        if (gridZ < 0) gridZ = 0;
        if (gridZ >= TERRAIN_SIZE) gridZ = TERRAIN_SIZE - 1;
        
        float terrainHeight = terrainHeights[gridX][gridZ];
        
        // Position firefly above terrain (or water if terrain is underwater)
        float baseHeight = terrainHeight > WATER_LEVEL ? terrainHeight : WATER_LEVEL;
        float randomHeight = FIREFLY_MIN_HEIGHT + ((rand() % 1000) / 1000.0f) * 
                             (FIREFLY_MAX_HEIGHT - FIREFLY_MIN_HEIGHT);
        
        fireflies[i].baseX = randomX;
        fireflies[i].baseZ = randomZ;
        fireflies[i].x = randomX;
        fireflies[i].y = baseHeight + randomHeight;
        fireflies[i].z = randomZ;
        
        // Random orbital motion parameters
        fireflies[i].orbitRadius = 2.0f + ((rand() % 1000) / 1000.0f) * 4.0f; // 2-6 units
        fireflies[i].orbitAngle = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        fireflies[i].orbitSpeed = 0.3f + ((rand() % 1000) / 1000.0f) * 0.5f; // 0.3-0.8 rad/sec
        
        // Random vertical bobbing
        fireflies[i].vy = 0.2f + ((rand() % 1000) / 1000.0f) * 0.3f; // 0.2-0.5 units/sec
        
        // Random pulsing parameters
        fireflies[i].pulsePhase = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        fireflies[i].pulseSpeed = 2.0f + ((rand() % 1000) / 1000.0f) * 3.0f; // 2-5 Hz
        fireflies[i].brightness = 0.5f + ((rand() % 1000) / 1000.0f) * 0.5f; // 0.5-1.0
    }
}

void scene1_updateFireflies(float deltaTime) {
    for (int i = 0; i < NUM_FIREFLIES; i++) {
        // Update orbital angle
        fireflies[i].orbitAngle += fireflies[i].orbitSpeed * deltaTime;
        if (fireflies[i].orbitAngle > 2.0f * 3.14159f) {
            fireflies[i].orbitAngle -= 2.0f * 3.14159f;
        }
        
        // Calculate orbital position (circular motion in XZ plane)
        float orbitX = cosf(fireflies[i].orbitAngle) * fireflies[i].orbitRadius;
        float orbitZ = sinf(fireflies[i].orbitAngle) * fireflies[i].orbitRadius;
        
        fireflies[i].x = fireflies[i].baseX + orbitX;
        fireflies[i].z = fireflies[i].baseZ + orbitZ;
        
        // Vertical bobbing (sine wave)
        fireflies[i].pulsePhase += fireflies[i].vy * deltaTime;
        float verticalOffset = sinf(fireflies[i].pulsePhase) * 2.0f;
        
        // Check terrain height at current position
        int gridX = (int)((fireflies[i].x + terrainHalfSize) / CELL_SIZE);
        int gridZ = (int)((fireflies[i].z + terrainHalfSize) / CELL_SIZE);
        
        // Clamp to valid range
        if (gridX < 0) gridX = 0;
        if (gridX >= TERRAIN_SIZE) gridX = TERRAIN_SIZE - 1;
        if (gridZ < 0) gridZ = 0;
        if (gridZ >= TERRAIN_SIZE) gridZ = TERRAIN_SIZE - 1;
        
        float terrainHeight = terrainHeights[gridX][gridZ];
        float baseHeight = terrainHeight > WATER_LEVEL ? terrainHeight : WATER_LEVEL;
        
        fireflies[i].y = baseHeight + FIREFLY_MIN_HEIGHT + 5.0f + verticalOffset;
        
        // Update brightness (pulsing effect)
        float pulseTime = animateTexture * fireflies[i].pulseSpeed;
        fireflies[i].brightness = 0.3f + 0.7f * (0.5f + 0.5f * sinf(pulseTime + fireflies[i].pulsePhase));
    }
}

void scene1_drawFireflies() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
    glDepthMask(GL_FALSE); // Don't write to depth buffer
    glDisable(GL_TEXTURE_2D);
    
    // Calculate camera forward vector for billboarding
    float dx = lookAtX - cameraX;
    float dy = lookAtY - cameraY;
    float dz = lookAtZ - cameraZ;
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len > 0.0f) {
        dx /= len;
        dy /= len;
        dz /= len;
    }
    
    // Calculate camera right vector
    float rightX = dz;
    float rightY = 0.0f;
    float rightZ = -dx;
    
    // Calculate camera up vector
    float upX = dy * rightZ - dz * rightY;
    float upY = dz * rightX - dx * rightZ;
    float upZ = dx * rightY - dy * rightX;
    
    for (int i = 0; i < NUM_FIREFLIES; i++) {
        glPushMatrix();
        
        // Position firefly
        glTranslatef(fireflies[i].x, fireflies[i].y, fireflies[i].z);
        
        // Draw inner glow (bright core)
        float coreSize = FIREFLY_SIZE * 0.5f;
        float brightness = fireflies[i].brightness;
        
        glBegin(GL_QUADS);
        
        // Yellow-green firefly color with current brightness
        glColor4f(1.0f * brightness, 1.0f * brightness, 0.3f * brightness, 0.9f * brightness);
        
        // Billboard quad facing camera
        glVertex3f(-coreSize * rightX - coreSize * upX,
                   -coreSize * rightY - coreSize * upY,
                   -coreSize * rightZ - coreSize * upZ);
        glVertex3f(coreSize * rightX - coreSize * upX,
                   coreSize * rightY - coreSize * upY,
                   coreSize * rightZ - coreSize * upZ);
        glVertex3f(coreSize * rightX + coreSize * upX,
                   coreSize * rightY + coreSize * upY,
                   coreSize * rightZ + coreSize * upZ);
        glVertex3f(-coreSize * rightX + coreSize * upX,
                   -coreSize * rightY + coreSize * upY,
                   -coreSize * rightZ + coreSize * upZ);
        
        glEnd();
        
        // Draw outer glow (larger, more transparent)
        float glowSize = FIREFLY_SIZE * 1.5f;
        
        glBegin(GL_QUADS);
        
        // Dimmer, larger glow
        glColor4f(0.8f * brightness, 1.0f * brightness, 0.4f * brightness, 0.3f * brightness);
        
        glVertex3f(-glowSize * rightX - glowSize * upX,
                   -glowSize * rightY - glowSize * upY,
                   -glowSize * rightZ - glowSize * upZ);
        glVertex3f(glowSize * rightX - glowSize * upX,
                   glowSize * rightY - glowSize * upY,
                   glowSize * rightZ - glowSize * upZ);
        glVertex3f(glowSize * rightX + glowSize * upX,
                   glowSize * rightY + glowSize * upY,
                   glowSize * rightZ + glowSize * upZ);
        glVertex3f(-glowSize * rightX + glowSize * upX,
                   -glowSize * rightY + glowSize * upY,
                   -glowSize * rightZ + glowSize * upZ);
        
        glEnd();
        
        glPopMatrix();
    }
    
    // Restore states
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- Lightning System Implementation ---

void scene1_initLightning() {
    lightningActive = false;
    lightningIntensity = 0.0f;
    lightningTimer = 0.0f;
    lightningCooldown = 0.0f;
    
    // Random initial delay before first lightning (3-8 seconds)
    nextLightningDelay = 3.0f + ((rand() % 1000) / 1000.0f) * 5.0f;
}

void scene1_updateLightning(float deltaTime) {
    lightningTimer += deltaTime;
    
    // Update cooldown
    if (lightningCooldown > 0.0f) {
        lightningCooldown -= deltaTime;
    }
    
    // Check if we should trigger lightning
    if (!lightningActive && lightningCooldown <= 0.0f && lightningTimer >= nextLightningDelay) {
        // Trigger lightning strike
        lightningActive = true;
        lightningIntensity = 1.0f;
        lightningTimer = 0.0f;
        
        // Set cooldown (minimum 2 seconds between strikes)
        lightningCooldown = 2.0f;
        
        // Random delay for next lightning (5-15 seconds)
        nextLightningDelay = 5.0f + ((rand() % 1000) / 1000.0f) * 10.0f;
    }
    
    // Fade out lightning
    if (lightningActive) {
        lightningIntensity *= 0.85f; // Quick fade
        
        if (lightningIntensity < 0.05f) {
            lightningActive = false;
            lightningIntensity = 0.0f;
        }
    }
}

void scene1_drawLightningFlash() {
    if (!lightningActive || lightningIntensity < 0.05f) {
        return; // No flash to draw
    }
    
    // Save current matrices
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1); // Normalized 2D coordinates
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Disable depth testing for 2D overlay
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Draw white flash overlay
    float alpha = lightningIntensity * 0.6f; // Max 60% opacity
    glColor4f(1.0f, 1.0f, 1.0f, alpha);
    
    glBegin(GL_QUADS);
        glVertex2f(0.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glVertex2f(1.0f, 1.0f);
        glVertex2f(0.0f, 1.0f);
    glEnd();
    
    // Restore states
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    
    // Restore matrices
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

void scene1_drawLightningBolt() {
    if (!lightningActive || lightningIntensity < 0.2f) {
        return; // Draw bolt when intensity is above 0.2 (visible longer)
    }
    
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG); // Disable fog so bolt is always visible
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
    glDisable(GL_TEXTURE_2D);
    glLineWidth(5.0f); // Thicker line for better visibility
    
    // Random position in sky (visible in front of camera)
    float boltX = -30.0f + ((rand() % 60)); // -30 to +30
    float boltZ = -100.0f - ((rand() % 50)); // -100 to -150 (in front of camera)
    float boltStartY = 80.0f; // Start higher
    float boltEndY = WATER_LEVEL + 2.0f;
    
    // Draw main lightning bolt (zigzag pattern)
    glBegin(GL_LINE_STRIP);
    
    float currentX = boltX;
    float currentZ = boltZ;
    float currentY = boltStartY;
    
    float alpha = lightningIntensity;
    glColor4f(1.0f, 1.0f, 1.0f, alpha); // Pure white, full brightness
    
    // Create zigzag pattern descending
    int segments = 15; // More segments for better visibility
    for (int i = 0; i <= segments; i++) {
        glVertex3f(currentX, currentY, currentZ);
        
        // Move down
        currentY -= (boltStartY - boltEndY) / segments;
        
        // Random horizontal offset for zigzag
        if (i < segments) {
            currentX += ((rand() % 100) / 50.0f - 1.0f) * 3.0f; // -3 to +3 units
            currentZ += ((rand() % 100) / 50.0f - 1.0f) * 2.0f; // -2 to +2 units
        }
    }
    
    glEnd();
    
    // Draw secondary branches (2-3 branches)
    int numBranches = 2 + (rand() % 2);
    for (int b = 0; b < numBranches; b++) {
        glBegin(GL_LINE_STRIP);
        
        // Start branch from middle section
        int branchStart = 3 + (rand() % 5);
        float branchY = boltStartY - (branchStart * (boltStartY - boltEndY) / segments);
        float branchX = boltX + ((rand() % 100) / 50.0f - 1.0f) * 5.0f;
        float branchZ = boltZ + ((rand() % 100) / 50.0f - 1.0f) * 3.0f;
        
        glColor4f(1.0f, 1.0f, 1.0f, alpha * 0.8f); // Bright white for branches
        
        // Draw short branch (3-5 segments)
        int branchSegments = 3 + (rand() % 3);
        for (int i = 0; i <= branchSegments; i++) {
            glVertex3f(branchX, branchY, branchZ);
            branchY -= 5.0f;
            branchX += ((rand() % 100) / 50.0f - 1.0f) * 2.0f;
            branchZ += ((rand() % 100) / 50.0f - 1.0f) * 1.5f;
        }
        
        glEnd();
    }
    
    // Restore states
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG); // Re-enable fog
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- 3D Cloud System Implementation for Scene 1 ---

void scene1_initClouds() {
    for (int i = 0; i < SCENE1_NUM_CLOUDS; i++) {
        // Position clouds all over the sky and terrain (including behind moon at z=-200)
        // Terrain spans -192 to +192, spread clouds across this and beyond
        scene1_clouds[i].x = (((rand() % 1000) / 1000.0f) - 0.5f) * 400.0f;  // -200 to +200
        scene1_clouds[i].y = 40.0f + ((rand() % 1000) / 1000.0f) * 40.0f;     // 40-80 height range
        scene1_clouds[i].z = -280.0f + (((rand() % 1000) / 1000.0f)) * 430.0f;  // -280 to +150 depth (includes behind moon)
        
        // Moderate drift velocity
        scene1_clouds[i].vx = 1.5f + ((rand() % 1000) / 1000.0f) * 3.5f;     // 1.5-5 units/sec
        scene1_clouds[i].vy = -0.15f + ((rand() % 1000) / 1000.0f) * 0.3f;   // Slight vertical drift
        scene1_clouds[i].vz = -0.3f + ((rand() % 1000) / 1000.0f) * 0.6f;    // Some depth movement
        
        // Cloud size and density (smaller clouds for better detail)
        scene1_clouds[i].scale = 2.0f + ((rand() % 1000) / 1000.0f) * 3.5f;  // 2.0-5.5 units (reduced)
        scene1_clouds[i].density = 0.25f + ((rand() % 1000) / 1000.0f) * 0.45f; // 0.25-0.7 opacity
        
        // Generate individual puffs for volumetric appearance
        for (int j = 0; j < SCENE1_CLOUD_PUFFS_PER_CLOUD; j++) {
            // Random offset from cloud center
            scene1_clouds[i].puffOffsets[j][0] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            scene1_clouds[i].puffOffsets[j][1] = (((rand() % 1000) / 1000.0f) - 0.5f) * 1.5f;
            scene1_clouds[i].puffOffsets[j][2] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            
            // Random puff size
            scene1_clouds[i].puffSizes[j] = 0.5f + ((rand() % 1000) / 1000.0f) * 1.0f; // 0.5-1.5
        }
    }
}

void scene1_updateClouds(float deltaTime) {
    for (int i = 0; i < SCENE1_NUM_CLOUDS; i++) {
        // Update position (drift across sky)
        scene1_clouds[i].x += scene1_clouds[i].vx * deltaTime;
        scene1_clouds[i].y += scene1_clouds[i].vy * deltaTime;
        scene1_clouds[i].z += scene1_clouds[i].vz * deltaTime;
        
        // Wrap around when clouds move across the entire terrain area
        if (scene1_clouds[i].x > 250.0f) {
            scene1_clouds[i].x = -250.0f;
        }
        if (scene1_clouds[i].x < -250.0f) {
            scene1_clouds[i].x = 250.0f;
        }
        
        // Keep clouds in vertical sky range
        if (scene1_clouds[i].y > 90.0f) scene1_clouds[i].y = 40.0f;
        if (scene1_clouds[i].y < 35.0f) scene1_clouds[i].y = 80.0f;
        
        // Wrap around in depth (extended range to include behind moon)
        if (scene1_clouds[i].z > 180.0f) scene1_clouds[i].z = -300.0f;
        if (scene1_clouds[i].z < -300.0f) scene1_clouds[i].z = 180.0f;
    }
}

void scene1_drawClouds() {
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    
    // Cloud material properties (brighter for moonlit night)
    GLfloat cloud_ambient[] = {0.6f, 0.62f, 0.65f, 1.0f};   // Brighter ambient (moonlit)
    GLfloat cloud_diffuse[] = {0.9f, 0.92f, 0.95f, 1.0f};   // Very bright white in light
    GLfloat cloud_emission[] = {0.15f, 0.16f, 0.18f, 1.0f}; // Slight self-glow from moonlight
    GLfloat cloud_specular[] = {0.3f, 0.3f, 0.35f, 1.0f};   // More specularity
    GLfloat cloud_shininess = 8.0f;                         // Soft shine
    
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, cloud_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, cloud_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, cloud_emission);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, cloud_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, cloud_shininess);
    
    for (int i = 0; i < SCENE1_NUM_CLOUDS; i++) {
        // Draw each cloud as multiple overlapping spheres (puffs)
        for (int j = 0; j < SCENE1_CLOUD_PUFFS_PER_CLOUD; j++) {
            float puffX = scene1_clouds[i].x + scene1_clouds[i].puffOffsets[j][0] * scene1_clouds[i].scale;
            float puffY = scene1_clouds[i].y + scene1_clouds[i].puffOffsets[j][1] * scene1_clouds[i].scale;
            float puffZ = scene1_clouds[i].z + scene1_clouds[i].puffOffsets[j][2] * scene1_clouds[i].scale;
            float puffSize = scene1_clouds[i].puffSizes[j] * scene1_clouds[i].scale;
            
            // Adjust material alpha for this puff
            GLfloat puff_diffuse[] = {0.9f, 0.92f, 0.95f, scene1_clouds[i].density};
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, puff_diffuse);
            
            glPushMatrix();
            glTranslatef(puffX, puffY, puffZ);
            gluSphere(quadric, puffSize, 16, 16);  // Medium detail spheres
            glPopMatrix();
        }
    }
    
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    
    // Reset color to white
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    
    // Reset material (important: reset emission!)
    GLfloat no_emission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    GLfloat default_ambient[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat default_diffuse[] = {0.8f, 0.8f, 0.8f, 1.0f};
    GLfloat default_specular[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, no_emission);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, default_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, default_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, default_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);
}