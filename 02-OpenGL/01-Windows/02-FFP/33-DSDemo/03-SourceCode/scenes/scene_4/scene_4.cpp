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

GLuint scene4_moonTextureID;   // OpenGL texture ID for moon texture
float scene4_moonX = 0.0f, scene4_moonY = 30.0f, scene4_moonZ = 80.0f; // Moon position in scene
float scene4_moonRadius = 10.0f; // Radius of moon sphere

// Scene-specific lighting properties
GLfloat scene4_light_position[] = {scene4_moonX, scene4_moonY, scene4_moonZ, 1.0f};    // Directional light (w=0)
GLfloat scene4_light_ambient[]  = {0.1f, 0.1f, 0.15f, 1.0f};   // Brighter bluish ambient light
GLfloat scene4_light_diffuse[]  = {0.4f, 0.4f, 0.6f, 1.0f};    // Much brighter diffuse light
GLfloat scene4_light_specular[] = {0.6f, 0.6f, 0.7f, 1.0f};    // Bright specular highlights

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
    //initFadeEffect();
    //startFadeIn(0.02f); // Start with fade in effect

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

    setupFog();
    initRain();
    initGrassField();
    initFlowerField();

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
    
    // Enable color material to allow glColor3f to affect lighting
    //glEnable(GL_COLOR_MATERIAL);
    //glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    //glEnable(GL_NORMALIZE);
    
    // Ensure light parameters are set
    //glLightfv(GL_LIGHT0, GL_POSITION, scene4_light_position);
    //glLightfv(GL_LIGHT0, GL_AMBIENT, scene4_light_ambient);
    //glLightfv(GL_LIGHT0, GL_DIFFUSE, scene4_light_diffuse);
    //glLightfv(GL_LIGHT0, GL_SPECULAR, scene4_light_specular);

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
        //drawShadowBranch(branchLength, branchWidth, 1);
        //drawShadowTriangleLeaf();

        glEnable(GL_LIGHTING);
        glEnable(GL_COLOR_MATERIAL); // if you use it elsewhere
        
        glPopMatrix();

    // Re-enable lighting for house and other objects
    //glEnable(GL_LIGHTING);
    //glEnable(GL_LIGHT0);  // Main light for this scene
    
    // Enable color material to allow glColor3f to affect lighting
    //glEnable(GL_COLOR_MATERIAL);
    
    glColor3f(1.0f, 1.0f, 1.0f);
    scene4_drawMoon();
    
    // Disable texturing after textured objects
    glDisable(GL_TEXTURE_2D);
    //glBindTexture(GL_TEXTURE_2D, 0);
    
    drawGround();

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
    //renderFadeEffect();
    
    glPopAttrib();

}

void scene4_drawMoon()
{
    glEnable(GL_COLOR_MATERIAL);
    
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
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_COLOR_MATERIAL);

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

    int numRays = 10;
    float spreadAngle = 50.0f;
    float rayLength = scene4_moonRadius * 20.0f; // scale with radius

    for (int i = 0; i < numRays; i++) {
        glPushMatrix();
        float currentAngle = (i - numRays / 2) * (spreadAngle / numRays);
        glRotatef(currentAngle, 0, 0, 1);

        glColor4f(0.8f, 0.85f, 1.0f, 0.05f);  // Soft pale blue-white translucent

        GLUquadric* quad = gluNewQuadric();
        gluCylinder(quad, scene4_moonRadius * 0.6f, 1.0f, rayLength, 10, 1);
        gluDeleteQuadric(quad);

        glPopMatrix();
    }

    glPopMatrix();

glDisable(GL_BLEND);


    // Clean up quadric object
    gluDeleteQuadric(quad);
}

void drawTriangleLeaf(float size) {
    glBegin(GL_TRIANGLES);
    glVertex3f(0, 0, 0);
    glVertex3f(size / 2, size, 0);
    glVertex3f(size, 0, 0);
    glEnd();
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
        // Draw a leaf with fixed size, no rotation
        glPushMatrix();
        float leafSize = 0.8f; // fixed leaf size
        glColor3f(0.0f, 0.8f, 0.0f); // fixed green color
        drawTriangleLeaf(leafSize);
        glPopMatrix();
        return;
    }

    // Set branch color brown gradient (darker near trunk)
    float brownFactor = 1.0f - (depth / (float)maxDepth);
    glColor3f(0.4f * brownFactor, 0.2f * brownFactor, 0.0f);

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
    scene4_updateCameraAnimation(0.016f); // Assuming ~60 FPS (16ms per frame)
    
    // Update fade effect
    //updateFadeEffect();
    
    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_SCENE_FIVE - 1.0f && !isFadingOut && !fadeOutComplete) {
        //startFadeOut(0.02f);
    }

    if (!pauseGrowth) {
        growth += 0.001f;
        if (growth > 1.0f) growth = 1.0f;
    }
	
    updateRain(0.16f);

    grassAnimationAngle += 0.05f;
    if (grassAnimationAngle > 360.0f)
        grassAnimationAngle -= 360.0f;

    swayAngle += 0.05f;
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
