/*
Oceans
*/

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"
#include <gl/GL.h>

#define _USE_MATH_DEFINES

#include <math.h> // ensure included for sinf, cosf and M_PI

#include <GL/gl.h>
#include <GL/glu.h>

// --- Constants ---
#define GRID_SIZE_X 220             // Increased grid size for larger ocean
#define GRID_SIZE_Z 220             // Increased grid size for larger ocean
#define MESH_SPACING 0.6f           // Spacing for ocean mesh

// Wave parameters (adjust these for different wave effects)
#define NUM_WAVE_COMPONENTS 5       // Number of sine waves to combine for complexity

// Ripple system constants
#define MAX_RIPPLES 100             // Maximum number of active ripples
#define RIPPLE_LIFETIME 3.0f        // How long ripples last (seconds)
#define RIPPLE_SPEED 5.0f           // How fast ripples expand
#define RIPPLE_AMPLITUDE 0.3f       // Initial ripple height

// Structure to define a single wave component
typedef struct {
    float amplitude;
    float frequencyX;
    float frequencyZ;
    float speed;
    float directionAngle; // Angle in radians for wave direction
} WaveComponent;

// Array of wave components
WaveComponent waves[NUM_WAVE_COMPONENTS];

// Structure to define a water ripple
typedef struct {
    float x, z;           // Center position of ripple
    float age;            // How old the ripple is (0 = just created)
    bool active;          // Whether this ripple slot is in use
} Ripple;

// Ripple array
Ripple ripples[MAX_RIPPLES];

// Lightning system variables for Scene 6
static float scene6_lightningTimer = 0.0f;
static float scene6_lightningIntensity = 0.0f;
static bool scene6_lightningActive = false;
static float scene6_lightningCooldown = 0.0f;
static float scene6_nextLightningDelay = 0.0f;
static float scene6_boltX = 0.0f;
static float scene6_boltZ = 0.0f;

// Bioluminescent particle system
#define NUM_BIOLUM_PARTICLES 1000
typedef struct {
    float x, y, z;              // Position
    float vx, vy, vz;           // Velocity
    float brightness;           // Current brightness (0-1)
    float baseBrightness;       // Base glow intensity
    float pulsePhase;           // Phase offset for pulsing
    float pulseSpeed;           // How fast it pulses
    float size;                 // Particle size
    float disturbance;          // Wave disturbance factor
} BiolumParticle;

BiolumParticle biolumParticles[NUM_BIOLUM_PARTICLES];

// Wave foam system
#define NUM_FOAM_PARTICLES 800
#define FOAM_HEIGHT_THRESHOLD 0.5f  // Wave height to trigger foam
typedef struct {
    float x, y, z;              // Position
    float vx, vy, vz;           // Velocity
    float alpha;                // Transparency (fades over time)
    float lifetime;             // Age of particle
    float maxLifetime;          // When to die
    float size;                 // Particle size
    float density;              // Foam density/thickness
    float spreadRadius;         // How much it spreads
    bool active;                // Is particle alive
} FoamParticle;

FoamParticle foamParticles[NUM_FOAM_PARTICLES];

// Cloud system for sky
#define NUM_CLOUDS 8
#define CLOUD_PUFFS_PER_CLOUD 12
typedef struct {
    float x, y, z;              // Cloud center position
    float vx, vy, vz;           // Drift velocity
    float scale;                // Overall cloud size
    float density;              // Cloud opacity
    float puffOffsets[CLOUD_PUFFS_PER_CLOUD][3];  // Individual puff positions
    float puffSizes[CLOUD_PUFFS_PER_CLOUD];       // Individual puff sizes
} Cloud;

Cloud clouds[NUM_CLOUDS];

// Global quadric object for drawing spheres
extern GLUquadricObj* quadric;
//extern GLuint moonTextureID;

GLuint scene6_moonTextureID;   // OpenGL texture ID for moon texture
float scene6_moonX = 0.0f, scene6_moonY = 50.0f, scene6_moonZ = -80.0f; // Moon position in scene
float scene6_moonRadius = 10.0f; // Radius of moon sphere

// Scene-specific lighting properties - Spotlight setup
//GLfloat scene6_light_position[] = {0.0f, 80.0f, 0.0f, 1.0f};    // Spotlight position above center of ocean
//GLfloat scene6_light_direction[] = {0.0f, -1.0f, 0.0f};         // Pointing straight down
//GLfloat scene6_light_ambient[]  = {0.05f, 0.05f, 0.1f, 1.0f};  // Very dim ambient light
//GLfloat scene6_light_diffuse[]  = {0.8f, 0.8f, 1.0f, 1.0f};    // Bright bluish diffuse light
//GLfloat scene6_light_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};    // Bright white specular highlights
//GLfloat scene6_spotlight_cutoff = 30.0f;                        // Spotlight cone angle (degrees)
//GLfloat scene6_spotlight_exponent = 10.0f;                      // Spotlight concentration

GLfloat scene6_light_position[] = { 0.0f, 20.0f, -80.0f, 1.0f }; // Positional light
GLfloat scene6_light_ambient[]  = { 0.0f, 0.0f, 0.1f, 1.0f };
GLfloat scene6_light_diffuse[]  = {0.4f, 0.4f, 0.6f, 1.0f};    // Soft bluish diffuse light
GLfloat scene6_light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

// Scene-specific camera settings
float scene6_cameraX = 0.0f;
float scene6_cameraY = 5.0f;            // Camera's Y position in world space (initial height above ocean)
float scene6_cameraZ = 60.0f;           // Camera's Z position in world space
float scene6_lookAtX = 0.0f;
float scene6_lookAtY = 3.0f;
float scene6_lookAtZ = 0.0f;
float scene6_yaw = 0.0f;
float scene6_pitch = 0.0f;

// Camera animation variables for scene 6
float scene6_cameraAnimationTime = 0.0f;
float scene6_animationDuration = 30.0f; // 30 seconds for ocean tour
bool scene6_animationComplete = true;

float xOffset;

// Time variable for wave animation
float waveAnimationTime = 0.0f;

// --- Structure to hold vertex data (position and normal) ---
typedef struct {
    float x, y, z;
    float nx, ny, nz; // Normal vector components
	float tx, ty; // Texture coordinates
} OceanVertex;

// --- Global Variables ---
OceanVertex oceanMesh[GRID_SIZE_X][GRID_SIZE_Z];

float waterLevel = 50.0f;    // Replace with your water height if differen
GLuint scene6_waterTextureID;   // OpenGL texture ID for water texture

void updateOceanWaves();
void generateOceanMesh();
void setupWaveComponents(); // New function for wave setup
void scene6_drawMoon();
void scene6_drawReflectedMoon();
void scene6_updateCameraAnimation(float deltaTime);
float scene6_smoothStep(float t);

// Ripple functions
void initRipples();
void createRipple(float x, float z);
void updateRipples(float deltaTime);
void drawRipples();
float getRippleHeightAt(float x, float z);

// Lightning system functions for Scene 6
void scene6_initLightning();
void scene6_updateLightning(float deltaTime);
void scene6_drawLightningFlash();
void scene6_drawLightningBolt();

// Bioluminescent particle functions
void initBiolumParticles();
void updateBiolumParticles(float deltaTime);
void drawBiolumParticles();

// Wave foam functions
void initFoamParticles();
void updateFoamParticles(float deltaTime);
void drawFoamParticles();
void createFoamParticle(float x, float y, float z, float waveHeight);
float getWaveHeightAt(float x, float z);

// Cloud functions
void initClouds();
void updateClouds(float deltaTime);
void drawClouds();

