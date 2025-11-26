// Room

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

#define FONT_BITMAP_SIZE 512
unsigned char fontBitmap[FONT_BITMAP_SIZE * FONT_BITMAP_SIZE];

#define NUM_CLOTH_VERTS 20

// Font data for Windows CreateFont
GLuint scene3FontBase = 0;

// Convert degrees to radians helper
#define DEG2RAD(x) ((x) * (3.14159265f / 180.0f))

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

// Scene-specific lighting properties - Spotlight setup
GLfloat scene3_light_position[] = {0.0f, 60.0f, 0.0f, 1.0f};    // Spotlight position above center of ocean
GLfloat scene3_light_direction[] = {0.0f, -1.0f, 0.0f};         // Pointing straight down
GLfloat scene3_light_ambient[]  = {0.5f, 0.5f, 0.5f, 1.0f};  // Very dim ambient light
GLfloat scene3_light_diffuse[]  = {0.5f, 0.5f, 0.5f, 1.0f};    // Bright bluish diffuse light
GLfloat scene3_light_specular[] = {0.5f, 0.5f, 0.5f, 1.0f};    // Bright white specular highlights
GLfloat scene3_spotlight_cutoff = 10.0f;                        // Spotlight cone angle (degrees)
GLfloat scene3_spotlight_exponent = 10.0f;                      // Spotlight concentration

// Scene-specific camera settings
float scene3_cameraX = 0.0f;
float scene3_cameraY = 2.5f;
float scene3_cameraZ = 10.0f;
float scene3_lookAtX = 0.0f;
float scene3_lookAtY = 0.5f;
float scene3_lookAtZ = 0.0f;
float scene3_yaw = 0.0f;
float scene3_pitch = 0.0f;

// Ceiling fan animation
float scene3_fanRotation = 0.0f;
float scene3_fanSpeed = 10.0f; // degrees per second (reduced for more realistic speed)

extern GLUquadricObj *quadric; // Declare a global quadric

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

const int N = 20, M = 20;
Particle* cloth[N][M];

void initCloth();
void satisfyConstraint(Particle* p1, Particle* p2, float restLen);
void simulate(float dt);
void renderText(float x, float y, const char* text);
void drawKidsDigitalClockUpdated();
void drawDesk();
void drawTeddyBear();
void drawWindow(float x, float y, float z, float width, float height, GLuint windowTextureID);
void drawRoom();
void drawBed();
void drawKidsCupboard();
void drawClothWaving(float x, float y, float z, float width, float height, float t, GLuint clothTextureID);
void drawKidsCeilingFan();
void drawToyCar();
void drawSteelBar(float x, float y, float z,
float length, float radius,
int slices, int stacks);
void drawToyBox();
void drawScatteredToys();
void drawMotherFeedingChild();


// Texture IDs (placeholders)
GLuint backWallTextureID;
GLuint windowTextureID;
GLuint clothTextureID;
GLuint rightWallTextureID;
GLuint leftWallTextureID;
GLuint ceilingTextureID;
GLuint floorTextureID;
GLuint bedTextureID;
GLuint rugTextureID;
GLuint motherTextureID;
GLuint fatherTextureID;
// ... more texture IDs for other objects

void updateLookAtFromYawPitch();

void updateLookAtFromYawPitch()
{
    float radYaw = DEG2RAD(yaw);
    float radPitch = DEG2RAD(pitch);

    // Calculate forward vector components
    float forwardX = sinf(radYaw) * cosf(radPitch);
    float forwardY = sinf(radPitch);
    float forwardZ = -cosf(radYaw) * cosf(radPitch);

    lookAtX = cameraX + forwardX;
    lookAtY = cameraY + forwardY;
    lookAtZ = cameraZ + forwardZ;
}

