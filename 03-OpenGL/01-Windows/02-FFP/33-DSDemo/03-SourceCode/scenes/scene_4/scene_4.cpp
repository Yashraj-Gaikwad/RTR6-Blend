// TREE

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"
#include <gl/GL.h>
#include <gl/gl.h>

#define _USE_MATH_DEFINES

#include <math.h> // ensure included for sinf, cosf and M_PI

#include <time.h>   // For seeding srand()

// Assuming you have a global quadric declared similar to previous scenes:
extern GLUquadricObj* quadric;   // extern declaration
extern GLfloat white[4];          // extern declaration

// Function declarations
void scene4_updateCameraAnimation(float deltaTime);
float scene4_smoothStep(float t);

// Firefly system constants for Scene 4
#define S4_NUM_FIREFLIES 50            // Number of fireflies around tree
#define S4_FIREFLY_SIZE 0.1f          // Size of firefly billboard
#define S4_FIREFLY_MIN_HEIGHT 0.0f     // Minimum height above ground
#define S4_FIREFLY_MAX_HEIGHT 5.0f    // Maximum height (up to tree canopy)

// Falling leaves system constants for Scene 4
#define S4_NUM_FALLING_LEAVES 10       // Number of falling leaves
#define S4_LEAF_SIZE 0.5f              // Size of falling leaf (increased)
#define S4_LEAF_FALL_SPEED 0.5f        // How fast leaves fall
#define S4_LEAF_SWAY_AMOUNT 1.0f       // How much leaves sway while falling

// Structure for firefly particle
typedef struct {
    float x, y, z;          // Current position
    float baseX, baseZ;     // Base position for circular motion
    float vx, vy, vz;       // Velocity for drifting motion
    float brightness;       // Current brightness (0.0 to 1.0)
    float pulseSpeed;       // Speed of brightness pulsing
    float pulsePhase;       // Current phase of pulse
    float orbitRadius;      // Radius of circular motion
    float orbitAngle;       // Current angle in orbit
    float orbitSpeed;       // Speed of circular motion
} S4_Firefly;

// Firefly array for Scene 4
S4_Firefly scene4_fireflies[S4_NUM_FIREFLIES];

// Structure for falling leaf particle
typedef struct {
    float x, y, z;          // Current position
    float vx, vy, vz;       // Velocity
    float rotation;         // Rotation angle around Y axis
    float rotationSpeed;    // How fast leaf spins
    float swayPhase;        // Phase for side-to-side sway
    float swaySpeed;        // Speed of swaying motion
    bool active;            // Is this leaf active
} S4_FallingLeaf;

// Falling leaves array for Scene 4
S4_FallingLeaf scene4_fallingLeaves[S4_NUM_FALLING_LEAVES];

// Animal system constants for Scene 4
#define S4_NUM_BIRDS 3
#define S4_NUM_BUTTERFLIES 5
#define S4_NUM_DEER 1

// Structure for bird
typedef struct {
    float x, y, z;          // Current position
    float angle;            // Angle around tree
    float radius;           // Distance from tree center
    float height;           // Height above ground
    float speed;            // Flight speed
    float wingFlap;         // Wing flapping animation
    float flapSpeed;        // Speed of wing flapping
} S4_Bird;

// Structure for butterfly
typedef struct {
    float x, y, z;          // Current position
    float baseX, baseZ;     // Base position
    float angle;            // Current angle in figure-8 pattern
    float speed;            // Movement speed
    float wingFlap;         // Wing flapping animation
    float flapSpeed;        // Speed of wing flapping
    float height;           // Height variation
} S4_Butterfly;

// Structure for deer
typedef struct {
    float x, y, z;          // Current position
    float angle;            // Facing angle
    float walkCycle;        // Walking animation cycle
    float headBob;          // Head bobbing animation
    float neckAngle;        // Neck angle (for looking up/down)
    float tailWag;          // Tail wagging
    bool isGrazing;         // Is the deer eating
    float grazeTimer;       // Time spent grazing
    float walkSpeed;        // Movement speed
} S4_Deer;

// Animal arrays
S4_Bird scene4_birds[S4_NUM_BIRDS];
S4_Butterfly scene4_butterflies[S4_NUM_BUTTERFLIES];
S4_Deer scene4_deer[S4_NUM_DEER];

// Cloud shadow system constants
#define S4_NUM_CLOUD_SHADOWS 5
#define S4_CLOUD_SHADOW_SIZE 2.0f
#define S4_CLOUD_SHADOW_SPEED 2.0f

// Structure for cloud shadow
typedef struct {
    float x, z;             // Current position on ground
    float size;             // Size of shadow
    float speed;            // Movement speed
    float direction;        // Movement direction (angle)
    float opacity;          // Shadow opacity (0.0 to 1.0)
} S4_CloudShadow;

// Cloud shadow array
S4_CloudShadow scene4_cloudShadows[S4_NUM_CLOUD_SHADOWS];

// Lightning system variables for Scene 4
static float scene4_lightningTimer = 0.0f;
static float scene4_lightningIntensity = 0.0f;
static bool scene4_lightningActive = false;
static float scene4_lightningCooldown = 0.0f;
static float scene4_nextLightningDelay = 0.0f;

// Firefly functions for Scene 4
void scene4_initFireflies();
void scene4_updateFireflies(float deltaTime);
void scene4_drawFireflies();

// Animal functions for Scene 4
void scene4_initAnimals();
void scene4_updateAnimals(float deltaTime);
void scene4_drawAnimals();
void scene4_drawBird(float x, float y, float z, float wingAngle);
void scene4_drawButterfly(float x, float y, float z, float wingAngle);
void scene4_drawDeer(S4_Deer* deer);
void scene4_drawPineTree(float x, float y, float z, float scale);
void scene4_drawPineTrees();

// Mountain terrain function
void scene4_drawMountainTerrain();

// Falling leaves functions for Scene 4
void scene4_initFallingLeaves();
void scene4_updateFallingLeaves(float deltaTime);
void scene4_drawFallingLeaves();
void scene4_spawnFallingLeaf();

// Lightning system functions for Scene 4
void scene4_initLightning();
void scene4_updateLightning(float deltaTime);
void scene4_drawLightningFlash();

// Cloud shadow functions for Scene 4
void scene4_initCloudShadows();
void scene4_updateCloudShadows(float deltaTime);
void scene4_drawCloudShadows();
void scene4_drawLightningBolt();

// Ripple system constants for Scene 4
#define S4_MAX_RIPPLES 50           // Maximum number of active ripples
#define S4_RIPPLE_LIFETIME 1.0f     // How long ripples last (seconds)
#define S4_RIPPLE_SPEED 0.5f        // How fast ripples expand (reduced)
#define S4_GROUND_LEVEL 0.0f        // Ground level for puddle ripples

// Structure to define a water ripple
typedef struct {
    float x, z;           // Center position of ripple
    float age;            // How old the ripple is (0 = just created)
    bool active;          // Whether this ripple slot is in use
} Scene4_Ripple;

// Ripple array for Scene 4
Scene4_Ripple scene4_ripples[S4_MAX_RIPPLES];

// Ripple functions for Scene 4
void scene4_initRipples();
void scene4_createRipple(float x, float z);
void scene4_updateRipples(float deltaTime);
void scene4_drawRipples();

GLuint scene4_moonTextureID;   // OpenGL texture ID for moon texture
GLuint scene4_barkTextureID;   // OpenGL texture ID for tree bark
GLuint scene4_leafTextureID;   // OpenGL texture ID for leaves
float scene4_moonX = 0.0f, scene4_moonY = 30.0f, scene4_moonZ = 80.0f; // Moon position in scene
float scene4_moonRadius = 10.0f; // Radius of moon sphere

// 3D Cloud system constants for Scene 4
#define SCENE4_NUM_CLOUDS 15
#define SCENE4_CLOUD_PUFFS_PER_CLOUD 6

// Cloud structure for volumetric 3D clouds
typedef struct {
    float x, y, z;           // Cloud center position
    float vx, vy, vz;        // Drift velocity
    float scale;             // Overall cloud size
    float density;           // Opacity (0-1)
    float puffOffsets[SCENE4_CLOUD_PUFFS_PER_CLOUD][3];  // Offset for each puff sphere
    float puffSizes[SCENE4_CLOUD_PUFFS_PER_CLOUD];       // Size of each puff
} Scene4_Cloud;

// Cloud array for Scene 4
Scene4_Cloud scene4_clouds[SCENE4_NUM_CLOUDS];

// Cloud function declarations
void scene4_initClouds();
void scene4_updateClouds(float deltaTime);
void scene4_drawClouds();

// Scene-specific lighting properties
GLfloat scene4_light_position[] = {scene4_moonX, scene4_moonY, scene4_moonZ, 1.0f};    // Directional light (w=0)
GLfloat scene4_light_ambient[]  = {0.1f, 0.1f, 0.15f, 1.0f};   // Brighter bluish ambient light
GLfloat scene4_light_diffuse[]  = {0.2f, 0.2f, 0.3f, 1.0f};    // Much brighter diffuse light
GLfloat scene4_light_specular[] = {0.3f, 0.3f, 0.4f, 1.0f};    // Bright specular highlights

// Scene-specific camera settings
float scene4_cameraX = 0.0f;
float scene4_cameraY = 1.0f;
float scene4_cameraZ = 45.0f;
float scene4_lookAtX = 0.0f;
float scene4_lookAtY = 0.0f;
float scene4_lookAtZ = 0.0f;

// Camera animation variables for scene 4
float scene4_cameraAnimationTime = 0.0f;
float scene4_animationDuration = 15.0f; // 10 seconds for tree showcase
bool scene4_animationComplete = false;
float scene4_treeX = 0.0f; // Tree center position
float scene4_treeY = 0.0f;
float scene4_treeZ = 0.0f;
float scene4_cameraRadius = 30.0f; // Distance from tree
float scene4_cameraHeight = 8.0f;  // Camera height above ground

float growth = 1.0f;
int maxDepth = 7;
float swayAngle = 0.0f;
int pauseGrowth = 0;

int initialize_scene_4(void)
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
    
    quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricDrawStyle(quadric, GLU_FILL);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // light background

    // Setup lighting for this scene
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);  // Main light for this scene
    
    // Enable color material to allow glColor3f to affect lighting
    //glEnable(GL_COLOR_MATERIAL);
    //glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    //glEnable(GL_NORMALIZE);

    // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene4_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene4_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene4_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene4_light_specular);
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Initialize camera animation
    scene4_cameraAnimationTime = 0.0f;
    scene4_animationComplete = false;
    
    // Set initial camera position for animation (starting point of circular movement)
    scene4_cameraX = scene4_treeX + scene4_cameraRadius;
    scene4_cameraY = scene4_cameraHeight;
    scene4_cameraZ = scene4_treeZ;
    
    // Set scene-specific camera settings
    cameraX = scene4_cameraX;
    cameraY = scene4_cameraY;
    cameraZ = scene4_cameraZ;
    lookAtX = scene4_lookAtX;
    lookAtY = scene4_lookAtY;
    lookAtZ = scene4_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect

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

    if (loadPNGTexture("assests\\textures\\moon.png", &scene4_moonTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for moon texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\bark.png", &scene4_barkTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for bark texture (using chimney as fallback)\n");
        // Non-critical, tree will render without texture
    }

    if (loadPNGTexture("assests\\textures\\leaf.png", &scene4_leafTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for leaf texture (using wall as fallback)\n");
        // Non-critical, leaves will render without texture
    }
    setupFog();
    initRain();
    initGrassField();
    initFlowerField();
    scene4_initFireflies(); // Initialize firefly particle system
    scene4_initFallingLeaves(); // Initialize falling leaves system
    scene4_initLightning(); // Initialize lightning system
    scene4_initRipples(); // Initialize water ripple system
    scene4_initClouds(); // Initialize 3D cloud system
    scene4_initAnimals(); // Initialize birds and butterflies
    scene4_initCloudShadows(); // Initialize cloud shadows

    glPopAttrib();

    return 0;
}

