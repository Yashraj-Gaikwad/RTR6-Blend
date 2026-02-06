//
//  MyView.m
//  window2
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
        AMC_ATTRIBUTE_NORMAL,
    };
    
    GLuint gVao_sphere;
    GLuint gVbo_sphere_position;
    GLuint gVbo_sphere_normal;
    GLuint gVbo_sphere_element;

    GLuint modelMatrixUniform;
    GLuint viewMatrixUniform;
    GLuint projectionMatrixUniform;
    
    GLuint laUniform;
    GLuint ldUniform;
    GLuint lsUniform;
    GLuint lightPositionUniform;
    
    GLuint kaUniform;
    GLuint kdUniform;
    GLuint ksUniform;
    GLuint materialShininessUniform;
    
    GLuint lightKeyPressedUniform;

    mat4 perspectiveProjectionMatrix;
    
    GLfloat lightAmbient[4];
    GLfloat lightDiffuse[4];
    GLfloat lightSpecular[4];
    GLfloat lightPosition[4];
    
    GLfloat materialAmbient[4];
    GLfloat materialDiffuse[4];
    GLfloat materialSpecular[4];
    GLfloat materialShininess;
    
    // Rotation angles
    GLfloat angleForXRotation;
    GLfloat angleForYRotation;
    GLfloat angleForZRotation;
    GLint keyPressed;
    
    BOOL bLight;
    
    // Display dimensions
    GLint gWidth;
    GLint gHeight;
    
    // Light animation variables
    GLfloat angleRad;
    GLfloat radius;
    
    float sphere_vertices[1146];
    float sphere_normals[1146];
    float sphere_textures[764];
    unsigned short sphere_elements[2280];
    
    unsigned int gNumVertices;
    unsigned int gNumElements;
    
    // Material structure
    struct Material {
        vmath::vec3 Ka;
        vmath::vec3 Kd;
        vmath::vec3 Ks;
        float shininess;
    };
    
    // 24 materials array
    Material materials[24];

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
    
    // create color renderBuffer
    glBindRenderbuffer(GL_RENDERBUFFER, colorRenderbuffer);
    
    [eaglContext renderbufferStorage:GL_RENDERBUFFER fromDrawable:(CAEAGLLayer *)[self layer]];
    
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
    // Toggle light on/off
    if (bLight == FALSE)
    {
        bLight = TRUE;
    }
    else
    {
        bLight = FALSE;
    }
}

