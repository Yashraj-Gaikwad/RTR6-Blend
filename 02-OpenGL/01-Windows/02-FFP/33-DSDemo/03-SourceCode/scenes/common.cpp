
#include "common.h"
#include <ctime>

#define STB_IMAGE_IMPLEMENTATION
#include "../external/stb_image.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "../external/stb_truetype.h"

// variable declaraiton
int selectedScene;
float ELLAPSED_TIME;
FILE *gpFile = NULL;

// Shared camera and input state (defaults; scenes may override during initialize)
float cameraX = 0.0f, cameraY = 0.0f, cameraZ = 5.0f;
float lookAtX = 0.0f, lookAtY = 0.0f, lookAtZ = 0.0f;
float yaw = 0.0f, pitch = 0.0f; // degrees
float move_speed = 0.5f;

// Fade effect variables
float fadeAlpha = 1.0f;      // Start fully opaque (black screen)
bool isFadingIn = false;      // Not fading in initially
bool isFadingOut = false;     // Not fading out initially
float fadeSpeed = 0.02f;      // Default fade speed
bool fadeEnabled = true;      // Enable fade effects by default
bool fadeInComplete = false;  // Flag to track if fade in is complete
bool fadeOutComplete = false; // Flag to track if fade out is complete

GLUquadricObj* quadric = NULL;
GLfloat white[4] = {1.0f, 1.0f, 1.0f, 1.0f};

float moonColor[4] = {1.0f, 1.0f, 0.8f, 1.0f};  // actual definition

GLfloat noEmission[] = {0.f, 0.f, 0.f, 1.f};

// Animation parameters for pulsing glow and rotation
static float moonRotationAngle = 0.0f;
static float moonGlowPulsePhase = 0.0f;

GLuint moonTextureID = 0; // global

// Global texture IDs
GLuint g_skybox_texture_front;
GLuint g_skybox_texture_back;
GLuint g_skybox_texture_left;
GLuint g_skybox_texture_right;
GLuint g_skybox_texture_top;
GLuint g_skybox_texture_bottom;

float grassAnimationAngle = 0.0f;

RainDrop rainDrops[MAX_RAINDROPS];

GrassBlade grassField[NUM_GRASS_BLADES];

Flower flowerField[NUM_FLOWERS];

// Call once during initialization
void initGrassField()
{
    srand((unsigned int)time(NULL));
    float areaSize = 80.0f; // +/-5 units in x and z
    
    for (int i = 0; i < NUM_GRASS_BLADES; i++)
    {
        grassField[i].x = ((float)rand() / RAND_MAX) * areaSize - areaSize/2.0f;
        grassField[i].z = ((float)rand() / RAND_MAX) * areaSize - areaSize/2.0f;
        grassField[i].swayOffset = ((float)rand() / RAND_MAX) * 3.1415926f * 2.0f; // 0 to 2pi
    }
}

void initFlowerField()
{
    srand((unsigned int)time(NULL));
    float areaSize = 80.0f;
    for (int i = 0; i < NUM_FLOWERS; i++)
    {
        flowerField[i].x = ((float)rand() / RAND_MAX) * areaSize - areaSize / 2.0f;
        flowerField[i].z = ((float)rand() / RAND_MAX) * areaSize - areaSize / 2.0f;
        flowerField[i].swayOffset = ((float)rand() / RAND_MAX) * 6.28319f;
    }
}

// Draw a single grass blade
void drawGrassBlade()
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

// Draw grass blades with animation sway
// Draw grass with turbulence animation    
void drawGrassField()
{
    glEnable(GL_COLOR_MATERIAL);
    
    for (int i = 0; i < NUM_GRASS_BLADES; i++)
    {
        glPushMatrix();

        glTranslatef(grassField[i].x, 0.0f, grassField[i].z);

        // Add turbulence by phase shifting the sway sine wave by swayOffset
        float sway = 20.0f * sin(grassAnimationAngle + grassField[i].swayOffset);
        glRotatef(sway, 0.0f, 0.0f, 1.0f);

        drawGrassBlade();

        glPopMatrix();
    }

    glDisable(GL_COLOR_MATERIAL);
}

void setupFog()
{
    GLfloat fogColor[4] = {0.05f, 0.05f, 0.05f, 1.0f};
    glEnable(GL_FOG);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 10.0f);
    glFogf(GL_FOG_END, 150.0f);
    glHint(GL_FOG_HINT, GL_NICEST);
}

void drawGround() {
    glEnable(GL_COLOR_MATERIAL);
    glColor3f(0.1f, 0.5f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-40, 0, -40);
    glVertex3f(40, 0, -40);
    glVertex3f(40, 0, 40);
    glVertex3f(-40, 0, 40);
    glEnd();
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
}