void display_scene_4(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    void drawTriangleLeaf(float size);
	void drawBranch(float length, float width, int depth);
	void buildShadowMatrix(GLfloat shadowMat[4][4], GLfloat groundplane[4], GLfloat lightpos[4]);
	void drawShadowBranch(float length, float width, int depth);
    void scene4_drawMoon();
    void drawShadowTriangleLeaf();

    // Store current global camera settings
    float temp_cameraX = cameraX;
    float temp_cameraY = cameraY;
    float temp_cameraZ = cameraZ;
    float temp_lookAtX = lookAtX;
    float temp_lookAtY = lookAtY;
    float temp_lookAtZ = lookAtZ;
    
    // Set scene-specific camera for rendering
    cameraX = scene4_cameraX;
    cameraY = scene4_cameraY;
    cameraZ = scene4_cameraZ;
    lookAtX = scene4_lookAtX;
    lookAtY = scene4_lookAtY;
    lookAtZ = scene4_lookAtZ;
    
    //glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //glMatrixMode(GL_MODELVIEW);
    //glLoadIdentity();

    gluLookAt(cameraX, 3, cameraZ, lookAtX, 5, lookAtZ, 0, 1, 0);
    
    // Disable lighting only for skybox
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 1.0f, 1.0f);
    // Draw skybox centered on camera
    drawSkybox(50.0f, cameraX, cameraY, cameraZ);

    // Re-enable lighting for house and other objects
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);  // Main light for this scene
    
    // Ensure light parameters are set
    //glLightfv(GL_LIGHT0, GL_POSITION, scene4_light_position);
    //glLightfv(GL_LIGHT0, GL_AMBIENT, scene4_light_ambient);
    //glLightfv(GL_LIGHT0, GL_DIFFUSE, scene4_light_diffuse);
    //glLightfv(GL_LIGHT0, GL_SPECULAR, scene4_light_specular);

    setupFog();

    // Enable color material to allow glColor3f to affect lighting
    //glEnable(GL_COLOR_MATERIAL);
    //glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    //glEnable(GL_NORMALIZE);
    
    //glEnable(GL_TEXTURE_2D);

    //glDisable(GL_LIGHTING);
    //glDisable(GL_COLOR_MATERIAL);

    drawGround();

    // Build shadow matrix
    GLfloat groundPlane[4] = {0.0f, 1.0f, 0.0f, 0.0f}; // y = 0
    GLfloat shadowMat[4][4];
    buildShadowMatrix(shadowMat, groundPlane, scene4_light_position);
    
    // Draw main tree
    glPushMatrix();
    glDisable(GL_TEXTURE_2D);
    float branchLength = 3.0f * fminf(growth, 1.0f);
    float branchWidth = 0.5f;
    glTranslatef(0, 0.1f, 0);
    drawBranch(branchLength, branchWidth, 1);
    glPopMatrix();
    
    // Draw shadow of tree
    glPushMatrix();
    glMultMatrixf((GLfloat*)shadowMat);
    glTranslatef(0.0f, 0.1f, 0.0f); // avoid z-fighting
    
    //glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_LIGHTING);               // No lighting for shadow
        
    glColor4f(0.0f, 0.0f, 0.0f, 0.0f);          // Solid black shadow
    drawShadowBranch(branchLength, branchWidth, 1);
    //drawShadowTriangleLeaf();

    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL); // if you use it elsewhere
        
    glPopMatrix();

    // Re-enable lighting for house and other objects
    //glEnable(GL_LIGHTING);
    //glEnable(GL_LIGHT0);  // Main light for this scene
    
    // Enable color material to allow glColor3f to affect lighting
    //glEnable(GL_COLOR_MATERIAL);
    
    // Reset color to white before drawing clouds (tree uses green color)
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Draw clouds in sky near moon
    scene4_drawClouds();
    
    glColor3f(1.0f, 1.0f, 1.0f);
    scene4_drawMoon();
    
    // Disable texturing after textured objects
    glDisable(GL_TEXTURE_2D);
    //glBindTexture(GL_TEXTURE_2D, 0);
    
    drawGround();
    
    // Draw cloud shadows on ground
    scene4_drawCloudShadows();
    
    // Draw mountain terrain in background
    glPushMatrix();
    scene4_drawMountainTerrain();
    glPopMatrix();

    // Draw non-textured objects
    glPushMatrix();
    drawRain();
    glPopMatrix();

    glPushMatrix();
    drawGrassField();
    glPopMatrix();

    glPushMatrix();
    drawFlowerField();
    glPopMatrix();
    
    // Draw pine trees around the scene
    scene4_drawPineTrees();
    
    // Draw lightning bolt in 3D space (if active)
    scene4_drawLightningBolt();
    
    // Draw fireflies floating around tree
    scene4_drawFireflies();
    
    // Draw animated animals (birds and butterflies)
    scene4_drawAnimals();
    
    // Draw falling leaves from tree
    scene4_drawFallingLeaves();
    
    // Draw water puddle ripples from rain
    scene4_drawRipples();
    
    glEnable(GL_TEXTURE_2D);

    glDisable(GL_COLOR_MATERIAL);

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
    scene4_drawLightningFlash();
    
    glPopAttrib();

}

void scene4_drawMoon()
{
    glEnable(GL_COLOR_MATERIAL);
    
    glDisable(GL_FOG);
    
    // Create a quadric object to draw sphere
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Enable texturing and bind the moon texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, scene4_moonTextureID);

    // Set emission to give the moon a glowing effect
    GLfloat emission[] = {0.8f, 0.8f, 0.7f, 0.5f}; // Soft yellow-white glow
    glMaterialfv(GL_FRONT, GL_EMISSION, emission);

    // Draw the textured sphere at the moon's position
    glPushMatrix();
        glTranslatef(scene4_moonX, scene4_moonY, scene4_moonZ);
        gluSphere(quad, scene4_moonRadius, 36, 36);
    glPopMatrix();

    // Reset emission to zero for other objects
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);

    // Disable texturing for following draws
    glDisable(GL_TEXTURE_2D);

    // Optional: Draw a soft glow halo around moon using blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_COLOR_MATERIAL);

    glPushMatrix();
        glTranslatef(scene4_moonX, scene4_moonY, scene4_moonZ);
        glColor4f(1.0f, 1.0f, 0.9f, 0.1f); // Soft yellow-white with transparency
        gluSphere(quad, scene4_moonRadius * 1.1f, 36, 36);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);  // Reset color
    glPopMatrix();

    glDisable(GL_BLEND);

    // Enable blending for translucency of god rays
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);  // Additive blending for glowing effect
    glEnable(GL_COLOR_MATERIAL);
    glDepthMask(GL_FALSE);  // Don't write to depth buffer for rays

    glPushMatrix();
    // Translate to moon position
    glTranslatef(scene4_moonX, scene4_moonY, scene4_moonZ);

    // Align beams roughly toward the tree base at (0,0,0)
    float dirX = -scene4_moonX + 0.0f;
    float dirY = -scene4_moonY + 15.0f;
    float dirZ = -scene4_moonZ + 20.0f;

    float yaw = atan2(dirX, dirZ) * 180.0f / M_PI;
    float lenXZ = sqrt(dirX * dirX + dirZ * dirZ);
    float pitch = atan2(dirY, lenXZ) * 180.0f / M_PI;

    glRotatef(yaw, 0, 1, 0);      // rotate around Y axis
    glRotatef(-pitch, 1, 0, 0);   // rotate around X axis to point down

    // Enhanced moon rays with multiple layers
    int numRays = 9;  // Increased from 10
    float spreadAngle = 5.0f;  // Wider spread
    float rayLength = scene4_moonRadius * 25.0f; // Longer rays
    
    // Draw main bright rays
    for (int i = 0; i < numRays; i++) {
        glPushMatrix();
        float currentAngle = (i - numRays / 2.0f) * (spreadAngle / numRays);
        glRotatef(currentAngle, 0, 0, 1);

        // Very subtle pale blue-white with minimal opacity
        glColor4f(0.85f, 0.87f, 0.95f, 0.02f);  // Much lower opacity

        GLUquadric* quad = gluNewQuadric();
        // Vary ray thickness for more natural look
        float baseRadius = scene4_moonRadius * (0.5f + 0.3f * (i % 3) / 2.0f);
        gluCylinder(quad, baseRadius, 0.5f, rayLength, 12, 1);
        gluDeleteQuadric(quad);

        glPopMatrix();
    }
    
    // Draw secondary softer rays for depth
    for (int i = 0; i < numRays / 3; i++) {
        glPushMatrix();
        float currentAngle = (i - numRays / 4.0f) * (spreadAngle * 1.5f / numRays);
        glRotatef(currentAngle, 0, 0, 1);

        // Barely visible soft rays
        glColor4f(0.8f, 0.82f, 0.9f, 0.015f);

        GLUquadric* quad = gluNewQuadric();
        gluCylinder(quad, scene4_moonRadius * 0.8f, 1.5f, rayLength * 0.9f, 10, 1);
        gluDeleteQuadric(quad);

        glPopMatrix();
    }

    glPopMatrix();

    glDepthMask(GL_TRUE);  // Re-enable depth writing
    glDisable(GL_BLEND);


    // Clean up quadric object
    gluDeleteQuadric(quad);
}

// Draw 2D leaf quad with transparent texture
void drawTriangleLeaf(float size) {
    // Enable blending for transparent leaf texture
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, scene4_leafTextureID);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    // Enable alpha testing to discard fully transparent pixels
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.1f); // Discard pixels with alpha < 0.1
    
    // Draw as quad instead of triangle for better texture mapping
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f);
    glVertex3f(-size/2, 0, 0);
    glTexCoord2f(1.0f, 0.0f);
    glVertex3f(size/2, 0, 0);
    glTexCoord2f(1.0f, 1.0f);
    glVertex3f(size/2, size, 0);
    glTexCoord2f(0.0f, 1.0f);
    glVertex3f(-size/2, size, 0);
    glEnd();
    
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}

void drawShadowTriangleLeaf() {
    float size = 0.8f;
    glColor3f(0.0f, 0.0f, 0.0f); // fixed green color
    glBegin(GL_TRIANGLES);
    glVertex3f(0, 0, 0);
    glVertex3f(size / 2, size, 0);
    glVertex3f(size, 0, 0);
    glEnd();
}

