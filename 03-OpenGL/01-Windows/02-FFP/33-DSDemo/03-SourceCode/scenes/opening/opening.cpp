#include "opening.h"

//#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

//#define STB_TRUETYPE_IMPLEMENTATION
#include "../../external/stb_truetype.h"

// Scene-specific lighting properties
GLfloat opening_light_position[] = {0.0f, 5.0f, 5.0f, 1.0f};
GLfloat opening_light_ambient[]  = {0.4f, 0.4f, 0.4f, 1.0f}; // Bright ambient for title screen
GLfloat opening_light_diffuse[]  = {0.8f, 0.8f, 0.8f, 1.0f}; // Bright diffuse light
GLfloat opening_light_specular[] = {0.5f, 0.5f, 0.5f, 1.0f}; // Moderate specular

// Scene-specific camera settings
float opening_cameraX = 0.0f;
float opening_cameraY = 0.0f;
float opening_cameraZ = 5.0f;
float opening_lookAtX = 0.0f;
float opening_lookAtY = 0.0f;
float opening_lookAtZ = 0.0f;
float opening_yaw = 0.0f;
float opening_pitch = 0.0f;

GLuint texture_Ram_01;

// Font data for Windows CreateFont
GLuint openingFontBase = 0;

void init_font();
void render_text(float x, float y, const char* text);

void initFadeEffect();
void startFadeIn(float fadeTime);

int initialize_opening(void)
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
    
    // Setup lighting for this scene
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);  // Main light for this scene
    
    // Set up scene-specific lighting parameters
    glLightfv(GL_LIGHT0, GL_POSITION, opening_light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, opening_light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, opening_light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, opening_light_specular);
    
    // Store original camera settings (if we need to restore them later)
    float original_cameraX = cameraX;
    float original_cameraY = cameraY;
    float original_cameraZ = cameraZ;
    float original_lookAtX = lookAtX;
    float original_lookAtY = lookAtY;
    float original_lookAtZ = lookAtZ;
    
    // Set scene-specific camera settings
    cameraX = opening_cameraX;
    cameraY = opening_cameraY;
    cameraZ = opening_cameraZ;
    lookAtX = opening_lookAtX;
    lookAtY = opening_lookAtY;
    lookAtZ = opening_lookAtZ;
    
    // Initialize fade effect for this scene
    initFadeEffect();
    startFadeIn(0.02f); // Start with fade in effect
    
    // load textures
    // if (loadGLTexture(&texture_Ram_01, MAKEINTRESOURCE(IDBITMAP_TEXTURE_RAM_01)) == FALSE)
    // {
    //     fprintf(gpFile, "loadGLTexture() :Failed");
    //     return (-1);
    // }

    /*
    if (loadGLPngTexture(&texture_Ram_01, "./assests/texture/Ram_01.bmp") == FALSE)
    {
        fprintf(gpFile, "loadGLTexture() :Failed\n");
        return (-1);
    }
    */

    init_font();

    return 0;
}

void init_font() {
    // Create font display lists for text rendering using Windows CreateFont
    HDC hDC = wglGetCurrentDC();
    if (hDC) {
        openingFontBase = glGenLists(96);
        HFONT hFont = CreateFont(
            50,                        // Height (larger for bold appearance)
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
            wglUseFontBitmaps(hDC, 32, 96, openingFontBase);
            SelectObject(hDC, hOldFont);
            DeleteObject(hFont);
        }
    }
}