void drawFlowerField()
{
    glEnable(GL_COLOR_MATERIAL);

    for (int i = 0; i < NUM_FLOWERS; i++)
    {
        glPushMatrix();
        glTranslatef(flowerField[i].x, 0.5f, flowerField[i].z);
        float sway = 20.0f * sin(grassAnimationAngle + flowerField[i].swayOffset);
        glRotatef(sway, 0.0f, 0.0f, 1.0f);
        drawFlower();
        glPopMatrix();
    }

    glDisable(GL_COLOR_MATERIAL);
}

void drawFlower()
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

void drawRain() {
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

void updateRain(float deltaTime) {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        rainDrops[i].x += rainDrops[i].vx * deltaTime;
        rainDrops[i].z += rainDrops[i].vz * deltaTime;
        rainDrops[i].y -= rainDrops[i].speed * deltaTime;

        if (rainDrops[i].y <= 0) {
            rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;
            rainDrops[i].y = 40.0f + ((float)rand() / RAND_MAX) * 20.0f;
            rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;
            rainDrops[i].speed = 10.0f + ((float)rand() / RAND_MAX) * 10.0f;
            rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
            rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
        }
    }
}

void initRain() {
    for (int i = 0; i < MAX_RAINDROPS; i++) {
        rainDrops[i].x = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;   // -100 to +100
        rainDrops[i].y = 40.0f + ((float)rand() / RAND_MAX) * 20.0f;      // 40 to 60
        rainDrops[i].z = (((float)rand() / RAND_MAX) - 0.5f) * 200.0f;   // -100 to +100
        rainDrops[i].speed = 10.0f + ((float)rand() / RAND_MAX) * 10.0f; // 10 to 20
        rainDrops[i].vx = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;    // small horizontal drift
        rainDrops[i].vz = (((float)rand() / RAND_MAX) - 0.5f) * 0.5f;
    }
}

void drawSkybox(float size, float camX, float camY, float camZ) {
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glDisable(GL_COLOR_MATERIAL);
    glEnable(GL_TEXTURE_2D);

    glDepthMask(GL_FALSE);  // Disable depth writes
    glEnable(GL_DEPTH_TEST);

    glPushMatrix();
    glTranslatef(camX, camY, camZ);

    // Front face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_front);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size, -size, -size);
        glTexCoord2f(1, 0); glVertex3f( size, -size, -size);
        glTexCoord2f(1, 1); glVertex3f( size,  size, -size);
        glTexCoord2f(0, 1); glVertex3f(-size,  size, -size);
    glEnd();

    // Back face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_back);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f( size, -size,  size);
        glTexCoord2f(1, 0); glVertex3f(-size, -size,  size);
        glTexCoord2f(1, 1); glVertex3f(-size,  size,  size);
        glTexCoord2f(0, 1); glVertex3f( size,  size,  size);
    glEnd();

    // Left face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_left);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size, -size,  size);
        glTexCoord2f(1, 0); glVertex3f(-size, -size, -size);
        glTexCoord2f(1, 1); glVertex3f(-size,  size, -size);
        glTexCoord2f(0, 1); glVertex3f(-size,  size,  size);
    glEnd();

    // Right face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_right);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f( size, -size, -size);
        glTexCoord2f(1, 0); glVertex3f( size, -size,  size);
        glTexCoord2f(1, 1); glVertex3f( size,  size,  size);
        glTexCoord2f(0, 1); glVertex3f( size,  size, -size);
    glEnd();

    // Top face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_top);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size,  size, -size);
        glTexCoord2f(1, 0); glVertex3f( size,  size, -size);
        glTexCoord2f(1, 1); glVertex3f( size,  size,  size);
        glTexCoord2f(0, 1); glVertex3f(-size,  size,  size);
    glEnd();

    // Bottom face
    glBindTexture(GL_TEXTURE_2D, g_skybox_texture_bottom);
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex3f(-size, -size,  size);
        glTexCoord2f(1, 0); glVertex3f( size, -size,  size);
        glTexCoord2f(1, 1); glVertex3f( size, -size, -size);
        glTexCoord2f(0, 1); glVertex3f(-size, -size, -size);
    glEnd();

    glPopMatrix();

    glDepthMask(GL_TRUE);  // Re-enable depth writes
    glPopAttrib();
}

