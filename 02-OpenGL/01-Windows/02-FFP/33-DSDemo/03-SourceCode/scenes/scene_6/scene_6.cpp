/*
OCeans
*/

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"

#define _USE_MATH_DEFINES

#include <math.h> // ensure included for sinf, cosf and M_PI

#include <GL/gl.h>
#include <GL/glu.h>

// --- Constants ---
#define GRID_SIZE_X 200             // Increased grid size for more detail
#define GRID_SIZE_Z 200             // Increased grid size for more detail
#define MESH_SPACING 0.5f           // Reduced spacing for more vertices per area

// Wave parameters (adjust these for different wave effects)
#define NUM_WAVE_COMPONENTS 5       // Number of sine waves to combine for complexity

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


// Global quadric object for drawing spheres
extern GLUquadricObj* quadric;
//extern GLuint moonTextureID;

GLuint scene6_moonTextureID;   // OpenGL texture ID for moon texture
float scene6_moonX = 0.0f, scene6_moonY = 50.0f, scene6_moonZ = -80.0f; // Moon position in scene
float scene6_moonRadius = 10.0f; // Radius of moon sphere

// Scene-specific lighting properties - Spotlight setup
GLfloat scene6_light_position[] = {0.0f, 80.0f, 0.0f, 1.0f};    // Spotlight position above center of ocean
GLfloat scene6_light_direction[] = {0.0f, -1.0f, 0.0f};         // Pointing straight down
GLfloat scene6_light_ambient[]  = {0.05f, 0.05f, 0.1f, 1.0f};  // Very dim ambient light
GLfloat scene6_light_diffuse[]  = {0.8f, 0.8f, 1.0f, 1.0f};    // Bright bluish diffuse light
GLfloat scene6_light_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};    // Bright white specular highlights
GLfloat scene6_spotlight_cutoff = 30.0f;                        // Spotlight cone angle (degrees)
GLfloat scene6_spotlight_exponent = 10.0f;                      // Spotlight concentration

// Scene-specific camera settings
float scene6_cameraX = 0.0f;
float scene6_cameraY = 5.0f;            // Camera's Y position in world space (initial height above ocean)
float scene6_cameraZ = 55.0f;           // Camera's Z position in world space
float scene6_lookAtX = 0.0f;
float scene6_lookAtY = 5.0f;
float scene6_lookAtZ = 0.0f;
float scene6_yaw = 0.0f;
float scene6_pitch = 0.0f;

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
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, scene6_light_direction);
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, scene6_spotlight_cutoff);
    glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, scene6_spotlight_exponent);
    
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
    
    // Set scene-specific camera settings
    cameraX = scene6_cameraX;
    cameraY = scene6_cameraY;
    cameraZ = scene6_cameraZ;
    lookAtX = scene6_lookAtX;
    lookAtY = scene6_lookAtY;
    lookAtZ = scene6_lookAtZ;
    
    // Initialize fade effect for this scene
    //initFadeEffect();
    //startFadeIn(0.02f); // Start with fade in effect

    glEnable(GL_TEXTURE_2D);

    // Enable blending for transparency
    glEnable(GL_BLEND);
    // Set blend function for normal alpha blending
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// Enable FFP Lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE); // Recalculate normals to unit length after scaling/transforms

    glEnable(GL_LIGHT0); // Enable light source 0
    //glEnable(GL_COLOR_MATERIAL); // Allow glColor to set material properties

    // Define water material properties - brighter for better visibility
	GLfloat water_ambient[] = { 0.1f, 0.2f, 0.3f, 1.0f }; // Brighter blue ambient
	GLfloat water_diffuse[] = { 0.3f, 0.5f, 0.8f, 0.8f }; // Blue diffuse, semi-transparent
	GLfloat water_specular[] = { 0.9f, 0.9f, 1.0f, 1.0f }; // Bright specular for reflections
	GLfloat water_shininess[] = { 80.0f }; // High shininess for water
	GLfloat water_emission[] = { 0.0f, 0.0f, 0.0f, 1.0f}; // No emission

	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, water_ambient);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, water_diffuse);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, water_specular);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, water_shininess);
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, water_emission);

	// Setup the properties for multiple wave components
    setupWaveComponents();
    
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
    
    // Set up spotlight parameters for focused illumination
    glLightfv(GL_LIGHT0, GL_POSITION, scene6_light_position);
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, scene6_light_direction);
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, scene6_spotlight_cutoff);
    glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, scene6_spotlight_exponent);
    
    // Set light colors
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene6_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene6_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, scene6_light_specular);
    
    // Set attenuation for distance falloff
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.01f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0001f);
    
    // Enable color material for proper lighting interaction
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, scene6_waterTextureID); // Bind your ocean texture
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	
    // --- Render Ocean Mesh ---
    // Set ocean color and transparency - brighter for better visibility
    glColor4f(0.2f, 0.5f, 0.9f, 0.8f); // Brighter blue, semi-transparent

    // Iterate through the grid to draw quads (or triangle strips)
    for (int i = 0; i < GRID_SIZE_X - 1; i++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j < GRID_SIZE_Z; j++) {
            // Vertex (i, j)
            glNormal3f(oceanMesh[i][j].nx, oceanMesh[i][j].ny, oceanMesh[i][j].nz);
            glTexCoord2f(oceanMesh[i][j].tx, oceanMesh[i][j].ty); // ADDED: Texture Coordinates for this vertex
            glVertex3f(oceanMesh[i][j].x, oceanMesh[i][j].y, oceanMesh[i][j].z);

            // Vertex (i+1, j)
            glNormal3f(oceanMesh[i+1][j].nx, oceanMesh[i+1][j].ny, oceanMesh[i+1][j].nz);
            glTexCoord2f(oceanMesh[i+1][j].tx, oceanMesh[i+1][j].ty); // ADDED: Texture Coordinates for this vertex
            glVertex3f(oceanMesh[i+1][j].x, oceanMesh[i+1][j].y, oceanMesh[i+1][j].z);
        }
        glEnd();
    }

    // --- Cleanup after Texturing ---
    glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture
    glDisable(GL_TEXTURE_2D);         // Disable 2D Texturing

    // Ensure lighting is enabled for moon
    glEnable(GL_LIGHTING);
    scene6_drawMoon();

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
    //renderFadeEffect();

    glPopAttrib();

}

void scene6_drawMoon()
{
    float moonX = 0.0f, moonY = 30.0f, moonZ = -50.0f; // Moon position in scene (closer and lower)
    float moonRadius = 8.0f; // Radius of moon sphere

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
    glEnable(GL_COLOR_MATERIAL);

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
    glEnable(GL_COLOR_MATERIAL);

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

void update_scene_6(void)
{

    // Update fade effect
    //updateFadeEffect();
    
    updateOceanWaves(); // Update wave positions and normals
	
	// Update animation time for next frame
    waveAnimationTime += 2.0f; // Adjust this value to change wave speed
	
    updateRain(0.16f);

    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_SCENE_SEVEN - 1.0f && !isFadingOut) {
        //startFadeOut(0.02f);
    }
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