void render_text(float x, float y, const char* text) {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    
    // Set up orthographic projection for 2D text
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    
    // Get current window dimensions
    RECT rect;
    GetClientRect(ghwnd, &rect);
    float window_width = (float)rect.right;
    float window_height = (float)rect.bottom;
    
    glOrtho(0, window_width, window_height, 0, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Set text color to white
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Position the text
    glRasterPos2f(x, y);
    
    // Render text using font display lists
    if (openingFontBase > 0 && strlen(text) > 0) {
        glPushAttrib(GL_LIST_BIT);
        glListBase(openingFontBase - 32);
        glCallLists(strlen(text), GL_UNSIGNED_BYTE, text);
        glPopAttrib();
    }
    
    // Restore matrices
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void display_opening(void)
{
    float get_text_width(const char* text);
    
    // Store current global camera settings
    float temp_cameraX = cameraX;
    float temp_cameraY = cameraY;
    float temp_cameraZ = cameraZ;
    float temp_lookAtX = lookAtX;
    float temp_lookAtY = lookAtY;
    float temp_lookAtZ = lookAtZ;
    
    // Set scene-specific camera for rendering
    cameraX = opening_cameraX;
    cameraY = opening_cameraY;
    cameraZ = opening_cameraZ;
    lookAtX = opening_lookAtX;
    lookAtY = opening_lookAtY;
    lookAtZ = opening_lookAtZ;
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Use scene-specific camera settings
    gluLookAt(cameraX, cameraY, cameraZ,
              lookAtX, lookAtY, lookAtZ,
              0.0f, 1.0f, 0.0f);

    // Start fade out when approaching next scene
    if (ELLAPSED_TIME > START_TIME_SCENE_ONE - 1.0f && !isFadingOut) {
        startFadeOut(0.02f);
    }
    
    if (ELLAPSED_TIME > START_TIME_SCENE_ONE)
    {
        glBindTexture(GL_TEXTURE_2D, texture_Ram_01);
    }
    else
    {
        glBindTexture(GL_TEXTURE_2D, texture_Ram_01);
    }

    // Get current window dimensions
    RECT rect;
    GetClientRect(ghwnd, &rect);
    float window_width = (float)rect.right;
    float window_height = (float)rect.bottom;

    // --- Title Text ---
    const char* title_line1 = "ASTROMEDICOMP";
    const char* title_line2 = "Presents";
    const char* title_line3 = "Chandoma Chandoma Bhaglas Ka";
    const char* title_line4 = "By Blend Group";

    // Calculate text widths
    float width1 = get_text_width(title_line1);
    float width2 = get_text_width(title_line2);
    float width3 = get_text_width(title_line3);
    float width4 = get_text_width(title_line4);

    // Calculate base Y position to center the block of text vertically
    // Font height is 36 pixels for our CreateFont
    float font_height = 36.0f;
    float line_spacing = font_height * 0.2f; // 20% of font size for spacing
    float total_text_height = (font_height * 4) + (line_spacing * 3); // 4 lines, 3 spaces

    float start_y = (window_height / 2.0f) - (total_text_height / 2.0f);

    // Render each line, calculating its centered X position
    render_text(((window_width / 2.0f) - (width1 / 2.0f)) - 50.0f, start_y, title_line1);
    start_y += font_height + line_spacing;

    render_text((window_width / 2.0f) - (width2 / 2.0f), start_y, title_line2);
    start_y += font_height + line_spacing;

    render_text(((window_width / 2.0f) - (width3 / 2.0f)) + 50.0f, start_y, title_line3);
    start_y += font_height + line_spacing;

    render_text((window_width / 2.0f) - (width4 / 2.0f), start_y, title_line4);

    // --- Original Text (Optional, if you still want these) ---
    // You might remove these if you want only the movie title.
    //render_text(500, 200, "ASTROMEDICOMP");
    //render_text(600, 300, "Presents");
    //render_text(500, 400, "Chandoma Chandoma Bhaglas Ka");
    //render_text(600, 500, "By Blend Group");
    
    // Restore global camera settings after rendering this scene
    cameraX = temp_cameraX;
    cameraY = temp_cameraY;
    cameraZ = temp_cameraZ;
    lookAtX = temp_lookAtX;
    lookAtY = temp_lookAtY;
    lookAtZ = temp_lookAtZ;
    
    // Render fade effect overlay
    renderFadeEffect();
}

// Add this helper function somewhere accessible, e.g., above display()
float get_text_width(const char* text) {
    // Approximate text width calculation for Windows CreateFont
    // Each character is approximately 20 pixels wide for 36pt bold font
    float char_width = 20.0f;
    return strlen(text) * char_width;
}

void resize_opening(int width, int height)
{
    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }

    // Set the viewport
	// viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
	
	// Set Matrix Projection Mode
	glMatrixMode(GL_PROJECTION);
	
	// Set to Identity Matrix
	glLoadIdentity();
	
	// Do orthographic Projection
	// when users resizes window to maintain aspect ratio
	if(width <= height)
	{
		glOrtho(-100.0f, 	// left
				100.0f, 	// right
				(-100.0f * ((GLfloat)height/(GLfloat)width)),	// bottom
				(100.0f * ((GLfloat)height/(GLfloat)width)),	// top
				-100.0f,	// far
				100.0f);	// near
	}
	
	// width >= height
	else
	{
		glOrtho((-100.0f * ((GLfloat)width/(GLfloat)height)), 	// left
				(100.0f * ((GLfloat)width/(GLfloat)height)), 	// right
				-100.0f,	// bottom
				100.0f,	// top
				-100.0f,	// far
				100.0f);	// near
	}
	
}

void update_opening(void)
{
    // Update fade effect
    updateFadeEffect();
}

void uninitialize_opening(void)
{
    if(texture_Ram_01)
    {
        glDeleteTextures(1, &texture_Ram_01);
        texture_Ram_01 = 0;
    }

    // Reset lighting settings to prevent affecting other scenes
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHT3);
    
    // Re-enable color material for other scenes that might need it
    glEnable(GL_COLOR_MATERIAL);
    
    // Clean up font display lists
    if (openingFontBase > 0) {
        glDeleteLists(openingFontBase, 96);
        openingFontBase = 0;
    }
}
