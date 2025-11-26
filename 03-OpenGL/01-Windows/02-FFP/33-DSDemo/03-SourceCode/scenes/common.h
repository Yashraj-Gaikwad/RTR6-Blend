#pragma once

#define UNICODE
#define _USE_MATH_DEFINES

#include<Windows.h>
#include<stdio.h>
#include<stdlib.h>
#include<math.h>

#include<gl/GL.h>
#include<gl/GLU.h>

#include "../OGL_main.h"

#define GL_CLAMP_TO_EDGE 0x812F

extern HWND ghwnd;

// scene sequence
enum SCENE{
    SCENE_OPENING = 0,
    SCENE_ONE,
    SCENE_TWO,
    SCENE_THREE,
    SCENE_FOUR,
    SCENE_FIVE,
    SCENE_SIX,
    SCENE_SEVEN,
    SCENE_EIGHT,
    SCENE_NINE,
    SCENE_TEN,
    SCENE_END_CREDITS

};
// variable declaraiton
extern int selectedScene;
extern float ELLAPSED_TIME;

#define START_TIME_OPENING 0.0f
#define START_TIME_SCENE_ONE 15.0f
#define START_TIME_SCENE_TWO 55.0f
#define START_TIME_SCENE_THREE 75.0f
#define START_TIME_SCENE_FOUR 115.0f
#define START_TIME_SCENE_FIVE 135.0f
#define START_TIME_SCENE_SIX 155.0f
#define START_TIME_SCENE_SEVEN 175.0f
#define START_TIME_SCENE_EIGHT 205.0f
#define START_TIME_SCENE_NINE 255.0f
#define START_TIME_SCENE_TEN 275.0f
#define START_TIME_END_CREDITS 295.0f

extern FILE *gpFile;
// global function declaration
BOOL loadGLTexture(GLuint *texture, TCHAR imageResourceID[]);
BOOL loadGLPngTexture(GLuint *texture, const char *imagePath);
// Convenience alias to match existing scene code (path first)
BOOL loadPNGTexture(const char *imagePath, GLuint *texture);

// Shared camera and input state
extern float cameraX, cameraY, cameraZ;
extern float lookAtX, lookAtY, lookAtZ;
extern float yaw, pitch;      // in degrees
extern float move_speed;      // camera movement speed per keypress

extern GLUquadricObj* quadric;
extern GLfloat white[4];
extern GLuint moonTextureID;

extern float moonColor[4];

// Fade effect variables and functions
extern float fadeAlpha;       // Current fade alpha value (0.0 = transparent, 1.0 = opaque)
extern bool isFadingIn;       // True when fading in, false when fading out
extern bool isFadingOut;      // True when fading out, false when fading in
extern float fadeSpeed;       // Speed of the fade effect (alpha change per update)
extern bool fadeEnabled;      // Whether fade effect is enabled
extern bool fadeInComplete;   // Flag to track if fade in is complete
extern bool fadeOutComplete;  // Flag to track if fade out is complete

extern GLuint g_skybox_texture_front;
extern GLuint g_skybox_texture_back;
extern GLuint g_skybox_texture_left;
extern GLuint g_skybox_texture_right;
extern GLuint g_skybox_texture_top;
extern GLuint g_skybox_texture_bottom;

extern float grassAnimationAngle;

#define MAX_RAINDROPS 1000
#define NUM_GRASS_BLADES 20000
#define NUM_FLOWERS 4000

typedef struct RainDrop {
    float x;
    float y;
    float z;
    float speed;  // vertical speed
    float vx;     // horizontal x velocity (for wind)
    float vz;     // horizontal z velocity (for wind)
} RainDrop;

// Structure to hold each blade's random position and sway offset
typedef struct {
    float x, z;          // Ground plane positions
    float swayOffset;    // Phase offset for animation
} GrassBlade;

typedef struct {
    float x, z;
    float swayOffset;
    int colorType;       // 0-4 for different flower colors
} Flower;

extern RainDrop rainDrops[MAX_RAINDROPS];
extern GrassBlade grassField[NUM_GRASS_BLADES];
extern Flower flowerField[NUM_FLOWERS];

// Initialize fade effect system
void initFadeEffect(void);

// Start a fade in effect (from black to scene)
void startFadeIn(float speed = 0.02f);

// Start a fade out effect (from scene to black)
void startFadeOut(float speed = 0.02f);

// Update fade effect (call in update functions)
void updateFadeEffect(void);

// Render fade effect overlay (call at end of display functions)
void renderFadeEffect(void);

// Check if fade is complete
bool isFadeComplete(void);

void drawCube(void);
void drawMoon(void);
void loadMoonTexture();

void drawSkybox(float size, float camX, float camY, float camZ);

void drawRain();
void initRain();
void updateRain(float deltaTime);
void initGrassField();
void initFlowerField();
void drawGround();
void drawGrassField();
void drawGrassBlade();
void drawFlower();
void drawFlowerField();
void setupFog();