// Mountain terrain function
void scene6_drawMountainTerrain();

int initialize_scene_6(void)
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
    
    // Set up scene-specific spotlight parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene6_light_position);
    //glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, scene6_light_direction);
    //glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, scene6_spotlight_cutoff);
    //glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, scene6_spotlight_exponent);
    
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene6_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene6_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene6_light_specular);
    
    // Set attenuation for distance falloff
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.01f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0001f);
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Initialize camera animation
    scene6_cameraAnimationTime = 0.0f;
    scene6_animationComplete = false;
    
    // Set scene-specific camera settings to initial animation position
    scene6_cameraX = 0.0f;  // Start at side of ocean
    scene6_cameraY = 5.0f;   // Slightly elevated
    scene6_cameraZ = 55.0f;
    cameraX = scene6_cameraX;
    cameraY = scene6_cameraY;
    cameraZ = scene6_cameraZ;
    lookAtX = scene6_lookAtX;
    lookAtY = scene6_lookAtY;
    lookAtZ = scene6_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect

    glEnable(GL_TEXTURE_2D);

	// Enable FFP Lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE); // Recalculate normals to unit length after scaling/transforms

    glEnable(GL_LIGHT0); // Enable light source 0
    //glEnable(GL_COLOR_MATERIAL); // Allow glColor to set material properties

    // Define water material properties - brighter for better visibility
    /*
	
    */

	// Setup the properties for multiple wave components
    setupWaveComponents();
    
    // Initialize ripple system
    initRipples();
    
    // Initialize lightning system
    scene6_initLightning();
    
    // Initialize bioluminescent particles
    initBiolumParticles();
    
    // Initialize wave foam particles
    initFoamParticles();
    
    // Initialize clouds
    initClouds();
    
	// Generate the initial flat ocean mesh
    generateOceanMesh();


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

    if (loadPNGTexture("assests\\textures\\moon.png", &scene6_moonTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for moon texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\water.png", &scene6_waterTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for water texture\n");
        return (-11);
    }

    // Assuming you created 'quadric' with gluNewQuadric somewhere in init
    gluQuadricTexture(quadric, GL_TRUE);
    gluQuadricNormals(quadric, GLU_SMOOTH);

    initRain();

    glPopAttrib();

    return (0);
}

void display_scene_6(void)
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
    cameraX = scene6_cameraX;
    cameraY = scene6_cameraY;
    cameraZ = scene6_cameraZ;
    lookAtX = scene6_lookAtX;
    lookAtY = scene6_lookAtY;
    lookAtZ = scene6_lookAtZ;
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Use scene-specific camera settings
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f);
    
    // Disable lighting only for skybox
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 1.0f, 1.0f);
    // Draw skybox centered on camera
    drawSkybox(50.0f, cameraX, cameraY, cameraZ);

    // Re-enable lighting and ensure proper setup
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    setupFog();
    
    // Set up spotlight parameters for focused illumination
    glLightfv(GL_LIGHT0, GL_POSITION, scene6_light_position);
    //glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, scene6_light_direction);
    //glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, scene6_spotlight_cutoff);
    //glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, scene6_spotlight_exponent);
    
    // Set light colors
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene6_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene6_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene6_light_specular);
    
    GLfloat water_ambient[] = { 0.1f, 0.2f, 0.3f, 1.0f }; // Brighter blue ambient
	GLfloat water_diffuse[] = { 0.3f, 0.5f, 0.8f, 0.8f }; // Blue diffuse, semi-transparent
	GLfloat water_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // Bright specular for reflections
	GLfloat water_shininess[] = { 100.0f }; // High shininess for water
	GLfloat water_emission[] = { 0.0f, 0.0f, 0.0f, 1.0f}; // No emission

	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, water_ambient);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, water_diffuse);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, water_specular);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, water_shininess);
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, water_emission);
    
    // Set attenuation for distance falloff
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.01f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0001f);
    
    // Enable color material for proper lighting interaction
    //glEnable(GL_COLOR_MATERIAL);
    //glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Draw reflected moon BEFORE ocean so it shows through transparency
    glEnable(GL_LIGHTING);
    scene6_drawReflectedMoon();
    
    // Enable blending for transparency
    glEnable(GL_BLEND);
    // Set blend function for normal alpha blending
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, scene6_waterTextureID); // Bind your ocean texture
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	
    glEnable(GL_COLOR_MATERIAL);
    // --- Render Ocean Mesh with Batched Rendering ---
    // Set ocean color and transparency - more transparent for realistic water
    glColor4f(0.2f, 0.5f, 0.9f, 0.9f); // Brighter blue, 50% transparent

    // Enable client states for batched rendering
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    
    // Build interleaved vertex data for entire ocean mesh
    // Each triangle strip row needs (GRID_SIZE_Z * 2) vertices
    static float* vertexData = NULL;
    static int totalVertices = (GRID_SIZE_X - 1) * GRID_SIZE_Z * 2;
    
    // Allocate vertex data buffer once (8 floats per vertex: 3 pos + 3 normal + 2 texcoord)
    if (vertexData == NULL) {
        vertexData = (float*)malloc(totalVertices * 8 * sizeof(float));
    }
    
    // Fill vertex data buffer
    int vertexIndex = 0;
    for (int i = 0; i < GRID_SIZE_X - 1; i++) {
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            // Vertex (i, j)
            vertexData[vertexIndex++] = oceanMesh[i][j].x;
            vertexData[vertexIndex++] = oceanMesh[i][j].y;
            vertexData[vertexIndex++] = oceanMesh[i][j].z;
            vertexData[vertexIndex++] = oceanMesh[i][j].nx;
            vertexData[vertexIndex++] = oceanMesh[i][j].ny;
            vertexData[vertexIndex++] = oceanMesh[i][j].nz;
            vertexData[vertexIndex++] = oceanMesh[i][j].tx;
            vertexData[vertexIndex++] = oceanMesh[i][j].ty;
            
            // Vertex (i+1, j)
            vertexData[vertexIndex++] = oceanMesh[i+1][j].x;
            vertexData[vertexIndex++] = oceanMesh[i+1][j].y;
            vertexData[vertexIndex++] = oceanMesh[i+1][j].z;
            vertexData[vertexIndex++] = oceanMesh[i+1][j].nx;
            vertexData[vertexIndex++] = oceanMesh[i+1][j].ny;
            vertexData[vertexIndex++] = oceanMesh[i+1][j].nz;
            vertexData[vertexIndex++] = oceanMesh[i+1][j].tx;
            vertexData[vertexIndex++] = oceanMesh[i+1][j].ty;
        }
    }
    
    // Set up array pointers (stride = 8 floats = 32 bytes)
    int stride = 8 * sizeof(float);
    glVertexPointer(3, GL_FLOAT, stride, vertexData);
    glNormalPointer(GL_FLOAT, stride, vertexData + 3);
    glTexCoordPointer(2, GL_FLOAT, stride, vertexData + 6);
    
    // Draw all triangle strips in batches
    int stripVertexCount = GRID_SIZE_Z * 2;
    for (int i = 0; i < GRID_SIZE_X - 1; i++) {
        glDrawArrays(GL_TRIANGLE_STRIP, i * stripVertexCount, stripVertexCount);
    }
    
    // Disable client states
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);

    // --- Cleanup after Texturing ---
    glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture
    glDisable(GL_TEXTURE_2D);         // Disable 2D Texturing

    // Draw ripples on water surface
    drawRipples();
    
    // Draw wave foam on crests
    //drawFoamParticles();
    
    // Draw bioluminescent particles in water
    drawBiolumParticles();

    // Draw clouds in sky
    drawClouds();
    
    // Draw mountain terrain in background
    glPushMatrix();
    scene6_drawMountainTerrain();
    glPopMatrix();
    
    // Ensure lighting is enabled for moon
    glEnable(GL_LIGHTING);
    scene6_drawMoon();

    // Draw lightning bolt in 3D space (if active)
    scene6_drawLightningBolt();

    //drawStars(starPositions, NUM_STARS);
    
    drawRain();

    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    
    // Render fade effect overlay
    renderFadeEffect();
    
    // Draw lightning screen flash (2D overlay)
    scene6_drawLightningFlash();

    glPopAttrib();

}

