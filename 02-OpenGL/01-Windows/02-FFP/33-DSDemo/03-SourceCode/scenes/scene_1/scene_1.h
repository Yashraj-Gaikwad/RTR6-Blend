#pragma once

#include "../common.h"
#include "../../OGL_main.h"

// OpenGl related header file
#include <gl/GL.h>
#include <gl/GLU.h>

int initialize_scene_1(void);
void display_scene_1(void);
void update_scene_1(void);
void uninitialize_scene_1(void);

typedef struct {
    float x, y, z;
} Lantern;


void generateTerrain();
void calculateAveragedNormals();
static float fade(float t);
static float lerp(float t, float a, float b);
static float grad(int hash, float x, float y);
void initPerlinNoise();
float perlinNoise2D(float x, float y);
void generateTerrain();
BOOL loadPNGTexture(const char* filename, GLuint* out_textureID);
void setupFog();
void initRain();
void updateRain(float deltaTime);
void drawRain();
void drawTree(float x, float y, float z);
void drawTrees();
void drawRock(float x, float y, float z, float scale);
void drawVegetation(float cameraAngleY);
void generateGrassPositions();
void generateBushPositions();
void generateRockPositions();
void drawLantern(float x, float y, float z);
void drawBush(float x, float y, float z, float radius);
void drawGrassTuft(float x, float y, float z, float size, float cameraAngleY);
void initializeLanternPositions();
void generateLanterns(int numLanterns, Lantern positions[]);
void setupLanternLights();
void drawLanterns(Lantern positions[], int count);
void drawCylinder(float radius, float height);
void drawCube(float s);
void drawCone(float baseRadius, float height);
void drawPineTree(float x, float y, float z);