-(void)onDoubleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // Cycle light rotation direction: 0 (none) -> 1 (X) -> 2 (Y) -> 3 (Z) -> 0
    keyPressed++;
    if (keyPressed > 3)
    {
        keyPressed = 0;
    }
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
    
    "uniform vec4 uLightPosition; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection; \n"\
    "out vec3 out_viewerVector; \n"\
    
    "void main(void)\n"\
    "{\n"\
    "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
    
    "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
    
    "        out_transformedNormal = (normalMatrix * aNormal); \n"\
    
    "        out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"\
    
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
    
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection; \n"\
    "in vec3 out_viewerVector; \n"\
    
    "uniform vec3 uLA; \n"\
    "uniform vec3 uLD; \n"\
    "uniform vec3 uLS; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    
    "uniform float uMaterialShininess; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "void main(void) \n" \
    "{ \n" \
    
    "    vec3 phong_ads_light; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    
    "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
    "        vec3 normalized_lightDirection = normalize(out_lightDirection); \n"\
    "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
    
    "        vec3 ambientLight = uLA * uKA; \n"\
    
    "        vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
    
    "        vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
    
    "        vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
    
    "        phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
    
    "        FragColor = vec4(phong_ads_light, 1.0f); \n"\
    "    }\n"\
    "    else\n"\
    "    {\n"\
    "        FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n"\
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
    
    lightPositionUniform = glGetUniformLocation(shaderProgramObject, "uLightPosition");
    
    laUniform = glGetUniformLocation(shaderProgramObject, "uLA");
    ldUniform = glGetUniformLocation(shaderProgramObject, "uLD");
    lsUniform = glGetUniformLocation(shaderProgramObject, "uLS");
    
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    // Initialize lighting data
    lightAmbient[0] = 0.0f; lightAmbient[1] = 0.0f; lightAmbient[2] = 0.0f; lightAmbient[3] = 1.0f;
    lightDiffuse[0] = 1.0f; lightDiffuse[1] = 1.0f; lightDiffuse[2] = 1.0f; lightDiffuse[3] = 1.0f;
    lightSpecular[0] = 1.0f; lightSpecular[1] = 1.0f; lightSpecular[2] = 1.0f; lightSpecular[3] = 1.0f;
    lightPosition[0] = 100.0f; lightPosition[1] = 100.0f; lightPosition[2] = 100.0f; lightPosition[3] = 1.0f;
    
    materialAmbient[0] = 0.0f; materialAmbient[1] = 0.0f; materialAmbient[2] = 0.0f; materialAmbient[3] = 1.0f;
    materialDiffuse[0] = 1.0f; materialDiffuse[1] = 1.0f; materialDiffuse[2] = 1.0f; materialDiffuse[3] = 1.0f;
    materialSpecular[0] = 1.0f; materialSpecular[1] = 1.0f; materialSpecular[2] = 1.0f; materialSpecular[3] = 1.0f;
    materialShininess = 50.0f;
    
    // Initialize rotation angles
    angleForXRotation = 0.0f;
    angleForYRotation = 0.0f;
    angleForZRotation = 0.0f;
    keyPressed = 0;
    
    // Initialize 24 materials
    // Column 1: Emerald, Jade, Obsidian, Pearl, Ruby, Turquoise
    materials[0] = {vmath::vec3(0.0215f, 0.1745f, 0.0215f), vmath::vec3(0.07568f, 0.61424f, 0.07568f), vmath::vec3(0.633f, 0.727811f, 0.633f), 0.6f * 128};
    materials[1] = {vmath::vec3(0.135f, 0.2225f, 0.1575f), vmath::vec3(0.54f, 0.89f, 0.63f), vmath::vec3(0.316228f, 0.316228f, 0.316228f), 0.1f * 128};
    materials[2] = {vmath::vec3(0.05375f, 0.05f, 0.06625f), vmath::vec3(0.18275f, 0.17f, 0.22525f), vmath::vec3(0.332741f, 0.328634f, 0.346435f), 0.3f * 128};
    materials[3] = {vmath::vec3(0.25f, 0.20725f, 0.20725f), vmath::vec3(1.0f, 0.829f, 0.829f), vmath::vec3(0.296648f, 0.296648f, 0.296648f), 0.088f * 128};
    materials[4] = {vmath::vec3(0.1745f, 0.01175f, 0.01175f), vmath::vec3(0.61424f, 0.04136f, 0.04136f), vmath::vec3(0.727811f, 0.626959f, 0.626959f), 0.6f * 128};
    materials[5] = {vmath::vec3(0.1f, 0.18725f, 0.1745f), vmath::vec3(0.396f, 0.74151f, 0.69102f), vmath::vec3(0.297254f, 0.30829f, 0.306678f), 0.1f * 128};
    
    // Column 2: Brass, Bronze, Chrome, Copper, Gold, Silver
    materials[6] = {vmath::vec3(0.329412f, 0.223529f, 0.027451f), vmath::vec3(0.780392f, 0.568627f, 0.113725f), vmath::vec3(0.992157f, 0.941176f, 0.807843f), 0.21794872f * 128};
    materials[7] = {vmath::vec3(0.2125f, 0.1275f, 0.054f), vmath::vec3(0.714f, 0.4284f, 0.18144f), vmath::vec3(0.393548f, 0.271906f, 0.166721f), 0.2f * 128};
    materials[8] = {vmath::vec3(0.25f, 0.25f, 0.25f), vmath::vec3(0.4f, 0.4f, 0.4f), vmath::vec3(0.774597f, 0.774597f, 0.774597f), 0.6f * 128};
    materials[9] = {vmath::vec3(0.19125f, 0.0735f, 0.0225f), vmath::vec3(0.7038f, 0.27048f, 0.0828f), vmath::vec3(0.256777f, 0.137622f, 0.086014f), 0.1f * 128};
    materials[10] = {vmath::vec3(0.24725f, 0.1995f, 0.0745f), vmath::vec3(0.75164f, 0.60648f, 0.22648f), vmath::vec3(0.628281f, 0.555802f, 0.366065f), 0.4f * 128};
    materials[11] = {vmath::vec3(0.19225f, 0.19225f, 0.19225f), vmath::vec3(0.50754f, 0.50754f, 0.50754f), vmath::vec3(0.508273f, 0.508273f, 0.508273f), 0.4f * 128};
    
    // Column 3: Black plastic, Cyan plastic, Green plastic, Red plastic, White plastic, Yellow plastic
    materials[12] = {vmath::vec3(0.0f, 0.0f, 0.0f), vmath::vec3(0.01f, 0.01f, 0.01f), vmath::vec3(0.50f, 0.50f, 0.50f), 0.25f * 128};
    materials[13] = {vmath::vec3(0.0f, 0.1f, 0.06f), vmath::vec3(0.0f, 0.50980392f, 0.50980392f), vmath::vec3(0.50196078f, 0.50196078f, 0.50196078f), 0.25f * 128};
    materials[14] = {vmath::vec3(0.0f, 0.0f, 0.0f), vmath::vec3(0.1f, 0.35f, 0.1f), vmath::vec3(0.45f, 0.55f, 0.45f), 0.25f * 128};
    materials[15] = {vmath::vec3(0.0f, 0.0f, 0.0f), vmath::vec3(0.5f, 0.0f, 0.0f), vmath::vec3(0.7f, 0.6f, 0.6f), 0.25f * 128};
    materials[16] = {vmath::vec3(0.0f, 0.0f, 0.0f), vmath::vec3(0.55f, 0.55f, 0.55f), vmath::vec3(0.70f, 0.70f, 0.70f), 0.25f * 128};
    materials[17] = {vmath::vec3(0.0f, 0.0f, 0.0f), vmath::vec3(0.5f, 0.5f, 0.0f), vmath::vec3(0.60f, 0.60f, 0.50f), 0.25f * 128};
    
    // Column 4: Black rubber, Cyan rubber, Green rubber, Red rubber, White rubber, Yellow rubber
    materials[18] = {vmath::vec3(0.02f, 0.02f, 0.02f), vmath::vec3(0.01f, 0.01f, 0.01f), vmath::vec3(0.4f, 0.4f, 0.4f), 0.078125f * 128};
    materials[19] = {vmath::vec3(0.0f, 0.05f, 0.05f), vmath::vec3(0.4f, 0.5f, 0.5f), vmath::vec3(0.04f, 0.7f, 0.7f), 0.078125f * 128};
    materials[20] = {vmath::vec3(0.0f, 0.05f, 0.0f), vmath::vec3(0.4f, 0.5f, 0.4f), vmath::vec3(0.04f, 0.7f, 0.04f), 0.078125f * 128};
    materials[21] = {vmath::vec3(0.05f, 0.0f, 0.0f), vmath::vec3(0.5f, 0.4f, 0.4f), vmath::vec3(0.7f, 0.04f, 0.04f), 0.078125f * 128};
    materials[22] = {vmath::vec3(0.05f, 0.05f, 0.05f), vmath::vec3(0.5f, 0.5f, 0.5f), vmath::vec3(0.7f, 0.7f, 0.7f), 0.078125f * 128};
    materials[23] = {vmath::vec3(0.05f, 0.05f, 0.0f), vmath::vec3(0.5f, 0.5f, 0.4f), vmath::vec3(0.7f, 0.7f, 0.04f), 0.078125f * 128};
    
    bLight = FALSE;
    
    // Initialize display dimensions and light animation variables
    gWidth = 800;
    gHeight = 600;
    angleRad = 0.0f;
    radius = 100.0f;
            
            // provide vertex position, color, normal, texcoord, ...etc
            // no glbegin, glend, glvertex3f,
    SphereGenerator *sphereGen = [[SphereGenerator alloc] init];
    [sphereGen makeSphere:1.0f slices:25 stacks:25];
    gNumVertices = [sphereGen getNumberOfSphereVertices];
    gNumElements = [sphereGen getNumberOfSphereElements];
    printf("Sphere generated: vertices=%u, elements=%u\n", gNumVertices, gNumElements);
    [sphereGen getSphereVertexData:sphere_vertices normals:sphere_normals textures:sphere_textures elements:sphere_elements];
    [sphereGen release];

    // gl begins
    // 1 step
    // vertex array object for arrays of vertex attributes
    // gVao_sphere can be created anywhere in gpu memory
    glGenVertexArrays(1, &gVao_sphere);
    
    // 2 step
    glBindVertexArray(gVao_sphere);
    
    // 3 step
    // position
    // create a buffer in gpu memory for my array
    glGenBuffers(1, &gVbo_sphere_position);
    
    // array specific buffer
    // data will go in buffer
    // Bind the buffer
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);

    // Upload data to the bound buffer
    glBufferData(GL_ARRAY_BUFFER,                   // Target
                 sizeof(sphere_vertices),         // Size of data array in bytes
                 sphere_vertices,                 // Pointer to the data array
                 GL_STATIC_DRAW);                   // Usage hint

    // 4 step
    // how to use the buffer data
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    
    // 5 step
    // Enable binding point
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    
    // normal vbo
    glGenBuffers(1, &gVbo_sphere_normal);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // element vbo
    glGenBuffers(1, &gVbo_sphere_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // Unbind gVao_sphere related step
    glBindVertexArray(0);
        
    
    // Depth Related Code
    glClearDepthf(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    // OpenGL code starts
    // Tell opengl to choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    // glLoadIdentity in resize
    perspectiveProjectionMatrix = mat4::identity();
        
    CGRect viewRect = [self bounds];
        int width = (int)viewRect.size.width;
        int height = (int)viewRect.size.height;

        // warmup resize
        [self resize:width :height];
        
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
    
    // Store dimensions for viewport calculations
    gWidth = width;
    gHeight = height;
    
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
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Use shaderProgramObject
    glUseProgram(shaderProgramObject);
    
    // Create view matrix - simple translation for viewport approach
    mat4 viewMatrix = vmath::translate(0.0f, 0.0f, -4.0f);
    
    // Set light uniforms (same for all spheres)
    if(bLight == TRUE)
    {
        glUniform4fv(lightPositionUniform, 1, lightPosition);
        glUniform3fv(laUniform, 1, lightAmbient);
        glUniform3fv(ldUniform, 1, lightDiffuse);
        glUniform3fv(lsUniform, 1, lightSpecular);
        glUniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        glUniform1i(lightKeyPressedUniform, 0);
    }
    
    // Bind VAO once for all spheres
    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    
    // Draw 24 spheres using viewports (4 columns x 6 rows)
    for(int i = 0; i < 24; i++)
    {
        // Calculate position based on column and row
        int col = i / 6;  // 0, 1, 2, 3 (columns)
        int row = i % 6;  // 0, 1, 2, 3, 4, 5 (rows)
        
        // Calculate viewport position
        // 4 columns: width/4 spacing
        // 6 rows: height/6 spacing
        GLint vpX = (GLint)(col * gWidth / 4.0f);
        GLint vpY = (GLint)(gHeight - ((row + 1) * gHeight / 6.0f));
        GLsizei vpWidth = (GLsizei)(gWidth / 6.0f);
        GLsizei vpHeight = (GLsizei)(gHeight / 6.0f);
        
        // Set viewport for this sphere
        glViewport(vpX, vpY, vpWidth, vpHeight);
        
        // Simple model matrix - just at origin since viewport handles positioning
        mat4 modelMatrix = mat4::identity();
        
        // Set matrix uniforms
        glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);
        
        // Set material uniforms for this sphere
        glUniform3fv(kaUniform, 1, materials[i].Ka);
        glUniform3fv(kdUniform, 1, materials[i].Kd);
        glUniform3fv(ksUniform, 1, materials[i].Ks);
        glUniform1f(materialShininessUniform, materials[i].shininess);
        
        // Draw this sphere
        glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);
    }
    
    // Unbind VAO
    glBindVertexArray(0);
    
    // Un-use shaderProgramObject
    glUseProgram(0);
}