void scene6_drawReflectedMoon()
{
    // Reflected moon position - mirrored below ocean surface
    float moonX = 0.0f, moonY = -30.0f, moonZ = -50.0f; // Mirrored Y position
    float moonRadius = 8.0f; // Same radius as real moon

    glDisable(GL_FOG);

    // Create a quadric object to draw sphere
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Enable texturing and bind the moon texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, scene6_moonTextureID);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    // Slightly dimmer color for reflection effect
    glColor4f(0.9f, 0.9f, 0.9f, 0.8f); // Dimmer than original moon

    // Reduced emission for reflection
    GLfloat emission[] = {0.5f, 0.5f, 0.4f, 0.5f}; // Dimmer glow than original
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);

    // Draw the reflected moon sphere
    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        gluSphere(quad, moonRadius, 36, 36);
    glPopMatrix();

    // Reset emission to zero
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);

    // Disable texturing
    glDisable(GL_TEXTURE_2D);

    // Optional: Draw a dimmer glow halo for reflection
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        glColor4f(1.0f, 1.0f, 0.9f, 0.05f); // Very subtle glow for reflection
        gluSphere(quad, moonRadius * 1.1f, 36, 36);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);  // Reset color
    glPopMatrix();

    glDisable(GL_BLEND);
    
    // Clean up quadric
    gluDeleteQuadric(quad);
}

void scene6_drawMoon()
{
    float moonX = 0.0f, moonY = 30.0f, moonZ = -50.0f; // Moon position in scene (closer and lower)
    float moonRadius = 8.0f; // Radius of moon sphere

    glDisable(GL_FOG);

    // Create a quadric object to draw sphere
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Enable texturing and bind the moon texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, scene6_moonTextureID);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    // Use white color to let texture show through
    glColor3f(1.0f, 1.0f, 1.0f);

    // Set emission to give the moon a glowing effect
    GLfloat emission[] = {0.8f, 0.8f, 0.7f, 0.5f}; // Soft yellow-white glow
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);

    // Draw the textured sphere at the moon's position
    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        gluSphere(quad, moonRadius, 36, 36);
    glPopMatrix();

    // Reset emission to zero for other objects
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);

    // Disable texturing for following draws
    glDisable(GL_TEXTURE_2D);

    // Optional: Draw a soft glow halo around moon using blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    //glEnable(GL_COLOR_MATERIAL);

    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        glColor4f(1.0f, 1.0f, 0.9f, 0.1f); // Soft yellow-white with transparency
        gluSphere(quad, moonRadius * 1.1f, 36, 36);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);  // Reset color
    glPopMatrix();

    glDisable(GL_BLEND);

    // Enable blending for translucency of god rays
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    //glEnable(GL_COLOR_MATERIAL);

    glDisable(GL_BLEND);

    // Clean up quadric object
    gluDeleteQuadric(quad);
}

// --- setupWaveComponents Function ---
// Defines the properties of the multiple sine waves
void setupWaveComponents() {
    // Wave 1: Main swells
    waves[0].amplitude = 0.8f;
    waves[0].frequencyX = 0.1f;
    waves[0].frequencyZ = 0.0f; // Pure X direction
    waves[0].speed = 0.05f;
    waves[0].directionAngle = 0.0f; // Moving along X

    // Wave 2: Secondary swells, slightly different direction
    waves[1].amplitude = 0.5f;
    waves[1].frequencyX = 0.08f;
    waves[1].frequencyZ = 0.09f;
    waves[1].speed = 0.06f;
    waves[1].directionAngle = M_PI / 4.0f; // 45 degrees

    // Wave 3: Smaller chop
    waves[2].amplitude = 0.2f;
    waves[2].frequencyX = 0.3f;
    waves[2].frequencyZ = 0.25f;
    waves[2].speed = 0.1f;
    waves[2].directionAngle = M_PI / 2.0f; // 90 degrees

    // Wave 4: Even smaller, faster ripples
    waves[3].amplitude = 0.1f;
    waves[3].frequencyX = 0.4f;
    waves[3].frequencyZ = 0.38f;
    waves[3].speed = 0.15f;
    waves[3].directionAngle = M_PI / 3.0f; // 60 degrees

    // Wave 5: Very small, fast, random direction
    waves[4].amplitude = 0.05f;
    waves[4].frequencyX = 0.5f + (float)rand() / RAND_MAX * 0.2f;
    waves[4].frequencyZ = 0.5f + (float)rand() / RAND_MAX * 0.2f;
    waves[4].speed = 0.2f + (float)rand() / RAND_MAX * 0.1f;
    waves[4].directionAngle = (float)rand() / RAND_MAX * M_PI * 2.0f; // Random angle
}

// --- generateOceanMesh Function ---
// Initializes the grid of vertices (flat initially)
void generateOceanMesh() {
    float startX = -(GRID_SIZE_X - 1) * MESH_SPACING / 2.0f;
    float startZ = -(GRID_SIZE_Z - 1) * MESH_SPACING / 2.0f;
	float textureRepeatX = 5.0f;
	float textureRepeatZ = 5.0f; // Note: 'ty' often corresponds to Z in world space for a ground plane

    for (int i = 0; i < GRID_SIZE_X; i++) {
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            oceanMesh[i][j].x = startX + i * MESH_SPACING;
            oceanMesh[i][j].y = 0.0f; // Start flat
            oceanMesh[i][j].z = startZ + j * MESH_SPACING;
			// Example: Make the texture repeat 5 times across the width and 5 times across the depth
		
			oceanMesh[i][j].tx = (float)i / (GRID_SIZE_X - 1) * textureRepeatX;
			oceanMesh[i][j].ty = (float)j / (GRID_SIZE_Z - 1) * textureRepeatZ;
					// Normals will be calculated dynamically in updateOceanWaves
        }
    }
}