void drawBranch(float length, float width, int depth) {
    glEnable(GL_COLOR_MATERIAL);
    if (depth > maxDepth) {
        // Draw 2D triangle leaf at branch end
        glPushMatrix();
        float leafSize = 0.8f;
        
        // Brighten leaves - use brighter color and add emission
        glColor3f(0.8f, 1.0f, 0.8f); // Bright light green
        
        // Add slight emission to make leaves glow
        GLfloat leafEmission[] = {0.2f, 0.3f, 0.2f, 1.0f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, leafEmission);
        
        drawTriangleLeaf(leafSize);
        
        // Reset emission
        GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);
        
        glPopMatrix();
        return;
    }

    // Set branch color brown gradient (darker near trunk)
    float brownFactor = 1.0f - (depth / (float)maxDepth);
    glColor3f(0.5f * brownFactor + 0.3f, 0.3f * brownFactor + 0.15f, 0.1f);

    // Draw branch as 3D cylinder with bark texture
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);
    
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, scene4_barkTextureID);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    glPushMatrix();
    // Rotate to point upward (cylinder default is along Z)
    glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, width, width * 0.8f, length, 12, 1);
    glPopMatrix();
    
    glDisable(GL_TEXTURE_2D);
    gluDeleteQuadric(quad);

    // Move to branch top
    glTranslatef(0, length, 0);

    // Add sway rotation only for depth > 1
    if (depth > 1) {
        float sway = sin(swayAngle + depth) * 5.0f;
        glRotatef(sway, 0, 0, 1);
    }

    // Keep branching in single plane (X-Z plane) like before
    float angle1 = 25.0f;
    float angle2 = -25.0f;

    float lenFactor = 0.85f;
    float newLength = length * lenFactor;
    float newWidth = width * 0.7f;

    glPushMatrix();
    glRotatef(angle1, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();

    glPushMatrix();
    glRotatef(angle2, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();
}

void drawShadowBranch(float length, float width, int depth) {
    if (depth > maxDepth) {
        // Draw a leaf with fixed size, no rotation
        glPushMatrix();
        float leafSize = 0.8f; // fixed leaf size
        glColor3f(0.0f, 0.0f, 0.0f); // fixed green color
        drawShadowTriangleLeaf();
        glPopMatrix();
        return;
    }

    // Set branch color brown gradient (darker near trunk)
    float brownFactor = 1.0f - (depth / (float)maxDepth);
    glColor3f(0.0f, 0.0f, 0.0f); // fixed green color

    // Draw branch as a quad
    glBegin(GL_QUADS);
    glVertex3f(-width / 2, 0, 0);
    glVertex3f(width / 2, 0, 0);
    glVertex3f(width / 2, length, 0);
    glVertex3f(-width / 2, length, 0);
    glEnd();

    // Move to branch top
    glTranslatef(0, length, 0);

    // Add sway rotation only for depth > 1
    if (depth > 1) {
        float sway = sin(swayAngle + depth) * 5.0f; // sway amplitude 5 degrees
        glRotatef(sway, 0, 0, 1);
    }

    // Fixed angles and length factor
    float angle1 = 25.0f;
    float angle2 = -25.0f;

    float lenFactor = 0.85f;

    float newLength = length * lenFactor;
    float newWidth = width * 0.7f;

    glPushMatrix();
    glRotatef(angle1, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();

    glPushMatrix();
    glRotatef(angle2, 0, 0, 1);
    drawBranch(newLength, newWidth, depth + 1);
    glPopMatrix();
}

void buildShadowMatrix(GLfloat shadowMat[4][4], GLfloat groundplane[4], GLfloat lightpos[4])
{
    GLfloat dot = groundplane[0] * lightpos[0] +
                  groundplane[1] * lightpos[1] +
                  groundplane[2] * lightpos[2] +
                  groundplane[3] * lightpos[3];

    shadowMat[0][0] = dot - lightpos[0] * groundplane[0];
    shadowMat[1][0] = 0.0f - lightpos[0] * groundplane[1];
    shadowMat[2][0] = 0.0f - lightpos[0] * groundplane[2];
    shadowMat[3][0] = 0.0f - lightpos[0] * groundplane[3];

    shadowMat[0][1] = 0.0f - lightpos[1] * groundplane[0];
    shadowMat[1][1] = dot - lightpos[1] * groundplane[1];
    shadowMat[2][1] = 0.0f - lightpos[1] * groundplane[2];
    shadowMat[3][1] = 0.0f - lightpos[1] * groundplane[3];

    shadowMat[0][2] = 0.0f - lightpos[2] * groundplane[0];
    shadowMat[1][2] = 0.0f - lightpos[2] * groundplane[1];
    shadowMat[2][2] = dot - lightpos[2] * groundplane[2];
    shadowMat[3][2] = 0.0f - lightpos[2] * groundplane[3];

    shadowMat[0][3] = 0.0f - lightpos[3] * groundplane[0];
    shadowMat[1][3] = 0.0f - lightpos[3] * groundplane[1];
    shadowMat[2][3] = 0.0f - lightpos[3] * groundplane[2];
    shadowMat[3][3] = dot - lightpos[3] * groundplane[3];
}

// Smooth interpolation function (easing)
float scene4_smoothStep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

void scene4_updateCameraAnimation(float deltaTime) {
    if (scene4_animationComplete) {
        return; // Animation finished
    }
    
    // Update animation time
    scene4_cameraAnimationTime += deltaTime;
    
    // Calculate animation progress (0.0 to 1.0)
    float progress = scene4_cameraAnimationTime / scene4_animationDuration;
    
    if (progress >= 1.0f) {
        // Animation complete
        progress = 1.0f;
        scene4_animationComplete = true;
    }
    
    // Apply smooth easing
    float smoothProgress = scene4_smoothStep(progress);
    
    // Circular camera movement around the tree
    float angle = progress * 3.0f * 3.14159f; // Full 360-degree rotation
    
    // Calculate camera position in a circle around the tree
    scene4_cameraX = scene4_treeX + scene4_cameraRadius * sinf(angle);
    scene4_cameraZ = scene4_treeZ + scene4_cameraRadius * cosf(angle);
    
    // Vary camera height slightly for more dynamic movement, looking up at the tree
    scene4_cameraY = scene4_cameraHeight + 3.0f * sinf(progress * 3.0f * 3.14159f);
    
    // Always look at the tree center
    scene4_lookAtX = scene4_treeX;
    scene4_lookAtY = scene4_treeY + 10.0f; // Look up at the tree crown
    scene4_lookAtZ = scene4_treeZ;
    
    // Calculate yaw and pitch to look at tree
    float dx = scene4_lookAtX - scene4_cameraX;
    float dy = scene4_lookAtY - scene4_cameraY;
    float dz = scene4_lookAtZ - scene4_cameraZ;
    float distance = sqrtf(dx*dx + dz*dz);
    
    float scene4_pitch = atan2f(dy, distance) * (180.0f / 3.14159f);
    float scene4_yaw = atan2f(dx, -dz) * (180.0f / 3.14159f);
    
    // Update the GLOBAL camera variables that are actually used in rendering
    cameraX = scene4_cameraX;
    cameraY = scene4_cameraY;
    cameraZ = scene4_cameraZ;
    lookAtX = scene4_lookAtX;
    lookAtY = scene4_lookAtY;
    lookAtZ = scene4_lookAtZ;
    yaw = scene4_yaw;
    pitch = scene4_pitch;
}

void update_scene_4(void)
{
    // Update camera animation for tree showcase
    scene4_updateCameraAnimation(0.005f); // Compensate for higher FPS after batch rendering
    
    // Update fade effect
    updateFadeEffect();
    
    // Fade out removed - only fade in at scene start

    if (!pauseGrowth) {
        growth += 0.001f;
        if (growth > 1.0f) growth = 1.0f;
    }
	
    updateRain(0.16f);

    grassAnimationAngle += 0.05f;
    if (grassAnimationAngle > 360.0f)
        grassAnimationAngle -= 360.0f;

    swayAngle += 0.02f;
    
    // Update fireflies
    scene4_updateFireflies(0.016f);
    
    // Update animals
    scene4_updateAnimals(0.016f);
    
    scene4_updateFallingLeaves(0.016f);
    
    // Update lightning system
    scene4_updateLightning(0.016f);
    
    // Update ripples
    scene4_updateRipples(0.016f);
    
    // Update clouds
    scene4_updateClouds(0.01f);
    
    // Update cloud shadows
    scene4_updateCloudShadows(0.016f);
    
    // Create ripples when rain hits ground puddles (around tree area)
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Check if raindrop is near ground level
        if (rainDrops[i].y <= S4_GROUND_LEVEL + 0.5f && rainDrops[i].y >= S4_GROUND_LEVEL - 0.5f) {
            // Create ripple at raindrop position (within range around tree)
            float dx = rainDrops[i].x - scene4_treeX;
            float dz = rainDrops[i].z - scene4_treeZ;
            float distanceFromTree = sqrtf(dx * dx + dz * dz);
            
            // Only create ripples within 30 units of tree (puddle area)
            if (distanceFromTree < 30.0f) {
                scene4_createRipple(rainDrops[i].x, rainDrops[i].z);
                // Move raindrop below surface to prevent multiple ripples
                rainDrops[i].y = S4_GROUND_LEVEL - 5.0f;
            }
        }
    }
}

void uninitialize_scene_4(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
    
    if (quadric != NULL)
    {
        gluDeleteQuadric(quadric);
        quadric = NULL;
    }
}

// --- Firefly Particle System Implementation for Scene 4 ---

void scene4_initFireflies() {
    // Initialize fireflies around the tree
    for (int i = 0; i < S4_NUM_FIREFLIES; i++) {
        // Random position around tree (within 25 units radius)
        float angle = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        float radius = 5.0f + ((rand() % 1000) / 1000.0f) * 20.0f; // 5-25 units from tree
        
        float randomX = scene4_treeX + cosf(angle) * radius;
        float randomZ = scene4_treeZ + sinf(angle) * radius;
        float randomHeight = S4_FIREFLY_MIN_HEIGHT + ((rand() % 1000) / 1000.0f) * 
                             (S4_FIREFLY_MAX_HEIGHT - S4_FIREFLY_MIN_HEIGHT);
        
        scene4_fireflies[i].baseX = randomX;
        scene4_fireflies[i].baseZ = randomZ;
        scene4_fireflies[i].x = randomX;
        scene4_fireflies[i].y = randomHeight;
        scene4_fireflies[i].z = randomZ;
        
        // Random drift velocity
        scene4_fireflies[i].vx = (((rand() % 1000) / 1000.0f) - 0.5f) * 0.5f;
        scene4_fireflies[i].vy = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f; // Vertical motion
        scene4_fireflies[i].vz = (((rand() % 1000) / 1000.0f) - 0.5f) * 0.5f;
        
        // Random brightness pulsing
        scene4_fireflies[i].brightness = 0.5f + ((rand() % 1000) / 1000.0f) * 0.5f;
        scene4_fireflies[i].pulseSpeed = 1.0f + ((rand() % 1000) / 1000.0f) * 2.0f;
        scene4_fireflies[i].pulsePhase = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        
        // Orbital motion parameters
        scene4_fireflies[i].orbitRadius = 2.0f + ((rand() % 1000) / 1000.0f) * 3.0f;
        scene4_fireflies[i].orbitAngle = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        scene4_fireflies[i].orbitSpeed = 0.3f + ((rand() % 1000) / 1000.0f) * 0.7f;
    }
}

void scene4_updateFireflies(float deltaTime) {
    for (int i = 0; i < S4_NUM_FIREFLIES; i++) {
        // Update orbital angle
        scene4_fireflies[i].orbitAngle += scene4_fireflies[i].orbitSpeed * deltaTime;
        if (scene4_fireflies[i].orbitAngle > 2.0f * 3.14159f) {
            scene4_fireflies[i].orbitAngle -= 2.0f * 3.14159f;
        }
        
        // Calculate position with orbital motion
        float orbitX = cosf(scene4_fireflies[i].orbitAngle) * scene4_fireflies[i].orbitRadius;
        float orbitZ = sinf(scene4_fireflies[i].orbitAngle) * scene4_fireflies[i].orbitRadius;
        
        scene4_fireflies[i].x = scene4_fireflies[i].baseX + orbitX;
        scene4_fireflies[i].z = scene4_fireflies[i].baseZ + orbitZ;
        
        // Update vertical position with sine wave (floating up and down)
        scene4_fireflies[i].pulsePhase += scene4_fireflies[i].vy * deltaTime;
        float verticalOffset = sinf(scene4_fireflies[i].pulsePhase) * 3.0f;
        
        scene4_fireflies[i].y = S4_FIREFLY_MIN_HEIGHT + 5.0f + verticalOffset;
        
        // Update brightness (pulsing effect)
        float pulseTime = grassAnimationAngle * 0.1f * scene4_fireflies[i].pulseSpeed;
        scene4_fireflies[i].brightness = 0.5f + 0.5f * sinf(pulseTime + scene4_fireflies[i].pulsePhase);
    }
}

void scene4_drawFireflies() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
    glDepthMask(GL_FALSE); // Don't write to depth buffer
    
    // Calculate proper billboard vectors that always face the camera
    // Forward vector (from camera to lookat)
    float forwardX = lookAtX - cameraX;
    float forwardY = lookAtY - cameraY;
    float forwardZ = lookAtZ - cameraZ;
    
    // Normalize forward
    float forwardLen = sqrtf(forwardX * forwardX + forwardY * forwardY + forwardZ * forwardZ);
    if (forwardLen > 0.001f) {
        forwardX /= forwardLen;
        forwardY /= forwardLen;
        forwardZ /= forwardLen;
    }
    
    // World up vector
    float worldUpX = 0.0f;
    float worldUpY = 1.0f;
    float worldUpZ = 0.0f;
    
    // Right vector = forward × worldUp
    float rightX = forwardY * worldUpZ - forwardZ * worldUpY;
    float rightY = forwardZ * worldUpX - forwardX * worldUpZ;
    float rightZ = forwardX * worldUpY - forwardY * worldUpX;
    
    // Normalize right vector
    float rightLen = sqrtf(rightX * rightX + rightY * rightY + rightZ * rightZ);
    if (rightLen > 0.001f) {
        rightX /= rightLen;
        rightY /= rightLen;
        rightZ /= rightLen;
    }
    
    // Up vector = right × forward
    float upX = rightY * forwardZ - rightZ * forwardY;
    float upY = rightZ * forwardX - rightX * forwardZ;
    float upZ = rightX * forwardY - rightY * forwardX;
    
    for (int i = 0; i < S4_NUM_FIREFLIES; i++) {
        glPushMatrix();
        
        // Position firefly
        glTranslatef(scene4_fireflies[i].x, scene4_fireflies[i].y, scene4_fireflies[i].z);
        
        // Draw inner glow (bright core)
        float coreSize = S4_FIREFLY_SIZE * 0.5f;
        float brightness = scene4_fireflies[i].brightness;
        
        glBegin(GL_QUADS);
        
        // Yellow-green firefly color with current brightness
        glColor4f(1.0f * brightness, 1.0f * brightness, 0.3f * brightness, 0.9f * brightness);
        
        // Billboard quad facing camera
        float cx1 = -coreSize * rightX - coreSize * upX;
        float cy1 = -coreSize * rightY - coreSize * upY;
        float cz1 = -coreSize * rightZ - coreSize * upZ;
        
        float cx2 =  coreSize * rightX - coreSize * upX;
        float cy2 =  coreSize * rightY - coreSize * upY;
        float cz2 =  coreSize * rightZ - coreSize * upZ;
        
        float cx3 =  coreSize * rightX + coreSize * upX;
        float cy3 =  coreSize * rightY + coreSize * upY;
        float cz3 =  coreSize * rightZ + coreSize * upZ;
        
        float cx4 = -coreSize * rightX + coreSize * upX;
        float cy4 = -coreSize * rightY + coreSize * upY;
        float cz4 = -coreSize * rightZ + coreSize * upZ;
        
        glVertex3f(cx1, cy1, cz1);
        glVertex3f(cx2, cy2, cz2);
        glVertex3f(cx3, cy3, cz3);
        glVertex3f(cx4, cy4, cz4);
        
        glEnd();
        
        // Draw outer glow (larger, more transparent)
        float glowSize = S4_FIREFLY_SIZE * 1.5f;
        
        glBegin(GL_QUADS);
        
        glColor4f(1.0f * brightness, 0.8f * brightness, 0.2f * brightness, 0.3f * brightness);
        
        // Billboard quad for glow
        float gx1 = -glowSize * rightX - glowSize * upX;
        float gy1 = -glowSize * rightY - glowSize * upY;
        float gz1 = -glowSize * rightZ - glowSize * upZ;
        
        float gx2 =  glowSize * rightX - glowSize * upX;
        float gy2 =  glowSize * rightY - glowSize * upY;
        float gz2 =  glowSize * rightZ - glowSize * upZ;
        
        float gx3 =  glowSize * rightX + glowSize * upX;
        float gy3 =  glowSize * rightY + glowSize * upY;
        float gz3 =  glowSize * rightZ + glowSize * upZ;
        
        float gx4 = -glowSize * rightX + glowSize * upX;
        float gy4 = -glowSize * rightY + glowSize * upY;
        float gz4 = -glowSize * rightZ + glowSize * upZ;
        
        glVertex3f(gx1, gy1, gz1);
        glVertex3f(gx2, gy2, gz2);
        glVertex3f(gx3, gy3, gz3);
        glVertex3f(gx4, gy4, gz4);
        
        glEnd();
        
        glPopMatrix();
    }
    
    // Restore states
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- Falling Leaves System Implementation for Scene 4 ---

void scene4_initFallingLeaves() {
    for (int i = 0; i < S4_NUM_FALLING_LEAVES; i++) {
        scene4_fallingLeaves[i].active = false;
        scene4_fallingLeaves[i].y = -10.0f;
    }
}

void scene4_spawnFallingLeaf() {
    for (int i = 0; i < S4_NUM_FALLING_LEAVES; i++) {
        if (!scene4_fallingLeaves[i].active) {
            scene4_fallingLeaves[i].x = ((rand() % 1000) / 1000.0f - 0.5f) * 6.0f;
            scene4_fallingLeaves[i].y = 8.0f + ((rand() % 1000) / 1000.0f) * 2.0f;
            scene4_fallingLeaves[i].z = ((rand() % 1000) / 1000.0f - 0.5f) * 6.0f;
            scene4_fallingLeaves[i].vx = ((rand() % 1000) / 1000.0f - 0.5f) * 0.3f;
            scene4_fallingLeaves[i].vy = -S4_LEAF_FALL_SPEED * (0.8f + (rand() % 1000) / 1000.0f * 0.4f);
            scene4_fallingLeaves[i].vz = ((rand() % 1000) / 1000.0f - 0.5f) * 0.3f;
            scene4_fallingLeaves[i].rotation = (rand() % 360);
            scene4_fallingLeaves[i].rotationSpeed = ((rand() % 1000) / 1000.0f - 0.5f) * 180.0f;
            scene4_fallingLeaves[i].swayPhase = (rand() % 1000) / 1000.0f * 6.28f;
            scene4_fallingLeaves[i].swaySpeed = 2.0f + (rand() % 1000) / 1000.0f * 2.0f;
            scene4_fallingLeaves[i].active = true;
            return;
        }
    }
}

void scene4_updateFallingLeaves(float deltaTime) {
    if ((rand() % 100) < 3) {
        scene4_spawnFallingLeaf();
    }
    
    for (int i = 0; i < S4_NUM_FALLING_LEAVES; i++) {
        if (!scene4_fallingLeaves[i].active) continue;
        
        scene4_fallingLeaves[i].swayPhase += scene4_fallingLeaves[i].swaySpeed * deltaTime;
        float swayX = sinf(scene4_fallingLeaves[i].swayPhase) * S4_LEAF_SWAY_AMOUNT * deltaTime;
        float swayZ = cosf(scene4_fallingLeaves[i].swayPhase * 0.7f) * S4_LEAF_SWAY_AMOUNT * deltaTime;
        
        scene4_fallingLeaves[i].x += scene4_fallingLeaves[i].vx * deltaTime + swayX;
        scene4_fallingLeaves[i].y += scene4_fallingLeaves[i].vy * deltaTime;
        scene4_fallingLeaves[i].z += scene4_fallingLeaves[i].vz * deltaTime + swayZ;
        scene4_fallingLeaves[i].rotation += scene4_fallingLeaves[i].rotationSpeed * deltaTime;
        
        if (scene4_fallingLeaves[i].y < 0.0f) {
            scene4_fallingLeaves[i].active = false;
        }
    }
}

void scene4_drawFallingLeaves() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, scene4_leafTextureID);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.1f);
    
    glColor3f(0.8f, 1.0f, 0.8f);
    GLfloat leafEmission[] = {0.15f, 0.2f, 0.15f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, leafEmission);
    
    for (int i = 0; i < S4_NUM_FALLING_LEAVES; i++) {
        if (!scene4_fallingLeaves[i].active) continue;
        
        glPushMatrix();
        glTranslatef(scene4_fallingLeaves[i].x, scene4_fallingLeaves[i].y, scene4_fallingLeaves[i].z);
        glRotatef(scene4_fallingLeaves[i].rotation, 0, 1, 0);
        
        float size = S4_LEAF_SIZE;
        glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-size/2, 0, 0);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(size/2, 0, 0);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(size/2, size, 0);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-size/2, size, 0);
        glEnd();
        
        glPopMatrix();
    }
    
    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}

