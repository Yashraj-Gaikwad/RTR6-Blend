/*
SOLAR SYSTEM
*/

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Project common headers (Win32, OpenGL, globals)
#include "../common.h"
#include <gl/GL.h>

#define _USE_MATH_DEFINES
#define GL_CLAMP_TO_EDGE 0x812F

#include <math.h> // ensure included for sinf, cosf and M_PI
#include <time.h>

#include <GL/gl.h>
#include <GL/glu.h>

// Scene-specific camera settings
float scene9_cameraX = 0.0f;
float scene9_cameraY = 3.0f;
float scene9_cameraZ = 20.0f;
float scene9_lookAtX = 0.0f;
float scene9_lookAtY = 0.5f;
float scene9_lookAtZ = 0.0f;
float scene9_yaw = 0.0f;
float scene9_pitch = -20.0f; // Looking down at the table

// Camera animation variables for scene 9
float scene9_cameraAnimationTime = 0.0f;
float scene9_animationDuration = 50.0f; // 20 seconds for solar system journey
bool scene9_animationComplete = false;

// Assuming a global quadric created somewhere as:
// GLUquadricObj* quadric = gluNewQuadric();

extern GLUquadricObj* quadric;

// Globals for rotation angles (orbit and rotation)
float orbitAngles[9] = {0};    // Orbital position of sun+8 planets
float rotationAngles[9] = {0}; // Rotations around planet own axis

// Some example scales (not to scale!)
float planetRadius[10] = { 2.0, 0.4, 0.9, 0.95, 0.5, 1.1, 2.5, 2.0, 1.95, 0.2 }; // sun,mer,ven,ear,mar,jup,sat,ura,nep
 float orbitRadius[9] = { 0.0f, 7.5f, 10.5f, 15.0f, 21.0f, 30.0f, 40.5f, 48.0f, 57.0f };
// Corresponding to: sun, mercury, venus, earth, mars, jupiter, saturn, uranus, neptune
// distances from sun center

float orbitSpeeds[9] = { 0, 4.74f, 3.5f, 2.98f, 2.4f, 1.31f, 0.97f, 0.68f, 0.54f };  // arbitrary for visualization
float rotationSpeeds[9] = { 14, 10, 8, 7, 6, 12, 9, 7, 6 }; // day rotation speeds

// Textures for sun + planets (load textures and assign GLuint here)
GLuint planetTextures[9];
GLuint scene9_moonTextureID;
GLuint scene9_ringTextureID;

int moonIndex = 9;           // assuming 9 is the index for the moon in your arrays
float moonOrbitRadius = 1.5f; // some radius for moon orbit distance, adjust as needed

float sunPulseAngle = 0.0f; // Incremental angle to animate pulse

void drawPlanet(int planetIndex);
void updateSolarSystem();
void drawRing(GLfloat innerRadius, GLfloat outerRadius, int numSegments, GLuint ringTexture);
void initializePlanets();
void scene9_updateCameraAnimation(float deltaTime);
float scene9_smoothStep(float t);