// --- updateOceanWaves Function ---
// Deforms the ocean mesh to create waves and recalculates normals
void updateOceanWaves() {
    glEnable(GL_LIGHTING);
    for (int i = 0; i < GRID_SIZE_X; i++) {
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            float x_coord = oceanMesh[i][j].x;
            float z_coord = oceanMesh[i][j].z;

            float y_total = 0.0f;
            float dy_dx_total = 0.0f;
            float dy_dz_total = 0.0f;

            // Combine multiple sine waves for more complex motion
            for (int k = 0; k < NUM_WAVE_COMPONENTS; k++) {
                float wave_x = x_coord * cos(waves[k].directionAngle) - z_coord * sin(waves[k].directionAngle);
                float wave_z = x_coord * sin(waves[k].directionAngle) + z_coord * cos(waves[k].directionAngle);

                // Wave height calculation for current component
                y_total += waves[k].amplitude * sin(
                    wave_x * waves[k].frequencyX +
                    wave_z * waves[k].frequencyZ +
                    waveAnimationTime * waves[k].speed
                );

                // Approximate derivatives for normal calculation
                // dy/dx for a single sine wave A*sin(kx + kz + wt)
                // d(sin(u))/dx = cos(u) * du/dx
                // du/dx = kx * cos(direction) + kz * sin(direction)

                float term = wave_x * waves[k].frequencyX + wave_z * waves[k].frequencyZ + waveAnimationTime * waves[k].speed;
                float cos_term = cos(term);

                // Contribution to dy/dx
                dy_dx_total += waves[k].amplitude * cos_term * (waves[k].frequencyX * cos(waves[k].directionAngle) + waves[k].frequencyZ * sin(waves[k].directionAngle));

                // Contribution to dy/dz
                dy_dz_total += waves[k].amplitude * cos_term * (waves[k].frequencyZ * cos(waves[k].directionAngle) - waves[k].frequencyX * sin(waves[k].directionAngle)); // Corrected for rotation
            }

            oceanMesh[i][j].y = y_total;

            // --- Calculate Normals (sum of normals from each component, then normalize) ---
            // The normal vector N for a surface y = f(x,z) is proportional to (-dy/dx, 1, -dy/dz)
            float nx = -dy_dx_total;
            float ny = 1.0f;
            float nz = -dy_dz_total;

            // Normalize the normal vector
            float length = sqrtf(nx*nx + ny*ny + nz*nz);
            if (length > 0.00001f) { // Avoid division by zero
                oceanMesh[i][j].nx = nx / length;
                oceanMesh[i][j].ny = ny / length;
                oceanMesh[i][j].nz = nz / length;
            } else { // Fallback for flat regions
                oceanMesh[i][j].nx = 0.0f;
                oceanMesh[i][j].ny = 1.0f;
                oceanMesh[i][j].nz = 0.0f;
            }
        }
    }
}

// Smooth step function for camera easing
float scene6_smoothStep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

// Camera animation function for ocean tour
void scene6_updateCameraAnimation(float deltaTime) {
    if (scene6_animationComplete) return;
    
    scene6_cameraAnimationTime += deltaTime;
    float t = scene6_cameraAnimationTime / scene6_animationDuration;
    
    if (t >= 1.0f) {
        t = 1.0f;
        scene6_animationComplete = true;
    }
    
    // Apply smooth easing
    float smoothT = scene6_smoothStep(t);
    
    // Camera moves in a circular path around the ocean
    // Complete 1 full rotation around the ocean
    float angle = smoothT * 2.0f * M_PI;  // Full 360 degree rotation
    
    // Radius of circular path
    float radius = 35.0f + sinf(smoothT * M_PI) * 10.0f;  // Varies between 25 and 45
    
    // Calculate camera position on circular path
    scene6_cameraX = radius * cosf(angle);
    scene6_cameraZ = radius * sinf(angle);
    
    // Camera height varies smoothly - rises and falls
    scene6_cameraY = 8.0f + sinf(smoothT * 2.0f * M_PI) * 5.0f;  // Varies between 3 and 13
    
    // Always look at the center of the ocean (where moon reflection is)
    scene6_lookAtX = 0.0f;
    scene6_lookAtY = 2.0f;  // Look slightly above water level
    scene6_lookAtZ = 0.0f;
    
    // Update global camera position
    cameraX = scene6_cameraX;
    cameraY = scene6_cameraY;
    cameraZ = scene6_cameraZ;
    lookAtX = scene6_lookAtX;
    lookAtY = scene6_lookAtY;
    lookAtZ = scene6_lookAtZ;
}

void update_scene_6(void)
{
    // Update camera animation for ocean tour
    //scene6_updateCameraAnimation(0.016f); // Assuming ~60 FPS (16ms per frame)

    // Update fade effect
    updateFadeEffect();
    
    updateOceanWaves(); // Update wave positions and normals
	
	// Update animation time for next frame
    waveAnimationTime += 2.0f; // Adjust this value to change wave speed
	
    updateRain(0.16f);
    
    // Update ripples
    updateRipples(0.016f);
    
    // Update lightning system
    scene6_updateLightning(0.016f);
    
    // Update bioluminescent particles
    updateBiolumParticles(0.016f);
    
    // Update foam particles
    updateFoamParticles(0.016f);
    
    // Update clouds
    updateClouds(0.016f);
    
    // Create ripples when rain hits water surface
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Check if raindrop is near water surface (adjust waterLevel as needed)
        if (rainDrops[i].y <= 2.0f && rainDrops[i].y >= 0.0f) {
            // Create a ripple at this position
            createRipple(rainDrops[i].x, rainDrops[i].z);
            // Move raindrop below surface to prevent multiple ripples
            rainDrops[i].y = -10.0f;
        }
    }

    // Fade out removed - only fade in at scene start
}

// --- Ripple System Implementation ---

void initRipples() {
    // Initialize all ripples as inactive
    for (int i = 0; i < MAX_RIPPLES; i++) {
        ripples[i].active = false;
        ripples[i].age = 0.0f;
    }
}

void createRipple(float x, float z) {
    // Find an inactive ripple slot
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (!ripples[i].active) {
            ripples[i].x = x;
            ripples[i].z = z;
            ripples[i].age = 0.0f;
            ripples[i].active = true;
            return;
        }
    }
    // If all slots are full, replace oldest ripple
    int oldestIndex = 0;
    float maxAge = ripples[0].age;
    for (int i = 1; i < MAX_RIPPLES; i++) {
        if (ripples[i].age > maxAge) {
            maxAge = ripples[i].age;
            oldestIndex = i;
        }
    }
    ripples[oldestIndex].x = x;
    ripples[oldestIndex].z = z;
    ripples[oldestIndex].age = 0.0f;
    ripples[oldestIndex].active = true;
}

void updateRipples(float deltaTime) {
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (ripples[i].active) {
            ripples[i].age += deltaTime;
            // Deactivate ripple if it's too old
            if (ripples[i].age > RIPPLE_LIFETIME) {
                ripples[i].active = false;
            }
        }
    }
}

float getRippleHeightAt(float x, float z) {
    float totalHeight = 0.0f;
    
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (!ripples[i].active) continue;
        
        // Calculate distance from this point to ripple center
        float dx = x - ripples[i].x;
        float dz = z - ripples[i].z;
        float distance = sqrtf(dx * dx + dz * dz);
        
        // Calculate ripple radius based on age
        float rippleRadius = ripples[i].age * RIPPLE_SPEED;
        
        // Calculate amplitude (fades over lifetime)
        float lifetimeRatio = ripples[i].age / RIPPLE_LIFETIME;
        float amplitude = RIPPLE_AMPLITUDE * (1.0f - lifetimeRatio);
        
        // Check if this point is near the ripple wavefront
        float waveFrontThickness = 2.0f;
        if (distance >= rippleRadius - waveFrontThickness && 
            distance <= rippleRadius + waveFrontThickness) {
            // Calculate wave height using sine function
            float wavePosition = (distance - rippleRadius) / waveFrontThickness;
            float height = amplitude * sinf(wavePosition * 3.14159f);
            totalHeight += height;
        }
    }
    
    return totalHeight;
}