int initialize_scene_3(void)
{
    void initFont(const char* fontFilePath);

    // Reset all OpenGL state that might be affected by other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    glDisable(GL_LIGHT4);
    glDisable(GL_LIGHT5);
    glDisable(GL_LIGHT6);
    glDisable(GL_LIGHT7);
    
    // Enable Texturing
	glEnable(GL_TEXTURE_2D);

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
    
    if (!loadPNGTexture("assests\\textures\\windowTexture.png", &windowTextureID)) {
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

    if (!loadPNGTexture("assests\\textures\\SonEat.png", &motherTextureID)) {
        fprintf(gpFile, "Failed to load mother texture\n");
    }

    
    // Add other textures as needed
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect
    
    //initFont("assests\\textures\\arial.ttf");
    initCloth();

    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_yaw = yaw;
    float original_pitch = pitch;
    
    // Set scene-specific camera settings
    cameraX = scene3_cameraX;
    cameraY = scene3_cameraY;
    cameraZ = scene3_cameraZ;
    yaw = scene3_yaw;       // facing towards -Z
    pitch = scene3_pitch;   // level with horizon
    
    updateLookAtFromYawPitch();
    
    // Save current camera settings for this scene
    scene3_lookAtX = lookAtX;
    scene3_lookAtY = lookAtY;
    scene3_lookAtZ = lookAtZ;
    
    return (0);
}

void display_scene_3(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    //glEnable(GL_LIGHTING);
    //glEnable(GL_COLOR_MATERIAL);
    //glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    // Use scene-specific camera settings
    // Store current global camera settings
    float temp_cameraX = cameraX;
    float temp_cameraY = cameraY;
    float temp_cameraZ = cameraZ;
    float temp_lookAtX = lookAtX;
    float temp_lookAtY = lookAtY;
    float temp_lookAtZ = lookAtZ;
    
    // Set scene-specific camera for rendering
    cameraX = scene3_cameraX;
    cameraY = scene3_cameraY;
    cameraZ = scene3_cameraZ;
    lookAtX = scene3_lookAtX;
    lookAtY = scene3_lookAtY;
    lookAtZ = scene3_lookAtZ;
    
    // Camera setup
    gluLookAt(cameraX, cameraY, cameraZ,
        lookAtX, lookAtY, lookAtZ,
        0.0f, 1.0f, 0.0f);
        
    // After rendering, restore global camera settings
    // (This will be done at the end of the function)

        // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene3_light_position);
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, scene3_light_direction);
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, scene3_spotlight_cutoff);
    glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, scene3_spotlight_exponent);
    
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene3_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene3_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene3_light_specular);

    // Set attenuation for distance falloff
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.1f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.01f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0001f);
    
    glEnable(GL_LIGHTING);
    
    // Render the room elements
    glEnable(GL_TEXTURE_2D); // Enable texturing globally for room
    //glEnable(GL_COLOR_MATERIAL);
    drawRoom();
    //glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_TEXTURE_2D);
    
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    drawBed();  
    drawTeddyBear();
    // Call other drawing functions for wardrobe, table, toys etc.
    // Example: drawWardrobe(); drawTable(); drawChair(); drawToyCar();

    drawDesk();
    
    drawKidsCupboard();

    drawToyCar();

    drawKidsCeilingFan();
    
    // Draw mother feeding child scene
    //drawMotherFeedingChild();
    
    // Draw toy box and scattered toys
    //drawToyBox();
    //drawScatteredToys();

    //drawKidsDigitalClockUpdated();

    drawWindow(0.0f, 2.5f, 0.0f, 3.0f, 1.5f, windowTextureID);
    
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

        glScalef(0.5, 0.3, 0.6);

        // Enable texturing before drawing cloth
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, clothTextureID);

        for(int i = 0; i < N - 1; ++i) {
            for(int j = 0; j < M - 1; ++j) {
                // Add null checks for all four corners of the quad
                if (!cloth[i][j] || !cloth[i+1][j] || !cloth[i][j+1] || !cloth[i+1][j+1]) {
                    // Skip this quad if any corner is null
                    continue;
                }
                
                glBegin(GL_QUADS);

                // Map texture coordinates from 0 to 1 across the cloth dimensions
                float s0 = (float)i / (N - 1);
                float s1 = (float)(i + 1) / (N - 1);
                float t0 = (float)j / (M - 1);
                float t1 = (float)(j + 1) / (M - 1);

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
    
    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    
    // Render fade effect overlay
    renderFadeEffect();

    //glDisable(GL_LIGHTING);
    //glDisable(GL_COLOR_MATERIAL);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, motherTextureID); // your texture ID

    glPushMatrix();

    // Translate the quad to roughly the center of the floor at y = 0 (floor height)
    glTranslatef(0.0f, 1.0f, 2.5f);  // slightly above floor to avoid z-fighting
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(1.2, 1.2, 1.2);

    glBegin(GL_QUADS);

    glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing up

    // Define quad size, centered at origin (adjust size as needed)
    float halfWidth = 1.0f;
    float halfHeight = 1.0f;

    glTexCoord2f(0.0f, 0.0f); glVertex3f(-halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( halfWidth, 0.0f, -halfHeight);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( halfWidth, 0.0f,  halfHeight);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-halfWidth, 0.0f,  halfHeight);

    glEnd();

    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
        
    glPopAttrib();

}

// Create grid of particles
void initCloth() {
    for(int i=0; i<N; ++i)
        for(int j=0; j<M; ++j) {
            cloth[i][j] = new Particle(i*0.2f, 1.0f, j*0.2f);
            if(i==0 && (j==0 || j==M-1)) cloth[i][j]->fixed = true; // fix two corners
        }
}

// Satisfy structural constraint between two particles
void satisfyConstraint(Particle* p1, Particle* p2, float restLen) {
    Vec3 delta = p2->pos - p1->pos;
    float dist = sqrt(delta.x*delta.x + delta.y*delta.y + delta.z*delta.z);
    float diff = (dist - restLen) / dist;
    if(!p1->fixed) p1->pos += delta * 0.5f * diff;
    if(!p2->fixed) p2->pos -= delta * 0.5f * diff;
}

void simulate(float dt) {
    Vec3 gravity(0, -0.05f, 0);
    // Apply gravity
    for(int i=0; i<N; ++i)
        for(int j=0; j<M; ++j)
            cloth[i][j]->addForce(gravity);

    // Verlet integration
    for(int i=0; i<N; ++i)
        for(int j=0; j<M; ++j)
            cloth[i][j]->timeStep(dt);

    // Satisfy constraints (structural)
    for(int k=0; k<5; ++k) // iterate for stability
        for(int i=0; i<N; ++i)
            for(int j=0; j<M; ++j) {
                if(i<N-1) satisfyConstraint(cloth[i][j], cloth[i+1][j], 0.2f);
                if(j<M-1) satisfyConstraint(cloth[i][j], cloth[i][j+1], 0.2f);
            }
}

void drawClothWaving(float x, float y, float z, float width, float height, float t, GLuint clothTexture)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, clothTexture);
    glNormal3f(0,0,1);
    glColor4f(1,1,1,1);

    glBegin(GL_QUADS);
    for (int i=0; i<NUM_CLOTH_VERTS-1; ++i)
    {
        float tx0 = (float)i/(NUM_CLOTH_VERTS-1);
        float tx1 = (float)(i+1)/(NUM_CLOTH_VERTS-1);

        float dx0 = x + width*tx0;
        float dx1 = x + width*tx1;

        float wave0 = sinf(t + tx0*3.14159*2)*0.03f; // 3cm amplitude
        float wave1 = sinf(t + tx1*3.14159*2)*0.03f;


        // Bottom edge (attached to bar)
        glTexCoord2f(tx0, 0); glVertex3f(dx0, y, z);
        glTexCoord2f(tx1, 0); glVertex3f(dx1, y, z);


        // Top edge (free, wavy)
        glTexCoord2f(tx1, 1); glVertex3f(dx1, y - height + wave1, z);
        glTexCoord2f(tx0, 1); glVertex3f(dx0, y - height + wave0, z);
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

void drawSteelBar(float x, float y, float z,
                  float length, float radius,
                  int slices, int stacks)
{
    // Set steel color (soft gray with specular highlight)
    GLfloat mat_ambient[]  = {0.3f, 0.3f, 0.34f, 1.0f};
    GLfloat mat_diffuse[]  = {0.4f, 0.4f, 0.44f, 1.0f};
    GLfloat mat_specular[] = {0.7f, 0.7f, 0.8f, 1.0f};
    GLfloat mat_shininess[] = {50.0f};

    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);

    // Transform to position above the window
    glPushMatrix();
        glTranslatef(x, y, z);         // position
        glRotatef(90, 0, 1, 0);        // orient horizontally (along X axis)

        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);
        gluCylinder(quad, radius, radius, length, slices, stacks);
        gluDeleteQuadric(quad);
    glPopMatrix();
}

void drawRoom() {
    // Enable textures and lighting
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHT0);

    // Before drawing any textured polygon:
    glColor3f(1.0f, 1.0f, 1.0f);


    // -- Floor --
    glColor3f(0.8f, 0.7f, 0.6f); // Light brown floor color
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 20.0f);
    glBindTexture(GL_TEXTURE_2D, floorTextureID);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f); // Normal pointing upward
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(5.0f, 0.0f); glVertex3f( 5.0f, 0.0f, -5.0f);
        glTexCoord2f(5.0f, 5.0f); glVertex3f( 5.0f, 0.0f,  5.0f);
        glTexCoord2f(0.0f, 5.0f); glVertex3f(-5.0f, 0.0f,  5.0f);
    glEnd();

    // -- Back Wall --
    glColor3f(0.95f, 0.95f, 0.9f); // Light cream wall color
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
    glBindTexture(GL_TEXTURE_2D, backWallTextureID);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f); // Normal pointing outwards
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 5.0f, 5.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 5.0f, -5.0f);
    glEnd();

    // -- Right Wall --
    glColor3f(0.9f, 0.95f, 0.95f); // Light blue-tinted wall
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
    glBindTexture(GL_TEXTURE_2D, rightWallTextureID);
    glBegin(GL_QUADS);
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(5.0f, 0.0f,  5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(5.0f, 5.0f,  5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(5.0f, 5.0f, -5.0f);
    glEnd();

    // -- Left Wall --
    glColor3f(0.95f, 0.9f, 0.95f); // Light pink-tinted wall
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
    glBindTexture(GL_TEXTURE_2D, leftWallTextureID);
    glBegin(GL_QUADS);
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 0.0f,  5.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, 0.0f, -5.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 5.0f, -5.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 5.0f,  5.0f);
    glEnd();

    // -- Ceiling --
    glColor3f(1.0f, 1.0f, 1.0f); // Pure white ceiling
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 5.0f);
    glBindTexture(GL_TEXTURE_2D, ceilingTextureID);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, -1.0f, 0.0f); // Normal pointing downward
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 5.0f, -5.0f);
        glTexCoord2f(5.0f, 0.0f); glVertex3f( 5.0f, 5.0f, -5.0f);
        glTexCoord2f(5.0f, 5.0f); glVertex3f( 5.0f, 5.0f,  5.0f);
        glTexCoord2f(0.0f, 5.0f); glVertex3f(-5.0f, 5.0f,  5.0f);
    glEnd();

    // Reset color to white for other objects
    glColor3f(1.0f, 1.0f, 1.0f);
}