int initialize_scene_9(void)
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
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Initialize camera animation
    scene9_cameraAnimationTime = 0.0f;
    scene9_animationComplete = false;
    
    // Set scene-specific camera settings to initial animation position (start at Earth)
    scene9_cameraX = orbitRadius[3];  // Earth's orbit radius
    scene9_cameraY = 2.0f;
    scene9_cameraZ = orbitRadius[3] + 3.0f;  // Slightly behind Earth
    cameraX = scene9_cameraX;
    cameraY = scene9_cameraY;
    cameraZ = scene9_cameraZ;
    lookAtX = scene9_lookAtX;
    lookAtY = scene9_lookAtY;
    lookAtZ = scene9_lookAtZ;
    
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

    if (loadPNGTexture("assests\\textures\\moon.png", &scene9_moonTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for moon texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\sun.png", &planetTextures[0]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for sun texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\mercury.png", &planetTextures[1]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for mercury texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\venus.png", &planetTextures[2]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for venus texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\earth.jpg", &planetTextures[3]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for earth texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\mars.png", &planetTextures[4]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for mars texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\jupiter.png", &planetTextures[5]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for jupiter texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\saturn.png", &planetTextures[6]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for saturn texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\uranus.png", &planetTextures[7]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for uranus texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\neptune.png", &planetTextures[8]) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for neptune texture\n");
        return (-11);
    }

    if (loadPNGTexture("assests\\textures\\rings.png", &scene9_ringTextureID) == FALSE)
    {
        fprintf(gpFile, "LoadGLTexture Failed for rings texture\n");
        return (-11);
    }

    glEnable(GL_AUTO_NORMAL);	// gives normals automatically
	glEnable(GL_NORMALIZE);
	//glEnable(GL_COLOR_MATERIAL);
    //glEnable(GL_BLEND);
    //glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    initializePlanets();
    
    // Assuming you created 'quadric' with gluNewQuadric somewhere in init
    gluQuadricTexture(quadric, GL_TRUE);
    gluQuadricNormals(quadric, GLU_SMOOTH);

    return (0);
}

void display_scene_9(void)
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
    cameraX = scene9_cameraX;
    cameraY = scene9_cameraY;
    cameraZ = scene9_cameraZ;
    lookAtX = scene9_lookAtX;
    lookAtY = scene9_lookAtY;
    lookAtZ = scene9_lookAtZ;
    
    // Setup lighting for this scene
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);  // Main light for this scene
    
    //glDisable(GL_COLOR_MATERIAL);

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
    
    // Scene-specific lighting properties
    GLfloat scene9_light_ambient[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    GLfloat scene9_light_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // White light
    GLfloat scene9_light_position[] = { 0.0f, 0.0f, 0.0f, 1.0f }; // Sun at origin
    //GLfloat scene9_light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // Subtle specular

    // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, scene9_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, scene9_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, scene9_light_diffuse);
    //glLightfv(GL_LIGHT0, GL_SPECULAR, scene9_light_specular);
    
    drawPlanet(0); // Sun

    // Draw all other planets
    for (int i = 1; i < 9; i++)
        drawPlanet(i);

    // Draw animated glowing corona as a translucent sphere
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f); // Sun center

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    // Pulsate scale of glow
    float glowScale = 1.05f;
    //glColor4f(1.5f, 0.9f, 0.0f, 0.5f); // Yellowish glow with alpha

    // Use your existing quadric object for sphere
    //gluQuadricDrawStyle(quadric, GLU_FILL);
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_FALSE);

    // Draw sphere slightly larger than the Sun radius, scaled by glowScale
    //gluSphere(quadric, planetRadius[0] * glowScale, 50, 50);

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    // Assume sunRenderTexture is the texture where your sun was rendered

    // Enable blending for glow accumulation
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, planetTextures[0]);

    int num_blur_passes = 5;

    for (int i = 0; i < num_blur_passes; ++i) {
        float scale = 1.1f + i * 0.05f; // gradually increase size
        float alpha = 0.3f / (i + 1);   // decrease alpha
        
        glColor4f(1.0f, 1.0f, 0.8f, alpha);
        
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f); // Sun center
        glScalef(scale, scale, scale);
        
        // Draw a textured quad or sphere here textured with sunRenderTexture
        // Draw the planet sphere with texture
        gluQuadricTexture(quadric, GL_TRUE);
        gluSphere(quadric, planetRadius[0], 100, 100);

        glPopMatrix();
    }
    glDisable(GL_BLEND);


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

void drawRing(GLfloat innerRadius, GLfloat outerRadius, int numSegments, GLuint ringTexture)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ringTexture);

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= numSegments; ++i) {
        float theta = 2.0f * M_PI * (float)i / (float)numSegments;
        float cosTheta = cosf(theta), sinTheta = sinf(theta);

        // Outer vertex
        glTexCoord2f(1.0f * i / numSegments, 1.0f);
        glVertex3f(outerRadius * cosTheta, 0.0f, outerRadius * sinTheta);

        // Inner vertex
        glTexCoord2f(1.0f * i / numSegments, 0.0f);
        glVertex3f(innerRadius * cosTheta, 0.0f, innerRadius * sinTheta);
    }
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