void drawRipples() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Draw each active ripple as concentric circles
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (!ripples[i].active) continue;
        
        // Calculate ripple properties
        float rippleRadius = ripples[i].age * RIPPLE_SPEED;
        float lifetimeRatio = ripples[i].age / RIPPLE_LIFETIME;
        float alpha = 0.25f * (1.0f - lifetimeRatio); // More transparent, fade over lifetime
        
        // Draw multiple concentric rings for better visibility
        for (int ring = 0; ring < 2; ring++) {
            float ringOffset = ring * 0.5f;
            float currentRadius = rippleRadius + ringOffset;
            
            glBegin(GL_LINE_LOOP);
            glColor4f(1.0f, 1.0f, 1.0f, alpha * 0.8f);
            
            int segments = 32;
            for (int seg = 0; seg < segments; seg++) {
                float angle = (seg / (float)segments) * 2.0f * 3.14159f;
                float x = ripples[i].x + cosf(angle) * currentRadius;
                float z = ripples[i].z + sinf(angle) * currentRadius;
                
                // Draw below water surface for subtle effect
                float y = -0.8f; // Below water surface
                
                glVertex3f(x, y, z);
            }
            glEnd();
        }
    }
    
    glDisable(GL_BLEND);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f); // Reset color
}

// --- Lightning System Implementation for Scene 6 ---

void scene6_initLightning() {
    scene6_lightningActive = false;
    scene6_lightningIntensity = 0.0f;
    scene6_lightningTimer = 0.0f;
    scene6_lightningCooldown = 0.0f;
    
    // Random initial delay before first lightning (3-8 seconds)
    scene6_nextLightningDelay = 3.0f + ((rand() % 1000) / 1000.0f) * 5.0f;
}

void scene6_updateLightning(float deltaTime) {
    scene6_lightningTimer += deltaTime;
    
    // Update cooldown
    if (scene6_lightningCooldown > 0.0f) {
        scene6_lightningCooldown -= deltaTime;
    }
    
    // Check if we should trigger lightning
    if (!scene6_lightningActive && scene6_lightningCooldown <= 0.0f && scene6_lightningTimer >= scene6_nextLightningDelay) {
        // Trigger lightning strike
        scene6_lightningActive = true;
        scene6_lightningIntensity = 1.0f;
        scene6_lightningTimer = 0.0f;
        
        // Random position over ocean
        scene6_boltX = (((rand() % 1000) / 1000.0f) - 0.5f) * 40.0f;
        scene6_boltZ = (((rand() % 1000) / 1000.0f) - 0.5f) * 40.0f;
        
        // Set cooldown (minimum 2 seconds between strikes)
        scene6_lightningCooldown = 2.0f;
        
        // Random delay for next lightning (5-15 seconds)
        scene6_nextLightningDelay = 5.0f + ((rand() % 1000) / 1000.0f) * 10.0f;
    }
    
    // Fade out lightning
    if (scene6_lightningActive) {
        scene6_lightningIntensity *= 0.85f; // Quick fade
        
        if (scene6_lightningIntensity < 0.05f) {
            scene6_lightningActive = false;
            scene6_lightningIntensity = 0.0f;
        }
    }
}

void scene6_drawLightningFlash() {
    if (!scene6_lightningActive || scene6_lightningIntensity < 0.05f) {
        return; // No flash to draw
    }
    
    // Save current matrices and switch to 2D overlay mode
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 800, 0, 600, -1, 1); // Adjust to your window size
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Draw white flash overlay
    float alpha = scene6_lightningIntensity * 0.4f; // Max 40% opacity
    glColor4f(1.0f, 1.0f, 1.0f, alpha);
    
    glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(800, 0);
        glVertex2f(800, 600);
        glVertex2f(0, 600);
    glEnd();
    
    // Restore states
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

