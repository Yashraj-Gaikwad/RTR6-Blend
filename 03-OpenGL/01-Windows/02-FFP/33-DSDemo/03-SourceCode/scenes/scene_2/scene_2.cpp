// HOUSE

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"
#include <gl/GL.h>
#include <time.h>   // For seeding srand()

#define _USE_MATH_DEFINES

// Scene-specific lighting properties
GLfloat scene2_light_position[] = {0.0f, 1.0f, 1.0f, 1.0f};    // Directional light (w=0)
GLfloat scene2_light_ambient[]  = {0.1f, 0.1f, 0.15f, 1.0f};   // Dim bluish ambient light
GLfloat scene2_light_diffuse[]  = {0.4f, 0.4f, 0.6f, 1.0f};    // Soft bluish diffuse light
GLfloat scene2_light_specular[] = {0.6f, 0.6f, 0.7f, 1.0f};    // Subtle specular highlights with blue tint

// Scene-specific camera settings
float scene2_cameraX = 0.0f;
float scene2_cameraY = 1.0f;
float scene2_cameraZ = 50.0f;
float scene2_lookAtX = 0.0f;
float scene2_lookAtY = 1.0f;
float scene2_lookAtZ = 0.0f;
float scene2_yaw = 0.0f;
float scene2_pitch = 0.0f;

// Camera animation variables for scene 2
float scene2_cameraAnimationTime = 0.0f;
float scene2_animationDuration = 15.0f; // 12 seconds for house showcase
bool scene2_animationComplete = false;
float scene2_houseX = 0.0f; // House center position
float scene2_houseY = 0.0f;
float scene2_houseZ = 0.0f;
float scene2_cameraRadius = 60.0f; // Distance from house
float scene2_cameraHeight = 5.0f;  // Camera height above ground

GLuint scene2_moonTextureID;   // OpenGL texture ID for moon texture
float moonX = 0.0f, moonY = 35.0f, moonZ = -50.0f; // Moon position in scene (moved closer and lower)
float moonRadius = 8.0f; // Radius of moon sphere

// Swing animation variables
float scene2_swingAngle = 0.0f; // Current swing angle
float scene2_swingTime = 0.0f; // Time accumulator for swing animation

// 3D Cloud system constants for Scene 2
#define SCENE2_NUM_CLOUDS 15
#define SCENE2_CLOUD_PUFFS_PER_CLOUD 6

// Cloud structure for volumetric 3D clouds
typedef struct {
    float x, y, z;           // Cloud center position
    float vx, vy, vz;        // Drift velocity
    float scale;             // Overall cloud size
    float density;           // Opacity (0-1)
    float puffOffsets[SCENE2_CLOUD_PUFFS_PER_CLOUD][3];  // Offset for each puff sphere
    float puffSizes[SCENE2_CLOUD_PUFFS_PER_CLOUD];       // Size of each puff
} Scene2_Cloud;

// Cloud array for Scene 2
Scene2_Cloud scene2_clouds[SCENE2_NUM_CLOUDS];

// Cloud function declarations
void scene2_initClouds();
void scene2_updateClouds(float deltaTime);
void scene2_drawClouds();

// Cloud shadow system constants for Scene 2
#define S2_NUM_CLOUD_SHADOWS 5
#define S2_CLOUD_SHADOW_SIZE 2.0f
#define S2_CLOUD_SHADOW_SPEED 2.0f

// Structure for cloud shadow
typedef struct {
    float x, z;             // Current position on ground
    float size;             // Size of shadow
    float speed;            // Movement speed
    float direction;        // Movement direction (angle)
    float opacity;          // Shadow opacity (0.0 to 1.0)
} S2_CloudShadow;

// Cloud shadow array
S2_CloudShadow scene2_cloudShadows[S2_NUM_CLOUD_SHADOWS];

// Cloud shadow function declarations
void scene2_initCloudShadows();
void scene2_updateCloudShadows(float deltaTime);
void scene2_drawCloudShadows();

static GLuint wallTextureID = 0; // Global scope, initialized to 0 before texture is loaded
    static GLuint roofTextureID = 0;
    static GLuint chimneyTextureID = 0;
    static GLuint mountainTextureID = 0; // Texture for mountain terrain

    // Global texture ID

// Firefly system constants for Scene 2
#define S2_NUM_FIREFLIES 100            // Number of fireflies around house
#define S2_FIREFLY_SIZE 0.1f          // Size of firefly billboard
#define S2_FIREFLY_MIN_HEIGHT 0.0f     // Minimum height above ground
#define S2_FIREFLY_MAX_HEIGHT 5.0f    // Maximum height above ground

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
} Scene2_Firefly;

// Firefly array
Scene2_Firefly scene2_fireflies[S2_NUM_FIREFLIES];

// Lightning system variables for Scene 2
static float scene2_lightningTimer = 0.0f;
static float scene2_lightningIntensity = 0.0f;
static bool scene2_lightningActive = false;
static float scene2_lightningCooldown = 0.0f;
static float scene2_nextLightningDelay = 0.0f;

// Chimney smoke system constants for Scene 2
#define NUM_SMOKE_PARTICLES 100
#define SMOKE_LIFETIME 5.0f         // How long each particle lives (seconds)
#define SMOKE_SPAWN_RATE 0.15f      // Time between spawns (seconds)

// Structure for smoke particle (includes sparks)
typedef struct {
    float x, y, z;          // Current position
    float vx, vy, vz;       // Velocity (vy is upward, vx/vz for drift)
    float age;              // How old the particle is (0 = just created)
    float size;             // Size of particle (grows over time)
    bool active;            // Whether this particle slot is in use
    int type;               // 0 = smoke, 1 = spark/ember
    float brightness;       // For sparks - how bright they glow
} SmokeParticle;

// Smoke particle array
SmokeParticle smokeParticles[NUM_SMOKE_PARTICLES];
static float smokeSpawnTimer = 0.0f;

// House global scale factor
float houseGlobalScale = 1.5f; // Scale factor for entire house

// Chimney position (calculated from DrawChimney position + scale)
// DrawChimney: translate(3.0, 6.0, -4.0) * scale(0.8, 2.0, 0.8) * houseGlobalScale
static float chimneyTopX = 3.0f;
static float chimneyTopY = 8.0f;  // 6.0 + 2.0 (height after scale)
static float chimneyTopZ = -4.0f;

void scene2_drawMoon();
void scene2_updateCameraAnimation(float deltaTime);
float scene2_smoothStep(float t);
void scene2_drawFence();
void scene2_drawMountainTerrain();
void scene2_drawWell();
void scene2_drawSwing();
void scene2_drawTrees();
void scene2_drawPineTree(float x, float y, float z, float scale);
void scene2_drawOakTree(float x, float y, float z, float scale);
void scene2_drawWillowTree(float x, float y, float z, float scale);
void scene2_drawMailbox();

// Firefly functions for Scene 2
void scene2_initFireflies();
void scene2_updateFireflies(float deltaTime);
void scene2_drawFireflies();

// Lightning system functions for Scene 2
void scene2_initLightning();
void scene2_updateLightning(float deltaTime);
void scene2_drawLightningFlash();
void scene2_drawLightningBolt();

// Smoke system functions for Scene 2
void scene2_initSmoke();
void scene2_updateSmoke(float deltaTime);
void scene2_drawSmoke();

// Window lighting system for Scene 2
void scene2_setupWindowLights();

// Ripple system constants for Scene 2
#define S2_MAX_RIPPLES 50           // Maximum number of active ripples
#define S2_RIPPLE_LIFETIME 1.0f     // How long ripples last (seconds) - shorter for smaller ripples
#define S2_RIPPLE_SPEED 1.0f        // How fast ripples expand - slower for smaller ripples
#define S2_GROUND_LEVEL 0.0f        // Ground level for puddle ripples

// Structure to define a water ripple
typedef struct {
    float x, z;           // Center position of ripple
    float age;            // How old the ripple is (0 = just created)
    bool active;          // Whether this ripple slot is in use
} Scene2_Ripple;

// Ripple array for Scene 2
Scene2_Ripple scene2_ripples[S2_MAX_RIPPLES];

// Ripple functions for Scene 2
void scene2_initRipples();
void scene2_createRipple(float x, float z);
void scene2_updateRipples(float deltaTime);
void scene2_drawRipples();

// Porch light/lantern function for Scene 2
void scene2_drawPorchLantern();
void scene2_setupPorchLight();

// Garden path function for Scene 2
void scene2_drawGardenPath();

int initialize_scene_2(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    // Define desired spawn area ranges
    static float x_min = -75.0f;
    static float x_max =  75.0f;
    static float z_min = -75.0f;
    static float z_max =  75.0f;
    static float rain_start_height = 30.0f;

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
    
    glEnable(GL_COLOR_MATERIAL); // Enable color material for lighting to work with glColor3f or vertex colors
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE); // Make vertex colors affect ambient and diffuse light

    // Enable Texturing
    glEnable(GL_TEXTURE_2D);

    // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene2_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene2_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene2_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene2_light_specular);
    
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
    scene2_cameraAnimationTime = 0.0f;
    scene2_animationComplete = false;
    
    // Set initial camera position for animation (starting point of circular movement)
    scene2_cameraX = scene2_houseX + scene2_cameraRadius;
    scene2_cameraY = scene2_cameraHeight;
    scene2_cameraZ = scene2_houseZ;
    
    // Set scene-specific camera settings
    cameraX = scene2_cameraX;
    cameraY = scene2_cameraY;
    cameraZ = scene2_cameraZ;
    yaw = scene2_yaw;
    pitch = scene2_pitch;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect
    
    // Keep lookAt one unit forward (optional, not required for FFP rotate/translate)
    lookAtX = scene2_lookAtX;
    lookAtY = scene2_lookAtY;
    lookAtZ = scene2_lookAtZ;

    // Load house textures with error checking
    if (loadPNGTexture("assests\\textures\\wall.png", &wallTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for wall texture\n");
        return (-8);
    }
    
    if (loadPNGTexture("assests\\textures\\roof.png", &roofTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for roof texture\n");
        return (-9);
    }
    
    if (loadPNGTexture("assests\\textures\\chimney.png", &chimneyTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for chimney texture\n");
        return (-10);
    }
    
    // Load mountain texture (use wall texture as fallback if mountain.png doesn't exist)
    if (loadPNGTexture("assests\\textures\\mountain.png", &mountainTextureID) == FALSE)
    {
        fprintf(gpFile, "Mountain texture not found, using wall texture as fallback\n");
        mountainTextureID = wallTextureID; // Use wall texture as fallback
    }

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

    if (loadPNGTexture("assests\\textures\\moon.png", &scene2_moonTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for moon texture\n");
        return (-11);
    }

    setupFog();
    initRain();
    initGrassField();
    initFlowerField();
    scene2_initFireflies(); // Initialize firefly particle system
    scene2_initLightning(); // Initialize lightning system
    scene2_initSmoke(); // Initialize chimney smoke system
    scene2_initRipples(); // Initialize water ripple system
    scene2_initClouds(); // Initialize 3D cloud system
    scene2_initCloudShadows(); // Initialize cloud shadows


    glPopAttrib();

    return (0);
}

void display_scene_2(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    void DrawSimpleQuad(float x1, float y1, float z1,
        float x2, float y2, float z2,
        float x3, float y3, float z3,
        float x4, float y4, float z4,
        GLfloat nx, GLfloat ny, GLfloat nz);
    void DrawSimpleTriangle(float x1, float y1, float z1,
            float x2, float y2, float z2,
            float x3, float y3, float z3,
            GLfloat nx, GLfloat ny, GLfloat nz);
    void DrawMainWalls();
    void DrawColumn(float x, float y, float z);
    void DrawPitchedRoofSection(float base_width, float base_depth, float peak_height, float roof_height_offset, float z_offset);
    void DrawChimney();
    void DrawDoorWithFrame();
    void DrawWindow(float xPos, float yPos, float zPos, float width, float height);
    void DrawPorch();
    void DrawSteps();
    void ComputeNormal(const GLfloat v1[3], const GLfloat v2[3], const GLfloat v3[3], GLfloat normal[3]);
    void DrawTerrain(float size, int resolution, float heightScale, float textureRepeat);

    // Buffers are cleared centrally in OGL_main.cpp
    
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
    cameraX = scene2_cameraX;
    cameraY = scene2_cameraY;
    cameraZ = scene2_cameraZ;
    lookAtX = scene2_lookAtX;
    lookAtY = scene2_lookAtY;
    lookAtZ = scene2_lookAtZ;
    yaw = scene2_yaw;
    pitch = scene2_pitch;
	
    // --- Camera Control (WASD and Mouse) using shared globals ---
    // Apply inverse camera rotation, then translation
    gluLookAt(cameraX, cameraY, cameraZ, lookAtX, lookAtY, lookAtZ, 0, 1, 0);
    
    // Disable lighting only for skybox
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 1.0f, 1.0f);
    // Draw skybox centered on camera
    drawSkybox(50.0f, cameraX, cameraY, cameraZ);

    // Re-enable lighting for house and other objects
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    
    setupFog();
    
    // Setup window interior lights (point lights from windows)
    scene2_setupWindowLights();
    
    // Setup porch light (lantern by door)
    scene2_setupPorchLight();
    
    // --- Draw the Complex House ---
    glPushMatrix(); // Save the current (camera) matrix

        // **********************************************
        // NEW: Apply a uniform scaling factor to the entire house
        glScalef(houseGlobalScale, houseGlobalScale, houseGlobalScale);
        // **********************************************

        // All the house drawing calls remain the same, but their output
        // will now be scaled up by 'houseGlobalScale'
        DrawMainWalls();
        DrawPitchedRoofSection(10.0f, 10.0f, 3.0f, 6.0f, 0.0f); // Main roof
        DrawChimney();
        DrawDoorWithFrame();
        
        // Draw porch lantern (inside house matrix for proper scaling)
        //scene2_drawPorchLantern();

        // Windows on the front wall
        DrawWindow(-3.0f, 3.0f, 5.01f, 2.0f, 2.0f); // Left window
        DrawWindow( 3.0f, 3.0f, 5.01f, 2.0f, 2.0f); // Right window

        // Window on the left wall
        glPushMatrix();
            glTranslatef(-5.01f, 3.0f, 0.0f);  // Moved slightly inward from wall
            glRotatef(-90.0f, 0.0f, 1.0f, 0.0f); // Rotate to face right
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        // Window on the right wall
        glPushMatrix();
            glTranslatef(5.01f, 3.0f, 0.0f);   // Moved slightly inward from wall
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f); // Rotate to face left
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f, 2.0f);
        glPopMatrix();

        // Window on the back wall
        glPushMatrix();
            glTranslatef(0.0f, 3.0f, -5.01f);  // Moved slightly inward from wall
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f); // Rotate to face back
            DrawWindow(0.0f, 0.0f, 0.0f, 2.0f,  2.0f);
        glPopMatrix();

        DrawPorch();
        DrawSteps();

    glPopMatrix(); // Restore the camera matrix

    glColor3f(1.0f, 1.0f, 1.0f);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Draw clouds in sky near moon
    scene2_drawClouds();
    
    // Draw moon first (needs texturing)
    scene2_drawMoon();
    
    // Disable texturing after textured objects
    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    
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

    glPushMatrix();
    drawGround();
    glPopMatrix();
    
    // Draw cloud shadows on ground
    scene2_drawCloudShadows();
    
    // Draw mountain terrain in background
    glPushMatrix();
    scene2_drawMountainTerrain();
    glPopMatrix();
    
    // Draw garden path leading to door
    scene2_drawGardenPath();
    
    // Draw fence around the house
    scene2_drawFence();
    
    // Draw water well near the house
    scene2_drawWell();
    
    // Draw swing on the left side of the house
    scene2_drawSwing();
    
    // Draw trees around the property
    scene2_drawTrees();
    
    // Draw mailbox by the garden path
    scene2_drawMailbox();
    
    // Draw lightning bolt in 3D space (if active)
    scene2_drawLightningBolt();
    
    // Draw fireflies floating around house
    scene2_drawFireflies();
    
    // Draw chimney smoke particles
    scene2_drawSmoke();
    
    // Draw water puddle ripples from rain
    scene2_drawRipples();

    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    yaw = temp_yaw;
    pitch = temp_pitch;
    
    glEnable(GL_LIGHTING);

    // Render fade effect overlay
    renderFadeEffect();
    
    // Draw lightning screen flash (2D overlay)
    scene2_drawLightningFlash();

    glPopAttrib();

}