void initializePlanets() {
    srand((unsigned int)time(NULL)); // Seed the random number generator

    // Start sun at 0 (not orbiting), planets at random
    for (int i = 1; i < 9; ++i) {
        orbitAngles[i] = (float)(rand() % 360);
    }
    // Optionally, randomize moons etc. here as needed
}

void drawPlanet(int planetIndex)
{
    glPushMatrix();

    // Apply orbit rotation around the sun for all planets except the sun itself
    if (planetIndex != 0)
        glRotatef(orbitAngles[planetIndex], 0.0, 1.0, 0.0);

    // Translate planet to its orbit radius from the sun center
    glTranslatef(orbitRadius[planetIndex], 0.0, 0.0);

    // Apply planet rotation around its own axis
    glRotatef(rotationAngles[planetIndex], 0.0, 1.0, 0.0);

    // Enable texturing and bind the planet texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, planetTextures[planetIndex]);

    // Align poles vertically
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);

    // Set emission for the sun to make it glow
    if (planetIndex == 0)  // Sun
    {
        // Pulsing value between 0.5 and 1.0
        float intensity = 0.75f + 0.25f * sinf(sunPulseAngle);
        GLfloat emissionColor[] = {intensity, intensity * 0.9f, 0.0f, 1.0f}; // yellowish glow
        glMaterialfv(GL_FRONT, GL_EMISSION, emissionColor);
    }
    else  // Other planets no emission
    {
        GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    }

    // Draw the planet sphere with texture
    gluQuadricTexture(quadric, GL_TRUE);
    gluSphere(quadric, planetRadius[planetIndex], 100, 100);

    // Reset emission to default
    if (planetIndex == 0)
    {
        GLfloat noEmission[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    }
    
    // Draw atmospheric glow for planets with atmospheres (not Sun)
    if (planetIndex != 0)
    {
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glow
        glDepthMask(GL_FALSE); // Don't write to depth buffer
        
        // Define atmosphere colors for each planet
        float atmosphereColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        float atmosphereScale = 1.0f;
        float atmosphereIntensity = 0.0f;
        
        switch(planetIndex) {
            case 1: // Mercury - very thin atmosphere
                atmosphereColor[0] = 0.6f; // R
                atmosphereColor[1] = 0.5f; // G
                atmosphereColor[2] = 0.4f; // B
                atmosphereColor[3] = 0.05f; // Alpha (very subtle)
                atmosphereScale = 1.06f;
                atmosphereIntensity = 0.15f; // Very subtle
                break;
                
            case 2: // Venus - thick yellow/orange atmosphere
                atmosphereColor[0] = 1.0f;
                atmosphereColor[1] = 0.8f;
                atmosphereColor[2] = 0.3f;
                atmosphereColor[3] = 0.12f; // Reduced
                atmosphereScale = 1.12f;
                atmosphereIntensity = 0.25f; // Reduced
                break;
                
            case 3: // Earth - blue atmosphere
                atmosphereColor[0] = 0.3f;
                atmosphereColor[1] = 0.5f;
                atmosphereColor[2] = 1.0f;
                atmosphereColor[3] = 0.15f; // Reduced
                atmosphereScale = 1.1f;
                atmosphereIntensity = 0.3f; // Reduced
                break;
                
            case 4: // Mars - thin red/orange atmosphere
                atmosphereColor[0] = 0.9f;
                atmosphereColor[1] = 0.5f;
                atmosphereColor[2] = 0.3f;
                atmosphereColor[3] = 0.08f; // Reduced
                atmosphereScale = 1.06f;
                atmosphereIntensity = 0.18f; // Reduced
                break;
                
            case 5: // Jupiter - subtle orange/brown atmosphere
                atmosphereColor[0] = 0.9f;
                atmosphereColor[1] = 0.7f;
                atmosphereColor[2] = 0.5f;
                atmosphereColor[3] = 0.12f; // Reduced
                atmosphereScale = 1.08f;
                atmosphereIntensity = 0.25f; // Reduced
                break;
                
            case 6: // Saturn - yellow/beige atmosphere
                atmosphereColor[0] = 0.95f;
                atmosphereColor[1] = 0.85f;
                atmosphereColor[2] = 0.6f;
                atmosphereColor[3] = 0.1f; // Reduced
                atmosphereScale = 1.08f;
                atmosphereIntensity = 0.22f; // Reduced
                break;
                
            case 7: // Uranus - cyan/blue-green atmosphere
                atmosphereColor[0] = 0.4f;
                atmosphereColor[1] = 0.8f;
                atmosphereColor[2] = 0.9f;
                atmosphereColor[3] = 0.12f; // Reduced
                atmosphereScale = 1.08f;
                atmosphereIntensity = 0.25f; // Reduced
                break;
                
            case 8: // Neptune - deep blue atmosphere
                atmosphereColor[0] = 0.2f;
                atmosphereColor[1] = 0.4f;
                atmosphereColor[2] = 0.95f;
                atmosphereColor[3] = 0.12f; // Reduced
                atmosphereScale = 1.08f;
                atmosphereIntensity = 0.25f; // Reduced
                break;
        }
        
        // Draw multiple atmosphere layers for better glow effect
        if (atmosphereIntensity > 0.0f) {
            // Outer glow layer (largest, most transparent)
            glColor4f(atmosphereColor[0], atmosphereColor[1], atmosphereColor[2], 
                     atmosphereColor[3] * 0.3f);
            gluQuadricTexture(quadric, GL_FALSE);
            gluSphere(quadric, planetRadius[planetIndex] * atmosphereScale * 1.2f, 40, 40);
            
            // Middle glow layer
            glColor4f(atmosphereColor[0], atmosphereColor[1], atmosphereColor[2], 
                     atmosphereColor[3] * 0.5f);
            gluSphere(quadric, planetRadius[planetIndex] * atmosphereScale * 1.1f, 40, 40);
            
            // Inner glow layer (brightest)
            glColor4f(atmosphereColor[0], atmosphereColor[1], atmosphereColor[2], 
                     atmosphereColor[3] * atmosphereIntensity);
            gluSphere(quadric, planetRadius[planetIndex] * atmosphereScale, 40, 40);
        }
        
        glDepthMask(GL_TRUE); // Re-enable depth writing
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);
        
        // Reset color to white to prevent affecting subsequent objects
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    }

    // Draw Earth's moon
    if (planetIndex == 3)
    {
        glPushMatrix();

        // Moon's orbit rotation around Earth (assuming moonIndex and moonOrbitRadius are declared properly)
        glRotatef(orbitAngles[moonIndex], 0.0f, 1.0f, 0.0f);

        // Moon's distance from Earth
        glTranslatef(moonOrbitRadius, 0.0f, 0.0f);

        // Moon self rotation
        glRotatef(rotationAngles[moonIndex], 0.0f, 1.0f, 0.0f);

        // Reset color to white (remove any atmospheric glow color)
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        
        // Draw moon with texture
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, scene9_moonTextureID);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        
        // Enable texture coordinates for the quadric
        gluQuadricTexture(quadric, GL_TRUE);
        gluSphere(quadric, planetRadius[moonIndex], 30, 30);
        
        glDisable(GL_TEXTURE_2D);

        glPopMatrix();
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // Draw Saturn's rings static relative to its orbit position (no rotation)
    if (planetIndex == 6)
    {
        glPushMatrix();

        // Move to Saturn's orbit position only (no rotation)
        glRotatef(orbitAngles[planetIndex], 0.0f, 1.0f, 0.0f);
        glTranslatef(orbitRadius[planetIndex], 0.0f, 0.0f);

        // Align and tilt rings
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(27.0f, 0.0f, 0.0f, 1.0f); // axial tilt

        float saturnRadius = planetRadius[6];
        float inner = 1.3f * saturnRadius;
        float outer = 2.3f * saturnRadius;
        int numSegments = 100;

        drawRing(inner, outer, numSegments, scene9_ringTextureID);

        glPopMatrix();
    }
}
    
