//
//  OGL.mm
//  Ported from macOS OpenGL Framebuffer to iOS OpenGL ES
//
//  Created by Yashraj Gaikwad on 22/12/25.
//

// Header Files
#import <OpenGLES/ES3/gl.h>
#import <OpenGLES/ES3/glext.h>
#import <QuartzCore/CADisplayLink.h>    // CA - CoreAnimation

#import "GLESView.h"
#import "vmath.h"
#import "Sphere.h"

// Namespaces
using namespace vmath;

// Constants
#define FBO_WIDTH 512
#define FBO_HEIGHT 512

@implementation GLESView
{
    EAGLContext *eaglContext;
    
    GLuint framebuffer;
    GLuint colorRenderbuffer;
    GLuint depthRenderbuffer;
    
    CADisplayLink *displayLink;
    CAFrameRateRange frameRateRange;
    BOOL isDisplayLink;
    
    GLuint shaderProgramObject;

    enum
    {
        AMC_ATTRIBUTE_POSITION = 0,
        AMC_ATTRIBUTE_COLOR,
        AMC_ATTRIBUTE_TEXCOORD,
        AMC_ATTRIBUTE_NORMAL
    };
    
    GLuint gVao_sphere;
    GLuint gVbo_sphere_position;
    GLuint gVbo_sphere_normal;
    GLuint gVbo_sphere_element;

    GLuint modelMatrixUniform;
    GLuint viewMatrixUniform;
    GLuint projectionMatrixUniform;
    
    // Lights 0
    GLuint laUniform0;
    GLuint ldUniform0;
    GLuint lsUniform0;
    GLuint lightPositionUniform0;
    
    // Lights 1
    GLuint laUniform1;
    GLuint ldUniform1;
    GLuint lsUniform1;
    GLuint lightPositionUniform1;
    
    // Lights 2
    GLuint laUniform2;
    GLuint ldUniform2;
    GLuint lsUniform2;
    GLuint lightPositionUniform2;
    
    GLuint kaUniform;
    GLuint kdUniform;
    GLuint ksUniform;
    GLuint materialShininessUniform;
    
    GLuint lightKeyPressedUniform;

    mat4 perspectiveProjectionMatrix;
    
    // Lights 0 - Red light
    GLfloat lightAmbient0[4];
    GLfloat lightDiffuse0[4];
    GLfloat lightSpecular0[4];
    GLfloat lightPosition0[4];
    
    // Lights 1 - Green light
    GLfloat lightAmbient1[4];
    GLfloat lightDiffuse1[4];
    GLfloat lightSpecular1[4];
    GLfloat lightPosition1[4];
    
    // Lights 2 - Blue light
    GLfloat lightAmbient2[4];
    GLfloat lightDiffuse2[4];
    GLfloat lightSpecular2[4];
    GLfloat lightPosition2[4];
    
    GLfloat materialAmbient[4];
    GLfloat materialDiffuse[4];
    GLfloat materialSpecular[4];
    GLfloat materialShininess;
    
    // Light angles for movement
    GLfloat lightAngle0;
    GLfloat lightAngle1;
    GLfloat lightAngle2;
    
    BOOL bLight;
    
    float sphere_vertices[1146];
    float sphere_normals[1146];
    float sphere_textures[764];
    unsigned short sphere_elements[2280];
    
    unsigned int gNumVertices;
    unsigned int gNumElements;
    
    // Cube variables for displaying FBO texture
    GLuint vao_cube;
    GLuint vbo_position_cube;
    GLuint vbo_texture_cube;
    GLuint mvpMatrixUniform;
    GLuint textureSamplerUniform;
    
    // Sphere shader for FBO rendering
    GLuint shaderProgramObject_pf_sphere;
    GLuint modelMatrixUniform_pf_sphere;
    GLuint viewMatrixUniform_pf_sphere;
    GLuint projectionMatrixUniform_pf_sphere;
    GLuint laUniform_pf_sphere[3];
    GLuint ldUniform_pf_sphere[3];
    GLuint lsUniform_pf_sphere[3];
    GLuint lightPositionUniform_sphere[3];
    GLuint kaUniform_pf_sphere;
    GLuint kdUniform_pf_sphere;
    GLuint ksUniform_pf_sphere;
    GLuint materialShininessUniform_pf_sphere;
    GLuint LKeyPressUniform_sphere;
    
    // FBO variables
    GLuint FBO;
    GLuint RBO;
    GLuint fboTexture;
    
    // Rotation angles
    GLfloat angleCube;
    GLfloat Angle;
    
    mat4 perspectiveProjectionMatrix_sphere;
    
    // Material for sphere
    GLfloat materialAmbient_sphere[4];
    GLfloat materialDiffuse_sphere[4];
    GLfloat materialSpecular_sphere[4];
    GLfloat materialShininess_sphere;
    
    BOOL bLight_sphere;
    
    // Light struct for sphere
    struct Light {
        vmath::vec4 ambient;
        vmath::vec4 diffused;
        vmath::vec4 specular;
        vmath::vec4 position;
    } light_sphere[3];
    
    int fboResult;

}

// FBO helper method
-(BOOL)createAndPrepareFboForDrawing:(unsigned int)textureWidth :(unsigned int)textureHeight
{
    GLint maxRenderBufferSize;
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize);
    
    if(maxRenderBufferSize <= textureWidth || maxRenderBufferSize <= textureHeight)
    {
        printf("Max Render Buffer Size is less than texture size\n");
        return FALSE;
    }
    
    glGenFramebuffers(1, &FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    
    glGenRenderbuffers(1, &RBO);
    glBindRenderbuffer(GL_RENDERBUFFER, RBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight);
    
    glGenTextures(1, &fboTexture);
    glBindTexture(GL_TEXTURE_2D, fboTexture);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL);
    glGenerateMipmap(GL_TEXTURE_2D);
    
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTexture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, RBO);
    
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        printf("Frame Buffer Object Incomplete\n");
        return FALSE;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return TRUE;
}

