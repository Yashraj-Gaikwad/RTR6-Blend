#define TERRAIN_SIZE 256 // Number of vertices in one dimension
#define CELL_SIZE 1.5f   // Size of each grid cell
#define MAX_HEIGHT 50.0f // Maximum height for the terrain

#define NUM_BUSHES 50
#define NUM_ROCKS 50
#define NUM_PINE_TREES 50

typedef struct {
    float x, y, z;
} Vec3;

Vec3 bushPositions[NUM_BUSHES];
Vec3 rockPositions[NUM_ROCKS];
Vec3 pinePositions[NUM_PINE_TREES];

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"
#include <math.h>

// Fallback for very old GL headers
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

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
void drawTree(float x, float y, float z);
void scene1_drawMoon();
void scene1_setupFog();
void scene1_updateCameraAnimation(float deltaTime);

// Moon variables for scene 1
GLuint scene1_moonTextureID = 0;   // OpenGL texture ID for moon texture
float scene1_moonX = 0.0f, scene1_moonY = 50.0f, scene1_moonZ = -200.0f; // Moon position (closer and more visible)
float scene1_moonRadius = 10.0f; // Radius of moon sphere (slightly larger)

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

Lantern lanterns[NUM_LANTERNS];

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

void scene1_drawRain();
void scene1_updateRain(float deltaTime);
void scene1_initRain();
void scene1_init_font();
void scene1_render_text(float x, float y, const char* text);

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

    scene1_initRain();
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
    //generateRockPositions();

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
    glLineWidth(2.0f);

    glBegin(GL_LINES);
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        float alpha = 0.3f + ((float)rand() / RAND_MAX) * 0.4f;
        float dropLength = 1.0f + ((float)rand() / RAND_MAX) * 1.5f;
        glColor4f(0.4f, 0.4f, 0.7f, alpha);
        glVertex3f(rainDrops[i].x, rainDrops[i].y, rainDrops[i].z);
        glVertex3f(rainDrops[i].x + 0.1f, rainDrops[i].y - dropLength, rainDrops[i].z + 0.1f);
    }
    glEnd();

    // Optional small raindrops with points
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < MAX_RAINDROPS / 2; i++) {
        glColor4f(0.4f, 0.4f, 0.7f, 0.2f);
        glVertex3f(rainDrops[i].x, rainDrops[i].y, rainDrops[i].z);
    }
    glEnd();

    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
}

void scene1_updateRain(float deltaTime) {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        rainDrops[i].x += rainDrops[i].vx * deltaTime;
        rainDrops[i].z += rainDrops[i].vz * deltaTime;
        rainDrops[i].y -= rainDrops[i].speed * deltaTime;

        if (rainDrops[i].y <= 0) {
            rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 400.0f;
            rainDrops[i].y = 40.0f + ((float)rand() / RAND_MAX) * 20.0f;
            rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 400.0f;
            rainDrops[i].speed = 10.0f + ((float)rand() / RAND_MAX) * 10.0f;
            rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
            rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
        }
    }
}