void DrawTerrain(float size, int resolution, float heightScale, float textureRepeat)
{
    float halfSize = size / 2.0f;
    float step = size / resolution;

    // Function to get height from X,Z coordinates (can be replaced with noise/perlin for realism)
    auto getHeight = [&](float x, float z) -> float {
        return heightScale * (sinf(x * 0.5f) * cosf(z * 0.5f));
    };

    // Compute normal at vertex (simple finite difference)
    auto computeNormal = [&](float x, float z) -> void {
        float hL = getHeight(x - step, z);
        float hR = getHeight(x + step, z);
        float hD = getHeight(x, z - step);
        float hU = getHeight(x, z + step);

        // Vector components of the normal
        float nx = hL - hR;
        float ny = 2.0f;
        float nz = hD - hU;

        float length = sqrtf(nx * nx + ny * ny + nz * nz);
        if(length != 0.0f) {
            nx /= length;
            ny /= length;
            nz /= length;
        }

        glNormal3f(nx, ny, nz);
    };

    glEnable(GL_TEXTURE_2D);
    // Bind your terrain texture before calling this function or inside as needed

    glBegin(GL_QUADS);

    for (int z = 0; z < resolution; ++z) {
        for (int x = 0; x < resolution; ++x) {
            float x0 = -halfSize + x * step;
            float z0 = -halfSize + z * step;
            float x1 = x0 + step;
            float z1 = z0 + step;

            float y00 = getHeight(x0, z0);
            float y10 = getHeight(x1, z0);
            float y11 = getHeight(x1, z1);
            float y01 = getHeight(x0, z1);

            float s0 = (float)x / resolution * textureRepeat;
            float t0 = (float)z / resolution * textureRepeat;
            float s1 = (float)(x + 1) / resolution * textureRepeat;
            float t1 = (float)(z + 1) / resolution * textureRepeat;

            // Bottom-left vertex
            computeNormal(x0, z0);
            glTexCoord2f(s0, t0);
            glVertex3f(x0, y00, z0);

            // Bottom-right vertex
            computeNormal(x1, z0);
            glTexCoord2f(s1, t0);
            glVertex3f(x1, y10, z0);

            // Top-right vertex
            computeNormal(x1, z1);
            glTexCoord2f(s1, t1);
            glVertex3f(x1, y11, z1);

            // Top-left vertex
            computeNormal(x0, z1);
            glTexCoord2f(s0, t1);
            glVertex3f(x0, y01, z1);
        }
    }

    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

// Helper to draw a textured quad with normals
void DrawSimpleQuad(float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float x4, float y4, float z4,
                      GLfloat nx, GLfloat ny, GLfloat nz) {
    glNormal3f(nx, ny, nz);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y1, z1);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x2, y2, z2);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x3, y3, z3);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x4, y4, z4);
}

// Draws a triangle with a single normal for the entire face
void DrawSimpleTriangle(float x1, float y1, float z1,
                        float x2, float y2, float z2,
                        float x3, float y3, float z3,
                        GLfloat nx, GLfloat ny, GLfloat nz) {
    glNormal3f(nx, ny, nz);
    glVertex3f(x1, y1, z1);
    glVertex3f(x2, y2, z2);
    glVertex3f(x3, y3, z3);
}

// Helper: Compute normal vector for a triangle defined by vertices v1, v2, v3
void ComputeNormal(const GLfloat v1[3], const GLfloat v2[3], const GLfloat v3[3], GLfloat normal[3]) {
    // Calculate vectors U = v2 - v1 and V = v3 - v1
    GLfloat U[3], V[3];
    U[0] = v2[0] - v1[0];
    U[1] = v2[1] - v1[1];
    U[2] = v2[2] - v1[2];

    V[0] = v3[0] - v1[0];
    V[1] = v3[1] - v1[1];
    V[2] = v3[2] - v1[2];

    // Cross product U x V
    normal[0] = U[1]*V[2] - U[2]*V[1];
    normal[1] = U[2]*V[0] - U[0]*V[2];
    normal[2] = U[0]*V[1] - U[1]*V[0];

    // Normalize the result
    GLfloat length = sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
    if (length != 0.0f) {
        normal[0] /= length;
        normal[1] /= length;
        normal[2] /= length;
    }
}

void scene2_drawMoon()
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    glEnable(GL_COLOR_MATERIAL);

    glDisable(GL_FOG);
    
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Enable texturing and set proper environment
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, scene2_moonTextureID);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    // Use white color to let texture show through
    glColor3f(1.0f, 1.0f, 1.0f);

    GLfloat emission[] = {0.8f, 0.8f, 0.7f, 0.5f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);

    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        gluSphere(quad, moonRadius, 36, 36);
    glPopMatrix();

    GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);

    // Keep texture enabled for the glow effect
    glBindTexture(GL_TEXTURE_2D, 0);

    // Draw glow effect around moon
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
        glTranslatef(moonX, moonY, moonZ);
        glColor4f(1.0f, 1.0f, 0.9f, 0.1f);
        gluSphere(quad, moonRadius * 1.1f, 36, 36);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glPopMatrix();

    glDisable(GL_BLEND);

    gluDeleteQuadric(quad);

    // Reset OpenGL states just in case
    glColor3f(1.0f, 1.0f, 1.0f);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);

    glDisable(GL_COLOR_MATERIAL);

    glPopAttrib();


}

// --- Complex House Components ---

void DrawMainWalls() {
    // Ensure texturing is enabled and bind wall texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, wallTextureID);
    
    // Set texture environment to modulate with lighting
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    // Use white color to let texture show through properly
    glColor3f(1.0f, 1.0f, 1.0f);

    // Set material properties for walls
    GLfloat matAmbient[] = {0.85f, 0.85f, 0.8f, 1.0f};
    GLfloat matDiffuse[] = {0.85f, 0.85f, 0.8f, 1.0f};
    GLfloat matSpecular[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat matShininess = 10.0f;
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);

    glBegin(GL_QUADS);
        // Front Wall (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(5.0f, 6.0f, 5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 6.0f, 5.0f);

        // Back Wall (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 6.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(5.0f, 6.0f, -5.0f);

        // Right Wall (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(5.0f, 6.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(5.0f, 6.0f, 5.0f);

        // Left Wall (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, 0.0f, 5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 6.0f, 5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 6.0f, -5.0f);
    glEnd();

    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);
}

void DrawPitchedRoofSection(float base_width, float base_depth, float peak_height, float roof_height_offset, float z_offset) {
    // Ensure texturing is enabled and bind the roof texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, roofTextureID);
    
    // Set texture environment to modulate with lighting
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glColor3f(1.0f, 1.0f, 1.0f); // Use white to let texture show through

    float half_width = base_width / 2.0f;
    float half_depth = base_depth / 2.0f;

    GLfloat frontLeft[3]  = {-half_width, roof_height_offset,  half_depth + z_offset};
    GLfloat frontRight[3] = { half_width, roof_height_offset,  half_depth + z_offset};
    GLfloat backLeft[3]   = {-half_width, roof_height_offset, -half_depth + z_offset};
    GLfloat backRight[3]  = { half_width, roof_height_offset, -half_depth + z_offset};
    GLfloat peak[3]       = {0.0f, roof_height_offset + peak_height, z_offset};

    GLfloat normal[3];

    glBegin(GL_TRIANGLES);
        // Front slope
        ComputeNormal(frontLeft, frontRight, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(frontLeft);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(frontRight);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);

        // Back slope
        ComputeNormal(backRight, backLeft, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(backRight);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(backLeft);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);

        // Left gable
        ComputeNormal(backLeft, frontLeft, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(backLeft);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(frontLeft);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);

        // Right gable
        ComputeNormal(frontRight, backRight, peak, normal);
        glNormal3fv(normal);
        glTexCoord2f(0.0f, 0.0f); glVertex3fv(frontRight);
        glTexCoord2f(1.0f, 0.0f); glVertex3fv(backRight);
        glTexCoord2f(0.5f, 1.0f); glVertex3fv(peak);
    glEnd();

    // Unbind the texture to avoid unintended usage later
    glBindTexture(GL_TEXTURE_2D, 0);
}

void DrawChimney() 
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, chimneyTextureID); // Bind brick texture
    
    // Set texture environment to modulate with lighting
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    glColor3f(1.0f, 1.0f, 1.0f); // Use white so texture colors show accurately

    glPushMatrix();
        glTranslatef(3.0f, 6.0f, -4.0f); // Position on the roof
        glScalef(0.8f, 2.0f, 0.8f);      // Scale for chimney size

        glBegin(GL_QUADS);
            // Front
            glNormal3f(0.0f, 0.0f, 1.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 1.0f, 0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 1.0f, 0.5f);

            // Back
            glNormal3f(0.0f, 0.0f, -1.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f, 1.0f,-0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f, 1.0f,-0.5f);

            // Right
            glNormal3f(1.0f, 0.0f, 0.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(0.5f, 1.0f,-0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(0.5f, 1.0f, 0.5f);

            // Left
            glNormal3f(-1.0f, 0.0f, 0.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.0f,-0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, 0.0f, 0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f, 1.0f, 0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 1.0f,-0.5f);

            // Top
            glNormal3f(0.0f, 1.0f, 0.0f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 1.0f, 0.5f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 1.0f, 0.5f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 1.0f,-0.5f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 1.0f,-0.5f);
        glEnd();
    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0); // Unbind texture
}

void DrawDoorWithFrame() {
    glEnable(GL_COLOR_MATERIAL);
    // Draw Door itself
    glColor3f(0.55f, 0.33f, 0.1f); // Richer brown for door
    
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.01f); // Slightly in front of the wall

        glBegin(GL_QUADS);
            // Front face with normal for lighting
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-1.0f, 0.0f, 0.0f,
                            1.0f, 0.0f, 0.0f,
                            1.0f, 3.0f, 0.0f,
                           -1.0f, 3.0f, 0.0f, 
                            0.0f, 0.0f, 1.0f);
        glEnd();

        // Optional: add door panel lines for detail (vertical and horizontal)
        glColor3f(0.36f, 0.21f, 0.05f); // Darker panel lines
        glLineWidth(2.0f);
        glBegin(GL_LINES);
            // Vertical panel lines
            glVertex3f(-0.3f, 0.5f, 0.01f);
            glVertex3f(-0.3f, 2.5f, 0.01f);

            glVertex3f(0.3f, 0.5f, 0.01f);
            glVertex3f(0.3f, 2.5f, 0.01f);

            // Horizontal panel lines
            glVertex3f(-0.8f, 1.0f, 0.01f);
            glVertex3f(0.8f, 1.0f, 0.01f);

            glVertex3f(-0.8f, 2.0f, 0.01f);
            glVertex3f(0.8f, 2.0f, 0.01f);
        glEnd();
    glPopMatrix();


    // Draw Door frame
    glColor3f(0.35f, 0.18f, 0.07f); // Darker brown frame

    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.02f); // Slightly in front, to avoid z-fighting

        glBegin(GL_QUADS);
            // Top frame with lighting normal
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-1.2f, 3.0f, 0.0f,
                            1.2f, 3.0f, 0.0f,
                            1.2f, 3.2f, 0.0f,
                           -1.2f, 3.2f, 0.0f,
                            0.0f, 0.0f, 1.0f);

            // Left frame side
            DrawSimpleQuad(-1.2f, 0.0f, 0.0f,
                           -1.0f, 0.0f, 0.0f,
                           -1.0f, 3.2f, 0.0f,
                           -1.2f, 3.2f, 0.0f,
                            0.0f, 0.0f, 1.0f);

            // Right frame side
            DrawSimpleQuad(1.0f, 0.0f, 0.0f,
                           1.2f, 0.0f, 0.0f,
                           1.2f, 3.2f, 0.0f,
                           1.0f, 3.2f, 0.0f,
                            0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
}

void DrawWindow(float xPos, float yPos, float zPos, float width, float height) {
    glEnable(GL_COLOR_MATERIAL);
    glPushMatrix();
    glTranslatef(xPos, yPos, zPos); // Position the window

    // --- Draw glowing interior light first (behind glass) ---
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
    
    // Warm orange/yellow glow from inside (reduced brightness)
    glColor4f(0.8f, 0.6f, 0.25f, 0.5f); // Dimmer warm interior light
    glBegin(GL_QUADS);
        glVertex3f(-width/2, -height/2, -0.02f); // Behind the glass
        glVertex3f( width/2, -height/2, -0.02f);
        glVertex3f( width/2,  height/2, -0.02f);
        glVertex3f(-width/2,  height/2, -0.02f);
    glEnd();
    
    // Add subtle outer glow halo
    glColor4f(0.8f, 0.5f, 0.15f, 0.2f); // Very dim outer glow
    glBegin(GL_QUADS);
        glVertex3f(-width/2 * 1.2f, -height/2 * 1.2f, -0.01f);
        glVertex3f( width/2 * 1.2f, -height/2 * 1.2f, -0.01f);
        glVertex3f( width/2 * 1.2f,  height/2 * 1.2f, -0.01f);
        glVertex3f(-width/2 * 1.2f,  height/2 * 1.2f, -0.01f);
    glEnd();
    
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    
    // Draw glass pane with warm tint (fully opaque to hide wall texture)
    glColor3f(0.85f, 0.75f, 0.55f); // Warm opaque glass with interior glow tint
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        DrawSimpleQuad(-width/2, -height/2, 0.01f,
                        width/2, -height/2, 0.01f,
                        width/2, height/2, 0.01f,
                       -width/2, height/2, 0.01f,
                        0.0f, 0.0f, 1.0f);
    glEnd();

    // Window Frame: add small shading difference
    glColor3f(0.35f, 0.18f, 0.0f); // Darker brown for frame
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        // Top frame
        DrawSimpleQuad(-width/2 - 0.1f, height/2, 0.02f,
                        width/2 + 0.1f, height/2, 0.02f,
                        width/2 + 0.1f, height/2 + 0.1f, 0.02f,
                       -width/2 - 0.1f, height/2 + 0.1f, 0.02f,
                        0.0f, 0.0f, 1.0f);
        // Bottom frame
        DrawSimpleQuad(-width/2 - 0.1f, -height/2 - 0.1f, 0.02f,
                        width/2 + 0.1f, -height/2 - 0.1f, 0.02f,
                        width/2 + 0.1f, -height/2, 0.02f,
                       -width/2 - 0.1f, -height/2, 0.02f,
                        0.0f, 0.0f, 1.0f);
        // Left frame
        DrawSimpleQuad(-width/2 - 0.1f, -height/2 - 0.1f, 0.02f,
                       -width/2,          -height/2 - 0.1f, 0.02f,
                       -width/2,          height/2 + 0.1f,  0.02f,
                       -width/2 - 0.1f,   height/2 + 0.1f,  0.02f,
                        0.0f, 0.0f, 1.0f);
        // Right frame
        DrawSimpleQuad(width/2, -height/2 - 0.1f, 0.02f,
                       width/2 + 0.1f, -height/2 - 0.1f, 0.02f,
                       width/2 + 0.1f, height/2 + 0.1f, 0.02f,
                       width/2, height/2 + 0.1f, 0.02f,
                        0.0f, 0.0f, 1.0f);
    glEnd();

    // Mullions: vertical and horizontal dividers in darker shade
    glColor3f(0.2f, 0.1f, 0.0f);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        // Vertical mullion
        DrawSimpleQuad(-0.05f, -height/2, 0.03f,
                       0.05f,  -height/2, 0.03f,
                       0.05f,   height/2, 0.03f,
                      -0.05f,   height/2, 0.03f,
                       0.0f, 0.0f, 1.0f);
        // Horizontal mullion
        DrawSimpleQuad(-width/2, -0.05f, 0.03f,
                        width/2, -0.05f, 0.03f,
                        width/2,  0.05f, 0.03f,
                       -width/2,  0.05f, 0.03f,
                        0.0f, 0.0f, 1.0f);
    glEnd();

    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
}