// --- Lightning System Implementation for Scene 4 ---

void scene4_initLightning() {
    scene4_lightningActive = false;
    scene4_lightningIntensity = 0.0f;
    scene4_lightningTimer = 0.0f;
    scene4_lightningCooldown = 0.0f;
    
    // Random initial delay before first lightning (3-8 seconds)
    scene4_nextLightningDelay = 3.0f + ((rand() % 1000) / 1000.0f) * 5.0f;
}

void scene4_updateLightning(float deltaTime) {
    scene4_lightningTimer += deltaTime;
    
    // Update cooldown
    if (scene4_lightningCooldown > 0.0f) {
        scene4_lightningCooldown -= deltaTime;
    }
    
    // Check if we should trigger lightning
    if (!scene4_lightningActive && scene4_lightningCooldown <= 0.0f && scene4_lightningTimer >= scene4_nextLightningDelay) {
        // Trigger lightning strike
        scene4_lightningActive = true;
        scene4_lightningIntensity = 1.0f;
        scene4_lightningTimer = 0.0f;
        
        // Set cooldown (minimum 2 seconds between strikes)
        scene4_lightningCooldown = 2.0f;
        
        // Random delay for next lightning (5-15 seconds)
        scene4_nextLightningDelay = 5.0f + ((rand() % 1000) / 1000.0f) * 10.0f;
    }
    
    // Fade out lightning
    if (scene4_lightningActive) {
        scene4_lightningIntensity *= 0.85f; // Quick fade
        
        if (scene4_lightningIntensity < 0.05f) {
            scene4_lightningActive = false;
            scene4_lightningIntensity = 0.0f;
        }
    }
}