// Call this every frame before drawing moon to update animation state
void updateMoonAnimation(float deltaTime)
{
    // Rotate the moon slowly around Y-axis
    moonRotationAngle += 10.0f * deltaTime;  // degrees per second
    if (moonRotationAngle > 360.0f)
        moonRotationAngle -= 360.0f;

    // Advance glow pulsation phase
    moonGlowPulsePhase += 3.0f * deltaTime;  // frequency of pulse
    if (moonGlowPulsePhase > 2.0f * 3.14159f)
        moonGlowPulsePhase -= 2.0f * 3.14159f;
}

void loadMoonTexture() {
    loadPNGTexture("assests\\textures\\moon.png", &moonTextureID);
}

// Initialize fade effect system
void initFadeEffect(void) {
    fadeAlpha = 1.0f;      // Start fully opaque (black screen)
    isFadingIn = false;
    isFadingOut = false;
    fadeInComplete = false;
    fadeOutComplete = false;
    fadeSpeed = 0.02f;
    fadeEnabled = true;
}

// Start a fade in effect (from black to scene)
void startFadeIn(float speed) {
    if (!fadeEnabled || fadeInComplete) return;
    
    fadeAlpha = 1.0f;      // Start fully opaque (black)
    isFadingIn = true;
    isFadingOut = false;
    fadeInComplete = false;
    fadeOutComplete = false;
    fadeSpeed = speed;
}

// Start a fade out effect (from scene to black)
void startFadeOut(float speed) {
    if (!fadeEnabled || fadeOutComplete) return;
    
    fadeAlpha = 0.0f;      // Start fully transparent
    isFadingIn = false;
    isFadingOut = true;
    fadeOutComplete = false;
    fadeSpeed = speed;
}

// Update fade effect (call in update functions)
void updateFadeEffect(void) {
    if (!fadeEnabled) return;
    
    if (isFadingIn) {
        // Decrease alpha to fade in (black to scene)
        fadeAlpha -= fadeSpeed;
        if (fadeAlpha <= 0.0f) {
            fadeAlpha = 0.0f;
            isFadingIn = false;
            fadeInComplete = true; // Mark fade in as complete
        }
    }
    else if (isFadingOut) {
        // Increase alpha to fade out (scene to black)
        fadeAlpha += fadeSpeed;
        if (fadeAlpha >= 1.0f) {
            fadeAlpha = 1.0f;
            isFadingOut = false;
            fadeOutComplete = true; // Mark fade out as complete
        }
    }
}

// Render fade effect overlay (call at end of display functions)
void renderFadeEffect(void) {
    if (!fadeEnabled || (fadeAlpha <= 0.0f)) return;
    
    // Save current OpenGL state
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    
    // Disable depth testing and lighting for 2D overlay
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    
    // Enable blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Switch to orthographic projection for 2D overlay
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Draw black quad with current fade alpha
    glColor4f(0.0f, 0.0f, 0.0f, fadeAlpha);
    glBegin(GL_QUADS);
        glVertex2f(0.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glVertex2f(1.0f, 1.0f);
        glVertex2f(0.0f, 1.0f);
    glEnd();
    
    // Restore matrices
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    // Restore OpenGL state
    glPopAttrib();
}

// Check if fade is complete
bool isFadeComplete(void) {
    return !isFadingIn && !isFadingOut;
}

void drawMoon()
{
    glPushMatrix();

    // Position moon near the house
    glTranslatef(0.7f, 1.6f, 0.3f);
    glRotatef(moonRotationAngle, 0.0f, 1.0f, 0.0f);

    // Pulsing emission intensity
    float pulse = 0.125f * sinf(moonGlowPulsePhase) + 0.875f;
    GLfloat emissionColor[] = {
        moonColor[0] * pulse,
        moonColor[1] * pulse,
        moonColor[2] * pulse,
        moonColor[3]
    };

    // Apply material properties
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissionColor);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, moonColor);

    // --- Bind moon texture ---
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, moonTextureID);

    // ↑ INCREASE moon size — was 0.25f
    gluSphere(quadric, 0.35f, 40, 40); 

    glDisable(GL_TEXTURE_2D);

    // --- Halo ---
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);
    glPushMatrix();
        // ↓ DECREASE halo size — was 0.32f
        float haloRadius = 0.30f;
        glColor4f(moonColor[0], moonColor[1], moonColor[2], 0.15f);
        gluSphere(quadric, haloRadius, 40, 40);
    glPopMatrix();
    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);

    // Reset emission
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);

    glPopMatrix();
}