void drawWindow(float x, float y, float z, float width, float height, GLuint windowTexture) {
    // Bind your window texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, windowTexture);

    // Set normal for lighting (e.g., window on the back wall facing forward)
    glNormal3f(0.0f, 0.0f, 1.0f);

    // Set glass color (white, transparent if blending is enabled)
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
        // Bottom left
        glTexCoord2f(0.0f, 0.0f);
        glVertex3f(x, y, z);

        // Bottom right
        glTexCoord2f(1.0f, 0.0f);
        glVertex3f(x + width, y, z);

        // Top right
        glTexCoord2f(1.0f, 1.0f);
        glVertex3f(x + width, y + height, z);

        // Top left
        glTexCoord2f(0.0f, 1.0f);
        glVertex3f(x, y + height, z);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

void drawBed() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    glPushMatrix();
        glTranslatef(-3.0f, 0.0f, -3.5f); // Position the bed

        // Bed Frame (Brown)
        glPushMatrix();
            glTranslatef(0.0f, 0.5f, 0.0f); // Center of bed frame
            glScalef(1.5f, 0.5f, 2.0f);
            glColor3f(0.6f, 0.3f, 0.0f); // Brown bed frame
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
            drawCube();
        glPopMatrix();

        // Mattress (Light blue)
        glPushMatrix();
            glTranslatef(0.0f, 0.8f, 0.0f);
            glScalef(1.4f, 0.2f, 1.9f);
            glColor3f(0.4f, 0.6f, 0.9f); // Light blue mattress
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
            drawCube();
        glPopMatrix();

        // Headboard (Darker brown)
        glPushMatrix();
            glTranslatef(0.0f, 1.2f, -1.0f);
            glScalef(1.5f, 1.0f, 0.1f);
            glColor3f(0.4f, 0.2f, 0.0f); // Dark brown headboard
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
            drawCube();
        glPopMatrix();

        // Pillows (White)
        glPushMatrix();
            glTranslatef(-0.4f, 0.95f, -0.7f);
            glScalef(0.4f, 0.15f, 0.3f);
            glColor3f(1.0f, 1.0f, 1.0f); // White pillow
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
            drawCube();
        glPopMatrix();

        glPushMatrix();
            glTranslatef(0.4f, 0.95f, -0.7f);
            glScalef(0.4f, 0.15f, 0.3f);
            glColor3f(1.0f, 1.0f, 1.0f); // White pillow
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);
            drawCube();
        glPopMatrix();

        // Blanket with texture (use white so texture colors show)
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, bedTextureID);
        glColor3f(1.0f, 1.0f, 1.0f); // White for texture to show properly

        glPushMatrix();
            glTranslatef(0.0f, 0.95f, 0.2f);
            glScalef(1.3f, 0.05f, 1.6f);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 1.0f, 0.0f);
                glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, 0.5f, -0.5f);
                glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, 0.5f, -0.5f);
                glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, 0.5f,  0.5f);
                glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, 0.5f,  0.5f);
            glEnd();
        glPopMatrix();

        glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

void drawTeddyBear() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glPushMatrix();
        glTranslatef(3.0f, 0.5f, -2.0f); // Position the teddy bear
        glScalef(0.5f, 0.5f, 0.5f);     // Scale down for a toy

        glColor3f(0.9f, 0.75f, 0.8f); // Light pink color
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 25.0f);

        // Body
        glPushMatrix();
            glTranslatef(0.0f, 0.5f, 0.0f);
            gluSphere(quadric, 0.4, 32, 32);
        glPopMatrix();

        // Head
        glPushMatrix();
            glTranslatef(0.0f, 1.0f, 0.0f);
            gluSphere(quadric, 0.3, 32, 32);
            // Ears - same color as body
            glPushMatrix();
                glTranslatef(-0.2f, 0.25f, 0.0f);
                gluSphere(quadric, 0.1, 16, 16);
            glPopMatrix();
            glPushMatrix();
                glTranslatef(0.2f, 0.25f, 0.0f);
                gluSphere(quadric, 0.1, 16, 16);
            glPopMatrix();
            // Nose - same color as body
            glPushMatrix();
                glTranslatef(0.0f, 0.0f, 0.28f);
                gluSphere(quadric, 0.05, 16, 16);
            glPopMatrix();
            // Eyes - same color as body
            glPushMatrix();
                glTranslatef(0.1f, 0.1f, 0.25f);
                gluSphere(quadric, 0.03, 16, 16);
            glPopMatrix();
            glPushMatrix();
                glTranslatef(-0.1f, 0.1f, 0.25f);
                gluSphere(quadric, 0.03, 16, 16);
            glPopMatrix();
        glPopMatrix();

        // Arms - same color as body
        glPushMatrix();
            glTranslatef(0.4f, 0.7f, 0.0f);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
            glRotatef(45.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.1, 0.1, 0.5, 16, 16);
        glPopMatrix();
        glPushMatrix();
            glTranslatef(-0.4f, 0.7f, 0.0f);
            glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
            glRotatef(45.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.1, 0.1, 0.5, 16, 16);
        glPopMatrix();

        // Legs - same color as body
        glPushMatrix();
            glTranslatef(0.2f, 0.2f, 0.0f);
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.15, 0.15, 0.5, 16, 16);
        glPopMatrix();
        glPushMatrix();
            glTranslatef(-0.2f, 0.2f, 0.0f);
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.15, 0.15, 0.5, 16, 16);
        glPopMatrix();

    glPopMatrix();
}

void drawDesk() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glPushMatrix();
        glTranslatef(-4.0f, 0.0f, 2.5f);  // Position the desk
        glRotatef(90.0f, 0, 1, 0);
        
        // Tabletop - a flat cube
        glPushMatrix();
            glTranslatef(0.0f, 1.0f, 0.0f);
            glScalef(2.0f, 0.2f, 1.2f);  // Width, thickness, depth
            glColor3f(0.8f, 0.6f, 0.4f); // Light oak wood color
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
            drawCube();
        glPopMatrix();

        // Four legs - cylinders
        float legHeight = 1.0f;
        float legRadius = 0.1f;

        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);

        float legPositions[4][3] = {
            {0.9f, 0.0f, 0.5f},
            {-0.9f, 0.0f, 0.5f},
            {0.9f, 0.0f, -0.5f},
            {-0.9f, 0.0f, -0.5f}
        };

        for (int i = 0; i < 4; i++) {
            glPushMatrix();
                glTranslatef(legPositions[i][0], 0.0f, legPositions[i][2]);
                glColor3f(0.4f, 0.3f, 0.2f); // Darker walnut wood color for legs
                glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 40.0f);
                // Legs stand upright along y-axis, but gluCylinder aligns along z, rotate
                glRotatef(-90, 1, 0, 0);
                gluCylinder(quad, legRadius, legRadius, legHeight, 20, 5);

                // Optional leg caps
                gluDisk(quad, 0, legRadius, 20, 1);
                glTranslatef(0, 0, legHeight);
                gluDisk(quad, 0, legRadius, 20, 1);
            glPopMatrix();
        }

        gluDeleteQuadric(quad);

        // Drawer box - small cube under tabletop
        glPushMatrix();
            glTranslatef(0.0f, 0.4f, 0.5f);  // Slightly below tabletop and offset forward
            glScalef(1.2f, 0.4f, 0.6f);
            glColor3f(0.6f, 0.4f, 0.8f); // Purple/lavender drawer for kids room
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 60.0f);
            drawCube();
        glPopMatrix();

    glPopMatrix();
}