// Helper to draw a column at specified position
void DrawColumn(float x, float y, float z) {
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(0.3f, 3.0f, 0.3f);
        glBegin(GL_QUADS);
            // Front
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-0.5f, 0.0f, 0.5f,
                           0.5f, 0.0f, 0.5f,
                           0.5f, 1.0f, 0.5f,
                          -0.5f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f);

            // Back
            glNormal3f(0.0f, 0.0f, -1.0f);
            DrawSimpleQuad(0.5f, 0.0f, -0.5f,
                          -0.5f, 0.0f, -0.5f,
                          -0.5f, 1.0f, -0.5f,
                           0.5f, 1.0f, -0.5f, 0.0f, 0.0f, -1.0f);

            // Right
            glNormal3f(1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(0.5f, 0.0f, 0.5f,
                           0.5f, 0.0f, -0.5f,
                           0.5f, 1.0f, -0.5f,
                           0.5f, 1.0f, 0.5f, 1.0f, 0.0f, 0.0f);

            // Left
            glNormal3f(-1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(-0.5f, 0.0f, -0.5f,
                          -0.5f, 0.0f, 0.5f,
                          -0.5f, 1.0f, 0.5f,
                          -0.5f, 1.0f, -0.5f, -1.0f, 0.0f, 0.0f);
        glEnd();
    glPopMatrix();
}

void DrawPorch() {
    glEnable(GL_COLOR_MATERIAL);
    // Porch base: concrete/stone with shading
    glColor3f(0.6f, 0.6f, 0.65f); // Bluish gray
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 6.5f);
        glScalef(4.0f, 0.2f, 2.0f);

        glBegin(GL_QUADS);
            // Top surface
            glNormal3f(0.0f, 1.0f, 0.0f);
            DrawSimpleQuad(-0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, -0.5f,
                          -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f);

            // Bottom surface
            glNormal3f(0.0f, -1.0f, 0.0f);
            DrawSimpleQuad(-0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, -0.5f,
                          -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f);

            // Front face
            glNormal3f(0.0f, 0.0f, 1.0f);
            DrawSimpleQuad(-0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
                          -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f);

            // Back face
            glNormal3f(0.0f, 0.0f, -1.0f);
            DrawSimpleQuad(0.5f, -0.5f, -0.5f,
                           -0.5f, -0.5f, -0.5f,
                           -0.5f, 0.5f, -0.5f,
                           0.5f, 0.5f, -0.5f, 0.0f, 0.0f, -1.0f);

            // Right face
            glNormal3f(1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, -0.5f,
                           0.5f, 0.5f, -0.5f,
                           0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f);

            // Left face
            glNormal3f(-1.0f, 0.0f, 0.0f);
            DrawSimpleQuad(-0.5f, -0.5f, -0.5f,
                           -0.5f, -0.5f, 0.5f,
                           -0.5f, 0.5f, 0.5f,
                           -0.5f, 0.5f, -0.5f, -1.0f, 0.0f, 0.0f);
        glEnd();
    glPopMatrix();

    // Porch columns
    glColor3f(0.95f, 0.95f, 0.95f);
    //DrawColumn(-2.0f, 0.0f, 7.5f);
    //DrawColumn(2.0f, 0.0f, 7.5f);

    // Porch roof
    glColor3f(0.6f, 0.2f, 0.1f);
    glPushMatrix();
        glTranslatef(0.0f, 3.0f, 7.5f);
        glScalef(4.5f, 0.1f, 2.5f);
        glBegin(GL_QUADS);
            // Top surface
            glNormal3f(0.0f, 1.0f, 0.0f);
            //DrawSimpleQuad(-0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
                           0.5f, 0.5f, -0.5f,
            //              -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f);
            // Front side (simplified)
            glNormal3f(0.0f, 0.0f, 1.0f);
            //DrawSimpleQuad(-0.5f, -0.5f, 0.5f,
                           0.5f, -0.5f, 0.5f,
                           0.5f, 0.5f, 0.5f,
            //              -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f);
        glEnd();
    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
}

void DrawSteps() {
    glEnable(GL_COLOR_MATERIAL);
    glColor3f(0.4f, 0.4f, 0.4f); // Darker gray for steps
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 5.0f); // Base position

        // First step
        glPushMatrix();
            glTranslatef(0.0f, 0.0f, 0.5f);
            glScalef(2.5f, 0.2f, 1.0f);
            glBegin(GL_QUADS);
                DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f); // Top
                DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f); // Front
            glEnd();
        glPopMatrix();

        // Second step
        glPushMatrix();
            glTranslatef(0.0f, 0.2f, 1.5f);
            glScalef(2.0f, 0.2f, 1.0f);
            glBegin(GL_QUADS);
                DrawSimpleQuad(-0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f); // Top
                DrawSimpleQuad(-0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f); // Front
            glEnd();
        glPopMatrix();

    glPopMatrix();
    glDisable(GL_COLOR_MATERIAL);
}

// Smooth interpolation function (easing)
float scene2_smoothStep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

void scene2_updateCameraAnimation(float deltaTime) {
    if (scene2_animationComplete) {
        return; // Animation finished
    }
    
    // Update animation time
    scene2_cameraAnimationTime += deltaTime;
    
    // Calculate animation progress (0.0 to 1.0)
    float progress = scene2_cameraAnimationTime / scene2_animationDuration;
    
    if (progress >= 1.0f) {
        // Animation complete
        progress = 1.0f;
        scene2_animationComplete = true;
    }
    
    // Apply smooth easing
    float smoothProgress = scene2_smoothStep(progress);
    
    // Circular camera movement around the house
    float angle = progress * 2.0f * 3.14159f; // Full 360-degree rotation
    
    // Calculate camera position in a circle around the house
    scene2_cameraX = scene2_houseX + scene2_cameraRadius * sinf(angle);
    scene2_cameraZ = scene2_houseZ + scene2_cameraRadius * cosf(angle);
    
    // Vary camera height slightly for more dynamic movement
    scene2_cameraY = scene2_cameraHeight + 2.0f * sinf(progress * 4.0f * 3.14159f);
    
    // Always look at the house center
    scene2_lookAtX = scene2_houseX;
    scene2_lookAtY = scene2_houseY + 5.0f; // Look slightly up at the house
    scene2_lookAtZ = scene2_houseZ;
    
    // Calculate yaw and pitch to look at house
    float dx = scene2_lookAtX - scene2_cameraX;
    float dy = scene2_lookAtY - scene2_cameraY;
    float dz = scene2_lookAtZ - scene2_cameraZ;
    float distance = sqrtf(dx*dx + dz*dz);
    
    scene2_pitch = atan2f(dy, distance) * (180.0f / 3.14159f);
    scene2_yaw = atan2f(dx, -dz) * (180.0f / 3.14159f);
    
    // Update the GLOBAL camera variables that are actually used in rendering
    cameraX = scene2_cameraX;
    cameraY = scene2_cameraY;
    cameraZ = scene2_cameraZ;
    lookAtX = scene2_lookAtX;
    lookAtY = scene2_lookAtY;
    lookAtZ = scene2_lookAtZ;
    yaw = scene2_yaw;
    pitch = scene2_pitch;
}

void update_scene_2(void)
{
    // Update camera animation for house showcase
    // Reduced delta time due to batching optimization improving FPS
    scene2_updateCameraAnimation(0.005f); // Compensate for higher FPS after batch rendering
    
    // Update fade effect
    updateFadeEffect();
    
    updateRain(0.16f);

    grassAnimationAngle += 0.05f;
    if (grassAnimationAngle > 360.0f)
        grassAnimationAngle -= 360.0f;
    
    // Update fireflies
    scene2_updateFireflies(0.016f);
    
    // Update lightning system
    scene2_updateLightning(0.016f);
    
    // Update chimney smoke
    scene2_updateSmoke(0.016f);
    
    // Update ripples
    scene2_updateRipples(0.016f);
    
    // Update clouds
    scene2_updateClouds(0.01f);
    
    // Update cloud shadows
    scene2_updateCloudShadows(0.016f);
    
    // Update swing animation
    scene2_swingTime += 0.016f;
    
    // Create ripples when rain hits ground puddles (around house area)
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        // Check if raindrop is near ground level
        if (rainDrops[i].y <= S2_GROUND_LEVEL + 0.5f && rainDrops[i].y >= S2_GROUND_LEVEL - 0.5f) {
            // Create ripple at raindrop position (within range around house)
            float dx = rainDrops[i].x - scene2_houseX;
            float dz = rainDrops[i].z - scene2_houseZ;
            float distanceFromHouse = sqrtf(dx * dx + dz * dz);
            
            // Only create ripples within 40 units of house (puddle area)
            if (distanceFromHouse < 40.0f) {
                scene2_createRipple(rainDrops[i].x, rainDrops[i].z);
                // Move raindrop below surface to prevent multiple ripples
                rainDrops[i].y = S2_GROUND_LEVEL - 5.0f;
            }
        }
    }

    // Fade out removed - only fade in at scene start
}

void uninitialize_scene_2(void)
{
    if(wallTextureID)
    {
        glDeleteTextures(1, &wallTextureID);
        wallTextureID = 0;
    }

    if(roofTextureID)
    {
        glDeleteTextures(1, &roofTextureID);
        roofTextureID = 0;
    }

    if(chimneyTextureID)
    {
        glDeleteTextures(1, &chimneyTextureID);
        chimneyTextureID = 0;
    }
    
    if(mountainTextureID && mountainTextureID != wallTextureID)
    {
        glDeleteTextures(1, &mountainTextureID);
        mountainTextureID = 0;
    }

    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
}

// --- Firefly Particle System Implementation for Scene 2 ---