void scene1_initRain() {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;   // -100 to +100
        rainDrops[i].y = 40.0f + ((float)rand() / RAND_MAX) * 20.0f;      // 40 to 60
        rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;   // -100 to +100
        rainDrops[i].speed = 10.0f + ((float)rand() / RAND_MAX) * 10.0f; // 10 to 20
        rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;    // small horizontal drift
        rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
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

void scene1_init_font() {
    // Create font display lists for text rendering using Windows CreateFont
    HDC hDC = wglGetCurrentDC();
    if (hDC) {
        scene1_fontBase = glGenLists(96);
        HFONT hFont = CreateFont(
            50,                        // Height (larger for bold appearance)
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
            FF_ROMAN | DEFAULT_PITCH,  // PitchAndFamily (Roman/serif family)
            L"Times New Roman"         // FaceName
        );
        
        if (hFont) {
            HFONT hOldFont = (HFONT)SelectObject(hDC, hFont);
            wglUseFontBitmaps(hDC, 32, 96, scene1_fontBase);
            SelectObject(hDC, hOldFont);
            DeleteObject(hFont);
        }
    }
}

void scene1_render_text(float x, float y, const char* text) {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    
    // Set up orthographic projection for 2D text
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    
    // Get current window dimensions
    RECT rect;
    GetClientRect(ghwnd, &rect);
    float window_width = (float)rect.right;
    float window_height = (float)rect.bottom;
    
    glOrtho(0, window_width, window_height, 0, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Set text color to white
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Position the text
    glRasterPos2f(x, y);
    
    // Render text using font display lists
    if (scene1_fontBase > 0 && strlen(text) > 0) {
        glPushAttrib(GL_LIST_BIT);
        glListBase(scene1_fontBase - 32);
        glCallLists(strlen(text), GL_UNSIGNED_BYTE, text);
        glPopAttrib();
    }
    
    // Restore matrices
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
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

    glPushMatrix();
    glTranslatef(x, y, z);

    glColor3f(0.0f, 0.5f, 0.0f); // darker green

    gluSphere(quad, radius, 8, 6);  // low-poly sphere

    glPopMatrix();

    gluDeleteQuadric(quad);
}

void drawRock(float x, float y, float z, float scale)
{
    glPushMatrix();

    glTranslatef(x, y, z);

    // Rotate rock randomly for variety
    float angle = (float)(rand() % 360);
    //
    //glRotatef(angle, 0, 1, 0);

    glScalef(scale, scale * 0.6f, scale); // non-uniform scale to look irregular

    glColor3f(0.4f, 0.4f, 0.4f);

    // Draw cube centered at origin (size 1)
    glBegin(GL_QUADS);

    // Front face
    glVertex3f(-0.5f, 0.0f, 0.5f);
    glVertex3f(0.5f, 0.0f, 0.5f);
    glVertex3f(0.5f, 1.0f, 0.5f);
    glVertex3f(-0.5f, 1.0f, 0.5f);

    // Back face
    glVertex3f(-0.5f, 0.0f, -0.5f);
    glVertex3f(-0.5f, 1.0f, -0.5f);
    glVertex3f(0.5f, 1.0f, -0.5f);
    glVertex3f(0.5f, 0.0f, -0.5f);

    // Left face
    glVertex3f(-0.5f, 0.0f, -0.5f);
    glVertex3f(-0.5f, 0.0f, 0.5f);
    glVertex3f(-0.5f, 1.0f, 0.5f);
    glVertex3f(-0.5f, 1.0f, -0.5f);

    // Right face
    glVertex3f(0.5f, 0.0f, -0.5f);
    glVertex3f(0.5f, 1.0f, -0.5f);
    glVertex3f(0.5f, 1.0f, 0.5f);
    glVertex3f(0.5f, 0.0f, 0.5f);

    // Top face
    glVertex3f(-0.5f, 1.0f, 0.5f);
    glVertex3f(0.5f, 1.0f, 0.5f);
    glVertex3f(0.5f, 1.0f, -0.5f);
    glVertex3f(-0.5f, 1.0f, -0.5f);

    // Bottom face
    glVertex3f(-0.5f, 0.0f, 0.5f);
    glVertex3f(-0.5f, 0.0f, -0.5f);
    glVertex3f(0.5f, 0.0f, -0.5f);
    glVertex3f(0.5f, 0.0f, 0.5f);

    glEnd();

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
    for(int i = 0; i < NUM_GRASS; i++)
        //drawGrassTuft(grassPositions[i].x, grassPositions[i].y, grassPositions[i].z, 0.5f, cameraAngleY);

    // Draw bushes
    for(int i = 0; i < NUM_BUSHES; i++)
        drawBush(bushPositions[i].x, bushPositions[i].y, bushPositions[i].z, 0.6f);

    // Draw rocks
    for(int i = 0; i < NUM_ROCKS; i++)
        drawRock(rockPositions[i].x, rockPositions[i].y, rockPositions[i].z, 0.7f);

    for (int i = 0; i < NUM_PINE_TREES; i++)
        drawPineTree(pinePositions[i].x, pinePositions[i].y, pinePositions[i].z);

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

void drawPineTree(float x, float y, float z)
{
    glPushMatrix();

    glEnable(GL_COLOR_MATERIAL);

    glTranslatef(x, y, z);

    // Draw trunk - brown cylinder
    glColor3f(0.55f, 0.27f, 0.07f);
    drawCylinder(0.15f, 1.0f);

    // Draw foliage - 3 stacked green cones
    
    float foliageHeight = 0.8f;
    float foliageRadius = 0.7f;
    float spacing = 0.6f;

    glColor3f(0.0f, 0.5f, 0.0f);

    // Bottom cone
    glTranslatef(0, 1.0f, 0);
    drawCone(foliageRadius, foliageHeight);

    // Move up and smaller cone
    glTranslatef(0, spacing, 0);
    drawCone(foliageRadius * 0.7f, foliageHeight);

    // Move up and smallest cone
    glTranslatef(0, spacing, 0);
    drawCone(foliageRadius * 0.4f, foliageHeight);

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

    glPushMatrix();
    glTranslatef(x, y, z);

    // Rotate cylinder/cone to point upwards along Y axis
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    
    // Draw trunk (brown cylinder)  
    glColor3f(0.55f, 0.27f, 0.07f); // Brown color
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluCylinder(quad, 0.2f, 0.2f, 1.0f, 12, 3);

    // Move to top of trunk
    glTranslatef(0, 0, 1.0f);

    // Draw leaves (green cone)
    glColor3f(0.0f, 0.6f, 0.0f);
    gluCylinder(quad, 0.75f, 0.0f, 1.5f, 12, 3);

    glPopMatrix();
    
    glColor3f(1.0f, 1.0f, 1.0f);

    gluDeleteQuadric(quad);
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
	
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // --- Skybox ---
    // Draw the skybox centered on the camera with only the camera rotation applied
    glPushMatrix();
    
    // Apply inverse camera orientation (do NOT translate)
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f); // Pitch (up/down)
    glRotatef(-yaw,   0.0f, 1.0f, 0.0f); // Yaw (left/right)

    // Disable depth writing so skybox doesn't occlude scene objects
    glDepthMask(GL_FALSE);
	glDisable(GL_LIGHTING); // Temporarily disable lighting
	glDisable(GL_FOG); // Disable fog for skybox
	glEnable(GL_TEXTURE_2D); // Ensure texturing is enabled
    glColor3f(1.0f, 1.0f, 1.0f); // Avoid tinting
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE); // Use texture colors as-is
    
    // Make skybox large enough to encompass the scene
    float size = 50.0f; // Adjust size based on your scene's scale

    // Draw Front face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_front);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size, -size);
    glEnd();

    // Draw Back face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_back);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( size,  size,  size);
    glEnd();

    // Draw Left face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_left);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-size,  size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size,  size);
    glEnd();

    // Draw Right face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_right);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( size,  size, -size);
    glEnd();

    // Draw Top face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_top);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size,  size, -size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size,  size, -size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size,  size,  size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size,  size,  size);
    glEnd();

    // Draw Bottom face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_bottom);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size,  size);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( size, -size,  size);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( size, -size, -size);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size, -size, -size);
    glEnd();

    // Re-enable depth writing, lighting, and fog for scene objects
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // Restore default env mode for lit objects
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG); // Re-enable fog for scene objects
    glDepthMask(GL_TRUE);
    glDisable(GL_TEXTURE_2D);

    // Restore matrix state
    glPopMatrix();

    // --- Camera (shared yaw/pitch) ---
    // Apply inverse camera transform for the scene
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(10.0f, -40.0f, -cameraZ);

    scene1_render_text(150, 200, "ASTROMEDICOMP");
    scene1_render_text(250, 250, "Presents");
    scene1_render_text(50, 300, "Chandoma Chandoma Bhaglas Ka");
    scene1_render_text(200, 350, "By Blend Group");
    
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

    // Draw the terrain using GL_TRIANGLE_STRIP
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            // Vertex 1: (i, j)
            float x1 = i * CELL_SIZE;
            float y1 = terrainHeights[i][j];
            float z1 = j * CELL_SIZE;

            // Vertex 2: (i+1, j)
            float x2 = (i + 1) * CELL_SIZE;
            float y2 = terrainHeights[i+1][j];
            float z2 = j * CELL_SIZE;

            // Night-time colors - much lighter for better mountain visibility
            float height_normalized_1 = y1 / MAX_HEIGHT;
            if (height_normalized_1 < 0.2) glColor3f(0.1f, 0.4f, 0.1f); // Lighter green (lowland)
            else if (height_normalized_1 < 0.5) glColor3f(0.2f, 0.5f, 0.2f); // Brighter green
            else if (height_normalized_1 < 0.8) glColor3f(0.6f, 0.5f, 0.3f); // Much lighter sandy brown (hill)
            else glColor3f(0.8f, 0.8f, 0.9f); // Much lighter bluish white (mountain peak)

            // Use the pre-calculated averaged normal for vertex (i, j)
            glNormal3f(vertexNormals[i][j][0], vertexNormals[i][j][1], vertexNormals[i][j][2]);
            glVertex3f(x1, y1, z1);

            float height_normalized_2 = y2 / MAX_HEIGHT;
            if (height_normalized_2 < 0.2) glColor3f(0.1f, 0.4f, 0.1f); // Lighter green (lowland)
            else if (height_normalized_2 < 0.5) glColor3f(0.2f, 0.5f, 0.2f); // Brighter green
            else if (height_normalized_2 < 0.8) glColor3f(0.6f, 0.5f, 0.3f); // Much lighter sandy brown (hill)
            else glColor3f(0.8f, 0.8f, 0.9f); // Much lighter bluish white (mountain peak)

            // Use the pre-calculated averaged normal for vertex (i+1, j)
            glNormal3f(vertexNormals[i+1][j][0], vertexNormals[i+1][j][1], vertexNormals[i+1][j][2]);
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }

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

    // Disable blending after
    glDisable(GL_BLEND);

    glPopMatrix();

    scene1_drawRain();

    drawTrees();

    // Enable lantern lighting for atmospheric effect
    //setupLanternLights();

    //drawLanterns(lanterns, NUM_LANTERNS);

    //float dx = lookAtX - cameraX;
    //float dz = lookAtZ - cameraZ;
    //float cameraAngleY = atan2f(dx, dz) * (180.0f / 3.14159f);

    // Draw vegetation with camera angle for correct billboard facing
    drawVegetation(cameraY);
    
    // Draw the moon in the night sky
    scene1_drawMoon();
    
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

    glPopAttrib();

}

void update_scene_1(void)
{
    // Update camera animation for cinematic intro
    scene1_updateCameraAnimation(0.016f); // Assuming ~60 FPS (16ms per frame)
    
    // Update rain animation
    scene1_updateRain(0.16f);
    
    // Update fade effect
    updateFadeEffect();
    
    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_SCENE_TWO - 1.0f && !isFadingOut && !fadeOutComplete) {
        startFadeOut(0.02f);
    }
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
    
}