void updateSolarSystem()
{
    float speedFactor = 0.01f;  // 10% of original speed

    for (int i = 0; i < 9; ++i)
    {
        orbitAngles[i] += orbitSpeeds[i] * speedFactor;
        if (orbitAngles[i] >= 360.0f) orbitAngles[i] -= 360.0f;

        rotationAngles[i] += rotationSpeeds[i] * speedFactor;
        if (rotationAngles[i] >= 360.0f) rotationAngles[i] -= 360.0f;
    }
    
}

// Smooth step function for camera easing
float scene9_smoothStep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

// Camera animation function for solar system journey
void scene9_updateCameraAnimation(float deltaTime) {
    if (scene9_animationComplete) return;
    
    scene9_cameraAnimationTime += deltaTime;
    float t = scene9_cameraAnimationTime / scene9_animationDuration;
    
    if (t >= 1.0f) {
        t = 1.0f;
        scene9_animationComplete = true;
    }
    
    // Apply smooth easing for entire animation
    float smoothT = scene9_smoothStep(t);
    
    // Smooth circular path around the solar system
    // Camera travels in a spiral from inner to outer solar system
    
    // Define the spiral parameters
    float startRadius = 12.0f;  // Start near Earth
    float endRadius = 50.0f;    // End beyond Neptune
    float currentRadius = startRadius + (endRadius - startRadius) * smoothT;
    
    // Camera height - rises and falls for dynamic view
    float heightCurve = sinf(smoothT * M_PI);  // 0 -> 1 -> 0 curve
    scene9_cameraY = 5.0f + heightCurve * 15.0f;  // Varies from 5 to 20
    
    // Circular motion around solar system (1.5 full rotations)
    float angle = smoothT * 1.5f * 2.0f * M_PI;  // 1.5 rotations (540 degrees)
    
    scene9_cameraX = currentRadius * cosf(angle);
    scene9_cameraZ = currentRadius * sinf(angle);
    
    // Dynamic look-at based on position in animation
    if (t < 0.15f) {
        // Look at Earth at start
        float earthAngle = orbitAngles[3] * M_PI / 180.0f;
        scene9_lookAtX = orbitRadius[3] * cosf(earthAngle);
        scene9_lookAtY = 0.0f;
        scene9_lookAtZ = orbitRadius[3] * sinf(earthAngle);
    }
    else if (t < 0.35f) {
        // Transition to looking at Sun
        float blendT = (t - 0.15f) / 0.2f;
        float smooth = scene9_smoothStep(blendT);
        
        float earthAngle = orbitAngles[3] * M_PI / 180.0f;
        float earthX = orbitRadius[3] * cosf(earthAngle);
        float earthZ = orbitRadius[3] * sinf(earthAngle);
        
        scene9_lookAtX = earthX * (1.0f - smooth);
        scene9_lookAtY = 0.0f;
        scene9_lookAtZ = earthZ * (1.0f - smooth);
    }
    else {
        // Final phase - look back at entire solar system (Sun)
        scene9_lookAtX = 0.0f;
        scene9_lookAtY = 0.0f;
        scene9_lookAtZ = 0.0f;
    }
    
    // Update global camera position
    cameraX = scene9_cameraX;
    cameraY = scene9_cameraY;
    cameraZ = scene9_cameraZ;
    lookAtX = scene9_lookAtX;
    lookAtY = scene9_lookAtY;
    lookAtZ = scene9_lookAtZ;
}

void update_scene_9(void)
{
    // Update fade effect
    //updateFadeEffect();

    // Update camera animation for solar system journey
    scene9_updateCameraAnimation(0.016f); // Assuming ~60 FPS (16ms per frame)

    updateSolarSystem();
    
    //sunPulseAngle += 0.01f; // adjust speed as desired
    if (sunPulseAngle > 2 * M_PI) {
        sunPulseAngle -= 2 * M_PI;
    }

    // Fade out removed - only fade in at scene start
}

void uninitialize_scene_9(void)
{
    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
}