void scene2_initFireflies() {
    // Initialize fireflies around the house
    for (int i = 0; i < S2_NUM_FIREFLIES; i++) {
        // Random position around house (within 30 units)
        float angle = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        float radius = 15.0f + ((rand() % 1000) / 1000.0f) * 15.0f; // 15-30 units from house
        
        float randomX = scene2_houseX + cosf(angle) * radius;
        float randomZ = scene2_houseZ + sinf(angle) * radius;
        float randomHeight = S2_FIREFLY_MIN_HEIGHT + ((rand() % 1000) / 1000.0f) * 
                             (S2_FIREFLY_MAX_HEIGHT - S2_FIREFLY_MIN_HEIGHT);
        
        scene2_fireflies[i].baseX = randomX;
        scene2_fireflies[i].baseZ = randomZ;
        scene2_fireflies[i].x = randomX;
        scene2_fireflies[i].y = scene2_houseY + randomHeight;
        scene2_fireflies[i].z = randomZ;
        
        // Random orbital motion parameters
        scene2_fireflies[i].orbitRadius = 2.0f + ((rand() % 1000) / 1000.0f) * 3.0f; // 2-5 units
        scene2_fireflies[i].orbitAngle = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        scene2_fireflies[i].orbitSpeed = 0.3f + ((rand() % 1000) / 1000.0f) * 0.4f; // 0.3-0.7 rad/sec
        
        // Random vertical bobbing
        scene2_fireflies[i].vy = 0.2f + ((rand() % 1000) / 1000.0f) * 0.3f; // 0.2-0.5 units/sec
        
        // Random pulsing parameters
        scene2_fireflies[i].pulsePhase = ((rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
        scene2_fireflies[i].pulseSpeed = 2.0f + ((rand() % 1000) / 1000.0f) * 3.0f; // 2-5 Hz
        scene2_fireflies[i].brightness = 0.5f + ((rand() % 1000) / 1000.0f) * 0.5f; // 0.5-1.0
    }
}

void scene2_updateFireflies(float deltaTime) {
    for (int i = 0; i < S2_NUM_FIREFLIES; i++) {
        // Update orbital angle
        scene2_fireflies[i].orbitAngle += scene2_fireflies[i].orbitSpeed * deltaTime;
        if (scene2_fireflies[i].orbitAngle > 2.0f * 3.14159f) {
            scene2_fireflies[i].orbitAngle -= 2.0f * 3.14159f;
        }
        
        // Calculate orbital position (circular motion in XZ plane)
        float orbitX = cosf(scene2_fireflies[i].orbitAngle) * scene2_fireflies[i].orbitRadius;
        float orbitZ = sinf(scene2_fireflies[i].orbitAngle) * scene2_fireflies[i].orbitRadius;
        
        scene2_fireflies[i].x = scene2_fireflies[i].baseX + orbitX;
        scene2_fireflies[i].z = scene2_fireflies[i].baseZ + orbitZ;
        
        // Vertical bobbing (sine wave)
        scene2_fireflies[i].pulsePhase += scene2_fireflies[i].vy * deltaTime;
        float verticalOffset = sinf(scene2_fireflies[i].pulsePhase) * 2.0f;
        
        scene2_fireflies[i].y = scene2_houseY + S2_FIREFLY_MIN_HEIGHT + 3.0f + verticalOffset;
        
        // Update brightness (pulsing effect)
        float pulseTime = grassAnimationAngle * 0.1f * scene2_fireflies[i].pulseSpeed;
        scene2_fireflies[i].brightness = 0.3f + 0.7f * (0.5f + 0.5f * sinf(pulseTime + scene2_fireflies[i].pulsePhase));
    }
}

void scene2_drawFireflies() {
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
    
    for (int i = 0; i < S2_NUM_FIREFLIES; i++) {
        glPushMatrix();
        
        // Position firefly
        glTranslatef(scene2_fireflies[i].x, scene2_fireflies[i].y, scene2_fireflies[i].z);
        
        // Draw inner glow (bright core)
        float coreSize = S2_FIREFLY_SIZE * 0.5f;
        float brightness = scene2_fireflies[i].brightness;
        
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
        float glowSize = S2_FIREFLY_SIZE * 1.5f;
        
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

// --- Lightning System Implementation for Scene 2 ---

void scene2_initLightning() {
    scene2_lightningActive = false;
    scene2_lightningIntensity = 0.0f;
    scene2_lightningTimer = 0.0f;
    scene2_lightningCooldown = 0.0f;
    
    // Random initial delay before first lightning (3-8 seconds)
    scene2_nextLightningDelay = 3.0f + ((rand() % 1000) / 1000.0f) * 5.0f;
}

void scene2_updateLightning(float deltaTime) {
    scene2_lightningTimer += deltaTime;
    
    // Update cooldown
    if (scene2_lightningCooldown > 0.0f) {
        scene2_lightningCooldown -= deltaTime;
    }
    
    // Check if we should trigger lightning
    if (!scene2_lightningActive && scene2_lightningCooldown <= 0.0f && scene2_lightningTimer >= scene2_nextLightningDelay) {
        // Trigger lightning strike
        scene2_lightningActive = true;
        scene2_lightningIntensity = 1.0f;
        scene2_lightningTimer = 0.0f;
        
        // Set cooldown (minimum 2 seconds between strikes)
        scene2_lightningCooldown = 2.0f;
        
        // Random delay for next lightning (5-15 seconds)
        scene2_nextLightningDelay = 5.0f + ((rand() % 1000) / 1000.0f) * 10.0f;
    }
    
    // Fade out lightning
    if (scene2_lightningActive) {
        scene2_lightningIntensity *= 0.85f; // Quick fade
        
        if (scene2_lightningIntensity < 0.05f) {
            scene2_lightningActive = false;
            scene2_lightningIntensity = 0.0f;
        }
    }
}

void scene2_drawLightningFlash() {
    if (!scene2_lightningActive || scene2_lightningIntensity < 0.05f) {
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
    float alpha = scene2_lightningIntensity * 0.4f; // Max 60% opacity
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

void scene2_drawLightningBolt() {
    if (!scene2_lightningActive || scene2_lightningIntensity < 0.2f) {
        return; // Draw bolt when intensity is above 0.2 (visible longer)
    }
    
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG); // Disable fog so bolt is always visible
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
    glDisable(GL_TEXTURE_2D);
    glLineWidth(5.0f); // Thicker line for better visibility
    
    // Random position in sky near house
    float boltX = scene2_houseX + ((rand() % 40) - 20); // ±20 units from house
    float boltZ = scene2_houseZ + ((rand() % 40) - 20);
    float boltStartY = 50.0f; // Start high in sky
    float boltEndY = scene2_houseY;
    
    // Draw main lightning bolt (zigzag pattern)
    glBegin(GL_LINE_STRIP);
    
    float currentX = boltX;
    float currentZ = boltZ;
    float currentY = boltStartY;
    
    float alpha = scene2_lightningIntensity;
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

// --- Chimney Smoke System Implementation for Scene 2 ---

void scene2_initSmoke() {
    // Initialize all smoke particles as inactive
    for (int i = 0; i < NUM_SMOKE_PARTICLES; i++) {
        smokeParticles[i].active = false;
        smokeParticles[i].age = 0.0f;
    }
    smokeSpawnTimer = 0.0f;
}

void scene2_updateSmoke(float deltaTime) {
    // Update spawn timer
    smokeSpawnTimer += deltaTime;
    
    // Spawn new smoke particle if timer exceeded
    if (smokeSpawnTimer >= SMOKE_SPAWN_RATE) {
        smokeSpawnTimer = 0.0f;
        
        // Find inactive particle slot
        for (int i = 0; i < NUM_SMOKE_PARTICLES; i++) {
            if (!smokeParticles[i].active) {
                // Spawn at chimney top (with house scale applied)
                smokeParticles[i].x = chimneyTopX * houseGlobalScale;
                smokeParticles[i].y = chimneyTopY * houseGlobalScale;
                smokeParticles[i].z = chimneyTopZ * houseGlobalScale;
                
                // Random initial offset for variety
                smokeParticles[i].x += ((rand() % 100) / 100.0f - 0.5f) * 0.5f;
                smokeParticles[i].z += ((rand() % 100) / 100.0f - 0.5f) * 0.5f;
                
                // Determine particle type: 70% smoke, 30% sparks
                int randVal = rand() % 100;
                if (randVal < 30) {
                    // Spark/Ember
                    smokeParticles[i].type = 1;
                    smokeParticles[i].vy = 1.5f + ((rand() % 100) / 100.0f) * 1.0f; // Faster upward
                    smokeParticles[i].vx = ((rand() % 100) / 100.0f - 0.5f) * 0.4f;
                    smokeParticles[i].vz = ((rand() % 100) / 100.0f - 0.5f) * 0.4f;
                    smokeParticles[i].size = 0.1f + ((rand() % 100) / 100.0f) * 0.1f; // Smaller
                    smokeParticles[i].brightness = 1.0f; // Start bright
                } else {
                    // Smoke
                    smokeParticles[i].type = 0;
                    smokeParticles[i].vy = 0.8f + ((rand() % 100) / 100.0f) * 0.4f;
                    smokeParticles[i].vx = ((rand() % 100) / 100.0f - 0.5f) * 0.2f;
                    smokeParticles[i].vz = ((rand() % 100) / 100.0f - 0.5f) * 0.2f;
                    smokeParticles[i].size = 0.3f + ((rand() % 100) / 100.0f) * 0.2f;
                    smokeParticles[i].brightness = 0.0f;
                }
                
                smokeParticles[i].age = 0.0f;
                smokeParticles[i].active = true;
                break;
            }
        }
    }
    
    // Update all active particles
    for (int i = 0; i < NUM_SMOKE_PARTICLES; i++) {
        if (smokeParticles[i].active) {
            // Age the particle
            smokeParticles[i].age += deltaTime;
            
            // Deactivate if lifetime exceeded
            if (smokeParticles[i].age >= SMOKE_LIFETIME) {
                smokeParticles[i].active = false;
                continue;
            }
            
            // Update position based on velocity
            smokeParticles[i].x += smokeParticles[i].vx * deltaTime;
            smokeParticles[i].y += smokeParticles[i].vy * deltaTime;
            smokeParticles[i].z += smokeParticles[i].vz * deltaTime;
            
            if (smokeParticles[i].type == 0) {
                // Smoke: grow size over time
                smokeParticles[i].size += 0.1f * deltaTime;
                smokeParticles[i].vy *= 0.99f; // Slow down
            } else {
                // Spark: fade brightness and fall down
                smokeParticles[i].brightness -= 0.5f * deltaTime; // Fade out
                smokeParticles[i].vy -= 2.0f * deltaTime; // Gravity pulls down
                smokeParticles[i].size += 0.05f * deltaTime; // Slight growth
            }
        }
    }
}

void scene2_drawSmoke() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // Standard alpha blending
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
    
    for (int i = 0; i < NUM_SMOKE_PARTICLES; i++) {
        if (smokeParticles[i].active) {
            glPushMatrix();
            
            // Position particle
            glTranslatef(smokeParticles[i].x, smokeParticles[i].y, smokeParticles[i].z);
            
            // Calculate fade based on age
            float ageRatio = smokeParticles[i].age / SMOKE_LIFETIME;
            float alpha = 1.0f - ageRatio; // Fade out over time
            
            if (smokeParticles[i].type == 0) {
                // Smoke particle (gray)
                alpha *= 0.5f; // Max 50% opacity for translucent smoke
                float grayValue = 0.3f + ageRatio * 0.4f; // 0.3 (dark) to 0.7 (light gray)
                glColor4f(grayValue, grayValue, grayValue, alpha);
            } else {
                // Spark/Ember particle (red glow)
                float brightness = smokeParticles[i].brightness;
                if (brightness > 0.0f) {
                    // Bright red when young, fades to dark red
                    float r = 1.0f;
                    float g = brightness * 0.2f; // Slight orange tint when very bright
                    float b = 0.0f; // Pure red
                    alpha = brightness; // Alpha tied to brightness
                    glColor4f(r, g, b, alpha);
                } else {
                    // Dead spark (dark gray/black)
                    glColor4f(0.2f, 0.2f, 0.2f, alpha * 0.3f);
                }
            }
            
            float halfSize = smokeParticles[i].size * 0.5f;
            
            // Use additive blending for sparks to create glow
            if (smokeParticles[i].type == 1 && smokeParticles[i].brightness > 0.0f) {
                glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive for glow
            } else {
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // Normal alpha
            }
            
            glBegin(GL_QUADS);
            
            // Billboard quad facing camera
            glVertex3f(-halfSize * rightX - halfSize * upX,
                       -halfSize * rightY - halfSize * upY,
                       -halfSize * rightZ - halfSize * upZ);
            glVertex3f(halfSize * rightX - halfSize * upX,
                       halfSize * rightY - halfSize * upY,
                       halfSize * rightZ - halfSize * upZ);
            glVertex3f(halfSize * rightX + halfSize * upX,
                       halfSize * rightY + halfSize * upY,
                       halfSize * rightZ + halfSize * upZ);
            glVertex3f(-halfSize * rightX + halfSize * upX,
                       -halfSize * rightY + halfSize * upY,
                       -halfSize * rightZ + halfSize * upZ);
            
            glEnd();
            
            glPopMatrix();
        }
    }
    
    // Restore states
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// --- Window Interior Lighting System Implementation for Scene 2 ---

void scene2_setupWindowLights() {
    // Warm orange/yellow light color for cozy interior feeling (ultra-minimal intensity)
    GLfloat window_light_diffuse[] = {0.1f, 0.08f, 0.04f, 1.0f};  // Ultra dim warm orange
    GLfloat window_light_ambient[] = {0.02f, 0.02f, 0.01f, 1.0f}; // Ultra minimal warm ambient
    GLfloat window_light_specular[] = {0.05f, 0.04f, 0.02f, 1.0f}; // Barely visible warm specular
    
    // Attenuation for point lights (very aggressive falloff to limit range)
    float constant_attenuation = 0.5f;
    float linear_attenuation = 0.01f;     // Very fast falloff - light stays close to windows
    float quadratic_attenuation = 0.01f; // Very strong distance decay - prevents grass lighting
    
    // --- LIGHT1: Front Left Window ---
    glEnable(GL_LIGHT1);
    GLfloat light1_pos[] = {-3.0f * houseGlobalScale, 3.0f * houseGlobalScale, 5.5f * houseGlobalScale, 1.0f}; // Positional light
    glLightfv(GL_LIGHT1, GL_POSITION, light1_pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, window_light_diffuse);
    glLightfv(GL_LIGHT1, GL_AMBIENT, window_light_ambient);
    glLightfv(GL_LIGHT1, GL_SPECULAR, window_light_specular);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, constant_attenuation);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, linear_attenuation);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, quadratic_attenuation);
    
    // --- LIGHT2: Front Right Window ---
    glEnable(GL_LIGHT2);
    GLfloat light2_pos[] = {3.0f * houseGlobalScale, 3.0f * houseGlobalScale, 5.5f * houseGlobalScale, 1.0f};
    glLightfv(GL_LIGHT2, GL_POSITION, light2_pos);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, window_light_diffuse);
    glLightfv(GL_LIGHT2, GL_AMBIENT, window_light_ambient);
    glLightfv(GL_LIGHT2, GL_SPECULAR, window_light_specular);
    glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, constant_attenuation);
    glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, linear_attenuation);
    glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, quadratic_attenuation);
    
    // --- LIGHT3: Left Wall Window ---
    glEnable(GL_LIGHT3);
    GLfloat light3_pos[] = {-5.5f * houseGlobalScale, 3.0f * houseGlobalScale, 0.0f * houseGlobalScale, 1.0f};
    glLightfv(GL_LIGHT3, GL_POSITION, light3_pos);
    glLightfv(GL_LIGHT3, GL_DIFFUSE, window_light_diffuse);
    glLightfv(GL_LIGHT3, GL_AMBIENT, window_light_ambient);
    glLightfv(GL_LIGHT3, GL_SPECULAR, window_light_specular);
    glLightf(GL_LIGHT3, GL_CONSTANT_ATTENUATION, constant_attenuation);
    glLightf(GL_LIGHT3, GL_LINEAR_ATTENUATION, linear_attenuation);
    glLightf(GL_LIGHT3, GL_QUADRATIC_ATTENUATION, quadratic_attenuation);
    
    // --- LIGHT4: Right Wall Window ---
    glEnable(GL_LIGHT4);
    GLfloat light4_pos[] = {5.5f * houseGlobalScale, 3.0f * houseGlobalScale, 0.0f * houseGlobalScale, 1.0f};
    glLightfv(GL_LIGHT4, GL_POSITION, light4_pos);
    glLightfv(GL_LIGHT4, GL_DIFFUSE, window_light_diffuse);
    glLightfv(GL_LIGHT4, GL_AMBIENT, window_light_ambient);
    glLightfv(GL_LIGHT4, GL_SPECULAR, window_light_specular);
    glLightf(GL_LIGHT4, GL_CONSTANT_ATTENUATION, constant_attenuation);
    glLightf(GL_LIGHT4, GL_LINEAR_ATTENUATION, linear_attenuation);
    glLightf(GL_LIGHT4, GL_QUADRATIC_ATTENUATION, quadratic_attenuation);
    
    // --- LIGHT5: Back Wall Window ---
    glEnable(GL_LIGHT5);
    GLfloat light5_pos[] = {0.0f * houseGlobalScale, 3.0f * houseGlobalScale, -5.5f * houseGlobalScale, 1.0f};
    glLightfv(GL_LIGHT5, GL_POSITION, light5_pos);
    glLightfv(GL_LIGHT5, GL_DIFFUSE, window_light_diffuse);
    glLightfv(GL_LIGHT5, GL_AMBIENT, window_light_ambient);
    glLightfv(GL_LIGHT5, GL_SPECULAR, window_light_specular);
    glLightf(GL_LIGHT5, GL_CONSTANT_ATTENUATION, constant_attenuation);
    glLightf(GL_LIGHT5, GL_LINEAR_ATTENUATION, linear_attenuation);
    glLightf(GL_LIGHT5, GL_QUADRATIC_ATTENUATION, quadratic_attenuation);
}

// --- Water Puddle Ripple System Implementation for Scene 2 ---

void scene2_initRipples() {
    // Initialize all ripples as inactive
    for (int i = 0; i < S2_MAX_RIPPLES; i++) {
        scene2_ripples[i].active = false;
        scene2_ripples[i].age = 0.0f;
    }
}

void scene2_createRipple(float x, float z) {
    // Find an inactive ripple slot
    for (int i = 0; i < S2_MAX_RIPPLES; i++) {
        if (!scene2_ripples[i].active) {
            scene2_ripples[i].x = x;
            scene2_ripples[i].z = z;
            scene2_ripples[i].age = 0.0f;
            scene2_ripples[i].active = true;
            return;
        }
    }
    // If all slots are full, replace oldest ripple
    int oldestIndex = 0;
    float maxAge = scene2_ripples[0].age;
    for (int i = 1; i < S2_MAX_RIPPLES; i++) {
        if (scene2_ripples[i].age > maxAge) {
            maxAge = scene2_ripples[i].age;
            oldestIndex = i;
        }
    }
    scene2_ripples[oldestIndex].x = x;
    scene2_ripples[oldestIndex].z = z;
    scene2_ripples[oldestIndex].age = 0.0f;
    scene2_ripples[oldestIndex].active = true;
}

void scene2_updateRipples(float deltaTime) {
    for (int i = 0; i < S2_MAX_RIPPLES; i++) {
        if (scene2_ripples[i].active) {
            scene2_ripples[i].age += deltaTime;
            // Deactivate ripple if it's too old
            if (scene2_ripples[i].age > S2_RIPPLE_LIFETIME) {
                scene2_ripples[i].active = false;
            }
        }
    }
}

void scene2_drawRipples() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(2.0f); // Slightly thicker for better visibility
    
    // Draw each active ripple as concentric circles
    for (int i = 0; i < S2_MAX_RIPPLES; i++) {
        if (!scene2_ripples[i].active) continue;
        
        // Calculate ripple properties
        float rippleRadius = scene2_ripples[i].age * S2_RIPPLE_SPEED;
        float lifetimeRatio = scene2_ripples[i].age / S2_RIPPLE_LIFETIME;
        float alpha = 0.5f * (1.0f - lifetimeRatio); // Fade over lifetime
        
        // Draw multiple concentric rings for better visibility
        for (int ring = 0; ring < 2; ring++) { // Only 2 rings for smaller ripples
            float ringOffset = ring * 0.2f; // Smaller spacing between rings
            float currentRadius = rippleRadius + ringOffset;
            
            glBegin(GL_LINE_LOOP);
            glColor4f(0.6f, 0.8f, 1.0f, alpha * 0.7f); // Light blue-white water color
            
            int segments = 24;
            for (int seg = 0; seg < segments; seg++) {
                float angle = (seg / (float)segments) * 2.0f * 3.14159f;
                float x = scene2_ripples[i].x + cosf(angle) * currentRadius;
                float z = scene2_ripples[i].z + sinf(angle) * currentRadius;
                
                // Draw at ground level (slightly above to be visible)
                float y = S2_GROUND_LEVEL + 0.1f;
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

// --- Porch Light/Lantern System Implementation for Scene 2 ---

void scene2_setupPorchLight() {
    // Warm orange/yellow light for welcoming porch lantern
    GLfloat porch_light_diffuse[] = {0.6f, 0.5f, 0.2f, 1.0f};  // Warm orange glow
    GLfloat porch_light_ambient[] = {0.2f, 0.15f, 0.08f, 1.0f}; // Warm ambient
    GLfloat porch_light_specular[] = {0.3f, 0.25f, 0.12f, 1.0f}; // Subtle specular
    
    // Position near door (scaled with house)
    GLfloat light_pos[] = {-2.0f * houseGlobalScale, 4.0f * houseGlobalScale, 5.8f * houseGlobalScale, 1.0f};
    
    // Attenuation for focused porch lighting
    float constant_attenuation = 1.0f;
    float linear_attenuation = 0.08f;    // Moderate falloff
    float quadratic_attenuation = 0.02f; // Natural decay
    
    // Use LIGHT6 for porch light
    glEnable(GL_LIGHT6);
    glLightfv(GL_LIGHT6, GL_POSITION, light_pos);
    glLightfv(GL_LIGHT6, GL_DIFFUSE, porch_light_diffuse);
    glLightfv(GL_LIGHT6, GL_AMBIENT, porch_light_ambient);
    glLightfv(GL_LIGHT6, GL_SPECULAR, porch_light_specular);
    glLightf(GL_LIGHT6, GL_CONSTANT_ATTENUATION, constant_attenuation);
    glLightf(GL_LIGHT6, GL_LINEAR_ATTENUATION, linear_attenuation);
    glLightf(GL_LIGHT6, GL_QUADRATIC_ATTENUATION, quadratic_attenuation);
}

void scene2_drawPorchLantern() {
    glPushMatrix();
    
    // Position lantern to the left of door at eye level
    glTranslatef(-2.0f, 4.0f, 5.5f);
    
    // --- Draw Lantern Base/Mount ---
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_COLOR_MATERIAL);
    
    // Wall mount bracket (dark metal)
    glColor3f(0.2f, 0.2f, 0.2f);
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, -0.1f); // Slightly into wall
        glScalef(0.15f, 0.3f, 0.1f);
        // Draw mount bracket
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(-0.5f, -0.5f, 0.5f);
            glVertex3f( 0.5f, -0.5f, 0.5f);
            glVertex3f( 0.5f,  0.5f, 0.5f);
            glVertex3f(-0.5f,  0.5f, 0.5f);
        glEnd();
    glPopMatrix();
    
    // Lantern arm extending outward
    glColor3f(0.15f, 0.15f, 0.15f);
    glPushMatrix();
        glTranslatef(0.0f, 0.2f, 0.0f);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        glScalef(0.05f, 0.05f, 0.4f); // Long arm
        // Draw cylinder-like arm
        glBegin(GL_QUADS);
            for (int i = 0; i < 4; i++) {
                float angle1 = (i / 4.0f) * 2.0f * 3.14159f;
                float angle2 = ((i + 1) / 4.0f) * 2.0f * 3.14159f;
                glNormal3f(cosf(angle1), sinf(angle1), 0.0f);
                glVertex3f(cosf(angle1), sinf(angle1), 0.0f);
                glVertex3f(cosf(angle2), sinf(angle2), 0.0f);
                glVertex3f(cosf(angle2), sinf(angle2), 1.0f);
                glVertex3f(cosf(angle1), sinf(angle1), 1.0f);
            }
        glEnd();
    glPopMatrix();
    
    // --- Draw Lantern Body ---
    glPushMatrix();
        glTranslatef(0.4f, 0.2f, 0.0f); // At end of arm
        
        // Lantern frame (dark metal)
        glColor3f(0.1f, 0.1f, 0.1f);
        
        // Top cap
        glPushMatrix();
            glTranslatef(0.0f, 0.35f, 0.0f);
            glScalef(0.18f, 0.05f, 0.18f);
            // Draw cap
            glBegin(GL_QUADS);
                // Top
                glNormal3f(0.0f, 1.0f, 0.0f);
                glVertex3f(-0.5f, 0.5f, -0.5f);
                glVertex3f( 0.5f, 0.5f, -0.5f);
                glVertex3f( 0.5f, 0.5f,  0.5f);
                glVertex3f(-0.5f, 0.5f,  0.5f);
            glEnd();
        glPopMatrix();
        
        // Lantern glass/light chamber with emission
        GLfloat emission[] = {1.0f, 0.8f, 0.3f, 1.0f}; // Bright warm glow
        GLfloat no_emission[] = {0.0f, 0.0f, 0.0f, 1.0f};
        
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
        
        // Draw glowing center
        glDisable(GL_LIGHTING); // Disable for bright glow
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending
        
        glColor4f(1.0f, 0.85f, 0.4f, 0.9f); // Bright yellow-orange
        glPushMatrix();
            glScalef(0.12f, 0.25f, 0.12f);
            // Draw glowing cube/bulb
            glBegin(GL_QUADS);
                // Front
                glVertex3f(-0.5f, -0.5f,  0.5f);
                glVertex3f( 0.5f, -0.5f,  0.5f);
                glVertex3f( 0.5f,  0.5f,  0.5f);
                glVertex3f(-0.5f,  0.5f,  0.5f);
                // Back
                glVertex3f( 0.5f, -0.5f, -0.5f);
                glVertex3f(-0.5f, -0.5f, -0.5f);
                glVertex3f(-0.5f,  0.5f, -0.5f);
                glVertex3f( 0.5f,  0.5f, -0.5f);
                // Left
                glVertex3f(-0.5f, -0.5f, -0.5f);
                glVertex3f(-0.5f, -0.5f,  0.5f);
                glVertex3f(-0.5f,  0.5f,  0.5f);
                glVertex3f(-0.5f,  0.5f, -0.5f);
                // Right
                glVertex3f( 0.5f, -0.5f,  0.5f);
                glVertex3f( 0.5f, -0.5f, -0.5f);
                glVertex3f( 0.5f,  0.5f, -0.5f);
                glVertex3f( 0.5f,  0.5f,  0.5f);
                // Top
                glVertex3f(-0.5f,  0.5f,  0.5f);
                glVertex3f( 0.5f,  0.5f,  0.5f);
                glVertex3f( 0.5f,  0.5f, -0.5f);
                glVertex3f(-0.5f,  0.5f, -0.5f);
                // Bottom
                glVertex3f(-0.5f, -0.5f, -0.5f);
                glVertex3f( 0.5f, -0.5f, -0.5f);
                glVertex3f( 0.5f, -0.5f,  0.5f);
                glVertex3f(-0.5f, -0.5f,  0.5f);
            glEnd();
        glPopMatrix();
        
        // Add outer glow halo
        glColor4f(1.0f, 0.8f, 0.3f, 0.4f);
        glPushMatrix();
            glScalef(0.2f, 0.35f, 0.2f);
            // Draw larger glow
            glBegin(GL_QUADS);
                glVertex3f(-0.5f, -0.5f,  0.5f);
                glVertex3f( 0.5f, -0.5f,  0.5f);
                glVertex3f( 0.5f,  0.5f,  0.5f);
                glVertex3f(-0.5f,  0.5f,  0.5f);
            glEnd();
        glPopMatrix();
        
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
        
        // Reset emission
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, no_emission);
        
        // Bottom cap
        glColor3f(0.1f, 0.1f, 0.1f);
        glPushMatrix();
            glTranslatef(0.0f, -0.35f, 0.0f);
            glScalef(0.18f, 0.05f, 0.18f);
            glBegin(GL_QUADS);
                // Bottom
                glNormal3f(0.0f, -1.0f, 0.0f);
                glVertex3f(-0.5f, -0.5f,  0.5f);
                glVertex3f( 0.5f, -0.5f,  0.5f);
                glVertex3f( 0.5f, -0.5f, -0.5f);
                glVertex3f(-0.5f, -0.5f, -0.5f);
            glEnd();
        glPopMatrix();
        
    glPopMatrix();
    
    glDisable(GL_COLOR_MATERIAL);
    glPopMatrix();
}

