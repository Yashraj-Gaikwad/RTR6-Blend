/*
    Room Sleep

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
#include <time.h>

#include <GL/gl.h>
#include <GL/glu.h>

// Scene-specific lighting properties - Spotlight setup
GLfloat scene8_light_position[] = {0.0f, 60.0f, 0.0f, 1.0f};    // Spotlight position above center of ocean
GLfloat scene8_light_direction[] = {0.0f, -1.0f, 0.0f};         // Pointing straight down
GLfloat scene8_light_ambient[]  = {0.5f, 0.5f, 0.5f, 1.0f};  // Very dim ambient light
GLfloat scene8_light_diffuse[]  = {0.5f, 0.5f, 0.5f, 1.0f};    // Bright bluish diffuse light
GLfloat scene8_light_specular[] = {0.5f, 0.5f, 0.5f, 1.0f};    // Bright white specular highlights
GLfloat scene8_spotlight_cutoff = 10.0f;                        // Spotlight cone angle (degrees)
GLfloat scene8_spotlight_exponent = 10.0f;                      // Spotlight concentration

// Scene-specific camera settings
float scene8_cameraX = 0.0f;
float scene8_cameraY = 3.0f;
float scene8_cameraZ = 10.0f;
float scene8_lookAtX = 0.0f;
float scene8_lookAtY = 1.5f;
float scene8_lookAtZ = 0.0f;
float scene8_yaw = 0.0f;
float scene8_pitch = 0.0f;

// External ceiling fan animation variables from scene 3
extern float scene3_fanRotation;
extern float scene3_fanSpeed;

// Globals (assumed to be declared and initialized elsewhere)
extern GLUquadricObj* quadric;

struct Vec3 {
    float x, y, z;
    Vec3(float x=0, float y=0, float z=	0): x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3& v) const { return Vec3(x+v.x, y+v.y, z+v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x-v.x, y-v.y, z-v.z); }
    Vec3 operator*(float s) const { return Vec3(x*s, y*s, z*s); }
    Vec3& operator+=(const Vec3& v) { x+=v.x; y+=v.y; z+=v.z; return *this; }
	Vec3& operator-=(const Vec3& v) {
        x -= v.x; y -= v.y; z -= v.z;
        return *this;
    }
};

struct Particle {
    Vec3 pos, prevPos, acceleration;
    bool fixed;
    Particle(float x, float y, float z): pos(x,y,z), prevPos(x,y,z), acceleration(0,0,0), fixed(false) {}
    void addForce(const Vec3& f) { if(!fixed) acceleration += f; }
    void timeStep(float dt) {
        if (fixed) return;
        Vec3 temp = pos;
        pos += (pos - prevPos) + acceleration * (dt*dt);
        prevPos = temp;
        acceleration = Vec3(0,0,0);
    }
};

extern const int A = 20, B = 20;
extern Particle* cloth[A][B];

// Texture IDs (placeholders)
extern GLuint backWallTextureID;
GLuint windowNoMoonTextureID;
extern GLuint clothTextureID;
extern GLuint rightWallTextureID;
extern GLuint leftWallTextureID;
extern GLuint ceilingTextureID;
extern GLuint floorTextureID;
extern GLuint bedTextureID;
extern GLuint rugTextureID;
extern GLuint motherTextureID;
GLuint aaiTextureID;
GLuint sleepBoyTextureID;

extern void initCloth();
extern void satisfyConstraint(Particle* p1, Particle* p2, float restLen);
extern void simulate(float dt);
extern void renderText(float x, float y, const char* text);
extern void drawKidsDigitalClockUpdated();
extern void drawDesk();
extern void drawTeddyBear();
extern void drawWindow(float x, float y, float z, float width, float height, GLuint windowNoMoonTextureID);
extern void drawRoom();
extern void drawBed();
extern void drawKidsCupboard();
extern void drawClothWaving(float x, float y, float z, float width, float height, float t, GLuint clothTextureID);
extern void drawKidsCeilingFan();
extern void drawToyCar();
extern void drawSteelBar(float x, float y, float z,
    float length, float radius,
    int slices, int stacks);


int initialize_scene_8(void)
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
    
    // Material colors (examples)
    GLfloat brown[]   = {0.6f, 0.4f, 0.2f, 1.0f};
    GLfloat blue[]    = {0.1f, 0.1f, 0.7f, 1.0f};
    GLfloat red[]     = {0.7f, 0.1f, 0.1f, 1.0f};
    GLfloat green[]   = {0.1f, 0.7f, 0.1f, 1.0f};
    //GLfloat white[]   = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat yellow[]  = {0.9f, 0.9f, 0.0f, 1.0f};
    GLfloat grey[]    = {0.5f, 0.5f, 0.5f, 1.0f};
    GLfloat shiny[]   = {100.0f}; // High shininess for specular highlights
    GLfloat dull[]    = {10.0f};  // Low shininess for matte surfaces

    // Setup lighting for this scene
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);  // Main light for this scene
    
    // Enable color material for proper material properties
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    glEnable(GL_NORMALIZE); // Ensures normals are unit length after scaling
    
    // Material properties (optional, but recommended)
    GLfloat mat_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat mat_shininess[] = {50.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);
    
    quadric = gluNewQuadric(); // Create the quadric object
    gluQuadricNormals(quadric, GLU_SMOOTH); // Smooth normals for spheres/cylinders
    gluQuadricDrawStyle(quadric, GLU_FILL);
	
    // Load textures with error handling
    // Make sure to have these image files in your project directory
    if (!loadPNGTexture("assests\\textures\\wallpaper.png", &backWallTextureID)) {
        fprintf(gpFile, "Failed to load wallpaper texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\windowTextureNoMoon.png", &windowNoMoonTextureID)) {
        fprintf(gpFile, "Failed to load window texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\clothTexture.png", &clothTextureID)) {
        fprintf(gpFile, "Failed to load cloth texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\rightWallTexture.png", &rightWallTextureID)) {
        fprintf(gpFile, "Failed to load right wall texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\leftWallTexture.png", &leftWallTextureID)) {
        fprintf(gpFile, "Failed to load left wall texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\ceilingTexture.png", &ceilingTextureID)) {
        fprintf(gpFile, "Failed to load ceiling texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\floor.png", &floorTextureID)) {
        fprintf(gpFile, "Failed to load floor texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\bed.png", &bedTextureID)) {
        fprintf(gpFile, "Failed to load bed texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\rug.png", &rugTextureID)) {
        fprintf(gpFile, "Failed to load rug texture\n");
    }
    
    if (!loadPNGTexture("assests\\textures\\SonSleep.png", &sleepBoyTextureID)) {
        fprintf(gpFile, "Failed to load boy texture\n");
    }

    initCloth();

    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Set scene-specific camera settings
    cameraX = scene8_cameraX;
    cameraY = scene8_cameraY;
    cameraZ = scene8_cameraZ;
    lookAtX = scene8_lookAtX;
    lookAtY = scene8_lookAtY;
    lookAtZ = scene8_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect

    return (0);
} 

void display_scene_8(void)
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
    cameraX = scene8_cameraX;
    cameraY = scene8_cameraY;
    cameraZ = scene8_cameraZ;
    lookAtX = scene8_lookAtX;
    lookAtY = scene8_lookAtY;
    lookAtZ = scene8_lookAtZ;
    
    // Camera setup
    gluLookAt(cameraX, cameraY, cameraZ,
        lookAtX, lookAtY, lookAtZ,
        0.0f, 1.0f, 0.0f);
        
    // After rendering, restore global camera settings
    // (This will be done at the end of the function)

    // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene8_light_position);
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, scene8_light_direction);
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, scene8_spotlight_cutoff);
    glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, scene8_spotlight_exponent);
    
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene8_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene8_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene8_light_specular);

    // Set attenuation for distance falloff
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.1f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.01f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0001f);

    // Render the room elements
    glEnable(GL_TEXTURE_2D); // Enable texturing globally for room
    glEnable(GL_LIGHTING); 
    //glEnable(GL_COLOR_MATERIAL);
    drawRoom();
    //glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_TEXTURE_2D);

    drawBed();
    drawTeddyBear();
    // Call other drawing functions for wardrobe, table, toys etc.
    // Example: drawWardrobe(); drawTable(); drawChair(); drawToyCar();

    drawDesk();
    
    drawKidsCupboard();

    drawToyCar();

    drawKidsCeilingFan();

    //drawKidsDigitalClockUpdated();

    drawWindow(0.0f, 2.5f, 0.0f, 3.0f, 1.5f, windowNoMoonTextureID);
    
    // Bar
    drawSteelBar(0.0f, 3.88f, 1.0f, 2.7f, 0.05f, 24, 4);

    float currentTimeSeconds = (float)clock() / (float)CLOCKS_PER_SEC;
    float speedFactor = 2.0f;

    // Cloth waving below the bar
    //drawClothWaving(0.0f, 3.88f, 1.0f, 1.5f, 1.5f, speedFactor * currentTimeSeconds, clothTextureID);

    glPushMatrix();

        // Translate cloth position
        glTranslatef(0.1f, 3.6f, 1.0f);

        // Rotate cloth around axis (angle in degrees)
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);

        glScalef(1.5, 0.3, 0.6);

        // Enable texturing before drawing cloth
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, clothTextureID);

        for(int i = 0; i < A - 1; ++i) {
            for(int j = 0; j < B - 1; ++j) {
                // Add null checks for all four corners of the quad
                if (!cloth[i][j] || !cloth[i+1][j] || !cloth[i][j+1] || !cloth[i+1][j+1]) {
                    // Skip this quad if any corner is null
                    continue;
                }
                
                glBegin(GL_QUADS);

                // Map texture coordinates from 0 to 1 across the cloth dimensions
                float s0 = (float)i / (A - 1);
                float s1 = (float)(i + 1) / (A - 1);
                float t0 = (float)j / (B - 1);
                float t1 = (float)(j + 1) / (B - 1);

                // Bottom-left vertex
                glTexCoord2f(s0, t0);
                glVertex3f(cloth[i][j]->pos.x, cloth[i][j]->pos.y, cloth[i][j]->pos.z);

                // Bottom-right vertex
                glTexCoord2f(s1, t0);
                glVertex3f(cloth[i + 1][j]->pos.x, cloth[i + 1][j]->pos.y, cloth[i + 1][j]->pos.z);

                // Top-right vertex
                glTexCoord2f(s1, t1);
                glVertex3f(cloth[i + 1][j + 1]->pos.x, cloth[i + 1][j + 1]->pos.y, cloth[i + 1][j + 1]->pos.z);

                // Top-left vertex
                glTexCoord2f(s0, t1);
                glVertex3f(cloth[i][j + 1]->pos.x, cloth[i][j + 1]->pos.y, cloth[i][j + 1]->pos.z);

                glEnd();
            }
        }

        glDisable(GL_TEXTURE_2D);

    glPopMatrix();
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, motherTextureID); // your texture ID
    
    // Define quad size, centered at origin (adjust size as needed)
    float halfWidth = 1.0f;
    float halfHeight = 1.0f;

    /*
    glPushMatrix();

    // Translate the quad to roughly the center of the floor at y = 0 (floor height)
    glTranslatef(0.0f, 1.0f, 4.0f);  // slightly above floor to avoid z-fighting
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(0.7, 0.7, 0.7);

    glBegin(GL_QUADS);

    glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing up

    glTexCoord2f(0.0f, 0.0f); glVertex3f(-halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( halfWidth, 0.0f,  halfHeight);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-halfWidth, 0.0f,  halfHeight);

    glEnd();

    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    */

 
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, sleepBoyTextureID); // your texture ID

    glPushMatrix();

    // Translate the quad to roughly the center of the floor at y = 0 (floor height)
    glTranslatef(0.0f, 1.5f, 4.0f);  // slightly above floor to avoid z-fighting
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(2.0, 2.0, 2.0);

    glBegin(GL_QUADS);

    glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing up

    glTexCoord2f(0.0f, 0.0f); glVertex3f(-halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( halfWidth, 0.0f,  halfHeight);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-halfWidth, 0.0f,  halfHeight);

    glEnd();

    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    

    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    
    // Render fade effect overlay
    renderFadeEffect();

    glPopAttrib();

}