void drawKidsCupboard() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glPushMatrix();
        glTranslatef(4.5f, 1.0f, 2.5f);  // Position cupboard
        glRotatef(270.0f, 0, 1, 0);

        // Cupboard main body
        glPushMatrix();
            glScalef(1.5f, 2.0f, 0.6f);
            glColor3f(0.9f, 0.8f, 0.7f); // Light brown main body
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 40.0f);
            drawCube();
        glPopMatrix();

        // Shelf divisions (3 horizontal shelves)
        for (int i = 1; i <= 3; i++) {
            glPushMatrix();
                float y = -1.0f + i * (2.0f/4.0f);  // Divide height into 4 parts for shelves
                glTranslatef(0.0f, y, 0.3f);       // Slightly in front
                glScalef(1.44f, 0.05f, 0.58f);
                glColor3f(0.8f, 0.7f, 0.6f); // Medium brown shelves
                glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 35.0f);
                drawCube();
            glPopMatrix();
        }

        // Doors (two vertical cuboids on front)
        // Left door
        glPushMatrix();
            glTranslatef(-0.4f, 0.0f, 0.33f);
            glScalef(0.6f, 2.0f, 0.1f);
            glColor3f(0.7f, 0.6f, 0.5f); // Darker brown left door
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
            drawCube();
        glPopMatrix();

        // Right door
        glPushMatrix();
            glTranslatef(0.4f, 0.0f, 0.33f);
            glScalef(0.6f, 2.0f, 0.1f);
            glColor3f(0.7f, 0.6f, 0.5f); // Darker brown right door
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
            drawCube();
        glPopMatrix();

    glPopMatrix();
}

void drawToyCar() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    static GLUquadric* quadric = NULL;
    if (!quadric) {
        quadric = gluNewQuadric();
        gluQuadricNormals(quadric, GLU_SMOOTH);
        gluQuadricTexture(quadric, GL_FALSE);
    }

    glPushMatrix();
        glTranslatef(1.0f, 1.0f, 1.0f);  // Position car
        glRotatef(270.0f, 0, 1, 0);
        glScalef(0.8, 0.8, 0.8);

        glPushMatrix();
            glTranslatef(0.0f, 0.25f, 0.0f);
            glScalef(0.8f, 0.4f, 1.5f);

            // Body
            glColor3f(1.0f, 0.0f, 0.0f); // Red car body
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
            drawCube();
        glPopMatrix();

        // Windshield
        glPushMatrix();
            glTranslatef(0.0f, 0.6f, -0.25f);
            glScalef(0.8f, 0.3f, 0.6f);
            glColor3f(0.3f, 0.3f, 0.3f); // Grey windshield
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
            drawCube();
        glPopMatrix();

        // Wheels
        float wheelRadius = 0.2f;
        float wheelWidth = 0.15f;
        float wheelPositions[4][3] = {
            {0.35f, 0.15f, 0.65f},
            {-0.35f, 0.15f, 0.65f},
            {0.35f, 0.15f, -0.65f},
            {-0.35f, 0.15f, -0.65f}
        };

        for(int i = 0; i < 4; i++) {
            glPushMatrix();
                glTranslatef(wheelPositions[i][0], wheelPositions[i][1], wheelPositions[i][2]);
                glRotatef(90, 0, 1, 0);
                glColor3f(0.0f, 0.0f, 0.0f); // Black wheels
                glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
                gluCylinder(quadric, wheelRadius, wheelRadius, wheelWidth, 20, 5);
                gluDisk(quadric, 0, wheelRadius, 20, 1);
                glTranslatef(0, 0, wheelWidth);
                gluDisk(quadric, 0, wheelRadius, 20, 1);
            glPopMatrix();
        }
    glPopMatrix();
}

void drawKidsCeilingFan() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    static GLUquadric* quadric = NULL;
    if (!quadric) {
        quadric = gluNewQuadric();
        gluQuadricNormals(quadric, GLU_SMOOTH);
    }

    glPushMatrix();
        // Position to ceiling center (adjust height as per your scene)
        glTranslatef(0.0f, 4.7f, 0.0f);  

        // Draw ceiling mount rod
        glPushMatrix();
            glColor3f(0.3f, 0.3f, 0.3f); // Dark gray rod
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 60.0f);
            glRotatef(-90, 1, 0, 0);
            gluCylinder(quadric, 0.08f, 0.08f, 0.3f, 16, 4);
        glPopMatrix();

        // Draw fan motor housing (larger, more detailed)
        glPushMatrix();
            glTranslatef(0.0f, -0.25f, 0.0f);
            glColor3f(0.25f, 0.25f, 0.75f); // Brighter blue fan body
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 40.0f);
            glRotatef(-90, 1, 0, 0);
            
            // Main motor cylinder
            gluCylinder(quadric, 0.25f, 0.25f, 0.4f, 24, 5);
            
            // Top cap
            gluDisk(quadric, 0.0, 0.25f, 24, 1);
            
            // Bottom cap
            glTranslatef(0.0f, 0.0f, 0.4f);
            gluDisk(quadric, 0.0, 0.25f, 24, 1);
        glPopMatrix();

        // Apply rotation animation to fan blades
        glRotatef(scene3_fanRotation, 0, 1, 0);

        // Draw fan blades - 4 blades evenly spaced around center
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
                glRotatef(i * 90.0f, 0, 1, 0); // Rotate blade around y-axis
                glTranslatef(0.4f, -0.3f, 0.0f); // Position blade out from center
                
                // Draw blade with gradient effect and better shape
                glColor3f(0.8f, 0.8f, 0.95f); // Light blue-white blades
                glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 25.0f);
                
                // Main blade surface (top)
                glBegin(GL_QUADS);
                    glNormal3f(0.0f, 1.0f, 0.0f);
                    glVertex3f(-0.15f, 0.0f, -0.15f);  // Inner edge
                    glVertex3f(0.65f, 0.0f, -0.12f);   // Outer edge (tapered)
                    glVertex3f(0.65f, 0.0f, 0.12f);    // Outer edge
                    glVertex3f(-0.15f, 0.0f, 0.15f);   // Inner edge
                glEnd();
                
                // Blade bottom surface
                glBegin(GL_QUADS);
                    glNormal3f(0.0f, -1.0f, 0.0f);
                    glVertex3f(-0.15f, -0.02f, 0.15f);
                    glVertex3f(0.65f, -0.02f, 0.12f);
                    glVertex3f(0.65f, -0.02f, -0.12f);
                    glVertex3f(-0.15f, -0.02f, -0.15f);
                glEnd();
                
                // Blade edges for thickness
                glColor3f(0.7f, 0.7f, 0.85f); // Slightly darker edge
                
                // Front edge
                glBegin(GL_QUADS);
                    glNormal3f(0.0f, 0.0f, 1.0f);
                    glVertex3f(-0.15f, 0.0f, 0.15f);
                    glVertex3f(0.65f, 0.0f, 0.12f);
                    glVertex3f(0.65f, -0.02f, 0.12f);
                    glVertex3f(-0.15f, -0.02f, 0.15f);
                glEnd();
                
                // Back edge
                glBegin(GL_QUADS);
                    glNormal3f(0.0f, 0.0f, -1.0f);
                    glVertex3f(0.65f, 0.0f, -0.12f);
                    glVertex3f(-0.15f, 0.0f, -0.15f);
                    glVertex3f(-0.15f, -0.02f, -0.15f);
                    glVertex3f(0.65f, -0.02f, -0.12f);
                glEnd();
                
                // Outer curved edge
                glBegin(GL_QUADS);
                    glNormal3f(1.0f, 0.0f, 0.0f);
                    glVertex3f(0.65f, 0.0f, -0.12f);
                    glVertex3f(0.65f, 0.0f, 0.12f);
                    glVertex3f(0.65f, -0.02f, 0.12f);
                    glVertex3f(0.65f, -0.02f, -0.12f);
                glEnd();
                
            glPopMatrix();
        }
        
        // Draw center hub/cap that connects blades
        glPushMatrix();
            glTranslatef(0.0f, -0.32f, 0.0f);
            glColor3f(0.3f, 0.3f, 0.8f); // Darker blue center cap
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 50.0f);
            gluSphere(quadric, 0.18f, 20, 20);
        glPopMatrix();
        
    glPopMatrix();
}