// --- Garden Path/Walkway System Implementation for Scene 2 ---

void scene2_drawGardenPath() {
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_LIGHTING); // Enable lighting for 3D stones
    
    // Path leads from far front (Z=35) to door (Z=5.5 * houseGlobalScale) - much longer
    float pathStartZ = 50.0f;
    float pathEndZ = 6.5f * houseGlobalScale;
    float pathCenterX = 0.0f; // Centered on door
    float pathWidth = 5.5f;
    float stoneSpacing = 6.0f; // Distance between stones - much more spaced out
    
    // Calculate number of stones needed
    int numStones = (int)((pathStartZ - pathEndZ) / stoneSpacing) + 3;
    
    // Draw individual stepping stones as spheres
    for (int i = 0; i < numStones; i++) {
        float progress = i / (float)numStones;
        
        // Position along path with S-curve for natural look
        float z = pathStartZ - progress * (pathStartZ - pathEndZ);
        
        // Create S-shaped curve using sine function
        // The curve starts at 0, goes right, then left, then back to center
        float curveAmount = 3.0f; // Maximum offset from center
        float frequency = 1.5f; // How many curves along the path
        float x = pathCenterX + sinf(progress * 3.14159f * frequency) * curveAmount;
        
        // Fixed height at ground level
        float stoneY = S2_GROUND_LEVEL + 0.1f;
        
        // Consistent stone size
        float radius = 1.0f;
        
        // Choose stone color (various gray/tan shades) - use stone index for consistent colors
        int colorChoice = i % 6;
        switch(colorChoice) {
            case 0: glColor3f(0.55f, 0.55f, 0.55f); break; // Light gray
            case 1: glColor3f(0.45f, 0.45f, 0.45f); break; // Medium gray
            case 2: glColor3f(0.5f, 0.48f, 0.42f); break;  // Tan-gray
            case 3: glColor3f(0.48f, 0.5f, 0.48f); break;  // Greenish gray
            case 4: glColor3f(0.52f, 0.48f, 0.44f); break; // Brown-gray
            case 5: glColor3f(0.42f, 0.42f, 0.40f); break; // Dark gray
        }
        
        // Draw sphere as stepping stone (not flattened)
        glPushMatrix();
            glTranslatef(x+2.0f, stoneY, z);
            
            // Keep sphere more rounded (not flat)
            float heightScale = 0.6f; // 0.6 = somewhat rounded, not flat
            glScalef(radius, radius * heightScale, radius);
            
            // Draw sphere with reduced detail for performance
            int slices = 12;
            int stacks = 6;
            
            for (int j = 0; j < stacks; j++) {
                float lat0 = 3.14159f * (-0.5f + (float)(j) / stacks);
                float z0 = sinf(lat0);
                float zr0 = cosf(lat0);
                
                float lat1 = 3.14159f * (-0.5f + (float)(j + 1) / stacks);
                float z1 = sinf(lat1);
                float zr1 = cosf(lat1);
                
                glBegin(GL_QUAD_STRIP);
                for (int k = 0; k <= slices; k++) {
                    float lng = 2.0f * 3.14159f * (float)(k) / slices;
                    float x_coord = cosf(lng);
                    float y_coord = sinf(lng);
                    
                    glNormal3f(x_coord * zr0, y_coord * zr0, z0);
                    glVertex3f(x_coord * zr0, y_coord * zr0, z0);
                    
                    glNormal3f(x_coord * zr1, y_coord * zr1, z1);
                    glVertex3f(x_coord * zr1, y_coord * zr1, z1);
                }
                glEnd();
            }
            
        glPopMatrix();
    }
    
    // Add some small border stones along path edges for definition
    for (int i = 0; i < numStones; i += 4) {
        float progress = i / (float)numStones;
        float z = pathStartZ - progress * (pathStartZ - pathEndZ);
        
        // Left border stone (small flattened sphere)
        float leftX = pathCenterX - pathWidth * 0.6f;
        glColor3f(0.4f, 0.38f, 0.36f); // Darker border stones
        
        glPushMatrix();
            glTranslatef(leftX, S2_GROUND_LEVEL - 0.05f, z);
            glScalef(0.2f, 0.03f, 0.25f); // Very flat small stone
            
            // Simple sphere
            for (int j = 0; j < 6; j++) {
                float lat0 = 3.14159f * (-0.5f + (float)(j) / 6);
                float z0 = sinf(lat0);
                float zr0 = cosf(lat0);
                
                float lat1 = 3.14159f * (-0.5f + (float)(j + 1) / 6);
                float z1 = sinf(lat1);
                float zr1 = cosf(lat1);
                
                glBegin(GL_QUAD_STRIP);
                for (int k = 0; k <= 8; k++) {
                    float lng = 2.0f * 3.14159f * (float)(k) / 8;
                    float x_coord = cosf(lng);
                    float y_coord = sinf(lng);
                    
                    glNormal3f(x_coord * zr0, y_coord * zr0, z0);
                    glVertex3f(x_coord * zr0, y_coord * zr0, z0);
                    
                    glNormal3f(x_coord * zr1, y_coord * zr1, z1);
                    glVertex3f(x_coord * zr1, y_coord * zr1, z1);
                }
                glEnd();
            }
        glPopMatrix();
        
        // Right border stone (small flattened sphere)
        float rightX = pathCenterX + pathWidth * 0.6f;
        
        glPushMatrix();
            glTranslatef(rightX, S2_GROUND_LEVEL - 0.05f, z);
            glScalef(0.2f, 0.03f, 0.25f);
            
            // Simple sphere
            for (int j = 0; j < 6; j++) {
                float lat0 = 3.14159f * (-0.5f + (float)(j) / 6);
                float z0 = sinf(lat0);
                float zr0 = cosf(lat0);
                
                float lat1 = 3.14159f * (-0.5f + (float)(j + 1) / 6);
                float z1 = sinf(lat1);
                float zr1 = cosf(lat1);
                
                glBegin(GL_QUAD_STRIP);
                for (int k = 0; k <= 8; k++) {
                    float lng = 2.0f * 3.14159f * (float)(k) / 8;
                    float x_coord = cosf(lng);
                    float y_coord = sinf(lng);
                    
                    glNormal3f(x_coord * zr0, y_coord * zr0, z0);
                    glVertex3f(x_coord * zr0, y_coord * zr0, z0);
                    
                    glNormal3f(x_coord * zr1, y_coord * zr1, z1);
                    glVertex3f(x_coord * zr1, y_coord * zr1, z1);
                }
                glEnd();
            }
        glPopMatrix();
    }
    
    // Restore states
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
}

// --- 3D Cloud System Implementation for Scene 2 ---

void scene2_initClouds() {
    for (int i = 0; i < SCENE2_NUM_CLOUDS; i++) {
        // Position clouds all over the sky (not just around moon)
        scene2_clouds[i].x = (((rand() % 1000) / 1000.0f) - 0.5f) * 150.0f;  // -75 to +75 across sky
        scene2_clouds[i].y = 25.0f + ((rand() % 1000) / 1000.0f) * 30.0f;     // 25-55 height range
        scene2_clouds[i].z = -20.0f + (((rand() % 1000) / 1000.0f) - 0.5f) * 100.0f;  // Spread in depth (-70 to +30)
        
        // Moderate drift velocity
        scene2_clouds[i].vx = 1.5f + ((rand() % 1000) / 1000.0f) * 3.0f;     // 1.5-4.5 units/sec
        scene2_clouds[i].vy = -0.15f + ((rand() % 1000) / 1000.0f) * 0.3f;   // Slight vertical drift
        scene2_clouds[i].vz = -0.5f + ((rand() % 1000) / 1000.0f) * 1.0f;    // Some depth movement
        
        // Cloud size and density (varied)
        scene2_clouds[i].scale = 1.8f + ((rand() % 1000) / 1000.0f) * 2.2f;  // 1.8-4.0 units (reduced max size)
        scene2_clouds[i].density = 0.25f + ((rand() % 1000) / 1000.0f) * 0.45f; // 0.25-0.7 opacity
        
        // Generate individual puffs for volumetric appearance
        for (int j = 0; j < SCENE2_CLOUD_PUFFS_PER_CLOUD; j++) {
            // Random offset from cloud center
            scene2_clouds[i].puffOffsets[j][0] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            scene2_clouds[i].puffOffsets[j][1] = (((rand() % 1000) / 1000.0f) - 0.5f) * 1.5f;
            scene2_clouds[i].puffOffsets[j][2] = (((rand() % 1000) / 1000.0f) - 0.5f) * 2.0f;
            
            // Random puff size
            scene2_clouds[i].puffSizes[j] = 0.5f + ((rand() % 1000) / 1000.0f) * 1.0f; // 0.5-1.5
        }
    }
}

void scene2_updateClouds(float deltaTime) {
    for (int i = 0; i < SCENE2_NUM_CLOUDS; i++) {
        // Update position (drift across sky)
        scene2_clouds[i].x += scene2_clouds[i].vx * deltaTime;
        scene2_clouds[i].y += scene2_clouds[i].vy * deltaTime;
        scene2_clouds[i].z += scene2_clouds[i].vz * deltaTime;
        
        // Wrap around when clouds move across the entire sky
        if (scene2_clouds[i].x > 100.0f) {
            scene2_clouds[i].x = -100.0f;
        }
        if (scene2_clouds[i].x < -100.0f) {
            scene2_clouds[i].x = 100.0f;
        }
        
        // Keep clouds in vertical sky range
        if (scene2_clouds[i].y > 60.0f) scene2_clouds[i].y = 25.0f;
        if (scene2_clouds[i].y < 20.0f) scene2_clouds[i].y = 55.0f;
        
        // Wrap around in depth
        if (scene2_clouds[i].z > 50.0f) scene2_clouds[i].z = -80.0f;
        if (scene2_clouds[i].z < -80.0f) scene2_clouds[i].z = 50.0f;
    }
}