void scene4_drawLightningFlash() {
    if (!scene4_lightningActive || scene4_lightningIntensity < 0.05f) {
        return; // No flash to draw
    }
    
    // Draw 2D overlay for screen flash
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 1, 0, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Draw white flash overlay
    float alpha = scene4_lightningIntensity * 0.5f; // Max 50% opacity
    glColor4f(1.0f, 1.0f, 1.0f, alpha);
    
    glBegin(GL_QUADS);
        glVertex2f(0.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glVertex2f(1.0f, 1.0f);
        glVertex2f(0.0f, 1.0f);
    glEnd();
    
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

void scene4_drawLightningBolt() {
    if (!scene4_lightningActive || scene4_lightningIntensity < 0.2f) {
        return; // Draw bolt when intensity is above 0.2 (visible longer)
    }
    
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(3.0f);
    
    // Random position near tree
    float boltX = scene4_treeX + (((rand() % 1000) / 1000.0f) - 0.5f) * 10.0f;
    float boltZ = scene4_treeZ + (((rand() % 1000) / 1000.0f) - 0.5f) * 10.0f;
    float boltStartY = 50.0f; // Start high in sky
    float boltEndY = scene4_treeY;
    
    // Draw main lightning bolt (zigzag pattern)
    glBegin(GL_LINE_STRIP);
    
    float alpha = scene4_lightningIntensity;
    glColor4f(1.0f, 1.0f, 0.9f, alpha); // Bright yellow-white
    
    int segments = 8;
    float currentY = boltStartY;
    float currentX = boltX;
    float currentZ = boltZ;
    
    glVertex3f(currentX, currentY, currentZ);
    
    for (int i = 1; i < segments; i++) {
        float progress = i / (float)segments;
        currentY = boltStartY - progress * (boltStartY - boltEndY);
        
        // Random zigzag offset
        float zigzagX = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
        float zigzagZ = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
        
        currentX = boltX + zigzagX;
        currentZ = boltZ + zigzagZ;
        
        glVertex3f(currentX, currentY, currentZ);
    }
    
    // End at ground
    glVertex3f(boltX, boltEndY, boltZ);
    
    glEnd();
    
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- Water Puddle Ripple System Implementation for Scene 4 ---

void scene4_initRipples() {
    // Initialize all ripples as inactive
    for (int i = 0; i < S4_MAX_RIPPLES; i++) {
        scene4_ripples[i].active = false;
        scene4_ripples[i].age = 0.0f;
    }
}

void scene4_createRipple(float x, float z) {
    // Find an inactive ripple slot
    for (int i = 0; i < S4_MAX_RIPPLES; i++) {
        if (!scene4_ripples[i].active) {
            scene4_ripples[i].x = x;
            scene4_ripples[i].z = z;
            scene4_ripples[i].age = 0.0f;
            scene4_ripples[i].active = true;
            return;
        }
    }
    // If all slots are full, replace oldest ripple
    int oldestIndex = 0;
    float maxAge = scene4_ripples[0].age;
    for (int i = 1; i < S4_MAX_RIPPLES; i++) {
        if (scene4_ripples[i].age > maxAge) {
            maxAge = scene4_ripples[i].age;
            oldestIndex = i;
        }
    }
    scene4_ripples[oldestIndex].x = x;
    scene4_ripples[oldestIndex].z = z;
    scene4_ripples[oldestIndex].age = 0.0f;
    scene4_ripples[oldestIndex].active = true;
}

void scene4_updateRipples(float deltaTime) {
    for (int i = 0; i < S4_MAX_RIPPLES; i++) {
        if (scene4_ripples[i].active) {
            scene4_ripples[i].age += deltaTime;
            // Deactivate ripple if it's too old
            if (scene4_ripples[i].age > S4_RIPPLE_LIFETIME) {
                scene4_ripples[i].active = false;
            }
        }
    }
}

void scene4_drawRipples() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(2.0f); // Slightly thicker for better visibility
    
    // Draw each active ripple as concentric circles
    for (int i = 0; i < S4_MAX_RIPPLES; i++) {
        if (!scene4_ripples[i].active) continue;
        
        // Calculate ripple properties
        float rippleRadius = scene4_ripples[i].age * S4_RIPPLE_SPEED;
        float lifetimeRatio = scene4_ripples[i].age / S4_RIPPLE_LIFETIME;
        float alpha = 0.5f * (1.0f - lifetimeRatio); // Fade over lifetime
        
        // Draw multiple concentric rings for better visibility
        for (int ring = 0; ring < 3; ring++) {
            float ringOffset = ring * 0.2f;  // Reduced from 0.4f
            float currentRadius = rippleRadius + ringOffset;
            
            glBegin(GL_LINE_LOOP);
            glColor4f(0.6f, 0.8f, 1.0f, alpha * 0.7f); // Light blue-white water color
            
            int segments = 24;
            for (int seg = 0; seg < segments; seg++) {
                float angle = (seg / (float)segments) * 2.0f * 3.14159f;
                float x = scene4_ripples[i].x + cosf(angle) * currentRadius;
                float z = scene4_ripples[i].z + sinf(angle) * currentRadius;
                
                // Draw at ground level (slightly above to be visible)
                float y = S4_GROUND_LEVEL + 0.1f;
                glVertex3f(x, y, z);
            }
            
            glEnd();
        }
    }
    
    // Restore states
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- 3D Cloud System Implementation for Scene 4 ---

void scene4_initClouds() {
    for (int i = 0; i < SCENE4_NUM_CLOUDS; i++) {
        // Position clouds all over the sky (not just around moon)
        scene4_clouds[i].x = (((rand() % 1000) / 1000.0f) - 0.5f) * 200.0f;  // -100 to +100
        scene4_clouds[i].y = 20.0f + ((rand() % 1000) / 1000.0f) * 40.0f;     // 20-60 height range
        scene4_clouds[i].z = 20.0f + (((rand() % 1000) / 1000.0f)) * 120.0f;  // 20 to +140 depth
        
        // Moderate drift velocity
        scene4_clouds[i].vx = 1.5f + ((rand() % 1000) / 1000.0f) * 3.0f;     // 1.5-4.5 units/sec
        scene4_clouds[i].vy = -0.15f + ((rand() % 1000) / 1000.0f) * 0.3f;   // Slight vertical drift
        scene4_clouds[i].vz = -0.5f + ((rand() % 1000) / 1000.0f) * 1.0f;    // Some depth movement
        
        // Cloud size and density (smaller clouds)
        scene4_clouds[i].scale = 1.8f + ((rand() % 1000) / 1000.0f) * 3.0f;  // 1.8-4.8 units (reduced)
        scene4_clouds[i].density = 0.25f + ((rand() % 1000) / 1000.0f) * 0.45f; // 0.25-0.7 opacity
        
        // Generate individual puffs for volumetric appearance
        for (int j = 0; j < SCENE4_CLOUD_PUFFS_PER_CLOUD; j++) {
            // Random offset from cloud center
            scene4_clouds[i].puffOffsets[j][0] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            scene4_clouds[i].puffOffsets[j][1] = (((rand() % 1000) / 1000.0f) - 0.5f) * 1.5f;
            scene4_clouds[i].puffOffsets[j][2] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            
            // Random puff size
            scene4_clouds[i].puffSizes[j] = 0.5f + ((rand() % 1000) / 1000.0f) * 1.0f; // 0.5-1.5
        }
    }
}

void scene4_updateClouds(float deltaTime) {
    for (int i = 0; i < SCENE4_NUM_CLOUDS; i++) {
        // Update position (drift across sky)
        scene4_clouds[i].x += scene4_clouds[i].vx * deltaTime;
        scene4_clouds[i].y += scene4_clouds[i].vy * deltaTime;
        scene4_clouds[i].z += scene4_clouds[i].vz * deltaTime;
        
        // Wrap around when clouds move across the entire sky
        if (scene4_clouds[i].x > 120.0f) {
            scene4_clouds[i].x = -120.0f;
        }
        if (scene4_clouds[i].x < -120.0f) {
            scene4_clouds[i].x = 120.0f;
        }
        
        // Keep clouds in vertical sky range
        if (scene4_clouds[i].y > 70.0f) scene4_clouds[i].y = 20.0f;
        if (scene4_clouds[i].y < 15.0f) scene4_clouds[i].y = 65.0f;
        
        // Wrap around in depth
        if (scene4_clouds[i].z > 160.0f) scene4_clouds[i].z = 10.0f;
        if (scene4_clouds[i].z < 10.0f) scene4_clouds[i].z = 160.0f;
    }
}

void scene4_drawClouds() {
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
    
    for (int i = 0; i < SCENE4_NUM_CLOUDS; i++) {
        // Draw each cloud as multiple overlapping spheres (puffs)
        for (int j = 0; j < SCENE4_CLOUD_PUFFS_PER_CLOUD; j++) {
            float puffX = scene4_clouds[i].x + scene4_clouds[i].puffOffsets[j][0] * scene4_clouds[i].scale;
            float puffY = scene4_clouds[i].y + scene4_clouds[i].puffOffsets[j][1] * scene4_clouds[i].scale;
            float puffZ = scene4_clouds[i].z + scene4_clouds[i].puffOffsets[j][2] * scene4_clouds[i].scale;
            float puffSize = scene4_clouds[i].puffSizes[j] * scene4_clouds[i].scale;
            
            // Adjust material alpha for this puff
            GLfloat puff_diffuse[] = {0.9f, 0.92f, 0.95f, scene4_clouds[i].density};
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

// Draw mountain terrain in the background around the tree (same as Scene 2)
void scene4_drawMountainTerrain()
{
    glEnable(GL_COLOR_MATERIAL);
    glDisable(GL_TEXTURE_2D);
    
    // Disable depth writing for mountains (draw them in background)
    glDepthMask(GL_FALSE);
    
    // Mountain parameters
    const int numMountains = 12; // Mountains around the perimeter
    const float mountainDistance = 120.0f; // Distance from center
    const float mountainBaseWidth = 30.0f;
    const float mountainHeight = 40.0f;
    
    // Draw mountains in a circle around the tree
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
        
        // Rotate mountain to face the tree
        float rotAngle = atan2f(x, z) * 180.0f / 3.14159f;
        glRotatef(rotAngle, 0.0f, 1.0f, 0.0f);
        
        // Draw main mountain peak (large triangle) - extend base below ground
        float baseY = -5.0f; // Extend below ground level to hide gaps
        
        glBegin(GL_TRIANGLES);
        
        // Front face - dark gray
        glColor3f(0.2f, 0.2f, 0.25f);
        glNormal3f(0.0f, 0.5f, 1.0f);
        glVertex3f(-width/2, baseY, 0.0f);
        glVertex3f(width/2, baseY, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        
        // Left face - slightly lighter (moonlit)
        glColor3f(0.3f, 0.3f, 0.35f);
        glNormal3f(-0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(-width/2, baseY, 0.0f);
        glVertex3f(-width/4, baseY, -width/3);
        
        // Right face - medium-dark gray
        glColor3f(0.25f, 0.25f, 0.3f);
        glNormal3f(0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(width/4, baseY, -width/3);
        glVertex3f(width/2, baseY, 0.0f);
        
        // Back face - darkest
        glColor3f(0.15f, 0.15f, 0.2f);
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
            glColor3f(0.25f, 0.25f, 0.3f);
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
            glColor3f(0.22f, 0.22f, 0.28f);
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
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
}

// --- Animal System Implementation for Scene 4 ---

void scene4_initAnimals() {
    // Initialize birds flying around tree
    for (int i = 0; i < S4_NUM_BIRDS; i++) {
        scene4_birds[i].angle = (i * 120.0f) * 3.14159f / 180.0f; // Spread around tree
        scene4_birds[i].radius = 10.0f + (rand() % 5); // 10-15 units from tree
        scene4_birds[i].height = 8.0f + (rand() % 4); // 8-12 units high
        scene4_birds[i].speed = 0.5f + ((rand() % 100) / 200.0f); // 0.5-1.0
        scene4_birds[i].wingFlap = 0.0f;
        scene4_birds[i].flapSpeed = 8.0f + (rand() % 4); // 8-12 flaps/sec
    }
    
    // Initialize butterflies near flowers
    for (int i = 0; i < S4_NUM_BUTTERFLIES; i++) {
        scene4_butterflies[i].baseX = ((rand() % 100) / 100.0f - 0.5f) * 20.0f; // -10 to +10
        scene4_butterflies[i].baseZ = ((rand() % 100) / 100.0f - 0.5f) * 20.0f;
        scene4_butterflies[i].angle = (rand() % 360) * 3.14159f / 180.0f;
        scene4_butterflies[i].speed = 0.3f + ((rand() % 100) / 200.0f); // 0.3-0.8
        scene4_butterflies[i].wingFlap = 0.0f;
        scene4_butterflies[i].flapSpeed = 10.0f + (rand() % 6); // 10-16 flaps/sec
        scene4_butterflies[i].height = 1.0f + ((rand() % 100) / 100.0f) * 2.0f; // 1-3 units
    }
    
    // Initialize deer near tree
    for (int i = 0; i < S4_NUM_DEER; i++) {
        scene4_deer[i].x = -8.0f; // Start position near tree
        scene4_deer[i].y = 0.9f; // Raised above ground (height of legs + body)
        scene4_deer[i].z = 5.0f;
        scene4_deer[i].angle = 150.0f; // Facing opposite direction (45 + 180)
        scene4_deer[i].walkCycle = 0.0f;
        scene4_deer[i].headBob = 0.0f;
        scene4_deer[i].neckAngle = 0.0f;
        scene4_deer[i].tailWag = 0.0f;
        scene4_deer[i].isGrazing = true;
        scene4_deer[i].grazeTimer = 0.0f;
        scene4_deer[i].walkSpeed = 0.5f;
    }
}

void scene4_updateAnimals(float deltaTime) {
    // Update birds (circular flight around tree)
    for (int i = 0; i < S4_NUM_BIRDS; i++) {
        scene4_birds[i].angle += scene4_birds[i].speed * deltaTime;
        if (scene4_birds[i].angle > 2.0f * 3.14159f) {
            scene4_birds[i].angle -= 2.0f * 3.14159f;
        }
        
        // Calculate position
        scene4_birds[i].x = scene4_birds[i].radius * cosf(scene4_birds[i].angle);
        scene4_birds[i].z = scene4_birds[i].radius * sinf(scene4_birds[i].angle);
        scene4_birds[i].y = scene4_birds[i].height + sinf(scene4_birds[i].angle * 3.0f) * 0.5f; // Slight bobbing
        
        // Update wing flapping
        scene4_birds[i].wingFlap += scene4_birds[i].flapSpeed * deltaTime;
        if (scene4_birds[i].wingFlap > 2.0f * 3.14159f) {
            scene4_birds[i].wingFlap -= 2.0f * 3.14159f;
        }
    }
    
    // Update butterflies (figure-8 pattern)
    for (int i = 0; i < S4_NUM_BUTTERFLIES; i++) {
        scene4_butterflies[i].angle += scene4_butterflies[i].speed * deltaTime;
        if (scene4_butterflies[i].angle > 2.0f * 3.14159f) {
            scene4_butterflies[i].angle -= 2.0f * 3.14159f;
        }
        
        // Figure-8 pattern (Lissajous curve)
        float t = scene4_butterflies[i].angle;
        scene4_butterflies[i].x = scene4_butterflies[i].baseX + 2.0f * sinf(t);
        scene4_butterflies[i].z = scene4_butterflies[i].baseZ + sinf(2.0f * t);
        scene4_butterflies[i].y = scene4_butterflies[i].height + 0.5f * sinf(t * 3.0f); // Gentle up/down
        
        // Update wing flapping
        scene4_butterflies[i].wingFlap += scene4_butterflies[i].flapSpeed * deltaTime;
        if (scene4_butterflies[i].wingFlap > 2.0f * 3.14159f) {
            scene4_butterflies[i].wingFlap -= 2.0f * 3.14159f;
        }
    }
    
    // Update deer - STATIC (no animation)
    for (int i = 0; i < S4_NUM_DEER; i++) {
        // Keep deer in static standing pose
        scene4_deer[i].neckAngle = 0.0f; // Head level
        scene4_deer[i].headBob = 0.0f; // No bobbing
        scene4_deer[i].walkCycle = 0.0f; // No walking
        scene4_deer[i].tailWag = 0.0f; // No tail movement
        scene4_deer[i].isGrazing = false; // Standing pose
    }
}

// ... (rest of the code remains the same)
void scene4_drawBird(float x, float y, float z, float wingAngle) {
    glPushMatrix();
    glTranslatef(x, y, z);
    
    // Rotate bird to face direction of movement
    float facingAngle = atan2f(z, x) * 180.0f / 3.14159f;
    glRotatef(-facingAngle + 90.0f, 0.0f, 1.0f, 0.0f);
    
    // Body (elongated ellipsoid) - Bright blue
    glColor3f(0.2f, 0.5f, 0.9f); // Vibrant blue
    glPushMatrix();
    glScalef(1.0f, 0.8f, 1.3f); // Elongated body
    GLUquadric* body = gluNewQuadric();
    gluQuadricNormals(body, GLU_SMOOTH);
    gluSphere(body, 0.35f, 12, 12);
    gluDeleteQuadric(body);
    glPopMatrix();
    
    // Belly (lighter color)
    glColor3f(0.9f, 0.9f, 0.7f); // Light cream
    glPushMatrix();
    glTranslatef(0.0f, -0.15f, 0.0f);
    glScalef(0.7f, 0.5f, 1.0f);
    GLUquadric* belly = gluNewQuadric();
    gluQuadricNormals(belly, GLU_SMOOTH);
    gluSphere(belly, 0.25f, 10, 10);
    gluDeleteQuadric(belly);
    glPopMatrix();
    
    // Head (rounder) - Same blue as body
    glColor3f(0.2f, 0.5f, 0.9f);
    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.15f);
    GLUquadric* head = gluNewQuadric();
    gluQuadricNormals(head, GLU_SMOOTH);
    gluSphere(head, 0.2f, 10, 10);
    gluDeleteQuadric(head);
    glPopMatrix();
    
    // Eyes (white with black pupils)
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(-0.08f, 0.3f, 0.25f);
    GLUquadric* eye1 = gluNewQuadric();
    gluSphere(eye1, 0.05f, 6, 6);
    gluDeleteQuadric(eye1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.08f, 0.3f, 0.25f);
    GLUquadric* eye2 = gluNewQuadric();
    gluSphere(eye2, 0.05f, 6, 6);
    gluDeleteQuadric(eye2);
    glPopMatrix();
    
    // Pupils
    glColor3f(0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(-0.08f, 0.3f, 0.29f);
    GLUquadric* pupil1 = gluNewQuadric();
    gluSphere(pupil1, 0.02f, 4, 4);
    gluDeleteQuadric(pupil1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.08f, 0.3f, 0.29f);
    GLUquadric* pupil2 = gluNewQuadric();
    gluSphere(pupil2, 0.02f, 4, 4);
    gluDeleteQuadric(pupil2);
    glPopMatrix();
    
    // Beak (bright yellow/orange)
    glColor3f(1.0f, 0.7f, 0.0f); // Bright orange-yellow
    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.3f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* beak = gluNewQuadric();
    gluQuadricNormals(beak, GLU_SMOOTH);
    gluCylinder(beak, 0.06f, 0.0f, 0.15f, 8, 1);
    gluDeleteQuadric(beak);
    glPopMatrix();
    
    // Tail feathers (fan shape)
    glColor3f(0.1f, 0.4f, 0.8f); // Darker blue
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.4f);
    for (int i = -2; i <= 2; i++) {
        glPushMatrix();
        glRotatef(i * 15.0f, 0.0f, 1.0f, 0.0f);
        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(-0.1f, 0.1f, -0.3f);
        glVertex3f(0.1f, 0.1f, -0.3f);
        glEnd();
        glPopMatrix();
    }
    glPopMatrix();
    
    // Wings (detailed with gradient)
    float wingFlap = sinf(wingAngle) * 50.0f; // -50 to +50 degrees
    
    // Left wing
    glPushMatrix();
    glTranslatef(-0.2f, 0.0f, 0.0f);
    glRotatef(wingFlap, 0.0f, 0.0f, 1.0f);
    
    // Wing base (darker blue)
    glColor3f(0.15f, 0.4f, 0.75f);
    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(-0.7f, 0.0f, -0.3f);
    glVertex3f(-0.7f, 0.0f, 0.3f);
    glEnd();
    
    // Wing tip (lighter blue with white edge)
    glColor3f(0.3f, 0.6f, 1.0f);
    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-0.5f, 0.0f, 0.0f);
    glVertex3f(-0.9f, 0.0f, -0.2f);
    glVertex3f(-0.9f, 0.0f, 0.2f);
    glEnd();
    glPopMatrix();
    
    // Right wing
    glPushMatrix();
    glTranslatef(0.2f, 0.0f, 0.0f);
    glRotatef(-wingFlap, 0.0f, 0.0f, 1.0f);
    
    // Wing base (darker blue)
    glColor3f(0.15f, 0.4f, 0.75f);
    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.7f, 0.0f, 0.3f);
    glVertex3f(0.7f, 0.0f, -0.3f);
    glEnd();
    
    // Wing tip (lighter blue)
    glColor3f(0.3f, 0.6f, 1.0f);
    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.5f, 0.0f, 0.0f);
    glVertex3f(0.9f, 0.0f, 0.2f);
    glVertex3f(0.9f, 0.0f, -0.2f);
    glEnd();
    glPopMatrix();
    
    glPopMatrix();
}

void scene4_drawButterfly(float x, float y, float z, float wingAngle) {
    glPushMatrix();
    glTranslatef(x, y, z);
    
    // Body segments (more detailed)
    glColor3f(0.1f, 0.1f, 0.1f); // Black body
    
    // Thorax (middle section)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    GLUquadric* thorax = gluNewQuadric();
    gluQuadricNormals(thorax, GLU_SMOOTH);
    gluSphere(thorax, 0.08f, 8, 8);
    gluDeleteQuadric(thorax);
    glPopMatrix();
    
    // Abdomen (lower body)
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(0.0f, -0.05f - i * 0.08f, 0.0f);
        GLUquadric* segment = gluNewQuadric();
        gluQuadricNormals(segment, GLU_SMOOTH);
        gluSphere(segment, 0.05f - i * 0.008f, 6, 6);
        gluDeleteQuadric(segment);
        glPopMatrix();
    }
    
    // Head
    glPushMatrix();
    glTranslatef(0.0f, 0.1f, 0.0f);
    GLUquadric* head = gluNewQuadric();
    gluQuadricNormals(head, GLU_SMOOTH);
    gluSphere(head, 0.06f, 8, 8);
    gluDeleteQuadric(head);
    glPopMatrix();
    
    // Antennae
    glColor3f(0.2f, 0.2f, 0.2f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex3f(-0.03f, 0.12f, 0.0f);
    glVertex3f(-0.1f, 0.25f, 0.05f);
    glVertex3f(0.03f, 0.12f, 0.0f);
    glVertex3f(0.1f, 0.25f, 0.05f);
    glEnd();
    glLineWidth(1.0f);
    
    // Antennae tips (small spheres)
    glPushMatrix();
    glTranslatef(-0.1f, 0.25f, 0.05f);
    GLUquadric* tip1 = gluNewQuadric();
    gluSphere(tip1, 0.02f, 4, 4);
    gluDeleteQuadric(tip1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.1f, 0.25f, 0.05f);
    GLUquadric* tip2 = gluNewQuadric();
    gluSphere(tip2, 0.02f, 4, 4);
    gluDeleteQuadric(tip2);
    glPopMatrix();
    
    // Wings (vibrant monarch butterfly pattern)
    float wingFlap = sinf(wingAngle) * 70.0f; // -70 to +70 degrees
    
    // === LEFT UPPER WING ===
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 0.0f);
    glRotatef(wingFlap, 0.0f, 0.0f, 1.0f);
    
    // Main wing (bright orange)
    glColor3f(1.0f, 0.4f, 0.0f);
    glBegin(GL_POLYGON);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(-0.5f, 0.4f, 0.0f);
    glVertex3f(-0.6f, 0.3f, 0.0f);
    glVertex3f(-0.5f, 0.1f, 0.0f);
    glVertex3f(-0.3f, 0.0f, 0.0f);
    glEnd();
    
    // Black border pattern
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(0.0f, 0.0f, 0.01f);
    glVertex3f(-0.5f, 0.4f, 0.01f);
    glVertex3f(-0.6f, 0.3f, 0.01f);
    glVertex3f(-0.5f, 0.1f, 0.01f);
    glVertex3f(-0.3f, 0.0f, 0.01f);
    glEnd();
    glLineWidth(1.0f);
    
    // White spots
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 3; i++) {
        glPushMatrix();
        glTranslatef(-0.45f + i * 0.08f, 0.32f - i * 0.05f, 0.02f);
        GLUquadric* spot = gluNewQuadric();
        gluDisk(spot, 0.0f, 0.03f, 6, 1);
        gluDeleteQuadric(spot);
        glPopMatrix();
    }
    glPopMatrix();
    
    // === RIGHT UPPER WING ===
    glPushMatrix();
    glTranslatef(0.0f, 0.05f, 0.0f);
    glRotatef(-wingFlap, 0.0f, 0.0f, 1.0f);
    
    // Main wing (bright orange)
    glColor3f(1.0f, 0.4f, 0.0f);
    glBegin(GL_POLYGON);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.3f, 0.0f, 0.0f);
    glVertex3f(0.5f, 0.1f, 0.0f);
    glVertex3f(0.6f, 0.3f, 0.0f);
    glVertex3f(0.5f, 0.4f, 0.0f);
    glEnd();
    
    // Black border
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(0.0f, 0.0f, 0.01f);
    glVertex3f(0.3f, 0.0f, 0.01f);
    glVertex3f(0.5f, 0.1f, 0.01f);
    glVertex3f(0.6f, 0.3f, 0.01f);
    glVertex3f(0.5f, 0.4f, 0.01f);
    glEnd();
    glLineWidth(1.0f);
    
    // White spots
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 3; i++) {
        glPushMatrix();
        glTranslatef(0.45f - i * 0.08f, 0.32f - i * 0.05f, 0.02f);
        GLUquadric* spot = gluNewQuadric();
        gluDisk(spot, 0.0f, 0.03f, 6, 1);
        gluDeleteQuadric(spot);
        glPopMatrix();
    }
    glPopMatrix();
    
    // === LEFT LOWER WING ===
    glPushMatrix();
    glTranslatef(0.0f, -0.05f, 0.0f);
    glRotatef(wingFlap * 0.9f, 0.0f, 0.0f, 1.0f);
    
    // Main wing (yellow-orange)
    glColor3f(1.0f, 0.6f, 0.0f);
    glBegin(GL_POLYGON);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(-0.4f, -0.3f, 0.0f);
    glVertex3f(-0.35f, -0.15f, 0.0f);
    glVertex3f(-0.2f, 0.0f, 0.0f);
    glEnd();
    
    // Black border
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(0.0f, 0.0f, 0.01f);
    glVertex3f(-0.4f, -0.3f, 0.01f);
    glVertex3f(-0.35f, -0.15f, 0.01f);
    glVertex3f(-0.2f, 0.0f, 0.01f);
    glEnd();
    glLineWidth(1.0f);
    glPopMatrix();
    
    // === RIGHT LOWER WING ===
    glPushMatrix();
    glTranslatef(0.0f, -0.05f, 0.0f);
    glRotatef(-wingFlap * 0.9f, 0.0f, 0.0f, 1.0f);
    
    // Main wing (yellow-orange)
    glColor3f(1.0f, 0.6f, 0.0f);
    glBegin(GL_POLYGON);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.2f, 0.0f, 0.0f);
    glVertex3f(0.35f, -0.15f, 0.0f);
    glVertex3f(0.4f, -0.3f, 0.0f);
    glEnd();
    
    // Black border
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(0.0f, 0.0f, 0.01f);
    glVertex3f(0.2f, 0.0f, 0.01f);
    glVertex3f(0.35f, -0.15f, 0.01f);
    glVertex3f(0.4f, -0.3f, 0.01f);
    glEnd();
    glLineWidth(1.0f);
    glPopMatrix();
    
    glPopMatrix();
}