void initFont(const char* fontFilePath) {
    // Create font display lists for text rendering using Windows CreateFont
    HDC hDC = wglGetCurrentDC();
    if (hDC) {
        scene3FontBase = glGenLists(96);
        HFONT hFont = CreateFont(
            24,                        // Height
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
            wglUseFontBitmaps(hDC, 32, 96, scene3FontBase);
            SelectObject(hDC, hOldFont);
            DeleteObject(hFont);
        }
    }
}

void renderText(float x, float y, const char* text) {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    
    // Set text color to white
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Position the text
    glRasterPos2f(x, y);
    
    // Render text using font display lists
    if (scene3FontBase > 0 && strlen(text) > 0) {
        glPushAttrib(GL_LIST_BIT);
        glListBase(scene3FontBase - 32);
        glCallLists(strlen(text), GL_UNSIGNED_BYTE, text);
        glPopAttrib();
    }
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawKidsDigitalClockUpdated() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timeString[9];
    snprintf(timeString, sizeof(timeString), "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec);

    glPushMatrix();

    // Setup orthographic projection for 2D overlay
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 600, 0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Translate once to position entire clock
    float posX = 250.0f;
    float posY = 100.0f;
    glTranslatef(posX, posY, 0.0f);
    glScalef(0.5, 0.5, 0.5);

    // Draw the background rectangle at origin
    GLfloat bgColor[] = {0.1f, 0.1f, 0.1f, 0.8f};
    float width = 200.0f;
    float height = 50.0f;

    glColor4fv(bgColor);
    glBegin(GL_QUADS);
        glVertex2f(0.0f, 0.0f);
        glVertex2f(width, 0.0f);
        glVertex2f(width, height);
        glVertex2f(0.0f, height);
    glEnd();

    // Draw frame rectangle (outer)
    GLfloat frameColor[] = {0.8f, 0.8f, 0.8f, 1.0f};
    float frameThickness = 4.0f;
    glLineWidth(frameThickness);
    glColor4fv(frameColor);
    glBegin(GL_LINE_LOOP);
        glVertex2f(0.0f, 0.0f);
        glVertex2f(width, 0.0f);
        glVertex2f(width, height);
        glVertex2f(0.0f, height);
    glEnd();

    // Translate to text inside the frame
    glTranslatef(15.0f, height - 15.0f, 0.0f);
    glScalef(1.5, 1.3, 1.5);
    renderText(0, 0, timeString);

    glPopMatrix();  // Modelview pop
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();  // Projection pop
    glMatrixMode(GL_MODELVIEW);

    glPopMatrix();  // Outer push pop
}

void update_scene_3(void)
{
    simulate(0.01f);
    
    // Update fade effect
    updateFadeEffect();
    
    // Update ceiling fan rotation
    scene3_fanRotation += scene3_fanSpeed * 0.016f; // Assuming ~60 FPS (16ms per frame)
    if (scene3_fanRotation >= 360.0f) {
        scene3_fanRotation -= 360.0f;
    }
    
    // Fade out removed - only fade in at scene start
}

void uninitialize_scene_3(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Free cloth memory to prevent memory leaks
    for(int i=0; i<N; ++i) {
        for(int j=0; j<M; ++j) {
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
    if (windowTextureID)
    {
        glDeleteTextures(1, &windowTextureID);
        windowTextureID = 0;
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
    // Clean up font display lists
    if (scene3FontBase > 0) {
        glDeleteLists(scene3FontBase, 96);
        scene3FontBase = 0;
    }
}

// --- Toy Box System Implementation for Scene 3 ---

void drawToyBox() {
    glPushMatrix();
    
    // Position toy box next to the bookshelf/cupboard
    glTranslatef(3.0f, 0.0f, 2.5f); // Next to cupboard at (4.5, 1.0, 2.5)
    
    glEnable(GL_COLOR_MATERIAL);
    
    // --- Draw toy box body ---
    glColor3f(0.6f, 0.4f, 0.2f); // Brown wood color
    
    float boxWidth = 1.2f;
    float boxHeight = 0.8f;
    float boxDepth = 1.0f;
    
    // Front face
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-boxWidth/2, 0.0f, boxDepth/2);
        glVertex3f(boxWidth/2, 0.0f, boxDepth/2);
        glVertex3f(boxWidth/2, boxHeight, boxDepth/2);
        glVertex3f(-boxWidth/2, boxHeight, boxDepth/2);
    glEnd();
    
    // Back face
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(boxWidth/2, 0.0f, -boxDepth/2);
        glVertex3f(-boxWidth/2, 0.0f, -boxDepth/2);
        glVertex3f(-boxWidth/2, boxHeight, -boxDepth/2);
        glVertex3f(boxWidth/2, boxHeight, -boxDepth/2);
    glEnd();
    
    // Left face
    glBegin(GL_QUADS);
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(-boxWidth/2, 0.0f, -boxDepth/2);
        glVertex3f(-boxWidth/2, 0.0f, boxDepth/2);
        glVertex3f(-boxWidth/2, boxHeight, boxDepth/2);
        glVertex3f(-boxWidth/2, boxHeight, -boxDepth/2);
    glEnd();
    
    // Right face
    glBegin(GL_QUADS);
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(boxWidth/2, 0.0f, boxDepth/2);
        glVertex3f(boxWidth/2, 0.0f, -boxDepth/2);
        glVertex3f(boxWidth/2, boxHeight, -boxDepth/2);
        glVertex3f(boxWidth/2, boxHeight, boxDepth/2);
    glEnd();
    
    // Bottom face
    glBegin(GL_QUADS);
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(-boxWidth/2, 0.0f, -boxDepth/2);
        glVertex3f(boxWidth/2, 0.0f, -boxDepth/2);
        glVertex3f(boxWidth/2, 0.0f, boxDepth/2);
        glVertex3f(-boxWidth/2, 0.0f, boxDepth/2);
    glEnd();
    
    // --- Draw toy box lid (slightly open) ---
    glPushMatrix();
        glTranslatef(0.0f, boxHeight, -boxDepth/2); // Hinge at back
        glRotatef(-30.0f, 1.0f, 0.0f, 0.0f); // Rotate lid open
        
        glColor3f(0.5f, 0.35f, 0.15f); // Slightly darker for lid
        
        // Lid top
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(-boxWidth/2, 0.0f, 0.0f);
            glVertex3f(boxWidth/2, 0.0f, 0.0f);
            glVertex3f(boxWidth/2, 0.0f, boxDepth);
            glVertex3f(-boxWidth/2, 0.0f, boxDepth);
        glEnd();
        
        // Lid rim (thickness)
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(-boxWidth/2, 0.0f, boxDepth);
            glVertex3f(boxWidth/2, 0.0f, boxDepth);
            glVertex3f(boxWidth/2, -0.1f, boxDepth);
            glVertex3f(-boxWidth/2, -0.1f, boxDepth);
        glEnd();
        
    glPopMatrix();
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f); // Reset to white to not affect other objects
    glPopMatrix();
}

void drawScatteredToys() {
    glEnable(GL_COLOR_MATERIAL);
    
    // Define toy positions relative to toy box area
    // Mix of blocks and balls scattered around the toy box
    
    struct ToyData {
        float x, y, z;
        float size;
        int type; // 0 = cube, 1 = sphere
        float r, g, b;
    };
    
    // Scattered toys array (positioned around toy box at 3.0, 0, 2.5 - next to cupboard)
    ToyData toys[] = {
        // Cubes (blocks)
        {3.5f, 0.15f, 2.5f, 0.3f, 0, 1.0f, 0.2f, 0.2f}, // Red block
        {2.7f, 0.15f, 3.0f, 0.3f, 0, 0.2f, 0.3f, 1.0f}, // Blue block
        {3.7f, 0.15f, 1.7f, 0.25f, 0, 0.2f, 1.0f, 0.2f}, // Green block
        {2.5f, 0.15f, 2.3f, 0.28f, 0, 1.0f, 1.0f, 0.2f}, // Yellow block
        {3.2f, 0.15f, 2.7f, 0.32f, 0, 1.0f, 0.5f, 0.0f}, // Orange block
        
        // Stacked blocks
        {3.6f, 0.45f, 2.5f, 0.3f, 0, 0.8f, 0.2f, 0.8f}, // Purple block (on top)
        
        // Balls (spheres)
        {3.0f, 0.2f, 2.7f, 0.2f, 1, 1.0f, 0.8f, 0.0f}, // Orange ball
        {2.3f, 0.18f, 1.9f, 0.18f, 1, 0.3f, 0.9f, 0.3f}, // Lime green ball
        {3.8f, 0.22f, 2.0f, 0.22f, 1, 1.0f, 0.3f, 0.7f}, // Pink ball
        {2.8f, 0.16f, 2.9f, 0.16f, 1, 0.2f, 0.7f, 1.0f}, // Cyan ball
        {3.3f, 0.2f, 1.9f, 0.2f, 1, 0.9f, 0.1f, 0.1f}, // Bright red ball
        
        // More scattered toys
        {2.4f, 0.12f, 2.6f, 0.24f, 0, 0.5f, 0.0f, 0.5f}, // Dark purple block
        {3.9f, 0.15f, 2.6f, 0.3f, 0, 0.0f, 0.8f, 0.8f}, // Turquoise block
    };
    
    int numToys = sizeof(toys) / sizeof(ToyData);
    
    for (int i = 0; i < numToys; i++) {
        glPushMatrix();
        
        glTranslatef(toys[i].x, toys[i].y, toys[i].z);
        glColor3f(toys[i].r, toys[i].g, toys[i].b);
        
        if (toys[i].type == 0) {
            // Draw cube block
            float halfSize = toys[i].size / 2.0f;
            
            glBegin(GL_QUADS);
            // Front
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(-halfSize, -halfSize, halfSize);
            glVertex3f(halfSize, -halfSize, halfSize);
            glVertex3f(halfSize, halfSize, halfSize);
            glVertex3f(-halfSize, halfSize, halfSize);
            
            // Back
            glNormal3f(0.0f, 0.0f, -1.0f);
            glVertex3f(halfSize, -halfSize, -halfSize);
            glVertex3f(-halfSize, -halfSize, -halfSize);
            glVertex3f(-halfSize, halfSize, -halfSize);
            glVertex3f(halfSize, halfSize, -halfSize);
            
            // Left
            glNormal3f(-1.0f, 0.0f, 0.0f);
            glVertex3f(-halfSize, -halfSize, -halfSize);
            glVertex3f(-halfSize, -halfSize, halfSize);
            glVertex3f(-halfSize, halfSize, halfSize);
            glVertex3f(-halfSize, halfSize, -halfSize);
            
            // Right
            glNormal3f(1.0f, 0.0f, 0.0f);
            glVertex3f(halfSize, -halfSize, halfSize);
            glVertex3f(halfSize, -halfSize, -halfSize);
            glVertex3f(halfSize, halfSize, -halfSize);
            glVertex3f(halfSize, halfSize, halfSize);
            
            // Top
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(-halfSize, halfSize, halfSize);
            glVertex3f(halfSize, halfSize, halfSize);
            glVertex3f(halfSize, halfSize, -halfSize);
            glVertex3f(-halfSize, halfSize, -halfSize);
            
            // Bottom
            glNormal3f(0.0f, -1.0f, 0.0f);
            glVertex3f(-halfSize, -halfSize, -halfSize);
            glVertex3f(halfSize, -halfSize, -halfSize);
            glVertex3f(halfSize, -halfSize, halfSize);
            glVertex3f(-halfSize, -halfSize, halfSize);
            glEnd();
            
        } else {
            // Draw sphere ball
            gluSphere(quadric, toys[i].size, 16, 16);
        }
        
        glPopMatrix();
    }
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f); // Reset to white to not affect other objects
}

// Draw enhanced mother feeding child scene
void drawMotherFeedingChild()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_LIGHTING);
    
    // Set material properties for better appearance
    GLfloat matSpecular[] = {0.3f, 0.3f, 0.3f, 1.0f};
    GLfloat matShininess = 20.0f;
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);
    
    // Position near the bed/desk area
    glPushMatrix();
    glTranslatef(-3.0f, 0.0f, -2.0f); // Position in room
    
    // === SMALL TABLE FOR BOWL ===
    glColor3f(0.7f, 0.5f, 0.3f); // Light wood color
    glPushMatrix();
    glTranslatef(0.6f, 0.5f, 0.3f);
    // Table top
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-0.25f, 0.5f, -0.25f);
    glVertex3f(0.25f, 0.5f, -0.25f);
    glVertex3f(0.25f, 0.5f, 0.25f);
    glVertex3f(-0.25f, 0.5f, 0.25f);
    glEnd();
    // Table legs (4 corners)
    for (int i = 0; i < 4; i++) {
        float x = (i % 2 == 0) ? -0.2f : 0.2f;
        float z = (i < 2) ? -0.2f : 0.2f;
        glPushMatrix();
        glTranslatef(x, 0.0f, z);
        GLUquadric* leg = gluNewQuadric();
        gluCylinder(leg, 0.03f, 0.03f, 0.5f, 8, 1);
        gluDeleteQuadric(leg);
        glPopMatrix();
    }
    glPopMatrix();
    
    // === MOTHER ===
    // Chair for mother
    glColor3f(0.6f, 0.4f, 0.2f); // Brown chair
    glPushMatrix();
    glTranslatef(0.0f, 0.5f, 0.0f);
    // Seat (cube using quads)
    glBegin(GL_QUADS);
    // Top
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-0.4f, 0.05f, -0.4f);
    glVertex3f(0.4f, 0.05f, -0.4f);
    glVertex3f(0.4f, 0.05f, 0.4f);
    glVertex3f(-0.4f, 0.05f, 0.4f);
    // Bottom
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-0.4f, -0.05f, 0.4f);
    glVertex3f(0.4f, -0.05f, 0.4f);
    glVertex3f(0.4f, -0.05f, -0.4f);
    glVertex3f(-0.4f, -0.05f, -0.4f);
    // Sides
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-0.4f, -0.05f, 0.4f);
    glVertex3f(-0.4f, 0.05f, 0.4f);
    glVertex3f(0.4f, 0.05f, 0.4f);
    glVertex3f(0.4f, -0.05f, 0.4f);
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(0.4f, -0.05f, -0.4f);
    glVertex3f(0.4f, 0.05f, -0.4f);
    glVertex3f(-0.4f, 0.05f, -0.4f);
    glVertex3f(-0.4f, -0.05f, -0.4f);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-0.4f, -0.05f, -0.4f);
    glVertex3f(-0.4f, 0.05f, -0.4f);
    glVertex3f(-0.4f, 0.05f, 0.4f);
    glVertex3f(-0.4f, -0.05f, 0.4f);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(0.4f, -0.05f, 0.4f);
    glVertex3f(0.4f, 0.05f, 0.4f);
    glVertex3f(0.4f, 0.05f, -0.4f);
    glVertex3f(0.4f, -0.05f, -0.4f);
    glEnd();
    glPopMatrix();
    
    // Chair back
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, -0.35f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-0.4f, -0.5f, 0.05f);
    glVertex3f(0.4f, -0.5f, 0.05f);
    glVertex3f(0.4f, 0.5f, 0.05f);
    glVertex3f(-0.4f, 0.5f, 0.05f);
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(0.4f, -0.5f, -0.05f);
    glVertex3f(-0.4f, -0.5f, -0.05f);
    glVertex3f(-0.4f, 0.5f, -0.05f);
    glVertex3f(0.4f, 0.5f, -0.05f);
    glEnd();
    glPopMatrix();
    
    // Chair legs (4 corners)
    glColor3f(0.5f, 0.35f, 0.15f); // Darker brown for legs
    for (int i = 0; i < 4; i++) {
        float x = (i % 2 == 0) ? -0.35f : 0.35f;
        float z = (i < 2) ? -0.35f : 0.35f;
        glPushMatrix();
        glTranslatef(x, 0.0f, z);
        GLUquadric* chairLeg = gluNewQuadric();
        gluCylinder(chairLeg, 0.04f, 0.04f, 0.5f, 8, 1);
        gluDeleteQuadric(chairLeg);
        glPopMatrix();
    }
    
    // Mother's body (sitting)
    glColor3f(0.9f, 0.7f, 0.6f); // Skin tone
    
    // Torso
    glPushMatrix();
    glTranslatef(0.0f, 1.2f, 0.0f);
    glScalef(0.6f, 0.8f, 0.4f);
    GLUquadric* torso = gluNewQuadric();
    gluSphere(torso, 0.5f, 12, 12);
    gluDeleteQuadric(torso);
    glPopMatrix();
    
    // Neck
    glPushMatrix();
    glTranslatef(0.0f, 1.65f, 0.0f);
    GLUquadric* neck = gluNewQuadric();
    gluCylinder(neck, 0.1f, 0.12f, 0.25f, 10, 1);
    gluDeleteQuadric(neck);
    glPopMatrix();
    
    // Head
    glPushMatrix();
    glTranslatef(0.0f, 2.0f, 0.0f);
    GLUquadric* head = gluNewQuadric();
    gluSphere(head, 0.25f, 16, 16);
    gluDeleteQuadric(head);
    glPopMatrix();
    
    // Hair (dark brown)
    glColor3f(0.3f, 0.2f, 0.1f);
    glPushMatrix();
    glTranslatef(0.0f, 2.1f, 0.0f);
    glScalef(1.1f, 0.8f, 1.1f);
    GLUquadric* hair = gluNewQuadric();
    gluSphere(hair, 0.25f, 12, 12);
    gluDeleteQuadric(hair);
    glPopMatrix();
    
    // Nose
    glColor3f(0.85f, 0.65f, 0.55f);
    glPushMatrix();
    glTranslatef(0.0f, 2.0f, 0.26f);
    GLUquadric* nose = gluNewQuadric();
    gluSphere(nose, 0.04f, 8, 8);
    gluDeleteQuadric(nose);
    glPopMatrix();
    
    // Eyes
    glColor3f(0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(-0.08f, 2.05f, 0.22f);
    GLUquadric* eye1 = gluNewQuadric();
    gluSphere(eye1, 0.03f, 8, 8);
    gluDeleteQuadric(eye1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.08f, 2.05f, 0.22f);
    GLUquadric* eye2 = gluNewQuadric();
    gluSphere(eye2, 0.03f, 8, 8);
    gluDeleteQuadric(eye2);
    glPopMatrix();
    
    // Eyebrows
    glColor3f(0.2f, 0.15f, 0.1f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex3f(-0.12f, 2.12f, 0.23f);
    glVertex3f(-0.04f, 2.14f, 0.23f);
    glVertex3f(0.04f, 2.14f, 0.23f);
    glVertex3f(0.12f, 2.12f, 0.23f);
    glEnd();
    glLineWidth(1.0f);
    
    // Rosy cheeks
    glColor3f(0.95f, 0.6f, 0.6f);
    glPushMatrix();
    glTranslatef(-0.15f, 1.95f, 0.22f);
    GLUquadric* cheek1 = gluNewQuadric();
    gluSphere(cheek1, 0.05f, 8, 8);
    gluDeleteQuadric(cheek1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.15f, 1.95f, 0.22f);
    GLUquadric* cheek2 = gluNewQuadric();
    gluSphere(cheek2, 0.05f, 8, 8);
    gluDeleteQuadric(cheek2);
    glPopMatrix();
    
    // Smile
    glColor3f(0.8f, 0.3f, 0.3f);
    glPushMatrix();
    glTranslatef(0.0f, 1.92f, 0.24f);
    glScalef(0.18f, 0.06f, 0.05f);
    GLUquadric* smile = gluNewQuadric();
    gluSphere(smile, 0.1f, 8, 8);
    gluDeleteQuadric(smile);
    glPopMatrix();
    
    // Dress/clothing (light blue)
    glColor3f(0.6f, 0.8f, 0.9f);
    glPushMatrix();
    glTranslatef(0.0f, 1.2f, 0.0f);
    glScalef(0.65f, 0.85f, 0.45f);
    GLUquadric* dress = gluNewQuadric();
    gluSphere(dress, 0.5f, 12, 12);
    gluDeleteQuadric(dress);
    glPopMatrix();
    
    // Left arm (holding child)
    glColor3f(0.9f, 0.7f, 0.6f);
    glPushMatrix();
    glTranslatef(-0.4f, 1.4f, 0.2f);
    glRotatef(-45.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(30.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* leftArm = gluNewQuadric();
    gluCylinder(leftArm, 0.08f, 0.06f, 0.5f, 8, 1);
    gluDeleteQuadric(leftArm);
    glPopMatrix();
    
    // Right arm (holding spoon)
    glPushMatrix();
    glTranslatef(0.4f, 1.4f, 0.3f);
    glRotatef(45.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(-60.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* rightArm = gluNewQuadric();
    gluCylinder(rightArm, 0.08f, 0.06f, 0.5f, 8, 1);
    gluDeleteQuadric(rightArm);
    
    // Hand with spoon
    glTranslatef(0.0f, 0.0f, 0.5f);
    GLUquadric* hand = gluNewQuadric();
    gluSphere(hand, 0.07f, 8, 8);
    gluDeleteQuadric(hand);
    
    // Spoon
    glColor3f(0.8f, 0.8f, 0.8f); // Silver
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.1f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* spoonHandle = gluNewQuadric();
    gluCylinder(spoonHandle, 0.02f, 0.02f, 0.3f, 6, 1);
    gluDeleteQuadric(spoonHandle);
    
    // Spoon bowl
    glTranslatef(0.0f, 0.0f, 0.3f);
    glScalef(1.5f, 1.0f, 0.5f);
    GLUquadric* spoonBowl = gluNewQuadric();
    gluSphere(spoonBowl, 0.06f, 8, 8);
    gluDeleteQuadric(spoonBowl);
    glPopMatrix();
    
    glPopMatrix(); // End right arm
    
    // === CHILD ===
    glPushMatrix();
    glTranslatef(-0.3f, 1.3f, 0.4f); // On mother's lap
    
    // Child's body (smaller)
    glColor3f(0.95f, 0.75f, 0.65f); // Lighter skin tone
    glPushMatrix();
    glScalef(0.4f, 0.5f, 0.3f);
    GLUquadric* childBody = gluNewQuadric();
    gluSphere(childBody, 0.3f, 10, 10);
    gluDeleteQuadric(childBody);
    glPopMatrix();
    
    // Child's head
    glPushMatrix();
    glTranslatef(0.0f, 0.35f, 0.0f);
    GLUquadric* childHead = gluNewQuadric();
    gluSphere(childHead, 0.15f, 10, 10);
    gluDeleteQuadric(childHead);
    glPopMatrix();
    
    // Child's hair (light brown)
    glColor3f(0.5f, 0.4f, 0.3f);
    glPushMatrix();
    glTranslatef(0.0f, 0.4f, 0.0f);
    glScalef(1.1f, 0.7f, 1.1f);
    GLUquadric* childHair = gluNewQuadric();
    gluSphere(childHair, 0.15f, 10, 10);
    gluDeleteQuadric(childHair);
    glPopMatrix();
    
    // Child's eyes (closed/happy)
    glColor3f(0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(-0.05f, 0.37f, 0.13f);
    glScalef(1.5f, 0.3f, 1.0f);
    GLUquadric* childEye1 = gluNewQuadric();
    gluSphere(childEye1, 0.015f, 4, 4);
    gluDeleteQuadric(childEye1);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.05f, 0.37f, 0.13f);
    glScalef(1.5f, 0.3f, 1.0f);
    GLUquadric* childEye2 = gluNewQuadric();
    gluSphere(childEye2, 0.015f, 4, 4);
    gluDeleteQuadric(childEye2);
    glPopMatrix();
    
    // Child's mouth (open for food)
    glColor3f(0.9f, 0.4f, 0.4f);
    glPushMatrix();
    glTranslatef(0.0f, 0.32f, 0.14f);
    GLUquadric* childMouth = gluNewQuadric();
    gluSphere(childMouth, 0.03f, 6, 6);
    gluDeleteQuadric(childMouth);
    glPopMatrix();
    
    // Child's clothing (yellow)
    glColor3f(1.0f, 0.9f, 0.3f);
    glPushMatrix();
    glScalef(0.42f, 0.52f, 0.32f);
    GLUquadric* childClothes = gluNewQuadric();
    gluSphere(childClothes, 0.3f, 10, 10);
    gluDeleteQuadric(childClothes);
    glPopMatrix();
    
    // Bib (white with pattern)
    glColor3f(0.95f, 0.95f, 1.0f); // Light blue-white
    glPushMatrix();
    glTranslatef(0.0f, 0.15f, 0.15f);
    glScalef(0.35f, 0.4f, 0.1f);
    GLUquadric* bib = gluNewQuadric();
    gluSphere(bib, 0.3f, 10, 10);
    gluDeleteQuadric(bib);
    glPopMatrix();
    
    // Bib pattern (small dots)
    glColor3f(1.0f, 0.7f, 0.8f); // Pink dots
    for (int i = 0; i < 3; i++) {
        glPushMatrix();
        glTranslatef(-0.04f + i * 0.04f, 0.12f + (i % 2) * 0.03f, 0.16f);
        GLUquadric* dot = gluNewQuadric();
        gluSphere(dot, 0.01f, 6, 6);
        gluDeleteQuadric(dot);
        glPopMatrix();
    }
    
    // Child's arms (small)
    glColor3f(0.95f, 0.75f, 0.65f);
    // Left arm
    glPushMatrix();
    glTranslatef(-0.12f, 0.1f, 0.0f);
    glRotatef(-30.0f, 0.0f, 0.0f, 1.0f);
    GLUquadric* childArmL = gluNewQuadric();
    gluCylinder(childArmL, 0.04f, 0.03f, 0.2f, 6, 1);
    gluDeleteQuadric(childArmL);
    glPopMatrix();
    
    // Right arm
    glPushMatrix();
    glTranslatef(0.12f, 0.1f, 0.0f);
    glRotatef(30.0f, 0.0f, 0.0f, 1.0f);
    GLUquadric* childArmR = gluNewQuadric();
    gluCylinder(childArmR, 0.04f, 0.03f, 0.2f, 6, 1);
    gluDeleteQuadric(childArmR);
    glPopMatrix();
    
    // Child's legs (dangling)
    // Left leg
    glPushMatrix();
    glTranslatef(-0.08f, -0.15f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* childLegL = gluNewQuadric();
    gluCylinder(childLegL, 0.04f, 0.03f, 0.25f, 6, 1);
    gluDeleteQuadric(childLegL);
    // Left shoe
    glTranslatef(0.0f, 0.0f, 0.25f);
    glColor3f(0.8f, 0.2f, 0.2f); // Red shoe
    GLUquadric* shoeL = gluNewQuadric();
    gluSphere(shoeL, 0.05f, 8, 8);
    gluDeleteQuadric(shoeL);
    glPopMatrix();
    
    // Right leg
    glColor3f(0.95f, 0.75f, 0.65f);
    glPushMatrix();
    glTranslatef(0.08f, -0.15f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* childLegR = gluNewQuadric();
    gluCylinder(childLegR, 0.04f, 0.03f, 0.25f, 6, 1);
    gluDeleteQuadric(childLegR);
    // Right shoe
    glTranslatef(0.0f, 0.0f, 0.25f);
    glColor3f(0.8f, 0.2f, 0.2f); // Red shoe
    GLUquadric* shoeR = gluNewQuadric();
    gluSphere(shoeR, 0.05f, 8, 8);
    gluDeleteQuadric(shoeR);
    glPopMatrix();
    
    glPopMatrix(); // End child
    
    // === FOOD BOWL ===
    glPushMatrix();
    glTranslatef(0.6f, 1.0f, 0.3f); // On small table/surface
    
    // Bowl base/bottom
    glColor3f(0.85f, 0.85f, 0.9f); // Slightly darker white
    GLUquadric* bowlBase = gluNewQuadric();
    gluQuadricNormals(bowlBase, GLU_SMOOTH);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(bowlBase, 0.0f, 0.1f, 12, 1);
    glPopMatrix();
    gluDeleteQuadric(bowlBase);
    
    // Bowl
    glColor3f(0.9f, 0.9f, 0.95f); // White bowl
    GLUquadric* bowl = gluNewQuadric();
    gluQuadricNormals(bowl, GLU_SMOOTH);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(bowl, 0.15f, 0.1f, 0.12f, 16, 1);
    gluDeleteQuadric(bowl);
    
    // Food in bowl (orange - like porridge)
    glColor3f(0.9f, 0.7f, 0.4f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.1f);
    glScalef(1.0f, 1.0f, 0.3f);
    GLUquadric* food = gluNewQuadric();
    gluSphere(food, 0.12f, 12, 12);
    gluDeleteQuadric(food);
    glPopMatrix();
    
    glPopMatrix(); // End bowl
    
    // === NAPKIN ON TABLE ===
    glColor3f(0.95f, 0.95f, 0.98f); // White napkin
    glPushMatrix();
    glTranslatef(0.3f, 1.01f, 0.4f);
    glRotatef(-15.0f, 0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-0.1f, 0.0f, -0.1f);
    glVertex3f(0.1f, 0.0f, -0.1f);
    glVertex3f(0.1f, 0.0f, 0.1f);
    glVertex3f(-0.1f, 0.0f, 0.1f);
    glEnd();
    glPopMatrix();
    
    glPopMatrix(); // End scene position
    
    glDisable(GL_COLOR_MATERIAL);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    glPopAttrib();
}