void scene2_drawClouds() {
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
    
    for (int i = 0; i < SCENE2_NUM_CLOUDS; i++) {
        // Draw each cloud as multiple overlapping spheres (puffs)
        for (int j = 0; j < SCENE2_CLOUD_PUFFS_PER_CLOUD; j++) {
            float puffX = scene2_clouds[i].x + scene2_clouds[i].puffOffsets[j][0] * scene2_clouds[i].scale;
            float puffY = scene2_clouds[i].y + scene2_clouds[i].puffOffsets[j][1] * scene2_clouds[i].scale;
            float puffZ = scene2_clouds[i].z + scene2_clouds[i].puffOffsets[j][2] * scene2_clouds[i].scale;
            float puffSize = scene2_clouds[i].puffSizes[j] * scene2_clouds[i].scale;
            
            // Adjust material alpha for this puff
            GLfloat puff_diffuse[] = {0.9f, 0.92f, 0.95f, scene2_clouds[i].density};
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

// --- Fence Drawing Implementation for Scene 2 ---

void scene2_drawFence() {
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glDisable(GL_TEXTURE_2D);
    
    // Fence properties
    float fenceDistance = 20.0f;  // Distance from house center
    float postHeight = 1.6f;       // Height of fence posts (increased from 1.2f)
    float postWidth = 0.15f;       // Width/depth of posts
    float railHeight = 0.08f;      // Thickness of horizontal rails
    float postSpacing = 0.5f;      // Distance between posts (reduced from 2.5f)
    float gateWidth = 6.0f;        // Width of gate opening (front)
    float picketWidth = 0.08f;     // Width of vertical pickets
    float picketHeight = 1.2f;     // Height of pickets (increased from 0.9f)
    float picketSpacing = 0.5f;    // Spacing between pickets (reduced from 0.35f)
    
    // Wooden brown colors
    GLfloat postColor[3] = {0.42f, 0.27f, 0.16f};   // Slightly lighter posts
    GLfloat railColor[3] = {0.38f, 0.24f, 0.14f};   // Darker rails
    GLfloat capColor[3] = {0.35f, 0.22f, 0.12f};    // Darkest for caps
    
    // Helper lambda to draw decorative post cap (pyramid)
    auto drawPostCap = [postWidth](float x, float z, float baseHeight, bool largeGateCap) {
        float capHeight = largeGateCap ? 0.25f : 0.15f;
        float capBaseSize = largeGateCap ? postWidth * 1.4f : postWidth * 1.2f;
        
        glPushMatrix();
        glTranslatef(x, baseHeight, z);
        
        // Draw pyramid cap
        glBegin(GL_TRIANGLES);
        
        // Front face
        glNormal3f(0.0f, 0.7f, 0.7f);
        glVertex3f(-capBaseSize/2, 0.0f, capBaseSize/2);
        glVertex3f(capBaseSize/2, 0.0f, capBaseSize/2);
        glVertex3f(0.0f, capHeight, 0.0f);
        
        // Right face
        glNormal3f(0.7f, 0.7f, 0.0f);
        glVertex3f(capBaseSize/2, 0.0f, capBaseSize/2);
        glVertex3f(capBaseSize/2, 0.0f, -capBaseSize/2);
        glVertex3f(0.0f, capHeight, 0.0f);
        
        // Back face
        glNormal3f(0.0f, 0.7f, -0.7f);
        glVertex3f(capBaseSize/2, 0.0f, -capBaseSize/2);
        glVertex3f(-capBaseSize/2, 0.0f, -capBaseSize/2);
        glVertex3f(0.0f, capHeight, 0.0f);
        
        // Left face
        glNormal3f(-0.7f, 0.7f, 0.0f);
        glVertex3f(-capBaseSize/2, 0.0f, -capBaseSize/2);
        glVertex3f(-capBaseSize/2, 0.0f, capBaseSize/2);
        glVertex3f(0.0f, capHeight, 0.0f);
        
        glEnd();
        
        // Draw base of cap (small platform)
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-capBaseSize/2, 0.0f, -capBaseSize/2);
        glVertex3f(-capBaseSize/2, 0.0f, capBaseSize/2);
        glVertex3f(capBaseSize/2, 0.0f, capBaseSize/2);
        glVertex3f(capBaseSize/2, 0.0f, -capBaseSize/2);
        glEnd();
        
        glPopMatrix();
    };
    
    // Helper lambda to draw a fence post
    auto drawPost = [postWidth, postHeight](float x, float z) {
        glPushMatrix();
        glTranslatef(x, postHeight / 2.0f, z);
        glScalef(postWidth, postHeight, postWidth);
        
        // Draw post as a simple cube
        glBegin(GL_QUADS);
        
        // Front face
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-0.5f, -0.5f, 0.5f);
        glVertex3f(0.5f, -0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f);
        glVertex3f(-0.5f, 0.5f, 0.5f);
        
        // Back face
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f(-0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, -0.5f, -0.5f);
        
        // Left face
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f(-0.5f, -0.5f, 0.5f);
        glVertex3f(-0.5f, 0.5f, 0.5f);
        glVertex3f(-0.5f, 0.5f, -0.5f);
        
        // Right face
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(0.5f, -0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f);
        glVertex3f(0.5f, -0.5f, 0.5f);
        
        // Top face
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-0.5f, 0.5f, -0.5f);
        glVertex3f(-0.5f, 0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, -0.5f);
        
        // Bottom face
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f(0.5f, -0.5f, -0.5f);
        glVertex3f(0.5f, -0.5f, 0.5f);
        glVertex3f(-0.5f, -0.5f, 0.5f);
        
        glEnd();
        glPopMatrix();
    };
    
    // Helper lambda to draw a horizontal rail between two posts
    auto drawRail = [railHeight](float x1, float z1, float x2, float z2, float heightOffset) {
        float midX = (x1 + x2) / 2.0f;
        float midZ = (z1 + z2) / 2.0f;
        float length = sqrtf((x2 - x1) * (x2 - x1) + (z2 - z1) * (z2 - z1));
        float angle = atan2f(z2 - z1, x2 - x1) * (180.0f / 3.14159f);
        
        glPushMatrix();
        glTranslatef(midX, heightOffset, midZ);
        glRotatef(angle, 0.0f, 1.0f, 0.0f);
        glScalef(length, railHeight, railHeight);
        
        // Draw rail as a thin box
        glBegin(GL_QUADS);
        
        // Front face
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-0.5f, -0.5f, 0.5f);
        glVertex3f(0.5f, -0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f);
        glVertex3f(-0.5f, 0.5f, 0.5f);
        
        // Back face
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f(-0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, -0.5f, -0.5f);
        
        // Top face
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-0.5f, 0.5f, -0.5f);
        glVertex3f(-0.5f, 0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, -0.5f);
        
        // Bottom face
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(-0.5f, -0.5f, -0.5f);
        glVertex3f(0.5f, -0.5f, -0.5f);
        glVertex3f(0.5f, -0.5f, 0.5f);
        glVertex3f(-0.5f, -0.5f, 0.5f);
        
        glEnd();
        glPopMatrix();
    };
    
    // Helper lambda to draw vertical pickets between posts
    auto drawPickets = [picketWidth, picketHeight, picketSpacing, railColor](float x1, float z1, float x2, float z2) {
        float dx = x2 - x1;
        float dz = z2 - z1;
        float sectionLength = sqrtf(dx * dx + dz * dz);
        int numPickets = (int)(sectionLength / picketSpacing);
        
        if (numPickets <= 0) return;
        
        float stepX = dx / numPickets;
        float stepZ = dz / numPickets;
        
        glColor3fv(railColor);  // Use rail color for pickets
        
        for (int i = 1; i < numPickets; i++) {
            float px = x1 + stepX * i;
            float pz = z1 + stepZ * i;
            
            glPushMatrix();
            glTranslatef(px, picketHeight / 2.0f, pz);
            glScalef(picketWidth, picketHeight, picketWidth);
            
            // Draw picket as thin vertical slat
            glBegin(GL_QUADS);
            
            // Front/Back/Left/Right faces
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(-0.5f, -0.5f, 0.5f);
            glVertex3f(0.5f, -0.5f, 0.5f);
            glVertex3f(0.5f, 0.5f, 0.5f);
            glVertex3f(-0.5f, 0.5f, 0.5f);
            
            glNormal3f(0.0f, 0.0f, -1.0f);
            glVertex3f(-0.5f, -0.5f, -0.5f);
            glVertex3f(-0.5f, 0.5f, -0.5f);
            glVertex3f(0.5f, 0.5f, -0.5f);
            glVertex3f(0.5f, -0.5f, -0.5f);
            
            glNormal3f(-1.0f, 0.0f, 0.0f);
            glVertex3f(-0.5f, -0.5f, -0.5f);
            glVertex3f(-0.5f, -0.5f, 0.5f);
            glVertex3f(-0.5f, 0.5f, 0.5f);
            glVertex3f(-0.5f, 0.5f, -0.5f);
            
            glNormal3f(1.0f, 0.0f, 0.0f);
            glVertex3f(0.5f, -0.5f, -0.5f);
            glVertex3f(0.5f, 0.5f, -0.5f);
            glVertex3f(0.5f, 0.5f, 0.5f);
            glVertex3f(0.5f, -0.5f, 0.5f);
            
            // Pointed top (pyramid cap on picket)
            glNormal3f(0.0f, 1.0f, 0.0f);
            glEnd();
            
            // Add small pointed top to picket
            glBegin(GL_TRIANGLES);
            float pointHeight = 0.15f;
            glNormal3f(0.0f, 0.7f, 0.7f);
            glVertex3f(-0.5f, 0.5f, 0.5f);
            glVertex3f(0.5f, 0.5f, 0.5f);
            glVertex3f(0.0f, 0.5f + pointHeight, 0.0f);
            
            glNormal3f(0.7f, 0.7f, 0.0f);
            glVertex3f(0.5f, 0.5f, 0.5f);
            glVertex3f(0.5f, 0.5f, -0.5f);
            glVertex3f(0.0f, 0.5f + pointHeight, 0.0f);
            
            glNormal3f(0.0f, 0.7f, -0.7f);
            glVertex3f(0.5f, 0.5f, -0.5f);
            glVertex3f(-0.5f, 0.5f, -0.5f);
            glVertex3f(0.0f, 0.5f + pointHeight, 0.0f);
            
            glNormal3f(-0.7f, 0.7f, 0.0f);
            glVertex3f(-0.5f, 0.5f, -0.5f);
            glVertex3f(-0.5f, 0.5f, 0.5f);
            glVertex3f(0.0f, 0.5f + pointHeight, 0.0f);
            
            glEnd();
            glPopMatrix();
        }
    };
    
    // Draw fence on all four sides with gate opening in front
    
    // --- FRONT SIDE (with gate opening) ---
    float frontZ = fenceDistance;
    // Left section (from left corner to gate)
    glColor3fv(postColor);
    for (float x = -fenceDistance; x < -gateWidth / 2.0f; x += postSpacing) {
        drawPost(x, frontZ);
        glColor3fv(capColor);
        drawPostCap(x, frontZ, postHeight, false);
        if (x + postSpacing < -gateWidth / 2.0f) {
            glColor3fv(railColor);
            drawRail(x, frontZ, x + postSpacing, frontZ, 0.4f);  // Lower rail
            drawRail(x, frontZ, x + postSpacing, frontZ, 0.8f);  // Upper rail
            drawPickets(x, frontZ, x + postSpacing, frontZ);     // Vertical pickets
        }
        glColor3fv(postColor);
    }
    // Gate posts (decorative larger caps)
    glColor3fv(postColor);
    drawPost(-gateWidth / 2.0f, frontZ);
    drawPost(gateWidth / 2.0f, frontZ);
    glColor3fv(capColor);
    drawPostCap(-gateWidth / 2.0f, frontZ, postHeight, true);  // Large decorative cap
    drawPostCap(gateWidth / 2.0f, frontZ, postHeight, true);   // Large decorative cap
    
    // Right section (from gate to right corner)
    glColor3fv(postColor);
    for (float x = gateWidth / 2.0f; x <= fenceDistance; x += postSpacing) {
        if (x > gateWidth / 2.0f) {
            drawPost(x, frontZ);
            glColor3fv(capColor);
            drawPostCap(x, frontZ, postHeight, false);
            glColor3fv(railColor);
            drawRail(x - postSpacing, frontZ, x, frontZ, 0.4f);  // Lower rail
            drawRail(x - postSpacing, frontZ, x, frontZ, 0.8f);  // Upper rail
            drawPickets(x - postSpacing, frontZ, x, frontZ);     // Vertical pickets
            glColor3fv(postColor);
        }
    }
    
    // --- BACK SIDE ---
    float backZ = -fenceDistance;
    glColor3fv(postColor);
    for (float x = -fenceDistance; x <= fenceDistance; x += postSpacing) {
        drawPost(x, backZ);
        glColor3fv(capColor);
        drawPostCap(x, backZ, postHeight, false);
        if (x + postSpacing <= fenceDistance) {
            glColor3fv(railColor);
            drawRail(x, backZ, x + postSpacing, backZ, 0.4f);  // Lower rail
            drawRail(x, backZ, x + postSpacing, backZ, 0.8f);  // Upper rail
            drawPickets(x, backZ, x + postSpacing, backZ);     // Vertical pickets
        }
        glColor3fv(postColor);
    }
    
    // --- LEFT SIDE ---
    float leftX = -fenceDistance;
    glColor3fv(postColor);
    for (float z = -fenceDistance; z <= fenceDistance; z += postSpacing) {
        if (z > -fenceDistance) {  // Skip corner post (already drawn)
            drawPost(leftX, z);
            glColor3fv(capColor);
            drawPostCap(leftX, z, postHeight, false);
            glColor3fv(postColor);
        }
        if (z + postSpacing <= fenceDistance && z > -fenceDistance) {
            glColor3fv(railColor);
            drawRail(leftX, z, leftX, z + postSpacing, 0.4f);  // Lower rail
            drawRail(leftX, z, leftX, z + postSpacing, 0.8f);  // Upper rail
            drawPickets(leftX, z, leftX, z + postSpacing);     // Vertical pickets
            glColor3fv(postColor);
        }
    }
    
    // --- RIGHT SIDE ---
    float rightX = fenceDistance;
    glColor3fv(postColor);
    for (float z = -fenceDistance; z <= fenceDistance; z += postSpacing) {
        if (z > -fenceDistance) {  // Skip corner post (already drawn)
            drawPost(rightX, z);
            glColor3fv(capColor);
            drawPostCap(rightX, z, postHeight, false);
            glColor3fv(postColor);
        }
        if (z + postSpacing <= fenceDistance && z > -fenceDistance) {
            glColor3fv(railColor);
            drawRail(rightX, z, rightX, z + postSpacing, 0.4f);  // Lower rail
            drawRail(rightX, z, rightX, z + postSpacing, 0.8f);  // Upper rail
            drawPickets(rightX, z, rightX, z + postSpacing);     // Vertical pickets
            glColor3fv(postColor);
        }
    }
    
    // Restore states
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
}