// Nib = Next step interface builder
// Xib = Cross Platform Interface Builder
-(void)awakeFromNib
{
    // code
    [super awakeFromNib];
    
    // set black color
    [self setBackgroundColor:[UIColor blackColor]];
    
    // get drawable layer
    CAEAGLLayer *eaglLayer = (CAEAGLLayer *)[super layer];
    
    // set this layers properties
    [eaglLayer setOpaque:YES];
    NSDictionary *dictionary = [NSDictionary dictionaryWithObjectsAndKeys:kEAGLDrawablePropertyRetainedBacking, [NSNumber numberWithBool:NO],
                                 kEAGLDrawablePropertyColorFormat, kEAGLColorFormatRGBA8, nil];
    
    // set property
    [eaglLayer setDrawableProperties:dictionary];
    
    // create opengl es context
    eaglContext = [[EAGLContext alloc]initWithAPI:kEAGLRenderingAPIOpenGLES3];
    
    // error checking
    if(eaglContext == nil)
    {
        NSLog(@"Failed\n");
        printf("OpenGL ES Context Creation Failed \n");
        return;
    }
    
    // Set this context as current context
    [EAGLContext setCurrentContext:eaglContext];
    
    // create framebuffer
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    
    // create color renderBuffer
    glGenRenderbuffers(1, &colorRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, colorRenderbuffer);
    
    [eaglContext renderbufferStorage:GL_RENDERBUFFER fromDrawable:eaglLayer];
    
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorRenderbuffer);
    
    // Set Depth Render Buffer
    GLint width;
    GLint height;
    
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &width);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &height);
    
    // create framebuffer
    glGenRenderbuffers(1, &depthRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthRenderbuffer);
    
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
    
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRenderbuffer);
    
    // Check if the framebuffer is complete or not
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        printf("awakeFromNib() > Framebuffer is not complete \n");
        [self uninitialize];
        
        return;
    }
    
    // initialize other class variables
    displayLink = nil;
    frameRateRange.minimum = 30.0f;
    frameRateRange.maximum = 60.0f;
    frameRateRange.preferred = 60.0f;
    isDisplayLink = NO;
    
    // call our stub initiliaze
    int result = [self initialize];
    if(result != 0)
    {
        printf("Initialize() Failed! \n");
    }
    
    
    // event handling
    // single tap
    UITapGestureRecognizer *singleTapGestureRecognizer = [[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(onSingleTap:)];
    [singleTapGestureRecognizer setNumberOfTapsRequired:1];
    [singleTapGestureRecognizer setNumberOfTouchesRequired:1];
    [singleTapGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:singleTapGestureRecognizer];
    
    // double tap
    UITapGestureRecognizer *doubleTapGestureRecognizer = [[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(onDoubleTap:)];
    [doubleTapGestureRecognizer setNumberOfTapsRequired:2];
    [doubleTapGestureRecognizer setNumberOfTouchesRequired:1];
    [doubleTapGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:doubleTapGestureRecognizer];
    
    // tell single tap recognizer to fail when there is double tap
    [singleTapGestureRecognizer requireGestureRecognizerToFail:doubleTapGestureRecognizer];
    
    // swipe
    UISwipeGestureRecognizer *swipeGestureRecognizer = [[UISwipeGestureRecognizer alloc]initWithTarget:self action:@selector(onSwipe:)];
    [swipeGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:swipeGestureRecognizer];
    
    // longPress
    UILongPressGestureRecognizer *longPressGestureRecognizer = [[UILongPressGestureRecognizer alloc]initWithTarget:self action:@selector(onLongPress:)];
    [longPressGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:longPressGestureRecognizer];
    
    // Start the display link for continuous rendering
    [self startDisplayLink];
    
}

// + static method
// - instance method
+(Class)layerClass
{
    // code
    return([CAEAGLLayer class]);
}

/*
-(void)drawRect:(CGRect)rect
{
    
}
*/

// resize like code in iOS
-(void) layoutSubviews
{
    // code
    [super layoutSubviews];
    
    // Bind framebuffer first
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    
    // create color renderBuffer
    glBindRenderbuffer(GL_RENDERBUFFER, colorRenderbuffer);
    
    [eaglContext renderbufferStorage:GL_RENDERBUFFER fromDrawable:(CAEAGLLayer *)[self layer]];
    
    // Attach color renderbuffer to framebuffer
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorRenderbuffer);
    
    // Set Depth Render Buffer
    GLint width;
    GLint height;
    
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &width);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &height);
    
    // debug
    // printf("%d x %d \n", width, height);
    
    // create framebuffer
    glGenRenderbuffers(1, &depthRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthRenderbuffer);
    
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
    
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRenderbuffer);
    
    // Check if the framebuffer is complete or not
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        printf("layoutSubviews() > Framebuffer is not complete \n");
        
        return;
    }
    
    // call our stub resize()
    [self resize:width :height];
    
    // call our drawing function here
    [self drawView:self];
    
}

-(void)drawView:(id)sender
{
    // code
    [EAGLContext setCurrentContext:eaglContext];
    
    // bind with framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    
    [self myUpdate];
    
    [self display];
    
    glBindRenderbuffer(GL_RENDERBUFFER, colorRenderbuffer);
    [eaglContext presentRenderbuffer:colorRenderbuffer];
    
}

-(void)startDisplayLink
{
    // code
    
    if(isDisplayLink == NO)
    {
        // in macos getFrameForTime()
        displayLink = [CADisplayLink displayLinkWithTarget:self selector:@selector(drawView:)]; // : no params
        
        [displayLink setPreferredFrameRateRange:frameRateRange];
        
        [displayLink addToRunLoop:[NSRunLoop currentRunLoop] forMode:NSRunLoopCommonModes];
        
        isDisplayLink = YES;
    }
    
}