// Function to draw a unit cube with normals and texture coordinates
void drawCube() {
    glBegin(GL_QUADS);
        // Face 1: Front face (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, 0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f, 0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f, 0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, 0.5f);

        // Face 2: Back face (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f,  0.5f, -0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f,  0.5f, -0.5f);

        // Face 3: Top face (+Y)
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 0.5f, -0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.5f,  0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 0.5f,  0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 0.5f, -0.5f);

        // Face 4: Bottom face (-Y)
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f, -0.5f, -0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, -0.5f,  0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f,  0.5f);

        // Face 5: Right face (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(0.5f, -0.5f, -0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(0.5f,  0.5f, -0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(0.5f,  0.5f,  0.5f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(0.5f, -0.5f,  0.5f);

        // Face 6: Left face (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f,  0.5f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f,  0.5f,  0.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, -0.5f);
    glEnd();
}


// for texture
BOOL loadGLTexture(GLuint *texture, TCHAR imageResourceID[])
{
    // variable declarations
    HBITMAP hBitmap = NULL;
    BITMAP bmp;
    BOOL bResult = FALSE;

    // code
    // load the bitmap as image
    hBitmap = (HBITMAP)LoadImage(GetModuleHandle(NULL), imageResourceID, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
    if (hBitmap)
    {
        bResult = TRUE;
        // get bitmap structure from the loaded bitmap image
        GetObject(hBitmap, sizeof(BITMAP), &bmp);

        // generate openGL texture object
        glGenTextures(1, texture); // genrate textures // 1st parameter - how many textures you want to genrate , 2nd parameter- where to store texture // rikama texture object tayar jhala

        // bind to the newly created empty structure object
        glBindTexture(GL_TEXTURE_2D, *texture); // 1st parameter - kutha bind karu, 2nd parameter - konala bind karu

        // unpack the image in memory for faster loading
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4); // memory madhe image pixel vise unpack karaycha and tyala align kartana 4 bits(4 rows)madhe per pixel karaycha(4 bit- R G B alpha)

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // Mag - scene emadhe object jevha magnifide asel tevha, GL_LINEAR - HIgh quality jevha magnifide asel

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); // Min - jevha object chota asel or dur jail (minification)

        gluBuild2DMipmaps(GL_TEXTURE_2D, 3, bmp.bmWidth, bmp.bmHeight, GL_BGR_EXT, GL_UNSIGNED_BYTE, (const void *)bmp.bmBits); // GL_BGR_EXT->aapan jya image cha data denar aahot tya image cha format cha parameter aahe ha //BGR-> Blue green red extended(Image cha data ulta read kar)  // last parameter is dtaa of image

        glBindTexture(GL_TEXTURE_2D, 0); // 0 MEANS UNBIND KARNA

        DeleteObject(hBitmap);
        hBitmap = NULL;
    }

    return bResult;
}

BOOL loadGLPngTexture(GLuint *texture, const char *imagePath)
{
    // variable declarations
    BOOL bResult = FALSE;
    int width, height, component;
    unsigned char *data = stbi_load(imagePath, &width, &height, &component, 0);
    if(!data)
    {
        fprintf(gpFile, "load png failed for %s\n", imagePath);
        stbi_image_free(data);
    }
    else{
    // generate openGL texture object
    glGenTextures(1, texture); // genrate textures // 1st parameter - how many textures you want to genrate , 2nd parameter- where to store texture // rikama texture object tayar jhala

    // bind to the newly created empty structure object
    glBindTexture(GL_TEXTURE_2D, *texture); // 1st parameter - kutha bind karu, 2nd parameter - konala bind karu

    // unpack the image in memory for faster loading
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4); // memory madhe image pixel vise unpack karaycha and tyala align kartana 4 bits(4 rows)madhe per pixel karaycha(4 bit- R G B alpha)

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // Mag - scene emadhe object jevha magnifide asel tevha, GL_LINEAR - HIgh quality jevha magnifide asel

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); // Min - jevha object chota asel or dur jail (minification)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    if(component == 3)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    }
    else if(component == 4)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    }

    glBindTexture(GL_TEXTURE_2D, 0); // 0 MEANS UNBIND KARNA
    stbi_image_free(data);
    return TRUE;
    }

    return FALSE;
}

// Convenience alias used by some scenes (path first)
BOOL loadPNGTexture(const char* filename, GLuint* out_textureID)
{
    int width, height, channels;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* image = stbi_load(filename, &width, &height, &channels, 4); // force RGBA
    if (!image) {
        MessageBox(NULL, TEXT("Failed to load image"), TEXT("Error"), MB_OK);
        return FALSE;
    }

    glGenTextures(1, out_textureID);
    glBindTexture(GL_TEXTURE_2D, *out_textureID);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // robust against irregular row sizes

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, image);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(image);

    return TRUE;
}