// Draw mountain terrain in the background around the house
void scene2_drawMountainTerrain()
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
    
    // Draw mountains in a circle around the house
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
        
        // Rotate mountain to face the house
        float rotAngle = atan2f(x, z) * 180.0f / 3.14159f;
        glRotatef(rotAngle, 0.0f, 1.0f, 0.0f);
        
        // Draw main mountain peak (large triangle) - extend base below ground
        float baseY = -5.0f; // Extend below ground level to hide gaps
        
        glBegin(GL_TRIANGLES);
        
        // Front face - medium gray (brighter)
        glColor3f(0.5f, 0.5f, 0.55f);
        glNormal3f(0.0f, 0.5f, 1.0f);
        glVertex3f(-width/2, baseY, 0.0f);
        glVertex3f(width/2, baseY, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        
        // Left face - lighter gray (sunlit)
        glColor3f(0.6f, 0.6f, 0.65f);
        glNormal3f(-0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(-width/2, baseY, 0.0f);
        glVertex3f(-width/4, baseY, -width/3);
        
        // Right face - medium-light gray
        glColor3f(0.55f, 0.55f, 0.6f);
        glNormal3f(0.5f, 0.5f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        glVertex3f(width/4, baseY, -width/3);
        glVertex3f(width/2, baseY, 0.0f);
        
        // Back face - medium gray
        glColor3f(0.45f, 0.45f, 0.5f);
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
            glColor3f(0.55f, 0.55f, 0.6f);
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
            glColor3f(0.52f, 0.52f, 0.58f);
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

// Draw old-fashioned water well with bucket
void scene2_drawWell()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Position well to the side of the house
    glPushMatrix();
    glTranslatef(15.0f, 0.0f, 10.0f); // Position near house
    
    // --- 1. Stone Well Base (circular) ---
    glColor3f(0.5f, 0.5f, 0.55f); // Gray stone color
    
    float wellRadius = 2.0f;
    float wellHeight = 1.5f;
    int segments = 16;
    
    // Draw cylindrical stone base
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; i++)
    {
        float angle = (i * 2.0f * 3.14159f) / segments;
        float x = wellRadius * cosf(angle);
        float z = wellRadius * sinf(angle);
        
        // Normal pointing outward
        glNormal3f(cosf(angle), 0.0f, sinf(angle));
        
        // Add slight color variation for stone texture
        float colorVar = 0.5f + 0.05f * (i % 2);
        glColor3f(colorVar, colorVar, colorVar + 0.05f);
        
        glVertex3f(x, wellHeight, z);
        glVertex3f(x, 0.0f, z);
    }
    glEnd();
    
    // Well top rim (darker stone)
    glColor3f(0.4f, 0.4f, 0.45f);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; i++)
    {
        float angle = (i * 2.0f * 3.14159f) / segments;
        float x1 = wellRadius * cosf(angle);
        float z1 = wellRadius * sinf(angle);
        float x2 = (wellRadius + 0.2f) * cosf(angle);
        float z2 = (wellRadius + 0.2f) * sinf(angle);
        
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(x2, wellHeight, z2);
        glVertex3f(x1, wellHeight, z1);
    }
    glEnd();
    
    // Inner well opening (dark)
    glColor3f(0.1f, 0.1f, 0.15f);
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, wellHeight, 0.0f);
    for (int i = 0; i <= segments; i++)
    {
        float angle = (i * 2.0f * 3.14159f) / segments;
        float x = (wellRadius - 0.3f) * cosf(angle);
        float z = (wellRadius - 0.3f) * sinf(angle);
        glVertex3f(x, wellHeight, z);
    }
    glEnd();
    
    // --- 2. Wooden Support Posts ---
    glColor3f(0.4f, 0.25f, 0.15f); // Brown wood color
    
    float postRadius = 0.15f;
    float postHeight = 3.5f;
    float postDistance = 2.0f;
    
    // Helper lambda to draw a wooden post
    auto drawPost = [&](float x, float z) {
        glPushMatrix();
        glTranslatef(x, wellHeight, z);
        
        // Draw post as octagonal prism
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 8; i++)
        {
            float angle = (i * 2.0f * 3.14159f) / 8;
            float px = postRadius * cosf(angle);
            float pz = postRadius * sinf(angle);
            
            glNormal3f(cosf(angle), 0.0f, sinf(angle));
            
            // Wood grain variation
            float woodVar = 0.4f + 0.05f * (i % 2);
            glColor3f(woodVar, woodVar * 0.6f, woodVar * 0.4f);
            
            glVertex3f(px, postHeight, pz);
            glVertex3f(px, 0.0f, pz);
        }
        glEnd();
        
        // Post cap
        glColor3f(0.35f, 0.2f, 0.1f);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(0.0f, postHeight, 0.0f);
        for (int i = 0; i <= 8; i++)
        {
            float angle = (i * 2.0f * 3.14159f) / 8;
            float px = postRadius * cosf(angle);
            float pz = postRadius * sinf(angle);
            glVertex3f(px, postHeight, pz);
        }
        glEnd();
        
        glPopMatrix();
    };
    
    // Draw two support posts
    drawPost(-postDistance, 0.0f);
    drawPost(postDistance, 0.0f);
    
    // --- 3. Horizontal Crossbeam (for rope) ---
    glColor3f(0.45f, 0.3f, 0.2f);
    
    float beamWidth = 0.2f;
    float beamLength = postDistance * 2.0f + 0.5f;
    float beamY = wellHeight + postHeight - 0.3f;
    
    glPushMatrix();
    glTranslatef(0.0f, beamY, 0.0f);
    // No rotation needed - beam aligns with X-axis where posts are located
    
    // Draw crossbeam as rectangular prism
    glBegin(GL_QUADS);
    
    // Top face
    glNormal3f(0.0f, 1.0f, 0.0f);
    glColor3f(0.45f, 0.3f, 0.2f);
    glVertex3f(-beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, beamWidth/2);
    
    // Bottom face
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, -beamWidth/2, -beamWidth/2);
    
    // Front face
    glNormal3f(0.0f, 0.0f, 1.0f);
    glColor3f(0.4f, 0.25f, 0.18f);
    glVertex3f(-beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, beamWidth/2);
    
    // Back face
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(beamLength/2, -beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, -beamWidth/2, -beamWidth/2);
    
    // Left face
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-beamLength/2, -beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(-beamLength/2, -beamWidth/2, beamWidth/2);
    
    // Right face
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, -beamWidth/2);
    
    glEnd();
    glPopMatrix();
    
    // --- 4. Pitched Roof Over Well ---
    glColor3f(0.5f, 0.3f, 0.2f); // Darker wood for roof
    
    float roofHeight = wellHeight + postHeight + 0.0f;
    float roofWidth = postDistance * 2.0f + 1.5f; // Wider to cover posts (along X-axis)
    float roofDepth = 2.5f; // Depth along Z-axis
    float roofPeakHeight = 1.5f; // Taller roof
    
    // Gabled roof with ridge running along X-axis (aligned with posts)
    // Ridge line runs from (-roofWidth/2, peak) to (roofWidth/2, peak)
    
    glBegin(GL_QUADS);
    
    // Front slope (facing +Z direction)
    glNormal3f(0.0f, 0.7f, 0.7f);
    glColor3f(0.5f, 0.3f, 0.2f);
    glVertex3f(-roofWidth/2, roofHeight, roofDepth/2);
    glVertex3f(roofWidth/2, roofHeight, roofDepth/2);
    glVertex3f(roofWidth/2, roofHeight + roofPeakHeight, 0.0f);
    glVertex3f(-roofWidth/2, roofHeight + roofPeakHeight, 0.0f);
    
    // Back slope (facing -Z direction)
    glNormal3f(0.0f, 0.7f, -0.7f);
    glColor3f(0.48f, 0.28f, 0.18f);
    glVertex3f(roofWidth/2, roofHeight, -roofDepth/2);
    glVertex3f(-roofWidth/2, roofHeight, -roofDepth/2);
    glVertex3f(-roofWidth/2, roofHeight + roofPeakHeight, 0.0f);
    glVertex3f(roofWidth/2, roofHeight + roofPeakHeight, 0.0f);
    
    glEnd();
    
    // Gable ends (triangular ends)
    glBegin(GL_TRIANGLES);
    
    // Left gable (at -X)
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glColor3f(0.46f, 0.26f, 0.16f);
    glVertex3f(-roofWidth/2, roofHeight, -roofDepth/2);
    glVertex3f(-roofWidth/2, roofHeight, roofDepth/2);
    glVertex3f(-roofWidth/2, roofHeight + roofPeakHeight, 0.0f);
    
    // Right gable (at +X)
    glNormal3f(1.0f, 0.0f, 0.0f);
    glColor3f(0.44f, 0.24f, 0.14f);
    glVertex3f(roofWidth/2, roofHeight, roofDepth/2);
    glVertex3f(roofWidth/2, roofHeight, -roofDepth/2);
    glVertex3f(roofWidth/2, roofHeight + roofPeakHeight, 0.0f);
    
    glEnd();
    
    // --- 5. Rope ---
    glColor3f(0.6f, 0.5f, 0.3f); // Tan rope color
    glLineWidth(3.0f);
    
    float ropeStartY = beamY;
    float bucketY = wellHeight + 0.5f; // Bucket hanging above well opening
    
    glBegin(GL_LINES);
    glVertex3f(0.0f, ropeStartY, 0.0f);
    glVertex3f(0.0f, bucketY + 0.4f, 0.0f);
    glEnd();
    
    glLineWidth(1.0f);
    
    // --- 6. Wooden Bucket ---
    glColor3f(0.5f, 0.35f, 0.25f); // Wood bucket color
    
    float bucketRadius = 0.4f;
    float bucketHeight = 0.5f;
    
    glPushMatrix();
    glTranslatef(0.0f, bucketY, 0.0f);
    
    // Bucket body (tapered cylinder)
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; i++)
    {
        float angle = (i * 2.0f * 3.14159f) / segments;
        float xTop = bucketRadius * 0.9f * cosf(angle);
        float zTop = bucketRadius * 0.9f * sinf(angle);
        float xBot = bucketRadius * cosf(angle);
        float zBot = bucketRadius * sinf(angle);
        
        // Normal calculation for tapered surface
        float nx = cosf(angle);
        float nz = sinf(angle);
        glNormal3f(nx, 0.1f, nz);
        
        // Wood plank variation
        if (i % 2 == 0)
            glColor3f(0.5f, 0.35f, 0.25f);
        else
            glColor3f(0.48f, 0.33f, 0.23f);
        
        glVertex3f(xTop, bucketHeight, zTop);
        glVertex3f(xBot, 0.0f, zBot);
    }
    glEnd();
    
    // Bucket bottom
    glColor3f(0.45f, 0.3f, 0.2f);
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    for (int i = 0; i <= segments; i++)
    {
        float angle = (i * 2.0f * 3.14159f) / segments;
        float x = bucketRadius * cosf(angle);
        float z = bucketRadius * sinf(angle);
        glVertex3f(x, 0.0f, z);
    }
    glEnd();
    
    // Bucket metal bands (dark)
    glColor3f(0.3f, 0.3f, 0.35f);
    glLineWidth(4.0f);
    
    for (int band = 0; band < 2; band++)
    {
        float bandY = bucketHeight * (0.3f + band * 0.4f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < segments; i++)
        {
            float angle = (i * 2.0f * 3.14159f) / segments;
            float x = bucketRadius * cosf(angle);
            float z = bucketRadius * sinf(angle);
            glVertex3f(x, bandY, z);
        }
        glEnd();
    }
    
    glLineWidth(1.0f);
    
    // Bucket handle (metal)
    glColor3f(0.4f, 0.4f, 0.45f);
    glLineWidth(3.0f);
    
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 10; i++)
    {
        float t = i / 10.0f;
        float angle = 3.14159f * t;
        float x = bucketRadius * 0.7f * sinf(angle);
        float y = bucketHeight + 0.3f * (1.0f - cosf(angle));
        glVertex3f(x, y, 0.0f);
    }
    glEnd();
    
    glLineWidth(1.0f);
    
    glPopMatrix();
    
    glPopMatrix();
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    glPopAttrib();
}

// Draw 3D swing structure
void scene2_drawSwing()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Position swing on the left side of the house (opposite to well)
    glPushMatrix();
    glTranslatef(-15.0f, 0.0f, 10.0f); // Left side of house
    
    // Swing dimensions (larger size)
    float postRadius = 0.3f;
    float postHeight = 6.0f;
    float postDistance = 4.5f; // Distance between posts
    float beamWidth = 0.35f;
    float beamLength = postDistance + 1.5f;
    int segments = 12;
    
    // --- 1. Support Posts (A-frame style) ---
    glColor3f(0.45f, 0.3f, 0.2f); // Brown wood color
    
    // Helper lambda to draw a wooden post
    auto drawPost = [&](float x, float z, float tiltAngle) {
        glPushMatrix();
        glTranslatef(x, 0.0f, z);
        
        // Tilt the post for A-frame structure
        if (x < 0) {
            glRotatef(tiltAngle, 0.0f, 0.0f, 1.0f); // Tilt left post outward
        } else {
            glRotatef(-tiltAngle, 0.0f, 0.0f, 1.0f); // Tilt right post outward
        }
        
        // Draw post as octagonal prism
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 8; i++)
        {
            float angle = (i * 2.0f * 3.14159f) / 8;
            float px = postRadius * cosf(angle);
            float pz = postRadius * sinf(angle);
            
            glNormal3f(cosf(angle), 0.0f, sinf(angle));
            
            // Wood grain variation
            float woodVar = 0.45f + 0.05f * (i % 2);
            glColor3f(woodVar, woodVar * 0.65f, woodVar * 0.45f);
            
            glVertex3f(px, postHeight, pz);
            glVertex3f(px, 0.0f, pz);
        }
        glEnd();
        
        // Post cap
        glColor3f(0.4f, 0.25f, 0.15f);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(0.0f, postHeight, 0.0f);
        for (int i = 0; i <= 8; i++)
        {
            float angle = (i * 2.0f * 3.14159f) / 8;
            float px = postRadius * cosf(angle);
            float pz = postRadius * sinf(angle);
            glVertex3f(px, postHeight, pz);
        }
        glEnd();
        
        glPopMatrix();
    };
    
    // Draw four posts (two on each side for stability)
    float tiltAngle = 8.0f; // Slight outward tilt for A-frame
    drawPost(-postDistance/2, -0.5f, tiltAngle);
    drawPost(-postDistance/2, 0.5f, tiltAngle);
    drawPost(postDistance/2, -0.5f, tiltAngle);
    drawPost(postDistance/2, 0.5f, tiltAngle);
    
    // --- 2. Top Crossbeam ---
    glColor3f(0.5f, 0.35f, 0.25f);
    
    float beamY = postHeight - 0.2f;
    
    glPushMatrix();
    glTranslatef(0.0f, beamY, 0.0f);
    
    // Draw crossbeam as rectangular prism (along X-axis)
    glBegin(GL_QUADS);
    
    // Top face
    glNormal3f(0.0f, 1.0f, 0.0f);
    glColor3f(0.5f, 0.35f, 0.25f);
    glVertex3f(-beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, beamWidth/2);
    
    // Bottom face
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, -beamWidth/2, -beamWidth/2);
    
    // Front face
    glNormal3f(0.0f, 0.0f, 1.0f);
    glColor3f(0.48f, 0.33f, 0.23f);
    glVertex3f(-beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, beamWidth/2);
    
    // Back face
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(beamLength/2, -beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, -beamWidth/2, -beamWidth/2);
    
    // Left face
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-beamLength/2, -beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(-beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(-beamLength/2, -beamWidth/2, beamWidth/2);
    
    // Right face
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(beamLength/2, -beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, beamWidth/2);
    glVertex3f(beamLength/2, beamWidth/2, -beamWidth/2);
    glVertex3f(beamLength/2, -beamWidth/2, -beamWidth/2);
    
    glEnd();
    glPopMatrix();
    
    // --- 3. Support Braces (diagonal supports) ---
    glColor3f(0.42f, 0.28f, 0.18f);
    glLineWidth(4.0f);
    
    // Left side braces
    glBegin(GL_LINES);
    glVertex3f(-postDistance/2, 0.0f, -0.5f);
    glVertex3f(-postDistance/2 + 0.5f, postHeight * 0.6f, 0.0f);
    
    glVertex3f(-postDistance/2, 0.0f, 0.5f);
    glVertex3f(-postDistance/2 + 0.5f, postHeight * 0.6f, 0.0f);
    
    // Right side braces
    glVertex3f(postDistance/2, 0.0f, -0.5f);
    glVertex3f(postDistance/2 - 0.5f, postHeight * 0.6f, 0.0f);
    
    glVertex3f(postDistance/2, 0.0f, 0.5f);
    glVertex3f(postDistance/2 - 0.5f, postHeight * 0.6f, 0.0f);
    glEnd();
    
    glLineWidth(1.0f);
    
    // --- 4. Chains (with animation) ---
    glColor3f(0.35f, 0.35f, 0.4f); // Metal chain color
    glLineWidth(3.0f);
    
    float chainAttachX = 0.9f; // Distance from center for chain attachment
    float seatY = 2.0f; // Height of swing seat
    float chainTopY = beamY - beamWidth/2;
    
    // Calculate swing animation (vertical/forward-backward motion)
    float swingAmplitude = 30.0f; // Maximum swing angle in degrees
    float swingSpeed = 1.5f; // Swing speed
    scene2_swingAngle = swingAmplitude * sinf(scene2_swingTime * swingSpeed);
    
    // Calculate chain end positions based on swing angle (swinging in Z-axis)
    float swingAngleRad = scene2_swingAngle * 3.14159f / 180.0f;
    float chainLength = chainTopY - seatY;
    float seatZOffset = chainLength * sinf(swingAngleRad); // Z-axis movement (forward/backward)
    float seatYAdjusted = chainTopY - chainLength * cosf(swingAngleRad);
    
    // Left chain
    glBegin(GL_LINES);
    glVertex3f(-chainAttachX, chainTopY, 0.0f);
    glVertex3f(-chainAttachX, seatYAdjusted + 0.15f, seatZOffset);
    glEnd();
    
    // Right chain
    glBegin(GL_LINES);
    glVertex3f(chainAttachX, chainTopY, 0.0f);
    glVertex3f(chainAttachX, seatYAdjusted + 0.15f, seatZOffset);
    glEnd();
    
    glLineWidth(1.0f);
    
    // --- 5. Swing Seat (with animation) ---
    glColor3f(0.55f, 0.4f, 0.3f); // Wooden seat color
    
    float seatWidth = 2.0f;
    float seatDepth = 0.6f;
    float seatThickness = 0.12f;
    
    glPushMatrix();
    // Apply swing animation to seat (vertical swinging motion)
    glTranslatef(0.0f, seatYAdjusted, seatZOffset);
    glRotatef(scene2_swingAngle, 1.0f, 0.0f, 0.0f); // Rotate seat around X-axis for vertical swing
    
    // Seat planks (draw 3 planks for detail)
    for (int plank = 0; plank < 3; plank++)
    {
        float plankZ = -seatDepth/2 + (plank * seatDepth/2.5f);
        float plankDepth = seatDepth / 3.5f;
        
        // Alternate plank colors slightly
        if (plank % 2 == 0)
            glColor3f(0.55f, 0.4f, 0.3f);
        else
            glColor3f(0.52f, 0.38f, 0.28f);
        
        glBegin(GL_QUADS);
        
        // Top face
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-seatWidth/2, seatThickness/2, plankZ);
        glVertex3f(seatWidth/2, seatThickness/2, plankZ);
        glVertex3f(seatWidth/2, seatThickness/2, plankZ + plankDepth);
        glVertex3f(-seatWidth/2, seatThickness/2, plankZ + plankDepth);
        
        // Bottom face
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(-seatWidth/2, -seatThickness/2, plankZ + plankDepth);
        glVertex3f(seatWidth/2, -seatThickness/2, plankZ + plankDepth);
        glVertex3f(seatWidth/2, -seatThickness/2, plankZ);
        glVertex3f(-seatWidth/2, -seatThickness/2, plankZ);
        
        // Front face
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-seatWidth/2, -seatThickness/2, plankZ + plankDepth);
        glVertex3f(-seatWidth/2, seatThickness/2, plankZ + plankDepth);
        glVertex3f(seatWidth/2, seatThickness/2, plankZ + plankDepth);
        glVertex3f(seatWidth/2, -seatThickness/2, plankZ + plankDepth);
        
        // Back face
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(seatWidth/2, -seatThickness/2, plankZ);
        glVertex3f(seatWidth/2, seatThickness/2, plankZ);
        glVertex3f(-seatWidth/2, seatThickness/2, plankZ);
        glVertex3f(-seatWidth/2, -seatThickness/2, plankZ);
        
        glEnd();
    }
    
    // Chain attachment points on seat (small metal rings)
    glColor3f(0.3f, 0.3f, 0.35f);
    
    // Left attachment ring
    glPushMatrix();
    glTranslatef(-chainAttachX, seatThickness/2 + 0.05f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; i++)
    {
        float angle = (i * 2.0f * 3.14159f) / segments;
        float x = 0.08f * cosf(angle);
        float y = 0.08f * sinf(angle);
        glVertex3f(x, y, 0.0f);
    }
    glEnd();
    glPopMatrix();
    
    // Right attachment ring
    glPushMatrix();
    glTranslatef(chainAttachX, seatThickness/2 + 0.05f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; i++)
    {
        float angle = (i * 2.0f * 3.14159f) / segments;
        float x = 0.08f * cosf(angle);
        float y = 0.08f * sinf(angle);
        glVertex3f(x, y, 0.0f);
    }
    glEnd();
    glPopMatrix();
    
    glPopMatrix(); // End seat matrix
    
    glPopMatrix(); // End swing position matrix
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    glPopAttrib();
}