void scene4_drawAnimals() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_LIGHTING);
    
    // Draw all birds
    for (int i = 0; i < S4_NUM_BIRDS; i++) {
        scene4_drawBird(scene4_birds[i].x, scene4_birds[i].y, scene4_birds[i].z, scene4_birds[i].wingFlap);
    }
    
    // Draw all butterflies
    for (int i = 0; i < S4_NUM_BUTTERFLIES; i++) {
        scene4_drawButterfly(scene4_butterflies[i].x, scene4_butterflies[i].y, scene4_butterflies[i].z, scene4_butterflies[i].wingFlap);
    }
    
    // Draw all deer
    for (int i = 0; i < S4_NUM_DEER; i++) {
        scene4_drawDeer(&scene4_deer[i]);
    }
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    glPopAttrib();
}

// Draw enhanced detailed 3D deer
void scene4_drawDeer(S4_Deer* deer) {
    glPushMatrix();
    glTranslatef(deer->x, deer->y, deer->z);
    glRotatef(deer->angle, 0.0f, 1.0f, 0.0f);
    
    // === BODY ===
    glColor3f(0.65f, 0.45f, 0.3f); // Tan/brown
    glPushMatrix();
    glScalef(1.0f, 0.8f, 1.5f); // Elongated body
    GLUquadric* body = gluNewQuadric();
    gluQuadricNormals(body, GLU_SMOOTH);
    gluSphere(body, 0.6f, 16, 16); // Higher quality
    gluDeleteQuadric(body);
    glPopMatrix();
    
    // === WHITE SPOTS ON BODY (fawn pattern) ===
    glColor3f(0.95f, 0.9f, 0.85f); // Light spots
    // Back spots
    for (int i = 0; i < 6; i++) {
        float xPos = -0.3f + (i % 3) * 0.3f;
        float yPos = 0.1f - (i / 3) * 0.2f;
        float zPos = -0.4f + (i % 2) * 0.3f;
        glPushMatrix();
        glTranslatef(xPos, yPos, zPos);
        GLUquadric* spot = gluNewQuadric();
        gluSphere(spot, 0.08f, 8, 8);
        gluDeleteQuadric(spot);
        glPopMatrix();
    }
    
    // === BELLY (lighter color) ===
    glColor3f(0.88f, 0.78f, 0.68f); // Light cream
    glPushMatrix();
    glTranslatef(0.0f, -0.3f, 0.0f);
    glScalef(0.8f, 0.5f, 1.3f);
    GLUquadric* belly = gluNewQuadric();
    gluQuadricNormals(belly, GLU_SMOOTH);
    gluSphere(belly, 0.4f, 12, 12);
    gluDeleteQuadric(belly);
    glPopMatrix();
    
    // === CHEST (muscular detail) ===
    glColor3f(0.7f, 0.5f, 0.35f);
    glPushMatrix();
    glTranslatef(0.0f, -0.1f, 0.7f);
    glScalef(0.6f, 0.7f, 0.5f);
    GLUquadric* chest = gluNewQuadric();
    gluQuadricNormals(chest, GLU_SMOOTH);
    gluSphere(chest, 0.4f, 12, 12);
    gluDeleteQuadric(chest);
    glPopMatrix();
    
    // === NECK ===
    glColor3f(0.65f, 0.45f, 0.3f);
    glPushMatrix();
    glTranslatef(0.0f, 0.3f, 0.7f);
    glRotatef(deer->neckAngle, 1.0f, 0.0f, 0.0f); // Neck angle for grazing/looking
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* neck = gluNewQuadric();
    gluQuadricNormals(neck, GLU_SMOOTH);
    gluCylinder(neck, 0.25f, 0.3f, 0.5f, 10, 1);
    gluDeleteQuadric(neck);
    glPopMatrix();
    
    // === HEAD ===
    glPushMatrix();
    glTranslatef(0.0f, 0.3f, 0.7f);
    glRotatef(deer->neckAngle, 1.0f, 0.0f, 0.0f);
    // Calculate head position based on neck rotation to keep it attached
    float neckRadians = deer->neckAngle * 3.14159f / 180.0f;
    float headOffsetY = 0.5f * cosf(neckRadians);
    float headOffsetZ = 0.5f * sinf(neckRadians);
    glTranslatef(0.0f, headOffsetY + deer->headBob, headOffsetZ);
    
    // Head shape
    glColor3f(0.6f, 0.4f, 0.25f);
    glPushMatrix();
    glScalef(0.7f, 0.8f, 1.2f);
    GLUquadric* head = gluNewQuadric();
    gluQuadricNormals(head, GLU_SMOOTH);
    gluSphere(head, 0.3f, 14, 14); // Higher quality
    gluDeleteQuadric(head);
    glPopMatrix();
    
    // Snout
    glColor3f(0.55f, 0.35f, 0.2f);
    glPushMatrix();
    glTranslatef(0.0f, -0.1f, 0.3f);
    glScalef(0.5f, 0.6f, 0.8f);
    GLUquadric* snout = gluNewQuadric();
    gluQuadricNormals(snout, GLU_SMOOTH);
    gluSphere(snout, 0.2f, 10, 10);
    gluDeleteQuadric(snout);
    glPopMatrix();
    
    // Nose
    glColor3f(0.15f, 0.15f, 0.15f); // Dark nose
    glPushMatrix();
    glTranslatef(0.0f, -0.15f, 0.45f);
    GLUquadric* nose = gluNewQuadric();
    gluSphere(nose, 0.07f, 8, 8);
    gluDeleteQuadric(nose);
    glPopMatrix();
    
    // Nostrils
    glColor3f(0.05f, 0.05f, 0.05f);
    glPushMatrix();
    glTranslatef(-0.03f, -0.16f, 0.5f);
    GLUquadric* nostril1 = gluNewQuadric();
    gluSphere(nostril1, 0.02f, 6, 6);
    gluDeleteQuadric(nostril1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.03f, -0.16f, 0.5f);
    GLUquadric* nostril2 = gluNewQuadric();
    gluSphere(nostril2, 0.02f, 6, 6);
    gluDeleteQuadric(nostril2);
    glPopMatrix();
    
    // Eyes
    glColor3f(0.05f, 0.05f, 0.05f); // Dark eyes
    glPushMatrix();
    glTranslatef(-0.15f, 0.05f, 0.25f);
    GLUquadric* eye1 = gluNewQuadric();
    gluSphere(eye1, 0.06f, 8, 8);
    gluDeleteQuadric(eye1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.15f, 0.05f, 0.25f);
    GLUquadric* eye2 = gluNewQuadric();
    gluSphere(eye2, 0.06f, 8, 8);
    gluDeleteQuadric(eye2);
    glPopMatrix();
    
    // Eye highlights (white dots)
    glColor3f(0.9f, 0.9f, 0.9f);
    glPushMatrix();
    glTranslatef(-0.14f, 0.08f, 0.28f);
    GLUquadric* eyeLight1 = gluNewQuadric();
    gluSphere(eyeLight1, 0.02f, 6, 6);
    gluDeleteQuadric(eyeLight1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.14f, 0.08f, 0.28f);
    GLUquadric* eyeLight2 = gluNewQuadric();
    gluSphere(eyeLight2, 0.02f, 6, 6);
    gluDeleteQuadric(eyeLight2);
    glPopMatrix();
    
    // Ears
    glColor3f(0.6f, 0.4f, 0.25f);
    // Left ear
    glPushMatrix();
    glTranslatef(-0.2f, 0.25f, 0.1f);
    glRotatef(-30.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* ear1 = gluNewQuadric();
    gluQuadricNormals(ear1, GLU_SMOOTH);
    gluCylinder(ear1, 0.09f, 0.02f, 0.28f, 10, 1);
    gluDeleteQuadric(ear1);
    // Inner ear (pink)
    glColor3f(0.85f, 0.6f, 0.6f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.02f);
    GLUquadric* innerEar1 = gluNewQuadric();
    gluCylinder(innerEar1, 0.06f, 0.01f, 0.2f, 8, 1);
    gluDeleteQuadric(innerEar1);
    glPopMatrix();
    glPopMatrix();
    
    // Right ear
    glColor3f(0.6f, 0.4f, 0.25f);
    glPushMatrix();
    glTranslatef(0.2f, 0.25f, 0.1f);
    glRotatef(30.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* ear2 = gluNewQuadric();
    gluQuadricNormals(ear2, GLU_SMOOTH);
    gluCylinder(ear2, 0.09f, 0.02f, 0.28f, 10, 1);
    gluDeleteQuadric(ear2);
    // Inner ear (pink)
    glColor3f(0.85f, 0.6f, 0.6f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.02f);
    GLUquadric* innerEar2 = gluNewQuadric();
    gluCylinder(innerEar2, 0.06f, 0.01f, 0.2f, 8, 1);
    gluDeleteQuadric(innerEar2);
    glPopMatrix();
    glPopMatrix();
    
    // === 3D ANTLERS (branching structure) ===
    glColor3f(0.45f, 0.35f, 0.25f); // Antler brown
    
    // Left antler
    glPushMatrix();
    glTranslatef(-0.12f, 0.28f, 0.05f);
    // Main beam
    glRotatef(-15.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(10.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* antlerMain1 = gluNewQuadric();
    gluCylinder(antlerMain1, 0.04f, 0.025f, 0.4f, 8, 1);
    gluDeleteQuadric(antlerMain1);
    
    // First tine (branch)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.15f);
    glRotatef(-35.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(25.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* tine1_1 = gluNewQuadric();
    gluCylinder(tine1_1, 0.025f, 0.01f, 0.2f, 6, 1);
    gluDeleteQuadric(tine1_1);
    glPopMatrix();
    
    // Second tine
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.28f);
    glRotatef(30.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(20.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* tine1_2 = gluNewQuadric();
    gluCylinder(tine1_2, 0.025f, 0.01f, 0.18f, 6, 1);
    gluDeleteQuadric(tine1_2);
    glPopMatrix();
    
    // Third tine (top)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.4f);
    glRotatef(5.0f, 0.0f, 1.0f, 0.0f);
    GLUquadric* tine1_3 = gluNewQuadric();
    gluCylinder(tine1_3, 0.02f, 0.005f, 0.12f, 6, 1);
    gluDeleteQuadric(tine1_3);
    glPopMatrix();
    glPopMatrix();
    
    // Right antler (mirror)
    glPushMatrix();
    glTranslatef(0.12f, 0.28f, 0.05f);
    // Main beam
    glRotatef(15.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(10.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* antlerMain2 = gluNewQuadric();
    gluCylinder(antlerMain2, 0.04f, 0.025f, 0.4f, 8, 1);
    gluDeleteQuadric(antlerMain2);
    
    // First tine
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.15f);
    glRotatef(35.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(25.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* tine2_1 = gluNewQuadric();
    gluCylinder(tine2_1, 0.025f, 0.01f, 0.2f, 6, 1);
    gluDeleteQuadric(tine2_1);
    glPopMatrix();
    
    // Second tine
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.28f);
    glRotatef(-30.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(20.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* tine2_2 = gluNewQuadric();
    gluCylinder(tine2_2, 0.025f, 0.01f, 0.18f, 6, 1);
    gluDeleteQuadric(tine2_2);
    glPopMatrix();
    
    // Third tine (top)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.4f);
    glRotatef(-5.0f, 0.0f, 1.0f, 0.0f);
    GLUquadric* tine2_3 = gluNewQuadric();
    gluCylinder(tine2_3, 0.02f, 0.005f, 0.12f, 6, 1);
    gluDeleteQuadric(tine2_3);
    glPopMatrix();
    glPopMatrix();
    
    glPopMatrix(); // End head
    
    // === LEGS ===
    float legCycle = deer->walkCycle;
    float legSwing = deer->isGrazing ? 0.0f : sinf(legCycle * 4.0f) * 20.0f;
    
    glColor3f(0.55f, 0.35f, 0.2f); // Darker brown for legs
    
    // Front left leg
    glPushMatrix();
    glTranslatef(-0.3f, -0.5f, 0.4f);
    glRotatef(legSwing, 1.0f, 0.0f, 0.0f);
    GLUquadric* leg1 = gluNewQuadric();
    gluQuadricNormals(leg1, GLU_SMOOTH);
    gluCylinder(leg1, 0.12f, 0.08f, 0.8f, 10, 1);
    gluDeleteQuadric(leg1);
    // Hoof
    glColor3f(0.15f, 0.15f, 0.15f);
    glTranslatef(0.0f, 0.0f, 0.8f);
    GLUquadric* hoof1 = gluNewQuadric();
    gluQuadricNormals(hoof1, GLU_SMOOTH);
    gluCylinder(hoof1, 0.08f, 0.06f, 0.12f, 10, 1);
    gluDeleteQuadric(hoof1);
    // Hoof split (cloven hoof detail)
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.12f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();
    glLineWidth(1.0f);
    glPopMatrix();
    
    // Front right leg
    glColor3f(0.55f, 0.35f, 0.2f);
    glPushMatrix();
    glTranslatef(0.3f, -0.5f, 0.4f);
    glRotatef(-legSwing, 1.0f, 0.0f, 0.0f);
    GLUquadric* leg2 = gluNewQuadric();
    gluQuadricNormals(leg2, GLU_SMOOTH);
    gluCylinder(leg2, 0.12f, 0.08f, 0.8f, 10, 1);
    gluDeleteQuadric(leg2);
    // Hoof
    glColor3f(0.15f, 0.15f, 0.15f);
    glTranslatef(0.0f, 0.0f, 0.8f);
    GLUquadric* hoof2 = gluNewQuadric();
    gluQuadricNormals(hoof2, GLU_SMOOTH);
    gluCylinder(hoof2, 0.08f, 0.06f, 0.12f, 10, 1);
    gluDeleteQuadric(hoof2);
    // Hoof split
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.12f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();
    glLineWidth(1.0f);
    glPopMatrix();
    
    // Back left leg
    glColor3f(0.55f, 0.35f, 0.2f);
    glPushMatrix();
    glTranslatef(-0.3f, -0.5f, -0.5f);
    glRotatef(-legSwing, 1.0f, 0.0f, 0.0f);
    GLUquadric* leg3 = gluNewQuadric();
    gluQuadricNormals(leg3, GLU_SMOOTH);
    gluCylinder(leg3, 0.12f, 0.08f, 0.8f, 10, 1);
    gluDeleteQuadric(leg3);
    // Hoof
    glColor3f(0.15f, 0.15f, 0.15f);
    glTranslatef(0.0f, 0.0f, 0.8f);
    GLUquadric* hoof3 = gluNewQuadric();
    gluQuadricNormals(hoof3, GLU_SMOOTH);
    gluCylinder(hoof3, 0.08f, 0.06f, 0.12f, 10, 1);
    gluDeleteQuadric(hoof3);
    // Hoof split
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.12f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();
    glLineWidth(1.0f);
    glPopMatrix();
    
    // Back right leg
    glColor3f(0.55f, 0.35f, 0.2f);
    glPushMatrix();
    glTranslatef(0.3f, -0.5f, -0.5f);
    glRotatef(legSwing, 1.0f, 0.0f, 0.0f);
    GLUquadric* leg4 = gluNewQuadric();
    gluQuadricNormals(leg4, GLU_SMOOTH);
    gluCylinder(leg4, 0.12f, 0.08f, 0.8f, 10, 1);
    gluDeleteQuadric(leg4);
    // Hoof
    glColor3f(0.15f, 0.15f, 0.15f);
    glTranslatef(0.0f, 0.0f, 0.8f);
    GLUquadric* hoof4 = gluNewQuadric();
    gluQuadricNormals(hoof4, GLU_SMOOTH);
    gluCylinder(hoof4, 0.08f, 0.06f, 0.12f, 10, 1);
    gluDeleteQuadric(hoof4);
    // Hoof split
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.12f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();
    glLineWidth(1.0f);
    glPopMatrix();
    
    // === TAIL ===
    glColor3f(0.6f, 0.4f, 0.25f);
    glPushMatrix();
    glTranslatef(0.0f, 0.2f, -0.9f);
    glRotatef(sinf(deer->tailWag) * 15.0f, 1.0f, 0.0f, 0.0f); // Tail wagging
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* tail = gluNewQuadric();
    gluQuadricNormals(tail, GLU_SMOOTH);
    gluCylinder(tail, 0.08f, 0.02f, 0.35f, 8, 1);
    gluDeleteQuadric(tail);
    // Tail tuft (fluffy)
    glColor3f(0.75f, 0.55f, 0.4f);
    glTranslatef(0.0f, 0.0f, 0.35f);
    GLUquadric* tuft = gluNewQuadric();
    gluSphere(tuft, 0.1f, 8, 8);
    gluDeleteQuadric(tuft);
    // Additional tuft detail
    glColor3f(0.95f, 0.9f, 0.85f); // White tip
    glTranslatef(0.0f, 0.0f, 0.05f);
    GLUquadric* tuftTip = gluNewQuadric();
    gluSphere(tuftTip, 0.06f, 8, 8);
    gluDeleteQuadric(tuftTip);
    glPopMatrix();
    
    glPopMatrix();
}

// Draw enhanced pine tree (same as scene 2)
void scene4_drawPineTree(float x, float y, float z, float scale)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(scale, scale, scale);
    
    // Enhanced tree trunk with texture variation
    GLUquadric* trunk = gluNewQuadric();
    gluQuadricNormals(trunk, GLU_SMOOTH);
    
    // Draw trunk segments with color variation for bark texture
    int trunkSegments = 8;
    float trunkHeight = 5.0f;
    float segmentHeight = trunkHeight / trunkSegments;
    
    for (int seg = 0; seg < trunkSegments; seg++)
    {
        float yPos = seg * segmentHeight;
        float topRadius = 0.35f - (seg * 0.02f);
        float bottomRadius = 0.35f - ((seg - 1) * 0.02f);
        
        // Bark color variation
        float barkVar = 0.35f - (seg % 2) * 0.03f;
        glColor3f(barkVar, barkVar * 0.7f, barkVar * 0.45f);
        
        glPushMatrix();
        glTranslatef(0.0f, yPos, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(trunk, bottomRadius, topRadius, segmentHeight, 16, 1);
        glPopMatrix();
    }
    gluDeleteQuadric(trunk);
    
    // Enhanced pine foliage (6 cone layers for fuller appearance)
    GLUquadric* cone = gluNewQuadric();
    gluQuadricNormals(cone, GLU_SMOOTH);
    
    int numLayers = 6;
    for (int i = 0; i < numLayers; i++)
    {
        float coneY = 3.0f + i * 1.0f;
        float coneSize = 2.2f - i * 0.3f;
        float coneHeight = 2.2f - i * 0.15f;
        
        // Color variation for depth - darker at bottom, lighter at top
        float greenBase = 0.08f + i * 0.02f;
        float greenIntensity = 0.35f + i * 0.03f;
        
        if (i % 2 == 0)
            glColor3f(greenBase, greenIntensity, greenBase);
        else
            glColor3f(greenBase + 0.02f, greenIntensity + 0.05f, greenBase + 0.02f);
        
        glPushMatrix();
        glTranslatef(0.0f, coneY, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(cone, coneSize, 0.0f, coneHeight, 16, 1);
        glPopMatrix();
        
        // Add smaller detail cones around main cone for bushier look
        if (i < numLayers - 1)
        {
            int detailCones = 4;
            for (int d = 0; d < detailCones; d++)
            {
                float angle = (d * 90.0f + i * 22.5f) * 3.14159f / 180.0f;
                float detailRadius = coneSize * 0.4f;
                float dx = detailRadius * cosf(angle);
                float dz = detailRadius * sinf(angle);
                
                glColor3f(greenBase + 0.01f, greenIntensity + 0.02f, greenBase + 0.01f);
                
                glPushMatrix();
                glTranslatef(dx, coneY + 0.3f, dz);
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                gluCylinder(cone, coneSize * 0.5f, 0.0f, coneHeight * 0.6f, 12, 1);
                glPopMatrix();
            }
        }
    }
    
    // Top pointed tip
    glColor3f(0.12f, 0.45f, 0.12f);
    glPushMatrix();
    glTranslatef(0.0f, 3.0f + numLayers * 1.0f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(cone, 0.3f, 0.0f, 0.8f, 12, 1);
    glPopMatrix();
    
    gluDeleteQuadric(cone);
    
    glPopMatrix();
}

// Draw pine trees around the scene
void scene4_drawPineTrees()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Set material properties for trees
    GLfloat matSpecular[] = {0.1f, 0.1f, 0.1f, 1.0f};
    GLfloat matShininess = 5.0f;
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);
    
    // Pine trees scattered around the scene with good spacing
    // Minimum distance of 18 units from center, 8+ units between trees
    
    // Far back (behind main tree)
    scene4_drawPineTree(-20.0f, 0.0f, -30.0f, 1.0f);
    scene4_drawPineTree(-8.0f, 0.0f, -32.0f, 0.95f);
    scene4_drawPineTree(8.0f, 0.0f, -33.0f, 1.05f);
    scene4_drawPineTree(20.0f, 0.0f, -30.0f, 1.0f);
    
    // Left side (well spaced)
    scene4_drawPineTree(-30.0f, 0.0f, -15.0f, 0.9f);
    scene4_drawPineTree(-32.0f, 0.0f, 0.0f, 1.1f);
    scene4_drawPineTree(-30.0f, 0.0f, 15.0f, 1.0f);
    
    // Right side (well spaced)
    scene4_drawPineTree(30.0f, 0.0f, -15.0f, 1.05f);
    scene4_drawPineTree(32.0f, 0.0f, 0.0f, 0.95f);
    scene4_drawPineTree(30.0f, 0.0f, 15.0f, 1.0f);
    
    // Front corners (framing but not blocking)
    scene4_drawPineTree(-25.0f, 0.0f, 25.0f, 1.0f);
    scene4_drawPineTree(25.0f, 0.0f, 25.0f, 0.9f);
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    glPopAttrib();
}

// --- Cloud Shadow System Implementation ---

void scene4_initCloudShadows() {
    for (int i = 0; i < S4_NUM_CLOUD_SHADOWS; i++) {
        // Random starting positions spread across the scene
        scene4_cloudShadows[i].x = ((rand() % 100) / 100.0f - 0.5f) * 60.0f; // -30 to +30
        scene4_cloudShadows[i].z = ((rand() % 100) / 100.0f - 0.5f) * 60.0f;
        
        // Varying sizes for depth
        scene4_cloudShadows[i].size = S4_CLOUD_SHADOW_SIZE + ((rand() % 100) / 100.0f) * 3.0f; // 5-8 units
        
        // All moving in roughly the same direction (wind) with slight variation
        scene4_cloudShadows[i].direction = 45.0f + ((rand() % 100) / 100.0f - 0.5f) * 20.0f; // 35-55 degrees
        
        // Varying speeds
        scene4_cloudShadows[i].speed = S4_CLOUD_SHADOW_SPEED + ((rand() % 100) / 100.0f) * 0.4f; // 0.8-1.2
        
        // Varying opacity for realism
        scene4_cloudShadows[i].opacity = 0.3f + ((rand() % 100) / 100.0f) * 0.2f; // 0.3-0.5
    }
}

void scene4_updateCloudShadows(float deltaTime) {
    for (int i = 0; i < S4_NUM_CLOUD_SHADOWS; i++) {
        // Move shadow in its direction
        float dirRadians = scene4_cloudShadows[i].direction * 3.14159f / 180.0f;
        scene4_cloudShadows[i].x += cosf(dirRadians) * scene4_cloudShadows[i].speed * deltaTime;
        scene4_cloudShadows[i].z += sinf(dirRadians) * scene4_cloudShadows[i].speed * deltaTime;
        
        // Wrap around when shadow goes off screen
        if (scene4_cloudShadows[i].x > 40.0f) {
            scene4_cloudShadows[i].x = -40.0f;
        } else if (scene4_cloudShadows[i].x < -40.0f) {
            scene4_cloudShadows[i].x = 40.0f;
        }
        
        if (scene4_cloudShadows[i].z > 40.0f) {
            scene4_cloudShadows[i].z = -40.0f;
        } else if (scene4_cloudShadows[i].z < -40.0f) {
            scene4_cloudShadows[i].z = 40.0f;
        }
    }
}

void scene4_drawCloudShadows() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Enable blending for semi-transparent shadows
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Disable lighting for shadows
    glDisable(GL_LIGHTING);
    
    // Draw slightly above ground to avoid z-fighting
    glDepthMask(GL_FALSE); // Don't write to depth buffer
    
    for (int i = 0; i < S4_NUM_CLOUD_SHADOWS; i++) {
        glPushMatrix();
        glTranslatef(scene4_cloudShadows[i].x, 0.02f, scene4_cloudShadows[i].z);
        
        // Draw cloud-like shadow with overlapping circles
        float baseSize = scene4_cloudShadows[i].size;
        float baseOpacity = scene4_cloudShadows[i].opacity;
        
        // Draw 4-6 overlapping circles to create cloud shape
        int numCircles = 2 + (i % 3); // 4-6 circles per shadow
        
        for (int circle = 0; circle < numCircles; circle++) {
            glPushMatrix();
            
            // Position circles in a cluster to form cloud shape
            float angle = (circle * 60.0f) * 3.14159f / 180.0f; // Spread around
            float distance = baseSize * 0.5f * (circle % 2 == 0 ? 0.6f : 0.8f);
            float offsetX = cosf(angle) * distance;
            float offsetZ = sinf(angle) * distance;
            glTranslatef(offsetX, 0.0f, offsetZ);
            
            // Vary circle size - larger in center, smaller at edges
            float circleSize = baseSize * (circle == 0 ? 1.0f : 0.7f - circle * 0.1f);
            
            // Draw smooth circle with gradient fade
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(0.0f, 0.0f, 0.0f, baseOpacity);
            glVertex3f(0.0f, 0.0f, 0.0f); // Center
            
            int segments = 32; // Smooth edges
            for (int j = 0; j <= segments; j++) {
                float circleAngle = (j * 360.0f / segments) * 3.14159f / 180.0f;
                
                float x = cosf(circleAngle) * circleSize;
                float z = sinf(circleAngle) * circleSize;
                
                // Smooth radial fade from center to edge
                float edgeFade = 1.0f - powf(j / (float)segments, 1.5f) * 0.7f;
                glColor4f(0.0f, 0.0f, 0.0f, baseOpacity * edgeFade);
                glVertex3f(x, 0.0f, z);
            }
            glEnd();
            
            glPopMatrix();
        }
        
        glPopMatrix();
    }
    
    glDepthMask(GL_TRUE); // Re-enable depth writing
    glDisable(GL_BLEND);
    
    glPopAttrib();
}