-(void)stopDisplayLink
{
    // code
    
    if(isDisplayLink == YES)
    {
        [displayLink invalidate];
        isDisplayLink = NO;
    }
    
}

-(bool)becomeFirstResponder
{
    // code
    return (YES);
}

-(void)touchesBegan:(UITouch *)touches withEvent:(UIEvent *)event
{
    // code
    
}

-(void)onSingleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // Toggle light on/off for sphere
    if (bLight_sphere == FALSE)
    {
        bLight_sphere = TRUE;
    }
    else
    {
        bLight_sphere = FALSE;
    }
}

-(void)onDoubleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // code
}

-(void)onSwipe:(UISwipeGestureRecognizer *)gestureRecognizer
{
    // code
    [self uninitialize];
    [self release];
    exit(0);
}

-(void)onLongPress:(UILongPressGestureRecognizer *)gestureRecognizer
{
    // code
}

-(int)initialize
{
    // code
    
    // variables
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
    
    [self printGLESInfo];
    
    // Vertex Shader
    // 1. Write shader source code
    const GLchar *vertexShaderSourceCode =
    "#version 300 es\n" \
    "in vec4 aPosition; \n"\
    "in vec3 aNormal; \n"\
    
    "uniform mat4 uMMatrix; \n"\
    "uniform mat4 uVMatrix; \n"\
    "uniform mat4 uPMatrix; \n"\
    
    "uniform vec4 uLightPosition0; \n"\
    "uniform vec4 uLightPosition1; \n"\
    "uniform vec4 uLightPosition2; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection0; \n"\
    "out vec3 out_lightDirection1; \n"\
    "out vec3 out_lightDirection2; \n"\
    "out vec3 out_viewerVector; \n"\
    
    "void main(void)\n"\
    "{\n"\
    "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
    
    "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
    
    "        out_transformedNormal = (normalMatrix * aNormal); \n"\
    
    "        out_lightDirection0 = vec3(uLightPosition0 - eyeCoordinates); \n"\
    "        out_lightDirection1 = vec3(uLightPosition1 - eyeCoordinates); \n"\
    "        out_lightDirection2 = vec3(uLightPosition2 - eyeCoordinates); \n"\
    
    "        out_viewerVector = (-eyeCoordinates.xyz); \n"\
    "    }\n"\
    
    "}\n";
            
    // 2. create shader object
    GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    
    // 3. give the shader source code to shader object
    glShaderSource(vertexShaderObject, 1, (const GLchar **)&vertexShaderSourceCode, NULL);
    
    // 4. compile the shader
    glCompileShader(vertexShaderObject);
    
    // 5. do shader compilation error checking
    glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog);
                
                printf("Vertex Shader Compilation Log = %s \n", szInfoLog);
                
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        
        [self uninitialize];
        return -1;
    }
    
    // Fragment Shader
    
    // re initialize
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    // 1. write shader source code
    const GLchar* fragmentShaderSourceCode =
    "#version 300 es\n" \
    "precision highp float;\n" \
    "precision highp int;\n" \
    "out vec4 FragColor; \n"\
    
    "uniform vec3 uLA0; \n"\
    "uniform vec3 uLD0; \n"\
    "uniform vec3 uLS0; \n"\
    
    "uniform vec3 uLA1; \n"\
    "uniform vec3 uLD1; \n"\
    "uniform vec3 uLS1; \n"\
    
    "uniform vec3 uLA2; \n"\
    "uniform vec3 uLD2; \n"\
    "uniform vec3 uLS2; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    "uniform float uMaterialShininess; \n"\
    
    "uniform int uLightKeyPressed; \n"\
    
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection0; \n"\
    "in vec3 out_lightDirection1; \n"\
    "in vec3 out_lightDirection2; \n"\
    "in vec3 out_viewerVector; \n"\
    
    "void main(void) \n" \
    "{ \n" \
    
    "    vec3 phong_ads_light; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
    "        vec3 normalized_lightDirection0 = normalize(out_lightDirection0); \n"\
    "        vec3 normalized_lightDirection1 = normalize(out_lightDirection1); \n"\
    "        vec3 normalized_lightDirection2 = normalize(out_lightDirection2); \n"\
    "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
    
    "        vec3 ambientLight = (uLA0 * uKA) + (uLA1 * uKA) + (uLA2 * uKA); \n"\
    "        vec3 diffuseLight = (uLD0 * uKD * max(dot(normalized_lightDirection0, normalized_transformedNormal), 0.0)) + (uLD1 * uKD * max(dot(normalized_lightDirection1, normalized_transformedNormal), 0.0)) + (uLD2 * uKD * max(dot(normalized_lightDirection2, normalized_transformedNormal), 0.0)); \n"\
    "        vec3 reflectionVector0 = reflect(-normalized_lightDirection0, normalized_transformedNormal); \n"\
    "        vec3 reflectionVector1 = reflect(-normalized_lightDirection1, normalized_transformedNormal); \n"\
    "        vec3 reflectionVector2 = reflect(-normalized_lightDirection2, normalized_transformedNormal); \n"\
    
    "        vec3 specularLight = (uLS0 * uKS * pow(max(dot(reflectionVector0, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS1 * uKS * pow(max(dot(reflectionVector1, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS2 * uKS * pow(max(dot(reflectionVector2, normalized_viewerVector), 0.0), uMaterialShininess)); \n"\
    
    "        phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
    
    "        FragColor = vec4(phong_ads_light, 1.0f); \n"\
    "    }\n"\
    "    else\n"\
    "    {\n"\
    "        FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n"\
    "    }\n"\
    
    "} \n";

    // 2. create shader object
    GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    
    // 3. give shader source code to shader object
    glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL);
    
    // 4. compile the shader
    glCompileShader(fragmentShaderObject);
    
    // 5. do shader compilation error checking
    glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog);
                
                printf("Fragment Shader Compilation Log = %s \n", szInfoLog);
                
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        
        [self uninitialize];
        return -1;
    }
    
    // Link
    
    // 1. create shaderProgramObject
    shaderProgramObject = glCreateProgram();
    
    // 2. Attach shader objects to shaderProgramObject
    glAttachShader(shaderProgramObject, vertexShaderObject);
    glAttachShader(shaderProgramObject, fragmentShaderObject);
    
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");
    
    // 3. Link shader objects to shaderProgramObject
    glLinkProgram(shaderProgramObject);
    
    // 4. check for link error log
    
    // re initialize
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            
            if(szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog);
                
                printf("Shader Program Link Log = %s \n", szInfoLog);
                
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        
        [self uninitialize];
        return -1;
    }
    
    // Get the required uniformed location from shader
    modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMMatrix");
    viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uVMatrix");
    projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uPMatrix");
    
    // Lights 0
    laUniform0 = glGetUniformLocation(shaderProgramObject, "uLA0");
    ldUniform0 = glGetUniformLocation(shaderProgramObject, "uLD0");
    lsUniform0 = glGetUniformLocation(shaderProgramObject, "uLS0");
    lightPositionUniform0 = glGetUniformLocation(shaderProgramObject, "uLightPosition0");
    
    // Lights 1
    laUniform1 = glGetUniformLocation(shaderProgramObject, "uLA1");
    ldUniform1 = glGetUniformLocation(shaderProgramObject, "uLD1");
    lsUniform1 = glGetUniformLocation(shaderProgramObject, "uLS1");
    lightPositionUniform1 = glGetUniformLocation(shaderProgramObject, "uLightPosition1");
    
    // Lights 2
    laUniform2 = glGetUniformLocation(shaderProgramObject, "uLA2");
    ldUniform2 = glGetUniformLocation(shaderProgramObject, "uLD2");
    lsUniform2 = glGetUniformLocation(shaderProgramObject, "uLS2");
    lightPositionUniform2 = glGetUniformLocation(shaderProgramObject, "uLightPosition2");
    
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    // Initialize lighting data - Light 0 (Red light)
    lightAmbient0[0] = 0.0f; lightAmbient0[1] = 0.0f; lightAmbient0[2] = 0.0f; lightAmbient0[3] = 1.0f;
    lightDiffuse0[0] = 1.0f; lightDiffuse0[1] = 0.0f; lightDiffuse0[2] = 0.0f; lightDiffuse0[3] = 1.0f;
    lightSpecular0[0] = 1.0f; lightSpecular0[1] = 0.0f; lightSpecular0[2] = 0.0f; lightSpecular0[3] = 1.0f;
    lightPosition0[0] = 0.0f; lightPosition0[1] = 0.0f; lightPosition0[2] = 0.0f; lightPosition0[3] = 1.0f;
    
    // Initialize lighting data - Light 1 (Green light)
    lightAmbient1[0] = 0.0f; lightAmbient1[1] = 0.0f; lightAmbient1[2] = 0.0f; lightAmbient1[3] = 1.0f;
    lightDiffuse1[0] = 0.0f; lightDiffuse1[1] = 1.0f; lightDiffuse1[2] = 0.0f; lightDiffuse1[3] = 1.0f;
    lightSpecular1[0] = 0.0f; lightSpecular1[1] = 1.0f; lightSpecular1[2] = 0.0f; lightSpecular1[3] = 1.0f;
    lightPosition1[0] = 0.0f; lightPosition1[1] = 0.0f; lightPosition1[2] = 0.0f; lightPosition1[3] = 1.0f;
    
    // Initialize lighting data - Light 2 (Blue light)
    lightAmbient2[0] = 0.0f; lightAmbient2[1] = 0.0f; lightAmbient2[2] = 0.0f; lightAmbient2[3] = 1.0f;
    lightDiffuse2[0] = 0.0f; lightDiffuse2[1] = 0.0f; lightDiffuse2[2] = 1.0f; lightDiffuse2[3] = 1.0f;
    lightSpecular2[0] = 0.0f; lightSpecular2[1] = 0.0f; lightSpecular2[2] = 1.0f; lightSpecular2[3] = 1.0f;
    lightPosition2[0] = 0.0f; lightPosition2[1] = 0.0f; lightPosition2[2] = 0.0f; lightPosition2[3] = 1.0f;
    
    // Initialize material data
    materialAmbient[0] = 0.0f; materialAmbient[1] = 0.0f; materialAmbient[2] = 0.0f; materialAmbient[3] = 1.0f;
    materialDiffuse[0] = 1.0f; materialDiffuse[1] = 1.0f; materialDiffuse[2] = 1.0f; materialDiffuse[3] = 1.0f;
    materialSpecular[0] = 1.0f; materialSpecular[1] = 1.0f; materialSpecular[2] = 1.0f; materialSpecular[3] = 1.0f;
    materialShininess = 50.0f;
    
    // Initialize light angles for movement
    lightAngle0 = 0.0f;
    lightAngle1 = 0.0f;
    lightAngle2 = 0.0f;
    
    bLight = FALSE;
    
    // --- CUBE VERTEX DATA WITH TEXTURE COORDINATES ---
    const GLfloat cube_position[] = {
        // Front Face
        -1.0f, 1.0f, 1.0f,   // top-left
        -1.0f, -1.0f, 1.0f,  // bottom-left
        1.0f, -1.0f, 1.0f,   // bottom-right
        1.0f, -1.0f, 1.0f,   // bottom-right
        1.0f, 1.0f, 1.0f,    // top-right
        -1.0f, 1.0f, 1.0f,   // top-left

        // Right Face
        1.0f, 1.0f, 1.0f,    // top-left
        1.0f, -1.0f, 1.0f,   // bottom-left
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, 1.0f, -1.0f,   // top-right
        1.0f, 1.0f, 1.0f,    // top-left

        // Back Face
        1.0f, 1.0f, -1.0f,   // top-left
        1.0f, -1.0f, -1.0f,  // bottom-left
        -1.0f, -1.0f, -1.0f, // bottom-right
        -1.0f, -1.0f, -1.0f, // bottom-right
        -1.0f, 1.0f, -1.0f,  // top-right
        1.0f, 1.0f, -1.0f,   // top-left

        // Left Face
        -1.0f, 1.0f, -1.0f,  // top-left
        -1.0f, -1.0f, -1.0f, // bottom-left
        -1.0f, -1.0f, 1.0f,  // bottom-right
        -1.0f, -1.0f, 1.0f,  // bottom-right
        -1.0f, 1.0f, 1.0f,   // top-right
        -1.0f, 1.0f, -1.0f,  // top-left

        // Top Face
        -1.0f, 1.0f, -1.0f,  // top-left
        -1.0f, 1.0f, 1.0f,   // bottom-left
        1.0f, 1.0f, 1.0f,    // bottom-right
        1.0f, 1.0f, 1.0f,    // bottom-right
        1.0f, 1.0f, -1.0f,   // top-right
        -1.0f, 1.0f, -1.0f,  // top-left

        // Bottom Face
        -1.0f, -1.0f, 1.0f,  // top-left
        -1.0f, -1.0f, -1.0f, // bottom-left
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, -1.0f,  // bottom-right
        1.0f, -1.0f, 1.0f,   // top-right
        -1.0f, -1.0f, 1.0f   // top-left
    };

    const GLfloat cube_texture_coordinates[] = {
        // Front Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Right Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Back Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Left Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Top Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Bottom Face
        0.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f
    };

    // Cube VAO setup
    glGenVertexArrays(1, &vao_cube);
    glBindVertexArray(vao_cube);

    glGenBuffers(1, &vbo_position_cube);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cube);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_position), cube_position, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glGenBuffers(1, &vbo_texture_cube);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_texture_cube);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_texture_coordinates), cube_texture_coordinates, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);

    // Create a simple shader for the cube (texture display)
    const GLchar *cubeVertexShaderSourceCode =
    "#version 300 es\n" \
    "in vec4 aPosition; \n"\
    "in vec2 aTexCoord; \n"\
    "uniform mat4 uMVPMatrix; \n"\
    "out vec2 TexCoord; \n"\
    "void main(void)\n"\
    "{\n"\
        "TexCoord = aTexCoord; \n"\
        "gl_Position = uMVPMatrix * aPosition; \n"\
    "}\n";

    GLuint cubeVertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(cubeVertexShaderObject, 1, (const GLchar **)&cubeVertexShaderSourceCode, NULL);
    glCompileShader(cubeVertexShaderObject);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    glGetShaderiv(cubeVertexShaderObject, GL_COMPILE_STATUS, &status);
    if(status == GL_FALSE)
    {
        glGetShaderiv(cubeVertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(cubeVertexShaderObject, infoLogLength, NULL, szInfoLog);
                printf("Cube Vertex Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }

    const GLchar* cubeFragmentShaderSourceCode =
    "#version 300 es \n" \
    "precision highp float;\n" \
    "precision highp int;\n" \
    "in vec2 TexCoord; \n"\
    "out vec4 FragColor; \n"\
    "uniform sampler2D uTextureSampler; \n"\
    "void main(void) \n" \
    "{ \n" \
        "FragColor = texture(uTextureSampler, TexCoord); \n" \
    "} \n" ;

    GLuint cubeFragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(cubeFragmentShaderObject, 1, (const GLchar**)&cubeFragmentShaderSourceCode, NULL);
    glCompileShader(cubeFragmentShaderObject);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    glGetShaderiv(cubeFragmentShaderObject, GL_COMPILE_STATUS, &status);
    if(status == GL_FALSE)
    {
        glGetShaderiv(cubeFragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(cubeFragmentShaderObject, infoLogLength, NULL, szInfoLog);
                printf("Cube Fragment Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }

    shaderProgramObject = glCreateProgram();
    glAttachShader(shaderProgramObject, cubeVertexShaderObject);
    glAttachShader(shaderProgramObject, cubeFragmentShaderObject);
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
    glLinkProgram(shaderProgramObject);

    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status);
    if(status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog);
                printf("Cube Shader Program Link Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }

    mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");

    glClearDepthf(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_TEXTURE_2D);

    perspectiveProjectionMatrix = mat4::identity();

    CGRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;
    [self resize:width :height];

    // Create FBO and initialize sphere
    if([self createAndPrepareFboForDrawing:FBO_WIDTH :FBO_HEIGHT] == TRUE)
    {
        printf("FBO creation successful\n");
        fboResult = [self initialize_sphere];
        if(fboResult != 0)
        {
            printf("initialize_sphere Failed\n");
            return(-1);
        }else{
            printf("initialize_sphere Successful\n");
        }
    }
    else{
        printf("FBO creation failed\n");
        return(-2);
    }

    return 0;
}

-(void)printGLESInfo {
    printf("OpenGL Information\n******************\n");
    
    const GLubyte *vendor = glGetString(GL_VENDOR);
    const GLubyte *renderer = glGetString(GL_RENDERER);
    const GLubyte *version = glGetString(GL_VERSION);
    const GLubyte *glsl = glGetString(GL_SHADING_LANGUAGE_VERSION);
    
    // Null checks
    printf("Vendor: %s\n", vendor ? (char*)vendor : "NULL");
    printf("Renderer: %s\n", renderer ? (char*)renderer : "NULL");
    printf("Version: %s\n", version ? (char*)version : "NULL");
    printf("GLSL: %s\n", glsl ? (char*)glsl : "NULL");
    
    printf("******************\n");
}

-(void)resize:(int)width :(int)height
{
    // code

    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }
    
    // Projection transformation
        perspectiveProjectionMatrix = vmath::perspective(45.0f,     // FOV-Y = field of view
                                                        (GLfloat)width/ (GLfloat)height,     // aspect ration
                                                        0.1f,    // near
                                                        100.0f);    // far
    // Set the viewport
    // viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
}

-(void) display
{
    // Render sphere to FBO texture
    [self display_sphere];
    
    // Clear main framebuffer first
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    CGRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;
    [self resize:width :height];
    
    // Bind back to main framebuffer for cube rendering
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    
    glUseProgram(shaderProgramObject);
    
    vmath::mat4 modelViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    vmath::mat4 rotationMatrix = vmath::mat4::identity();
    vmath::mat4 rotationMatrixX = vmath::mat4::identity();
    vmath::mat4 rotationMatrixY = vmath::mat4::identity();
    vmath::mat4 rotationMatrixZ = vmath::mat4::identity();
    
    modelViewMatrix = vmath::mat4::identity();
    translationMatrix = vmath::mat4::identity();
    rotationMatrix = vmath::mat4::identity();
    rotationMatrixX = vmath::rotate(angleCube, 1.0f, 0.0f, 0.0f);
    rotationMatrixY = vmath::rotate(angleCube, 0.0f, 1.0f, 0.0f);
    rotationMatrixZ = vmath::rotate(angleCube, 0.0f, 0.0f, 1.0f);
    rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ;
    translationMatrix = vmath::translate(0.0f, 0.0f, -6.0f);
    vmath::mat4 scaleMatrix = vmath::mat4::identity();
    scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);
    modelViewMatrix = translationMatrix * scaleMatrix * rotationMatrix;
    vmath::mat4 modelViewPorjectionMatrix = vmath::mat4::identity();
    modelViewPorjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewPorjectionMatrix);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboTexture);
    glUniform1i(textureSamplerUniform, 0);
    
    glBindVertexArray(vao_cube);
    
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDrawArrays(GL_TRIANGLES, 6, 6);
    glDrawArrays(GL_TRIANGLES, 12, 6);
    glDrawArrays(GL_TRIANGLES, 18, 6);
    glDrawArrays(GL_TRIANGLES, 24, 6);
    glDrawArrays(GL_TRIANGLES, 30, 6);
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

-(void)display_sphere
{
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    }
    
    [self resize_sphere:FBO_WIDTH :FBO_HEIGHT];
    
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glUseProgram(shaderProgramObject_pf_sphere);
    
    float theta = (Angle * (M_PI / 180.0f));
    float x = 5.0f + 5.0f * sinf(theta);
    float z = 0.0f + 5.0f * cosf(theta);
    light_sphere[0].position = vmath::vec4(x, 0.0f, z, 1.0f);
    
    float z1 = 5.0f + 5.0f * sinf(theta);
    float y = 0.0f + 5.0f * cosf(theta);
    light_sphere[1].position = vmath::vec4(0.0f, y, z1, 1.0f);
    
    float y1 = 5.0f + 5.0f * sinf(theta);
    float x1 = 0.0f + 5.0f * cosf(theta);
    light_sphere[2].position = vmath::vec4(x1, y1, 0.0f, 1.0f);
    
    vmath::mat4 modelMatrix = vmath::mat4::identity();
    vmath::mat4 ViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    
    translationMatrix = vmath::translate(0.0f, 0.0f, -2.0f);
    modelMatrix = translationMatrix;
    
    glUniformMatrix4fv(modelMatrixUniform_pf_sphere, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform_pf_sphere, 1, GL_FALSE, ViewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform_pf_sphere, 1, GL_FALSE, perspectiveProjectionMatrix_sphere);
    
    // Always set light and material uniforms
    glUniform3fv(laUniform_pf_sphere[0], 1, light_sphere[0].ambient);
    glUniform3fv(ldUniform_pf_sphere[0], 1, light_sphere[0].diffused);
    glUniform3fv(lsUniform_pf_sphere[0], 1, light_sphere[0].specular);
    glUniform4fv(lightPositionUniform_sphere[0], 1, light_sphere[0].position);
    
    glUniform3fv(laUniform_pf_sphere[1], 1, light_sphere[1].ambient);
    glUniform3fv(ldUniform_pf_sphere[1], 1, light_sphere[1].diffused);
    glUniform3fv(lsUniform_pf_sphere[1], 1, light_sphere[1].specular);
    glUniform4fv(lightPositionUniform_sphere[1], 1, light_sphere[1].position);
    
    glUniform3fv(laUniform_pf_sphere[2], 1, light_sphere[2].ambient);
    glUniform3fv(ldUniform_pf_sphere[2], 1, light_sphere[2].diffused);
    glUniform3fv(lsUniform_pf_sphere[2], 1, light_sphere[2].specular);
    glUniform4fv(lightPositionUniform_sphere[2], 1, light_sphere[2].position);
    
    glUniform3fv(kaUniform_pf_sphere, 1, materialAmbient_sphere);
    glUniform3fv(kdUniform_pf_sphere, 1, materialDiffuse_sphere);
    glUniform3fv(ksUniform_pf_sphere, 1, materialSpecular_sphere);
    glUniform1f(materialShininessUniform_pf_sphere, materialShininess_sphere);
    
    // Set light key based on toggle
    glUniform1i(LKeyPressUniform_sphere, bLight_sphere ? 1 : 0);
        
    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);
    
    glBindVertexArray(0);
    glUseProgram(0);
    
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

-(void)myUpdate
{
    angleCube += 1.05f;
    if (angleCube >= 360.0f) {
        angleCube -= 360.0f;
    }
    
    Angle += 1.05f;
    if (Angle >= 360.0f) {
        Angle -= 360.0f;
    }
}

-(void)resize_sphere:(int)width :(int)height
{
    if (height <= 0)
    {
        height = 1;
    }
    
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    perspectiveProjectionMatrix_sphere = vmath::perspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
}

-(int)initialize_sphere
{
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
    const GLchar *vertexShaderSourceCode_pf =
        "#version 300 es\n"\
        
        "in vec4 aPosition;\n"\
        "in vec3 aNormal;\n"\
        
        "uniform mat4 uModelMatrix;\n"\
        "uniform mat4 uViewMatrix;\n"\
        "uniform mat4 uProjectionMatrix;\n"\
        "uniform vec4 uLightPosition[3];\n"\
        "uniform int uLKeyIsPressed;\n"\
        
        "out vec3 out_transformedNormals;\n"\
        "out vec3 out_lightDirection[3];\n"\
        "out vec3 out_viewerVector;\n"\
        
        "void main(void)\n"\
        "{\n"\
            "gl_Position=uProjectionMatrix*uViewMatrix*uModelMatrix*aPosition;\n"\
            "if(uLKeyIsPressed == 1)\n"\
            "{\n"\
                "vec4 eyeCoordinate = uViewMatrix * uModelMatrix * aPosition;\n"\
                "mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n"\
                "out_transformedNormals = normalize(normalMatrix * aNormal);\n"\
                "for(int i = 0; i < 3; i++)\n"\
                "{\n"\
                    "out_lightDirection[i] = normalize(vec3(uLightPosition[i] - eyeCoordinate));\n"\
                "}\n"\
                "out_viewerVector = normalize(-eyeCoordinate.xyz);\n"\
            "}\n"\
        "}\n";
    
    GLuint vertexShaderObject_pf = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShaderObject_pf, 1, (const GLchar **)&vertexShaderSourceCode_pf, NULL);
    glCompileShader(vertexShaderObject_pf);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetShaderiv(vertexShaderObject_pf, GL_COMPILE_STATUS, &status);
    
    if (status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject_pf, infoLogLength, NULL, szInfoLog);
                printf("Vertex shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    const GLchar *fragmentShaderSourceCode_pf =
        "#version 300 es\n"\
        "precision highp float;\n"\
        "precision highp int;\n"\
        
        "in vec3 out_transformedNormals;\n"\
        "in vec3 out_lightDirection[3];\n"\
        "in vec3 out_viewerVector;\n"\
        
        "uniform vec3 uLa[3];\n"\
        "uniform vec3 uLd[3];\n"\
        "uniform vec3 uLs[3];\n"\
        "uniform vec3 uKa;\n"\
        "uniform vec3 uKd;\n"\
        "uniform vec3 uKs;\n"\
        "uniform float uMaterialShininess;\n"\
        "uniform int uLKeyIsPressed;\n"\
        
        "out vec4 FragColor;\n"\
        
        "void main(void)\n"\
        "{\n"\
            "vec3 phong_ADS_Light = vec3(0.0f, 0.0f, 0.0f);\n"\
            "if(uLKeyIsPressed == 1)\n"\
            "{\n"\
                "vec3 normalizedTransformedNormals = normalize(out_transformedNormals);\n"\
                "vec3 normalizedLightDirection[3];\n"\
                "for(int i = 0; i < 3; i++)\n"\
                "{\n"\
                "normalizedLightDirection[i] = normalize(out_lightDirection[i]);\n"\
                "}\n"\
            
                "vec3 normalizedViewerVector = normalize(out_viewerVector);\n"\
                "vec3 ambientLight[3];\n"\
                "vec3 lightDirection[3];\n"\
                "vec3 diffuseLight[3];\n"\
                "vec3 reflectionVector[3];\n"\
                "vec3 specularLight[3];\n"\
                
                "for(int i = 0;i<3;i++)\n"\
                "{\n"\
                    "ambientLight[i] = uLa[i] * uKa;\n"\
                    "diffuseLight[i] = uLd[i] * uKd * max(dot(normalizedLightDirection[i], normalizedTransformedNormals), 0.0);\n"\
                    "reflectionVector[i] = reflect(-normalizedLightDirection[i], normalizedTransformedNormals);\n"\
                    "specularLight[i] = uLs[i] * uKs * pow(max(dot(reflectionVector[i], normalizedViewerVector), 0.0f), uMaterialShininess);\n"\
                    "phong_ADS_Light =  phong_ADS_Light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n"\
                "}\n"\
            "}\n"\
            "else\n"\
            "{\n"\
                "phong_ADS_Light = vec3(1.0f, 1.0f, 1.0f);\n"\
            "}\n"\
            "FragColor=vec4(phong_ADS_Light, 1.0f);\n"\
        "}\n";
    
    GLuint fragmentShaderObject_pf = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShaderObject_pf, 1, (const GLchar **)&fragmentShaderSourceCode_pf, NULL);
    glCompileShader(fragmentShaderObject_pf);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetShaderiv(fragmentShaderObject_pf, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject_pf, infoLogLength, NULL, szInfoLog);
                printf("Fragment shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    shaderProgramObject_pf_sphere = glCreateProgram();
    glAttachShader(shaderProgramObject_pf_sphere, vertexShaderObject_pf);
    glAttachShader(shaderProgramObject_pf_sphere, fragmentShaderObject_pf);
    
    glBindAttribLocation(shaderProgramObject_pf_sphere, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_pf_sphere, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_pf_sphere);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetProgramiv(shaderProgramObject_pf_sphere, GL_LINK_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject_pf_sphere, infoLogLength, NULL, szInfoLog);
                printf("shader Program Link Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    modelMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uModelMatrix");
    viewMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uViewMatrix");
    projectionMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uProjectionMatrix");
    laUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[0]");
    ldUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[0]");
    lsUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[0]");
    lightPositionUniform_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[0]");
    
    laUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[1]");
    ldUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[1]");
    lsUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[1]");
    lightPositionUniform_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[1]");
    
    laUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[2]");
    ldUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[2]");
    lsUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[2]");
    lightPositionUniform_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[2]");
    
    kaUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKa");
    kdUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKd");
    ksUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKs");
    materialShininessUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uMaterialShininess");
    
    LKeyPressUniform_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLKeyIsPressed");
    
    SphereGenerator *sphereGen = [[SphereGenerator alloc] init];
    [sphereGen makeSphere:0.5f slices:30 stacks:30];
    gNumVertices = [sphereGen getNumberOfSphereVertices];
    gNumElements = [sphereGen getNumberOfSphereElements];
    [sphereGen getSphereVertexData:sphere_vertices normals:sphere_normals textures:sphere_textures elements:sphere_elements];
    [sphereGen release];
    
    glGenVertexArrays(1, &gVao_sphere);
    glBindVertexArray(gVao_sphere);
    
    glGenBuffers(1, &gVbo_sphere_position);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_vertices), sphere_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glGenBuffers(1, &gVbo_sphere_normal);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glGenBuffers(1, &gVbo_sphere_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    
    glBindVertexArray(0);
    
    glClearDepthf(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    perspectiveProjectionMatrix_sphere = vmath::mat4::identity();
    
    bLight_sphere = FALSE;
    
    // Initialize material properties with some ambient
    materialAmbient_sphere[0] = 0.2f;
    materialAmbient_sphere[1] = 0.2f;
    materialAmbient_sphere[2] = 0.2f;
    materialAmbient_sphere[3] = 1.0f;
    
    materialDiffuse_sphere[0] = 0.8f;
    materialDiffuse_sphere[1] = 0.8f;
    materialDiffuse_sphere[2] = 0.8f;
    materialDiffuse_sphere[3] = 1.0f;
    
    materialSpecular_sphere[0] = 1.0f;
    materialSpecular_sphere[1] = 1.0f;
    materialSpecular_sphere[2] = 1.0f;
    materialSpecular_sphere[3] = 1.0f;
    
    materialShininess_sphere = 50.0f;
    
    light_sphere[0].ambient = vmath::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    light_sphere[0].diffused = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].specular = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    
    light_sphere[1].ambient = vmath::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    light_sphere[1].diffused = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    light_sphere[1].specular = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    
    light_sphere[2].ambient = vmath::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    light_sphere[2].diffused = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    light_sphere[2].specular = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    
    [self resize_sphere:FBO_WIDTH :FBO_HEIGHT];
    return (0);
}

-(void)uninitialize
{
    if(depthRenderbuffer)
    {
        glDeleteRenderbuffers(1, &depthRenderbuffer);
        depthRenderbuffer = 0;
    }
    
    if(colorRenderbuffer)
    {
        glDeleteRenderbuffers(1, &colorRenderbuffer);
        colorRenderbuffer = 0;
    }
    
    if(framebuffer)
    {
        glDeleteFramebuffers(1, &framebuffer);
        framebuffer = 0;
    }
    
    if(fboResult == 0)
    {
        [self uninitialize_sphere];
    }
    
    if(RBO)
    {
        glDeleteRenderbuffers(1, &RBO);
        RBO = 0;
    }
    
    if(FBO)
    {
        glDeleteFramebuffers(1, &FBO);
        FBO = 0;
    }
    
    if(fboTexture)
    {
        glDeleteTextures(1, &fboTexture);
        fboTexture = 0;
    }
    
    if(vbo_texture_cube)
    {
        glDeleteBuffers(1, &vbo_texture_cube);
        vbo_texture_cube = 0;
    }
    
    if(vbo_position_cube)
    {
        glDeleteBuffers(1, &vbo_position_cube);
        vbo_position_cube = 0;
    }
    
    if(vao_cube)
    {
        glDeleteVertexArrays(1, &vao_cube);
        vao_cube = 0;
    }
    
    if(shaderProgramObject)
    {
        glUseProgram(shaderProgramObject);
        
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            
            if(pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
                
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            
            free(pShaders);
            pShaders = 0;
        }
        
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject);
        shaderProgramObject = 0;
    }
}

-(void)uninitialize_sphere
{
    if (gVbo_sphere_position)
    {
        glDeleteBuffers(1, &gVbo_sphere_position);
        gVbo_sphere_position = 0;
    }
    
    if (gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }
    
    if (gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }
    
    if (gVao_sphere)
    {
        glDeleteVertexArrays(1, &gVao_sphere);
        gVao_sphere = 0;
    }
    
    if (shaderProgramObject_pf_sphere)
    {
        glUseProgram(shaderProgramObject_pf_sphere);
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_ATTACHED_SHADERS, &numShaders);
        if (numShaders > 0)
        {
            GLuint *pShaders = (GLuint *)malloc(numShaders * sizeof(GLuint));
            if (pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_pf_sphere, numShaders, NULL, pShaders);
                for (GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_pf_sphere, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            free(pShaders);
            pShaders = NULL;
        }
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_pf_sphere);
        shaderProgramObject_pf_sphere = 0;
    }
}

-(void)dealloc
{
    // code
    [self uninitialize];
    [self release];
    
    [super dealloc];
}

@end