void update_scene_8(void)
{
    // Update fade effect
    updateFadeEffect();
    
    simulate(0.01f);
    
    // Update ceiling fan rotation
    scene3_fanRotation += scene3_fanSpeed * 0.016f; // Assuming ~60 FPS (16ms per frame)
    if (scene3_fanRotation >= 360.0f) {
        scene3_fanRotation -= 360.0f;
    }

    // Fade out removed - only fade in at scene start
}

void uninitialize_scene_8(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Free cloth memory to prevent memory leaks
    for(int i=0; i<A; ++i) {
        for(int j=0; j<B; ++j) {
            if(cloth[i][j]) {
                delete cloth[i][j];
                cloth[i][j] = NULL;
            }
        }
    }
    
    if (quadric)
    {
        gluDeleteQuadric(quadric);
        quadric = NULL;
    }

    // Delete all textures
    if (floorTextureID)
    {
        glDeleteTextures(1, &floorTextureID);
        floorTextureID = 0;
    }
    if (bedTextureID)
    {
        glDeleteTextures(1, &bedTextureID);
        bedTextureID = 0;
    }
    if (rugTextureID)
    {
        glDeleteTextures(1, &rugTextureID);
        rugTextureID = 0;
    }
    if (backWallTextureID)
    {
        glDeleteTextures(1, &backWallTextureID);
        backWallTextureID = 0;
    }
    if (windowNoMoonTextureID)
    {
        glDeleteTextures(1, &windowNoMoonTextureID);
        windowNoMoonTextureID = 0;
    }
    if (clothTextureID)
    {
        glDeleteTextures(1, &clothTextureID);
        clothTextureID = 0;
    }
    if (rightWallTextureID)
    {
        glDeleteTextures(1, &rightWallTextureID);
        rightWallTextureID = 0;
    }
    if (leftWallTextureID)
    {
        glDeleteTextures(1, &leftWallTextureID);
        leftWallTextureID = 0;
    }
    if (ceilingTextureID)
    {
        glDeleteTextures(1, &ceilingTextureID);
        ceilingTextureID = 0;
    }

    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}