-(void) myUpdate
{
    // Update only the active rotation based on keyPressed
    if(keyPressed == 1) // X rotation
    {
        angleRad = angleForXRotation * M_PI / 180.0f;
        
        lightPosition[0] = 0.0f;
        lightPosition[1] = radius * cosf(angleRad);
        lightPosition[2] = radius * sinf(angleRad);
        lightPosition[3] = 1.0f;
        
        angleForXRotation += 1.1f;
        if(angleForXRotation >= 360.0f)
        {
            angleForXRotation -= 360.0f;
        }
    }
    else if(keyPressed == 2) // Y rotation
    {
        angleRad = angleForYRotation * M_PI / 180.0f;
        
        lightPosition[0] = radius * sinf(angleRad);
        lightPosition[1] = 0.0f;
        lightPosition[2] = radius * cosf(angleRad);
        lightPosition[3] = 1.0f;
        
        angleForYRotation += 1.1f;
        if(angleForYRotation >= 360.0f)
        {
            angleForYRotation -= 360.0f;
        }
    }
    else if(keyPressed == 3) // Z rotation
    {
        angleRad = angleForZRotation * M_PI / 180.0f;
        
        lightPosition[0] = radius * cosf(angleRad);
        lightPosition[1] = radius * sinf(angleRad);
        lightPosition[2] = 0.0f;
        lightPosition[3] = 1.0f;
        
        angleForZRotation += 1.1f;
        if(angleForZRotation >= 360.0f)
        {
            angleForZRotation -= 360.0f;
        }
    }
}

-(void)uninitialize
{
    // code
    
    // free gVbo_sphere_position
    if(gVbo_sphere_position)
    {
        glDeleteBuffers(1, &gVbo_sphere_position);
        gVbo_sphere_position = 0;
    }
    
    if(gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }
    
    if(gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }
    
    // free gVao_sphere
    if(gVao_sphere)
    {
        glDeleteVertexArrays(1, &gVao_sphere);
        gVao_sphere = 0;
    }
        
    // Detach and Delete shaderProgramObject and shaderobjects
    
    // Generic for all shaders any no. and type
    if(shaderProgramObject)
    {
        glUseProgram(shaderProgramObject);
        
        GLint numShaders = 0;
        
        // Get number of shaders
        glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            // create an array to hold shader objects
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            
            if(pShaders != NULL)
            {
                // get shader objects
                glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
                
                // loop for shaders, detach, delete
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            
            // free
            free(pShaders);
            pShaders = 0;
        }
        
        // delete
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject);
        shaderProgramObject = 0;
    }
    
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

    if([EAGLContext currentContext] == eaglContext)
    {
        [EAGLContext setCurrentContext:nil];
        eaglContext = nil;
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