void scene6_drawLightningBolt() {
    if (!scene6_lightningActive || scene6_lightningIntensity < 0.2f) {
        return; // Draw bolt when intensity is above 0.2 (visible longer)
    }
    
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glLineWidth(4.0f);
    
    float boltStartY = 55.0f; // Start high in sky
    float boltEndY = 0.0f;     // Hit water surface
    
    // Draw main lightning bolt (zigzag pattern)
    glBegin(GL_LINE_STRIP);
    
    float alpha = scene6_lightningIntensity;
    glColor4f(1.0f, 1.0f, 0.95f, alpha); // Bright yellow-white
    
    int segments = 10;
    float currentY = boltStartY;
    float currentX = scene6_boltX;
    float currentZ = scene6_boltZ;
    
    glVertex3f(currentX, currentY, currentZ);
    
    for (int i = 1; i < segments; i++) {
        float progress = i / (float)segments;
        currentY = boltStartY - progress * (boltStartY - boltEndY);
        
        // Random zigzag offset
        float zigzagX = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.5f;
        float zigzagZ = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.5f;
        
        currentX = scene6_boltX + zigzagX;
        currentZ = scene6_boltZ + zigzagZ;
        
        glVertex3f(currentX, currentY, currentZ);
    }
    
    // End at water surface
    glVertex3f(scene6_boltX, boltEndY, scene6_boltZ);
    
    glEnd();
    
    // Draw glow around bolt
    glLineWidth(8.0f);
    glBegin(GL_LINE_STRIP);
    
    glColor4f(0.8f, 0.9f, 1.0f, alpha * 0.3f); // Bluish glow
    
    currentY = boltStartY;
    currentX = scene6_boltX;
    currentZ = scene6_boltZ;
    
    glVertex3f(currentX, currentY, currentZ);
    
    for (int i = 1; i < segments; i++) {
        float progress = i / (float)segments;
        currentY = boltStartY - progress * (boltStartY - boltEndY);
        
        float zigzagX = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.5f;
        float zigzagZ = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.5f;
        
        currentX = scene6_boltX + zigzagX;
        currentZ = scene6_boltZ + zigzagZ;
        
        glVertex3f(currentX, currentY, currentZ);
    }
    
    glVertex3f(scene6_boltX, boltEndY, scene6_boltZ);
    
    glEnd();
    
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- Bioluminescent Particle System Implementation ---

void initBiolumParticles() {
    for (int i = 0; i < NUM_BIOLUM_PARTICLES; i++) {
        // Random position in ocean area, near surface
        biolumParticles[i].x = (((rand() % 1000) / 1000.0f) - 0.5f) * 80.0f; // -40 to 40
        biolumParticles[i].y = -1.0f - ((rand() % 1000) / 1000.0f) * 4.0f;  // -1 to -5 (below surface)
        biolumParticles[i].z = (((rand() % 1000) / 1000.0f) - 0.5f) * 80.0f; // -40 to 40
        
        // Slow drifting velocity
        biolumParticles[i].vx = (((rand() % 1000) / 1000.0f) - 0.5f) * 0.3f;
        biolumParticles[i].vy = (((rand() % 1000) / 1000.0f) - 0.5f) * 0.1f; // Mostly horizontal
        biolumParticles[i].vz = (((rand() % 1000) / 1000.0f) - 0.5f) * 0.3f;
        
        // Glow properties
        biolumParticles[i].baseBrightness = 0.3f + ((rand() % 1000) / 1000.0f) * 0.6f; // 0.3-0.9
        biolumParticles[i].brightness = biolumParticles[i].baseBrightness;
        biolumParticles[i].pulsePhase = ((rand() % 1000) / 1000.0f) * 6.28318f; // Random phase 0-2π
        biolumParticles[i].pulseSpeed = 0.5f + ((rand() % 1000) / 1000.0f) * 2.0f; // 0.5-2.5
        
        // Size variation (smaller to avoid square appearance)
        biolumParticles[i].size = 1.5f + ((rand() % 1000) / 1000.0f) * 2.0f; // 1.5-3.5 pixels
        
        biolumParticles[i].disturbance = 0.0f;
    }
}

void updateBiolumParticles(float deltaTime) {
    static float time = 0.0f;
    time += deltaTime;
    
    for (int i = 0; i < NUM_BIOLUM_PARTICLES; i++) {
        // Update position with slow drift
        biolumParticles[i].x += biolumParticles[i].vx * deltaTime;
        biolumParticles[i].y += biolumParticles[i].vy * deltaTime;
        biolumParticles[i].z += biolumParticles[i].vz * deltaTime;
        
        // Wrap around ocean boundaries
        if (biolumParticles[i].x < -40.0f) biolumParticles[i].x = 40.0f;
        if (biolumParticles[i].x > 40.0f) biolumParticles[i].x = -40.0f;
        if (biolumParticles[i].z < -40.0f) biolumParticles[i].z = 40.0f;
        if (biolumParticles[i].z > 40.0f) biolumParticles[i].z = -40.0f;
        
        // Keep near surface
        if (biolumParticles[i].y < -6.0f) biolumParticles[i].y = -1.0f;
        if (biolumParticles[i].y > -0.5f) biolumParticles[i].y = -5.0f;
        
        // Pulsing glow effect (sine wave)
        float pulse = sinf(time * biolumParticles[i].pulseSpeed + biolumParticles[i].pulsePhase);
        pulse = (pulse + 1.0f) / 2.0f; // Normalize to 0-1
        
        // Check wave disturbance - particles glow brighter when waves pass
        float waveHeight = 0.0f;
        for (int k = 0; k < NUM_WAVE_COMPONENTS; k++) {
            float wave_x = biolumParticles[i].x * cosf(waves[k].directionAngle) - 
                          biolumParticles[i].z * sinf(waves[k].directionAngle);
            float wave_z = biolumParticles[i].x * sinf(waves[k].directionAngle) + 
                          biolumParticles[i].z * cosf(waves[k].directionAngle);
            
            waveHeight += waves[k].amplitude * sinf(
                wave_x * waves[k].frequencyX +
                wave_z * waves[k].frequencyZ +
                waveAnimationTime * waves[k].speed
            );
        }
        
        // Disturbance factor based on wave height (higher waves = more glow)
        biolumParticles[i].disturbance = fabsf(waveHeight) * 0.5f;
        
        // Combine base brightness, pulse, and disturbance
        biolumParticles[i].brightness = biolumParticles[i].baseBrightness * 
                                        (0.7f + pulse * 0.3f) + 
                                        biolumParticles[i].disturbance;
        
        // Clamp brightness
        if (biolumParticles[i].brightness > 1.5f) biolumParticles[i].brightness = 1.5f;
        if (biolumParticles[i].brightness < 0.2f) biolumParticles[i].brightness = 0.2f;
    }
}

void drawBiolumParticles() {
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
    glDepthMask(GL_FALSE); // Don't write to depth buffer for transparent particles
    
    // Enable point smoothing for circular points (not squares)
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    
    for (int i = 0; i < NUM_BIOLUM_PARTICLES; i++) {
        float brightness = biolumParticles[i].brightness;
        
        // Color: cyan-blue to green based on brightness
        float r = 0.0f + brightness * 0.1f;
        float g = 0.4f + brightness * 0.6f; // More green
        float b = 0.6f + brightness * 0.4f; // Blue-cyan
        float alpha = brightness * 0.8f;
        
        // Draw particle core
        glPointSize(biolumParticles[i].size);
        glBegin(GL_POINTS);
        glColor4f(r, g, b, alpha);
        glVertex3f(biolumParticles[i].x, biolumParticles[i].y, biolumParticles[i].z);
        glEnd();
        
        // Draw glow halo (larger, more transparent)
        glPointSize(biolumParticles[i].size * 1.0f);
        glBegin(GL_POINTS);
        glColor4f(r * 0.7f, g * 0.9f, b * 0.9f, alpha * 0.3f);
        glVertex3f(biolumParticles[i].x, biolumParticles[i].y, biolumParticles[i].z);
        glEnd();
        
        // Draw outer glow (even larger, very transparent)
        glPointSize(biolumParticles[i].size * 2.0f);
        glBegin(GL_POINTS);
        glColor4f(r * 0.5f, g * 0.8f, b, alpha * 0.15f);
        glVertex3f(biolumParticles[i].x, biolumParticles[i].y, biolumParticles[i].z);
        glEnd();
    }
    
    glDisable(GL_POINT_SMOOTH);
    glDepthMask(GL_TRUE); // Re-enable depth writing
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- Wave Foam System Implementation ---

void initFoamParticles() {
    // Initialize all foam particles as inactive
    for (int i = 0; i < NUM_FOAM_PARTICLES; i++) {
        foamParticles[i].active = false;
        foamParticles[i].lifetime = 0.0f;
        foamParticles[i].alpha = 0.0f;
    }
}

float getWaveHeightAt(float x, float z) {
    // Calculate wave height at a specific position
    float y_total = 0.0f;
    
    for (int k = 0; k < NUM_WAVE_COMPONENTS; k++) {
        float wave_x = x * cosf(waves[k].directionAngle) - z * sinf(waves[k].directionAngle);
        float wave_z = x * sinf(waves[k].directionAngle) + z * cosf(waves[k].directionAngle);
        
        y_total += waves[k].amplitude * sinf(
            wave_x * waves[k].frequencyX +
            wave_z * waves[k].frequencyZ +
            waveAnimationTime * waves[k].speed
        );
    }
    
    return y_total;
}

void createFoamParticle(float x, float y, float z, float waveHeight) {
    // Create a cluster of foam particles for more realistic appearance
    int clusterSize = 3 + (rand() % 5); // 3-7 particles per cluster
    
    for (int cluster = 0; cluster < clusterSize; cluster++) {
        // Find an inactive particle slot
        for (int i = 0; i < NUM_FOAM_PARTICLES; i++) {
            if (!foamParticles[i].active) {
                // Cluster particles around the foam center
                float spreadRadius = 0.5f + ((rand() % 1000) / 1000.0f) * 2.0f;
                float angle = ((rand() % 1000) / 1000.0f) * 6.28318f;
                float distance = ((rand() % 1000) / 1000.0f) * spreadRadius;
                
                foamParticles[i].x = x + cosf(angle) * distance;
                foamParticles[i].y = y;
                foamParticles[i].z = z + sinf(angle) * distance;
                
                // More varied velocity for spreading effect
                foamParticles[i].vx = (((rand() % 1000) / 1000.0f) - 0.5f) * 1.0f;
                foamParticles[i].vy = -0.05f - ((rand() % 1000) / 1000.0f) * 0.1f; // Sink very slowly
                foamParticles[i].vz = (((rand() % 1000) / 1000.0f) - 0.5f) * 1.0f;
                
                // More varied alpha and density
                foamParticles[i].density = 0.5f + ((rand() % 1000) / 1000.0f) * 0.5f;
                foamParticles[i].alpha = foamParticles[i].density;
                foamParticles[i].lifetime = 0.0f;
                foamParticles[i].maxLifetime = 2.0f + ((rand() % 1000) / 1000.0f) * 3.0f; // 2-5 seconds
                foamParticles[i].size = 1.5f + ((rand() % 1000) / 1000.0f) * 4.0f; // 1.5-5.5 pixels
                foamParticles[i].spreadRadius = spreadRadius;
                foamParticles[i].active = true;
                break;
            }
        }
    }
}

void updateFoamParticles(float deltaTime) {
    static float foamSpawnTimer = 0.0f;
    foamSpawnTimer += deltaTime;
    
    // Sample wave heights at multiple points and create foam on crests
    if (foamSpawnTimer > 0.08f) { // Spawn foam every 80ms
        foamSpawnTimer = 0.0f;
        
        // Sample multiple points across the ocean
        for (int samples = 0; samples < 3; samples++) {
            float sampleX = (((rand() % 1000) / 1000.0f) - 0.5f) * 80.0f;
            float sampleZ = (((rand() % 1000) / 1000.0f) - 0.5f) * 80.0f;
            
            float waveHeight = getWaveHeightAt(sampleX, sampleZ);
            
            // Create foam if wave is above threshold
            if (waveHeight > FOAM_HEIGHT_THRESHOLD) {
                createFoamParticle(sampleX, waveHeight, sampleZ, waveHeight);
            }
        }
    }
    
    // Update existing foam particles
    for (int i = 0; i < NUM_FOAM_PARTICLES; i++) {
        if (!foamParticles[i].active) continue;
        
        foamParticles[i].lifetime += deltaTime;
        
        // Update position with spreading behavior
        foamParticles[i].x += foamParticles[i].vx * deltaTime;
        foamParticles[i].z += foamParticles[i].vz * deltaTime;
        
        // Slow down velocity over time (friction)
        foamParticles[i].vx *= 0.98f;
        foamParticles[i].vz *= 0.98f;
        
        // Update position to follow wave surface
        float waveHeight = getWaveHeightAt(foamParticles[i].x, foamParticles[i].z);
        foamParticles[i].y = waveHeight + 0.05f; // Very close to wave surface
        
        // Fade out over lifetime with better curve
        float lifeRatio = foamParticles[i].lifetime / foamParticles[i].maxLifetime;
        float fadeMultiplier = 1.0f - (lifeRatio * lifeRatio); // Quadratic fade (slower at first)
        foamParticles[i].alpha = fadeMultiplier * foamParticles[i].density * 0.9f;
        
        // Deactivate if too old
        if (foamParticles[i].lifetime > foamParticles[i].maxLifetime) {
            foamParticles[i].active = false;
        }
    }
}

void drawFoamParticles() {
    // Keep lighting and fog enabled for realistic shading
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    
    // Set foam material properties (reflective like water foam)
    GLfloat foam_ambient[] = {0.3f, 0.32f, 0.35f, 1.0f};      // Dim ambient
    GLfloat foam_diffuse[] = {0.9f, 0.92f, 0.95f, 1.0f};      // Bright diffuse (cream-white)
    GLfloat foam_specular[] = {0.6f, 0.65f, 0.7f, 1.0f};      // Some specularity
    GLfloat foam_shininess = 20.0f;                            // Slight shine
    
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, foam_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, foam_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, foam_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, foam_shininess);
    
    // Draw in multiple passes for better depth
    // Pass 1: Outer soft glow (affected by lighting)
    for (int i = 0; i < NUM_FOAM_PARTICLES; i++) {
        if (!foamParticles[i].active) continue;
        
        float alpha = foamParticles[i].alpha;
        if (alpha < 0.05f) continue;
        
        // Adjust material alpha for this pass
        GLfloat glow_diffuse[] = {0.7f, 0.75f, 0.8f, alpha * 0.2f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, glow_diffuse);
        
        glPointSize(foamParticles[i].size * 2.5f);
        glBegin(GL_POINTS);
        glVertex3f(foamParticles[i].x, foamParticles[i].y, foamParticles[i].z);
        glEnd();
    }
    
    // Pass 2: Middle layer (brighter, affected by lighting)
    for (int i = 0; i < NUM_FOAM_PARTICLES; i++) {
        if (!foamParticles[i].active) continue;
        
        float alpha = foamParticles[i].alpha;
        if (alpha < 0.05f) continue;
        
        GLfloat mid_diffuse[] = {0.85f, 0.88f, 0.92f, alpha * 0.5f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mid_diffuse);
        
        glPointSize(foamParticles[i].size * 1.5f);
        glBegin(GL_POINTS);
        glVertex3f(foamParticles[i].x, foamParticles[i].y, foamParticles[i].z);
        glEnd();
    }
    
    // Pass 3: Core - bright cream-white (affected by lighting)
    for (int i = 0; i < NUM_FOAM_PARTICLES; i++) {
        if (!foamParticles[i].active) continue;
        
        float alpha = foamParticles[i].alpha;
        if (alpha < 0.05f) continue;
        
        GLfloat core_diffuse[] = {0.95f, 0.94f, 0.91f, alpha * 0.85f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, core_diffuse);
        
        glPointSize(foamParticles[i].size);
        glBegin(GL_POINTS);
        glVertex3f(foamParticles[i].x, foamParticles[i].y, foamParticles[i].z);
        glEnd();
    }
    
    glDisable(GL_POINT_SMOOTH);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    
    // Reset material to default
    GLfloat default_ambient[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat default_diffuse[] = {0.8f, 0.8f, 0.8f, 1.0f};
    GLfloat default_specular[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, default_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, default_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, default_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);
}

// --- 3D Cloud System Implementation ---

void initClouds() {
    for (int i = 0; i < NUM_CLOUDS; i++) {
        // Position clouds in sky, spread around the moon area
        clouds[i].x = (((rand() % 1000) / 1000.0f) - 0.5f) * 120.0f;  // -60 to 60
        clouds[i].y = 35.0f + ((rand() % 1000) / 1000.0f) * 25.0f;    // 35-60 (below/around moon)
        clouds[i].z = -60.0f - ((rand() % 1000) / 1000.0f) * 40.0f;   // -60 to -100 (distance)
        
        // Moderate drift velocity (faster movement)
        clouds[i].vx = 2.0f + ((rand() % 1000) / 1000.0f) * 3.0f;     // 2-5 units/sec
        clouds[i].vy = -0.2f + ((rand() % 1000) / 1000.0f) * 0.4f;    // Slight vertical drift
        clouds[i].vz = 0.0f;
        
        // Cloud size and density
        clouds[i].scale = 3.0f + ((rand() % 1000) / 1000.0f) * 4.0f;  // 3-7 units
        clouds[i].density = 0.3f + ((rand() % 1000) / 1000.0f) * 0.4f; // 0.3-0.7 opacity
        
        // Generate individual puffs for volumetric appearance
        for (int j = 0; j < CLOUD_PUFFS_PER_CLOUD; j++) {
            // Random offset from cloud center
            clouds[i].puffOffsets[j][0] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            clouds[i].puffOffsets[j][1] = (((rand() % 1000) / 1000.0f) - 0.5f) * 1.5f;
            clouds[i].puffOffsets[j][2] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            
            // Random puff size
            clouds[i].puffSizes[j] = 0.5f + ((rand() % 1000) / 1000.0f) * 1.0f; // 0.5-1.5
        }
    }
}

void updateClouds(float deltaTime) {
    for (int i = 0; i < NUM_CLOUDS; i++) {
        // Update position (drift across sky)
        clouds[i].x += clouds[i].vx * deltaTime;
        clouds[i].y += clouds[i].vy * deltaTime;
        clouds[i].z += clouds[i].vz * deltaTime;
        
        // Wrap around when clouds move too far
        if (clouds[i].x > 80.0f) {
            clouds[i].x = -80.0f;
        }
        if (clouds[i].x < -80.0f) {
            clouds[i].x = 80.0f;
        }
        
        // Keep clouds in vertical range
        if (clouds[i].y > 65.0f) clouds[i].y = 35.0f;
        if (clouds[i].y < 30.0f) clouds[i].y = 60.0f;
    }
}

void drawClouds() {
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
    
    for (int i = 0; i < NUM_CLOUDS; i++) {
        // Draw each cloud as multiple overlapping spheres (puffs)
        for (int j = 0; j < CLOUD_PUFFS_PER_CLOUD; j++) {
            float puffX = clouds[i].x + clouds[i].puffOffsets[j][0] * clouds[i].scale;
            float puffY = clouds[i].y + clouds[i].puffOffsets[j][1] * clouds[i].scale;
            float puffZ = clouds[i].z + clouds[i].puffOffsets[j][2] * clouds[i].scale;
            float puffSize = clouds[i].puffSizes[j] * clouds[i].scale;
            
            // Adjust material alpha for this puff
            GLfloat puff_diffuse[] = {0.85f, 0.88f, 0.92f, clouds[i].density};
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, puff_diffuse);
            
            glPushMatrix();
            glTranslatef(puffX, puffY, puffZ);
            gluSphere(quadric, puffSize, 16, 16);  // Medium detail spheres
            glPopMatrix();
        }
    }
    
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    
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

void uninitialize_scene_6(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    

    if(moonTextureID)
    {
        glDeleteTextures(1, &moonTextureID);
        moonTextureID = 0;
    }
}

// Draw mountain terrain in the background around the ocean (same as Scene 2 & 4)
void scene6_drawMountainTerrain()
{
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glDisable(GL_TEXTURE_2D);
    
    // Disable depth writing for mountains (draw them in background)
    glDepthMask(GL_FALSE);
    
    // Mountain parameters
    const int numMountains = 12; // Mountains around the perimeter
    const float mountainDistance = 120.0f; // Distance from center
    const float mountainBaseWidth = 30.0f;
    const float mountainHeight = 40.0f;
    
    // Draw mountains in a circle around the ocean
    for (int i = 0; i < numMountains; i++)
    {
        float angle = (i * 360.0f / numMountains) * 3.14159f / 180.0f;
        float x = mountainDistance * cosf(angle);
        float z = mountainDistance * sinf(angle);
        
        // Vary mountain height and width for natural look
        float heightVar = 1.0f + (i % 3) * 0.3f; // 1.0, 1.3, 1.6
        float widthVar = 1.0f + ((i + 1) % 4) * 0.2f; // 1.0, 1.2, 1.4, 1.6
        
        float height = mountainHeight * heightVar;
        float width = mountainBaseWidth * widthVar;
        
        glPushMatrix();
        glTranslatef(x, 0.0f, z);
        
        // Rotate mountain to face the ocean
        float rotAngle = atan2f(x, z) * 180.0f / 3.14159f;
        glRotatef(rotAngle, 0.0f, 1.0f, 0.0f);
        
        // Draw main mountain peak (large triangle) - extend base below ground
        float baseY = -5.0f; // Extend below ground level to hide gaps
        
        glBegin(GL_TRIANGLES);
        
        // Front face - medium gray with blue tint for ocean scene
        glColor3f(0.4f, 0.42f, 0.5f);
        glNormal3f(0.0f, 0.5f, 1.0f);
        glVertex3f(-width/2, baseY, 0.0f);
        glVertex3f(width/2, baseY, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        
        // Left face - lighter (moonlit)
        glColor3f(0.5f, 0.52f, 0.6f);
        glNormal3f(-0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(-width/2, baseY, 0.0f);
        glVertex3f(-width/4, baseY, -width/3);
        
        // Right face - medium gray
        glColor3f(0.45f, 0.47f, 0.55f);
        glNormal3f(0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(width/4, baseY, -width/3);
        glVertex3f(width/2, baseY, 0.0f);
        
        // Back face - darker but visible
        glColor3f(0.35f, 0.37f, 0.45f);
        glNormal3f(0.0f, 0.5f, -1.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(-width/4, baseY, -width/3);
        glVertex3f(width/4, baseY, -width/3);
        
        glEnd();
        
        // Add snow cap on peak (white triangle)
        float snowHeight = height * 0.3f; // Top 30% is snow
        float snowWidth = width * 0.3f;
        
        glBegin(GL_TRIANGLES);
        glColor3f(0.9f, 0.9f, 0.95f); // White snow
        
        // Front snow face
        glNormal3f(0.0f, 0.5f, 1.0f);
        glVertex3f(-snowWidth/2, height - snowHeight, 0.0f);
        glVertex3f(snowWidth/2, height - snowHeight, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        
        // Left snow face
        glNormal3f(-0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(-snowWidth/2, height - snowHeight, 0.0f);
        glVertex3f(-snowWidth/4, height - snowHeight, -snowWidth/3);
        
        // Right snow face
        glNormal3f(0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(snowWidth/4, height - snowHeight, -snowWidth/3);
        glVertex3f(snowWidth/2, height - snowHeight, 0.0f);
        
        // Back snow face
        glNormal3f(0.0f, 0.5f, -1.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(-snowWidth/4, height - snowHeight, -snowWidth/3);
        glVertex3f(snowWidth/4, height - snowHeight, -snowWidth/3);
        
        glEnd();
        
        // Add smaller secondary peaks for more detail
        if (i % 2 == 0) // Every other mountain gets extra peaks
        {
            // Left secondary peak
            glPushMatrix();
            glTranslatef(-width * 0.4f, 0.0f, -width * 0.2f);
            glBegin(GL_TRIANGLES);
            glColor3f(0.45f, 0.47f, 0.55f);
            glNormal3f(0.0f, 0.5f, 1.0f);
            glVertex3f(-width/4, baseY, 0.0f);
            glVertex3f(width/4, baseY, 0.0f);
            glVertex3f(0.0f, height * 0.6f, 0.0f);
            glEnd();
            glPopMatrix();
            
            // Right secondary peak
            glPushMatrix();
            glTranslatef(width * 0.4f, 0.0f, -width * 0.2f);
            glBegin(GL_TRIANGLES);
            glColor3f(0.42f, 0.44f, 0.52f);
            glNormal3f(0.0f, 0.5f, 1.0f);
            glVertex3f(-width/4, baseY, 0.0f);
            glVertex3f(width/4, baseY, 0.0f);
            glVertex3f(0.0f, height * 0.5f, 0.0f);
            glEnd();
            glPopMatrix();
        }
        
        glPopMatrix();
    }
    
    // Draw foothills (lower, rounder mountains in between)
    for (int i = 0; i < numMountains * 2; i++)
    {
        float angle = (i * 180.0f / numMountains) * 3.14159f / 180.0f;
        float distance = mountainDistance * 0.7f; // Closer than main mountains
        float x = distance * cosf(angle);
        float z = distance * sinf(angle);
        
        float height = mountainHeight * 0.4f; // Lower hills
        float width = mountainBaseWidth * 0.8f;
        
        glPushMatrix();
        glTranslatef(x, 0.0f, z);
        
        // Draw rounded hill using multiple triangles - extend base below ground
        float hillBaseY = -3.0f; // Extend below ground
        
        glBegin(GL_TRIANGLE_FAN);
        glColor3f(0.2f, 0.4f, 0.2f); // Greenish hills
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(0.0f, height, 0.0f); // Peak
        
        // Create circular base
        for (int j = 0; j <= 8; j++)
        {
            float hillAngle = j * 45.0f * 3.14159f / 180.0f;
            float hx = (width/2) * cosf(hillAngle);
            float hz = (width/2) * sinf(hillAngle);
            
            // Color variation for depth
            float colorVar = 0.15f + (j % 2) * 0.05f;
            glColor3f(0.2f + colorVar, 0.4f + colorVar, 0.2f + colorVar);
            glVertex3f(hx, hillBaseY, hz);
        }
        glEnd();
        
        glPopMatrix();
    }
    
    // Restore states
    glDepthMask(GL_TRUE); // Re-enable depth writing
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);
}