// Draw enhanced pine tree
void scene2_drawPineTree(float x, float y, float z, float scale)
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

// Draw oak tree
void scene2_drawOakTree(float x, float y, float z, float scale)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(scale, scale, scale);
    
    // Tree trunk
    glColor3f(0.4f, 0.3f, 0.2f);
    GLUquadric* trunk = gluNewQuadric();
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(trunk, 0.4f, 0.35f, 4.0f, 12, 1);
    glPopMatrix();
    gluDeleteQuadric(trunk);
    
    // Oak foliage (spherical crown)
    glColor3f(0.15f, 0.5f, 0.15f);
    
    // Main crown
    GLUquadric* crown = gluNewQuadric();
    glPushMatrix();
    glTranslatef(0.0f, 5.0f, 0.0f);
    gluSphere(crown, 2.5f, 16, 16);
    glPopMatrix();
    
    // Additional foliage clusters for fuller look
    glColor3f(0.13f, 0.48f, 0.13f);
    glPushMatrix();
    glTranslatef(-1.2f, 4.5f, 0.8f);
    gluSphere(crown, 1.5f, 12, 12);
    glPopMatrix();
    
    glColor3f(0.17f, 0.52f, 0.17f);
    glPushMatrix();
    glTranslatef(1.0f, 4.8f, -0.6f);
    gluSphere(crown, 1.3f, 12, 12);
    glPopMatrix();
    
    gluDeleteQuadric(crown);
    
    glPopMatrix();
}

// Draw willow tree
void scene2_drawWillowTree(float x, float y, float z, float scale)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(scale, scale, scale);
    
    // Tree trunk
    glColor3f(0.38f, 0.28f, 0.18f);
    GLUquadric* trunk = gluNewQuadric();
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(trunk, 0.5f, 0.4f, 5.0f, 12, 1);
    glPopMatrix();
    gluDeleteQuadric(trunk);
    
    // Willow foliage (drooping branches)
    glColor3f(0.2f, 0.55f, 0.2f);
    
    // Top crown
    GLUquadric* crown = gluNewQuadric();
    glPushMatrix();
    glTranslatef(0.0f, 5.5f, 0.0f);
    gluSphere(crown, 2.0f, 16, 16);
    glPopMatrix();
    
    // Drooping branches (elongated spheres)
    int numBranches = 8;
    for (int i = 0; i < numBranches; i++)
    {
        float angle = (i * 360.0f / numBranches) * 3.14159f / 180.0f;
        float radius = 1.5f;
        float bx = radius * cosf(angle);
        float bz = radius * sinf(angle);
        
        glColor3f(0.18f + (i % 2) * 0.04f, 0.53f + (i % 2) * 0.04f, 0.18f + (i % 2) * 0.04f);
        
        glPushMatrix();
        glTranslatef(bx, 4.0f, bz);
        glScalef(0.6f, 2.5f, 0.6f); // Elongated for drooping effect
        gluSphere(crown, 1.0f, 12, 12);
        glPopMatrix();
    }
    
    gluDeleteQuadric(crown);
    
    glPopMatrix();
}

// Draw all trees around the property
void scene2_drawTrees()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Set material properties for trees
    GLfloat matSpecular[] = {0.1f, 0.1f, 0.1f, 1.0f};
    GLfloat matShininess = 5.0f;
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);
    
    // Pine trees along the back (wider spacing)
    scene2_drawPineTree(-30.0f, 0.0f, -25.0f, 1.1f);
    scene2_drawPineTree(-20.0f, 0.0f, -28.0f, 0.95f);
    scene2_drawPineTree(-10.0f, 0.0f, -30.0f, 1.0f);
    scene2_drawPineTree(0.0f, 0.0f, -32.0f, 1.05f);
    scene2_drawPineTree(10.0f, 0.0f, -30.0f, 0.9f);
    scene2_drawPineTree(20.0f, 0.0f, -28.0f, 1.15f);
    scene2_drawPineTree(30.0f, 0.0f, -26.0f, 1.0f);
    
    // Pine trees on the left side (increased spacing)
    scene2_drawPineTree(-35.0f, 0.0f, -15.0f, 1.05f);
    scene2_drawPineTree(-38.0f, 0.0f, -5.0f, 0.95f);
    scene2_drawPineTree(-40.0f, 0.0f, 5.0f, 1.1f);
    scene2_drawPineTree(-38.0f, 0.0f, 15.0f, 1.0f);
    scene2_drawPineTree(-35.0f, 0.0f, 25.0f, 0.9f);
    
    // Pine trees on the right side (increased spacing)
    scene2_drawPineTree(35.0f, 0.0f, -15.0f, 1.0f);
    scene2_drawPineTree(38.0f, 0.0f, -5.0f, 1.05f);
    scene2_drawPineTree(40.0f, 0.0f, 5.0f, 0.95f);
    scene2_drawPineTree(38.0f, 0.0f, 15.0f, 1.1f);
    scene2_drawPineTree(35.0f, 0.0f, 25.0f, 1.0f);
    
    // Pine trees in the front (wider spacing)
    scene2_drawPineTree(-25.0f, 0.0f, 30.0f, 1.05f);
    scene2_drawPineTree(-15.0f, 0.0f, 32.0f, 0.9f);
    scene2_drawPineTree(15.0f, 0.0f, 32.0f, 1.0f);
    scene2_drawPineTree(25.0f, 0.0f, 30.0f, 0.95f);
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    glPopAttrib();
}

// Draw mailbox by the garden path
void scene2_drawMailbox()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Position mailbox at the start of the garden path (slightly to the side)
    glPushMatrix();
    glTranslatef(-4.0f, 0.0f, 20.0f); // Left side of path entrance
    
    // --- 1. Wooden Post ---
    glColor3f(0.4f, 0.3f, 0.2f); // Brown wood
    
    GLUquadric* post = gluNewQuadric();
    gluQuadricNormals(post, GLU_SMOOTH);
    
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(post, 0.15f, 0.15f, 2.5f, 12, 1);
    glPopMatrix();
    gluDeleteQuadric(post);
    
    // --- 2. Mailbox Body (rectangular) ---
    glPushMatrix();
    glTranslatef(0.5f, 2.5f, 0.0f); // Position on top of post
    
    float boxWidth = 1.2f;
    float boxHeight = 0.8f;
    float boxDepth = 0.6f;
    
    // Main box body (metal - dark gray/black)
    glColor3f(0.2f, 0.2f, 0.25f);
    
    // Front face
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-boxWidth/2, -boxHeight/2, boxDepth/2);
    glVertex3f(boxWidth/2, -boxHeight/2, boxDepth/2);
    glVertex3f(boxWidth/2, boxHeight/2, boxDepth/2);
    glVertex3f(-boxWidth/2, boxHeight/2, boxDepth/2);
    
    // Back face
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(boxWidth/2, -boxHeight/2, -boxDepth/2);
    glVertex3f(-boxWidth/2, -boxHeight/2, -boxDepth/2);
    glVertex3f(-boxWidth/2, boxHeight/2, -boxDepth/2);
    glVertex3f(boxWidth/2, boxHeight/2, -boxDepth/2);
    
    // Bottom face
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-boxWidth/2, -boxHeight/2, -boxDepth/2);
    glVertex3f(boxWidth/2, -boxHeight/2, -boxDepth/2);
    glVertex3f(boxWidth/2, -boxHeight/2, boxDepth/2);
    glVertex3f(-boxWidth/2, -boxHeight/2, boxDepth/2);
    
    // Left face
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-boxWidth/2, -boxHeight/2, -boxDepth/2);
    glVertex3f(-boxWidth/2, -boxHeight/2, boxDepth/2);
    glVertex3f(-boxWidth/2, boxHeight/2, boxDepth/2);
    glVertex3f(-boxWidth/2, boxHeight/2, -boxDepth/2);
    
    // Right face
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(boxWidth/2, -boxHeight/2, boxDepth/2);
    glVertex3f(boxWidth/2, -boxHeight/2, -boxDepth/2);
    glVertex3f(boxWidth/2, boxHeight/2, -boxDepth/2);
    glVertex3f(boxWidth/2, boxHeight/2, boxDepth/2);
    glEnd();
    
    // --- 3. Curved Top (semi-cylinder using quads) ---
    glColor3f(0.25f, 0.25f, 0.3f);
    
    // Draw curved top as a series of quads forming a half-cylinder
    int segments = 12;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; i++)
    {
        // Angle from 0 to 180 degrees (half circle)
        float angle = (i * 3.14159f) / segments;
        float y = boxHeight/2 + (boxDepth/2) * cosf(angle);
        float z = (boxDepth/2) * sinf(angle);
        
        // Normal for curved surface
        glNormal3f(0.0f, cosf(angle), sinf(angle));
        
        // Two vertices per segment (left and right edges)
        glVertex3f(-boxWidth/2, y, z);
        glVertex3f(boxWidth/2, y, z);
    }
    glEnd();
    
    // End caps (triangular fans)
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-boxWidth/2, boxHeight/2, 0.0f); // Center
    for (int i = 0; i <= segments; i++)
    {
        float angle = (i * 3.14159f) / segments;
        float y = boxHeight/2 + (boxDepth/2) * cosf(angle);
        float z = (boxDepth/2) * sinf(angle);
        glVertex3f(-boxWidth/2, y, z);
    }
    glEnd();
    
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(boxWidth/2, boxHeight/2, 0.0f); // Center
    for (int i = segments; i >= 0; i--)
    {
        float angle = (i * 3.14159f) / segments;
        float y = boxHeight/2 + (boxDepth/2) * cosf(angle);
        float z = (boxDepth/2) * sinf(angle);
        glVertex3f(boxWidth/2, y, z);
    }
    glEnd();
    
    // --- 4. Door (front flap) ---
    glColor3f(0.3f, 0.3f, 0.35f); // Slightly lighter for door
    
    float doorWidth = boxWidth * 0.8f;
    float doorHeight = boxHeight * 0.7f;
    
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-doorWidth/2, -doorHeight/2, boxDepth/2 + 0.02f);
    glVertex3f(doorWidth/2, -doorHeight/2, boxDepth/2 + 0.02f);
    glVertex3f(doorWidth/2, doorHeight/2, boxDepth/2 + 0.02f);
    glVertex3f(-doorWidth/2, doorHeight/2, boxDepth/2 + 0.02f);
    glEnd();
    
    // --- 5. Flag (red flag on side) ---
    glColor3f(0.8f, 0.1f, 0.1f); // Red flag
    
    float flagPoleHeight = 0.6f;
    float flagWidth = 0.3f;
    float flagHeight = 0.2f;
    
    // Flag pole
    glPushMatrix();
    glTranslatef(boxWidth/2 + 0.05f, 0.0f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* flagPole = gluNewQuadric();
    gluCylinder(flagPole, 0.03f, 0.03f, flagPoleHeight, 8, 1);
    gluDeleteQuadric(flagPole);
    glPopMatrix();
    
    // Flag itself
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(boxWidth/2 + 0.05f, flagPoleHeight, 0.0f);
    glVertex3f(boxWidth/2 + 0.05f + flagWidth, flagPoleHeight, 0.0f);
    glVertex3f(boxWidth/2 + 0.05f + flagWidth, flagPoleHeight - flagHeight, 0.0f);
    glVertex3f(boxWidth/2 + 0.05f, flagPoleHeight - flagHeight, 0.0f);
    glEnd();
    
    // --- 6. House Number/Name Plate ---
    glColor3f(0.9f, 0.9f, 0.85f); // Light color for nameplate
    
    float plateWidth = 0.4f;
    float plateHeight = 0.15f;
    
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-plateWidth/2, 0.05f, boxDepth/2 + 0.03f);
    glVertex3f(plateWidth/2, 0.05f, boxDepth/2 + 0.03f);
    glVertex3f(plateWidth/2, 0.05f + plateHeight, boxDepth/2 + 0.03f);
    glVertex3f(-plateWidth/2, 0.05f + plateHeight, boxDepth/2 + 0.03f);
    glEnd();
    
    glPopMatrix(); // End mailbox body matrix
    
    // --- 7. Support Arm (connects post to mailbox) ---
    glColor3f(0.35f, 0.35f, 0.4f); // Metal gray
    
    glBegin(GL_QUADS);
    float armWidth = 0.08f;
    float armLength = 0.6f;
    
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, 2.5f, -armWidth/2);
    glVertex3f(armLength, 2.5f, -armWidth/2);
    glVertex3f(armLength, 2.5f, armWidth/2);
    glVertex3f(0.0f, 2.5f, armWidth/2);
    glEnd();
    
    glPopMatrix(); // End mailbox position matrix
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    glPopAttrib();
}

// --- Cloud Shadow System Implementation for Scene 2 ---

void scene2_initCloudShadows() {
    for (int i = 0; i < S2_NUM_CLOUD_SHADOWS; i++) {
        // Random starting positions spread across the scene
        scene2_cloudShadows[i].x = ((rand() % 100) / 100.0f - 0.5f) * 60.0f; // -30 to +30
        scene2_cloudShadows[i].z = ((rand() % 100) / 100.0f - 0.5f) * 60.0f;
        
        // Varying sizes for depth
        scene2_cloudShadows[i].size = S2_CLOUD_SHADOW_SIZE + ((rand() % 100) / 100.0f) * 3.0f; // 2-5 units
        
        // All moving in roughly the same direction (wind) with slight variation
        scene2_cloudShadows[i].direction = 45.0f + ((rand() % 100) / 100.0f - 0.5f) * 20.0f; // 35-55 degrees
        
        // Varying speeds
        scene2_cloudShadows[i].speed = S2_CLOUD_SHADOW_SPEED + ((rand() % 100) / 100.0f) * 0.4f; // 2.0-2.4
        
        // Varying opacity for realism
        scene2_cloudShadows[i].opacity = 0.3f + ((rand() % 100) / 100.0f) * 0.2f; // 0.3-0.5
    }
}

void scene2_updateCloudShadows(float deltaTime) {
    for (int i = 0; i < S2_NUM_CLOUD_SHADOWS; i++) {
        // Move shadow in its direction
        float dirRadians = scene2_cloudShadows[i].direction * 3.14159f / 180.0f;
        scene2_cloudShadows[i].x += cosf(dirRadians) * scene2_cloudShadows[i].speed * deltaTime;
        scene2_cloudShadows[i].z += sinf(dirRadians) * scene2_cloudShadows[i].speed * deltaTime;
        
        // Wrap around when shadow goes off screen
        if (scene2_cloudShadows[i].x > 40.0f) {
            scene2_cloudShadows[i].x = -40.0f;
        } else if (scene2_cloudShadows[i].x < -40.0f) {
            scene2_cloudShadows[i].x = 40.0f;
        }
        
        if (scene2_cloudShadows[i].z > 40.0f) {
            scene2_cloudShadows[i].z = -40.0f;
        } else if (scene2_cloudShadows[i].z < -40.0f) {
            scene2_cloudShadows[i].z = 40.0f;
        }
    }
}

void scene2_drawCloudShadows() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Enable blending for semi-transparent shadows
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Disable lighting for shadows
    glDisable(GL_LIGHTING);
    
    // Draw slightly above ground to avoid z-fighting
    glDepthMask(GL_FALSE); // Don't write to depth buffer
    
    for (int i = 0; i < S2_NUM_CLOUD_SHADOWS; i++) {
        glPushMatrix();
        glTranslatef(scene2_cloudShadows[i].x, 0.02f, scene2_cloudShadows[i].z);
        
        // Draw cloud-like shadow with overlapping circles
        float baseSize = scene2_cloudShadows[i].size;
        float baseOpacity = scene2_cloudShadows[i].opacity;
        
        // Draw 2-4 overlapping circles to create cloud shape
        int numCircles = 2 + (i % 3); // 2-4 circles per shadow
        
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