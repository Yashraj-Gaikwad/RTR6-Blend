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
float scene2_cameraRadius = 50.0f; // Distance from house
float scene2_cameraHeight = 5.0f;  // Camera height above ground

GLuint scene2_moonTextureID;   // OpenGL texture ID for moon texture
float moonX = 0.0f, moonY = 35.0f, moonZ = -50.0f; // Moon position in scene (moved closer and lower)
float moonRadius = 8.0f; // Radius of moon sphere

static GLuint wallTextureID = 0; // Global scope, initialized to 0 before texture is loaded
    static GLuint roofTextureID = 0;
    static GLuint chimneyTextureID = 0;

    // Global texture ID

void scene2_drawMoon();
void scene2_updateCameraAnimation(float deltaTime);
float scene2_smoothStep(float t);

int initialize_scene_2(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);

    // Define desired spawn area ranges
    static float x_min = -50.0f;
    static float x_max =  50.0f;
    static float z_min = -50.0f;
    static float z_max =  50.0f;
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
    //initFadeEffect();
    //startFadeIn(0.02f); // Start with fade in effect
    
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
    
    // --- Draw the Complex House ---
    glPushMatrix(); // Save the current (camera) matrix

        // **********************************************
        // NEW: Apply a uniform scaling factor to the entire house
        float houseGlobalScale = 1.5f; // Increase this value to make the house even larger
        glScalef(houseGlobalScale, houseGlobalScale, houseGlobalScale);
        // **********************************************

        // All the house drawing calls remain the same, but their output
        // will now be scaled up by 'houseGlobalScale'
        DrawMainWalls();
        DrawPitchedRoofSection(10.0f, 10.0f, 3.0f, 6.0f, 0.0f); // Main roof
        DrawChimney();
        DrawDoorWithFrame();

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
    //renderFadeEffect();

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

    // Draw glass pane with subtle color variation and lighting
    glColor3f(0.7f, 0.8f, 0.9f); // Light blue for glass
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
    scene2_updateCameraAnimation(0.016f); // Assuming ~60 FPS (16ms per frame)
    
    // Update fade effect
    //updateFadeEffect();
    
    updateRain(0.16f);

    grassAnimationAngle += 0.05f;
    if (grassAnimationAngle > 360.0f)
        grassAnimationAngle -= 360.0f;

    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_SCENE_THREE - 1.0f && !isFadingOut && !fadeOutComplete) {
        //startFadeOut(0.02f);
    }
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

    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
}